/**
  ******************************************************************************
  * @file    gc90x_sharememory.c
  * @author  GraphichinaSX Team
  * @version V1.0.0
  * @date    12-April-2019
  * @brief   This file provides all the ShareMemory firmware functions.
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include <stdio.h>
#include <stdlib.h>
#include "gc90x_shmemmanage.h"
#include "AHMIInterface.h"
#include "publicDefine.h"
#include "gc90x_initial.h"
#include "gc90x_display.h"
#include "shmem_touch.h"

#include "cpu1_suspend.h"
#include "ABdriver.h"

char StringBufferForShareMemory[SHMEMStringBufferMaxSize] = {0};

extern QueueManageInfo queueManage1;

extern QueueManageInfo queueManage2;

static uint16_t UnionFrameID = 0;

///* Send frame manage infomation struct array. */
//SendManageInfo ManageInfoArray[SlotNumberOfBuffer] = {0};

/* CMD frame information with SendManageInfo. */
CMDInfoForTransport CMDInfoArray[SlotNumberOfCMDInfo] = {0};

/* Response manage infomation struct array. */
ResponseInfo ResponseInfoArray[SlotNumberOfResponseInfo] = {0}; 


void AllocMemoryForResponseInfoArrayBuffer(void)
{
    int i = 0;
    uint32_t* pointer = NULL;
    
    for(i = 0;i < SlotNumberOfResponseInfo; i++)
    {
        pointer = (uint32_t*)malloc(MaxSizeOfQueueq2);
        
        if(pointer != NULL)
        {
            ResponseInfoArray[i].pData = pointer;
            
            /* Set 0 to the buffer. */
            memset(pointer,0,MaxSizeOfQueueq2);
        }
            
    }
}


void InitCMDCommunicationStruct(void)
{
    uint32_t i = 0;
    
    AllocMemoryForResponseInfoArrayBuffer();
    
    for(i = 0; i < SlotNumberOfCMDInfo; i++)
    {
        ClearCMDInfoSlotByIndex(i);
    }
    
    for(i = 0; i < SlotNumberOfResponseInfo; i++)
    {
        ClearResponseInfoSlotByIndex(i);
    }    

}


///**
//  * @brief  Prepare Data to be send.
//  * @param  OPCode: Operation code number
//  *        This parameter can be: READWRITE or To be expanded.
//	* @param  DataNumber: Number of data transferred
//	* @param  *pID: An array pointing to the ID
//	* @param  *pData: An array pointing to data corresponding ID
//	* @retval None
//  */
//void ShareMemory_PrepareData(uint32_t OPCode, uint32_t DataNumber, uint16_t* pID, uint32_t* pData)
//{

//}

void InitCMDInfo(CMDInfoForTransport* pInfo, uint32_t opCode, uint32_t FrameID, ResponseCB responsecbfunc, uint32_t responseFlag, SendFrameCB sendFramecbfunc, uint32_t* pframeHead)   
{
    if(pInfo == NULL)
        return;
    
    pInfo->mOpCode = opCode;
    pInfo->mFrameID = FrameID;
    pInfo->mResponseCB = responsecbfunc;
    pInfo->mResponseFlag = responseFlag;
    pInfo->mSendFrameCB = sendFramecbfunc;
    
    /* Set opcode. */
    *pframeHead = (opCode << 16) | FrameID;
    
    /* Set response flag. */
    if(responseFlag == NeedResponse)
    {
        *pframeHead |= ResponseFlagMask;
    }
}

uint32_t ShareMemory_SendDrawDoneFrame(uint32_t response, uint32_t DataNumber, SendValueType* pData, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc)
{
    uint32_t size = 0;
    CMDInfoForTransport cmdInfo = {0};
    uint32_t frameheadbuffer[FrameFirsIDWordOffSet];
    
    /* Get frame size. */
    size = DataNumber * TagValueStructSize + TagValueHeadSize;
    
    /* Set frame head value.*/
    UnionFrameID++;   
    
    /* Set CMD information structor. */
    InitCMDInfo(&cmdInfo, opSendDrawDone, UnionFrameID, responsecbfunc, response, sendFramecbfunc, frameheadbuffer);
    
    /* Set number of tag. */
    frameheadbuffer[FrameTagNumWordOffSet] = DataNumber;
    
    /* Send App frame to transport layer. */
    return WriteCMDFrameToTransport(&queueManage2, size, TagValueHeadSize / 4,  frameheadbuffer, DataNumber * TagValueStructSize, (uint8_t*)pData, wait, &cmdInfo);
}

/**
  * @brief  Prepare Data to be send.
  * @param  OPCode: Operation code number
  *        This parameter can be: READWRITE or To be expanded.
	* @param  DataNumber: Number of data transferred
	* @param  *pID: An array pointing to the ID
	* @param  *pData: An array pointing to data corresponding ID
	* @retval None
  */
uint32_t ShareMemory_SendDataFrame(uint32_t response, uint32_t DataNumber, SendValueType* pData, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc)
{
    uint32_t size = 0;
    CMDInfoForTransport cmdInfo = {0};
    uint32_t frameheadbuffer[FrameFirsIDWordOffSet];
    
    /* Get frame size. */
    size = DataNumber * TagValueStructSize + TagValueHeadSize;
    
    /* Set frame head value.*/
    UnionFrameID++;
    
    /* Set CMD information structor. */
    InitCMDInfo(&cmdInfo, opCPU1SendTag, UnionFrameID, responsecbfunc, response, sendFramecbfunc, frameheadbuffer);
    
    /* Set number of tag. */
    frameheadbuffer[FrameTagNumWordOffSet] = DataNumber;
    
    /* Send App frame to transport layer. */
    return WriteCMDFrameToTransport(&queueManage2, size, TagValueHeadSize / 4,  frameheadbuffer, DataNumber * TagValueStructSize, (uint8_t*)pData, wait, &cmdInfo);
}

/**
  * @brief  Prepare Log Data to be send.
  * @param  OPCode: Operation code number
  *        This parameter can be: READWRITE or To be expanded.
	* @param  DataNumber: Number of data transferred
	* @param  *pID: An array pointing to the ID
	* @param  *pData: An array pointing to data corresponding ID
	* @retval None
  */
uint32_t ShareMemory_SendLogFrame(uint32_t response, uint32_t DataNumber, SendValueType* pData, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc)
{
    uint32_t size = 0;
    CMDInfoForTransport cmdInfo = {0};
    uint32_t frameheadbuffer[FrameFirsIDWordOffSet];
    
    /* Get frame size. */
    size = DataNumber * TagValueStructSize + TagValueHeadSize;
    
    /* Set frame head value.*/
    UnionFrameID++;
    
    /* Set CMD information structor. */
    InitCMDInfo(&cmdInfo, opSendLog, UnionFrameID, responsecbfunc, response, sendFramecbfunc, frameheadbuffer);  
    
    /* Set number of tag. */
    frameheadbuffer[FrameTagNumWordOffSet] = DataNumber;
    
    /* Send App frame to transport layer. */
    return WriteCMDFrameToTransport(&queueManage2, size, TagValueHeadSize / 4,  frameheadbuffer, DataNumber * TagValueStructSize, (uint8_t*)pData, wait, &cmdInfo);
}

/**
  * @brief  Prepare Data to be send.
  * @param  OPCode: Operation code string
  *        This parameter can be: READWRITE or To be expanded.
	* @param  DataNumber: Number of data transferred
	* @param  *pID: An array pointing to the ID
	* @param  *pData: An array pointing to data corresponding ID
	* @retval None
  */
uint32_t ShareMemory_SendStringFrame(uint32_t response, uint32_t ID, uint32_t DataNumber, uint8_t* pData, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc)
{
    uint32_t size = 0;
    CMDInfoForTransport cmdInfo = {0};
    uint32_t frameheadbuffer[FrameFirsCharWordOffSet];
    
    /* Get frame size. */
    size = DataNumber + SendStringHeadSize;
    
    /* Set frame head value.*/
    UnionFrameID++;
    
    /* Set CMD information structor. */
    InitCMDInfo(&cmdInfo, opCPU1SendStrTag, UnionFrameID, responsecbfunc, response, sendFramecbfunc, frameheadbuffer); 
        
    /* Set number of tag. */
    frameheadbuffer[FrameStringTagIDWordOffSet] = ID;
    
    /* Set number of tag. */
    frameheadbuffer[FrameStringLengthWordOffSet] = DataNumber;
    
    /* Send App frame to transport layer. */
    return WriteCMDFrameToTransport(&queueManage2, size, SendStringHeadSize / 4,  frameheadbuffer, DataNumber, (uint8_t*)pData, wait, &cmdInfo);
}

/**
  * @brief  Prepare Data to be send.
  * @param  OPCode: Operation code number
  *        This parameter can be: READWRITE or To be expanded.
	* @param  DataNumber: Number of data transferred
	* @param  *pID: An array pointing to the ID
	* @param  *pData: An array pointing to data corresponding ID
	* @retval None
  */
uint32_t ShareMemory_ReadCPU0StringInfoFrame( uint32_t infoType, uint32_t DataNumber, uint32_t wait, SendFrameCB sendFramecbfunc, ResponseCB responsecbfunc)
{
    uint32_t size = 0;
    CMDInfoForTransport cmdInfo = {0};
    uint32_t frameheadbuffer[FrameFirsCharWordOffSet];
    
    /* Get frame size. */
    size = ReadStringFrameSize;
    
    /* Set frame head value.*/
    UnionFrameID++;
    
    /* Set CMD information structor. */
    InitCMDInfo(&cmdInfo, opReadCPU0StringInfo, UnionFrameID, responsecbfunc, NeedResponse, sendFramecbfunc, frameheadbuffer); 
        
    /* Set number of tag. */
    frameheadbuffer[FrameStringTagIDWordOffSet] = infoType;
    
    /* Set number of tag. */
    frameheadbuffer[FrameStringLengthWordOffSet] = DataNumber;
    
    /* Send App frame to transport layer. */
    return WriteCMDFrameToTransport(&queueManage2, size, SendStringHeadSize / 4,  frameheadbuffer, 0, (uint8_t*)NULL, wait, &cmdInfo);
}


/**
  * @brief  Prepare Data to be send.
  * @param  OPCode: Operation code number
  *        This parameter can be: READWRITE or To be expanded.
	* @param  DataNumber: Number of data transferred
	* @param  *pID: An array pointing to the ID
	* @param  *pData: An array pointing to data corresponding ID
	* @retval None
  */
uint32_t ShareMemory_SendPeripheralParaFrame(uint32_t response, uint32_t opCode, uint32_t DevideType, uint32_t ParaType, uint8_t* pData,  uint32_t wait)
{
    
    return 0;
}


/**
  * @brief  Get unnsed response slot's index.
  * @param  size: size of frame.
  * @param  pslot: pointer to slot pointer.
  * @retval state.
  */
uint32_t GetUnusedResponseInfoIndex(uint32_t opCode, uint32_t frameID, ResponseCB cbfunc, uint32_t waitTime)
{
    uint32_t i = 0;
    
    /* Find a unuesd response struct slot. */
    for(i = 0; i < SlotNumberOfResponseInfo; i++)
    {
        /* If the slot is unused. */
        if(ResponseInfoArray[i].mState == SEND_NULL)
        {
            /* Set response struct infomation. */
            ResponseInfoArray[i].mFrameID = frameID;
            ResponseInfoArray[i].mOpcode = opCode;
            ResponseInfoArray[i].mWaitTime = waitTime/10;
            ResponseInfoArray[i].mResponseCB = cbfunc;
            ResponseInfoArray[i].mState = RESPONSE_WAITING;
            
            /* retrn the index. */
            return i;
        }
    }
    
    /* return a invalied value. */
    return 0xFFFFFFFF;
}


/**
  * @brief  Get response state by index.
  * @param  index: index of send buffer.
  * @param  pState: pointer to state.
  * @retval failed or succed.
  */
uint32_t GetResponseStateByIndex(uint32_t index,  SHMemSendState* pState)
{
    /* if the index is incalied, return FAILURE. */
    if(index > SlotNumberOfResponseInfo)
        return FAILURE;
    
    /* Get the state. */
    *pState = ResponseInfoArray[index].mState;
    
    /* Return SUCCESS*/
    return SUCCESS;
}


/**
  * @brief  Clear a response infomation struct by index.
  * @param  index: index of the struct.
  * @retval failed or succed.
  */
uint32_t ClearResponseInfoSlotByIndex(uint32_t index)
{
    uint32_t* pointer = NULL;
    /* if the index is incalied, return FAILURE. */
    if(index >= SlotNumberOfResponseInfo)
        return FAILURE;
    
    pointer = ResponseInfoArray[index].pData;
    
    /* Set 0 to the struct. */
    memset(&ResponseInfoArray[index],0,sizeof(ResponseInfo));
    
    ResponseInfoArray[index].pData = pointer;
    
    /* Set 0 to the buffer. */
    memset(pointer,0,MaxSizeOfQueueq2);
    
    /* Return SUCCESS*/
    return SUCCESS;
}


/**
  * @brief  Clear a CMD frame infomation struct by index.
  * @param  index: index of the struct.
  * @retval failed or succed.
  */
uint32_t ClearCMDInfoSlotByIndex(uint32_t index)
{
    /* if the index is incalied, return FAILURE. */
    if(index >= SlotNumberOfCMDInfo)
        return FAILURE;
    
    /* Set 0 to the struct. */
    memset(&CMDInfoArray[index],0,sizeof(CMDInfoForTransport));
    
    /* Return SUCCESS*/
    return SUCCESS;
}

/**
  * @brief  Clear a CMD frame infomation struct by index.
  * @param  index: index of the struct.
  * @retval failed or succed.
  */
uint32_t GetUnusedCMDInfoSlotByIndex(CMDInfoForTransport *pCMDInfo)
{
    uint32_t i = 0;
    
    if(pCMDInfo == NULL)
        return 0xFFFFFFFF;

    /* Find a unuesd CMD frame information struct slot. */
    for(i = 0; i < SlotNumberOfCMDInfo; i++)
    {
        if(CMDInfoArray[i].mOpCode == 0)
        {
            CMDInfoArray[i].mOpCode = pCMDInfo->mOpCode;
            CMDInfoArray[i].mFrameID = pCMDInfo->mFrameID;
            CMDInfoArray[i].mResponseCB = pCMDInfo->mResponseCB;
            CMDInfoArray[i].mResponseFlag = pCMDInfo->mResponseFlag;
            CMDInfoArray[i].mSendFrameCB = pCMDInfo->mSendFrameCB;
        }
        
        /* retrn the index. */
        return i;
    }

    /* return a invalied value. */
    return 0xFFFFFFFF;
}


/**
  * @brief  Wait for response,execute once by once.
  * @retval failed or succed.
  */
uint32_t WaitForResponse(void)
{
    uint32_t i;
    
    /* Check all response infomation struct. */
    for(i = 0; i < SlotNumberOfResponseInfo; i++)
    {
        /* If get response or time out. */
        if((ResponseInfoArray[i].mState == RESPONSE_SUCCESS) || (ResponseInfoArray[i].mState == RESPONSE_TIMEOUT))
        {
            /* The the frame has reaponse call back function. */
            if(ResponseInfoArray[i].mResponseCB != 0)
            {
                /* Execute the call back function. */
                ResponseInfoArray[i].mResponseCB(ResponseInfoArray[i].mState, ResponseInfoArray[i].pData, ResponseInfoArray[i].mSize);
                
                /* Clear the struct. */
                ClearResponseInfoSlotByIndex(i);
            }
        }
    }
    
    return SUCCESS;
}


/**
  * @brief  Timer function for share memory.
  * @param  NONE.
  * @retval NONE.
  */
//void SHMEM_Timer(void)
//{
//    int i = 0;
//    
//    /* Change used send buffer's wait time. */
//    for(i = 0; i < SlotNumberOfBuffer; i++)
//    {
//        if(ManageInfoArray[i].mState == SEND_WAITING)
//        {
//            ManageInfoArray[i].mWaitTime--;
//            
//            if(ManageInfoArray[i].mWaitTime == 0)
//            {
//                ManageInfoArray[i].mState = SEND_TIMEOUT;
//            }
//        }
//    }
//    
//    /* Change used reponse buffer's wait time. */
//    for(i = 0; i < SlotNumberOfResponseInfo; i++)
//    {
//        if(ResponseInfoArray[i].mState == RESPONSE_WAITING)
//        {
//            ResponseInfoArray[i].mWaitTime--;
//            
//            if(ResponseInfoArray[i].mWaitTime == 0)
//            {
//                ResponseInfoArray[i].mState = RESPONSE_TIMEOUT;
//            }
//        }
//    }
//}


/**
  * @brief  Handler function for Timer1.
  * @param  NONE.
  * @retval NONE.
  */
//void T5_HandlerISR(void)
//{
//	/* Clear Timer's interrupt flag*/
//    GC_TMR5->TMR5I = 1;
//	
//	/* Clear Timer's interrupt pending flag*/
//	NVIC_ClearPendingIRQ(T5_IRQn);
//    
//	/* Timer function for share memory. */
//    //SHMEM_Timer();	
//}


/**
  * @brief  Call back function for SendTags.
  * @param  responseFlag: response flag.
  * @param  state: state of result.
  * @retval FALURE or SUCCESS.
  */
uint32_t SendTagsResponse(uint32_t frameID, uint32_t DataNumber, uint32_t* pData , uint32_t wait)
{
    uint32_t size = 0;
    CMDInfoForTransport cmdInfo = {0};
    uint32_t frameheadbuffer[FrameFirsIDWordOffSet];
    
    if((DataNumber == 0) || (pData == NULL))
    {
        /* Set number of tag. */
       DataNumber = 0;
    }
    
    /* Get frame size. */
    size = DataNumber * TagValueStructSize + TagValueHeadSize;
    
    /* Set frame head value.*/
    UnionFrameID++;
    
    /* Set CMD information structor. */
    InitCMDInfo(&cmdInfo, opResponseSendTags, frameID, NULL, NoResponse, NULL, frameheadbuffer);
    
    /* Set number of tag. */
    frameheadbuffer[FrameTagNumWordOffSet] = DataNumber;
    
    /* Send App frame to transport layer. */
    return WriteCMDFrameToTransport(&queueManage2, size, TagValueHeadSize / 4,  frameheadbuffer, DataNumber * TagValueStructSize, (uint8_t*)pData, wait, &cmdInfo);
}

/**
  * @brief  Call back function for SendTags.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
extern void changeCpu0StartPart();
uint32_t SendTagsCB(uint32_t frameID, uint32_t responseFlag, uint32_t* buffer, uint32_t size)
{
	uint32_t DataNumber = 0;
    uint32_t ID = 0;
    uint32_t value = 0;
    uint32_t i = 0;
    
    BaseType_t xResult = pdFAIL;
    EventBits_t bit = 0;

    /* Get number of tags. */
    DataNumber = buffer[0];
    
    /* Check frame size. */
    if((DataNumber *2 + 1) == size)
    {
        for(i = 0; i < DataNumber; i++)
        {
            /* Get id and value. */
            ID = buffer[1 + 2*i];
            value = buffer[2 + 2*i];
#if defined(USE_AB_DRIVER)
            if(ID == INIT_CPU0_TAG)      //3000可以修改，cpu0上电后需要发送3000的sharememID
            {
                initCpu0ABpart();
            }

            if((ID == UPGRADE_SHAREMEM_TAG_ID) && (value == UPGRADE_SHAREMEM_TAG_VALUE))
            {
                Stop_KeepAlive();
                bit = xEventGroupGetBits(g_Event_cpu1_suspend);
                if((bit & CPU1_SUPEND_EVENT) != CPU1_SUPEND_EVENT)
                {
                   xEventGroupSetBits(g_Event_cpu1_suspend, CPU1_SUPEND_EVENT);
                }
            }
#endif
            /* Set tag.*/
            //SetTagValueC(ID, value);
            setRegValue(ID, value);
        }
        
        if(responseFlag)
        {
            /* Return success response. */
            SendTagsResponse(frameID, DataNumber, buffer + 1, 1000);
        }
    }
    /* Frame size error. */
    else
    {
        if(responseFlag)
        {
            /* Return frame size error response. */
            SendTagsResponse(frameID, 0, 0, 1000);
        }
            
    }
    
    
	return 0;
}


/**
  * @brief  Call back function for send Tags.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t ReadTagsResponse(uint32_t frameID, uint32_t opCode, SendValueType* pData, uint32_t DataNumber, uint32_t state, uint32_t wait)
{
    uint32_t size = 0;
    uint32_t headSize = 0;
    CMDInfoForTransport cmdInfo = {0};
    uint32_t frameheadbuffer[FrameFirsIDWordOffSet + 1] = {0};
    
    if(state ==  ExecuteSuccess)
    {
        /* Get frame size. */
        size = DataNumber * TagValueStructSize + TagValueHeadSize;
        
        headSize = TagValueHeadSize;
    }
    else
    {
        /* Get frame size. */
        size = 4 + TagValueHeadSize;
        
        headSize = size;
        
        DataNumber = 0;
        
        /* Set number of tag. */
        frameheadbuffer[FrameTagNumWordOffSet + 1] = state;
    }
    
    /* Set CMD information structor. */
    InitCMDInfo(&cmdInfo, opCode, frameID, NULL, NoResponse, NULL, frameheadbuffer);
    
    /* Set number of tag. */
    frameheadbuffer[FrameTagNumWordOffSet] = DataNumber;
    
    /* Send App frame to transport layer. */
    return WriteCMDFrameToTransport(&queueManage2, size, headSize / 4,  frameheadbuffer, DataNumber * TagValueStructSize, (uint8_t*)pData, wait, &cmdInfo);
}

/**
  * @brief  Call back function for send Tags.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t ReadTagsCB(uint32_t frameID, uint32_t responseFlag, uint32_t* buffer, uint32_t size)
{
	uint32_t DataNumber = 0;
    uint32_t ID = 0, tagID = 0;
    uint32_t value = 0;
//    uint32_t index = 0;
    uint32_t i = 0;
    uint32_t pointer[MaxNumberOfReadTags*2] = {0};
    uint32_t* pValue = 0;
    
    /* Get number of tags. */
    DataNumber = buffer[0];
    
    /* Check data number. */
    if(DataNumber > MaxNumberOfReadTags)
    {
        /* Return frame error response. */
        ReadTagsResponse(frameID, opResponseReadTags, 0, 0, ExecuteFrameError, 1000);
        
        return FAILURE;
    }
    
     /* Check frame size. */
    if((DataNumber + 1) == size)
    {
        /* Malloc space for SendValueType buffer. */
//        pointer = malloc(DataNumber*sizeof(SendValueType));
        
        /* If get space for SendValueType buffer.*/
//        if(pointer != 0)
        {
            pValue = pointer;
        }
        
        for(i = 0; i < DataNumber; i++)
        {
            ID = buffer[1 + i];
            
            /* Get value. */
//            value = getTagValue(ID);
            tagID = regID2TagID(ID);
            value = getTagValue(tagID);    

            *(pValue++) = ID;
            *(pValue++) = value;            
        }
        
        /* Return success response. */
        ReadTagsResponse(frameID, opResponseReadTags, (SendValueType *)pointer, DataNumber, ExecuteSuccess, 1000);   
        
//        free(pValue);
    }
    else
    {
        if(responseFlag)
        {
            /* Return frame size error response. */
            ReadTagsResponse(frameID, opResponseReadTags, 0, 0, ExecuteFrameError, 1000);
        }
    }
    
    
	return 0;
}

/**
  * @brief  Call back function for send string response.
  * @param  state: result.
  * @param  wait: wait time.
  * @param  pIndex: pointer to index.
  * @retval send state.
  */
uint32_t SendStringResponse(uint32_t frameID, uint32_t id, uint32_t state, uint32_t wait)
{
    uint32_t size = 0;
    CMDInfoForTransport cmdInfo = {0};
    uint32_t frameheadbuffer[FrameFirsCharWordOffSet] = {0};

    /* Get frame size. */
    size = ReadStringFrameSize;
    
    /* Set CMD information structor. */
    InitCMDInfo(&cmdInfo, opResponseSendString, frameID, NULL, NoResponse, NULL, frameheadbuffer);
        
    /* Set id of tag. */
    frameheadbuffer[FrameStringTagIDWordOffSet] = id;
    
    /* Set number of tag. */
    frameheadbuffer[FrameStringLengthWordOffSet] = state;
    
    /* Send App frame to transport layer. */
    return WriteCMDFrameToTransport(&queueManage2, size, size / 4,  frameheadbuffer, 0, (uint8_t*)NULL, wait, &cmdInfo);
}

/**
  * @brief  Call back function for send string.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t SendStringCB(uint32_t frameID, uint32_t responseFlag, uint32_t* buffer, uint32_t size)
{
	static uint32_t DataNumber = 0;
    uint32_t ID = 0;
    uint32_t state = ExecuteFrameError;
    uint32_t i = 0;
    uint8_t* tempPointer = 0;

    
    ID = *(buffer++);
    
    DataNumber = *(buffer++);
    
    /* Check data number. */
    if(((DataNumber + 3) / 4 + 2) == size)
    {
        if(DataNumber > SHMEMStringBufferMaxSize)
        {
            DataNumber = SHMEMStringBufferMaxSize;
        }
        
//        memset(StringBufferForShareMemory, 0, SHMEMStringBufferMaxSize);
        for(i = 0; i < SHMEMStringBufferMaxSize; i++)
        {
            StringBufferForShareMemory[i] = 0;
        }
        
//        memcpy(StringBufferForShareMemory, buffer, DataNumber);
        tempPointer = (uint8_t*)buffer;
        for(i = 0; i < DataNumber; i++)
        {
            StringBufferForShareMemory[i] = tempPointer[i];
        }
        
        
        /* Set string*/
        if(setStrRegValue(ID, StringBufferForShareMemory, DataNumber) == 1)
        {
            state = ExecuteSuccess;
        }
        else
        {
            state = ExecuteFailed;
        }
        
    }
    
    
    if(responseFlag)
    {
        SendStringResponse(frameID, ID, state, 1000);
    }
    
    
	return 0;
}


/**
  * @brief  Call back function for read string.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t ReadStringResponse(uint32_t frameID, uint32_t opCode, uint32_t ID, uint8_t* pData, uint32_t DataNumber, uint32_t state, uint32_t wait)
{
	uint32_t size = 0;
    uint32_t headSize = 0;
    CMDInfoForTransport cmdInfo = {0};
    uint32_t frameheadbuffer[FrameFirsCharWordOffSet + 1];
    
    if(state == ExecuteSuccess)
    {
        /* Get frame size. */
        size = DataNumber + SendStringHeadSize;
        
        headSize = SendStringHeadSize;
    }
    else
    {
        /* Get frame size. */
        size = 4 + SendStringHeadSize;
        
        headSize = size;
        
        DataNumber = 0;
        
        /* Set number of tag. */
        frameheadbuffer[FrameStringLengthWordOffSet + 1] = state;
    }
    
    /* Set CMD information structor. */
    InitCMDInfo(&cmdInfo, opCode, frameID, NULL, NoResponse, NULL, frameheadbuffer);
        
    /* Set number of tag. */
    frameheadbuffer[FrameStringTagIDWordOffSet] = ID;
    
    /* Set number of tag. */
    frameheadbuffer[FrameStringLengthWordOffSet] = DataNumber;
    
    /* Send App frame to transport layer. */
    return WriteCMDFrameToTransport(&queueManage2, size, headSize / 4,  frameheadbuffer, DataNumber, pData, wait, &cmdInfo);
}

/**
  * @brief  Call back function for read string.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t ReadStringCB(uint32_t frameID, uint32_t responseFlag, uint32_t* buffer, uint32_t size)
{
	uint32_t DataNumber = 0;
    uint32_t ID = 0;
    uint32_t i = 0;
//    uint32_t index;
//    char  temp[STRINGMAXSIZE] = {0};
    
    /* Check data number. */
    if(2 == size)
    {
        ID = buffer[0];
    
        DataNumber = buffer[1];
        
//        memset(StringBufferForShareMemory, 0, SHMEMStringBufferMaxSize);
        for(i = 0; i < SHMEMStringBufferMaxSize; i++)
        {
            StringBufferForShareMemory[i] = 0;
        }
        
        getStrRegValue(ID, StringBufferForShareMemory);
        
        if(DataNumber  > SHMEMStringBufferMaxSize) 
            DataNumber = SHMEMStringBufferMaxSize;
        
        ReadStringResponse(frameID, opResponseReadString, ID, (uint8_t *)StringBufferForShareMemory, DataNumber ,ExecuteSuccess, 1000);
        
    }
    else
    {
        ReadStringResponse(frameID, opResponseReadString, ID,0,0, ExecuteFrameError, 1000);
    }
    
	return 0;
}



/**
  * @brief  Call back function for sned touch information.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t SendTouchInfoCB(uint32_t frameID, uint32_t responseFlag, uint32_t* buffer, uint32_t size)
{
    uint32_t posiX = 0;
    uint32_t posiY = 0;
    uint32_t state = 0;
    
    if(size == 3 )
    {
        posiX = buffer[0];
        posiY = buffer[1];
        state = buffer[2];
        
        /* Send to system.*/
        SHMEMTouch_ReceivePositionInfo(posiX, posiY, state);
    }
	
	return 0;
}

/**
  * @brief  Call back function to test cpu1 for SLT.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t TestCpu1ForSLTCB(uint32_t frameID, uint32_t responseFlag, uint32_t* buffer, uint32_t size)
{
	
	return 0;
}


/**
  * @brief  Call back function for read string.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t ConfigResponse(uint32_t frameID, uint32_t opCode, uint32_t deviceID, uint32_t paraType, uint32_t state, uint32_t wait)
{
	uint32_t size = 0;
    CMDInfoForTransport cmdInfo = {0};
    uint32_t frameheadbuffer[FrameParaStartWordOffSet];
    
    /* Get frame size. */
    size = FrameParaStartOffSet;

    /* Set CMD information structor. */
    InitCMDInfo(&cmdInfo, opCode, frameID, NULL, NoResponse, NULL, frameheadbuffer);
        
    /* Set Peripheral ID. */
    frameheadbuffer[FramePeripheralIDWordOffSet] = deviceID;
    
    /* Set parameter type. */
    frameheadbuffer[FrameParaTypeWordOffSet] = paraType;
    
    /* Set state. */
    frameheadbuffer[FrameParaLenWordOffSet] = state;
    
    /* Send App frame to transport layer. */
    return WriteCMDFrameToTransport(&queueManage2, size, size / 4,  frameheadbuffer, 0, (uint8_t*)NULL, wait, &cmdInfo);
}

uint32_t ConfigBuzzerExe(int32_t paraType, uint32_t paraLen, uint32_t* pPara)
{
    uint32_t time = 0;
    if(pPara != 0)
    {
        if((paraType == SHMEMConfigBuzzerPlay) && (paraLen == 1))
        {
            time = *pPara;
            
            if(time != 0)
            {
                StartBuzzerWithDuration(time);
            }
            else
            {
                StopBuzzer();            
            }
            return ExecuteSuccess;
        }
        else
            return ExecuteFailed;
        
    }
    else
    {
        return ExecuteFailed;
    }
}

/**
  * @brief  Call back function to test cpu1 for SLT.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t ConfigBuzzerCB(uint32_t frameID, uint32_t responseFlag, uint32_t* buffer, uint32_t size)
{
    uint32_t deviceID = 0;
    uint32_t paraType = 0;
	uint32_t paraLen = 0;
    uint32_t* pPara = NULL;
    uint32_t state = 0;
//    uint32_t index = 0;
    if(size > (FrameParaStartWordOffSet - 2))
    {
        deviceID = * (buffer);
        paraType = * (buffer + 1);
        paraLen = * (buffer + 2);       
        pPara = buffer + 3;
        if(size == (paraLen + 3))
        {
            state = ConfigBuzzerExe(paraType, paraLen, pPara);
        }
        else
        {
            state = ExecuteFrameError;
        }
    }
    else
    {
       state = ExecuteFrameError; 
    }
    
    if(responseFlag)
    {
        ConfigResponse(frameID, opResponseConfigBuzzer, deviceID, paraType, state, 1000);
    }        
    
	return 0;
}

uint32_t ConfigTouchSceenExe(int32_t paraType, uint32_t paraLen, uint32_t* pPara)
{
    uint32_t on = 0;
    uint32_t time = 0;
    if(pPara != 0)
    {
        if((paraType == SHMEMConfigTouchSceenSound) && (paraLen == 1))
        {
            on = *pPara;
            
            SetTouchSoundFlag(on);
            
            return ExecuteSuccess;
        }
        else if((paraType == SHMEMConfigTouchSceenDelay) && (paraLen == 1))
        {
            time = *pPara;
            
            SetTRADCDelayTime(time);
            
            return ExecuteSuccess;
        }
        else
            return ExecuteFailed;
    }
    else
    {
        return ExecuteFailed;
    }
}

/**
  * @brief  Call back function to test cpu1 for SLT.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t ConfigTouchSceenCB(uint32_t frameID, uint32_t responseFlag, uint32_t* buffer, uint32_t size)
{
	uint32_t deviceID = 0;
    uint32_t paraType = 0;
	uint32_t paraLen = 0;
    uint32_t* pPara = NULL;
    uint32_t state = 0;
//    uint32_t index = 0;
    if(size > (FrameParaStartWordOffSet - 2))
    {
        deviceID = * (buffer);
        paraType = * (buffer + 1);
        paraLen = * (buffer + 2);       
        pPara = buffer + 3;
        if(size == (paraLen + 3))
        {
            state = ConfigTouchSceenExe(paraType, paraLen, pPara);
        }
        else
        {
            state = ExecuteFrameError;
        }
    }
    else
    {
       state = ExecuteFrameError; 
    }
    
    if(responseFlag)
    {
        ConfigResponse(frameID, opResponseConfigBuzzer, deviceID, paraType, state, 1000);
    }        
    
	return 0;
}

uint32_t ConfigDisplayExe(int32_t paraType, uint32_t paraLen, uint32_t* pPara)
{
    uint32_t para = 0;
    if(pPara != 0)
    {
        if(paraLen == 1)
        {
            para = *pPara;
            
            if(paraType == SHMEMConfigDisplayContrast)
            {

                if(SetDisplayContrast(para))
                {
                    return ExecuteSuccess;
                }
                else
                    return ExecuteFailed;
                    
            }
            else if(paraType == SHMEMConfigDisplayBright)
            {
                
                if(SetDisplayBrightness(para))
                {
                    return ExecuteSuccess;
                }
                else
                    return ExecuteFailed;
            }
            else if(paraType == SHMEMConfigDisplaySaturability)
            {
                
                if(SetDisplaySaturation(para))
                {
                    return ExecuteSuccess;
                }
                else
                    return ExecuteFailed;
            }
            else
                return ExecuteFailed;
        }
        else
            return ExecuteFailed;
    }
    else
    {
        return ExecuteFailed;
    }
}

/**
  * @brief  Call back function to test cpu1 for SLT.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t ConfigDisplayCB(uint32_t frameID, uint32_t responseFlag, uint32_t* buffer, uint32_t size)
{
	uint32_t deviceID = 0;
    uint32_t paraType = 0;
	uint32_t paraLen = 0;
    uint32_t* pPara = NULL;
    uint32_t state = 0;
//    uint32_t index = 0;
    if(size > (FrameParaStartWordOffSet - 2))
    {
        deviceID = * (buffer);
        paraType = * (buffer + 1);
        paraLen = * (buffer + 2);       
        pPara = buffer + 3;
        if(size == (paraLen + 3))
        {
            state = ConfigDisplayExe(paraType, paraLen, pPara);
        }
        else
        {
            state = ExecuteFrameError;
        }
    }
    else
    {
       state = ExecuteFrameError; 
    }
    
    if(responseFlag)
    {
        ConfigResponse(frameID, opResponseConfigDisplay, deviceID, paraType, state, 1000);
    }        
    
	return 0;
}

uint32_t PlaySoundControlExe(int32_t paraType, uint32_t paraLen, uint32_t* pPara)
{
    uint32_t id = 0;
    if(pPara != 0)
    {
        if(paraLen == 1)
        {
            id = *pPara;
            if(paraType == SHMEMPlaySoundControlPlay)
            {
                playSoundIF(id);
            }
            else if(paraType == SHMEMPlaySoundControlPause)
            {
                pauseSoundIF(id);
            }
            else if(paraType == SHMEMPlaySoundControlResume)
            {
                resumeSoundIF(id);
            }
            else if(paraType == SHMEMPlaySoundControlStop)
            {
                stopSoundIF(id);
            }
            else
            {
                return ExecuteFailed;
            }
            
            return ExecuteSuccess;
        }
        else
        {
            return ExecuteFailed;
        }
        
    }
    else
    {
        return ExecuteFailed;
    }
}

/**
  * @brief  Call back function to test cpu1 for SLT.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t PlaySoundControlCB(uint32_t frameID, uint32_t responseFlag, uint32_t* buffer, uint32_t size)
{
	uint32_t deviceID = 0;
    uint32_t paraType = 0;
	uint32_t paraLen = 0;
    uint32_t* pPara = NULL;
    uint32_t state = 0;
//    uint32_t index = 0;
    if(size > (FrameParaStartWordOffSet - 2))
    {
        deviceID = * (buffer);
        paraType = * (buffer + 1);
        paraLen = * (buffer + 2);       
        pPara = buffer + 3;
        if(size == (paraLen + 3))
        {
            state = PlaySoundControlExe(paraType, paraLen, pPara);
        }
        else
        {
            state = ExecuteFrameError;
        }
    }
    else
    {
       state = ExecuteFrameError; 
    }
    
    if(responseFlag)
    {
        ConfigResponse(frameID, opResponseConfigBuzzer, deviceID, paraType, state, 1000);
    }        
    
	return 0;
}

/**
  * @brief  Call back function to test cpu1 for SLT.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t CopyPasteCB(uint32_t frameID, uint32_t responseFlag, uint32_t* buffer, uint32_t size)
{
	CopyPasteType* pShareMemoryCopyPaste;
	uint32_t deviceID = 0;
    uint32_t paraType = 0;
//	uint32_t paraLen = 0;
//    uint32_t* pPara = NULL;
    uint32_t state = 0;
//    uint32_t index = 0;
    if(size > (FrameParaStartWordOffSet - 2))
    {
		pShareMemoryCopyPaste = (CopyPasteType*)(buffer + 3);
		CopyPaste_background(((u32)(pShareMemoryCopyPaste->PageID) << 24) | ((u32)(pShareMemoryCopyPaste->Copy_LTPoint_X) << 12) | ((u32)(pShareMemoryCopyPaste->Copy_LTPoint_Y)),
							 ((u32)(pShareMemoryCopyPaste->PageID) << 24) | ((u32)(pShareMemoryCopyPaste->Copy_RBPoint_X) << 12) | ((u32)(pShareMemoryCopyPaste->Copy_RBPoint_Y)),
								pShareMemoryCopyPaste->WidgetID,
							 ((u32)(pShareMemoryCopyPaste->Paste_Point_X << 12) | ((u32)(pShareMemoryCopyPaste->Paste_Point_Y))));
        
		state = ExecuteSuccess;
    }
    else
    {
       state = ExecuteFrameError; 
    }
    
    if(responseFlag)
    {
        ConfigResponse(frameID, opResponseCopyPaste, deviceID, paraType, state, 1000);
    }        
    
	return 0;
}

/**
  * @brief  Call back function for SendRegs.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t SendRegsCB(uint32_t frameID, uint32_t responseFlag, uint32_t* buffer, uint32_t size)
{
    uint32_t DataNumber = 0;
    uint32_t ID = 0;
    uint32_t value = 0;
//    uint32_t index = 0;
    uint32_t i = 0;
    uint32_t tagID;
    uint32_t pointer[MaxNumberOfReadTags*2] = {0};
    uint32_t* pValue = 0;
    
    /* Get number of tags. */
    DataNumber = buffer[0];
    
    /* Check frame size. */
    if((DataNumber *2 + 1) == size)
    {
        /* Check data number. */
        if(DataNumber > MaxNumberOfReadTags)
        {
            /* Return frame error response. */
            ReadTagsResponse(frameID, opResponseSendRegs, 0, 0, ExecuteFrameError, 1000);
        
            return FAILURE;
        }
        
        pValue = pointer;
        
        for(i = 0; i < DataNumber; i++)
        {
            /* Get id and value. */
            ID = buffer[1 + 2*i];
            value = buffer[2 + 2*i];
            
            /* Set tag.*/
            //SetTagValueC(ID, value);
            setRegValue(ID, value);
            
            tagID = regID2TagID(ID);
            value = getTagValue(tagID);    

            *(pValue++) = ID;
            *(pValue++) = value;       
        }
        
        if(responseFlag)
        {
            /* Return success response. */
            ReadTagsResponse(frameID, opResponseSendRegs, (SendValueType *)pointer, DataNumber, ExecuteSuccess, 1000);  
        }
    }
    /* Frame size error. */
    else
    {
        if(responseFlag)
        {
            /* Return frame size error response. */
            ReadTagsResponse(frameID, opResponseSendRegs, 0, 0, ExecuteFrameError, 1000);
        }
            
    }
    
    
	return 0;
}

/**
  * @brief  Call back function for send string and read back.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t SendStringRegCB(uint32_t frameID, uint32_t responseFlag, uint32_t* buffer, uint32_t size)
{
	static uint32_t DataNumber = 0;
    uint32_t ID = 0;
//    uint32_t index;
    uint32_t i;
//    char data[STRINGMAXSIZE] = {0};
    uint8_t* tempPointer = 0;
    
    ID = *(buffer++);
    
    DataNumber = *(buffer++);
    
    /* Check data number. */
    if(((DataNumber + 3) / 4 + 2) == size)
    {
        
        if(DataNumber > SHMEMStringBufferMaxSize)
        {
            DataNumber = SHMEMStringBufferMaxSize;
        }
        
        
//        memset(StringBufferForShareMemory, 0, SHMEMStringBufferMaxSize);
        
        for(i = 0; i < SHMEMStringBufferMaxSize; i++)
        {
            StringBufferForShareMemory[i] = 0;
        }
        
//        memcpy(StringBufferForShareMemory, buffer, DataNumber);
        tempPointer = (uint8_t*)buffer;
        for(i = 0; i < DataNumber; i++)
        {
            StringBufferForShareMemory[i] = tempPointer[i];
        }
        
        /* Set string*/
        setStrRegValue(ID, StringBufferForShareMemory, DataNumber);
        
//        memset(StringBufferForShareMemory, 0, SHMEMStringBufferMaxSize);
        for(i = 0; i < SHMEMStringBufferMaxSize; i++)
        {
            StringBufferForShareMemory[i] = 0;
        }
        
        getStrRegValue(ID, StringBufferForShareMemory);
        
        
        ReadStringResponse(frameID, opResponseSendStringReg, ID, (uint8_t *)StringBufferForShareMemory, DataNumber ,ExecuteSuccess, 1000);
        
    }
    else
    {
        ReadStringResponse(frameID, opResponseSendStringReg, ID,0,0, ExecuteFrameError, 1000);
    }
        
    
	return 0;
}

/**
  * @brief  Call back function for send string response.
  * @param  state: result.
  * @param  wait: wait time.
  * @param  pIndex: pointer to index.
  * @retval send state.
  */
uint32_t SetChangeElementPositionResponse(uint32_t frameID, uint32_t state, uint32_t wait)
{
    uint32_t size = 0;
    CMDInfoForTransport cmdInfo = {0};
    uint32_t frameheadbuffer[2] = {0};

    /* Get frame size. */
    size = 8;

    /* Set CMD information structor. */
    InitCMDInfo(&cmdInfo, opResSetChangeElementPosition, frameID, NULL, NoResponse, NULL, frameheadbuffer);

    /* Set id of tag. */
    frameheadbuffer[FrameStringTagIDWordOffSet] = state;

    /* Send App frame to transport layer. */
    return WriteCMDFrameToTransport(&queueManage2, 8, 8 / 4,  frameheadbuffer, 0, (uint8_t*)NULL, wait, &cmdInfo);
}

/**
  * @brief  Call back function for set or change element position.
  * @param  responseFlag: response flag.
  * @param  buffer: pointer to frame.
  * @param  size: size of the frame.
  * @retval FALURE or SUCCESS.
  */
uint32_t SetChangeElementPositionCB(uint32_t frameID, uint32_t responseFlag, uint32_t* buffer, uint32_t size)
{

    uint32_t i;
    uint32_t data[6] = {0};

    if(size >= 2)
    {
        for(i = 0; i < size; i++)
        {
            data[i] = buffer[i];
        }

        shParseAction((uint8_t*)data);

        if(responseFlag)
        {
            SetChangeElementPositionResponse(frameID, ExecuteSuccess, 1000);
        }
    }
    else
    {
        if(responseFlag)
        {
            SetChangeElementPositionResponse(frameID, ExecuteFrameError, 1000);
        }
    }

    return 0;
}

/**
  * @brief  Call back function for Receive Data.
  * @param  buffer: pointer to buffer.
  * @param  size: size of the buffer.
  * @retval None.
  */  
void ReceiveDataCBForQueue(uint32_t* buffer, uint32_t size)
{
    uint32_t* pointer;
    uint32_t opCode = 0;
//    uint32_t frameSize = 0;
//    uint32_t wordsize = 0;
	uint32_t responseFlag = 0;
    uint32_t i;
    uint32_t j;
    uint16_t frameID;
    uint32_t* respointer = 0;
    
//    /* word size of the buffer. */
//    wordsize = size;
    
    /* Get the pointer of thebuffer. */
    pointer = (uint32_t*)buffer;

    /*If the first word if the frame head.*/
//    if((*(pointer) & FRAMEHEADMASK) == FRAMEHEAD)
    {
        /* Get opCode and response flag. */
        opCode = *(pointer++);
		
        /* Get response flag. */
		responseFlag = opCode & ResponseFlagMask;
        
        /* Get frame ID. */
        frameID = opCode & FRAMEIDMASK;
        
        /* Get opCode. */
        opCode &= OpCodeMask;
        
        opCode >>= 16;
		
        /* If the frame is a response. */
		if((opCode %2) == 0)
		{
			for(i = 0; i < SlotNumberOfResponseInfo; i++)
			{
				if((ResponseInfoArray[i].mState == RESPONSE_WAITING) && (frameID == ResponseInfoArray[i].mFrameID) && (opCode == (ResponseInfoArray[i].mOpcode + 1)))
				{
					if(ResponseInfoArray[i].pData != NULL)
                    {
//                        ResponseInfoArray[i].pData = pointer;
//                        memcpy(ResponseInfoArray[i].pData, pointer, (size - 2) * 4);
                        respointer = ResponseInfoArray[i].pData;
                        for(j = 0; j < (size - 1); j++)
                        {
                            respointer[j] = pointer[j];
                        }
                        ResponseInfoArray[i].mSize = size - 1;
                        ResponseInfoArray[i].mState = RESPONSE_SUCCESS;
                        break;
                    }
				}
			}
		}
        else
		{
			switch(opCode)
			{
                /* Send tags, CPU0 send data to CPU1. */
				case opSendTags:
				{
                    /* Excute Send tags call back function. */
					SendTagsCB(frameID, responseFlag, pointer, size - MinimumFrameWordSize);
					break;
				}
                /* Read tags, CPU0 request data from CPU1. */
				case opReadTags:
				{
                    /* Excute read tags call back function. */
					ReadTagsCB(frameID, responseFlag, pointer, size - MinimumFrameWordSize);
					break;
				}
                /* Send string, CPU0 send a string to CPU1. */
                case opSendString:
				{
                    /* Excute send string call back function. */
					SendStringCB(frameID, responseFlag, pointer, size - MinimumFrameWordSize);
					break;
				}
                /* Read string, CPU0 request a string from CPU1. */
                case opReadString:
				{
                    /* Excute send string call back function. */
					ReadStringCB(frameID, responseFlag, pointer, size - MinimumFrameWordSize);
					break;
				}
                /**/
                case opSendTouchInfo:
                {
                    SendTouchInfoCB(frameID, responseFlag, pointer,  size - MinimumFrameWordSize);
                    break;
                }
                /* Test cpu1*/
                case opTestCpu1ForSLT:
				{
                    /* Excute test cpu1 call back function. */
					TestCpu1ForSLTCB(frameID, responseFlag, pointer, size - MinimumFrameWordSize);
					break;
				}
                case opConfigBuzzer:
                {
                    ConfigBuzzerCB(frameID, responseFlag, pointer, size - MinimumFrameWordSize);
                    break;
                }
                case opConfigTouchSceen:
                {
                    ConfigTouchSceenCB(frameID, responseFlag, pointer, size - MinimumFrameWordSize);
                    break;
                }
                case opPlaySoundControl:
                {
                    PlaySoundControlCB(frameID, responseFlag, pointer, size - MinimumFrameWordSize);
                    break;
                }
				case opCopyPaste:
                {
                    CopyPasteCB(frameID, responseFlag, pointer, size - MinimumFrameWordSize);
                    break;
                }
                /* Send tags, CPU0 send data to CPU1. */
				case opSendRegs:
				{
                    /* Excute Send tags call back function. */
					SendRegsCB(frameID, responseFlag, pointer, size - MinimumFrameWordSize);
					break;
				}
                /* Send tags, CPU0 send data to CPU1. */
				case opSendStringReg:
				{
                    /* Excute Send tags call back function. */
					SendStringRegCB(frameID, responseFlag, pointer, size - MinimumFrameWordSize);
					break;
				}
                /* Config display. */
                case opConfigDisplay:
                {
                    /* Excute Send tags call back function. */
					ConfigDisplayCB(frameID, responseFlag, pointer, size - MinimumFrameWordSize);
					break;
                }
                case opSetChangeElementPosition:
                {
                    /* Excute Send tags call back function. */
                    SetChangeElementPositionCB(frameID, responseFlag, pointer, size - MinimumFrameWordSize);
                    break;
                }
				default:
				{
					break;
				}
						
			}
		}     
    }
}

