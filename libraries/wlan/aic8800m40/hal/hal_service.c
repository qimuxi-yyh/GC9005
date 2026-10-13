/**
  ******************************************************************************
  * @file   hal_service.c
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


void hal_dcache_clean(void *adr, unsigned int len)
{
    if (hal_porting_ops.hal_dcache_clean) {
        hal_porting_ops.hal_dcache_clean(adr, len);
    } else {
        DBG_OSAL_ERR("not implement ops: hal_dcache_clean\r\n");
    }
}

void hal_dcache_invalidate(void *adr, unsigned int len)
{
    if (hal_porting_ops.hal_dcache_invalidate) {
        hal_porting_ops.hal_dcache_invalidate(adr, len);
    } else {
        DBG_OSAL_ERR("not implement ops: hal_dcache_invalidate\r\n");
    }
}

