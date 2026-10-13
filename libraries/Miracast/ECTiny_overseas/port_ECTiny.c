#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "ECTiny.h"

#include <rtthread.h>
#include <rtdevice.h>
#include "port_sm.h"
#include "stdbool.h"
#include "port_wlan.h"
#include "cpuport.h"
#include "mheap_alloc.h"

#define DBG_TAG     "EC"
#define DBG_LVL     DBG_INFO
#include <rtdbg.h>

#define SAVE_VIDEO_DATA_TO_FILE 0
#define EC_VIDEO_AREA 0

static IECCallBack mListener;
static IECVideoPlayer mVideoPlayer;


static void onECConnectStatus(ECConnectedStatus status, ECTransportType type) {
    LOG_I("onECConnectStatus status:%d, type:%d", status, type);
    switch (status) {
        case EC_CONNECT_STATUS_DEVICE_ATTACHED: {
            break;
        }
        case EC_CONNECT_STATUS_DEVICE_DEATTACHED: {
            break;
        }
        case EC_CONNECT_STATUS_CONNECTING: {
            break;
        }
        case EC_CONNECT_STATUS_CONNECT_FAILED: {
            break;
        }
        case EC_CONNECT_STATUS_CONNECT_SUCCEED: {
            // 开始投屏
            EC_startMirror();

            // 查询时间
            EC_queryTime();

            break;
        }
        case EC_CONNECT_STATUS_DISCONNECTED: {
            break;
        }
        case EC_CONNECT_STATUS_APP_EXIT: {
            break;
        }
        case EC_CONNECT_STATUS_INTERRUPTED_BY_APP: {
            break;
        }
    }
}

static void onMirrorStatus(ECMirrorStatus status)
{
    LOG_I("onMirrorStatus status:%d", status);
}

static void onECStatusMessage(ECStatusMessage status)
{
    LOG_I("onECStatusMessage status:%d", status);
}

static void onCallAction(ECCallType type, const char *name, const char *number)
{
    LOG_I("onCallAction type:%d, name:%s, number:%s", type, name, number);
}

static void onMirrorInfoChanged(const ECVideoInfo *info)
{
    LOG_I("onMirrorInfoChanged");
}

static void onOTACheckResult(const ECOTAInfo *info, int count)
{
    LOG_I("onOTACheckResult");
}

static void onOTAData(unsigned char *data, unsigned int len)
{
    LOG_I("onOTAData");
}

static void onPhoneAppHUD(const ECNavigationHudInfo *data)
{
    LOG_I("onPhoneAppHUD");
}

static void onQueryTime(const char* dateTime, unsigned int dateTimeLen) {
    LOG_I("onQueryTime dateTime=[%s],dateTimeLen=%d", dateTime, dateTimeLen);
}

static void videoStart(int width, int height)
{
    LOG_I("videoStart");

    port_sm_h264dec_start();
}

void get_dealy(uint8_t fps)
{
    static uint64_t FRAME_INTERVAL_US = 40;
    static uint64_t mLastFrameTime = 0;
    static uint64_t mAccumulatedTime = 0;
    static uint16_t mFps = 0;

    FRAME_INTERVAL_US = (fps != 0 ? (uint64_t)1000/(uint64_t)fps : 40); // 25 FPS = 40ms

    // 统一使用微秒时间函数
    uint64_t mCurrentTime = rt_tick_get() / RT_TICK_PER_SECOND * 1000;

    // 首帧保护
    if (mLastFrameTime == 0) {
        mLastFrameTime =  rt_tick_get() / RT_TICK_PER_SECOND * 1000;
    }

    // // 计算真实帧间隔
    uint64_t deltaTime = mCurrentTime - mLastFrameTime;

    // 高精度延迟（微秒级）
    if (deltaTime < FRAME_INTERVAL_US) {
        // 将微秒转换为毫秒，但注意精度损失
        int delay_ms = (FRAME_INTERVAL_US - deltaTime);
        if (delay_ms > 0) {
            rt_thread_mdelay(delay_ms);
            //LOG_I("[VideoPlayer]>>>>>>>delay_ms = %d\n", delay_ms);
        }
        // 重新获取当前时间
        mCurrentTime = rt_tick_get() / RT_TICK_PER_SECOND * 1000;
    }

    // FPS统计
    mFps++;
    mAccumulatedTime += (mCurrentTime - mLastFrameTime);
    if (mAccumulatedTime >= 1000) { // 1秒 = 1,000,000微秒
        LOG_I("[VideoPlayer]>>>>>>>FPS = %d\n", mFps);
        mFps = 0;
        mAccumulatedTime = 0;
    }

    mLastFrameTime = rt_tick_get() / RT_TICK_PER_SECOND * 1000;
}


#define TEST_WRITE_FILE         0
#define TEST_W_FRAME_COUNT_MAX  500

#if(TEST_WRITE_FILE)
static void write_h264_to_file(char *data, uint32_t len)
{
    static uint32_t write_cnt = 0;
    static FILE *file = NULL;
    if(write_cnt < TEST_W_FRAME_COUNT_MAX) {
        if(file == NULL) {
            file = fopen("test.h264", "ab+");
            if (file == NULL) {
                LOG_E("fopen fail\n");
            }
        }
        if(file) {
            if (fwrite((void *)data, 1, len, file) != len) {
                LOG_E("fwrite fail\n");
                fclose(file);
                while(1);
            }
            write_cnt++;
            LOG_I("frame count:%d\n", write_cnt);
            if(write_cnt == TEST_W_FRAME_COUNT_MAX) {
                fflush(file);
                fclose(file);
                file = NULL;
                write_cnt = 0xFFFFFFFF;
                LOG_I("line:%d, The file writing has been completed\n");
            }
        }
    }
}
#endif /* TEST_WRITE_FILE */

#if(defined MIRACAST_MODE_NORMAL)
struct sps_pps_type{
    uint32_t len;
    uint8_t data[256];
};
static struct sps_pps_type sps_pps;
#ifdef MIRACAST_SM_BUFF_TYPE_GLOBAL
static __attribute__((aligned(CACHE_LINE_SIZE))) uint8_t sm_buff[MIRACAST_DATA_QUE_COUNT+1][MIRACAST_DATA_MAX_FRAME_SIZE];
#endif /* MIRACAST_SM_BUFF_TYPE_GLOBAL */
#endif /* MIRACAST_MODE_NORMAL */

#ifdef HEAP_ALLOC_SIZE_LVL
#define PAKEAGE_SIZE_MAX    HEAP_ALLOC_SIZE_LVL
#else
#define PAKEAGE_SIZE_MAX    16*1024
#endif /* HEAP_ALLOC_SIZE_LVL */

static void videoPlay(const void *data, unsigned int len)
{
#if(defined MIRACAST_SM_BUFF_TYPE_GLOBAL)
    static uint8_t index = 0;
#endif
    static uint32_t dataLen = 0;
    static uint32_t drop_flag = 0;
    static uint8_t *op_tmp_data = NULL;
    static uint8_t *op_sm_data = NULL;

    static rt_tick_t tick2 = 0;
    static rt_tick_t tick1 = 0;
    static uint32_t recvTotalLen = 0;
    uint32_t duration = 0;

    uint32_t op_sm_data_size = 0;
    uint32_t flag = 0;
    uint32_t length = len - 2;
    uint8_t *data_u8 = (char *)data;
    uint8_t *data_h264 = ((char *)data)+2;
    uint8_t *tmp_ptr = NULL;
    uint8_t pack_count = data_u8[1];
    uint8_t pack_index = data_u8[0];
    uint8_t sps_pps_flag = 0;
    LOG_D("videoPlay len = %d", len);
    LOG_D("pack_count=%d, pack_index=%d", pack_count, pack_index);

#ifdef MIRACAST_MODE_NORMAL
    // store sps and pps
    if ( pack_index == 0 &&
         data_h264[0] == 0x00 &&
         data_h264[1] == 0x00 &&
         data_h264[2] == 0x00 &&
         data_h264[3] == 0x01 &&
        (data_h264[4] & 0x1f) == 0x07) {
        sps_pps_flag = 1;
        uint32_t temp_len = length;
        for(int i = 9; i < length; i++) {
            if( data_h264[i-4] == 0x00 &&
                data_h264[i-3] == 0x00 &&
                data_h264[i-2] == 0x00 &&
                data_h264[i-1] == 0x01 &&
                (data_h264[i] & 0x1F) == 0x05) {
                temp_len = i - 4;
                break;
            }
        }
        rt_memcpy(sps_pps.data, data_h264, temp_len);
        sps_pps.len = temp_len;
        LOG_I("store sps and pps, len = %d", sps_pps.len);

        rt_kprintf("-------------sps pps begin------------------\n\n");
        for(int i = 0; i < (sps_pps.len+5); i++) {
            if(i != 0) {
                if((i%8) == 0) rt_kprintf("    ");
                if((i%16) == 0) rt_kprintf("\n");
            }
            rt_kprintf("%02X ", data_h264[i]);
        }
        rt_kprintf("\n\n-------------------end-----------------------\n\n");
    }

    if(drop_flag == 0) {
        uint32_t alloc_size = (sps_pps_flag == 0 ? (dataLen + length + sps_pps.len) : (dataLen + length));
#if(defined MIRACAST_SM_BUFF_TYPE_MALLOC)
        if((alloc_size % CACHE_LINE_SIZE) > 0) {
            alloc_size = alloc_size - (alloc_size % CACHE_LINE_SIZE);
            alloc_size += CACHE_LINE_SIZE;
        }
        if(op_tmp_data) {
            tmp_ptr = rt_realloc(op_tmp_data, alloc_size);
        } else {
            tmp_ptr = rt_malloc(alloc_size);
        }
#elif(defined MIRACAST_SM_BUFF_TYPE_GLOBAL)
        tmp_ptr = sm_buff[index];
#elif(defined MIRACAST_SM_BUFF_TYPE_HEAP_ALLOC)
        tmp_ptr = mheap_realloc(op_tmp_data, alloc_size);
#endif
        if(tmp_ptr) {
            op_tmp_data = tmp_ptr;
            if(sps_pps_flag == 0) {
                rt_memcpy(op_tmp_data+dataLen+sps_pps.len, &data_u8[2], length);
            } else {
                rt_memcpy(op_tmp_data+dataLen, &data_u8[2], length);
            }
        } else {
            LOG_E("tmp_ptr is null, drop the frame");
            drop_flag = 1;
        }
    }
    dataLen += length;

    if (pack_count == (pack_index + 1)) {
        LOG_D("videoPlay dataLen = %d", dataLen);
        if(drop_flag) {
#if(defined MIRACAST_SM_BUFF_TYPE_MALLOC)
            rt_free(op_tmp_data);
            op_tmp_data = NULL;
#elif(defined MIRACAST_SM_BUFF_TYPE_HEAP_ALLOC)
            mheap_free(op_tmp_data);
#endif
            drop_flag = 0;
            dataLen = 0;
            op_sm_data = NULL;
            return;
        }
        if(op_tmp_data == NULL) {
           LOG_E("op_tmp_data is null");
           dataLen = 0;
           return;
        }
        // copy sps and pps
        if(sps_pps.len && sps_pps_flag == 0) {
            rt_memcpy(op_tmp_data, sps_pps.data, sps_pps.len);
        }
        port_sm_h264dec_wait_fifo_not_full();

#if(defined MIRACAST_SM_BUFF_TYPE_MALLOC)
        op_sm_data_size = (sps_pps_flag == 0 ? (dataLen + sps_pps.len) : dataLen);
        op_sm_data = rt_malloc_align((dataLen/CACHE_LINE_SIZE+1)*CACHE_LINE_SIZE, CACHE_LINE_SIZE);
        if(op_sm_data != NULL) {
            rt_memcpy(op_sm_data, op_tmp_data, op_sm_data_size);
            rt_free(op_tmp_data);
        } else {
            LOG_E("op_sm_data is null");
            rt_free(op_tmp_data);
            dataLen = 0;
            return;
        }
        flag = SM_ADDR_MALLOC_FLAG;
#elif(defined MIRACAST_SM_BUFF_TYPE_GLOBAL)
        index++;
        index %= (MIRACAST_DATA_QUE_COUNT+1);
        flag = SM_ADDR_GLOBAL_FLAG;
        op_sm_data = op_tmp_data;
#elif(defined MIRACAST_SM_BUFF_TYPE_HEAP_ALLOC)
        flag = SM_ADDR_HEAP_ALLOC_FLAG;
        op_sm_data = op_tmp_data;
#endif /* MIRACAST_SM_BUFF_TYPE_MALLOC */
        op_sm_data_size = (sps_pps_flag == 0 ? (dataLen + sps_pps.len) : dataLen);
        port_sm_h264dec_send_pool(op_sm_data, op_sm_data_size, flag);
#endif /* MIRACAST_MODE_NORMAL */

#if(TEST_WRITE_FILE)
        write_h264_to_file(op_sm_data, op_sm_data_size);
#endif
        recvTotalLen += dataLen;
        tick2 = rt_tick_get();
        duration = (tick2 > tick1 ? (tick2 - tick1) : (RT_TICK_MAX - tick1 + tick2));
        if(duration >= 5*RT_TICK_PER_SECOND)
        {
            LOG_I("videoPlay: %dKB/s (%d:%d)\n",
                        (((recvTotalLen / 1024) * 1000) / duration),  recvTotalLen, duration);
            recvTotalLen = 0;
            tick1 = rt_tick_get();
        }

        op_tmp_data = NULL;
        op_sm_data = NULL;
        dataLen = 0;
    }
}

static void videoStop()
{
    LOG_I("videoStop");
    port_sm_h264dec_stop();
}


extern const char* HAL_EFuse_ReadUUID32(void);
extern const char* HAL_EFuse_ReadUUID24(void);

#ifdef PKG_USING_CJSON
#include "cJSON.h"
#endif /* PKG_USING_CJSON */
int ECTiny_start(void)
{
    LOG_I("-------------ECTiny begin version:%s-----------------", ECSDK_VERSION);

    // 互联回调函数设置
    rt_memset(&mListener, 0, sizeof(IECCallBack));
    mListener.onECConnectStatus = onECConnectStatus;
    mListener.onMirrorStatus = onMirrorStatus;
    mListener.onECStatusMessage = onECStatusMessage;
    mListener.onCallAction = onCallAction;
    mListener.onMirrorInfoChanged = onMirrorInfoChanged;
    mListener.onOTACheckResult = onOTACheckResult;
    mListener.onOTAData = onOTAData;
    mListener.onPhoneAppHUD = onPhoneAppHUD;
    mListener.onQueryTime = onQueryTime;

    rt_memset(&mVideoPlayer, 0, sizeof(IECVideoPlayer));
    mVideoPlayer.start = videoStart;
    mVideoPlayer.play = videoPlay;
    mVideoPlayer.stop = videoStop;

    ECConfig mConfig;
    rt_memset(&mConfig, 0, sizeof(ECConfig));
#if(defined MIRACAST_DEVICE_UUID_SEL_CHIP)
    const char *uuid32 = HAL_EFuse_ReadUUID32();
    LOG_I("uuid32:%s\n", uuid32);
    snprintf(mConfig.uuid, sizeof(mConfig.uuid), "%s", uuid32);
#elif(defined MIRACAST_DEVICE_UUID_SEL_MAC_ADDR)
#elif(defined MIRACAST_DEVICE_UUID_SEL_DEFAULT)
    snprintf(mConfig.uuid, sizeof(mConfig.uuid), "%s", "UUID123456789");
#endif
    sprintf(mConfig.versionName, "%s", ECSDK_VERSION);
    sprintf(mConfig.mediaModel, "%s", "mediaModel");
    sprintf(mConfig.carBrand, "%s", "carbit");
    sprintf(mConfig.carModel, "%s", "fcm362k");
    sprintf(mConfig.carConfig, "%s", "Plus");
    mConfig.supportBTCall = 0;
    mConfig.supportConnect = EC_SUPPORT_CONNECT_ANDROID_WIFI | EC_SUPPORT_CONNECT_IPHONE_WIFI;
    mConfig.supportFunction = EC_SUPPORT_FUNCTION_WIFI_QR_CONNECT;
    mConfig.disableShowCallInfo = 0;
    mConfig.disablePageInRVMap = 0;
    mConfig.socketTimeoutPeriod = 10;

    ECMirrorConfig mMirrorConfig;
    rt_memset(&mMirrorConfig, 0, sizeof(ECMirrorConfig));
    mMirrorConfig.screenDirection = EC_SCREEN_DIRECTION_HORIZONTAL;
    mMirrorConfig.width = MIRACAST_SCREEN_WIDTH;
    mMirrorConfig.height = MIRACAST_SCREEN_HEIGHT;
    mMirrorConfig.type = EC_VIDEO_TYPE_H264;
    mMirrorConfig.quality = MIRACAST_BIT_PER_SECOND;
#if EC_VIDEO_AREA
    // 异形屏参数设置
    ECVideoView view = {
        1,
        {1, 0,50,700,380},
        {1,0,0,600,380}
    };
    mMirrorConfig.viewConfig = view;
#endif

    // 设置日志
    EC_setLogInfo(EC_LOG_LEVEL_ALL);

    ECConfigHandle configHandle = EC_createECConfig();
    EC_setCommonConfig1(configHandle, "opt_splitH264Size", PAKEAGE_SIZE_MAX);
    mConfig.handle = configHandle;

    // ECTiny 初始化
    EC_initialize(&mConfig, &mMirrorConfig, &mVideoPlayer, &mListener);

    // 生成二维码 url
    ECQRInfo info = {0};
    rt_memset(&info, 0, sizeof(ECQRInfo));

    port_wlan_get_ssid(info.ssid, 32);
    port_wlan_get_pswd(info.pwd, 16);
    rt_strcpy(info.ip, DHCPD_SERVER_IP);
    info.action=EC_QR_ACTION_WIFI_AP_MODE_CUSTOMIZED | EC_QR_ACTION_WIFI_AP_MODE_ANDROID;
    const char* url = EC_generateQRCodeUrl(&info);
    uint32_t alloc_size = (rt_strlen(url)/64+1)*64;
    char *qr_string = rt_malloc_align(alloc_size, 64);
    rt_strcpy(qr_string, url);
    port_sm_set_qr_code(qr_string, SM_ADDR_MALLOC_FLAG);
    LOG_I("url:%s\n", url);

    LOG_D("------------------end------------------\n");
    return 0;
}
