#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
Auto-update download/download.jlink addresses
based on values defined in bootloader's rtconfig.h.

SOC_GC9005_BOOTLOADER_START_ADDR  ->  GC9005_bootloader/download/download.jlink
SOC_GC9005_CPU0_FLASH_ADDR        ->  GC9005_CPU0/download/download.jlink
SOC_GC9005_CPU1_FLASH_ADDR        ->  AHMI_SW/download/download.jlink
"""

import os
import re
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
BOOT_DIR = os.path.dirname(SCRIPT_DIR)          # GC9005_bootloader/
PROJECTS_DIR = os.path.dirname(BOOT_DIR)         # projects/


def upper_hex(value):
    """Normalize hex address: '0xa0100000' or '0XA0100000' -> '0xA0100000'"""
    m = re.match(r'(0x)([0-9A-Fa-f]+)', value, re.IGNORECASE)
    if m:
        return m.group(1).lower() + m.group(2).upper()
    return value


def read_rtconfig():
    """Read rtconfig.h, return { 'MACRO': '0xUPPERCASE', ... }"""
    path = os.path.join(BOOT_DIR, 'rtconfig.h')
    macros = {}
    with open(path, 'r') as f:
        for line in f:
            m = re.match(r'#define\s+(\w+)\s+(.+)$', line.strip())
            if m:
                macros[m.group(1)] = upper_hex(m.group(2).strip())
    return macros


def update_jlink(project_name, new_addr):
    """Update loadbin address in project's download/download.jlink."""
    jlink = os.path.join(PROJECTS_DIR, project_name, 'download', 'download.jlink')
    if not os.path.isfile(jlink):
        print("\n-- %s --\n  not found: %s" % (project_name, jlink))
        return

    with open(jlink, 'r') as f:
        content = f.read()

    m = re.search(r'(loadbin\s+"[^"]*"\s+)(0x[0-9A-Fa-f]+)', content, re.IGNORECASE)
    if not m:
        print("\n-- %s --\n  no loadbin line in %s" % (project_name, jlink))
        return

    old_addr = m.group(2)
    if old_addr == new_addr:
        print("\n-- %s -> %s  (already ok)" % (project_name, new_addr))
        return

    content = content.replace(old_addr, new_addr)
    with open(jlink, 'w') as f:
        f.write(content)
    print("\n-- %s -> %s  (updated)" % (project_name, new_addr))


def main():
    macros = read_rtconfig()

    mapping = [
        ('SOC_GC9005_BOOTLOADER_START_ADDR', 'GC9005_bootloader'),
        ('SOC_GC9005_CPU0_FLASH_ADDR',       'GC9005_CPU0'),
        ('SOC_GC9005_CPU1_FLASH_ADDR',       'AHMI_SW'),
    ]

    defaults = {
        'SOC_GC9005_BOOTLOADER_START_ADDR': '0xA0000000',
        'SOC_GC9005_CPU0_FLASH_ADDR':       '0xA0100000',
        'SOC_GC9005_CPU1_FLASH_ADDR':       '0xA0180000',
    }

    for macro, project in mapping:
        addr = macros.get(macro)
        if not addr:
            addr = defaults[macro]
            print("[WARN] %s not found, using default %s" % (macro, addr))
        update_jlink(project, addr)

    print("\nDone.")


if __name__ == '__main__':
    main()
