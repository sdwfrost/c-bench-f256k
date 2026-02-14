#include "out.h"
#include "crc_data.h"

static unsigned char CRC8(const unsigned char *data, unsigned int length)
{
    /* CRC-8/GSM-A */
    unsigned char crc;
    unsigned char tmp;
    unsigned int i;
    unsigned char j;

    crc = 0;
    for (i = 0; i < length; i++)
    {
        tmp = *data;
        crc ^= tmp;

        for (j = 8; j; j--)
        {
            if ((crc & 0x80) != 0)
                crc = ((crc << 1) ^ 0x1d);
            else
                crc <<= 1;
        }
        data++;
    }
    return crc;
}

static unsigned char crc;

void benchmark(void)
{
    crc = CRC8(crc_data_buf, CRC_DATA_SIZE);
}

void benchmark_name(void)
{
    print("crc8.c" NEWLINE);
    print("Calculates the CRC8 of an 8KB data buffer" NEWLINE);
    crc_data_init();
}

#define EXPECTED 0x57

unsigned char benchmark_check(void)
{
    print("CRC8=");
    print_hex(crc, 2);

    if (crc == EXPECTED)
    {
        print(" [OK]");
        return 0;
    }

    print(" [FAIL] - expected ");
    print_hex(EXPECTED, 2);
    return 1;
}
