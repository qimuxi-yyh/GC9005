/**
  ******************************************************************************
  * @file   hal_porting.c
  * @author AIC software development team
  ******************************************************************************
*/
/**
 * @attention
 * Copyright (c) 2018-2024 AICSemi Ltd. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "hal_service.h"
#include "hal_porting.h"
#include "osal_debug.h"
#include <string.h>

#include "rtconfig.h"
#include "rtthread.h"

#include "register.h"


#ifndef IS_DCACHED_RAM
#define IS_DCACHED_RAM(addr)    (((uint32_t) addr) >= (PSRAM_BASE))
#endif

#ifndef DCACH_SIZE
#define DCACH_SIZE  16384
#endif

void rt_dcache_clean_veneer(void *adr, unsigned int len)
{
    if (IS_DCACHED_RAM(adr)) {
        if (len >= DCACH_SIZE) {
            SCB_CleanDCache();
        } else {
            SCB_CleanDCache_by_Addr(adr, len);
        }
    }
}

void rt_dcache_invalidate_veneer(void *adr, unsigned int len)
{
    if (IS_DCACHED_RAM(adr)) {
        if (len >= DCACH_SIZE) {
            SCB_InvalidateDCache();
        } else {
            SCB_InvalidateDCache_by_Addr(adr, len);
        }
    }
}

const hal_porting_ops_t hal_porting_ops = {
    .hal_dcache_clean      = rt_dcache_clean_veneer,
    .hal_dcache_invalidate = rt_dcache_invalidate_veneer,
};

