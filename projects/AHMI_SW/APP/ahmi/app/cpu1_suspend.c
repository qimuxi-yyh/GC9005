/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-14     Administrator       the first version
 */
#include <rtthread.h>
#include "FreeRTOS.h"
#include "event_groups.h"
#include "gc90x_shmemmanage.h"
#include "cpu1_suspend.h"
#include "csi_hal_driver_flash.h"
#include "gc9005_hal_sharedRam.h"

EventGroupHandle_t      g_Event_cpu1_suspend    = NULL;

extern void rt_thread_idle_for_cpu1_suspend (void);
extern void Recover_AllKeepAlive            (void);

static void cpu1_suspend_thread(void* parameter)
{
    static  uint8_t         share_cnt   = 0;
    SendValueType           Value       = {0};
    EventBits_t             evt_bits    = 0;
    rt_base_t               level       = 0;
    SharedRAM_TypeDefPtr    ptr         = NULL;

    g_Event_cpu1_suspend    = xEventGroupCreate();

    if (NULL == g_Event_cpu1_suspend)
    {
        rt_kprintf("g_Event_cpu1_suspend create failed\n");
        return;
    }

    while(1)
    {
        evt_bits = xEventGroupWaitBits(g_Event_cpu1_suspend,
                                                CPU1_SUPEND_EVENT,
                                                pdTRUE,
                                                pdFALSE,     //event事件之间的关系,pdTRUE: &, pdFALSE：|
                                                portMAX_DELAY);
        if((evt_bits & CPU1_SUPEND_EVENT) == CPU1_SUPEND_EVENT)
        {
            csi_hal_internal_flash_take(0);

            level       = rt_hw_interrupt_disable();
            share_cnt   = 1;
            ptr         = Get_SRPtr();

            while(1)
            {
                if(share_cnt == 1)
                {
                    share_cnt = 0;
                    Value.mID    = CPU1_SUSPEND_SHAREMEM_TAG_ID;
                    Value.mValue = CPU1_SUSPEND_SHAREMEM_TAG_VALUE;

                    ShareMemory_SendDataFrame(0, 1, &Value, 50, 0, 0);
                }

                if(ptr->cpu1_recover == CPU1_RECOVER_SHAREMEM_VALUE)
                {
                    ptr->cpu1_recover = 0;
                    Value.mID    = CPU1_RECOVER_END_SHAREMEM_TAG;
                    Value.mValue = CPU1_RECOVER_END_SHAREMEM_VALUE;

                    Recover_AllKeepAlive();
                    rt_hw_interrupt_enable(level);

                    csi_hal_internal_flash_give(0);

                    ShareMemory_SendDataFrame(0, 1, &Value, 50, 0, 0);
                    break;
                }

                rt_thread_idle_for_cpu1_suspend();
            }
        }
    }
}

#define THREAD_PRIORITY    20
#define THREAD_STACK_SIZE  1024
#define THREAD_TIMESLICE   5

static struct rt_thread tid_cpu1_suspend;
rt_align(RT_ALIGN_SIZE)
static rt_uint8_t thread_stack[THREAD_STACK_SIZE];
static int create_cpu1_suspend_thread(void)
{
    rt_thread_init(&tid_cpu1_suspend, "cpu1_suspend", cpu1_suspend_thread, NULL, thread_stack,
                   THREAD_STACK_SIZE, THREAD_PRIORITY, THREAD_TIMESLICE);
    rt_thread_startup(&tid_cpu1_suspend);

    return 0;
}


int cpu1_suspend_init(void)
{
    create_cpu1_suspend_thread();
}
INIT_APP_EXPORT(cpu1_suspend_init);

