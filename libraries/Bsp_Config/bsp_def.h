/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-24     huyt       the first version
 */
#ifndef _BSP_DEF_H_
#define _BSP_DEF_H_

#if(defined BSP_CONFIG_CHIP_GC9005)
#define __ATTRIBUTE_ISR_NON_VECTOR__
#define __ATTRIBUTE_ISR_VECTOR__        __INTERRUPT
#define __ATTRIBUTE_ISR__               __ATTRIBUTE_ISR_NON_VECTOR__
#elif(defined BSP_CONFIG_CHIP_GC9002)
#define __ATTRIBUTE_ISR_NON_VECTOR__
#define __ATTRIBUTE_ISR_VECTOR__        ATTRIBUTE_ISR
#define __ATTRIBUTE_ISR__               __ATTRIBUTE_ISR_VECTOR__
#else
#define __ATTRIBUTE_ISR__
#endif


#endif /* _BSP_DEF_H_ */
