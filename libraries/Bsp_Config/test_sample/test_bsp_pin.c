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



int test_bsp_pin(int argc, char *argv[])
{
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
    return 0;
}
#ifdef SYSTEM_RTTHREAD
MSH_CMD_EXPORT(test_bsp_pin, bsp config test pin);
#endif /* SYSTEM_RTTHREAD */
