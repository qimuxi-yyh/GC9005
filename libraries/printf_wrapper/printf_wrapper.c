/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-02-25     huyt       the first version
 */
#include <rtthread.h>

#ifndef RT_USING_CONSOLE
#ifdef rt_kprintf
#undef rt_kprintf
#endif /* rt_kprintf */
int rt_kprintf(const char *fmt, ...)
{
    (void *)fmt;
    return 0;
}
#endif /* RT_USING_CONSOLE */


