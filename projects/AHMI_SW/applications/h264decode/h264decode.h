#ifndef __APP_H264DECODE_H__
#define __APP_H264DECODE_H__

#include <stdint.h>
#include "h264decapi.h"
#include "dwl.h"
#include "h264hwd_util.h"

#include <libavformat/avformat.h>
#include <libavformat/url.h>
#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
#include <libavutil/opt.h>
#include <libswresample/swresample.h>

#ifdef __cplusplus
extern "C" {
#endif

#define H264_DECODE_PIC_BUF_NUM  2
#define FF_MP4_FILE_NAME_LEN     16

typedef enum
{
    VIDEO_READY,
    VIDEO_PLAYING,
    VIDEO_PAUSE,
    VIDEO_RESUME_PLAY,
    VIDEO_STOP
} VideoPlayStatus;

typedef enum
{
    H264STREAM_FROM_ACF,
    H264STREAM_FROM_UDISK,
    H264STREAM_FROM_TF_CARD,
    H264STREAM_FROM_CPU0,
} H264StreamSource;

typedef struct
{
    uint32_t dataOriginPos;  //h264 file data position in flash
    uint32_t dataOriginSize; //h264 file size
    uint32_t soundOriginPos; //sound file data position in flash
    uint32_t soundOriginSize;//sound file size

    H264DecInst decInst;
    H264DecInput decInput;
    H264DecOutput decOutput;
    H264DecInfo decInfo;
    H264DecPicture decPicture;

    uint8_t* dataRamPtr;  //h264 file data
    uint32_t dataFromAcfMaxFrameSize;
    uint32_t dataRamLen;  //h264 decode len
    uint32_t decodeSuccessBytes;

    uint32_t lastPlayPicAHMITickMs;
    uint32_t *widgetClassPtr;

    uint16_t *soundDataFlashPtr;
    uint32_t configAudioSampleRate;

    uint8_t  readIdx;
    uint8_t  writeIdx;
    uint8_t  drawIdx;
    uint8_t  firstFrameDecodeEndFlag;

    VideoPlayStatus videoSta;
    uint8_t pageRefreshFlag;

    uint8_t  isAutoPlay;
    uint8_t  isLoopPlay;
    uint8_t  reStartDecodeFlag;

    // ����֡���ֶ�
    uint8_t fps;  // ��Ƶ֡��
    uint32_t duration;//s

    H264StreamSource  h264StreamSource;
    char videoPathInfo[FF_MP4_FILE_NAME_LEN];

    uint8_t isInH264DecodeInit;

    AVFormatContext *inCtx;
    AVBitStreamFilterContext *bsfCtx;
    AVCodecContext *CodecCtxVideo;
    AVCodecContext *codecCtxAudio;
    AVCodec *codecVideo;
    AVCodec *codecAudio;
    AVFrame *frame;
    SwrContext *swrCtx;
    AVPacket pkt;
    int videoStreamIndex;
    int audioStreamIndex;
    uint8_t  *mp4SampleVideoDataPtr[2];
    uint32_t mp4SampleVideoDataSize[2];
    uint8_t  mp4SampleVideoDataFlag[2]; //0:used end  1:have new ffmpeg decode data
    uint8_t  mp4SampleVideoDataReadIdx;
    uint8_t  mp4SampleVideoDataWriteIdx;
    uint8_t  *mp4SampleSoundDataPtr[2];
    uint32_t mp4SampleSoundDataSize[2];
    uint8_t  mp4SampleSoundDataFlag[2]; //0:used end  1:have new ffmpeg decode data
    uint8_t  mp4SampleSoundDataReadIdx;
    uint8_t  mp4SampleSoundDataWriteIdx;
    uint8_t  mp4SampleSoundDataPlayStartFlag;
} H264BaseInfoSt;


extern volatile uint16_t gVideoPlayerPicMaxWidth;
extern volatile uint16_t gVideoPlayerPicMaxHeight;
extern H264BaseInfoSt* gH264BaseInfoPtr;
extern uint8_t* gPicBufPtr_PP;
extern uint8_t* gPicBufPtr_PPOrigin;

void H264_DecodeDeinit(void);
int H264_DecodeInit(uint32_t pageId);
int H264_DecodeNextFrame(uint32_t pageId);
int Create_H264DecodeSyncVar(void);
uint32_t Get_AvaliableDecodedPic(uint32_t pageId);
void Check_Mp4AudioStop(uint32_t pageId);
void Get_DecodeH264StreamData(uint32_t pageId);

#ifdef __cplusplus
}
#endif

#endif
