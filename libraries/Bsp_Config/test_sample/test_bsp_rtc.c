/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-21     huyt       the first version
 */
#include <gc90xx_hal.h>
#include <gc90xx_hal_conf.h>
#include <bsp_include.h>
#include <bsp_def.h>
#if(defined BSP_CONFIG_CHIP_GC9005 && defined SYSTEM_RTTHREAD)
#include <rtthread.h>
#include <rtdevice.h>
#elif(defined BSP_CONFIG_CHIP_GC9002)
#include "csi_config.h"
#if(defined CONFIG_KERNEL_FREERTOS && CONFIG_KERNEL_FREERTOS == 1U)
#include "FreeRTOS.h"
#include "task.h"
#endif /* CONFIG_KERNEL_FREERTOS */
#include <csi_common.h>
#include <csi_irq.h>
#endif /* BSP_CONFIG_CHIP_GC9005 && SYSTEM_RTTHREAD */


#ifdef BSP_CONFIG_RTC
int test_bsp_rtc(int argc, char *argv[])
{
    RTC_HandleTypeDef *hrtc = BSP_get_rtc_handle();
    RTC_DateTypeDef date;
    RTC_TimeTypeDef time;
    HAL_RTC_GetDate(hrtc, &date, RTC_FORMAT_BCD);
    HAL_RTC_GetTime(hrtc, &time, RTC_FORMAT_BCD);
#ifdef SYSTEM_RTTHREAD
    rt_kprintf("date:%02X-%02X-%02X\n", date.Year, date.Month, date.Day);
    rt_kprintf("time:%02X:%02X:%02X\n", time.Hour, time.Minute, time.Second);
#else
    printf("date:%02X-%02X-%02X\n", date.Year, date.Month, date.Day);
    printf("time:%02X:%02X:%02X\n", time.Hour, time.Minute, time.Second);
#endif /* SYSTEM_RTTHREAD */
    return 0;
}
#ifdef SYSTEM_RTTHREAD
MSH_CMD_EXPORT(test_bsp_rtc, bsp config test rtc);
#endif /* SYSTEM_RTTHREAD */
#endif /* BSP_CONFIG_RTC */
