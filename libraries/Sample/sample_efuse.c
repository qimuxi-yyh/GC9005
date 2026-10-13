/*
 * Copyright (c) 2006-2020, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-10-17     huyt         first version
 */
#include <rtthread.h>
#include <rtdevice.h>
#include "gc90xx_hal.h"

int sample_efuse(int argc, char *argv[])
{
    struct EFuse_InfoType info;
    uint32_t value[5];
    for (int i = 0; i < 5; ++i) {
        value[i] = HAL_EFuse_Read(GC_EFuse, i);
        rt_kprintf("EFuse[%d]:0x%08X\n", i, value[i]);
    }
    rt_kprintf("\n");
    HAL_EFuse_ReadInfo(GC_EFuse, &info);
    rt_kprintf("info.manufacture_id: %02X\n", info.manufacture_id);
    rt_kprintf("info.lot_id: %s\n", info.lot_id);
    rt_kprintf("info.wafer_id: %02X\n", info.wafer_id);
    rt_kprintf("info.die_x: %02X\n", info.die_x);
    rt_kprintf("info.die_y: %02X\n", info.die_y);
    rt_kprintf("info.version_soft: %02X\n", info.version_soft);
    rt_kprintf("info.machine_id: %02X\n", info.machine_id);
    rt_kprintf("info.year: 20%02d\n", info.year);
    rt_kprintf("info.month: %d\n", info.month);
    rt_kprintf("info.day: %d\n", info.day);
    rt_kprintf("info.version_ic: %02X\n", info.version_ic);
    rt_kprintf("info.crc32: %08X\n", ReadUint32_BigEndian(info.crc32));
    rt_kprintf("info.fixed_val[0]: %02X\n", info.fixed_val[0]);
    rt_kprintf("info.fixed_val[1]: %02X\n", info.fixed_val[1]);

    return RT_EOK;
}
MSH_CMD_EXPORT(sample_efuse, test efuse.);

/******************** end of file *******************/

