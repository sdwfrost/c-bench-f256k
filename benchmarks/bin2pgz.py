#!/usr/bin/env python3
"""
Convert a raw binary file to F256K pgZ format.

pgZ format:
  - Magic byte: 0x5A ('Z')
  - One or more segments:
      - 3-byte little-endian start address (24-bit)
      - 3-byte little-endian size (24-bit)
      - <size> bytes of data
  - Entry point segment (size=0):
      - 3-byte little-endian entry address (24-bit)
      - 3-byte little-endian size = 0x000000

Usage: bin2pgz.py <input.bin> <output.pgz> [start_address_hex]
"""

import sys
import struct

def write_le24(f, value):
    """Write a 24-bit little-endian value."""
    f.write(struct.pack('<I', value)[:3])

def main():
    if len(sys.argv) < 3:
        print(f"Usage: {sys.argv[0]} <input.bin> <output.pgz> [start_address_hex]")
        sys.exit(1)

    input_file = sys.argv[1]
    output_file = sys.argv[2]
    start_addr = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0x0300

    with open(input_file, 'rb') as f:
        data = f.read()

    data_size = len(data)

    with open(output_file, 'wb') as f:
        # Magic byte
        f.write(b'\x5A')

        # Data segment
        write_le24(f, start_addr)  # start address
        write_le24(f, data_size)   # size
        f.write(data)              # data

        # Entry point (size=0 means "jump here")
        write_le24(f, start_addr)  # entry address
        write_le24(f, 0)           # size = 0

    print(f"Created {output_file}: {data_size} bytes at ${start_addr:06X}")

if __name__ == '__main__':
    main()
