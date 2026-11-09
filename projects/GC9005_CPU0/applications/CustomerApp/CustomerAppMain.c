/* Customer Application Enterance File */
#include "board.h"
#include <rtthread.h>
#include <rtdevice.h>
#include "fifo.h"
#include "user_uart.h"
#include "user_can.h"
#include "gc90x_shmemmanage.h"
#include "gc90x_shmemtransport.h"
#include "UserInterface.h"
#include "CustomerAppMain.h"


#include "h_can.h"
#include "Pump_Control.h"
#include "h_Uican.h"
#include "h_key.h"
#include "h_keyApp.h"

#include "h_uart5.h"

#if defined(USE_AB_DRIVER)
#include "ABdriver.h"
#endif

extern int shared_mem_init(void);

rt_align(RT_ALIGN_SIZE) static rt_uint8_t CustApp_thread_stack[CustApp_THREAD_STACK_SIZE];
static struct rt_thread CustApp_tid;
// static struct rt_thread shmem_tid;
// extern void shmem_Task(void* pvParameters);



int shared_mem_init(void)
{
    InitQueues();
    HAL_SharedRAM_InterruptENABLE();
}

void User_vInit(void)
{
    UserInterface_register();

    pUserInterface->reg_transmit_control_init();

    pUserInterface->display_logic_setup();

    shared_mem_init();
}

void User_vMainTask(void *pvParameters)
{
    uint8_t result = SEND_NULL;

    User_vInit();
    int i = 0;
    for (;;)
    {
        
        pUserInterface->display_logic_loop();
        KeyApp_Poll();
        UserUart5_Process();

#if defined(USE_AB_DRIVER)
        if (i == 5)
        {
            pUserInterface->set_value_to_num_reg(INIT_CPU0_TAG, 1); // 寄存器3000赋值
        }
        i++;
#endif
        result = pUserInterface->reg_transmit_control();
        if (result > SEND_SUCCESS)
        {
            pUserInterface->reg_transmit_err_callback(result);
        }

        SHMEM_Function();

        /* 临时定位：每秒确认 UserTask 和 CPU1 心跳是否推进。 */
        // {
        //     static rt_tick_t dbg_last_tick = 0;
        //     rt_tick_t dbg_now = rt_tick_get();

        //     if ((rt_tick_t)(dbg_now - dbg_last_tick) >=
        //         rt_tick_from_millisecond(1000))
        //     {
        //         SharedRAM_TypeDefPtr dbg_sr = Get_SRPtr();

        //         dbg_last_tick = dbg_now;
        //         rt_kprintf(
        //             "[DBG-UI-a17] user_tick=%lu cpu1_alive=%08lX\r\n",
        //             (unsigned long)dbg_now,
        //             (unsigned long)(dbg_sr != RT_NULL ?
        //                 dbg_sr->cpu1KeepAliveSta : 0U));
        //     }
        // }

        rt_thread_mdelay(10);
    }
}

int32_t User_i32CreateTask(void)
{
    rt_thread_init(&CustApp_tid, "UserTask", User_vMainTask, NULL, CustApp_thread_stack,
                   CustApp_THREAD_STACK_SIZE, CustApp_THREAD_PRIORITY, CustApp_THREAD_TIMESLICE);
    rt_thread_startup(&CustApp_tid);

    //    rt_thread_init(&shmem_tid, "shmem_Task", shmem_Task, NULL, CustApp_thread_stack,
    //                CustApp_THREAD_STACK_SIZE, CustApp_THREAD_PRIORITY, CustApp_THREAD_TIMESLICE);
    //        rt_thread_startup(&shmem_tid);
}

// void CustApp_vInitEnterance(void)
// {
// 	User_i32CreateTask();
// #if USER_UART_COMPILE_SWITCH
// 	UserUart_vTaskInit();
// #endif
// #if USER_CAN_COMPILE_SWITCH
// 	UsrCan_vInit();
// #endif
// }

void CustApp_vInitEnterance(void)
{
    rt_err_t result;

    /* 启动按键后台扫描任务并注册回调 */
    result = KeyApp_Init();
    if (result != RT_EOK)
    {
        rt_kprintf("[KEY] init failed: %d\r\n", result);
    }
    else
    {
        rt_kprintf("[KEY] task started\r\n");
    }


    /* 业务队列先初始化，再启动任务。 */
    result = Pump_Control_Init();
    if (result != RT_EOK)
    {
        rt_kprintf("[PUMP] init failed: %d\r\n", result);
        return;
    }

    /* 必须在 UserTask 创建前设置默认状态。 */
    CanTxApp_Init();

    User_i32CreateTask();

#if USER_UART_COMPILE_SWITCH
    UserUart_vTaskInit();
#endif

    result = Can_TaskInit();
    if (result != RT_EOK)
    {
        rt_kprintf("[CAN] startup failed: %d\r\n", result);
        return;
    }

    CanTxApp_Start();

    rt_kprintf("[PERIODIC] enabled\r\n");

    UserUart5_Init(115200);
}

void shmem_Task(void *pvParameters)
{
    while (1)
    {
        rt_thread_mdelay(5000);

        ShareMemory_SendActionInstructionImm(0, SET_MOVE_X_CODE, 0x1F, 100, 0, 0, 0);
        rt_kprintf("setMove x.\r\n");

        rt_thread_mdelay(5000);

        ShareMemory_SendActionInstructionImm(0, SET_MOVE_Y_CODE, 0x1F, 300, 0, 0, 0);
        rt_kprintf("setMove y.\r\n");

        rt_thread_mdelay(5000);
        ShareMemory_SendActionInstructionTwoPara(0, SET_MOVE_CODE, 0x1F, SOURCE1IMM_SOURCE2IMM, 200, 200, 0, 0, 0);
        rt_kprintf("setMove x y.\r\n");
    }
}
