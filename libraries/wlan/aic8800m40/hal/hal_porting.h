/**
  ******************************************************************************
  * @file   hal_porting.h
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

#ifndef _HAL_PORTING_H_
#define _HAL_PORTING_H_

#include "aicwf_types.h"

#include "hal_service.h"

/** @addtogroup RTOS
 *  @{
 */

#ifdef __cplusplus
extern "C" {
#endif

/* DEFINITIONS
****************************************************************************************
*/

/*
 * FUNCTIONS
 ****************************************************************************************
 */

typedef void (*hal_dcache_clean_t)(void *adr, unsigned int len);
typedef void (*hal_dcache_invalidate_t)(void *adr, unsigned int len);

typedef struct {
    hal_dcache_clean_t hal_dcache_clean;
    hal_dcache_invalidate_t hal_dcache_invalidate;
} hal_porting_ops_t;

extern const hal_porting_ops_t hal_porting_ops;

#ifdef __cplusplus
}
#endif

/*\@}*/

#endif	//#ifndef _HAL_PORTING_H_
