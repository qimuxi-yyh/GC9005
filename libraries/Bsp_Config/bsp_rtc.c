/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-11     huyt       the first version
 */
#include <gc90xx_hal.h>

#ifdef BSP_CONFIG_RTC

static RTC_HandleTypeDef hrtc;
RTC_HandleTypeDef *BSP_get_rtc_handle(void)
{
    return &hrtc;
}


int bsp_rtc_config(void)
{
    hrtc.Instance = RTC;
    HAL_RTC_StructInit(&hrtc);
    #if(defined BSP_CONFIG_RTC_DATA_FORMAT_BCD)
        hrtc.Init.format = RTC_FORMAT_BCD;
        #if(defined BSP_CONFIG_RTC_ACT_CALENDAR)
        hrtc.Init.date.Year = BSP_CONFIG_RTC_CALE_YEAR_BCD;
        #if(defined BSP_CONFIG_RTC_CALE_MONTH_JANUARY)
            hrtc.Init.date.Month = 0x1;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_FEBRUARY)
            hrtc.Init.date.Month = 0x2;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_MARCH)
            hrtc.Init.date.Month = 0x3;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_APRIL)
            hrtc.Init.date.Month = 0x4;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_MAY)
            hrtc.Init.date.Month = 0x5;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_JUNE)
            hrtc.Init.date.Month = 0x6;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_JULY)
            hrtc.Init.date.Month = 0x7;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_AUGUST)
            hrtc.Init.date.Month = 0x8;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_SEPTEMBER)
            hrtc.Init.date.Month = 0x9;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_OCTOBER)
            hrtc.Init.date.Month = 0x10;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_NOVEMBER)
            hrtc.Init.date.Month = 0x11;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_DECEMBER)
            hrtc.Init.date.Month = 0x12;
        #endif /* BSP_CONFIG_RTC_CALE_MONTH_JANUARY */
        hrtc.Init.date.Day = BSP_CONFIG_RTC_CALE_DATE_BCD;
        #endif /* BSP_CONFIG_RTC_ACT_CALENDAR */
        hrtc.Init.time.Hour = BSP_CONFIG_RTC_HOURS_BCD;
        hrtc.Init.time.Minute = BSP_CONFIG_RTC_MINUTES_BCD;
        hrtc.Init.time.Second = BSP_CONFIG_RTC_SECONDS_BCD;
    #elif(defined BSP_CONFIG_RTC_DATA_FORMAT_BIN)
        hrtc.Init.format = RTC_FORMAT_BIN;
        #if(defined BSP_CONFIG_RTC_ACT_CALENDAR)
        hrtc.Init.date.Year = BSP_CONFIG_RTC_CALE_YEAR;
        #if(defined BSP_CONFIG_RTC_CALE_MONTH_JANUARY)
            hrtc.Init.date.Month = 1;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_FEBRUARY)
            hrtc.Init.date.Month = 2;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_MARCH)
            hrtc.Init.date.Month = 3;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_APRIL)
            hrtc.Init.date.Month = 4;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_MAY)
            hrtc.Init.date.Month = 5;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_JUNE)
            hrtc.Init.date.Month = 6;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_JULY)
            hrtc.Init.date.Month = 7;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_AUGUST)
            hrtc.Init.date.Month = 8;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_SEPTEMBER)
            hrtc.Init.date.Month = 9;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_OCTOBER)
            hrtc.Init.date.Month = 10;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_NOVEMBER)
            hrtc.Init.date.Month = 11;
        #elif(defined BSP_CONFIG_RTC_CALE_MONTH_DECEMBER)
            hrtc.Init.date.Month = 12;
        #endif /* BSP_CONFIG_RTC_CALE_MONTH_JANUARY */
        hrtc.Init.date.Day = BSP_CONFIG_RTC_CALE_DATE;
        #endif /* BSP_CONFIG_RTC_ACT_CALENDAR */
        hrtc.Init.time.Hour = BSP_CONFIG_RTC_HOURS;
        hrtc.Init.time.Minute = BSP_CONFIG_RTC_MINUTES;
        hrtc.Init.time.Second = BSP_CONFIG_RTC_SECONDS;
    #endif

    HAL_RTC_Init(&hrtc);
    return 0;
}

#endif /* BSP_CONFIG_RTC */
