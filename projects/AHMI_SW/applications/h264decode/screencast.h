/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-05-19     mazy         the first version
 */

#ifndef __APP_SCREEN_CAST_H__
#define __APP_SCREEN_CAST_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    SCREEN_CAST_READY,
    SCREEN_CAST_RUNNING,
    SCREEN_CAST_TIMEOUT,
    SCREEN_CAST_EXCEPTION,
} ScreenCastStatus;

//#define  USE_AUTO_JUMP_SC_PAGE            1
//#define USE_TRIGGER_MOVE_SC_CONNECT_QR    1
#define ONLY_SC_USE_H264                  1
//#define ONLY_MP4_USE_H264                 1
//#define SC_AND_MP4_USE_H264               1

extern volatile uint32_t *gScreenCastWidgetClassPtr;
extern volatile uint32_t gScreenCastWidgetPageId;
extern volatile uint32_t gScreenCastPicWidth;
extern volatile uint32_t gScreenCastPicHeight;

void SC_H264_DecodePageRefresh(void);
int SC_H264_DecodeDeInit(void);
int SC_H264_DecodeNextFrame(uint32_t dataAddr, uint32_t dataTotalLen);
uint32_t SC_Get_AvaliableDecodedPic(uint32_t pageId);

int screencast_init(void);

#ifdef __cplusplus
}
#endif

#endif

