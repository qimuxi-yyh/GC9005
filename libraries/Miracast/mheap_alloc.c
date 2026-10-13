/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-02-06     huyt       the first version
 */
#include "stdlib.h"
#include "string.h"
#include <rtthread.h>
#include <rtdevice.h>
#include "mheap_alloc.h"

#define DBG_TAG     "HMalloc"
#define DBG_LVL     DBG_INFO
#include <rtdbg.h>

#define MHEAP_SMALL_INDEX   0
#define MHEAP_BIG_INDEX     1

static __attribute__((aligned(CACHE_LINE_SIZE))) unsigned char big_heap_buff[BIG_MHEAP_SIZE];
static __attribute__((aligned(CACHE_LINE_SIZE))) unsigned char small_heap_buff[SMALL_MHEAP_SIZE];

struct memory_ctl_type
{
    unsigned int mSizeMAX;
#ifdef MIRACAST_MHEAP_ALLOC_SUPPORT_REALLOC_ENABLE
    unsigned int mSizeRema;
#endif
    unsigned short mIndex;
    unsigned short mCount;
    unsigned char *mHeapBaseAddr;
    unsigned int mAllocSize[3];
    unsigned int mAllocSizeMax[3];
    char *mHeapAddr[3];
    rt_mutex_t mutex;
}_mctrl[2];

static int mheap_init(void)
{
    rt_memset(_mctrl, 0, 2*sizeof(struct memory_ctl_type));
    _mctrl[MHEAP_SMALL_INDEX].mHeapBaseAddr = small_heap_buff;
    _mctrl[MHEAP_SMALL_INDEX].mSizeMAX = SMALL_MHEAP_SIZE;
    _mctrl[MHEAP_SMALL_INDEX].mIndex = 0;
    _mctrl[MHEAP_SMALL_INDEX].mCount = 3;

    _mctrl[MHEAP_SMALL_INDEX].mutex = rt_mutex_create("muxallocs", RT_IPC_FLAG_FIFO);
    if(_mctrl[MHEAP_SMALL_INDEX].mutex == RT_NULL) {
        LOG_E("mutex create fail");
    }

    _mctrl[MHEAP_BIG_INDEX].mHeapBaseAddr = big_heap_buff;
    _mctrl[MHEAP_BIG_INDEX].mSizeMAX = BIG_MHEAP_SIZE;
    _mctrl[MHEAP_BIG_INDEX].mIndex = 0;
    _mctrl[MHEAP_BIG_INDEX].mCount = 3;

    _mctrl[MHEAP_BIG_INDEX].mutex = rt_mutex_create("muxallocb", RT_IPC_FLAG_FIFO);
    if(_mctrl[MHEAP_BIG_INDEX].mutex == RT_NULL) {
        LOG_E("mutex create fail");
    }
    return 0;
}
INIT_COMPONENT_EXPORT(mheap_init);

#ifdef MIRACAST_MHEAP_ALLOC_SUPPORT_REALLOC_ENABLE
void *__mheap_realloc(int index, unsigned int size, struct memory_ctl_type *ctl)
{
    void *retAddr = NULL;
    if(index == 2) {
        if(size <= ctl->mAllocSizeMax[index]) {
            retAddr = ctl->mHeapAddr[index];
        } else if(size <= ctl->mSizeRema) {
            unsigned char *addr_bak = ctl->mHeapAddr[index];
            unsigned char *addr_new = &ctl->mHeapBaseAddr[ctl->mSizeMAX - size];
            rt_memcpy(addr_new, addr_bak, ctl->mAllocSize[index]);
            ctl->mAllocSizeMax[index] = size;
            ctl->mHeapAddr[index] = addr_new;
            retAddr = addr_new;
        }
    } else {
        if(size <= ctl->mAllocSizeMax[index]) {
            retAddr = ctl->mHeapAddr[index];
        }
    }
    if(retAddr != NULL) {
        ctl->mAllocSize[index] = size;
    } else {
        LOG_W("__mheap_realloc fail");
    }
    return retAddr;
}
#endif /* MIRACAST_MHEAP_ALLOC_SUPPORT_REALLOC_ENABLE */

void *__mheap_alloc(unsigned int size, struct memory_ctl_type *ctl)
{
    void *retAddr = NULL;
    unsigned int size_tmp0 = 0;
    unsigned int size_tmp1 = 0;
    unsigned int alloc_size_max = 0;
    unsigned int alloc_size = size;
    size_tmp0 = size%CACHE_LINE_SIZE;
    if(size_tmp0 > 0) {
        alloc_size = size - size_tmp0 + CACHE_LINE_SIZE;
        size_tmp0 = 0;
    }
    if(alloc_size > ctl->mSizeMAX) {
        LOG_E("oversize");
        return NULL;
    }
    if(alloc_size >= ctl->mSizeMAX/2) {
        LOG_W("Exceeding half of the total capacity");
    }
    if(ctl->mHeapAddr[ctl->mIndex] != NULL)
    {
        LOG_E("Heap[%d] fifo full,index=%d,size=%d", ctl->mSizeMAX, ctl->mIndex, size);
        return NULL;
    }
    unsigned char *addr_tmp = NULL;
    unsigned char *addr0 = ctl->mHeapAddr[0];
    unsigned char *addr1 = ctl->mHeapAddr[1];
    unsigned char *addr2 = ctl->mHeapAddr[2];
    unsigned int size0 = ctl->mAllocSize[0];
    unsigned int size1 = ctl->mAllocSize[1];
    unsigned int size2 = ctl->mAllocSize[2];
    if((ctl->mIndex == 1 && addr0 == NULL) || (ctl->mIndex == 2 && addr0 == NULL && addr1 == NULL)) {
        ctl->mIndex = 0;
    }
#ifdef MIRACAST_MHEAP_ALLOC_SUPPORT_REALLOC_ENABLE
    if(ctl->mIndex == 0)
    {
        ctl->mHeapAddr[ctl->mIndex] = ctl->mHeapBaseAddr;
        if(addr1 != NULL)
        {
            alloc_size_max = (unsigned int)(addr1 - ctl->mHeapBaseAddr);
        } else if (addr2 != NULL) {
            alloc_size_max = (unsigned int)(addr2 - ctl->mHeapBaseAddr);
        } else {
            alloc_size_max = ctl->mSizeMAX;
        }
    } else if (ctl->mIndex == 1) {
        size_tmp0 = ctl->mSizeMAX/3*2-size0;
        if(size0 >= (ctl->mSizeMAX/3) || alloc_size > size_tmp0) {
            ctl->mHeapAddr[ctl->mIndex] = &ctl->mHeapBaseAddr[size0];
            alloc_size_max = ctl->mSizeMAX-size0-size2;
        } else {
            ctl->mHeapAddr[ctl->mIndex] = &ctl->mHeapBaseAddr[ctl->mSizeMAX/3];
            alloc_size_max = ctl->mSizeMAX/3*2-size2;
        }
    } else {
        if(addr1 != NULL) {
            size_tmp0 = ctl->mSizeMAX - (unsigned int)(addr1 - ctl->mHeapBaseAddr) - size1;
        } else {
            size_tmp0 = ctl->mSizeMAX - size0;
        }
        if(alloc_size <= size_tmp0) {
            if(size_tmp0 >= (ctl->mSizeMAX/3)) {
                ctl->mHeapAddr[ctl->mIndex] = &ctl->mHeapBaseAddr[ctl->mSizeMAX/3*2];
                alloc_size_max = ctl->mSizeMAX/3;
            } else {
                ctl->mHeapAddr[ctl->mIndex] = &ctl->mHeapBaseAddr[ctl->mSizeMAX-size_tmp0];
                alloc_size_max = size_tmp0;
            }
            ctl->mSizeRema = size_tmp0;
        }
    }
#else
    if(ctl->mIndex == 0)
    {
        ctl->mHeapAddr[ctl->mIndex] = ctl->mHeapBaseAddr;
        if(addr1 != NULL)
        {
            alloc_size_max = (unsigned int)(addr1 - ctl->mHeapBaseAddr);
        } else if (addr2 != NULL) {
            alloc_size_max = (unsigned int)(addr2 - ctl->mHeapBaseAddr);
        } else {
            alloc_size_max = ctl->mSizeMAX;
        }
    } else if (ctl->mIndex == 1) {
        if(alloc_size <= (ctl->mSizeMAX-size0-size2)) {
            addr_tmp = &ctl->mHeapBaseAddr[(ctl->mSizeMAX-alloc_size)/2];
            size_tmp0 = (unsigned int)(addr_tmp - ctl->mHeapBaseAddr);

            if(size_tmp0 <= size0) {
                addr_tmp += (size0 - size_tmp0);
            } else {
                if(addr2 != NULL) {
                    size_tmp1 = (unsigned int)(addr2-addr_tmp);
                    size_tmp1 = (size_tmp1 > alloc_size ? 0 : (alloc_size - size_tmp1));
                } else { // Try to leave as much as possible of the space of ctl->mSizeMAX/3 for index 2.
                    size_tmp1 = (unsigned int)(ctl->mSizeMAX - size_tmp0 - alloc_size);
                    if(size_tmp1 < (ctl->mSizeMAX/3)) {
                        size_tmp1 = ctl->mSizeMAX/3 - size_tmp1;
                        if(size_tmp1 > (size_tmp0-size0)) {
                            size_tmp1 = size_tmp0-size0;
                        }
                    } else {
                        size_tmp1 = 0;
                    }
                }
                addr_tmp -= size_tmp1;
            }
            ctl->mHeapAddr[ctl->mIndex] = addr_tmp;
            alloc_size_max = alloc_size;
        } else {
            LOG_E("space not enough");
        }
    } else {
        if(addr1 != NULL) {
            size_tmp0 = ctl->mSizeMAX - (unsigned int)(addr1 - ctl->mHeapBaseAddr) - size1;
        } else {
            size_tmp0 = ctl->mSizeMAX - size0;
        }
        if(alloc_size <= size_tmp0) {
            ctl->mHeapAddr[ctl->mIndex] = &ctl->mHeapBaseAddr[ctl->mSizeMAX-alloc_size];
            alloc_size_max = alloc_size;
        } else {
            LOG_E("space not enough");
        }
    }
#endif
    retAddr = ctl->mHeapAddr[ctl->mIndex];
    if(retAddr != NULL && alloc_size_max >= alloc_size) {
        if((unsigned int)retAddr >= (unsigned int)ctl->mHeapBaseAddr &&
           (unsigned int)retAddr <= (unsigned int)(ctl->mHeapBaseAddr+ctl->mSizeMAX)) {
            ctl->mAllocSize[ctl->mIndex] = alloc_size;
            ctl->mAllocSizeMax[ctl->mIndex] = alloc_size_max;
            LOG_D("mheap_alloc ret[%d]:0x%08X, size:%d, alloc_size:%d", ctl->mIndex, retAddr, size, alloc_size);
            ctl->mIndex++;
            ctl->mIndex %= ctl->mCount;
        } else {
            ctl->mHeapAddr[ctl->mIndex] = NULL;
            retAddr = NULL;
            LOG_E("retAddr[%08X] out of range, mIndex=%d, size:%d, alloc_size:%d", retAddr, ctl->mIndex, size, alloc_size);
        }
    } else {
        ctl->mHeapAddr[ctl->mIndex] = NULL;
        retAddr = NULL;
        LOG_E("mheap_alloc fail,index=%d, size=%d, alloc_size:%d", ctl->mIndex, size, alloc_size);
        LOG_E("Heap base:0x%08X size:%d", ctl->mHeapBaseAddr, ctl->mSizeMAX);
        for(int i = 0; i < 3; i++) {
            LOG_E("[%d]:0x%08X, alloc size:%d, alloc size max:%d", i, ctl->mHeapAddr[i], ctl->mAllocSize[i], ctl->mAllocSizeMax[i]);
        }
    }
    return retAddr;
}
void *mheap_alloc(unsigned int size)
{
    void *retAddr = NULL;
    if(size < HEAP_ALLOC_SIZE_LVL) {
        rt_mutex_take(_mctrl[MHEAP_SMALL_INDEX].mutex, RT_WAITING_FOREVER);
        retAddr = __mheap_alloc(size, &_mctrl[MHEAP_SMALL_INDEX]);
        rt_mutex_release(_mctrl[MHEAP_SMALL_INDEX].mutex);
    } else {
        rt_mutex_take(_mctrl[MHEAP_BIG_INDEX].mutex, RT_WAITING_FOREVER);
        retAddr = __mheap_alloc(size, &_mctrl[MHEAP_BIG_INDEX]);
        rt_mutex_release(_mctrl[MHEAP_BIG_INDEX].mutex);
    }
    return retAddr;
}
#ifdef MIRACAST_MHEAP_ALLOC_SUPPORT_REALLOC_ENABLE
void *mheap_realloc(void *ptr, unsigned int newsize)
{
    int index = -1;
    void *retAddr = NULL;
    struct memory_ctl_type *ctl = NULL;
    if(ptr == NULL) {
        return mheap_alloc(newsize);
    }

    for (int heap_index = 0; heap_index < 2; ++heap_index) {
        if(heap_index == MHEAP_SMALL_INDEX && newsize >= HEAP_ALLOC_SIZE_LVL) {
            continue;
        }
        index = -1;
        ctl = &_mctrl[heap_index];
        rt_mutex_take(ctl->mutex, RT_WAITING_FOREVER);
        for(int i = 0; i < 3; i++) {
            if(ctl->mHeapAddr[i] == ptr) {
                index = i;
                break;
            }
        }
        if(index >= 0) {
            retAddr = __mheap_realloc(index, newsize, ctl);
            rt_mutex_release(ctl->mutex);
            break;
        }
        rt_mutex_release(ctl->mutex);
    }
    return retAddr;
}
#endif

void mheap_free(void *addr)
{
    rt_mutex_take(_mctrl[MHEAP_SMALL_INDEX].mutex, RT_WAITING_FOREVER);
    for (int i = 0; i < _mctrl[0].mCount; ++i) {
        if(_mctrl[MHEAP_SMALL_INDEX].mHeapAddr[i] == addr)
        {
            LOG_D("mheap_free small[%d]:0x%08X", i, addr);
            _mctrl[MHEAP_SMALL_INDEX].mAllocSize[i] = 0;
            _mctrl[MHEAP_SMALL_INDEX].mAllocSizeMax[i] = 0;
            _mctrl[MHEAP_SMALL_INDEX].mHeapAddr[i] = NULL;
            rt_mutex_release(_mctrl[MHEAP_SMALL_INDEX].mutex);
            return;
        }
    }
    rt_mutex_release(_mctrl[MHEAP_SMALL_INDEX].mutex);

    rt_mutex_take(_mctrl[MHEAP_BIG_INDEX].mutex, RT_WAITING_FOREVER);
    for (int i = 0; i < _mctrl[0].mCount; ++i) {
        if(_mctrl[MHEAP_BIG_INDEX].mHeapAddr[i] == addr)
        {
            LOG_D("mheap_free big[%d]:0x%08X", i, addr);
            _mctrl[MHEAP_BIG_INDEX].mAllocSize[i] = 0;
            _mctrl[MHEAP_BIG_INDEX].mAllocSizeMax[i] = 0;
            _mctrl[MHEAP_BIG_INDEX].mHeapAddr[i] = NULL;
            rt_mutex_release(_mctrl[MHEAP_BIG_INDEX].mutex);
            return;
        }
    }
    rt_mutex_release(_mctrl[MHEAP_BIG_INDEX].mutex);
    LOG_E("mheap_free invalid addr:0x%08X", addr);
}

void mheap_info_print(void)
{
    struct memory_ctl_type *ctl = NULL;

    for(int j = 0; j < 2; j++) {
        ctl = &_mctrl[j];
        LOG_I("Heap[%d]:", j);
        LOG_I("base:0x%08X size:%d  count:%d  index:%d", ctl->mHeapBaseAddr, ctl->mSizeMAX, ctl->mCount, ctl->mIndex);
        for(int i = 0; i < 3; i++) {
            LOG_E("[%d]:0x%08X, alloc size:%d, alloc size max:%d", i, ctl->mHeapAddr[i], ctl->mAllocSize[i], ctl->mAllocSizeMax[i]);
        }
    }
}
