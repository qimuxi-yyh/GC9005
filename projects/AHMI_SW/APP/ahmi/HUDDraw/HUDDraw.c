#include "HUDDraw.h"
#include "csi_ahmi.h"

#ifdef HUDDraw_ENABLE
uint32_t HUD_SB[HUD_SB_MaxSize/4]__attribute__((section(".sbdata")));
uint8_t HUD_SB_Pos[HUD_SB_MaxSize/64] = {0};
extern const uint32_t constHUD_SB[HUD_SB_MaxSize/4];

extern uint32_t SBAddress;

static volatile uint8_t HUDDrawDone = 1;
HUDDraw_teMainSM mHUDDraw_teMainSM = HUDDraw_Init;
HUDDraw_teQuadrant mHUDDraw_teQuadrant = HUDDraw_LeftTop;


uint8_t HUDDraw_u8SetDrawDone(void)
{
    HUDDrawDone = 1;

    if(mHUDDraw_teMainSM == HUDDraw_WaitDrawBgPicDone ||
       mHUDDraw_teMainSM == HUDDraw_WaitDrawSFBCRBInvertBgPicDone)
        return 1;
    else if(mHUDDraw_teMainSM == HUDDraw_WaitDrawHudDone && mHUDDraw_teQuadrant == HUDDraw_LeftBottom)
        return 0;
    else
        return 1;
}

void HUDDraw_vClearDrawDone(void)
{
    HUDDrawDone = 0;
}

uint8_t HUDDraw_u8GetDrawDone(void)
{
    return HUDDrawDone;
}

void HUDDraw_vSetRefreshDone(void)
{
    #ifdef HUDDraw_ENABLE
    if(mHUDDraw_teMainSM == HUDDraw_Idle)
    {
        extern AHMI_tstWorkBuffer AHMI_stWorkbuf;
        extern u8 video_cur_r0 ;
        extern u8 video_next_r0;
        //change the buffer of video
        video_cur_r0 = video_next_r0;
        AHMI_stWorkbuf.u8GpuSts = enGpuStsBusy;
        mHUDDraw_teMainSM = HUDDraw_DrawOriBgPic;
    }
    #endif
}

static uint32_t BGsbAttr = 0;
static uint32_t tmpFramebufferAddr = 0;
extern uint32_t START_ADDR_OFFSET_FROM_GCHEAP;
extern void AHMI_SetSBAddress(uint32_t address);
void HUDDraw_vModifyHUDSBForDrawSFBCRBInvertBgPic(void)
{
    HUD_SB[0] = ((HUD_SB[0] & 0xFFFFFF0F) | BGsbAttr | 0x8000);
    HUD_SB[4] = AHMI_GetFBAdress() + START_ADDR_OFFSET_FROM_GCHEAP;

    AHMI_SetSBAddress((uint32_t)&HUD_SB[0]);
}

void HUDDraw_vModifyHUDSBBgForDrawHud(void)
{
    HUD_SB[0] = 0x80000130;
    HUD_SB[4] = 0xFF000000;
}

uint8_t HUDDraw_JudgeBlock(int x0, int y0, int x1, int y1, int vertex0_x, int vertex0_y, int vertex1_x, int vertex1_y)
{
    int flag = 0; //设置标记值，默认为重叠

    if (x0 > vertex1_x || y0 > vertex1_y) flag++; //初始点在3,6,7,8,9区域
    else if (x1 < vertex0_x || y1 < vertex0_y) flag++; //初始点在1,2,4区域
    //else if (x0 > vertex0_x && y0 > vertex0_y && x1 < vertex1_x && y1 < vertex1_y) flag++; //初始点在5区域

    if (flag == 0)
        return 1;
    else
        return 0;
}

void HUDDraw_vClassifyHUDSB(void)
{
    int LT_startX = 0;
    int LT_startY = 0;
    int LT_stopX = ((SCREEN_WIDTH / 2) << 4);
    int LT_stopY = ((SCREEN_HEIGHT / 2) << 4);

    int RT_startX = ((SCREEN_WIDTH / 2) << 4);
    int RT_startY = 0;
    int RT_stopX = (SCREEN_WIDTH << 4);
    int RT_stopY = ((SCREEN_HEIGHT / 2) << 4);

    int RB_startX = ((SCREEN_WIDTH / 2) << 4);
    int RB_startY = ((SCREEN_HEIGHT / 2) << 4);
    int RB_stopX = (SCREEN_WIDTH << 4);
    int RB_stopY = (SCREEN_HEIGHT << 4);

    int LB_startX = 0;
    int LB_startY = ((SCREEN_HEIGHT / 2) << 4);
    int LB_stopX = ((SCREEN_WIDTH / 2) << 4);
    int LB_stopY = (SCREEN_HEIGHT << 4);

    //add Bg Sourcebuffer
    for(int i = 0; i < 6; i++)
    {
        HUD_SB[i] = constHUD_SB[i];
    }

    //classify HUD Sourcebuffer
    for(int i = 6 ; i < HUD_SB_MaxSize/4 ; i += 16)
    {
        if(constHUD_SB[i] != 0)
        {
            int p0 = constHUD_SB[i + 1];
            int p1 = constHUD_SB[i + 2];
            int p2 = constHUD_SB[i + 3];
            int p3 = constHUD_SB[i + 4];
            int16_t min_X = (int16_t)(p0 >> 16);
            int16_t max_X = (int16_t)(p0 >> 16);
            int16_t min_Y = (int16_t)(p0 & 0xFFFF);
            int16_t max_Y = (int16_t)(p0 & 0xFFFF);

            if((int16_t)(p1 >> 16) > max_X)
                max_X = (int16_t)(p1 >> 16);
            else if((int16_t)(p1 >> 16) < min_X)
                min_X = (int16_t)(p1 >> 16);
            if((int16_t)(p2 >> 16) > max_X)
                max_X = (int16_t)(p2 >> 16);
            else if((int16_t)(p2 >> 16) < min_X)
                min_X = (int16_t)(p2 >> 16);
            if((int16_t)(p3 >> 16) > max_X)
                max_X = (int16_t)(p3 >> 16);
            else if((int16_t)(p3 >> 16) < min_X)
                min_X = (int16_t)(p3 >> 16);

            if((int16_t)(p1 & 0xFFFF) > max_Y)
                max_Y = (int16_t)(p1 & 0xFFFF);
            else if((int16_t)(p1 & 0xFFFF) < min_Y)
                min_Y = (int16_t)(p1 & 0xFFFF);
            if((int16_t)(p2 & 0xFFFF) > max_Y)
                max_Y = (int16_t)(p2 & 0xFFFF);
            else if((int16_t)(p2 & 0xFFFF) < min_Y)
                min_Y = (int16_t)(p2 & 0xFFFF);
            if((int16_t)(p3 & 0xFFFF) > max_Y)
                max_Y = (int16_t)(p3 & 0xFFFF);
            else if((int16_t)(p3 & 0xFFFF) < min_Y)
                min_Y = (int16_t)(p3 & 0xFFFF);

            if(HUDDraw_JudgeBlock(min_X, min_Y, max_X, max_Y, LT_startX, LT_startY, LT_stopX, LT_stopY))
            {
                HUD_SB_Pos[i/16] |= (1 << 0);
            }

            if(HUDDraw_JudgeBlock(min_X, min_Y, max_X, max_Y, RT_startX, RT_startY, RT_stopX, RT_stopY))
            {
                HUD_SB_Pos[i/16] |= (1 << 1);
            }

            if(HUDDraw_JudgeBlock(min_X, min_Y, max_X, max_Y, RB_startX, RB_startY, RB_stopX, RB_stopY))
            {
                HUD_SB_Pos[i/16] |= (1 << 2);
            }

            if(HUDDraw_JudgeBlock(min_X, min_Y, max_X, max_Y, LB_startX, LB_startY, LB_stopX, LB_stopY))
            {
                HUD_SB_Pos[i/16] |= (1 << 3);
            }
        }
        else
        {
            break;
        }
    }
}

void HUDDraw_vAddHUDSBForDrawHud(HUDDraw_teQuadrant QuadrantID)
{
    int sbPos = 6;
    for(int i = 0 ; i < HUD_SB_MaxSize/4 ; i += 16)
    {
        if((HUD_SB_Pos[i/16] & (1 << QuadrantID)))
        {
            for(int j = 0; j < 16; j++)
            {
                HUD_SB[sbPos] = constHUD_SB[6 + i + j];
                if(j == 0)//modify attr
                {
                    HUD_SB[sbPos] = ((HUD_SB[sbPos] & 0xFFFFFF0F) | BGsbAttr);
                }
                else if(j == 14)//modify addr
                {
                    HUD_SB[sbPos] = tmpFramebufferAddr + START_ADDR_OFFSET_FROM_GCHEAP;
                }
                sbPos++;
            }
        }
    }

    if(sbPos > 16)
    {
        HUD_SB[sbPos - 16] = (HUD_SB[sbPos - 16] | 0x8000);
    }
}


#ifdef HUDDraw_DrawTimeCounterDebug
static uint32_t tick_DrawOriBgPic = 0;
static uint32_t tick_DrawSFBCRBInvertBgPic = 0;
static uint32_t tick_DrawHud = 0;
extern uint32_t AHMITick;
#endif
void HUDDraw_vMain(void)
{
    static uint32_t oldFramebufferAddr = 0;
    #ifdef HUDDraw_DrawTimeCounterDebug
    static uint32_t Tick_StartDraw = 0;
    #endif

    switch(mHUDDraw_teMainSM)
    {
        case HUDDraw_Init:
            /* Malloc ddr space for tmpFramebufferAddr. */
            tmpFramebufferAddr = MallocFromGCHeap(SCREEN_WIDTH * SCREEN_HEIGHT);
            if(tmpFramebufferAddr == 0)
            {
                return;
            }

            if(AHMI_GetOutputFormat() == OUTPUTFORMAT_RGBA8888)
            {
                BGsbAttr = (RGBA8888);
            }
            else if(AHMI_GetOutputFormat() == OUTPUTFORMAT_RGB565)
            {
                BGsbAttr = (RGB565);
            }
            else if(AHMI_GetOutputFormat() == OUTPUTFORMAT_Y8)
            {
                BGsbAttr = (Y8);
            }
            else if(AHMI_GetOutputFormat() == OUTPUTFORMAT_SFBC)
            {
                BGsbAttr = (SFBC);
            }
            else
            {
                return;
            }

            HUDDraw_vClassifyHUDSB();
            mHUDDraw_teMainSM = HUDDraw_Idle;
        break;

        case HUDDraw_Idle:

        break;

        case HUDDraw_DrawOriBgPic:
            HUDDraw_vClearDrawDone();
            oldFramebufferAddr = AHMI_GetFBAdress();
            #ifdef HUDDraw_DrawTimeCounterDebug
            Tick_StartDraw = AHMITick;
            #endif
            AHMI_SetSBAdress(SBAddress);
            csi_ahmi_Draw_ForHUD(oldFramebufferAddr, HUDDraw_Total);
            extern uint8_t changeFlag;
            if(changeFlag)
            {
                mHUDDraw_teMainSM = HUDDraw_WaitDrawBgPicDone;
            }
            else
            {
                mHUDDraw_teQuadrant = HUDDraw_LeftBottom;
                mHUDDraw_teMainSM = HUDDraw_WaitDrawHudDone;
            }
        break;

        case HUDDraw_WaitDrawBgPicDone:
            if(HUDDraw_u8GetDrawDone())
            {
                #ifdef HUDDraw_DrawTimeCounterDebug
                tick_DrawOriBgPic = AHMITick - Tick_StartDraw;
                #endif
                mHUDDraw_teMainSM = HUDDraw_DrawSFBCRBInvertBgPic;
            }
        break;

        case HUDDraw_DrawSFBCRBInvertBgPic:
            HUDDraw_vClearDrawDone();
            HUDDraw_vModifyHUDSBForDrawSFBCRBInvertBgPic();
            #ifdef HUDDraw_DrawTimeCounterDebug
            Tick_StartDraw = AHMITick;
            #endif
            csi_ahmi_Draw_ForHUD(tmpFramebufferAddr, HUDDraw_Total);
            mHUDDraw_teMainSM = HUDDraw_WaitDrawSFBCRBInvertBgPicDone;
        break;

        case HUDDraw_WaitDrawSFBCRBInvertBgPicDone:
            if(HUDDraw_u8GetDrawDone())
            {
                #ifdef HUDDraw_DrawTimeCounterDebug
                tick_DrawSFBCRBInvertBgPic = AHMITick - Tick_StartDraw;
                #endif
                mHUDDraw_teMainSM = HUDDraw_DrawHud;
            }
        break;

        case HUDDraw_DrawHud:
            HUDDraw_vClearDrawDone();
            HUDDraw_vModifyHUDSBBgForDrawHud();
            HUDDraw_vAddHUDSBForDrawHud(mHUDDraw_teQuadrant);
            #ifdef HUDDraw_DrawTimeCounterDebug
            if(mHUDDraw_teQuadrant == HUDDraw_LeftTop)
            {
                Tick_StartDraw = AHMITick;
            }
            #endif
            csi_ahmi_Draw_ForHUD(oldFramebufferAddr, mHUDDraw_teQuadrant);
            mHUDDraw_teMainSM = HUDDraw_WaitDrawHudDone;
        break;

        case HUDDraw_WaitDrawHudDone:
            if(HUDDraw_u8GetDrawDone())
            {
                if(mHUDDraw_teQuadrant == HUDDraw_LeftBottom)
                {
                    #ifdef HUDDraw_DrawTimeCounterDebug
                    tick_DrawHud = AHMITick - Tick_StartDraw;
                    #endif
                    if(SBAddress == SOURCE_BUFFER_START_ADDR)
                    {
                        SBAddress = SOURCE_BUFFER_START_ADDR + SOURCE_BUFFER_SIZE;
                    }
                    else
                    {
                        SBAddress = SOURCE_BUFFER_START_ADDR;
                    }
                    extern void csi_ahmi_ClearSourceShift(void);
                    csi_ahmi_ClearSourceShift();
                    AHMI_TileBox(0, 0, (SCREEN_WIDTH + TILESIZE - 1) /TILESIZE - 1, (SCREEN_HEIGHT + TILESIZE - 1) / TILESIZE - 1);
                    mHUDDraw_teQuadrant = HUDDraw_LeftTop;
                    mHUDDraw_teMainSM = HUDDraw_Idle;
                }
                else
                {
                    mHUDDraw_teQuadrant++;
                    mHUDDraw_teMainSM = HUDDraw_DrawHud;
                }
            }
        break;

        default:

        break;
    }
}
#endif
