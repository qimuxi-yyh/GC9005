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

#include "tb_sw_performance.h"

#include "gc9005_hal_ccm.h"
#include "gc9005_hal_h264pp.h"
//#include "gc9005_hal_gpe.h"

#include <rtthread.h>

#define DBG_TAG "h264"
#define DBG_LVL DBG_LOG
#include <rtdbg.h>

#include "ffmpeg_promp4.h"
#include "h264decode.h"
#include "csi_ahmi.h"
#include "csi_ahmi_i2s.h"
#include "csi_hal_driver_flash.h"
#include "csi_kernel.h"
#include "screencast.h"
#include "wdg.h"


static H264PP_HandleTypeDef h264pp = {.Instance = H264PP};
static DWLLinearMem_t streamMem;

TBCfg   tbCfg;
H264BaseInfoSt*  gH264BaseInfoPtr = NULL;
uint8_t* gPicBufPtr_PPOrigin = NULL;
uint8_t* gPicBufPtr_PP = NULL;
volatile uint8_t  gDecodeInitReadyFlag = 0;
volatile uint8_t  gH264PPBusyFlag = 0;
volatile uint32_t gCurrentH264DecodePageId = 0;
volatile uint16_t gVideoPlayerPicMaxWidth;
volatile uint16_t gVideoPlayerPicMaxHeight;
volatile uint32_t gVideoPlayerPicPPMaxSize;
static rt_mutex_t gH264Mutex = RT_NULL;
static rt_event_t gH264PPEvt = RT_NULL;

extern volatile uint32_t gMountFSSuccessFlag;
extern u16 WorkingPageID;
extern volatile uint32_t gScreenCastWidgetPageId;
extern volatile uint8_t  gSCH264PPProStartFlag;

#define EVENT_FLAG_H264PP_COMPLETE    (1 << 0)
#define EVENT_FLAG_H264DECODE_INIT    (1 << 1)

#define videototaltime_tagid 2070
#define videotime_tagid 2069

void SC_H264_PP_IRQHandler(void);

void H264_PP_IRQHandler(void)
{
    rt_interrupt_enter();

    //若是ECLIC_Register_IRQ使用了ECLIC_LEVEL_TRIGGER参数，则HAL_H264PP_Clear_Compress_Done_IT必不可少
    //若是ECLIC_Register_IRQ使用了ECLIC_POSTIVE_EDGE_TRIGGER参数，则HAL_H264PP_Clear_Compress_Done_IT可以不使用
    HAL_H264PP_Clear_Compress_Done_IT(&h264pp);

#if defined(ONLY_SC_USE_H264) || defined(SC_AND_MP4_USE_H264)
    if((WorkingPageID == gScreenCastWidgetPageId) && (gSCH264PPProStartFlag != 0))
    {
        SC_H264_PP_IRQHandler();
    }
    else
#endif
    {
        if((NULL == gH264BaseInfoPtr) || (NULL == gPicBufPtr_PP) || (NULL == gH264BaseInfoPtr[gCurrentH264DecodePageId].decInst))
        {
            rt_interrupt_leave();
            return ;
        }

        if(gH264BaseInfoPtr[gCurrentH264DecodePageId].writeIdx == 1)
        {
            gH264BaseInfoPtr[gCurrentH264DecodePageId].writeIdx = 0;
            gH264BaseInfoPtr[gCurrentH264DecodePageId].readIdx = 1;
        }
        else
        {
            gH264BaseInfoPtr[gCurrentH264DecodePageId].writeIdx = 1;
            gH264BaseInfoPtr[gCurrentH264DecodePageId].readIdx = 0;
        }

        gH264PPBusyFlag = 0;
        gH264BaseInfoPtr[gCurrentH264DecodePageId].firstFrameDecodeEndFlag = 1;


        uint32_t evtSet = EVENT_FLAG_H264PP_COMPLETE;
        evtSet |= (gDecodeInitReadyFlag == 1) ? EVENT_FLAG_H264DECODE_INIT : 0;
        rt_event_send(gH264PPEvt, evtSet);
    }

    rt_interrupt_leave();
}

int start_pp_display(uint32_t pageId, uint32_t imageDataAddr, H264DecInfo *info)
{
    gSCH264PPProStartFlag = 0;

    if(gH264BaseInfoPtr[pageId].writeIdx == gH264BaseInfoPtr[pageId].drawIdx)
    {
        return 0;
    }

    if(NULL == gPicBufPtr_PP)
    {
        return 0;
    }

    rt_uint32_t e;
    rt_event_recv(gH264PPEvt, EVENT_FLAG_H264PP_COMPLETE,
                  RT_EVENT_FLAG_AND | RT_EVENT_FLAG_CLEAR,
                  RT_WAITING_FOREVER, &e);
    if(gDecodeInitReadyFlag == 1)
    {
        return -1;
    }

    if(NULL == gPicBufPtr_PP)
    {
        return 0;
    }

    ccm_FlushDCache();

    gH264PPBusyFlag = 1;
    uint8_t writeIdx = gH264BaseInfoPtr[pageId].writeIdx;
    HAL_H264PP_StructInit(&(h264pp.Init), imageDataAddr, info->picHeight, info->picWidth,
            (u32)(gPicBufPtr_PP + writeIdx*gVideoPlayerPicMaxWidth*gVideoPlayerPicMaxHeight));
    HAL_H264PP_Init(&h264pp);
    HAL_H264PP_Compress_Start(&h264pp);
    HAL_H264PP_Compress_Done_IT(&h264pp);

    return 0;
}

void H264_DecodeDeinit(void)
{
    if(NULL == gH264BaseInfoPtr)
    {
        return ;
    }

    H264BaseInfoSt *h264BaseInfoSt = gH264BaseInfoPtr + gCurrentH264DecodePageId;
    if(NULL == h264BaseInfoSt->widgetClassPtr)
    {
        return ;
    }

    rt_thread_mdelay(200);

    if(NULL != h264BaseInfoSt->decInst)
    {
        H264DecRelease(h264BaseInfoSt->decInst);
        h264BaseInfoSt->decInst = NULL;
    }

#if defined(DDR_CAP_8M_MACRO)
#error GC9508 does not support play mp4
#elif defined(DDR_CAP_16M_MACRO)
    if(StartAddrOfCVBS0Even == 0)
    {
        if(NULL != gPicBufPtr_PP)
        {
            csi_kernel_free(gPicBufPtr_PPOrigin, NULL);
            gPicBufPtr_PP = NULL;
        }
    }
#else
    if(NULL != gPicBufPtr_PP)
    {
        csi_kernel_free(gPicBufPtr_PPOrigin, NULL);
        gPicBufPtr_PP = NULL;
    }
#endif

    if(h264BaseInfoSt->h264StreamSource != H264STREAM_FROM_ACF)
    {
        h264BaseInfoSt->isInH264DecodeInit = 0;
        h264BaseInfoSt->videoSta = VIDEO_STOP;
    }
}

int H264_DecodeInit(uint32_t pageId)
{
    static uint8_t h264DecodeSyncVarCreateFlag = 1;
    H264DecRet h264DecRet;
    H264BaseInfoSt *h264BaseInfoSt = gH264BaseInfoPtr + pageId;
    gDecodeInitReadyFlag = 1;

    if(NULL == h264BaseInfoSt->widgetClassPtr)
    {
        return -1;
    }

    if(h264DecodeSyncVarCreateFlag)
    {
        HAL_RCC_SetH264PreDiv(RCC_H264_CLK_DIV6);
        HAL_RCC_EnableH264CLK();

        int ret = Create_H264DecodeSyncVar();
        if(ret == 0)
        {
            h264DecodeSyncVarCreateFlag = 0;
        }
    }

    if(h264BaseInfoSt->isInH264DecodeInit == 2)
    {
        if(h264BaseInfoSt->videoSta == VIDEO_READY)
        {
            gCurrentH264DecodePageId = pageId;
            h264BaseInfoSt->videoSta = VIDEO_PLAYING;
        }
        gDecodeInitReadyFlag = 0;
        return 0;
    }

    if(gH264BaseInfoPtr[pageId].h264StreamSource != H264STREAM_FROM_ACF)
    {
        if(gMountFSSuccessFlag == 0)
        {
            return -1;
        }
    }

    rt_mutex_take(gH264Mutex, RT_WAITING_FOREVER);

    if(gH264PPBusyFlag == 1)
    {
        rt_uint32_t e;
        rt_err_t ret = rt_event_recv(gH264PPEvt, EVENT_FLAG_H264DECODE_INIT,
                      RT_EVENT_FLAG_AND | RT_EVENT_FLAG_CLEAR,
                      200, &e);
        if(RT_EOK != ret)
        {
            rt_event_control(gH264PPEvt, RT_IPC_CMD_RESET, 0);
        }
    }

    HAL_H264PP_Compress_Stop(&h264pp);
    ECLIC_DisableIRQ(H264_PP_IRQn);
    HAL_H264PP_Clear_Compress_Done_IT(&h264pp);

    TBSetDefaultCfg(&tbCfg);

    u32 data_discard = TBGetDecDataDiscard(&tbCfg);
    u32 bus_burst_length = tbCfg.decParams.busBurstLength;
    u32 asic_service_priority = tbCfg.decParams.asicServicePriority;

    u32 tiledOutput = DEC_REF_FRM_TILED_DEFAULT;
    u32 disableOutputReordering = 1; //0;  //对于部分264文件，此处需要设置为1才能保证正常播放
    u32 useDisplaySmoothing = 0;

    if(NULL != gH264BaseInfoPtr[gCurrentH264DecodePageId].decInst)
    {
        if(gH264BaseInfoPtr[gCurrentH264DecodePageId].h264StreamSource != H264STREAM_FROM_ACF)
        {

            FFMPEG_CodecDeinit(gCurrentH264DecodePageId);
        }
        H264DecRelease(gH264BaseInfoPtr[gCurrentH264DecodePageId].decInst);
        gH264BaseInfoPtr[gCurrentH264DecodePageId].decInst = NULL;
        gH264BaseInfoPtr[gCurrentH264DecodePageId].isInH264DecodeInit = 0;
        if(gH264BaseInfoPtr[gCurrentH264DecodePageId].h264StreamSource != H264STREAM_FROM_ACF)
        {
            csi_kernel_free(gPicBufPtr_PPOrigin, NULL);
            gPicBufPtr_PP = NULL;
        }
    }

    WDG_FEED();    /* deinit/init are long non-yield stretches, keep watchdog alive */

    if(NULL != h264BaseInfoSt->decInst)
    {
        H264DecRelease(h264BaseInfoSt->decInst);
        h264BaseInfoSt->decInst = NULL;
    }

//    extern void list_mem(void);
//    list_mem();

    h264DecRet = H264DecInit(&(h264BaseInfoSt->decInst),
                    disableOutputReordering,
                    TBGetDecIntraFreezeEnable( &tbCfg ),
                    useDisplaySmoothing,
                    tiledOutput );
    if(h264DecRet != H264DEC_OK)
    {
        H264DecRelease(h264BaseInfoSt->decInst);
        h264BaseInfoSt->decInst = NULL;
        gDecodeInitReadyFlag = 0;
        rt_mutex_release(gH264Mutex);
        return -1;
    }
    WDG_FEED();    /* deinit/init are long non-yield stretches, keep watchdog alive */

    H264DecInst decInst = h264BaseInfoSt->decInst;
    H264DecInput *decInputPt = &(h264BaseInfoSt->decInput);
    H264DecOutput *decOutputPt = &(h264BaseInfoSt->decOutput);
    H264DecInfo *decInfoPt = &(h264BaseInfoSt->decInfo);
    ((decContainer_t *) decInst)->refBufferCtrl.testFunction = TBRefbuTestMode;

    SetDecRegister(((decContainer_t *) decInst)->h264Regs, HWIF_DEC_OUT_TILED_E, DEC_X170_OUTPUT_FORMAT_TILED);
    SetDecRegister(((decContainer_t *) decInst)->h264Regs, HWIF_DEC_OUT_ENDIAN, DEC_X170_OUTPUT_PICTURE_ENDIAN);
    SetDecRegister(((decContainer_t *) decInst)->h264Regs, HWIF_DEC_MAX_BURST, bus_burst_length);
    if ((DWLReadAsicID() >> 16) == 0x8170U)
    {
        SetDecRegister(((decContainer_t *) decInst)->h264Regs, HWIF_PRIORITY_MODE, asic_service_priority);
    }
    SetDecRegister(((decContainer_t *) decInst)->h264Regs, HWIF_DEC_DATA_DISC_E, data_discard);

    gH264BaseInfoPtr[pageId].isInH264DecodeInit = 1;

    if(gH264BaseInfoPtr[pageId].h264StreamSource != H264STREAM_FROM_ACF)
    {
        int ret = FFMPEG_CodecInit(pageId);
        if(ret < 0)
        {
            goto err;
        }

    }

    WDG_FEED();    /* 进入U盘/TF码流读取前喂狗（av_read_frame+bsf可能耗时） */
    Get_DecodeH264StreamData(pageId);
    if(gH264BaseInfoPtr[pageId].h264StreamSource != H264STREAM_FROM_ACF)
    {
        Get_DecodeH264StreamData(pageId);
    }

    decInputPt->skipNonReference = 0;
    decInputPt->pStream = h264BaseInfoSt->dataRamPtr;
    decInputPt->dataLen = h264BaseInfoSt->dataRamLen;
    decInputPt->picId = 0;
    streamMem.size = h264BaseInfoSt->dataRamLen;
    streamMem.address = (u32*)(h264BaseInfoSt->dataRamPtr);

    h264BaseInfoSt->decodeSuccessBytes = 0;
    WDG_FEED();    /* 首次硬件解码前喂狗（内部参考帧缓冲分配可能耗时） */
    h264DecRet = H264DecDecode(decInst, decInputPt, decOutputPt);
    if(H264DEC_HDRS_RDY == h264DecRet)
    {
        TBSetRefbuMemModel(&tbCfg, ((decContainer_t *) decInst)->h264Regs, &((decContainer_t *) decInst)->refBufferCtrl);

        h264DecRet = H264DecGetInfo(decInst, decInfoPt);
        if(h264DecRet != H264DEC_OK)
        {
            goto err;
        }

        if(gH264BaseInfoPtr[pageId].h264StreamSource != H264STREAM_FROM_ACF)
        {
            uint32_t width  = ((decInfoPt->picWidth  >> 4) + 1) << 4;  //must be n*16
            uint32_t height = ((decInfoPt->picHeight >> 4) + 1) << 4;  //must be n*16
            uint32_t size = width*height*H264_DECODE_PIC_BUF_NUM + 16;
            WDG_FEED();    /* PP大块缓冲malloc前喂狗（碎片堆扫描可能耗时） */
            if(NULL == gPicBufPtr_PP)
            {
                gVideoPlayerPicMaxWidth = width;
                gVideoPlayerPicMaxHeight = height;
                gVideoPlayerPicPPMaxSize = size;
                gPicBufPtr_PP = (uint8_t *)csi_kernel_malloc(size, NULL);
                if(NULL == gPicBufPtr_PP)
                {
                    LOG_E("ERROR: malloc failed");
                    goto err;
                }
            }
            else
            {
                if(size > gVideoPlayerPicPPMaxSize)
                {
                    csi_kernel_free(gPicBufPtr_PPOrigin, NULL);
                    gPicBufPtr_PP = NULL;

                    gVideoPlayerPicMaxWidth = width;
                    gVideoPlayerPicMaxHeight = height;
                    gVideoPlayerPicPPMaxSize = size;
                    gPicBufPtr_PP = (uint8_t *)csi_kernel_malloc(size, NULL);
                    if(NULL == gPicBufPtr_PP)
                    {
                        LOG_E("ERROR: malloc failed");
                        goto err;
                    }
                }
            }

            gPicBufPtr_PPOrigin = gPicBufPtr_PP;
            uint32_t addrOffset = (uint32_t)gPicBufPtr_PP % 16;
            if (addrOffset != 0){
                gPicBufPtr_PP += 16 - addrOffset;
            }

        }

        WDG_FEED();    /* big PP buffer alloc may scan a fragmented heap, keep watchdog alive */

        h264BaseInfoSt->decodeSuccessBytes += decInputPt->dataLen - decOutputPt->dataLeft;
//        LOG_I("width %d, height %d", decInfoPt->picWidth, decInfoPt->picHeight);
//        LOG_I("dataLen %d, dataLeft %d", decInputPt->dataLen, decOutputPt->dataLeft);

        decInputPt->dataLen = decOutputPt->dataLeft;
        decInputPt->pStream = decOutputPt->pStrmCurrPos;

        ECLIC_Register_IRQ(H264_PP_IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 0, NULL);

        h264BaseInfoSt->readIdx = 1;
        h264BaseInfoSt->writeIdx = 0;
        h264BaseInfoSt->drawIdx = 1;
        h264BaseInfoSt->firstFrameDecodeEndFlag = 0;
        h264BaseInfoSt->lastPlayPicAHMITickMs = 0;
        h264BaseInfoSt->reStartDecodeFlag = 1;
        if(h264BaseInfoSt->pageRefreshFlag)
        {
            h264BaseInfoSt->videoSta = h264BaseInfoSt->isAutoPlay ? VIDEO_PLAYING : VIDEO_READY;
        }
        else
        {
            if(h264BaseInfoSt->videoSta == VIDEO_READY)
            {
                h264BaseInfoSt->videoSta = VIDEO_PLAYING;
            }
            else
            {
                h264BaseInfoSt->videoSta = h264BaseInfoSt->isLoopPlay ? VIDEO_PLAYING : VIDEO_READY;
            }
        }
        gCurrentH264DecodePageId = pageId;
        rt_event_send(gH264PPEvt, EVENT_FLAG_H264PP_COMPLETE);

        if(gH264BaseInfoPtr[pageId].h264StreamSource == H264STREAM_FROM_ACF)
        {
            h264BaseInfoSt->soundDataFlashPtr = (uint16_t *)(h264BaseInfoSt->soundOriginPos + TEXTURE_START_ADDR_FOR_GPU);
            uint32_t soundSize = h264BaseInfoSt->soundOriginSize;
            if((soundSize > 0) && (h264BaseInfoSt->videoSta == VIDEO_PLAYING))
            {
                gI2SOwner = I2S_OWN_BY_VIDEO;
                csi_ahmi_i2s_init(h264BaseInfoSt->configAudioSampleRate);
                csi_ahmi_i2s_play(h264BaseInfoSt->soundDataFlashPtr, soundSize, 0, 0);
            }
        }
        else
        {
            if(h264BaseInfoSt->videoSta == VIDEO_PLAYING)
            {
				 h264BaseInfoSt->mp4SampleSoundDataPlayStartFlag = 1;
            }
        }

        gH264BaseInfoPtr[pageId].isInH264DecodeInit = 2;
	    gDecodeInitReadyFlag = 0;
        rt_mutex_release(gH264Mutex);


        return 0;
    }

err:
    FFMPEG_CodecDeinit(pageId);
    H264DecRelease(h264BaseInfoSt->decInst);
    h264BaseInfoSt->decInst = NULL;
    gDecodeInitReadyFlag = 0;
    rt_mutex_release(gH264Mutex);


    return -1;
}

int H264_DecodeNextFrame(uint32_t pageId)
{
    H264DecRet h264DecRet;
    uint32_t numErrors = 0;
    uint32_t streamErrCnt = 0;
    uint32_t decodeInitFlag = 0;

    if(NULL == gPicBufPtr_PP)
    {
        return -1;
    }

    H264BaseInfoSt *h264BaseInfoSt = gH264BaseInfoPtr + pageId;
    H264DecInst decInst = h264BaseInfoSt->decInst;
    H264DecInput *decInputPt = &(h264BaseInfoSt->decInput);
    H264DecOutput *decOutputPt = &(h264BaseInfoSt->decOutput);
    H264DecInfo *decInfoPt = &(h264BaseInfoSt->decInfo);
    H264DecPicture *decPicturePt = &(h264BaseInfoSt->decPicture);

    if((decInst == NULL) || (decInputPt->dataLen == 0) || (decPicturePt->nbrOfErrMBs > 0))
    {
        return -1;
    }

    if((h264BaseInfoSt->videoSta != VIDEO_PLAYING) && (h264BaseInfoSt->videoSta != VIDEO_RESUME_PLAY))
    {
        return -1;
    }

    gH264BaseInfoPtr[pageId].isInH264DecodeInit = 0;

    rt_mutex_take(gH264Mutex, RT_WAITING_FOREVER);

    ccm_FlushDCache();

    h264DecRet = H264DecDecode(decInst, decInputPt, decOutputPt);
    switch (h264DecRet)
    {
        case H264DEC_STREAM_NOT_SUPPORTED:
        {
            decodeInitFlag = 1;
            goto end;
        }
        case H264DEC_ADVANCED_TOOLS:
        {
            assert(decOutputPt->dataLeft);
            decodeInitFlag = 1;
            break;
        }
        case H264DEC_PIC_DECODED:
        case H264DEC_PENDING_FLUSH:
        {
//            LOG_I("");
//            LOG_I("dataLen %d, dataLeft %d", decInputPt->dataLen, decOutputPt->dataLeft);
            H264DecRet tmp = H264DecNextPicture(decInst, decPicturePt, 0);
            if(tmp != H264DEC_PIC_RDY) break;

            if(decPicturePt->nbrOfErrMBs)
            {
                numErrors += decPicturePt->nbrOfErrMBs;
                LOG_E(", concealed %d", decPicturePt->nbrOfErrMBs);
                decodeInitFlag = 1;
                goto end;
            }
            else
            {
//                LOG_D("PIC %d, view %d, type %s", decPicturePt->picId,
//                        decPicturePt->viewId, decPicturePt->isIdrPicture ? "IDR" : "NON-IDR");

                decInputPt->picId += 1;
                h264BaseInfoSt->decodeSuccessBytes += decInputPt->dataLen - decOutputPt->dataLeft;
                uint32_t decodeSuccessPicBytes = h264BaseInfoSt->decodeSuccessBytes;
                uint32_t remainUndecodeBytes = h264BaseInfoSt->dataOriginSize - decodeSuccessPicBytes;

                if((remainUndecodeBytes > 0) && (decOutputPt->dataLeft == 0))
                {

                    Get_DecodeH264StreamData(pageId);

                    if(gH264BaseInfoPtr[pageId].h264StreamSource == H264STREAM_FROM_ACF)
                    {
                        decOutputPt->dataLeft = h264BaseInfoSt->dataRamLen - decodeSuccessPicBytes % 4;
                        decOutputPt->pStrmCurrPos = h264BaseInfoSt->dataRamPtr + decodeSuccessPicBytes % 4;
                    }
                    else
                    {
                        decOutputPt->dataLeft = h264BaseInfoSt->dataRamLen;
                        decOutputPt->pStrmCurrPos = h264BaseInfoSt->dataRamPtr;
                    }
                }
            }

			int ret = start_pp_display(pageId, (uint32_t)(decPicturePt->pOutputPicture), decInfoPt);
            
            //更新播放时间
            if(decInputPt->picId%gH264BaseInfoPtr[pageId].fps == 0||decInputPt->picId/gH264BaseInfoPtr[pageId].fps == 0)
            {
                int seconds = decInputPt->picId/gH264BaseInfoPtr[pageId].fps;
                uint32_t duration = gH264BaseInfoPtr[pageId].duration;
                char time_str[32];
                char time_total_lstr[32];  //总时间字符串
                sprintf(time_str, "%02d:%02d", seconds/60,seconds%60);
                sprintf(time_total_lstr, "%02d:%02d", duration/60,duration%60);
                //rt_kprintf(time_str);
                setStrRegValue(videotime_tagid,time_str,20);
                setStrRegValue(videototaltime_tagid,time_total_lstr,20);


            }
            if(ret < 0) goto end;

            break;
        }
        case H264DEC_STRM_PROCESSED:
        case H264DEC_NONREF_PIC_SKIPPED:
        case H264DEC_STRM_ERROR:
        {
            LOG_E("stream error");
            streamErrCnt++;
            decodeInitFlag = 1;
            goto end;
        }
        case H264DEC_OK:
        {
            break;
        }
        case H264DEC_HW_TIMEOUT:
        {
            LOG_E("Timeout");
            decodeInitFlag = 1;
            goto end;
        }
        default:
        {
            LOG_E("FATAL ERROR: %d", h264DecRet);
            decodeInitFlag = 1;
            goto end;
        }
    }

    if(decOutputPt->dataLeft)
    {
        decInputPt->dataLen = decOutputPt->dataLeft;
        decInputPt->pStream = decOutputPt->pStrmCurrPos;
    }
    else
    {
        decInputPt->dataLen = decOutputPt->dataLeft;
        decodeInitFlag = 1;
    }

end:
    rt_mutex_release(gH264Mutex);
    if(decodeInitFlag)
    {
        u32 errMBs = decPicturePt->nbrOfErrMBs;
        decPicturePt->nbrOfErrMBs = 0;
        if(h264BaseInfoSt->isLoopPlay)
        {
            H264_DecodeInit(pageId);
        }
        else
        {
            h264BaseInfoSt->isInH264DecodeInit = 0;
            h264BaseInfoSt->videoSta = VIDEO_STOP;
            if((decInputPt->picId == 0) && (errMBs > 0))
            {
                h264BaseInfoSt->pageRefreshFlag = 1;
                H264_DecodeInit(pageId);
            }
        }
    }
    return 0;
}

int Create_H264DecodeSyncVar(void)
{
    gH264Mutex = rt_mutex_create("h264mutex", RT_IPC_FLAG_PRIO);
    if (gH264Mutex == RT_NULL)
    {
        LOG_E("create h264 mutex failed.");
        return -1;
    }

    gH264PPEvt = rt_event_create("h264ppEvt", RT_IPC_FLAG_PRIO);
    if (gH264PPEvt == RT_NULL)
    {
        LOG_E("create h264pp event failed.");
        return -1;
    }

    return 0;
}

uint32_t Get_AvaliableDecodedPic(uint32_t pageId)
{
    H264BaseInfoSt *h264BaseInfoSt = gH264BaseInfoPtr + pageId;
    uint8_t readIdx = h264BaseInfoSt->readIdx;

    h264BaseInfoSt->drawIdx = readIdx;

    if(h264BaseInfoSt->reStartDecodeFlag)
    {
        h264BaseInfoSt->reStartDecodeFlag = 0;
        return 0;
    }

    if((h264BaseInfoSt->videoSta == VIDEO_READY) || (h264BaseInfoSt->videoSta == VIDEO_STOP))
    {
        return 0;
    }

    if(h264BaseInfoSt->firstFrameDecodeEndFlag == 0)
    {
        return 0;
    }

    return (uint32_t)(gPicBufPtr_PP + readIdx*gVideoPlayerPicMaxWidth*gVideoPlayerPicMaxHeight);
}

void Check_Mp4AudioStop(uint32_t pageId)
{
    H264BaseInfoSt *h264BaseInfoSt = gH264BaseInfoPtr + gCurrentH264DecodePageId;
    static uint32_t pageBak = 0xFFFFFFFF;

    if(pageBak == pageId)
    {
        return ;
    }

    pageBak = pageId;

    if(gCurrentH264DecodePageId != pageId)
    {
        h264BaseInfoSt->videoSta = (h264BaseInfoSt->isInH264DecodeInit == 2) ? VIDEO_READY : VIDEO_STOP;
        h264BaseInfoSt->isInH264DecodeInit = 0;
        if(gI2SOwner == I2S_OWN_BY_VIDEO)
        {
            if(h264BaseInfoSt->h264StreamSource == H264STREAM_FROM_ACF)
            {
                csi_ahmi_i2s_stop();
            }
            else
            {
                ff_csi_ahmi_i2s_stop(gCurrentH264DecodePageId);
            }
        }
    }
}

void Get_DecodeH264StreamData(uint32_t pageId)
{
    H264BaseInfoSt *h264BaseInfoSt = gH264BaseInfoPtr + pageId;

    if(gH264BaseInfoPtr[pageId].h264StreamSource == H264STREAM_FROM_ACF)
    {
        if(gH264BaseInfoPtr[pageId].isInH264DecodeInit != 0)
        {
            uint32_t *h264TexDataPtr = (uint32_t*)(h264BaseInfoSt->dataOriginPos + TEXTURE_START_ADDR_FOR_GPU);
            uint32_t len = h264BaseInfoSt->dataFromAcfMaxFrameSize;
            len = (((len + 3) >> 2) << 2);
            uint32_t copyLen = MIN(h264BaseInfoSt->dataOriginSize, len);
            if(h264BaseInfoSt->dataOriginSize == copyLen)
            {
                copyLen = (((copyLen + 3) >> 2) << 2);  //copy len must be 4 bytes align
            }
            csi_hal_internal_flash_take(0);
            for(uint32_t i=0; i<(copyLen >> 2); i++)
            {
                *(uint32_t*)((uint32_t)(h264BaseInfoSt->dataRamPtr) + i*4) = *(h264TexDataPtr + i);
            }
            csi_hal_internal_flash_give(0);
            if(h264BaseInfoSt->dataOriginSize > h264BaseInfoSt->dataFromAcfMaxFrameSize)
            {
                //查找最后一个完整的IDR帧或者非IDR帧
                uint32_t preStartCodePos = 0;
                for(uint32_t i=0; i<(copyLen-4); i++)
                {
                    uint32_t *pt = (uint32_t *)(h264BaseInfoSt->dataRamPtr + copyLen - 5 - i);
                    if((*pt & 0xFFFFFF00) == 0x01000000)
                    {
                        uint8_t type = *((uint8_t *)(pt) + 4) & 0x1F;
                        if((preStartCodePos > 0) && ((type == 0x05) || (type == 0x01)))
                        {
                            copyLen = preStartCodePos;
                            break;
                        }
                        preStartCodePos = copyLen - 5 - i;
                    }
                }
            }

            h264BaseInfoSt->dataRamLen = copyLen;
        }
        else
        {
            uint32_t decodeSuccessPicBytes = h264BaseInfoSt->decodeSuccessBytes;
            uint32_t remainUndecodeBytes = h264BaseInfoSt->dataOriginSize - decodeSuccessPicBytes;
            //解码成功的字节数可能不是4字节对齐的数字
            uint32_t alignOffsetLen = decodeSuccessPicBytes - decodeSuccessPicBytes % 4;
            uint32_t *h264TexDataPtr = (uint32_t*)(h264BaseInfoSt->dataOriginPos + TEXTURE_START_ADDR_FOR_GPU);
            uint32_t copyLen = MIN(remainUndecodeBytes, h264BaseInfoSt->dataFromAcfMaxFrameSize);
            csi_hal_internal_flash_take(0);
            for(uint32_t i=0; i<(copyLen/4); i++)
            {
                *(uint32_t*)((uint32_t)(h264BaseInfoSt->dataRamPtr) + i*4) = *(uint32_t *)((uint32_t)h264TexDataPtr + alignOffsetLen + i*4);
            }
            csi_hal_internal_flash_give(0);

            if(remainUndecodeBytes > h264BaseInfoSt->dataFromAcfMaxFrameSize)
            {
                //查找最后一个完整的IDR帧或者非IDR帧
                uint32_t preStartCodePos = 0;
                for(uint32_t i=0; i<(copyLen-4); i++)
                {
                    uint32_t *pt = (uint32_t *)(h264BaseInfoSt->dataRamPtr + copyLen - 5 - i);
                    if((*pt & 0xFFFFFF00) == 0x01000000)
                    {
                        uint8_t type = *((uint8_t *)(pt) + 4) & 0x1F;
                        if((preStartCodePos > 0) && ((type == 0x05) || (type == 0x01)))
                        {
                            copyLen = preStartCodePos;
                            break;
                        }
                        preStartCodePos = copyLen - 5 - i;
                    }
                }
            }
            h264BaseInfoSt->dataRamLen = copyLen;
        }
    }
    else
    {
        uint8_t idx = h264BaseInfoSt->mp4SampleVideoDataReadIdx;



        if(gH264BaseInfoPtr[pageId].isInH264DecodeInit == 0)
        {
            h264BaseInfoSt->mp4SampleVideoDataFlag[idx] = 0;
            h264BaseInfoSt->mp4SampleVideoDataReadIdx = (idx == 0) ? 1 : 0;

            idx = h264BaseInfoSt->mp4SampleVideoDataReadIdx;
        }

        int ret = FFMPEG_GetMP4FrameData(pageId);
        if(ret < 0)
        {
            FFMPEG_CodecDeinit(pageId);
            h264BaseInfoSt->dataRamPtr = NULL;
            h264BaseInfoSt->dataRamLen = 0;
        }
        if(NULL != h264BaseInfoSt->mp4SampleVideoDataPtr[idx])
        {
            h264BaseInfoSt->dataRamPtr = h264BaseInfoSt->mp4SampleVideoDataPtr[idx];
            h264BaseInfoSt->dataRamLen = h264BaseInfoSt->mp4SampleVideoDataSize[idx];
        }
    }
}
