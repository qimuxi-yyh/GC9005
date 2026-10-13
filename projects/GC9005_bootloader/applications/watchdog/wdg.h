/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-06-08     mazy         the first version
 */
#ifndef __APP_WDG_H__
#define __APP_WDG_H__

#ifdef __cplusplus
extern "C" {
#endif

int WDG_CPU0_Init(void);
void Feed_WDG0(void);
void Feed_WDG0AndKeepAlive(void);
void Update_KeepAliveSta(void);
void Stop_KeepAlive(void);
void Recover_Cpu1KeepAlive(void);
void Recover_AllKeepAlive(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_WDG_H__ */
