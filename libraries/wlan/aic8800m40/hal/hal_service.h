/**
  ******************************************************************************
  * @file   hal_service.h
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

#ifndef _HAL_SERVICE_H_
#define _HAL_SERVICE_H_

#include "aicwf_types.h"
#include "aicwf_config.h"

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

void hal_dcache_clean(void *adr, unsigned int len);

void hal_dcache_invalidate(void *adr, unsigned int len);

#ifdef __cplusplus
}
#endif

/*\@}*/

#endif	//#ifndef _HAL_SERVICE_H_
