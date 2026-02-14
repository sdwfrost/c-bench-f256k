#include "out.h"
#include "crc_data.h"

unsigned long CRC32(const unsigned char *data, unsigned int length)
{
    /* CRC-32/CKSUM */
    unsigned char extract;
    unsigned int i;
    unsigned char j;
    unsigned long crc;

    crc = 0;

    for (i = 0; i < length; i++)
    {
        extract = *data;
        crc ^= (((unsigned long)extract) << 24);

        for (j = 8; j; j--)
        {
            if ((crc & 0x80000000) != 0)
            {
                crc <<= 1;
                crc ^= 0x04c11db7;
            }
            else
                crc <<= 1;
        }
        data++;
    }
    crc ^= 0xffffffff;
    return crc;
}

static unsigned long crc;

void benchmark(void)
{
    crc = CRC32(crc_data_buf, CRC_DATA_SIZE);
}

void benchmark_name(void)
{
    print("crc32.c" NEWLINE);
    print("Calculates the CRC32 of an 8KB data buffer" NEWLINE);
    crc_data_init();
}

#define EXPECTED 0x68a17ed0

unsigned char benchmark_check(void)
{
    print("CRC32=");
    print_hex(crc, 8);

    if (crc == EXPECTED)
    {
        print(" [OK]");
        return 0;
    }

    print(" [FAIL] - expected ");
    print_hex(EXPECTED, 8);
    return 1;
}
