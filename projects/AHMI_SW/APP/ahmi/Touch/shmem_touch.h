#ifndef _SHMEM_TOUCH_H
#define _SHMEM_TOUCH_H

//#include  "CPU1_CMSDK_CM0.h"

#include "AHMITouchDefine.h"
#include "AHMITouch.h"

#ifdef __cplusplus 
extern "C" {
#endif
    
#define TOUCHINFOBUFFERSIZE (40)

    
typedef struct TouchInfoBufferTag
{
    Position mPosiBuffer[TOUCHINFOBUFFERSIZE];
	uint32_t mWriteIndex;
    uint32_t mReadIndex;
	uint32_t mCounter;
    uint32_t mMaxSize;
}TouchInfoBuffer;


#define  SHMENTOUCHFSMTIMEOUT   (5)  //5*10 ms

typedef struct shmemTouchStateMachineTag
{
    Position mPosi;
    uint32_t mTimer;
}shmemTouchFSM;
    
void SHMEMTouch_Init(void);
void SHMEMTouch_ReceivePositionInfo(uint32_t posiX, uint32_t posiY, uint32_t state);
uint32_t SHMEMTouch_GetTouchState(void);
void SHMEMTouch_vMain(void);
void SHMEMTouch_ReadPosition(Position* pPosition);
    
#ifdef __cplusplus 
}
#endif

#endif
