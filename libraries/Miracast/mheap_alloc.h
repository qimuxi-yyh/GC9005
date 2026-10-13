/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-02-06     huyt       the first version
 */
#ifndef _MHEAP_ALLOC_H_
#define _MHEAP_ALLOC_H_

#ifdef MIRACAST_MHEAP_ALLOC_WIN_SMALL
#define HEAP_ALLOC_SIZE_LVL     MIRACAST_MHEAP_ALLOC_WIN_SMALL
#else
#define HEAP_ALLOC_SIZE_LVL     1024*16
#endif

#ifndef MIRACAST_MHEAP_ALLOC_WIN_BIG
#define MIRACAST_MHEAP_ALLOC_WIN_BIG    (1024*100)
#endif

#define SMALL_MHEAP_SIZE        ((HEAP_ALLOC_SIZE_LVL)*3)
#define BIG_MHEAP_SIZE          ((MIRACAST_MHEAP_ALLOC_WIN_BIG)*3)

void *mheap_alloc(unsigned int size);
#ifdef MIRACAST_MHEAP_ALLOC_SUPPORT_REALLOC_ENABLE
void *mheap_realloc(void *ptr, unsigned int newsize);
#endif
void mheap_free(void *addr);
void mheap_info_print(void);


#endif /* _MHEAP_ALLOC_H_ */
