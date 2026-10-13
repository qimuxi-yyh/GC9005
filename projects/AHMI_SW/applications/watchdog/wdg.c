/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-06-08     mazy         the first version
 */
#include <rtthread.h>
#include <rtdevice.h>
#include <gc90xx_hal_def.h>
#include "csi_hal_core.h"

#define USE_SHARED_MEMORY_CNT_KEEPALIVE    1

IWDG_HandleTypeDef hwdg1 = {.Instance = IWDG_CPU1};
static volatile uint8_t cpu0LastKeepAliveVal, cpu0CurKeepAliveVal, cpu1LastKeepAliveVal, cpu1CurKeepAliveVal;

static void User_WDG_CPU0_IRQHandler(void)
{
    /* enter interrupt */
    rt_interrupt_enter();

    HAL_RCC_SystemReset();

    /* leave interrupt */
    rt_interrupt_leave();
}

static void User_WDG_CPU1_IRQHandler(void)
{
    /* enter interrupt */
    rt_interrupt_enter();

    HAL_RCC_SystemReset();

    /* leave interrupt */
    rt_interrupt_leave();
}

static void idle_hook(void)
{
    HAL_IWDG_Refresh(&hwdg1);
}

static void keepAlive_hook(void)
{
    SharedRAM_TypeDefPtr ptr = Get_SRPtr();

    if(0 == (ptr->cpu1KeepAliveSta & 0xFF00))
    {
        return;
    }

    rt_enter_critical();
    if(cpu1LastKeepAliveVal != cpu1CurKeepAliveVal)
    {
        uint16_t tmp = (ptr->cpu1KeepAliveSta & 0xFF00) | cpu1CurKeepAliveVal;
        ptr->cpu1KeepAliveSta = tmp;
        cpu1LastKeepAliveVal = cpu1CurKeepAliveVal;
    }
    rt_exit_critical();
}

int WDG_CPU1_Init(void)
{
    csi_hal_irq_register(WDG_CPU0_IRQn, (void*)User_WDG_CPU0_IRQHandler);
    csi_hal_irq_register(WDG_CPU1_IRQn, (void*)User_WDG_CPU1_IRQHandler);

    HAL_WDT_StructInit(&hwdg1);
    hwdg1.Init.ResponseMode  = IWDT_INTERRUPT_MODE;
    hwdg1.Init.Counter = IWDT_TIMEOUT_64M_CLOCKS;
    if (HAL_IWDG_Init(&hwdg1) != HAL_OK)
    {
        return -1;
    }

    HAL_IWDG_Refresh(&hwdg1);

    rt_thread_idle_sethook(idle_hook);

#ifdef USE_SHARED_MEMORY_CNT_KEEPALIVE
    SharedRAM_TypeDefPtr ptr = Get_SRPtr();
    ptr->cpu1KeepAliveSta = 0x0100;
    rt_thread_idle_sethook(keepAlive_hook);
#endif

    return 0;
}

void Feed_WDG1(void)
{
    HAL_IWDG_Refresh(&hwdg1);
}

void Feed_WDG1AndKeepAlive(void)
{
    HAL_IWDG_Refresh(&hwdg1);
    keepAlive_hook();
}

void Update_KeepAliveSta(void)
{
#ifndef USE_SHARED_MEMORY_CNT_KEEPALIVE
    return ;
#endif

    static uint32_t cpu0StopUpdateKeepAliveCnt = 0;

    SharedRAM_TypeDefPtr ptr = Get_SRPtr();

    if((ptr->cpu0KeepAliveSta & 0xFF00) > 0)
    {
        cpu0CurKeepAliveVal = ptr->cpu0KeepAliveSta & 0x00FF;
        if(cpu0LastKeepAliveVal == cpu0CurKeepAliveVal)
        {
            cpu0StopUpdateKeepAliveCnt++;
            if(cpu0StopUpdateKeepAliveCnt >= 100)
            {
                HAL_RCC_SystemReset();
            }
        }
        else
        {
            cpu0LastKeepAliveVal = cpu0CurKeepAliveVal;
            cpu0StopUpdateKeepAliveCnt = 0;
        }
    }

    if(0 == (ptr->cpu1KeepAliveSta & 0xFF00))
    {
        return;
    }

    cpu1CurKeepAliveVal++;
}

void Stop_KeepAlive(void)
{
#ifndef USE_SHARED_MEMORY_CNT_KEEPALIVE
    return ;
#endif

    SharedRAM_TypeDefPtr ptr = Get_SRPtr();

    rt_enter_critical();
    if((ptr->cpu1KeepAliveSta & 0xFF00) > 0)
    {
        ptr->cpu1KeepAliveSta = 0;
    }
    rt_exit_critical();
}

void Recover_Cpu1KeepAlive(void)
{
#ifndef USE_SHARED_MEMORY_CNT_KEEPALIVE
    return ;
#endif
    SharedRAM_TypeDefPtr ptr = Get_SRPtr();

    ptr->cpu1KeepAliveSta = 0x0100;
}

void Recover_AllKeepAlive(void)
{
#ifndef USE_SHARED_MEMORY_CNT_KEEPALIVE
    return ;
#endif
    SharedRAM_TypeDefPtr ptr = Get_SRPtr();

    ptr->cpu1KeepAliveSta = 0x0100;

    ptr->cpu0KeepAliveSta = 0x0100;
}
