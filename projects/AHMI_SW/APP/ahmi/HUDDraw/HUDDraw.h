#ifndef HUDDRAW__H
#define HUDDRAW__H
#include "stdint.h"

#ifdef __cplusplus
extern "C" {
#endif

//#define HUDDraw_ENABLE
//#define HUDDraw_DrawTimeCounterDebug

#define HUD_SB_MaxSize  0x6000

typedef enum
{
    HUDDraw_Init = 0,
    HUDDraw_Idle,
    HUDDraw_DrawOriBgPic,
    HUDDraw_WaitDrawBgPicDone,
    HUDDraw_DrawSFBCRBInvertBgPic,
    HUDDraw_WaitDrawSFBCRBInvertBgPicDone,
    HUDDraw_DrawHud,
    HUDDraw_WaitDrawHudDone
}HUDDraw_teMainSM;

typedef enum
{
    HUDDraw_LeftTop = 0,
    HUDDraw_RightTop,
    HUDDraw_RightBottom,
    HUDDraw_LeftBottom,
    HUDDraw_Total
}HUDDraw_teQuadrant;


uint8_t HUDDraw_u8SetDrawDone(void);
void HUDDraw_vClearDrawDone(void);
uint8_t HUDDraw_u8GetDrawDone(void);
void HUDDraw_vSetRefreshDone(void);

void HUDDraw_vMain(void);

#ifdef __cplusplus
}
#endif

#endif
