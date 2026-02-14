#ifndef CRC_DATA_H
#define CRC_DATA_H

/*
 * Static 8KB data buffer for CRC benchmarks.
 *
 * On the C64, CRC benchmarks hash the Kernal ROM at 0xE000-0xFFFF.
 * On the F256K, that memory region has different content, so we use
 * a deterministic PRNG-filled buffer instead.
 *
 * The buffer is filled once at startup with a simple LCG sequence,
 * ensuring all compilers produce identical data and CRC results.
 */

#define CRC_DATA_SIZE 0x2000  /* 8192 bytes */

extern unsigned char crc_data_buf[CRC_DATA_SIZE];

void crc_data_init(void);

#endif
