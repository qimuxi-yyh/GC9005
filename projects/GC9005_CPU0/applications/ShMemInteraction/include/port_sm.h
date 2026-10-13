/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-07-08     huyt       the first version
 */
#ifndef __PORT_H264DEC_H__
#define __PORT_H264DEC_H__


#define MQ_INDEX                    0
enum sm_cmd_type{
    SM_CMD_SET_RATE     = 0x72617465,   //"rate"
    SM_CMD_PUSH_H264    = 0x68323634,   //"h264"
    SM_CMD_H264_STOP    = 0x73746F70,   //"stop"
    SM_CMD_GET_DRV_BIN  = 0x47444200,   //"GDB0"
    SM_CMD_SET_QR_STR   = 0x53515253,   //"SQRS"
};

enum sm_addr_type{
    SM_ADDR_NO_CARE         = 0x00,
    SM_ADDR_GLOBAL_FLAG     = 0x01,
    SM_ADDR_MALLOC_FLAG     = 0x02,
    SM_ADDR_HEAP_ALLOC_FLAG = 0x04,
};

#ifndef MIRACAST_DATA_QUE_COUNT
#define MIRACAST_DATA_QUE_COUNT     2
#endif /* MIRACAST_DATA_QUE_COUNT */

int ShareMemoryHandshake(void);

void port_sm_h264dec_send_pool(void *addr, uint32_t size, uint32_t flag);
void port_sm_h264dec_setframerate(uint32_t rate);
void port_sm_h264dec_start(void);
void port_sm_h264dec_stop(void);
void port_sm_h264dec_wait_fifo_not_full(void);
void port_sm_set_qr_code(char *qr_string, uint32_t flag);

void dma_memcopy(uint32_t dst, uint32_t src, uint32_t len);

#endif /* __PORT_H264DEC_H__ */
