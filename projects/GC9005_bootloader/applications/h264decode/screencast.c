/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-05-19     mazy         the first version
 */
#include "h264decapi.h"
#include "dwl.h"

#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

#ifdef ASIC_TRACE_SUPPORT
#include "trace.h"
#endif

#include "h264hwd_byte_stream.h"
#include "h264hwd_container.h"
#include "tb_cfg.h"
#include "tb_tiled.h"
#include "regdrv.h"

#ifdef MD5SUM
#include "tb_md5.h"
#endif

#include "tb_sw_performance.h"

#ifdef _ENABLE_2ND_CHROMA
#include "h264decapi_e.h"
#endif

#include "gc9005_hal_ccm.h"
#include "gc9005_hal_h264pp.h"
#include "gc9005_hal_gpe.h"

#include <rtthread.h>

#define DBG_TAG "SC"
#define DBG_LVL DBG_LOG
#include <rtdbg.h>

#include "h264decode.h"
#include "screencast.h"
#include "AHMIInterface.h"
#include "csi_hal_driver_flash.h"

static H264PP_HandleTypeDef h264pp = {.Instance = H264PP};

#define POOL_SM_RATE            0x72617465//"rate"
#define POOL_SM_ID              0x68323634//"h264"
#define CMD_H264_STOP           0x73746F70//"stop"
#define CMD_GET_DRV_BIN         0x47444200//"GDB0"
#define SM_CMD_SET_QR_STR       0x53515253//"SQRS"
#define TAG_PAGE_ID             2
#define TAG_SC_QR_ID            2000
#ifdef USE_TRIGGER_MOVE_SC_CONNECT_QR
#define TAG_SC_QR_MOVE_TRIGGER  3000
#endif
#ifdef USE_AUTO_JUMP_SC_PAGE
#define SCREEN_CAST_PAGE_ID     3
#define CURRENT_PAGE_ID         (WorkingPageID + 1)
#endif
#define EVENT_FLAG_SCH264PP_COMPLETE    (1 << 0)

#if (defined(ONLY_SC_USE_H264) && defined(ONLY_MP4_USE_H264)) || \
    (defined(ONLY_SC_USE_H264) && defined(SC_AND_MP4_USE_H264)) || \
    (defined(ONLY_MP4_USE_H264) && defined(SC_AND_MP4_USE_H264))
#error "ONLY_SC_USE_H264 ONLY_MP4_USE_H264 SC_AND_MP4_USE_H264 only one can be defined"
#endif

TBCfg gSCH264TbCfg;
H264DecInst gSCH264DecInst;
H264DecInput gSCH264DecInput;
H264DecOutput gSCH264DecOutput;
H264DecInfo gSCH264DecInfo;
H264DecPicture gSCH264DecPicture;

volatile ScreenCastStatus gSCStatus = SCREEN_CAST_READY;
volatile uint8_t *gH264PPAddr = NULL;
volatile uint32_t gH264PPAddrAlign = 0;
volatile uint32_t *gScreenCastWidgetClassPtr = NULL;
volatile uint32_t gScreenCastWidgetPageId = 0xFFFFFFFF;
#ifdef USE_AUTO_JUMP_SC_PAGE
volatile uint32_t gScreenCastStopJumpPageId = 0xFFFFFFFF;
#endif
volatile uint32_t gSCreenCastLastPlayPicAHMITickMs = 0;
volatile uint8_t  gScreenCastH264PPBusyFlag = 0;
volatile uint32_t gScreenCastPicWidth = 0;
volatile uint32_t gScreenCastPicHeight = 0;
volatile uint32_t gLastPacketTick = 0;
volatile uint8_t  gSCH264DecInitFlag = 0;
volatile uint8_t  gSCH264FrameRate = 0;
volatile uint8_t  gSCH264PPProStartFlag = 0;

volatile uint8_t  gSCH264WriteIdx = 0;
volatile uint8_t  gSCH264ReadIdx = 1;
volatile uint8_t  gSCH264DrawIdx = 1;

static rt_event_t gSCH264PPEvt = RT_NULL;

extern u16 WorkingPageID;
extern uint32_t StartAddrOfCVBS0Even;

uint32_t SC_Get_AvaliableDecodedPic(uint32_t pageId)
{
    if(NULL == gH264PPAddr)
    {
        return 0;
    }

#if defined(ONLY_SC_USE_H264)
    if(SCREEN_CAST_RUNNING != gSCStatus)
#else
    if((SCREEN_CAST_RUNNING != gSCStatus) || (WorkingPageID != gScreenCastWidgetPageId))
#endif
    {
        return 0;
    }

    uint32_t lastTick = gLastPacketTick;
    uint32_t curTick = rt_tick_get();
    uint32_t tickDiff = (curTick >= lastTick) ? (curTick - lastTick) : (0xFFFFFFFF - lastTick + curTick);
    if(tickDiff > rt_tick_from_millisecond(5000))
    {
        gSCStatus = SCREEN_CAST_TIMEOUT;
        gLastPacketTick = 0;
#ifdef USE_AUTO_JUMP_SC_PAGE
        if((gScreenCastStopJumpPageId != 0xFFFFFFFF) && (gScreenCastStopJumpPageId != CURRENT_PAGE_ID))
        {
            setRegValue(TAG_PAGE_ID, gScreenCastStopJumpPageId);
            gScreenCastStopJumpPageId = 0xFFFFFFFF;
        }
#endif
        return 0;
    }

    gSCH264DrawIdx = gSCH264ReadIdx;

    return (gH264PPAddrAlign + gSCH264ReadIdx * gScreenCastPicWidth * gScreenCastPicHeight);
}

void SC_H264_PP_IRQHandler(void)
{
#if defined(ONLY_SC_USE_H264)
    if((NULL == gScreenCastWidgetClassPtr) || (gSCH264PPEvt == NULL) ||
       (0xFFFFFFFF == gScreenCastWidgetPageId))
#else
    if((NULL == gScreenCastWidgetClassPtr) || (gSCH264PPEvt == NULL) ||
       (0xFFFFFFFF == gScreenCastWidgetPageId) || (WorkingPageID != gScreenCastWidgetPageId))
#endif
    {
        return ;
    }

    if(gSCH264WriteIdx == 1)
    {
        gSCH264WriteIdx = 0;
        gSCH264ReadIdx = 1;
    }
    else
    {
        gSCH264WriteIdx = 1;
        gSCH264ReadIdx = 0;
    }

    if(SCREEN_CAST_READY == gSCStatus)
    {
#ifdef USE_TRIGGER_MOVE_SC_CONNECT_QR
        setRegValue(TAG_SC_QR_MOVE_TRIGGER, 1);  //不显示二维码
#endif
        gSCStatus = SCREEN_CAST_RUNNING;
    }
    gScreenCastH264PPBusyFlag = 0;

    uint32_t evtSet = EVENT_FLAG_SCH264PP_COMPLETE;
    rt_event_send(gSCH264PPEvt, evtSet);
}

void SC_H264_StartPPPro(uint32_t imageDataAddr, H264DecInfo *info)
{
    gSCH264PPProStartFlag = 1;

    if((gSCH264DrawIdx == gSCH264WriteIdx) || (WorkingPageID != gScreenCastWidgetPageId))
    {
        return ;
    }

    rt_uint32_t e;
    rt_err_t ret = rt_event_recv(gSCH264PPEvt, EVENT_FLAG_SCH264PP_COMPLETE,
                  RT_EVENT_FLAG_AND | RT_EVENT_FLAG_CLEAR,
                  RT_WAITING_NO, &e);
    if(RT_EOK != ret)
    {
        return ;
    }

    if(NULL == gH264PPAddr)
    {
#if defined(DDR_CAP_8M_MACRO)
#error GC9508 does not support screen cast
#elif defined(DDR_CAP_16M_MACRO)
        if(StartAddrOfCVBS0Even != 0)
        {
            gH264PPAddr = (uint8_t *)StartAddrOfCVBS0Even;
        }
        else
        {
            gH264PPAddr = (uint8_t *)rt_malloc(info->picWidth * info->picHeight * 2 + 16);
            if(NULL == gH264PPAddr)
            {
                return ;
            }
        }
#else
        gH264PPAddr = (uint8_t *)rt_malloc(info->picWidth * info->picHeight * 2 + 16);
        if(NULL == gH264PPAddr)
        {
            return ;
        }
#endif

        uint32_t addrOffset = (uint32_t)gH264PPAddr % 16;
        if(addrOffset == 0)
        {
            gH264PPAddrAlign = (uint32_t)gH264PPAddr;
        }
        else
        {
            gH264PPAddrAlign = (uint32_t)gH264PPAddr + 16 - addrOffset;
        }
    }

    if(gScreenCastH264PPBusyFlag) return ;

    gScreenCastH264PPBusyFlag = 1;

    HAL_H264PP_StructInit(&(h264pp.Init), imageDataAddr,
            info->picHeight, info->picWidth, gH264PPAddrAlign + gSCH264WriteIdx * gScreenCastPicWidth * gScreenCastPicHeight);
    HAL_H264PP_Init(&h264pp);
    HAL_H264PP_Compress_Start(&h264pp);
    HAL_H264PP_Compress_Done_IT(&h264pp);
}

int SC_Create_H264DecodeSyncVar(void)
{
    gSCH264PPEvt = rt_event_create("sch264ppEvt", RT_IPC_FLAG_PRIO);
    if (gSCH264PPEvt == RT_NULL)
    {
        LOG_E("create sch264pp event failed.");
        return -1;
    }

    return 0;
}

void SC_H264_DecodePageRefresh(void)
{
    if (gSCH264PPEvt != RT_NULL)
    {
        gScreenCastH264PPBusyFlag = 0;
        rt_event_send(gSCH264PPEvt, EVENT_FLAG_SCH264PP_COMPLETE);
    }
}

int SC_H264_DecodeDeInit(void)
{
    LOG_E("SC_H264_DecodeDeInit.");

    if(NULL != gSCH264DecInst)
    {
        gScreenCastH264PPBusyFlag = 0;
        gSCH264DecInitFlag = 0;
        gSCStatus = SCREEN_CAST_READY;

#if defined(SC_AND_MP4_USE_H264)
        rt_thread_mdelay(200);
#endif

        H264DecRelease(gSCH264DecInst);

#if defined(DDR_CAP_8M_MACRO)
#error GC9508 does not support screen cast
#elif defined(DDR_CAP_16M_MACRO)
        if(StartAddrOfCVBS0Even == 0)
        {
            if(NULL != gH264PPAddr)
            {
                rt_free((void *)gH264PPAddr);
                gH264PPAddr = NULL;
                rt_kprintf("H264PP free\n");
            }
        }
#else
        if(NULL != gH264PPAddr)
        {
            rt_free((void *)gH264PPAddr);
            gH264PPAddr = NULL;
        }
#endif

#ifdef USE_TRIGGER_MOVE_SC_CONNECT_QR
        if(gSCStatus == SCREEN_CAST_TIMEOUT)
        {
            setRegValue(TAG_SC_QR_MOVE_TRIGGER, 0);
        }
#endif

        gSCH264WriteIdx = 0;
        gSCH264ReadIdx = 1;
        gSCH264DrawIdx = 1;

        gSCH264DecInst = NULL;
    }

    return 0;
}

int SC_H264_DecodeFrame(uint32_t dataAddr, uint32_t dataTotalLen)
{
    H264DecRet h264DecRet;
    H264DecInput *decInputPt = &gSCH264DecInput;
    H264DecOutput *decOutputPt = &gSCH264DecOutput;
    H264DecInfo *decInfoPt = &gSCH264DecInfo;
    H264DecPicture *decPicturePt = &gSCH264DecPicture;
    static uint8_t sch264DecodeSyncVarCreateFlag = 1;

    if(sch264DecodeSyncVarCreateFlag)
    {
        HAL_RCC_SetH264PreDiv(RCC_H264_CLK_DIV6);
        HAL_RCC_EnableH264CLK();

        int ret = SC_Create_H264DecodeSyncVar();
        if(ret == 0)
        {
            sch264DecodeSyncVarCreateFlag = 0;
        }
    }

    decInputPt->dataLen = dataTotalLen;
    decInputPt->pStream = (u8*)dataAddr;

    if(0 == gSCH264DecInitFlag)
    {
        TBSetDefaultCfg(&gSCH264TbCfg);

        u32 data_discard = TBGetDecDataDiscard(&gSCH264TbCfg);
        u32 bus_burst_length = gSCH264TbCfg.decParams.busBurstLength;
        u32 asic_service_priority = gSCH264TbCfg.decParams.asicServicePriority;

        u32 tiledOutput = DEC_REF_FRM_TILED_DEFAULT;
        u32 disableOutputReordering = 1;
        u32 useDisplaySmoothing = 0;

        h264DecRet = H264DecInit(&gSCH264DecInst,
                        disableOutputReordering,
                        TBGetDecIntraFreezeEnable( &gSCH264TbCfg ),
                        useDisplaySmoothing,
                        tiledOutput );
        if(h264DecRet != H264DEC_OK)
        {
            LOG_E("H264DecInit failed. %d", h264DecRet);
            return -1;
        }

        ((decContainer_t *) gSCH264DecInst)->refBufferCtrl.testFunction = TBRefbuTestMode;

        SetDecRegister(((decContainer_t *) gSCH264DecInst)->h264Regs, HWIF_DEC_OUT_TILED_E, DEC_X170_OUTPUT_FORMAT_TILED);
        SetDecRegister(((decContainer_t *) gSCH264DecInst)->h264Regs, HWIF_DEC_OUT_ENDIAN, DEC_X170_OUTPUT_PICTURE_ENDIAN);
        SetDecRegister(((decContainer_t *) gSCH264DecInst)->h264Regs, HWIF_DEC_MAX_BURST, bus_burst_length);
        if ((DWLReadAsicID() >> 16) == 0x8170U)
        {
            SetDecRegister(((decContainer_t *) gSCH264DecInst)->h264Regs, HWIF_PRIORITY_MODE, asic_service_priority);
        }
        SetDecRegister(((decContainer_t *) gSCH264DecInst)->h264Regs, HWIF_DEC_DATA_DISC_E, data_discard);

        decInputPt->skipNonReference = 0;
        decInputPt->picId = 0;

        h264DecRet = H264DecDecode(gSCH264DecInst, decInputPt, decOutputPt);
        if(H264DEC_HDRS_RDY == h264DecRet)
        {
            TBSetRefbuMemModel( &gSCH264TbCfg,
                ((decContainer_t *) gSCH264DecInst)->h264Regs,
                &((decContainer_t *) gSCH264DecInst)->refBufferCtrl);

            h264DecRet = H264DecGetInfo(gSCH264DecInst, decInfoPt);
            if(h264DecRet != H264DEC_OK)
            {
                return -1;
            }

            LOG_I("width %d, height %d", decInfoPt->picWidth, decInfoPt->picHeight);
            LOG_I("dataLen %d, dataLeft %d", decInputPt->dataLen, decOutputPt->dataLeft);

            if((gScreenCastPicWidth != decInfoPt->picWidth) || (gScreenCastPicHeight != decInfoPt->picHeight))
            {
                gScreenCastPicWidth = decInfoPt->picWidth;
                gScreenCastPicHeight = decInfoPt->picHeight;
            }

            ECLIC_Register_IRQ(H264_PP_IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 0, NULL);
        }

        rt_event_send(gSCH264PPEvt, EVENT_FLAG_SCH264PP_COMPLETE);

        gSCH264DecInitFlag = 1;
    }

    h264DecRet = H264DecDecode(gSCH264DecInst, decInputPt, decOutputPt);
    switch (h264DecRet)
    {
        case H264DEC_STREAM_NOT_SUPPORTED:
        {
            goto end;
        }
        case H264DEC_ADVANCED_TOOLS:
        {
            assert(decOutputPt->dataLeft);
            break;
        }
        case H264DEC_PIC_DECODED:
        case H264DEC_PENDING_FLUSH:
        {
//            LOG_I("dataLen %d, dataLeft %d", decInputPt->dataLen, decOutputPt->dataLeft);

            H264DecRet tmp = H264DecNextPicture(gSCH264DecInst, decPicturePt, 0);
            if(tmp != H264DEC_PIC_RDY) break;

            if(decPicturePt->nbrOfErrMBs)
            {
                LOG_E(", concealed %d", decPicturePt->nbrOfErrMBs);
                decPicturePt->nbrOfErrMBs = 0;
                if(decInputPt->picId == 0)
                {
                    SC_H264_DecodeDeInit();
                }
                goto end;
            }
            else
            {
                LOG_D("PIC %d, view %d, type %s", decPicturePt->picId,
                        decPicturePt->viewId, decPicturePt->isIdrPicture ? "IDR" : "NON-IDR");

                decInputPt->picId += 1;
            }

            SC_H264_StartPPPro((uint32_t)(gSCH264DecPicture.pOutputPicture), &gSCH264DecInfo);

            break;
        }
        case H264DEC_STRM_PROCESSED:
        case H264DEC_NONREF_PIC_SKIPPED:
        case H264DEC_STRM_ERROR:
        {
            LOG_E("stream error");
//            SC_H264_DecodeDeInit();
            goto end;
        }
        case H264DEC_OK:
        {
            break;
        }
        case H264DEC_HW_TIMEOUT:
        {
            LOG_E("Timeout");
            goto end;
        }
        default:
        {
            LOG_E("FATAL ERROR: %d", h264DecRet);
            SC_H264_DecodeDeInit();
            goto end;
        }
    }

end:
    return 0;
}

void rx_264Stream(void* parameter)
{
    uint8_t  resp[8];
    uint8_t  rxBuf[12];
    uint32_t addr = 0;
    uint32_t size = 0;
    static uint32_t maxH264StreamSize = 0;
    static uint32_t wlanFwAddr = 0;

    rt_mq_t mqPtr = HAL_SharedRAM_Get_MQPtr(0);
    if(NULL == mqPtr)
    {
        LOG_E("Get MQ failed.");
    }

    while(1)
    {
        if(NULL == mqPtr)
        {
            rt_thread_mdelay(100);
            continue;
        }

        rt_memset(rxBuf, 0, sizeof(rxBuf));
        rt_memset(resp,  0, sizeof(resp));

        rt_err_t err = rt_mq_recv(mqPtr, rxBuf, sizeof(rxBuf), RT_WAITING_FOREVER);
        if (err != RT_EOK)
        {
            continue;
        }

        uint32_t id = ReadUint32_BigEndian(rxBuf);
        if(id == POOL_SM_RATE)
        {
            uint32_t frameRate = ReadUint32_BigEndian(&rxBuf[4]);
            if(gSCH264FrameRate != frameRate)
            {
                gSCH264FrameRate = frameRate;
            }
#ifdef USE_AUTO_JUMP_SC_PAGE
            if((CURRENT_PAGE_ID != SCREEN_CAST_PAGE_ID) && (gScreenCastStopJumpPageId != CURRENT_PAGE_ID))
            {
                gScreenCastStopJumpPageId = CURRENT_PAGE_ID;
                setRegValue(TAG_PAGE_ID, SCREEN_CAST_PAGE_ID);
                rt_thread_mdelay(20);
            }
#endif
            gLastPacketTick = rt_tick_get();
            goto __resp;
        }
        else if(id == SM_CMD_SET_QR_STR)
        {
            uint32_t qrStringAddr = ReadUint32_BigEndian(&rxBuf[4]);
            uint16_t qrStringLen  = ReadUint32_BigEndian(&rxBuf[8]);
            if(qrStringLen > 480)
            {
                qrStringLen = 480;
            }
#ifdef USE_TRIGGER_MOVE_SC_CONNECT_QR
            setRegValue(TAG_SC_QR_MOVE_TRIGGER, 0);  //显示二维码
#endif
            setStrRegValue(TAG_SC_QR_ID, (char*)qrStringAddr, qrStringLen);
            gLastPacketTick = rt_tick_get();
            LOG_I("get screen cast qr code.");
            LOG_I("%s.", (char*)qrStringAddr);
            goto __resp;
        }
        else if(id == POOL_SM_ID)
        {
            addr = ReadUint32_BigEndian(&rxBuf[4]);
            size = ReadUint32_BigEndian(&rxBuf[8]);
            if(size > maxH264StreamSize)
            {
                maxH264StreamSize = size;
            }

            gLastPacketTick = rt_tick_get();
            LOG_I("new packet size %d, max size %d.", size, maxH264StreamSize);

#if defined(SC_AND_MP4_USE_H264) || defined(USE_AUTO_JUMP_SC_PAGE)
            if((SCREEN_CAST_TIMEOUT == gSCStatus) || (WorkingPageID != gScreenCastWidgetPageId))
            {
                LOG_I("screen cast timeout.");
                SC_H264_DecodeDeInit();
                goto __resp;
            }
#endif
        }
        else if(id == CMD_H264_STOP)
        {
#ifdef USE_AUTO_JUMP_SC_PAGE
            if((gScreenCastStopJumpPageId != 0xFFFFFFFF) && (gScreenCastStopJumpPageId != CURRENT_PAGE_ID))
            {
                setRegValue(TAG_PAGE_ID, gScreenCastStopJumpPageId);
                gScreenCastStopJumpPageId = 0xFFFFFFFF;
            }
#endif
            SC_H264_DecodeDeInit();
#ifdef USE_TRIGGER_MOVE_SC_CONNECT_QR
            setRegValue(TAG_SC_QR_MOVE_TRIGGER, 0);
#endif
            LOG_W("stop screen cast.");
            goto __resp;
        }
        else if(id == CMD_GET_DRV_BIN)
        {
            uint32_t op = ReadUint32_BigEndian(&rxBuf[4]);
            if(0x6D == op)
            {
                if(0 != wlanFwAddr)
                {
                    rt_free_align((void *)wlanFwAddr);
                }

                uint32_t wlanFWLen = 0;
                while(csi_hal_internal_flash_take_sem_for_driver() != 1);
                csi_hal_internal_flash_read(0xA0080000, 4, (uint8_t *)(&wlanFWLen));  //wlanfw and crc
                csi_hal_internal_flash_give_sem_for_driver();
                if(wlanFWLen > 500*1024)
                {
                    wlanFwAddr = 0;
                    WriteUint32_BigEndian(&rxBuf[4], 0);
                    LOG_E("wlan firmware len error. %d", wlanFWLen);
                }
                else
                {
                    uint8_t *fw = (uint8_t *)rt_malloc_align(wlanFWLen + 4, 64);  //cache line align by 64 bytes
                    if(NULL != fw)
                    {
                        *(uint32_t *)fw = wlanFWLen;
                        while(csi_hal_internal_flash_take_sem_for_driver() != 1);
                        csi_hal_internal_flash_read(0xA0080000 + 2048, wlanFWLen, fw+4);
                        csi_hal_internal_flash_give_sem_for_driver();
//                        uint32_t readCnt = wlanFWLen / (16*1024);
//                        uint32_t readRemainLen = wlanFWLen % (16*1024);
//                        for(int i=0; i<readCnt; i++)
//                        {
//                            while(csi_hal_internal_flash_take_sem_for_driver() != 1);
//                            uint32_t addrStart = 0xA0080000 + 2048 + i*16*1024;
//                            csi_hal_internal_flash_read(addrStart, 16*1024, fw+4+i*16*1024);
//                            csi_hal_internal_flash_give_sem_for_driver();
//                            rt_thread_mdelay(1);
//                        }
//                        if(0 != readRemainLen)
//                        {
//                            while(csi_hal_internal_flash_take_sem_for_driver() != 1);
//                            uint32_t addrStart = 0xA0080000 + 2048 + readCnt*16*1024;
//                            csi_hal_internal_flash_read(addrStart, readRemainLen, fw+4+readCnt*16*1024);
//                            csi_hal_internal_flash_give_sem_for_driver();
//                        }
                        WriteUint32_BigEndian(&rxBuf[4], (uint32_t)fw);
                        ccm_FlushInvalidateDCache_by_Addr(fw, (int32_t)(wlanFWLen + 4));
                        wlanFwAddr = (uint32_t)fw;
                        LOG_I("get wlan firmware.");
                    }
                    else
                    {
                        wlanFwAddr = 0;
                        WriteUint32_BigEndian(&rxBuf[4], 0);
                        LOG_E("wlan firmware malloc failed. %d", wlanFWLen);
                    }
                }
                csi_hal_internal_flash_give_sem_for_driver();
            }
            else if(0x72 == op)
            {
                uint32_t addr = ReadUint32_BigEndian(&rxBuf[8]);
                if(0 != wlanFwAddr)
                {
                    rt_free_align((void *)wlanFwAddr);
                    wlanFwAddr = 0;
                }
                if(addr == wlanFwAddr)
                {
                    LOG_I("free wlan firmware.");
                }
            }
            else
            {

            }
            goto __resp;
        }
        else
        {
            gSCStatus = SCREEN_CAST_EXCEPTION;
            goto __resp;
        }

        if((0 != addr) && (*((uint32_t*)addr) == 0x01000000))
        {
            if(0 == gSCH264DecInitFlag)
            {
                uint8_t loopFlag = 1;
                uint32_t aadrTmp = addr;
                while(loopFlag)
                {
                    uint32_t head = *((uint32_t*)aadrTmp);
                    if(head != 0x01000000)
                    {
                        aadrTmp += 1;
                        continue;
                    }
                    aadrTmp += 4;
                    uint8_t type = *((uint8_t*)aadrTmp) & 0x1F;
                    switch(type)
                    {
                    case 6:  //0x06  SEI 补充信息单元
                        break;
                    case 7:  //0x67 || 0x27  SPS 序列参数集
                        break;
                    case 8:  //0x68 || 0x28  PPS 图像参数集
                        break;
                    case 5:  //0x65  IDR 独立帧
                        LOG_W("screen cast restart.");
                        SC_H264_DecodeFrame(addr, size);
                        loopFlag = 0;
                        break;
                    case 1:  //0x41  !IDR 非独立帧即参考帧
                        loopFlag = 0;
                        break;
                    default:
                        loopFlag = 0;
                        break;
                    }
                }
            }
            else
            {
                SC_H264_DecodeFrame(addr, size);
            }
            ccm_InvalidateDCache_by_Addr((void *)addr, size);
        }

__resp:
        rt_memcpy(resp, rxBuf, 8);
        int32_t ret = HAL_SharedRAM_Send_NormalMsg(0, resp, sizeof(resp));
        rt_kprintf("resp cpu0 sr msg %d\n", ret);
    }
}

int screencast_init(void)
{
    rt_thread_t tid01 = RT_NULL;
    tid01 = rt_thread_create("rx_264", rx_264Stream, NULL, 4096, 15, 5);
    if (tid01 != RT_NULL) {
        rt_thread_startup(tid01);
    } else {
        LOG_E("failed to create rx_264Stream thread.");
        return -1;
    }

    return 0;
}

void switch_page(int argc, char *argv[])
{
    if(argc != 2)
    {
        return ;
    }

    int page = atoi(argv[1]);
    if(page < 0xFFFF)
    {
        setRegValue(TAG_PAGE_ID, page);
    }
}
MSH_CMD_EXPORT(switch_page, switch_page fun)

