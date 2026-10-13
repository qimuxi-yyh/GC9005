/**
  ******************************************************************************
  * @file    gc90x_sharememory.h
  * @author  GraphichinaSX Team
  * @version V1.0.0
  * @date    12-April-2019
  * @brief   This file contains all the functions prototypes for the ShareMemory 
  *          firmware library.
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __GC900x_SHMEMMANAGE_H
#define __GC900x_SHMEMMANAGE_H

#include "gc90x_shmemtransport.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/


/** 
  * @brief  ShareMemory OPCode 
  */
     
#define TagValueStructSize          (8)
#define TagValueHeadSize            (8)
    
#define TagIDStructSize             (4)
#define ReadTagsHeadSize            (8)
#define MaxNumberOfReadTags         (50)

#define SendStringHeadSize          (12)

#define ReadStringFrameSize         (12)

#define SendTouchInfoFrameSize      (16)
#define SendTouchInfoFrameWordSize  (4)

#define PeripheralConfigStructSize  (4)
#define PeripheralConfigHeadSize    (16)

#define TestCpu1FrameSize           (4)
#define TestCpu1FrameWordSize       (1)

#define opNULL0                     (0)     
#define opSendTags                  (1)
#define opResponseSendTags          (2)
#define opReadTags                  (3)
#define opResponseReadTags          (4)
#define opSendString                (5)
#define opResponseSendString        (6)
#define opReadString                (7)
#define opResponseReadString        (8)
#define opSendTouchInfo             (9)
#define opNULL1                     (10)
#define opCPU1SendTag               (11)
#define opResponseCPU1SendTag       (12)
#define opSendLog                   (13)
#define opResponseSendLog           (14)
#define opConfigBuzzer              (15)
#define opResponseConfigBuzzer      (16)
#define opConfigTouchSceen          (17)
#define opResponseConfigTouchSceen  (18)
#define opPlaySoundControl          (19)
#define opResponsePlaySoundControl  (20)
#define opCPU1SendStrTag            (21)
#define opResponseCPU1SendStrTag    (22)
#define opSendRegs                  (23)
#define opResponseSendRegs          (24)
#define opSendStringReg             (25)
#define opResponseSendStringReg     (26)
#define opConfigDisplay             (27)
#define opResponseConfigDisplay     (28)
#define opCopyPaste          		(29)
#define opResponseCopyPaste  		(30)
#define opSendDrawDone          	(31)
#define opResponseSendDrawDone  	(32)
#define opSetChangeElementPosition  (33)
#define opResSetChangeElementPosition  (34)

#define opConfigUART                    (3001)
#define opResponseConfigUART            (3002)
#define opConfigCAN                     (3003)
#define opResponseConfigCAN             (3004)
#define opReadCPU0StringInfo            (3005)
#define opResponseReadCPU0StringInfo    (3006)

#define SHMEMConfigBuzzerPlay           (1)

#define SHMEMConfigBuzzerFrequence      (1)
#define SHMEMConfigBuzzerDuty           (2)

#define SHMEMConfigTouchSceenSound      (1)
#define SHMEMConfigTouchSceenDelay      (2)

#define SHMEMPlaySoundControlPlay       (1)
#define SHMEMPlaySoundControlPause      (2)
#define SHMEMPlaySoundControlResume     (3)
#define SHMEMPlaySoundControlStop       (4)

#define SHMEMConfigDisplayContrast          (1)
#define SHMEMConfigDisplayBright            (2)
#define SHMEMConfigDisplaySaturability      (3)

#define CPU0StringInfoSoftVersion       (1)

#define opTestCpu1ForSLT            (5001)

//#define FrameHeadOffSet                  (0x00)
#define FrameOpCodeOffSet                (0x00)
#define FrameTagNumOffSet                (0x04)
#define FrameFirsIDOffSet                (0x08)
#define FrameFirsValueOffSet             (0x0C)
#define FrameStringTagIDOffSet           (0x04)
#define FrameStringLengthOffSet          (0x08)
#define FrameFirsCharOffSet              (0x0C)
#define FramePosiXOffset                 (0x04)
#define FramePosiYOffset                 (0x08)
#define FrameTouchStateOffset            (0x0C)

//#define FrameHeadWordOffSet                  (0x00)
#define FrameOpCodeWordOffSet                (0x00)
#define FrameTagNumWordOffSet                (0x01)
#define FrameFirsIDWordOffSet                (0x02)
#define FrameFirsValueWordOffSet             (0x03)
#define FrameStringTagIDWordOffSet           (0x01)
#define FrameStringLengthWordOffSet          (0x02)
#define FrameFirsCharWordOffSet              (0x03)
#define FramePosiXWordOffset                 (0x01)
#define FramePosiYWordOffset                 (0x02)
#define FrameTouchStateWordOffset            (0x03)

#define FrameResponseStateOffSet             (0x02)

#define FramePeripheralIDOffSet              (0x04)
#define FrameParaTypeOffSet                  (0x08)
#define FrameParaLenOffSet                   (0x0C)
#define FrameParaStartOffSet                 (0x10)

#define FramePeripheralIDWordOffSet          (0x01)
#define FrameParaTypeWordOffSet              (0x02)
#define FrameParaLenWordOffSet               (0x03)
#define FrameParaStartWordOffSet             (0x04)

#define MinimumFrameWordSize                 (1)

#define FRAMEIDMASK                         (0x0000FFFF)

#define ResponseFlagMask            (0x80000000)
#define OpCodeMask                  (0x7FFF0000)

#define NoResponse              (0)
#define NeedResponse            (1)

#define SlotNumberOfResponseInfo    (20)
#define SlotNumberOfCMDInfo         SlotNumberOfBuffer

#define MaxTimeForResponse          (2000)      //2000ms = 2s

#define ExecuteSuccess              (1)
#define ExecuteFrameError           (2)
#define ExecuteFailed               (3)

#define SHMEMStringBufferMaxSize    (480)

#define     SOURCE1IMM_SOURCE2IMM           0x0000
#define     SOURCE1TAG_SOURCE2IMM           0x4000
#define     SOURCE1IMM_SOURCE2TAG           0x8000
#define     SOURCE1TAG_SOURCE2TAG           0xC000

#define     SET_MOVE_CODE                       0x0060
#define     SET_ZOOM_CODE                       0x0061
#define     SET_ROTATION_CENTER_CODE            0x0062
#define     SET_ROTATION_ANGLE_CODE             0x0063
#define     SET_PROJECTION_CODE                 0x0064
#define     SET_MOVE_TAG_CODE                   0x0065
#define     SET_ZOOM_TAG_CODE                   0x0066
#define     SET_ROTATION_CENTER_TAG_CODE        0x0067
#define     SET_ROTATION_ANGLE_TAG_CODE         0x0068
#define     SET_PROJECTION_TAG_CODE             0x0069
#define     CHANGE_MOVE_CODE                    0x0070
#define     CHANGE_ZOOM_CODE                    0x0071
#define     CHANGE_ROTATION_CENTER_CODE         0x0072
#define     CHANGE_ROTATION_ANGLE_CODE          0x0073
#define     CHANGE_PROJECTION_CODE              0x0074
#define     CHANGE_MOVE_TAG_CODE                0x0075
#define     CHANGE_ZOOM_TAG_CODE                0x0076
#define     CHANGE_ROTATION_CENTER_TAG_CODE     0x0077
#define     CHANGE_ROTATION_ANGLE_TAG_CODE      0x0078
#define     CHANGE_PROJECTION_TAG_CODE          0x0079
#define     SET_MOVE_X_CODE                     0x0080
#define     SET_MOVE_Y_CODE                     0x0081
#define     SET_ZOOM_X_CODE                     0x0082
#define     SET_ZOOM_Y_CODE                     0x0083
#define     SET_ROTATION_CENTER_X_CODE          0x0084
#define     SET_ROTATION_CENTER_Y_CODE          0x0085
#define     SET_PROJECTION_X_CODE               0x0086
#define     SET_PROJECTION_Y_CODE               0x0087
#define     SET_MOVE_X_TAG_CODE                 0x0088
#define     SET_MOVE_Y_TAG_CODE                 0x0089
#define     SET_ZOOM_X_TAG_CODE                 0x008A
#define     SET_ZOOM_Y_TAG_CODE                 0x008B
#define     SET_ROTATION_CENTER_X_TAG_CODE      0x008C
#define     SET_ROTATION_CENTER_Y_TAG_CODE      0x008D
#define     SET_PROJECTION_X_TAG_CODE           0x008E
#define     SET_PROJECTION_Y_TAG_CODE           0x008F
#define     CHANGE_MOVE_X_CODE                  0x0090
#define     CHANGE_MOVE_Y_CODE                  0x0091
#define     CHANGE_ZOOM_X_CODE                  0x0092
#define     CHANGE_ZOOM_Y_CODE                  0x0093
#define     CHANGE_ROTATION_CENTER_X_CODE       0x0094
#define     CHANGE_ROTATION_CENTER_Y_CODE       0x0095
#define     CHANGE_PROJECTION_X_CODE            0x0096
#define     CHANGE_PROJECTION_Y_CODE            0x0097
#define     CHANGE_MOVE_X_TAG_CODE              0x0098
#define     CHANGE_MOVE_Y_TAG_CODE              0x0099
#define     CHANGE_ZOOM_X_TAG_CODE              0x009A
#define     CHANGE_ZOOM_Y_TAG_CODE              0x009B
#define     CHANGE_ROTATION_CENTER_X_TAG_CODE   0x009C
#define     CHANGE_ROTATION_CENTER_Y_TAG_CODE   0x009D
#define     CHANGE_PROJECTION_X_TAG_CODE        0x009E
#define     CHANGE_PROJECTION_Y_TAG_CODE        0x009F
#define     SET_SCALE_CENTER_CODE           0x00A0
#define     SET_SCALE_CENTER_TAG_CODE       0x00A1
#define     SET_SCALE_CENTER_X_CODE         0x00A2
#define     SET_SCALE_CENTER_X_TAG_CODE     0x00A3
#define     SET_SCALE_CENTER_Y_CODE         0x00A4
#define     SET_SCALE_CENTER_Y_TAG_CODE     0x00A5
#define     CHANGE_SCALE_CENTER_CODE            0x00A6
#define     CHANGE_SCALE_CENTER_TAG_CODE        0x00A7
#define     CHANGE_SCALE_CENTER_X_CODE          0x00A8
#define     CHANGE_SCALE_CENTER_X_TAG_CODE      0x00A9
#define     CHANGE_SCALE_CENTER_Y_CODE          0x00AA
#define     CHANGE_SCALE_CENTER_Y_TAG_CODE      0x00AB

#define     CANVAS_LINE_TO_CODE             0x0219
#define     CANVAS_MOVE_TO_CODE             0x021a
#define     CANVAS_DRAW_IMG_CODE                0x021d



/** 
  * @brief  send value data struct by share memory.
  */  
typedef struct ShareMemorySendValue
{
    uint32_t mID;
    uint32_t mValue;
} SendValueType;

typedef void (*WriteReg_RespCallback)(uint32_t num, SendValueType* pReg);
typedef void (*WriteStrReg_RespCallback)(uint32_t num, uint32_t id, uint8_t* str);


typedef struct ShareMemoryResponseDef
{
    uint32_t                mOpcode;
    uint32_t                mFrameID;
    ResponseCB              mResponseCB;
    uint32_t                mWaitTime;
    SHMemSendState          mState;
    uint32_t*               pData;
    uint32_t                mSize;
}ResponseInfo;


typedef struct ShareMemoryCopyPaste
{
    uint16_t PageID;
    uint16_t Copy_LTPoint_X;
	uint16_t Copy_LTPoint_Y;
	uint16_t Copy_RBPoint_X;
	uint16_t Copy_RBPoint_Y;
	uint16_t Paste_Point_X;
	uint16_t Paste_Point_Y;
	uint16_t WidgetID;
} CopyPasteType;
	
/** @defgroup GPIO_Exported_Functions
  * @{
  */

void AllocMemoryForResponseInfoArrayBuffer(void);

void InitQueues(void);

uint32_t GetUnusedResponseInfoIndex(uint32_t opCode, uint32_t frameID, ResponseCB cbfunc, uint32_t waitTime);
uint32_t GetResponseStateByIndex(uint32_t index,  SHMemSendState* pState);

uint32_t ClearCMDInfoSlotByIndex(uint32_t index);
uint32_t GetUnusedCMDInfoSlotByIndex(CMDInfoForTransport *pCMDInfo);

void ShareMemory_PrepareData(uint32_t OPCode, uint32_t DataNumber, uint16_t* pID, uint32_t* pData);

uint32_t ShareMemory_SendDataFrame(uint32_t response, uint32_t DataNumber, SendValueType* pData, uint32_t wait,  SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc);
uint32_t ShareMemory_ReadDataFrame(uint32_t DataNumber, uint32_t* pData, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc);
uint32_t ShareMemory_SendStringFrame(uint32_t response, uint32_t ID, uint32_t DataNumber, uint8_t* pData, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc);
uint32_t ShareMemory_ReadStringFrame( uint32_t ID, uint32_t DataNumber, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc);
uint32_t ShareMemory_SendTouchInfoFrame( uint32_t posiX, uint32_t posiY, uint32_t touchState, uint32_t wait, SendFrameCB sendFramecbfunc);
uint32_t ShareMemory_SendTestCpu1Frame(uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc);
uint32_t ShareMemory_BuzzerConfigFrame(uint32_t response, uint32_t paraType, uint32_t para, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc);
uint32_t ShareMemory_TouchSceenConfigFrame(uint32_t response, uint32_t paraType, uint32_t para, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc);
uint32_t ShareMemory_PlaySoundControlFrame(uint32_t response, uint32_t paraType, uint32_t para, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc);
uint32_t ShareMemory_DisplayConfigFrame(uint32_t response, uint32_t paraType, uint32_t para, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc);
uint32_t ShareMemory_CopyPasteFrame(uint32_t response, uint32_t paraType, uint32_t* para, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc);
uint32_t ShareMemory_SendRegsFrame(uint32_t response, uint32_t DataNumber, SendValueType* pData, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc);
uint32_t ShareMemory_SendStringRegFrame(uint32_t ID, uint32_t DataNumber, uint8_t* pData, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc);


uint32_t WaitForResponse(void);
void SHMEM_Function(void);


void ReceiveDataCBForQueue(uint32_t* buffer, uint32_t size);

#define ShMemSendRegs(response, DataNumber, pData, wait, sendFramecbfunc, responsecbfunc)       ShareMemory_SendDataFrame( response, DataNumber, pData, wait, sendFramecbfunc, responsecbfunc)
#define ShMemSendRegsWithoutWait(response, DataNumber, pData, sendFramecbfunc, responsecbfunc)  ShareMemory_SendDataFrame( response, DataNumber, pData, 0, sendFramecbfunc, responsecbfunc)
#define ShMemSendRegsWithoutResponse(DataNumber, pData, wait, sendFramecbfunc)                  ShareMemory_SendDataFrame( NoResponse, DataNumber, pData, wait, sendFramecbfunc, 0)
#define ShMemSendRegsWithoutWaitOrResponse(DataNumber, pData)                                   ShareMemory_SendDataFrame( NoResponse, DataNumber, pData, 0, 0, 0)
#define shMemSendRegsAndReadback(DataNumber, pData, wait, sendFramecbfunc, responsecbfunc)      ShareMemory_SendRegsFrame(NeedResponse, DataNumber, pData, wait, sendFramecbfunc, responsecbfunc)

#define ShMemReadRegs(DataNumber, pData, wait, sendFramecbfunc, responsecbfunc)                 ShareMemory_ReadDataFrame(DataNumber, pData, wait, sendFramecbfunc, responsecbfunc)
#define ShMemReadRegsWithoutWait(DataNumber, pData, sendFramecbfunc, responsecbfunc)            ShareMemory_ReadDataFrame(DataNumber, pData, 0, sendFramecbfunc, responsecbfunc)


#define ShMemSendString(response, ID, DataNumber, pData, wait, sendFramecbfunc, responsecbfunc)         ShareMemory_SendStringFrame(response, ID, DataNumber, pData, wait, sendFramecbfunc, responsecbfunc)
#define ShMemSendStringWithoutWait(response, ID, DataNumber, pData, sendFramecbfunc, responsecbfunc)    ShareMemory_SendStringFrame(response, ID, DataNumber, pData, 0, sendFramecbfunc, responsecbfunc)
#define ShMemSendStringWithoutResponse(ID, DataNumber, pData, wait, sendFramecbfunc)                    ShareMemory_SendStringFrame(NoResponse, ID, DataNumber, pData, wait, sendFramecbfunc, 0)
#define ShMemSendStringWithoutWaitOrResponse(ID, DataNumber, pData)                                     ShareMemory_SendStringFrame(NoResponse, ID, DataNumber, pData, 0, 0, 0)
#define ShMemSendStringAndReadback(ID, DataNumber, pData, wait, sendFramecbfunc, responsecbfunc)        ShareMemory_SendStringRegFrame(ID, DataNumber, pData, wait, sendFramecbfunc, responsecbfunc)

#define ShMemReadString( ID, DataNumber, wait, sendFramecbfunc, responsecbfunc)                         ShareMemory_ReadStringFrame( ID, DataNumber, wait, sendFramecbfunc, responsecbfunc)
#define ShMemReadStringWithoutWait( ID, DataNumber,sendFramecbfunc, responsecbfunc)                     ShareMemory_ReadStringFrame( ID, DataNumber, 0, sendFramecbfunc, responsecbfunc)

#define ShMemSendTouchInfo(posiX, posiY, touchState, wait, sendFramecbfunc)             ShareMemory_SendTouchInfoFrame( posiX, posiY, touchState, wait, sendFramecbfunc)
#define ShMemSendTouchInfoWithoutWait(posiX, posiY, touchState)                         ShareMemory_SendTouchInfoFrame( posiX, posiY, touchState, 0, 0)


#define ShMemBuzzerConfig(response, paraType, para, wait, sendFramecbfunc, responsecbfunc)          ShareMemory_BuzzerConfigFrame(response, paraType, para, wait, sendFramecbfunc, responsecbfunc)
#define ShMemBuzzerConfigWithoutWaitOrResponse(paraType, para)                                      ShareMemory_BuzzerConfigFrame(NoResponse, paraType, para, 0, 0, 0)	

#define ShMemTouchSceenConfig(response, paraType, para, wait, sendFramecbfunc, responsecbfunc)          ShareMemory_TouchSceenConfigFrame(response, paraType, para, wait, sendFramecbfunc, responsecbfunc)
#define ShMemTouchSceenConfigWithoutWaitOrResponse(paraType, para)                                      ShareMemory_TouchSceenConfigFrame(NoResponse, paraType, para, 0, 0, 0)	

#define ShMemPlaySoundControl(response, paraType, para, wait, sendFramecbfunc, responsecbfunc)          ShareMemory_PlaySoundControlFrame(response, paraType, para, wait, sendFramecbfunc, responsecbfunc)
#define ShMemPlaySoundControlWithoutWaitOrResponse(paraType, para)                                      ShareMemory_PlaySoundControlFrame(NoResponse, paraType, para, 0, 0, 0)	

#define ShMemConfigDisplay(response, paraType, para, wait, sendFramecbfunc, responsecbfunc)          ShareMemory_DisplayConfigFrame(response, paraType, para, wait, sendFramecbfunc, responsecbfunc)
#define ShMemConfigDisplayWithoutWaitOrResponse(paraType, para)                                      ShareMemory_DisplayConfigFrame(NoResponse, paraType, para, 0, 0, 0)	

#define ShMemCopyPaste(response, paraType, para, wait, sendFramecbfunc, responsecbfunc)          ShareMemory_CopyPasteFrame(response, paraType, para, wait, sendFramecbfunc, responsecbfunc)
#define ShMemCopyPasteWithoutWaitOrResponse(paraType, para)                                      ShareMemory_CopyPasteFrame(NoResponse, paraType, para, 0, 0, 0)	

void ShareMemory_RegisterWriteRegCallback(WriteReg_RespCallback func);
void ShareMemory_RegisterWriteStrRegCallback(WriteStrReg_RespCallback func);

uint32_t ShareMemory_SendActionInstructionImm(uint32_t response, uint16_t code, uint16_t targetRegID, uint16_t imm, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc);
uint32_t ShareMemory_SendActionInstructionReg(uint32_t response, uint16_t code, uint16_t targetRegID, uint16_t sourceReg, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc);
uint32_t ShareMemory_SendActionInstructionTwoPara(uint32_t response, uint16_t code, uint16_t targetRegID, uint16_t paraType, uint32_t source1, uint32_t source2, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc);

#ifdef __cplusplus
}
#endif

#endif /* __GC900x_SHAREMEMORY_H */
