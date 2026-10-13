#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include "ringbuffer.h"
#include "gc90xx.h"
#include "drv_common.h"


#define min(a, b)  (((a) < (b)) ? (a) : (b))
#define RB_RB_MEMCPY_USE_DMA   0U
#define RINGBUFF_ALIGN  CACHE_LINE_SIZE

#if (defined RB_RB_MEMCPY_USE_DMA && RB_RB_MEMCPY_USE_DMA == 1U)
#ifdef RB_MEMCPY
#undef RB_MEMCPY
#define RB_MEMCPY dma_memcpy
#else
#define RB_MEMCPY dma_memcpy
#endif

#define DMA_COPY_SIZE_MAX   1024


static DMA_HandleTypeDef rb_hdma;
static rt_event_t evt_rb;
struct rt_mutex mutex_rb;
void rb_XferCpltCallback(struct __DMA_HandleTypeDef * hdma)
{
    rt_event_send(evt_rb, 0x01);
}
void dma_config(void)
{
    rb_hdma.Instance = DMA;
    HAL_DMA_StructInit(&(rb_hdma.Init));
    rb_hdma.Init.mChannel = DMA_CHANNEL7;
    rb_hdma.Init.mS_Address = 0;/*!< Specifies Destination Address.        */
    rb_hdma.Init.mD_Address = 0;/*!< Specifies Source Address.             */
    rb_hdma.Init.mBlockSize = 0;/*!<[1 ~ 1024]                             */
    rb_hdma.Init.mS_TransferWidth = DMA_TR_WIDTH_32bits;
    rb_hdma.Init.mD_TransferWidth = DMA_TR_WIDTH_32bits;
    rb_hdma.Init.mS_BurstTransactionLen = DMA_DATA_ITEMS_4;
    rb_hdma.Init.mD_BurstTransactionLen = DMA_DATA_ITEMS_4;
    rb_hdma.Init.mSBurstLength = 0;
    rb_hdma.Init.mDBurstLength = 0;/*!< [0 ~ DMAX_CHx_MAX_AMBA_BURST_LENGTH]*/
    rb_hdma.Init.mSBurstLength_EN = DMA_ENABLE;
    rb_hdma.Init.mDBurstLength_EN = DMA_ENABLE;
    rb_hdma.Init.mS_AddrInc = DMA_INCREMENTAL;
    rb_hdma.Init.mD_AddrInc = DMA_INCREMENTAL;
    rb_hdma.Init.mNonPostedLastWrite_EN = DMA_DISABLE;
    rb_hdma.Init.mChannelPriority = DMA_MAX_CHANNEL_PRIORITY;
    rb_hdma.Init.mTransferType_FlowControl = DMA_TT_MEM_TO_MEM_DMAC;
    rb_hdma.Init.mS_Peripheral = DMA_HS_MEMORY;
    rb_hdma.Init.mD_Peripheral = DMA_HS_MEMORY;
    rb_hdma.Init.mS_OutstandingRequestLimit = 1;
    rb_hdma.Init.mD_OutstandingRequestLimit = 1;
    rb_hdma.Init.mEnable = DMA_DISABLE;
    __HAL_DMA_CHX_DISABLE_IT(&rb_hdma, DMA_CH_INT_ALL);
    __HAL_DMA_CHX_ENABLE_IT(&rb_hdma, DMA_CH_INT_DMA_TFR_DONE);
    HAL_DMA_Init(&rb_hdma);
    rb_hdma.XferCpltCallback = rb_XferCpltCallback;
    rt_dma_node_register(&rb_hdma);
    evt_rb = rt_event_create("evtrb", RT_IPC_FLAG_PRIO);
    RT_ASSERT(evt_rb != NULL);
    rt_mutex_init(&mutex_rb, "mutrb", RT_IPC_FLAG_PRIO);
}
void dma_memcpy(void *dst, void *src, uint32_t len)
{
    uint32_t recved = 0;
    rt_mutex_take(&mutex_rb, RT_WAITING_FOREVER);
    HAL_DMA_Start_IT(&rb_hdma, (uint32_t)src, (uint32_t)dst, len);
    rt_event_recv(evt_rb, 0xffffffff, RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR, RT_WAITING_FOREVER, &recved);
    rt_mutex_release(&mutex_rb);
}
#endif
struct ringbuffer* ringbuffer_create(uint32_t size)
{
    struct ringbuffer *rb = NULL;
    uint8_t *pool;

	if(size == 0)
        goto exit;

    size = ALIGN_DOWN(size, ALIGN_SIZE);

    rb = (struct ringbuffer *)ring_malloc(sizeof(struct ringbuffer));
    if (rb == NULL)
        goto exit;

    uint32_t size_malloc = size % RINGBUFF_ALIGN;
    if(size_malloc == 0)
    {
        size_malloc = size;
    } else {
        size_malloc = size - size_malloc + RINGBUFF_ALIGN;
    }
    pool = (uint8_t *)ring_malloc_align(size_malloc, RINGBUFF_ALIGN);
    if (pool == NULL)
    {
        ring_free(rb);
        rb = NULL;
        goto exit;
    }
    rb->buffer = pool;
    rb->size = size;
    ringbuffer_reset(rb);
#if (defined RB_RB_MEMCPY_USE_DMA && RB_RB_MEMCPY_USE_DMA == 1U)
    dma_config();
#endif
exit:
    return rb;
}
void ringbuffer_init(struct ringbuffer* rb, uint8_t* buff, uint32_t size)
{
    rb->buffer = buff;
    rb->size = size;
    ringbuffer_reset(rb);
#if (defined RB_RB_MEMCPY_USE_DMA && RB_RB_MEMCPY_USE_DMA == 1U)
    dma_config();
#endif
}
void ringbuffer_destroy(struct ringbuffer *rb)
{
    if(rb == NULL)
        return;
    if(rb->buffer)
        ring_free_align(rb->buffer);
    ring_free(rb);
}
/**
  * \brief  Removes the entire FIFO contents.
  * \param  [in] fifo: The fifo to be emptied.
  * \return None.
  */
void ringbuffer_reset(ringbuffer_t *fifo)
{
    fifo->write = fifo->read = 0;
    fifo->data_len = 0;
    fifo->flag = 0;
}

/**
  * \brief  Returns the size of the FIFO in bytes.
  * \param  [in] fifo: The fifo to be used.
  * \return The size of the FIFO.
  */
static inline uint32_t ringbuffer_size(ringbuffer_t *fifo)
{
    return fifo->size;
}

/**
  * \brief  Returns the number of used bytes in the FIFO.
  * \param  [in] fifo: The fifo to be used.
  * \return The number of used bytes.
  */
uint32_t ringbuffer_len(ringbuffer_t *fifo)
{
    return fifo->data_len;
}

/**
  * \brief  Returns the number of bytes available in the FIFO.
  * \param  [in] fifo: The fifo to be used.
  * \return The number of bytes available.
  */
uint32_t ringbuffer_avail(ringbuffer_t *fifo)
{
    return ringbuffer_size(fifo) - ringbuffer_len(fifo);
}

/**
  * \brief  Is the FIFO empty?
  * \param  [in] fifo: The fifo to be used.
  * \retval true:      Yes.
  * \retval false:     No.
  */
bool ringbuffer_is_empty(ringbuffer_t *fifo)
{
    return ringbuffer_len(fifo) == 0;
}

/**
  * \brief  Is the FIFO full?
  * \param  [in] fifo: The fifo to be used.
  * \retval true:      Yes.
  * \retval false:     No.
  */
bool ringbuffer_is_full(ringbuffer_t *fifo)
{
    return ringbuffer_avail(fifo) == 0;
}

void ringbuffer_set_flag(ringbuffer_t *fifo, uint32_t flag)
{
    fifo->flag = flag;
}
/**
  * \brief  Puts some data into the FIFO.
  * \param  [in] fifo: The fifo to be used.
  * \param  [in] in:   The data to be added.
  * \param  [in] len:  The length of the data to be added.
  * \return The number of bytes copied.
  * \note   This function copies at most @len bytes from the @in into
  *         the FIFO depending on the free space, and returns the number
  *         of bytes copied.
  */
uint32_t ringbuffer_in(ringbuffer_t *fifo, const void *datptr, uint32_t len)
{
    uint32_t writelen = 0, tmplen = 0;

    if(ringbuffer_is_full(fifo))
        return 0;

    tmplen = fifo->size - fifo->data_len;
    writelen = tmplen > len ? len : tmplen;
//    writelen = writelen > DMA_COPY_SIZE_MAX ? DMA_COPY_SIZE_MAX : writelen;

    if(fifo->write < fifo->read) {
        RB_MEMCPY((void*)&fifo->buffer[fifo->write], (void*)datptr, writelen);
    } else {
        tmplen = fifo->size - fifo->write;
        if(writelen <= tmplen) {
            RB_MEMCPY((void*)&fifo->buffer[fifo->write], (void*)datptr, writelen);
        } else {
            RB_MEMCPY((void*)&fifo->buffer[fifo->write], (void*)datptr, tmplen);
            RB_MEMCPY((void*)fifo->buffer, (uint8_t*)datptr + tmplen, writelen - tmplen);
        }
    }

    fifo->write = (fifo->write + writelen) % fifo->size;
    fifo->data_len += writelen;

    return writelen;
}

/**
  * \brief  Gets some data from the FIFO.
  * \param  [in] fifo: The fifo to be used.
  * \param  [in] out:  Where the data must be copied.
  * \param  [in] len:  The size of the destination buffer.
  * \return The number of copied bytes.
  * \note   This function copies at most @len bytes from the FIFO into
  *         the @out and returns the number of copied bytes.
  */
uint32_t ringbuffer_out(ringbuffer_t *fifo, void *outbuf, uint32_t len)
{
    uint32_t readlen = 0, tmplen = 0;
    if(ringbuffer_is_empty(fifo))
        return 0;

    readlen = len > fifo->data_len ? fifo->data_len : len;
    tmplen = fifo->size - fifo->read;

    if(NULL != outbuf) {
        if(readlen <= tmplen) {
            RB_MEMCPY((void*)outbuf, (void*)&fifo->buffer[fifo->read], readlen);
        } else {
            RB_MEMCPY((void*)outbuf, (void*)&fifo->buffer[fifo->read], tmplen);
            RB_MEMCPY((uint8_t*)outbuf + tmplen, (void*)fifo->buffer, readlen - tmplen);
        }
    }

    fifo->read = (fifo->read + readlen) % fifo->size;
    fifo->data_len -= readlen;

    return readlen;
}
uint32_t ringbuffer_out_check(ringbuffer_t *fifo, void *outbuf, uint32_t len)
{
    uint32_t readlen = 0, tmplen = 0;
    if(ringbuffer_is_empty(fifo))
        return 0;

    readlen = len > fifo->data_len ? fifo->data_len : len;
    tmplen = fifo->size - fifo->read;

    if(NULL != outbuf) {
        if(readlen <= tmplen) {
            RB_MEMCPY((void*)outbuf, (void*)&fifo->buffer[fifo->read], readlen);
        } else {
            RB_MEMCPY((void*)outbuf, (void*)&fifo->buffer[fifo->read], tmplen);
            RB_MEMCPY((uint8_t*)outbuf + tmplen, (void*)fifo->buffer, readlen - tmplen);
        }
    }

    return readlen;
}
void ringbuffer_out_enter(ringbuffer_t *fifo, uint32_t len)
{

    fifo->read = (fifo->read + len) % fifo->size;
    fifo->data_len -= len;
}

uint32_t ringbuffer_out_addr(ringbuffer_t *fifo, void *outaddr, uint32_t len)
{
    uint32_t readlen = 0, tmplen = 0;
    if(ringbuffer_is_empty(fifo))
        return 0;

    readlen = len > fifo->data_len ? fifo->data_len : len;
    tmplen = fifo->size - fifo->read;

    if(NULL != outaddr) {
        if(readlen <= tmplen) {
            outaddr = &fifo->buffer[fifo->read];
        } else {
            readlen = tmplen;
            outaddr = &fifo->buffer[fifo->read];
        }
    }

    return readlen;
}
