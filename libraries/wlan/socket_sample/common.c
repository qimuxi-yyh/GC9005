/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-11-26     huyt       the first version
 */
#include <rtthread.h>
#include <rtdevice.h>


unsigned int com_jiffies_to_msecs(unsigned int ticks)
{
    unsigned int padding;
    unsigned int time;

    if(RT_TICK_PER_SECOND > 1000) {
        padding = RT_TICK_PER_SECOND / 1000;
        padding = (padding > 0) ? (padding - 1) : 0;
    } else {
        padding = 0;
    }

    time = ((ticks + padding) * 1000) / RT_TICK_PER_SECOND;
    return time;
}

