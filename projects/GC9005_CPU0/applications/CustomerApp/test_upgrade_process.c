/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-01-22     Administrator       the first version
 */
#include <rtthread.h>
#include <rtdevice.h>
#include "drv_common.h"

#include "UserInterface.h"
#include "gc90x_shmemmanage.h"
#include "ABdriver.h"
#include "csi_hal_driver_flash.h"

#if 0

typedef enum
{
    CPU1_STOP_START     = 0,
    CPU1_STOP_WAIT_ACK  = 1,
    CPU1_STOP_SUCCESS   = 2,
    UPGRADE_PROCESS     = 3,
} E_upgrade_uart_state;

uint8_t cpu1_stop_success_flag = 0;

static uint32_t setFlagValue(uint32_t flagAddr,uint32_t flag)
{
    if(flagAddr > 0xA0000000)
    {
        csi_hal_internal_flash_ClearWriteProtect();
        csi_hal_interal_flash_sector_erase(flagAddr);
        csi_hal_internal_flash_write(flagAddr, 4, (uint8_t*)&(flag));
        csi_hal_internal_flash_SetWriteProtect();
    }
    else
    {
        *(uint32_t*)(flagAddr) =  flag;
    }

    return flag;
}

static uint32_t getFlagValue(uint32_t flagAddr)
{
    uint32_t flag;

    if(flagAddr > 0xA0000000)
        csi_hal_internal_flash_read(flagAddr, 4, (uint8_t*)&(flag));
    else
        flag = *(uint32_t*)(flagAddr);

    return flag;
}

static void changeCpu0StartPart(void)
{
    rt_kprintf("changeCpu0StartPart \r\n");

    uint32_t Cpu0RunAddrFlag = getFlagValue(Cpu0RunAddrFlagAddr);

    if((Cpu0RunAddrFlag != APart) && (Cpu0RunAddrFlag != BPart))
    {
        setFlagValue(Cpu0RunAddrFlagAddr, APart);
    }
    else
    {
        Cpu0RunAddrFlag = (Cpu0RunAddrFlag == APart) ? BPart : APart;
        setFlagValue(Cpu0RunAddrFlagAddr, Cpu0RunAddrFlag);
    }

    setFlagValue(UpdateCpu0FlagAddr, 1);
}

static void changeCpu1StartPart(void)
{
    rt_kprintf("changeCpu1StartPart \r\n");

     uint32_t Cpu1RunAddrFlag = getFlagValue(Cpu1RunAddrFlagAddr);

    if((Cpu1RunAddrFlag != APart) && (Cpu1RunAddrFlag != BPart))
    {
        setFlagValue(Cpu1RunAddrFlagAddr, APart);
    }
    else
    {
        Cpu1RunAddrFlag = (Cpu1RunAddrFlag == APart) ? BPart : APart;
        setFlagValue(Cpu1RunAddrFlagAddr, Cpu1RunAddrFlag);
    }

    setFlagValue(UpdateCpu1FlagAddr, 1);
}

static void changeTexPart(void)
{
    rt_kprintf("changeTexPart \r\n");

    uint32_t AcfRunAddrFlag = getFlagValue(AcfRunAddrFlagAddr);

    if((AcfRunAddrFlag != APart) && (AcfRunAddrFlag != BPart))
    {
        setFlagValue(AcfRunAddrFlagAddr, APart);
    }
    else
    {
        AcfRunAddrFlag = (AcfRunAddrFlag == APart) ? BPart : APart;
        setFlagValue(AcfRunAddrFlagAddr, AcfRunAddrFlag);
    }

    setFlagValue(UpdateAcfFlagAddr, 1);
}

extern void Stop_KeepAlive(void);
static void upgrade_process_thread_entry(void *parameter)
{
    E_upgrade_uart_state upgrade_state = CPU1_STOP_START;
    SendValueType SendValue = {0};

    rt_thread_delay(2000);
    pUserInterface->set_value_to_num_reg(INIT_CPU0_TAG, 1);//寄存器3000赋值

    while (1)
    {
        switch (upgrade_state)
        {
            case CPU1_STOP_START:
                cpu1_stop_success_flag = 0;
                /* 1. Stop_KeepAlive */
                Stop_KeepAlive();
                /* 2. Send cpu1 suspend */
                pUserInterface->set_value_to_num_reg(UPGRADE_SHRAEMEM_TAG_ID, UPGRADE_SHRAEMEM_TAG_VALUE);
                upgrade_state = CPU1_STOP_WAIT_ACK;
                break;
            case CPU1_STOP_WAIT_ACK:
                if (cpu1_stop_success_flag == 1)
                {
                    upgrade_state = CPU1_STOP_SUCCESS;
                }
                break;
            case CPU1_STOP_SUCCESS:
                /* 1. cpu1 clk disable */
                //if cpu1 watch dog enabled, don't disable cpu1 clk, otherwise wdg0 will trigger system reset
                //*(volatile uint32_t*)(0x41001038) = 0x00;
                /* 2. flash init */
                csi_hal_internal_flash_init();
                rt_kprintf("csi_hal_internal_flash_init \n");
                upgrade_state  = UPGRADE_PROCESS;
                rt_kprintf("CPU1_STOP_SUCCESS \n");
                break;
            case UPGRADE_PROCESS:
                /* 1. process upgrade */
                /* 2. cpu1.bin upgrade example*/
//                changeCpu1StartPart();
//                rt_thread_delay(100);
//                HAL_RCC_SystemReset();
                break;
            default:
                break;
        }

        rt_thread_delay(100);
    }
}

#define THREAD_PRIORITY         16
#define THREAD_STACK_SIZE       4096
#define THREAD_TIMESLICE        5

rt_align(RT_ALIGN_SIZE)
static  rt_uint8_t          thread_stack[THREAD_STACK_SIZE];
static struct rt_thread     tid_upgrade_process;

int create_upgrade_porcess_tid(void)
{
    rt_thread_init(&tid_upgrade_process, "upgrade_process_task", upgrade_process_thread_entry, NULL, thread_stack,
            THREAD_STACK_SIZE, THREAD_PRIORITY, THREAD_TIMESLICE);
    rt_thread_startup(&tid_upgrade_process);

    return 0;
}

#if 0
int test_upgrade_process_impl(void)
{
    create_upgrade_porcess_tid();
}
INIT_APP_EXPORT(test_upgrade_process_impl);
#else
static int test_upgrade_process_impl(int argc, char *argv[])
{
    create_upgrade_porcess_tid();
    return 0;
}
MSH_CMD_EXPORT(test_upgrade_process_impl, upgrade process);

int hexCharToValue(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return 10 + (c - 'a');
    }
    if (c >= 'A' && c <= 'F') {
        return 10 + (c - 'A');
    }
    return -1;  // 无效的十六进制字符
}

int hexStringToData(const char* hexStr, uint32_t* result) {
    if (!hexStr || !result) {
        return -1;
    }

    if(hexStr[0] != '0' && hexStr[1] != 'x')
    {
        rt_kprintf("Hex data must start with 0x \n");
        return -1;
    }

    for (int i = 2; i < 10; i += 1) {
        if (hexStr[i] == ' ' || hexStr[i] == '\t' || hexStr[i] == '\n' || hexStr[i] == '\0')
        {
            return 0;
        }

        int val = hexCharToValue(hexStr[i]);
        if (val == -1) {
            rt_kprintf("error char '%c' is not valid hex char\n", hexStr[i]);
            return -1;
        }

        *result <<= 4;
        *result |= val;
    }

    return 0;
}


static int nor_flash_erase(int argc, char *argv[])
{
    if(argc != 3) return 0;

    uint32_t eraseStartAddr = 0;
    uint32_t size = 0;

    int ret = hexStringToData(argv[1], &eraseStartAddr);
    rt_kprintf("erase start addr %X \n", eraseStartAddr);
    if(ret < 0)
    {
        return 0;
    }
    hexStringToData(argv[2], &size);
    rt_kprintf("erase size %X \n", size);
    if(ret < 0)
    {
        return 0;
    }

    /* Calculate number of sector. */
    uint32_t EraseOfSector = size / 4096;
    if(size % 4096)
        EraseOfSector++;

    /*Erase Upgrade Flash*/
    csi_hal_internal_flash_ClearWriteProtect();
    for(int i=0; i<EraseOfSector; i++)
    {
        csi_hal_interal_flash_sector_erase(eraseStartAddr + i * 4096);
    }
    csi_hal_internal_flash_SetWriteProtect();

    return 0;
}
MSH_CMD_EXPORT(nor_flash_erase, erase nor flash space);

static int test_change_part(int argc, char *argv[])
{
    if(2 != argc) return 0;

    if(0 == rt_strcmp(argv[1], "cpu0"))
    {
        changeCpu0StartPart();
        rt_thread_delay(100);
        HAL_RCC_SystemReset();
    }

    if(0 == rt_strcmp(argv[1], "cpu1"))
    {
        changeCpu1StartPart();
        rt_thread_delay(100);
        HAL_RCC_SystemReset();
    }

    if(0 == rt_strcmp(argv[1], "tex"))
    {
        changeTexPart();
        rt_thread_delay(100);
        HAL_RCC_SystemReset();
    }

    return 0;
}
MSH_CMD_EXPORT(test_change_part, change part);
#endif

#endif
