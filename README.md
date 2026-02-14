# c-bench-f256k

A benchmark suite for the Foenix F256K, comparing three C compilers:

- **CC65** - The classic 6502 C compiler
- **LLVM-MOS** - LLVM-based 6502/65C02 compiler
- **Oscar64** - Modern optimizing C compiler for 6502

This is a port of [c-bench-64](https://github.com/thred/c-bench-64) (Commodore 64 benchmark suite) adapted for the F256K platform.

## Benchmarks

### Computation Benchmarks
| Benchmark | Description |
|-----------|-------------|
| sieve | Sieve of Eratosthenes (10 iterations, primes to 16384) |
| sieve_bit | Bit-packed sieve (4 iterations, primes to 32002) |
| dhrystone | Dhrystone 2.1 (1000 iterations) |
| crc8 | CRC-8/GSM-A of 8KB data buffer |
| crc16 | CRC-16/XMODEM of 8KB data buffer |
| crc32 | CRC-32/CKSUM of 8KB data buffer |
| aes256 | AES-256-CBC encryption of 8KB data |
| fact | Factorial calculations (1000 iterations) |
| pi | Compute 160 digits of pi |
| pow | Floating point exponentiation |
| puff2 | Deflate decompression |

### Standard Library Tests
| Test | Description |
|------|-------------|
| test_math | Math library functions (sin, cos, sqrt, etc.) |
| test_stdio_print | printf/sprintf formatting |
| test_stdlib | rand, malloc, qsort, atoi, etc. |
| test_string | String operations (strlen, strcpy, memcpy, etc.) |

## Key Differences from c-bench-64

- **Timer**: Uses F256K Timer 0 hardware interrupts instead of CIA TOD clock. See [Timer](#timer) below.
- **CRC data**: Uses a deterministic PRNG-filled 8KB buffer instead of C64 Kernal ROM.
- **Output format**: .pgz (F256K native) instead of .prg (C64).
- **Compilers**: CC65, LLVM-MOS, Oscar64 only (no Calypsi, KickC, SDCC, VBCC).

## Timer

Benchmark timing uses a custom interrupt-driven timer built on the F256K's Timer 0 hardware (`f256_timer.c`). This provides centisecond (1/100 s) resolution, compared to the original c-bench-64's CIA TOD clock.

### How it works

1. A 34-byte 65C02 ISR is stored as a self-patching machine code array in RAM. At init time, the `INC` operand addresses are patched to point to a 24-bit tick counter variable. This avoids compiler-specific interrupt attributes and works identically across CC65, LLVM-MOS, and Oscar64.

2. The F256K microkernel ROM occupies bank 7 (0xE000-0xFFFF), so the CPU normally reads the IRQ vector at 0xFFFE from flash. To install a custom IRQ handler, the timer remaps bank 7 to a physical RAM bank (0x1F) via the MMU, then writes the ISR entry address to 0xFFFE/0xFFFF in that RAM.

3. Timer 0 is configured with a compare value of 6144 and auto-reclear (`RECLEAR`), generating an interrupt every ~0.98 ms (~1024 Hz at the ~6.29 MHz system clock). The ISR checks `INT_PEND_0` for the Timer 0 bit, clears it, and increments the 24-bit tick counter.

4. After the benchmark completes, Timer 0 is stopped, all interrupts are masked, and bank 7 is restored to the kernel flash bank. Interrupts are left disabled so that the kernel's text I/O (which polls hardware) can print results without interference.

5. Ticks are converted to centiseconds via `(ticks * 25) >> 8`, which is the integer approximation of `ticks * 100 / 1024`.

## Tools

- **`bin2pgz.py`** - Converts raw binary files to F256K `.pgz` format. Used by the CC65 build, whose linker outputs a raw binary. Oscar64 and LLVM-MOS produce `.pgz` files directly.

## Building

```bash
cd benchmarks

# Build a single benchmark with all compilers
make build-sieve

# Build all benchmarks
make build-all

# Build with specific compiler only
make build-sieve INCLUDE=o64
make build-sieve INCLUDE=llvm
make build-sieve INCLUDE=cc65

# Clean
make clean
```

## Compiler Paths

Edit the compiler-specific Makefiles to adjust paths:

- `oscar64/Makefile` - `OSCAR64` variable (default: `../../oscar64/build/oscar64`)
- `llvm-mos/Makefile` - `CLANG` variable (default: `../../f256/f256dev/llvm-mos/bin/mos-f256-clang`)
- `cc65/Makefile` - `CC65` variable (default: `/opt/homebrew/bin/cl65`)

## Running on Hardware

The .pgz files can be loaded onto F256K hardware via:
- **FoenixMgr** - USB upload tool
- **SD card** - Copy .pgz to SD and load

## Output

Each benchmark prints its name, runs the computation, then displays:
- Verification result (expected value check)
- Total elapsed time in seconds (centisecond resolution)
