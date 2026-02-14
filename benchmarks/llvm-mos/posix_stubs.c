/*
 * Minimal POSIX stubs for LLVM-MOS on F256K.
 *
 * The F256K LLVM-MOS platform needs write(), close(), and a few
 * other OS functions for stdio to link. We provide minimal
 * implementations that write to the VICKY text VRAM.
 */

#define MAX_ROW 60
#define MAX_COL 80

#define MMU_IO_CTRL (*(volatile unsigned char *)0x0001)

static char row = 0;
static char col = 0;
static char *line = (char *)0xc000;

static void scroll(void)
{
    int i;
    char *vram = (char *)0xc000;
    unsigned char saved_io = MMU_IO_CTRL;

    MMU_IO_CTRL = 0x02;

    for (i = 0; i < 80 * 59; i++)
    {
        vram[i] = vram[i + 80];
    }
    vram += i;
    for (i = 0; i < 80; i++)
    {
        *vram++ = 32;
    }

    MMU_IO_CTRL = saved_io;
}

static void out(char c)
{
    unsigned char saved_io;

    switch (c)
    {
    default:
        saved_io = MMU_IO_CTRL;
        MMU_IO_CTRL = 0x02;
        line[col] = c;
        MMU_IO_CTRL = saved_io;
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

    /* Update cursor position */
    saved_io = MMU_IO_CTRL;
    MMU_IO_CTRL = 0x00;
    *((volatile unsigned char *)0xd016) = row;
    *((volatile unsigned char *)0xd014) = col;
    MMU_IO_CTRL = saved_io;
}

/* __putchar is the LLVM-MOS platform hook for printf/putchar */
void __putchar(char c)
{
    out(c);
}

int write(int fd, const void *buf, unsigned count)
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

int close(int fd)
{
    (void)fd;
    return 0;
}

int __osmaperrno(unsigned char oserror)
{
    (void)oserror;
    return 0;
}

int __sysremove(const char *name)
{
    (void)name;
    return -1;
}
