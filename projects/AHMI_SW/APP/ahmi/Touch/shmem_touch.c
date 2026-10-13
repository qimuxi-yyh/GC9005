#include "stdlib.h"
#include "string.h"
#include "shmem_touch.h"
#include "MidTimer.h"


shmemTouchFSM SHMEMTouchFSM = {0};


AHMITimerHandle hTimer2 = 
{
	AHMITIM2,
	SHMENTOUCHFSMTIMEOUT,
	TIMSINGLE
};

void AHMITIMCB2(void)
{
    SHMEMTouchFSM.mPosi.pos_x = 0;
    SHMEMTouchFSM.mPosi.pos_y = 0;
    SHMEMTouchFSM.mPosi.event = NOTOUCH;
}

/*******************************************************************************
* Function Name  : SHMEMTouch_Init.
* Description    : Init buffer.
* Input          : None.
* Output         : None
* Return         : None
*******************************************************************************/
void SHMEMTouch_Init(void)
{   
    memset((void*)(&SHMEMTouchFSM), 0, sizeof(SHMEMTouchFSM));
    
    SHMEMTouchFSM.mTimer = SHMENTOUCHFSMTIMEOUT;
}

/*******************************************************************************
* Function Name  : SHMEMTouch_Init.
* Description    : Init buffer.
* Input          : None.
* Output         : None
* Return         : None
*******************************************************************************/
void SHMEMTouch_ReceivePositionInfo(uint32_t posiX, uint32_t posiY, uint32_t state)
{
    Position* pPosi = NULL;

    if(SHMEMTouchFSM.mTimer == SHMENTOUCHFSMTIMEOUT)
    {
        pPosi = &(SHMEMTouchFSM.mPosi);
        hTimer2.mStopValue  = SHMENTOUCHFSMTIMEOUT;
        InitAHMITimer(&hTimer2);
        StartAHMITimer(&hTimer2);
        
        pPosi->pos_x = posiX;
        pPosi->pos_y = posiY;
        if(state == TOUCHED)
            pPosi->event = TOUCHED;
        else
            pPosi->event = NOTOUCH;
    }
}

/*******************************************************************************
* Function Name  : SHMEMTouch_GetTouchState.
* Description    : Get touch state.
* Input          : None
* Output         : Touch or Notouch
* Return         : None
*******************************************************************************/
uint32_t SHMEMTouch_GetTouchState(void)
{
	if(SHMEMTouchFSM.mTimer == SHMENTOUCHFSMTIMEOUT)
		return 0;
	else
		return 1;
}

/*******************************************************************************
* Function Name  : SHMEMTouch_ReadPosition.
* Description    : Read touch information interface.
* Input          : pPosition, pointer to touch information.
* Output         : None
* Return         : None
*******************************************************************************/
extern TouchFSM g_TM_stTouchFsm;
void SHMEMTouch_vMain(void)
{
	Position* pTempPosi = NULL;

    if(SHMEMTouch_GetTouchState() == 0)
    {
        pTempPosi = &(SHMEMTouchFSM.mPosi);
		g_TM_stTouchFsm.mPosi.pos_x = pTempPosi->pos_x;
		g_TM_stTouchFsm.mPosi.pos_y = pTempPosi->pos_y;
		g_TM_stTouchFsm.mPosi.event = pTempPosi->event;
    }
    else
    {
		g_TM_stTouchFsm.mPosi.pos_x = 0;
		g_TM_stTouchFsm.mPosi.pos_y = 0;
		g_TM_stTouchFsm.mPosi.event = NOTOUCH;        
    }
}

void SHMEMTouch_ReadPosition(Position* pPosition)
{
	Position* pTempPosi = NULL;

    if(SHMEMTouch_GetTouchState() == 0)
    {
        pTempPosi = &(SHMEMTouchFSM.mPosi);
        pPosition->pos_x = pTempPosi->pos_x;
        pPosition->pos_y = pTempPosi->pos_y;
        pPosition->event = pTempPosi->event;
    }
    else
    {
        pPosition->pos_x = 0;
        pPosition->pos_y = 0;
        pPosition->event = NOTOUCH;        
    }
}
