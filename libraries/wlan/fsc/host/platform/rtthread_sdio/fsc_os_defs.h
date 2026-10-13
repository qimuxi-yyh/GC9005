/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-10-31     huyt       the first version
 */
#ifndef _FSC_OS_DEFS_H_
#define _FSC_OS_DEFS_H_

#ifndef MALLOC
#define MALLOC(size)    rt_malloc(size)
#endif

#ifndef FREE
#define FREE(ptr)       rt_free(ptr)
#endif

#ifndef MALLOC_ALIGN
#define MALLOC_ALIGN(size, align)    rt_malloc_align(size, align)
#endif

#ifndef FREE_ALIGN
#define FREE_ALIGN(ptr)       rt_free_align(ptr)
#endif

#ifndef MEMCPY
#define MEMCPY(dst, src, len)             rt_memcpy(dst, src, len)
#endif

#ifndef MEMSET
#define MEMSET(s, c, n)                   rt_memset(s, c, n)
#endif

#ifndef STRCPY
#define STRCPY(dst, src)                  rt_strcpy(dst, src)
#endif

#ifdef PRINTF
#undef PRINTF
#endif
#define PRINTF rt_kprintf
#define printk rt_kprintf




#endif /* _FSC_OS_DEFS_H_ */
