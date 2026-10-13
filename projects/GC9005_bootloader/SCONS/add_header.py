#!/usr/bin/env python3
"""
Add 16-byte boot header to rtthread.bin -> bootloader.bin

Header format:
  [0x00-0x03] file_size  (uint32 LE)
  [0x04-0x07] CRC32      (uint32 LE)
  [0x08-0x0B] magic      (0x48494948)
  [0x0C-0x0F] reserved   (0x00000000)
  [0x10-... ] original binary content

Usage:
  python3 add_header.py                    # rtthread.bin -> bootloader.bin
  python3 add_header.py <input> <output>   # custom files
"""

import sys
import struct
import binascii
from pathlib import Path

MAGIC = 0x48494948
SCRIPT_DIR = Path(__file__).resolve().parent


def add_header(src: Path, dst: Path) -> bool:
    if not src.exists():
        print("[ERROR] %s not found!" % src)
        return False

    data = src.read_bytes()
    size = len(data)
    crc = binascii.crc32(data) & 0xFFFFFFFF

    with open(dst, "wb") as f:
        f.write(struct.pack("<I", size))     # 0x00: file size
        f.write(struct.pack("<I", crc))      # 0x04: CRC32
        f.write(struct.pack("<I", MAGIC))    # 0x08: magic
        f.write(struct.pack("<I", 0))        # 0x0C: reserved
        f.write(data)                         # 0x10: firmware

    print("  Source : %s (%d bytes)" % (src.name, size))
    print("  CRC32  : 0x%08X" % crc)
    print("  Output : %s (%d bytes)" % (dst.name, dst.stat().st_size))
    print("  Done.")
    return True


if __name__ == "__main__":
    src = Path(sys.argv[1]) if len(sys.argv) > 1 else SCRIPT_DIR.parent / "rtthread.bin"
    dst = Path(sys.argv[2]) if len(sys.argv) > 2 else SCRIPT_DIR / "bootloader.bin"
    print("Add boot header: %s -> %s" % (src, dst))
    sys.exit(0 if add_header(src, dst) else 1)
