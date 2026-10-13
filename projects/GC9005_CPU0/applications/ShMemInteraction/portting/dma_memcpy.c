/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-08-15     huyt       the first version
 */
#include <rtthread.h>
#include <rtdevice.h>
#include "drv_common.h"

#define DBG_TAG     "dma"
#define DBG_LVL     DBG_WARNING
#include <rtdbg.h>

#define MEM_COPY_DMA_USE_IT                    1
#define EVENT_FLAG_DMA_TX_CPLT    (1 << 0)

static DMA_HandleTypeDef dma_handle;
static rt_event_t evt_dma = RT_NULL;

#if MEM_COPY_DMA_USE_IT
void User_DMA_TxCpltCallback(DMA_HandleTypeDef *hdma)
{
    rt_event_send(evt_dma, EVENT_FLAG_DMA_TX_CPLT);
}
#endif

uint32_t dma_cal_block_size(DMA_HandleTypeDef *hdma, uint32_t length, uint32_t *len_trans)
{
    uint32_t block_size;
    uint32_t trans_width;// bytes

    for (int i = DMA_TR_WIDTH_32bits; i >= 0; i--) {
        trans_width = 0x1 << i;
        if(length >= (trans_width)*DMA_MAX_VALUE_OF_BLOCK_SIZE) {
            hdma->Init.mS_TransferWidth = i;
            hdma->Init.mD_TransferWidth = i;
            hdma->Init.mUseOptimalSolution = DMA_OP_User;
            block_size = length/trans_width;
            if(block_size > DMA_MAX_VALUE_OF_BLOCK_SIZE)
                block_size = DMA_MAX_VALUE_OF_BLOCK_SIZE;
            *len_trans = block_size*trans_width;
            return block_size;
        }
    }
    hdma->Init.mUseOptimalSolution = DMA_OP_AutoCal;
    block_size = (length > DMA_MAX_VALUE_OF_BLOCK_SIZE ? DMA_MAX_VALUE_OF_BLOCK_SIZE : length);
    *len_trans = block_size;
    return block_size;
}

void dma_memcopy(uint32_t dst, uint32_t src, uint32_t len)
{
    uint32_t recved;
    uint32_t block_size;
    uint32_t len_trans;
    uint32_t offset = 0;
    uint32_t rema_dst = dst % 4;
    uint32_t rema_src = src % 4;
    if(rema_dst > 0 && rema_dst == rema_src)
    {
        rema_dst = 4 - rema_dst;
        len_trans = (len > rema_dst ? rema_dst : len);
        rt_memcpy((void *)(dst + offset), (void *)(src + offset), len_trans);
        len -= len_trans;
        offset += len_trans;
    }
    while(len)
    {
#if 1
        if(len >= 4096 && rema_dst == rema_src) {
            block_size = dma_cal_block_size(&dma_handle, len, &len_trans);
            LOG_D("len:%d, block_size:%d, len_trans:%d", len, block_size, len_trans);
            HAL_DMA_Start_IT(&dma_handle, src + offset, dst + offset, block_size);
            rt_event_recv(evt_dma, EVENT_FLAG_DMA_TX_CPLT, RT_EVENT_FLAG_AND | RT_EVENT_FLAG_CLEAR, RT_WAITING_FOREVER, &recved);
            len -= len_trans;
            offset += len_trans;
        } else {
            rt_memcpy((void *)(dst + offset), (void *)(src + offset), len);
            len = 0;
        }
#else
        if(len >= DMA_MAX_VALUE_OF_BLOCK_SIZE)
        {
            *(volatile uint32_t *)(GPIOC_BASE + 4*25) = 1;
#if MEM_COPY_DMA_USE_IT
            HAL_DMA_Start_IT(&dma_handle, src + offset, dst + offset, DMA_MAX_VALUE_OF_BLOCK_SIZE);
#else
            HAL_DMA_Start(&dma_handle, src + offset, dst + offset, DMA_MAX_VALUE_OF_BLOCK_SIZE);
#endif
            len -= DMA_MAX_VALUE_OF_BLOCK_SIZE;
            offset += DMA_MAX_VALUE_OF_BLOCK_SIZE;
        }
        else
        {
#if MEM_COPY_DMA_USE_IT
            HAL_DMA_Start_IT(&dma_handle, src + offset, dst + offset, len);
#else
            HAL_DMA_Start(&dma_handle, src + offset, dst + offset, len);
#endif
            len = 0;
        }

#if MEM_COPY_DMA_USE_IT
        rt_event_recv(evt_dma, EVENT_FLAG_DMA_TX_CPLT, RT_EVENT_FLAG_AND | RT_EVENT_FLAG_CLEAR, RT_WAITING_FOREVER, &recved);
        *(volatile uint32_t *)(GPIOC_BASE + 4*25) = 0;
#else
        while(__HAL_DMA_CHX_IS_ENABLE(&dma_handle));
#endif

#endif
    }
}

static int dma_memcopy_init(void)
{
    dma_handle.Instance = DMA;
    HAL_DMA_StructInit(&(dma_handle.Init));
    dma_handle.Init.mChannel = DMA_CHANNEL0;
    dma_handle.Init.mS_Address = 0;/*!< Specifies Destination Address.        */
    dma_handle.Init.mD_Address = 0;/*!< Specifies Source Address.             */
    dma_handle.Init.mBlockSize = 0;/*!<[1 ~ 1024]                             */
    dma_handle.Init.mS_TransferWidth = DMA_TR_WIDTH_32bits;
    dma_handle.Init.mD_TransferWidth = DMA_TR_WIDTH_32bits;
    dma_handle.Init.mS_BurstTransactionLen = DMA_DATA_ITEMS_16;
    dma_handle.Init.mD_BurstTransactionLen = DMA_DATA_ITEMS_16;
    dma_handle.Init.mSBurstLength = DMA_DATA_ITEMS_16;
    dma_handle.Init.mDBurstLength = DMA_DATA_ITEMS_16;//DMAX_CHx_MAX_AMBA_BURST_LENGTH
    dma_handle.Init.mSBurstLength_EN = DMA_ENABLE;
    dma_handle.Init.mDBurstLength_EN = DMA_ENABLE;
    dma_handle.Init.mS_AddrInc = DMA_INCREMENTAL;
    dma_handle.Init.mD_AddrInc = DMA_INCREMENTAL;
    dma_handle.Init.mNonPostedLastWrite_EN = DMA_DISABLE;
    dma_handle.Init.mChannelPriority = DMA_MAX_CHANNEL_PRIORITY;
    dma_handle.Init.mTransferType_FlowControl = DMA_TT_MEM_TO_MEM_DMAC;
    dma_handle.Init.mS_Peripheral = DMA_HS_MEMORY;
    dma_handle.Init.mD_Peripheral = DMA_HS_MEMORY;
    dma_handle.Init.mS_OutstandingRequestLimit = 1;
    dma_handle.Init.mD_OutstandingRequestLimit = 1;
    dma_handle.Init.mEnable = DMA_DISABLE;
    dma_handle.Init.mUseOptimalSolution = DMA_OP_AutoCal;
    HAL_DMA_Init(&dma_handle);
#if MEM_COPY_DMA_USE_IT
    HAL_DMA_RegisterCallback(&dma_handle, HAL_DMA_XFER_CPLT_CB_ID, User_DMA_TxCpltCallback);
    rt_dma_node_register(&dma_handle);

    evt_dma = rt_event_create("dmacvt", RT_IPC_FLAG_PRIO);
    if (evt_dma == RT_NULL)
    {
        LOG_E("create h264StreamCopy event failed.");
    }
#endif
    return 0;
}
INIT_DEVICE_EXPORT(dma_memcopy_init);

#if 0
#define TEST_LENGTH         (8*1024)
rt_align(4) char src0[TEST_LENGTH];
rt_align(4) char dst0[TEST_LENGTH];
rt_align(64) char src1[TEST_LENGTH];
rt_align(64) char dst1[TEST_LENGTH];
int dma_test(int argc, char *argv[])
{
//    char *src = rt_malloc_align(TEST_LENGTH, 64);
//    char *dst = rt_malloc_align(TEST_LENGTH, 64);
//    if(src == NULL || dst == NULL) {
//        while(1);
//    }
    uint8_t *src = NULL;
    uint8_t *dst = NULL;
    rt_kprintf("src0:0x%08X\n", src0);
    rt_kprintf("dst0:0x%08X\n", dst0);
    rt_kprintf("src1:0x%08X\n", src1);
    rt_kprintf("dst1:0x%08X\n", dst1);
    *(volatile uint32_t *)(GPIOC_BASE + 4*25) = 1;
    src = (uint8_t *)(((uint32_t)src0 & 0xFFFFFFF0) + 0x14);
    dst = (uint8_t *)(((uint32_t)dst0 & 0xFFFFFFF0) + 0x14);
    dma_memcopy((uint32_t)dst, (uint32_t)src, TEST_LENGTH/2);
    *(volatile uint32_t *)(GPIOC_BASE + 4*25) = 0;

    *(volatile uint32_t *)(GPIOC_BASE + 4*25) = 1;
    dma_memcopy((uint32_t)dst1, (uint32_t)src1, TEST_LENGTH/2);
    *(volatile uint32_t *)(GPIOC_BASE + 4*25) = 0;
//    rt_free_align(src);
//    rt_free_align(dst);


//    *(volatile uint32_t *)(GPIOC_BASE + 4*25) = 1;
//    rt_memcpy(dst0, src0, TEST_LENGTH);
//    *(volatile uint32_t *)(GPIOC_BASE + 4*25) = 0;
    return 0;
}
MSH_CMD_EXPORT(dma_test, dma test);
#endif
