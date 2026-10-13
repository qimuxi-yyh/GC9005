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

#include <rtthread.h>

#ifdef __cplusplus
extern "C" {
#endif

int WDG_CPU1_Init(void);
void Feed_WDG1(void);
void Feed_WDG1AndKeepAlive(void);
void Update_KeepAliveSta(void);
void Stop_KeepAlive(void);
void Recover_Cpu1KeepAlive(void);
void Recover_AllKeepAlive(void);

/* ================= h264/ffmpeg 长耗时初始化段统一喂狗宏 =================
 * h264decode.c / ffmpeg_promp4.c 等初始化长非抢占段的喂狗统一走 WDG_FEED()，
 * 后续如需调整喂狗策略（计数、换实现、条件编译等）只改这里即可。
 *
 * 验证方法：WDG_FEED_TICK_PRINT_EN = 1 时每次喂狗打印当前 tick，
 * 相邻两条 [WDG_FEED] 打印的 tick 差值 = 该段初始化实际耗时，
 * 即可定位耗时超过 IWDG 超时窗口（IWDT_TIMEOUT_64M_CLOCKS）的具体步骤。
 * 验证完成后可将开关置 0 关闭打印。
 */
#define WDG_FEED_TICK_PRINT_EN     0

#define WDG_FEED() \
    do { \
        Feed_WDG1(); \
        if (WDG_FEED_TICK_PRINT_EN) \
            rt_kprintf("[WDG_FEED] %s:%d tick=%u\r\n", __FUNCTION__, __LINE__, (unsigned int)rt_tick_get()); \
    } while(0)

#ifdef __cplusplus
}
#endif

#endif /* __APP_WDG_H__ */
