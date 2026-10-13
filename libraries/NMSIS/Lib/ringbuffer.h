/*
 * Copyright (C) 2017-2019 Alibaba Group Holding Limited
 */

/******************************************************************************
* @file     ringbuffer.h
* @brief    header file for ringbuffer Driver
* @version  V1.0
* @date     August 15.  2019
******************************************************************************/
#ifndef _RING_BUFFER_H_
#define _RING_BUFFER_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "stdint.h"
#include <stdbool.h>

#include <malloc.h>
#define ALIGN_DOWN(size, align)     ((size) & ~((align) - 1))
#define ALIGN_SIZE                  4
#define ring_malloc                 rt_malloc
#define ring_malloc_align           rt_malloc_align
#define ring_free                   rt_free
#define ring_free_align             rt_free_align
#define RB_MEMCPY                   rt_memcpy

typedef struct ringbuffer {
    uint8_t *buffer;
    uint32_t size;
    uint32_t write;
    uint32_t read;
    uint32_t data_len;
    uint32_t flag;
} ringbuffer_t;

struct ringbuffer* ringbuffer_create(uint32_t size);
void ringbuffer_init(struct ringbuffer* rb, uint8_t* buff, uint32_t size);
void ringbuffer_destroy(struct ringbuffer *rb);
void ringbuffer_reset(ringbuffer_t *fifo);
uint32_t ringbuffer_len(ringbuffer_t *fifo);
uint32_t ringbuffer_avail(ringbuffer_t *fifo);
bool ringbuffer_is_empty(ringbuffer_t *fifo);
bool ringbuffer_is_full(ringbuffer_t *fifo);
void ringbuffer_set_flag(ringbuffer_t *fifo, uint32_t flag);

/*write to ringbuffer*/
uint32_t ringbuffer_in(ringbuffer_t *fifo, const void *in, uint32_t len);

/*read to ringbuffer*/
uint32_t ringbuffer_out(ringbuffer_t *fifo, void *out, uint32_t len);
uint32_t ringbuffer_out_check(ringbuffer_t *fifo, void *out, uint32_t len);
void     ringbuffer_out_enter(ringbuffer_t *fifo, uint32_t len);
uint32_t ringbuffer_out_addr(ringbuffer_t *fifo, void *outaddr, uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* _RING_BUFFER_H_ */
