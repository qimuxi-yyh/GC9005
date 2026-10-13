/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-14     Administrator       the first version
 */
#ifndef APP_AHMI_APP_GC9005_CPU1_SUSPEND_H_
#define APP_AHMI_APP_GC9005_CPU1_SUSPEND_H_

#ifdef __cplusplus
extern "C" {
#endif

#define UPGRADE_SHAREMEM_TAG_ID                 (0xA0A0)
#define UPGRADE_SHAREMEM_TAG_VALUE              (0x0B0B)

#define CPU1_SUSPEND_SHAREMEM_TAG_ID            (0xC0C0)
#define CPU1_SUSPEND_SHAREMEM_TAG_VALUE         (0x0D0D)

#define CPU1_RECOVER_SHAREMEM_VALUE             (0x1010)
#define CPU1_RECOVER_END_SHAREMEM_TAG           (0x2020)
#define CPU1_RECOVER_END_SHAREMEM_VALUE         (0x0303)

#define CPU1_SUPEND_EVENT                       (1UL << 2)

extern EventGroupHandle_t g_Event_cpu1_suspend;
#endif
#ifdef __cplusplus
}
#endif /* APP_AHMI_APP_GC9005_CPU1_SUSPEND_H_ */
