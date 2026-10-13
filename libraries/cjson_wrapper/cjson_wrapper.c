/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-02-24     huyt       the first version
 */
#include <rtthread.h>
#ifdef PKG_USING_CJSON
#include "cJSON.h"

static void* rt_malloc_wrapper(size_t size) {
    return rt_malloc(size);
}

static void rt_free_wrapper(void *ptr) {
    rt_free(ptr);
}

int cJSON_init_rtthread(void) {
    cJSON_Hooks hooks = {
        .malloc_fn = rt_malloc_wrapper,
        .free_fn = rt_free_wrapper
    };
    cJSON_InitHooks(&hooks);
}
INIT_PREV_EXPORT(cJSON_init_rtthread);

#endif /* PKG_USING_CJSON */
