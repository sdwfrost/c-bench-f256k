#include "crc_data.h"

unsigned char crc_data_buf[CRC_DATA_SIZE];

void crc_data_init(void)
{
    unsigned int i;
    unsigned char val = 0x42; /* seed */

    for (i = 0; i < CRC_DATA_SIZE; i++)
    {
        crc_data_buf[i] = val;
        /* Simple LCG: val = (val * 13 + 7) & 0xFF */
        val = (val * 13 + 7) & 0xff;
    }
}
