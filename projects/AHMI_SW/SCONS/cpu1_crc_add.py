#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
cpu0_crc_add.py — Generate cpu0.bin from rtthread.bin with CRC32.

Bit-identical equivalent to cpu0_crc_add.cmd:
  1. Read rtthread.bin
  2. 4-byte align using "echo..." output (5 bytes per padding unit:
     ".. \\r\\n" = 0x2E 0x2E 0x20 0x0D 0x0A, matching cmd.exe behavior)
  3. Append standard CRC32 checksum (little-endian) at the end
  4. Output as cpu0.bin

Usage:
  python cpu0_crc_add.py                    # run in project dir
  python cpu0_crc_add.py /path/to/project   # specify project dir
  python cpu0_crc_add.py --help             # show help
"""

# Exact byte sequence produced by cmd.exe "echo... >> file"
# In batch: "echo..." -> first dot is separator, ".. " + CRLF is output
_ECHO_PAD = b'\x2E\x2E\x20\x0D\x0A'  # ".. \r\n" — 5 bytes per call

import os
import sys
import struct
import binascii


def generate_cpu1_bin(project_dir, bin_name='rtthread.bin', output_name='cpu1.bin', output_dir=None):
    """
    Pad binary to 4-byte alignment and append CRC32.

    Args:
        project_dir: Path to the project directory (where rtthread.bin lives).
        bin_name:    Input binary filename (default: rtthread.bin).
        output_name: Output binary filename (default: cpu0.bin).
        output_dir:  Output directory (default: same as project_dir).

    Returns:
        Tuple (success: bool, message: str).
    """
    if output_dir is None:
        output_dir = project_dir
    bin_path = os.path.join(project_dir, bin_name)
    cpu1_path = os.path.join(output_dir, output_name)

    if not os.path.isfile(bin_path):
        return False, "File not found: %s" % bin_path

    with open(bin_path, 'rb') as f:
        data = f.read()

    original_size = len(data)
    print("Read %s: %d bytes" % (bin_path, original_size))

    # --- 4-byte alignment (matching .cmd's echo... padding) ---
    # In .cmd: echo... >> file appends ".. \r\n" (5 bytes) per call.
    # The loop runs padding_bytes = (4 - size % 4) % 4 times.
    remainder = len(data) % 4
    if remainder != 0:
        pad_cnt = 4 - remainder
        data += _ECHO_PAD * pad_cnt
        print("Padded %d x 5 bytes (echo... output) = %d bytes" % (pad_cnt, pad_cnt * 5))
    else:
        print("Already 4-byte aligned, no padding needed")

    # --- CRC32 (standard Ethernet / gzip polynomial, little-endian) ---
    crc = binascii.crc32(data) & 0xFFFFFFFF
    data += struct.pack('<I', crc)

    with open(cpu1_path, 'wb') as f:
        f.write(data)

    msg = "Generated %s: %d bytes (orig=%d, CRC32=0x%08X)" % (
        cpu1_path, len(data), original_size, crc)
    print(msg)
    return True, msg


def main():
    if len(sys.argv) > 1:
        if sys.argv[1] in ('-h', '--help'):
            print(__doc__)
            sys.exit(0)
        project_dir = sys.argv[1]
    else:
        # Default to project root: parent of this script's directory
        #   SCONS/cpu0_crc_add.py  →  project_dir = ../
        project_dir = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))

    # script_dir = SCONS/  (where this script lives, output goes here)
    script_dir = os.path.dirname(os.path.abspath(__file__))

    print("=== cpu1_crc_add ===")
    print("Project dir: %s" % project_dir)
    print("Output dir:  %s" % script_dir)

    ok, msg = generate_cpu1_bin(project_dir, output_dir=script_dir)
    if not ok:
        print("ERROR: %s" % msg, file=sys.stderr)
        sys.exit(1)

    print("Done.")
    return ok


if __name__ == '__main__':
    main()
