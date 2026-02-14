#include "f256_timer.h"

/*
 * F256K benchmark timer using Timer 0 hardware interrupts.
 *
 * Installs a 65C02 ISR (as self-patching machine code in RAM) that
 * increments a 24-bit tick counter at ~1024 Hz using Timer 0.
 *
 * The F256K microkernel ROM occupies bank 7 (0xE000-0xFFFF) at boot,
 * so the CPU reads the IRQ vector at 0xFFFE from flash — our writes
 * to 0xFFFE go to underlying RAM but are never read by the CPU.
 * To fix this, we remap bank 7 to a physical RAM bank via the MMU,
 * write our IRQ vector there, and restore the kernel after timing.
 *
 * tod_get10() returns elapsed time in centiseconds (1/100 s).
 * With a 24-bit counter at 1024 Hz the tick counter overflows after
 * ~4.5 hours, which is plenty for any single benchmark run.
 *
 * Works with oscar64, cc65, and llvm-mos because the ISR is a plain
 * byte array executed from RAM — no compiler-specific interrupt
 * attributes required.
 */

/* Portable SEI / CLI */
#if defined(OSCAR64)
#define ASM_SEI()  __asm { sei }
#define ASM_CLI()  __asm { cli }
#else
#define ASM_SEI()  asm("sei")
#define ASM_CLI()  asm("cli")
#endif

/* ---- Hardware registers ---- */

#define MMU_MEM_CTRL  (*(volatile unsigned char *)0x0000)
#define MMU_IO_CTRL   (*(volatile unsigned char *)0x0001)
#define MMU_BANK_7    (*(volatile unsigned char *)0x000F)

/* Interrupt controller */
#define INT_PEND_0    (*(volatile unsigned char *)0xD660)
#define INT_PEND_1    (*(volatile unsigned char *)0xD661)
#define INT_MASK_0    (*(volatile unsigned char *)0xD66C)
#define INT_MASK_1    (*(volatile unsigned char *)0xD66D)

/* Timer 0 */
#define TM0_CTRL_REG  (*(volatile unsigned char *)0xD650)
#define TM0_CMP_CTRL_REG (*(volatile unsigned char *)0xD654)
#define TM0_CMP_L_REG (*(volatile unsigned char *)0xD655)
#define TM0_CMP_M_REG (*(volatile unsigned char *)0xD656)
#define TM0_CMP_H_REG (*(volatile unsigned char *)0xD657)

/* IRQ vector (in bank 7 address space) */
#define VIRQ_L        (*(volatile unsigned char *)0xFFFE)
#define VIRQ_H        (*(volatile unsigned char *)0xFFFF)

/* Timer 0 control bits (TM0_CTRL register at 0xD650) */
#define TM_ENABLE     0x01
#define TM_CLEAR      0x02
#define TM_UP         0x08   /* Count up (vs count down) */
#define TM_RECLEAR    0x10   /* Auto-clear counter on compare match */
#define TM_INTEN      0x80   /* Generate interrupt on compare match */

/* INT04_TIMER_0 bit in INT_PEND_0 / INT_MASK_0 */
#define INT_TM0       0x10

/*
 * Physical RAM bank for IRQ vector storage.
 * Bank 0x1F (31) is the last bank of a 256 KB system and is
 * well beyond what any small benchmark program uses (banks 0-5).
 */
#define IRQ_RAM_BANK  0x1F

/*
 * Timer 0 compare value for ~1024 Hz at ~6.29 MHz:
 *   6144 clocks = 0.977 ms per tick  (6,290,000 / 6144 ≈ 1023.8 Hz)
 * Centisecond conversion: (ticks * 25) >> 8
 */
#define TM0_CMP_VAL  6144

/* 24-bit tick counter (LSB first), incremented by the ISR at ~1024 Hz */
static volatile unsigned char ticks[3];

/* Saved kernel bank 7 physical bank number */
static unsigned char saved_bank7;

/*
 * 65C02 ISR machine code (34 bytes).
 *
 * Checks INT_PEND_0 for Timer 0, clears the pending flag,
 * and increments a 24-bit counter.  The INC operand addresses
 * are patched at runtime to point to ticks[0..2].
 *
 *  Offset  Instruction
 *  ------  -----------
 *  00      PHA
 *  01      LDA $01               ; save MMU_IO_CTRL
 *  03      PHA
 *  04      STZ $01               ; switch to I/O page 0
 *  06      LDA $D660             ; INT_PEND_0
 *  09      AND #$10              ; Timer 0?
 *  0B      BEQ done (+16)
 *  0D      STA $D660             ; clear Timer 0 pending (write-1-to-clear)
 *  10      INC ticks+0           ; (patched)
 *  13      BNE done (+8)
 *  15      INC ticks+1           ; (patched)
 *  18      BNE done (+3)
 *  1A      INC ticks+2           ; (patched)
 *  done:
 *  1D      PLA
 *  1E      STA $01               ; restore MMU_IO_CTRL
 *  20      PLA
 *  21      RTI
 */
static unsigned char isr_code[] = {
    0x48,                       /* 00: PHA                         */
    0xA5, 0x01,                 /* 01: LDA $01                     */
    0x48,                       /* 03: PHA                         */
    0x64, 0x01,                 /* 04: STZ $01                     */
    0xAD, 0x60, 0xD6,           /* 06: LDA $D660                   */
    0x29, 0x10,                 /* 09: AND #$10                    */
    0xF0, 0x10,                 /* 0B: BEQ done (+16)              */
    0x8D, 0x60, 0xD6,           /* 0D: STA $D660                   */
    0xEE, 0x00, 0x00,           /* 10: INC abs (patched: ticks+0)  */
    0xD0, 0x08,                 /* 13: BNE done (+8)               */
    0xEE, 0x00, 0x00,           /* 15: INC abs (patched: ticks+1)  */
    0xD0, 0x03,                 /* 18: BNE done (+3)               */
    0xEE, 0x00, 0x00,           /* 1A: INC abs (patched: ticks+2)  */
    /* done: */
    0x68,                       /* 1D: PLA                         */
    0x85, 0x01,                 /* 1E: STA $01                     */
    0x68,                       /* 20: PLA                         */
    0x40,                       /* 21: RTI                         */
};

void tod_init(unsigned char freq)
{
    unsigned int addr;
    unsigned char mmu;

    (void)freq;

    /* Patch ISR code with absolute addresses of ticks[0], [1], [2] */
    addr = (unsigned int)ticks;
    isr_code[0x11] = (unsigned char)(addr);
    isr_code[0x12] = (unsigned char)(addr >> 8);
    isr_code[0x16] = (unsigned char)(addr + 1);
    isr_code[0x17] = (unsigned char)((addr + 1) >> 8);
    isr_code[0x1B] = (unsigned char)(addr + 2);
    isr_code[0x1C] = (unsigned char)((addr + 2) >> 8);

    /* Save the kernel's bank 7 mapping from MLUT 0 */
    mmu = MMU_MEM_CTRL;
    MMU_MEM_CTRL = (mmu & 0x0F) | 0x80;  /* EDIT_EN=1, EDIT_LUT=0 */
    saved_bank7 = MMU_BANK_7;
    MMU_MEM_CTRL = mmu;                    /* Restore */
}

void tod_reset(void)
{
    unsigned char mmu;
    unsigned int isr_addr;

    ASM_SEI();

    /* Ensure I/O page 0 for hardware register access */
    MMU_IO_CTRL = 0x00;

    /*
     * Remap bank 7 (0xE000-0xFFFF) from kernel flash to RAM.
     * Update all 4 MLUTs so the IRQ vector is readable regardless
     * of which MLUT is active when the interrupt fires.
     */
    mmu = MMU_MEM_CTRL;

    MMU_MEM_CTRL = (mmu & 0x0F) | 0x80;   /* EDIT_EN, EDIT_LUT=0 */
    MMU_BANK_7 = IRQ_RAM_BANK;
    MMU_MEM_CTRL = (mmu & 0x0F) | 0x90;   /* EDIT_LUT=1 */
    MMU_BANK_7 = IRQ_RAM_BANK;
    MMU_MEM_CTRL = (mmu & 0x0F) | 0xA0;   /* EDIT_LUT=2 */
    MMU_BANK_7 = IRQ_RAM_BANK;
    MMU_MEM_CTRL = (mmu & 0x0F) | 0xB0;   /* EDIT_LUT=3 */
    MMU_BANK_7 = IRQ_RAM_BANK;

    MMU_MEM_CTRL = mmu;                    /* Disable edit */

    /* Now 0xFFFE/0xFFFF is in RAM.  Write our ISR entry point. */
    isr_addr = (unsigned int)isr_code;
    VIRQ_L = (unsigned char)(isr_addr);
    VIRQ_H = (unsigned char)(isr_addr >> 8);

    /* Mask all interrupts, clear all pending */
    INT_MASK_0 = 0xFF;
    INT_MASK_1 = 0xFF;
    INT_PEND_0 = 0xFF;
    INT_PEND_1 = 0xFF;

    /* Configure Timer 0 */
    TM0_CTRL_REG = 0;                                   /* Stop */
    TM0_CMP_L_REG = (unsigned char)(TM0_CMP_VAL);       /* 0x00 */
    TM0_CMP_M_REG = (unsigned char)(TM0_CMP_VAL >> 8);  /* 0x18 */
    TM0_CMP_H_REG = 0;
    TM0_CTRL_REG = TM_CLEAR;                            /* Clear counter */
    TM0_CTRL_REG = TM_ENABLE | TM_UP | TM_RECLEAR | TM_INTEN;  /* Go */

    /* Unmask Timer 0 interrupt only */
    INT_MASK_0 = (unsigned char)~INT_TM0;

    /* Clear any stale pending after unmasking */
    INT_PEND_0 = 0xFF;

    /* Zero the tick counter */
    ticks[0] = 0;
    ticks[1] = 0;
    ticks[2] = 0;

    /* Enable interrupts — ISR starts firing at ~1024 Hz */
    ASM_CLI();
}

unsigned int tod_get10(void)
{
    unsigned char t0, t1, t2, mmu;
    unsigned long total;

    ASM_SEI();

    /* Snapshot the 24-bit counter (atomic under SEI) */
    t0 = ticks[0];
    t1 = ticks[1];
    t2 = ticks[2];

    /* Ensure I/O page 0 */
    MMU_IO_CTRL = 0x00;

    /* Stop Timer 0 and mask all interrupts */
    TM0_CTRL_REG = 0;
    INT_MASK_0 = 0xFF;
    INT_MASK_1 = 0xFF;

    /* Restore bank 7 to kernel flash (all 4 MLUTs) */
    mmu = MMU_MEM_CTRL;

    MMU_MEM_CTRL = (mmu & 0x0F) | 0x80;
    MMU_BANK_7 = saved_bank7;
    MMU_MEM_CTRL = (mmu & 0x0F) | 0x90;
    MMU_BANK_7 = saved_bank7;
    MMU_MEM_CTRL = (mmu & 0x0F) | 0xA0;
    MMU_BANK_7 = saved_bank7;
    MMU_MEM_CTRL = (mmu & 0x0F) | 0xB0;
    MMU_BANK_7 = saved_bank7;

    MMU_MEM_CTRL = mmu;

    /*
     * Do NOT re-enable interrupts (CLI).  The kernel is restored
     * for subsequent print() calls, and the kernel's text I/O
     * polls hardware — it does not need IRQs.  Leaving interrupts
     * disabled prevents stale IRQ sources from corrupting the display.
     */

    total = (unsigned long)t0
          | ((unsigned long)t1 << 8)
          | ((unsigned long)t2 << 16);

    /*
     * Convert ~1024 Hz ticks to centiseconds (1/100 s):
     *   centiseconds = ticks * 100 / 1024 = (ticks * 25) / 256
     */
    return (unsigned int)((total * 25UL) >> 8);
}

unsigned char tod_freq(void)
{
    return 0;
}
