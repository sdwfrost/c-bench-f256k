/*
 * Minimal write() and out() for CC65 on F256K.
 *
 * CC65's stdio (fputc/putchar) ultimately calls write(fd, buf, count).
 * We implement this by writing characters directly to VICKY text VRAM.
 *
 * Based on the approach in F256-terminal/kernel.c.
 */

#include <stdint.h>

#define MAX_ROW 60
#define MAX_COL 80

static char row = 0;
static char col = 0;
static char *line = (char *)0xc000;

static void cls(void)
{
    int i;
    char *vram = (char *)0xc000;

    /* Switch to I/O page 2 (text memory) */
    asm("lda #$02");
    asm("sta $01");

    for (i = 0; i < 80 * 60; i++)
    {
        *vram++ = 32;
    }

    row = col = 0;
    line = (char *)0xc000;

    /* Restore I/O page 0, set cursor */
    asm("stz $01");
    asm("lda #9");
    asm("sta $d010");
    (__A__ = row, asm("sta $d016"), asm("stz $d017"));
    (__A__ = col, asm("sta $d014"), asm("stz $d015"));
    asm("lda #'_'");
    asm("sta $d012");
    asm("stz $d011");
}

static void scroll(void)
{
    int i;
    char *vram = (char *)0xc000;

    asm("lda #$02");
    asm("sta $01");

    for (i = 0; i < 80 * 59; i++)
    {
        vram[i] = vram[i + 80];
    }
    vram += i;
    for (i = 0; i < 80; i++)
    {
        *vram++ = 32;
    }
}

static void out(char c)
{
    switch (c)
    {
    case 12:
        cls();
        break;
    default:
        asm("lda #2");
        asm("sta $01");
        line[col] = c;
        col++;
        if (col != MAX_COL)
        {
            break;
        }
        /* fall through */
    case 10:
    case 13:
        col = 0;
        row++;
        if (row == MAX_ROW)
        {
            scroll();
            row--;
            break;
        }
        line += 80;
        break;
    }

    asm("stz $01");
    (__A__ = row, asm("sta $d016"));
    (__A__ = col, asm("sta $d014"));
}

int __fastcall__ write(int fd, const void *buf, unsigned count)
{
    const char *text = (const char *)buf;
    unsigned i;

    (void)fd;

    for (i = 0; i < count; i++)
    {
        out(text[i]);
    }

    return count;
}
