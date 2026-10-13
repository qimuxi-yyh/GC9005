/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-06-26     mazy         the first version
 */
#include <rtthread.h>
#include <rtdevice.h>
#include <gc90xx_hal_def.h>

#define DBG_TAG     "wdg"
#define DBG_LVL     DBG_INFO
#include <rtdbg.h>

#define USE_SHARED_MEMORY_CNT_KEEPALIVE    1

static IWDG_HandleTypeDef hwdg0 = {.Instance = IWDG_CPU0};
static volatile uint8_t cpu0LastKeepAliveVal, cpu0CurKeepAliveVal, cpu1LastKeepAliveVal, cpu1CurKeepAliveVal;

static void User_WDG_CPU0_IRQHandler(void)
{
    /* enter interrupt */
    rt_interrupt_enter();

    LOG_D("cpu0 wdg interrupt trigger.");
    HAL_RCC_SystemReset();// If cpu0 watch dog not feeding, executive software reset

    /* leave interrupt */
    rt_interrupt_leave();
}

static void User_WDG_CPU1_IRQHandler(void)
{
    /* enter interrupt */
    rt_interrupt_enter();

    LOG_D("cpu1 wdg interrupt trigger.");
    HAL_RCC_SystemReset();// If cpu1 watch dog not feeding, executive software reset

    /* leave interrupt */
    rt_interrupt_leave();
}

static void idle_hook(void)
{
    HAL_IWDG_Refresh(&hwdg0);
}

static void keepAlive_hook(void)
{
    SharedRAM_TypeDefPtr ptr = Get_SRPtr();

    if(0 == (ptr->cpu0KeepAliveSta & 0xFF00))
    {
        return;
    }

    rt_enter_critical();
    if(cpu0LastKeepAliveVal != cpu0CurKeepAliveVal)
    {
        uint16_t tmp = (ptr->cpu0KeepAliveSta & 0xFF00) | cpu0CurKeepAliveVal;
        ptr->cpu0KeepAliveSta = tmp;
        cpu0LastKeepAliveVal = cpu0CurKeepAliveVal;
    }
    rt_exit_critical();
}

int WDG_CPU0_Init(void)
{
    ECLIC_Register_IRQ(WDG_CPU0_IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 0, User_WDG_CPU0_IRQHandler);
    ECLIC_Register_IRQ(WDG_CPU1_IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 0, User_WDG_CPU1_IRQHandler);

    HAL_WDT_StructInit(&hwdg0);
    hwdg0.Init.Counter = IWDT_TIMEOUT_32M_CLOCKS;
    hwdg0.Init.ResponseMode  = IWDT_INTERRUPT_MODE;
    if (HAL_IWDG_Init(&hwdg0) != HAL_OK)
    {
        LOG_E("wdg init failed.");
        return -1;
    }

    HAL_IWDG_Refresh(&hwdg0);
    rt_thread_idle_sethook(idle_hook);

#ifdef USE_SHARED_MEMORY_CNT_KEEPALIVE
    SharedRAM_TypeDefPtr ptr = Get_SRPtr();
    ptr->cpu0KeepAliveSta = 0x0100;
    rt_thread_idle_sethook(keepAlive_hook);
#endif

    return 0;
}

void Feed_WDG(void)
{
    HAL_IWDG_Refresh(&hwdg0);
}

void Update_KeepAliveSta(void)
{
#ifndef USE_SHARED_MEMORY_CNT_KEEPALIVE
    return ;
#endif

    //由于首次同时升级cpu0.bin cpu1.bin 和 Texture.ac存在反复升级情况，
    //经排查确定问题为Update_KeepAliveSta内部代码导致的重启，
    //原因是cpu1启动双核监督后到首次更新计数值超过100ms
    static uint8_t waitCPU1ReadyFlag = 0;

    if(0 == waitCPU1ReadyFlag)
    {
        if(rt_tick_get() > 1000)
        {
            waitCPU1ReadyFlag = 1;
        }
    }

    static uint32_t cpu1StopUpdateKeepAliveCnt = 0;

    SharedRAM_TypeDefPtr ptr = Get_SRPtr();

    if((waitCPU1ReadyFlag == 1) && ((ptr->cpu1KeepAliveSta & 0xFF00) > 0))
    {
        cpu1CurKeepAliveVal = ptr->cpu1KeepAliveSta & 0x00FF;
        if(cpu1LastKeepAliveVal == cpu1CurKeepAliveVal)
        {
            cpu1StopUpdateKeepAliveCnt++;
            if(cpu1StopUpdateKeepAliveCnt >= 100)
            {
                HAL_RCC_SystemReset();
            }
        }
        else
        {
            cpu1LastKeepAliveVal = cpu1CurKeepAliveVal;
            cpu1StopUpdateKeepAliveCnt = 0;
        }
    }

    if(0 == (ptr->cpu0KeepAliveSta & 0xFF00))
    {
        return;
    }

    cpu0CurKeepAliveVal++;
}

void Stop_KeepAlive(void)
{
#ifndef USE_SHARED_MEMORY_CNT_KEEPALIVE
    return ;
#endif

    SharedRAM_TypeDefPtr ptr = Get_SRPtr();

    rt_enter_critical();
    if((ptr->cpu0KeepAliveSta & 0xFF00) > 0)
    {
        ptr->cpu0KeepAliveSta = 0;
    }
    rt_exit_critical();
}

