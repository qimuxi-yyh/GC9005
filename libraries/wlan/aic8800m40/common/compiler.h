/**
  ******************************************************************************
  * @file   compiler.h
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

#ifndef _COMPILER_H_
#define _COMPILER_H_

//#include "cmsis_compiler.h"

#ifndef __INLINE
#define __INLINE            inline
#endif

#ifndef __STATIC_INLINE
#define __STATIC_INLINE     static inline
#endif /* __STATIC_INLINE */

#ifndef __ALIGNED
#define __ALIGNED(x)        __attribute__((aligned(x)))
#endif

#endif /* _COMPILER_H_ */
