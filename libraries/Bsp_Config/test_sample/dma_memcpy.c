/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-22     huyt       the first version
 */
#include <gc90xx_hal.h>
#ifdef SYSTEM_RTTHREAD
#include <rtthread.h>
#include <rtdevice.h>
#include "drv_common.h"
#endif /* SYSTEM_RTTHREAD */


#if(defined BSP_CONFIG_CHIP_GC9005 && defined SYSTEM_RTTHREAD)

static DMA_HandleTypeDef hdma0;
static rt_event_t evt0;
struct rt_mutex mutex0;

static DMA_HandleTypeDef hdma1;
static rt_event_t evt1;
struct rt_mutex mutex1;
void DMA_XferCpltCallback(struct __DMA_HandleTypeDef * hdma)
{
    if(hdma == &hdma0) {
        rt_event_send(evt0, 0x01);
    } else if(hdma == &hdma1) {
        rt_event_send(evt1, 0x01);
    }
}
int test_bsp_dma_init(void)
{
    hdma0.Instance = DMA;
    HAL_DMA_StructInit(&(hdma0.Init));
    hdma0.Init.mChannel = DMA_CHANNEL0;
    hdma0.Init.mS_Address = 0;/*!< Specifies Destination Address.        */
    hdma0.Init.mD_Address = 0;/*!< Specifies Source Address.             */
    hdma0.Init.mBlockSize = 0;/*!<[1 ~ 1024]                             */
    hdma0.Init.mS_TransferWidth = DMA_TR_WIDTH_32bits;
    hdma0.Init.mD_TransferWidth = DMA_TR_WIDTH_32bits;
    hdma0.Init.mS_BurstTransactionLen = DMA_DATA_ITEMS_4;
    hdma0.Init.mD_BurstTransactionLen = DMA_DATA_ITEMS_4;
    hdma0.Init.mSBurstLength = 0;
    hdma0.Init.mDBurstLength = 0;/*!< [0 ~ DMAX_CHx_MAX_AMBA_BURST_LENGTH]*/
    hdma0.Init.mSBurstLength_EN = DMA_ENABLE;
    hdma0.Init.mDBurstLength_EN = DMA_ENABLE;
    hdma0.Init.mS_AddrInc = DMA_INCREMENTAL;
    hdma0.Init.mD_AddrInc = DMA_INCREMENTAL;
    hdma0.Init.mNonPostedLastWrite_EN = DMA_DISABLE;
    hdma0.Init.mChannelPriority = 0;
    hdma0.Init.mTransferType_FlowControl = DMA_TT_MEM_TO_MEM_DMAC;
    hdma0.Init.mS_Peripheral = DMA_HS_MEMORY;
    hdma0.Init.mD_Peripheral = DMA_HS_MEMORY;
    hdma0.Init.mS_OutstandingRequestLimit = 1;
    hdma0.Init.mD_OutstandingRequestLimit = 1;
    hdma0.Init.mEnable = DMA_DISABLE;
    __HAL_DMA_CHX_DISABLE_IT(&hdma0, DMA_CH_INT_ALL);
    __HAL_DMA_CHX_ENABLE_IT(&hdma0, DMA_CH_INT_DMA_TFR_DONE);
    HAL_DMA_Init(&hdma0);
    hdma0.XferCpltCallback = DMA_XferCpltCallback;
    rt_dma_node_register(&hdma0);

    evt0 = rt_event_create("evt0", RT_IPC_FLAG_PRIO);
    rt_mutex_init(&mutex0, "mutex0", RT_IPC_FLAG_PRIO);




    hdma1.Instance = DMA;
    HAL_DMA_StructInit(&(hdma1.Init));
    hdma1.Init.mChannel = DMA_CHANNEL1;
    hdma1.Init.mS_Address = 0;/*!< Specifies Destination Address.        */
    hdma1.Init.mD_Address = 0;/*!< Specifies Source Address.             */
    hdma1.Init.mBlockSize = 0;/*!<[1 ~ 1024]                             */
    hdma1.Init.mS_TransferWidth = DMA_TR_WIDTH_32bits;
    hdma1.Init.mD_TransferWidth = DMA_TR_WIDTH_32bits;
    hdma1.Init.mS_BurstTransactionLen = DMA_DATA_ITEMS_4;
    hdma1.Init.mD_BurstTransactionLen = DMA_DATA_ITEMS_4;
    hdma1.Init.mSBurstLength = 0;
    hdma1.Init.mDBurstLength = 0;/*!< [0 ~ DMAX_CHx_MAX_AMBA_BURST_LENGTH]*/
    hdma1.Init.mSBurstLength_EN = DMA_ENABLE;
    hdma1.Init.mDBurstLength_EN = DMA_ENABLE;
    hdma1.Init.mS_AddrInc = DMA_INCREMENTAL;
    hdma1.Init.mD_AddrInc = DMA_INCREMENTAL;
    hdma1.Init.mNonPostedLastWrite_EN = DMA_DISABLE;
    hdma1.Init.mChannelPriority = 1;
    hdma1.Init.mTransferType_FlowControl = DMA_TT_MEM_TO_MEM_DMAC;
    hdma1.Init.mS_Peripheral = DMA_HS_MEMORY;
    hdma1.Init.mD_Peripheral = DMA_HS_MEMORY;
    hdma1.Init.mS_OutstandingRequestLimit = 1;
    hdma1.Init.mD_OutstandingRequestLimit = 1;
    hdma1.Init.mEnable = DMA_DISABLE;
    __HAL_DMA_CHX_DISABLE_IT(&hdma1, DMA_CH_INT_ALL);
    __HAL_DMA_CHX_ENABLE_IT(&hdma1, DMA_CH_INT_DMA_TFR_DONE);
    HAL_DMA_Init(&hdma1);
    hdma1.XferCpltCallback = DMA_XferCpltCallback;
    rt_dma_node_register(&hdma1);

    evt1 = rt_event_create("evt1", RT_IPC_FLAG_PRIO);
    rt_mutex_init(&mutex1, "mutex1", RT_IPC_FLAG_PRIO);
    return 0;
}
#ifdef SYSTEM_RTTHREAD
INIT_COMPONENT_EXPORT(test_bsp_dma_init);
#endif /* SYSTEM_RTTHREAD */

void dma_memcpy(void *dst, void *src, uint32_t len)
{
    uint32_t recved = 0;
    rt_mutex_take(&mutex0, RT_WAITING_FOREVER);
    HAL_DMA_Start_IT(&hdma0, (uint32_t)src, (uint32_t)dst, len/4);
    rt_event_recv(evt0, 0xffffffff, RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR, RT_WAITING_FOREVER, &recved);
    rt_mutex_release(&mutex0);
}
void dma1_memcpy(void *dst, void *src, uint32_t len)
{
    uint32_t recved = 0;
    rt_mutex_take(&mutex1, RT_WAITING_FOREVER);
    HAL_DMA_Start_IT(&hdma1, (uint32_t)src, (uint32_t)dst, len/4);
    rt_event_recv(evt1, 0xffffffff, RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR, RT_WAITING_FOREVER, &recved);
    rt_mutex_release(&mutex1);
}
static void test_task0(void *param)
{
    uint32_t *buff_src = rt_malloc_align(1024, 64);
    uint32_t *buff_dst =  rt_malloc_align(1024, 64);
    uint32_t count = 0;
    while(1) {
        for (int i = 0; i < 256; ++i) {
            buff_src[i] = i*4+0x20250000;
            buff_dst[i] = 0;
        }
        dma_memcpy(buff_dst, buff_src, 1024);

        for (int i = 0; i < 256; ++i) {
            if(buff_dst[i] != buff_src[i]) {
                rt_kprintf("%d: buff_src0[%d]:0x%08X\n", count, i, buff_src[i]);
                rt_kprintf("%d: buff_dst0[%d]:0x%08X\n", count, i, buff_dst[i]);
                break;
            }
        }
        count++;
        if((count % 1000) == 0) {
            rt_kprintf("dma copy success, count0:%d\n", count);
        }
    }
    rt_free_align(buff_src);
    rt_free_align(buff_dst);
}
static void test_task1(void *param)
{
    uint32_t *buff_src = rt_malloc_align(1024, 64);
    uint32_t *buff_dst =  rt_malloc_align(1024, 64);
    uint32_t count = 0;
    while(1) {
        for (int i = 0; i < 256; ++i) {
            buff_src[i] = i*3+0x20250000;
            buff_dst[i] = 0;
        }
        dma1_memcpy(buff_dst, buff_src, 1024);

        for (int i = 0; i < 256; ++i) {
            if(buff_dst[i] != buff_src[i]) {
                rt_kprintf("%d: buff_src1[%d]:0x%08X\n", count, i, buff_src[i]);
                rt_kprintf("%d: buff_dst1[%d]:0x%08X\n", count, i, buff_dst[i]);
                break;
            }
        }
        count++;
        if((count % 1000) == 0) {
            rt_kprintf("dma copy success, count1:%d\n", count);
        }
    }
    rt_free_align(buff_src);
    rt_free_align(buff_dst);
}
int test_bsp_dma(int argc, char *argv[])
{
    static char task_flag = 0;
    if(task_flag == 0) {
        task_flag = 1;
        rt_thread_t th = rt_thread_create("task0", test_task0, NULL, 4096, 19, 25);
        if (th) {
            rt_thread_startup(th);
        }
        th = rt_thread_create("task1", test_task1, NULL, 4096, 19, 25);
        if (th) {
            rt_thread_startup(th);
        }
    }
    return 0;
}
MSH_CMD_EXPORT(test_bsp_dma, bsp test dma);
#endif /* BSP_CONFIG_CHIP_GC9005 && SYSTEM_RTTHREAD */
