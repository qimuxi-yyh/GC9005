/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-04-08     mazy         the first version
 */

#include <rtthread.h>
#include <rtdevice.h>
#include <dfs_posix.h>

#include <libavformat/avformat.h>
#include <libavformat/url.h>
#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
#include <libavutil/opt.h>
#include <libswresample/swresample.h>

#include "csi_ahmi_i2s.h"
#include "csi_hal_core.h"
#include "h264decode.h"
#include "ffmpeg_promp4.h"
#include "platform.h"
#include "wdg.h"

#define DBG_TAG     "ffmpeg"
#define DBG_LVL     DBG_LOG
#include <rtdbg.h>

extern URLProtocol ff_file_protocol;
extern AVInputFormat ff_mov_demuxer;
extern AVBitStreamFilter ff_h264_mp4toannexb_bsf;
extern AVCodec ff_h264_decoder;
extern AVCodec ff_aac_decoder;

extern volatile uint32_t gMountFSSuccessFlag;
extern volatile uint32_t gCurrentH264DecodePageId;

#define USE_AUDIO_RESAMPLE               0
#define FFMPEG_AUDIO_OUTPUT_SAMPLE_RATE  8000
#define FFMPEG_AUDIO_OUTPUT_FORMAT       AV_SAMPLE_FMT_S16  // 16-bit PCM


#if 0
static void ff_main(void* parameter)
{
    AVFormatContext *in_ctx = NULL;
    AVBitStreamFilterContext *bsf_ctx = NULL;
    AVCodecContext *pInCodecCtx_audio = NULL;
    AVCodecContext *pInCodecCtx_video = NULL;
    AVCodec *pInCodec_audio = NULL;
    AVCodec *pInCodec_video = NULL;
    AVFrame *frame = NULL;
    SwrContext *swr_ctx = NULL;
    AVPacket pkt;
    int video_stream_idx = -1;
    int audio_stream_index = -1;
#if USE_AUDIO_RESAMPLE
    uint8_t **converted_data = NULL;
    int converted_linesize;
#else
    uint8_t *audio_buffer = NULL;
    int audio_buffer_size = 0;
#endif
    int outputFileId_audio = 0;
    int outfileFd = 0;
    int ret = 0;

    const char *input_filename = "input_8K.mp4";
//    const char *output_filename = "output.h264";

    while(gMountFSSuccessFlag == 0)
    {
        rt_thread_mdelay(100);
    }

    av_register_input_format(&ff_mov_demuxer);
    ffurl_register_protocol(&ff_file_protocol);
    av_register_bitstream_filter(&ff_h264_mp4toannexb_bsf);
    avcodec_register(&ff_h264_decoder);
    avcodec_register(&ff_aac_decoder);

    ret = avformat_open_input(&in_ctx, input_filename, NULL, NULL);
    if (ret < 0) {
        rt_kprintf("Could not open input file '%s'\n", input_filename);
        goto end;
    }

    ret = avformat_find_stream_info(in_ctx, NULL);
    if (ret < 0) {
        rt_kprintf("Failed to retrieve input stream information\n");
        goto end;
    }

    audio_stream_index = av_find_best_stream(in_ctx, AVMEDIA_TYPE_AUDIO, -1, -1, NULL, 0);
    if (audio_stream_index < 0) {
        rt_kprintf("Could not find audio stream in input file\n");
        goto end;
    }

    // Find the video stream
    video_stream_idx = av_find_best_stream(in_ctx, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
    if (video_stream_idx < 0) {
        rt_kprintf("Could not find video stream in input file\n");
        goto end;
    }

    pInCodecCtx_video = in_ctx->streams[video_stream_idx]->codec;
    pInCodec_video = avcodec_find_decoder(pInCodecCtx_video->codec_id);
    if(avcodec_open2(pInCodecCtx_video, pInCodec_video, NULL) < 0)
    {
        rt_kprintf("error avcodec_open failed video.\n");
        goto end;
    }

    pInCodecCtx_audio = in_ctx->streams[audio_stream_index]->codec;
    pInCodec_audio = avcodec_find_decoder(pInCodecCtx_audio->codec_id);
    if(avcodec_open2(pInCodecCtx_audio, pInCodec_audio, NULL) < 0)
    {
        rt_kprintf("error avcodec_open failed audio.\n");
        goto end;
    }

    // 初始化重采样上下文
    swr_ctx = swr_alloc();
    if (!swr_ctx) {
        rt_kprintf("Could not allocate resampler context\n");
        goto end;
    }

    // 设置重采样参数
    av_opt_set_int(swr_ctx, "in_channel_layout", pInCodecCtx_audio->channel_layout, 0);
    av_opt_set_int(swr_ctx, "out_channel_layout", pInCodecCtx_audio->channel_layout, 0);
    av_opt_set_int(swr_ctx, "in_sample_rate", pInCodecCtx_audio->sample_rate, 0);
#if USE_AUDIO_RESAMPLE
    av_opt_set_int(swr_ctx, "out_sample_rate", FFMPEG_AUDIO_OUTPUT_SAMPLE_RATE, 0);
#else
    av_opt_set_int(swr_ctx, "out_sample_rate", pInCodecCtx_audio->sample_rate, 0);
#endif
    av_opt_set_sample_fmt(swr_ctx, "in_sample_fmt", pInCodecCtx_audio->sample_fmt, 0);
    av_opt_set_sample_fmt(swr_ctx, "out_sample_fmt", FFMPEG_AUDIO_OUTPUT_FORMAT, 0); // 输出为16位PCM

    if ((ret = swr_init(swr_ctx)) < 0) {
        rt_kprintf("Failed to initialize the resampling context: %s\n", av_err2str(ret));
        goto end;
    }

    frame = av_frame_alloc();
    if (!frame) {
        rt_kprintf("Could not allocate audio frame\n");
        goto end;
    }

    // Initialize the bitstream filter for h264_mp4toannexb
    bsf_ctx = av_bitstream_filter_init("h264_mp4toannexb");
    if (!bsf_ctx) {
        rt_kprintf("Could not initialize h264_mp4toannexb bitstream filter\n");
        ret = AVERROR_BSF_NOT_FOUND;
        goto end;
    }

    // 打开输出文件
//    outputFileId_audio = open("output.pcm", O_RDWR | O_CREAT);
//    if (outputFileId_audio < 0) {
//        rt_kprintf("Could not open output file\n");
//        goto end;
//    }

//    outfileFd = open(output_filename, O_RDWR | O_CREAT);
//    if (outfileFd < 0) {
//        rt_kprintf("Could not open output file '%s'\n", output_filename);
//        ret = AVERROR(EIO);
//        goto end;
//    }

    av_init_packet(&pkt);
    pkt.data = NULL;
    pkt.size = 0;

#if USE_AUDIO_RESAMPLE
    // 分配转换后的数据缓冲区
    if ((ret = av_samples_alloc_array_and_samples(&converted_data, &converted_linesize,
                                               pInCodecCtx_audio->channels,
                                               FFMPEG_AUDIO_OUTPUT_SAMPLE_RATE * pInCodecCtx_audio->channels / pInCodecCtx_audio->sample_rate + 1,
                                               FFMPEG_AUDIO_OUTPUT_FORMAT, 0)) < 0) {
        rt_kprintf("Could not allocate samples buffer: %s\n", av_err2str(ret));
        goto end;
    }
#endif

    // Read packets from input and write to output
    while (av_read_frame(in_ctx, &pkt) >= 0) {
        if (pkt.stream_index == video_stream_idx) {
            uint8_t *out_data = NULL;
            int out_size = 0;
            // Apply bitstream filter (different API in 3.0.1)
            ret = av_bitstream_filter_filter(bsf_ctx,
                                           in_ctx->streams[video_stream_idx]->codec,
                                           NULL,
                                           &out_data, &out_size,
                                           pkt.data, pkt.size,
                                           pkt.flags & AV_PKT_FLAG_KEY);

            if (ret < 0) {
                rt_kprintf("Failed to filter packet\n");
                av_packet_unref(&pkt);
                break;
            }

            // Write the raw H.264 data to output file
            if (out_size > 0) {
                //write(outfileFd, out_data, out_size);

                g_mp4SampleDataPtr = out_data;
                g_mp4SampleDataSize = out_size;

                while(NULL != g_mp4SampleDataPtr)
                {
                    rt_thread_mdelay(10);
                }

                // Free the output data if it was allocated by the filter
                if (out_data != pkt.data) {
                    av_free(out_data);
                }
            }
        }

        if (pkt.stream_index == audio_stream_index)
        {
            int got_frame = 0;

            // 解码音频帧
            ret = avcodec_decode_audio4(pInCodecCtx_audio, frame, &got_frame, &pkt);
            if (ret < 0) {
                rt_kprintf("Error decoding audio frame: %s\n", av_err2str(ret));
                break;
            }

            if (got_frame) {
#if USE_AUDIO_RESAMPLE
            // 计算输出样本数
            int out_samples = av_rescale_rnd(swr_get_delay(swr_ctx, pInCodecCtx_audio->sample_rate) + frame->nb_samples,
                        FFMPEG_AUDIO_OUTPUT_SAMPLE_RATE, pInCodecCtx_audio->sample_rate, AV_ROUND_UP);

            // 重采样
            ret = swr_convert(swr_ctx, converted_data, out_samples,
                             (const uint8_t **)frame->data, frame->nb_samples);
            if (ret < 0) {
                rt_kprintf("Error while converting: %s\n", av_err2str(ret));
                break;
            }

            // 计算实际转换的字节数
           int data_size = av_samples_get_buffer_size(NULL, pInCodecCtx_audio->channels,
                                                   ret, FFMPEG_AUDIO_OUTPUT_FORMAT, 1);
           if (data_size < 0) {
               rt_kprintf("Could not get sample buffer size\n");
               break;
           }

            // 写入PCM数据到文件
            write(outputFileId_audio, converted_data[0], data_size);
#else
            // 计算输出缓冲区大小
            int out_samples = swr_get_out_samples(swr_ctx, frame->nb_samples);
            int out_buffer_size = av_samples_get_buffer_size(NULL, pInCodecCtx_audio->channels,
                                            out_samples, FFMPEG_AUDIO_OUTPUT_FORMAT, 1);

            if (out_buffer_size < 0) {
                rt_kprintf("Could not get sample buffer size\n");
                break;
            }

            // 分配输出缓冲区
            if (!audio_buffer || audio_buffer_size < out_buffer_size) {
                av_free(audio_buffer);
                audio_buffer_size = out_buffer_size;
                audio_buffer = av_malloc(audio_buffer_size);
                if (!audio_buffer) {
                    rt_kprintf("Could not allocate audio buffer\n");
                    ret = AVERROR(ENOMEM);
                    break;
                }
            }

            // 重采样
            ret = swr_convert(swr_ctx, &audio_buffer, out_samples,
                             (const uint8_t **)frame->data, frame->nb_samples);
            if (ret < 0) {
                rt_kprintf("Error while converting: %s\n", av_err2str(ret));
                break;
            }

            // 写入PCM数据到文件
//            write(outputFileId_audio, audio_buffer, out_buffer_size);
//            memcpy((void *)((uint32_t)g_soundBuff + g_soundSize), audio_buffer, out_buffer_size);
//            g_soundSize += out_buffer_size;
//            memcpy((void *)g_soundBuff, audio_buffer, out_buffer_size);
//            csi_ahmi_i2s_play((uint16_t*)(g_soundBuff), out_buffer_size, 0, 0);
//            rt_thread_mdelay(1000);
#endif
            }
        }

        av_packet_unref(&pkt);
    }

#if USE_AUDIO_RESAMPLE
    // 刷新解码器
   pkt.data = NULL;
   pkt.size = 0;
   while (1) {
       int got_frame = 0;
       ret = avcodec_decode_audio4(pInCodecCtx_audio, frame, &got_frame, &pkt);
       if (ret < 0 || !got_frame) {
           break;
       }

       // 处理剩余的帧（同上）
       int out_samples = av_rescale_rnd(
           swr_get_delay(swr_ctx, pInCodecCtx_audio->sample_rate) + frame->nb_samples,
           FFMPEG_AUDIO_OUTPUT_SAMPLE_RATE, pInCodecCtx_audio->sample_rate, AV_ROUND_UP);

       ret = swr_convert(swr_ctx, converted_data, out_samples,
                        (const uint8_t **)frame->data, frame->nb_samples);
       if (ret > 0) {
           int data_size = av_samples_get_buffer_size(NULL, pInCodecCtx_audio->channels,
                                                   ret, FFMPEG_AUDIO_OUTPUT_FORMAT, 1);
           write(outputFileId_audio, converted_data[0], data_size);
       }
   }
#endif

    rt_kprintf("ffmpeg process end.\n");

end://    if(outfileFd) close(outfileFd);;
//    if (outputFileId_audio) close(outputFileId_audio);
#if USE_AUDIO_RESAMPLE
    if (converted_data) av_freep(&converted_data[0]);
    av_freep(&converted_data);
#endif
    if (frame) av_frame_free(&frame);
    if (swr_ctx) swr_free(&swr_ctx);
    if (pInCodecCtx_video) avcodec_close(pInCodecCtx_video);
    if (pInCodecCtx_audio) avcodec_close(pInCodecCtx_audio);
    if (bsf_ctx) av_bitstream_filter_close(bsf_ctx);
    if (in_ctx) avformat_close_input(&in_ctx);

    while(1)
    {
        rt_thread_mdelay(100);
    }
}
#endif

void FFMPEG_EnvInit(void)
{
    static uint8_t ffmpegInitFlag = 0;

    if(0 == ffmpegInitFlag)
    {
        av_register_input_format(&ff_mov_demuxer);
        ffurl_register_protocol(&ff_file_protocol);
        av_register_bitstream_filter(&ff_h264_mp4toannexb_bsf);
        avcodec_register(&ff_h264_decoder);
        avcodec_register(&ff_aac_decoder);
        ffmpegInitFlag = 1;
    }
}


int FFMPEG_CodecInit(uint32_t pageId)
{
#ifndef USE_FFMPEG_LIB
    return 0;
#endif

    int ret = 0;

    H264BaseInfoSt *h264BaseInfoSt = gH264BaseInfoPtr + pageId;

    FFMPEG_EnvInit();

    if(NULL != h264BaseInfoSt->inCtx)
    {
        return 0;
    }

    int fd = open(h264BaseInfoSt->videoPathInfo, O_RDONLY);
    if(fd < 0)
    {
        return -1;
    }
    close(fd);

 

    ret = avformat_open_input(&(h264BaseInfoSt->inCtx), h264BaseInfoSt->videoPathInfo, NULL, NULL);
    if (ret < 0) {
        rt_kprintf("Could not open input file '%s'\n", h264BaseInfoSt->videoPathInfo);
        return -1;
    }
    WDG_FEED();    /* codec open is a long non-yield stretch, keep watchdog alive */

    ret = avformat_find_stream_info(h264BaseInfoSt->inCtx, NULL);
    if (ret < 0) {
        rt_kprintf("Failed to retrieve input stream information\n");
        return -1;
    }
    WDG_FEED();    /* codec open is a long non-yield stretch, keep watchdog alive */

    // Find the video stream
    h264BaseInfoSt->videoStreamIndex = av_find_best_stream(h264BaseInfoSt->inCtx, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
    if (h264BaseInfoSt->videoStreamIndex < 0) {
        rt_kprintf("Could not find video stream in input file\n");
        return -1;
    }

    h264BaseInfoSt->CodecCtxVideo = h264BaseInfoSt->inCtx->streams[h264BaseInfoSt->videoStreamIndex]->codec;
    h264BaseInfoSt->codecVideo = avcodec_find_decoder(h264BaseInfoSt->CodecCtxVideo->codec_id);
    
    if(avcodec_open2(h264BaseInfoSt->CodecCtxVideo, h264BaseInfoSt->codecVideo, NULL) < 0)
    {
        rt_kprintf("error avcodec_open failed video.\n");
        return -1;
    }
    WDG_FEED();    /* codec open is a long non-yield stretch, keep watchdog alive */

    // Find the audio stream
    h264BaseInfoSt->audioStreamIndex = av_find_best_stream(h264BaseInfoSt->inCtx, AVMEDIA_TYPE_AUDIO, -1, -1, NULL, 0);
    if (h264BaseInfoSt->audioStreamIndex < 0) {
        rt_kprintf("Could not find audio stream in input file\n");
        return -1;
    }

    h264BaseInfoSt->codecCtxAudio = h264BaseInfoSt->inCtx->streams[h264BaseInfoSt->audioStreamIndex]->codec;

	 h264BaseInfoSt->codecAudio = avcodec_find_decoder(h264BaseInfoSt->codecCtxAudio->codec_id);	
	if(avcodec_open2(h264BaseInfoSt->codecCtxAudio, h264BaseInfoSt->codecAudio, NULL) < 0)
    {
        rt_kprintf("error avcodec_open failed audio.\n");
        return -1;
    }
    WDG_FEED();    /* codec open is a long non-yield stretch, keep watchdog alive */




    // 初始化重采样上下文
    h264BaseInfoSt->swrCtx = swr_alloc();
    if (!h264BaseInfoSt->swrCtx) {
        rt_kprintf("Could not allocate resampler context\n");
        return -1;
    }

    av_opt_set_int(h264BaseInfoSt->swrCtx, "in_channel_layout", h264BaseInfoSt->codecCtxAudio->channel_layout, 0);
	av_opt_set_int(h264BaseInfoSt->swrCtx, "out_channel_layout", h264BaseInfoSt->codecCtxAudio->channel_layout, 0);
    av_opt_set_int(h264BaseInfoSt->swrCtx, "in_sample_rate", h264BaseInfoSt->codecCtxAudio->sample_rate, 0);
    av_opt_set_int(h264BaseInfoSt->swrCtx, "out_sample_rate", h264BaseInfoSt->codecCtxAudio->sample_rate, 0);
    av_opt_set_sample_fmt(h264BaseInfoSt->swrCtx, "in_sample_fmt", h264BaseInfoSt->codecCtxAudio->sample_fmt, 0);
    av_opt_set_sample_fmt(h264BaseInfoSt->swrCtx, "out_sample_fmt", FFMPEG_AUDIO_OUTPUT_FORMAT, 0); // 输出为16位PCM

    if ((ret = swr_init(h264BaseInfoSt->swrCtx)) < 0) {
        rt_kprintf("Failed to initialize the resampling context: %s\n", av_err2str(ret));
        return -1;
    }
    WDG_FEED();    /* codec open is a long non-yield stretch, keep watchdog alive */

    h264BaseInfoSt->frame = av_frame_alloc();
    if (!(h264BaseInfoSt->frame)) {
            return -1;
        }


    // Initialize the bitstream filter for h264_mp4toannexb
    h264BaseInfoSt->bsfCtx = av_bitstream_filter_init("h264_mp4toannexb");
    if (!(h264BaseInfoSt->bsfCtx)) {
        rt_kprintf("Could not initialize h264_mp4toannexb bitstream filter\n");
        ret = AVERROR_BSF_NOT_FOUND;
        return -1;
    }

    // 获取帧率信息
    // 优先使用平均帧率
    AVStream *video_stream = h264BaseInfoSt->inCtx->streams[h264BaseInfoSt->videoStreamIndex];
    double avg_fps = av_q2d(video_stream->avg_frame_rate);
    if (avg_fps >= 1.0) {
        h264BaseInfoSt->fps = (uint8_t)(avg_fps + 0.5);
    } else {
        // 如果平均帧率为0或<1，使用原始帧率
        double r_fps = av_q2d(video_stream->r_frame_rate);
        if (r_fps >= 1.0) {
            h264BaseInfoSt->fps = (uint8_t)(r_fps + 0.5);
        } else {
            h264BaseInfoSt->fps = 25;
        }
    }

    // 计算duration，防止nb_frames无效
    if (video_stream->nb_frames > 0) {
        h264BaseInfoSt->duration = (uint32_t)(video_stream->nb_frames / h264BaseInfoSt->fps);
    } else {
        // nb_frames无效时，尝试用流的duration和时间基计算
        if (video_stream->duration > 0 && video_stream->time_base.den > 0) {
            h264BaseInfoSt->duration = (uint32_t)((double)video_stream->duration
                * video_stream->time_base.num / video_stream->time_base.den);
        } else {
            h264BaseInfoSt->duration = 0;
        }
    }

    av_init_packet(&(h264BaseInfoSt->pkt));
    h264BaseInfoSt->pkt.data = NULL;
    h264BaseInfoSt->pkt.size = 0;

	rt_kprintf("FFMPEG_CodecInit end.\n");

    return 0;
}

void FFMPEG_CodecDeinit(uint32_t pageId)
{
#ifndef USE_FFMPEG_LIB
    return ;
#endif

    if(NULL == gH264BaseInfoPtr)
    {
        return ;
    }

    H264BaseInfoSt *h264BaseInfoSt = gH264BaseInfoPtr + pageId;

    if(NULL == h264BaseInfoSt->widgetClassPtr)
    {
        return ;
    }



    for(int i=0; i<2; i++)
    {
        if(NULL != h264BaseInfoSt->mp4SampleVideoDataPtr[i])
        {
            av_free(h264BaseInfoSt->mp4SampleVideoDataPtr[i]);
            h264BaseInfoSt->mp4SampleVideoDataPtr[i] = NULL;
        }
        h264BaseInfoSt->mp4SampleVideoDataSize[i] = 0;
        h264BaseInfoSt->mp4SampleVideoDataFlag[i] = 0;

        if(NULL != h264BaseInfoSt->mp4SampleSoundDataPtr[i])
        {
            av_free(h264BaseInfoSt->mp4SampleSoundDataPtr[i]);
            h264BaseInfoSt->mp4SampleSoundDataPtr[i] = NULL;
        }
        h264BaseInfoSt->mp4SampleSoundDataSize[i] = 0;
        h264BaseInfoSt->mp4SampleSoundDataFlag[i] = 0;
    }
    h264BaseInfoSt->mp4SampleVideoDataReadIdx = 0;
    h264BaseInfoSt->mp4SampleVideoDataWriteIdx = 0;
    h264BaseInfoSt->mp4SampleSoundDataReadIdx = 0;
    h264BaseInfoSt->mp4SampleSoundDataWriteIdx = 0;
    h264BaseInfoSt->mp4SampleSoundDataPlayStartFlag = 0;

    if(h264BaseInfoSt->frame)
    {
        av_frame_free(&(h264BaseInfoSt->frame));
        h264BaseInfoSt->frame = NULL;
    }
    if(h264BaseInfoSt->swrCtx)
    {
        swr_free(&(h264BaseInfoSt->swrCtx));
        h264BaseInfoSt->swrCtx = NULL;
    }
    if(h264BaseInfoSt->CodecCtxVideo)
    {
        avcodec_close(h264BaseInfoSt->CodecCtxVideo);
        h264BaseInfoSt->CodecCtxVideo = NULL;
    }
    if(h264BaseInfoSt->codecCtxAudio)
    {
        avcodec_close(h264BaseInfoSt->codecCtxAudio);
        h264BaseInfoSt->codecCtxAudio = NULL;
    }
    if(h264BaseInfoSt->bsfCtx)
    {
        av_bitstream_filter_close(h264BaseInfoSt->bsfCtx);
        h264BaseInfoSt->bsfCtx = NULL;
    }
    if(h264BaseInfoSt->inCtx)
    {
        avformat_close_input(&(h264BaseInfoSt->inCtx));
        h264BaseInfoSt->inCtx = NULL;
    }

    rt_kprintf("FFMPEG_CodecDeinit end.\n");
}


int FFMPEG_GetMP4FrameData(uint32_t pageId)
{
#ifndef USE_FFMPEG_LIB
    return -1;
#endif

    int ret = 0;
    uint8_t videoFrameFlag = 0;

    H264BaseInfoSt *h264BaseInfoSt = gH264BaseInfoPtr + pageId;
    if(NULL == h264BaseInfoSt->inCtx)
    {
        return -1;
    }

//    rt_kprintf("FFMPEG_GetMP4FrameData start.\n");

    // Read packets from input and write to output
    while (1) {
        ret = av_read_frame(h264BaseInfoSt->inCtx, &(h264BaseInfoSt->pkt));
        if(ret < 0)
        {

            rt_kprintf("Error while av_read_frame: %s\n", av_err2str(ret));
            goto err;
        }

        uint8_t idx = h264BaseInfoSt->mp4SampleVideoDataWriteIdx;
        uint8_t notIdleFlag = h264BaseInfoSt->mp4SampleVideoDataFlag[idx];
        if(0 == notIdleFlag)
        {
            if(NULL != h264BaseInfoSt->mp4SampleVideoDataPtr[idx])
            {
                av_free(h264BaseInfoSt->mp4SampleVideoDataPtr[idx]);
                h264BaseInfoSt->mp4SampleVideoDataPtr[idx] = NULL;
            }
        }
       
        if((NULL == h264BaseInfoSt->mp4SampleVideoDataPtr[idx]) && (h264BaseInfoSt->pkt.stream_index == h264BaseInfoSt->videoStreamIndex)) {
            uint8_t *out_data = NULL;
            int out_size = 0;
            // Apply bitstream filter (different API in 3.0.1)
            ret = av_bitstream_filter_filter(h264BaseInfoSt->bsfCtx,
                                           h264BaseInfoSt->inCtx->streams[h264BaseInfoSt->videoStreamIndex]->codec,
                                           NULL,
                                           &out_data, &out_size,
                                           h264BaseInfoSt->pkt.data, h264BaseInfoSt->pkt.size,
                                           h264BaseInfoSt->pkt.flags & AV_PKT_FLAG_KEY);

            if (ret < 0) {
                rt_kprintf("Failed to filter packet\n");
                goto err;
            }

            // Write the raw H.264 data to output file
            if (out_size > 0) {
                h264BaseInfoSt->mp4SampleVideoDataPtr[idx] = out_data;
                h264BaseInfoSt->mp4SampleVideoDataSize[idx] = out_size;
                h264BaseInfoSt->mp4SampleVideoDataFlag[idx] = 1;
                h264BaseInfoSt->mp4SampleVideoDataWriteIdx = (idx == 0) ? 1 : 0;

                idx = h264BaseInfoSt->mp4SampleVideoDataWriteIdx;
                videoFrameFlag = 1;
            }
        }

        idx = h264BaseInfoSt->mp4SampleSoundDataWriteIdx;
        if (h264BaseInfoSt->pkt.stream_index == h264BaseInfoSt->audioStreamIndex)
        {

            int got_frame = 0;

            // 解码音频帧
            ret = avcodec_decode_audio4(h264BaseInfoSt->codecCtxAudio, h264BaseInfoSt->frame, &got_frame, &(h264BaseInfoSt->pkt));
            if (ret < 0) {
                rt_kprintf("Error decoding audio frame: %s\n", av_err2str(ret));
                return -1;
            }

            if (got_frame) {
                // 计算输出缓冲区大小
                int out_samples = swr_get_out_samples(h264BaseInfoSt->swrCtx, h264BaseInfoSt->frame->nb_samples);
                int out_buffer_size = av_samples_get_buffer_size(NULL, h264BaseInfoSt->codecCtxAudio->channels,
                                                out_samples, FFMPEG_AUDIO_OUTPUT_FORMAT, 1);

                if (out_buffer_size < 0) {
                    rt_kprintf("Could not get sample buffer size\n");
                    return -1;
                }

                uint8_t *audioBuffer = h264BaseInfoSt->mp4SampleSoundDataPtr[idx];
                uint32_t audioBufferSize = h264BaseInfoSt->mp4SampleSoundDataSize[idx];
                // 分配输出缓冲区
                if (!audioBuffer || audioBufferSize < out_buffer_size) {
                    //csi_ahmi_i2s_stop();
                    av_free(audioBuffer);
                    h264BaseInfoSt->mp4SampleSoundDataSize[idx] = out_buffer_size;
                    audioBuffer = av_malloc(out_buffer_size);
                    if (!audioBuffer) {
                        rt_kprintf("Could not allocate audio buffer\n");
                        ret = AVERROR(ENOMEM);
                        return -1;
                    }
                    h264BaseInfoSt->mp4SampleSoundDataPtr[idx] = audioBuffer;
                } 

                // 重采样
                ret = swr_convert(h264BaseInfoSt->swrCtx, &audioBuffer, out_samples,
                                 (const uint8_t **)h264BaseInfoSt->frame->data, h264BaseInfoSt->frame->nb_samples);
                if (ret < 0) {
                    rt_kprintf("Error while converting: %s\n", av_err2str(ret));
                    return -1;
                }

                

                if(h264BaseInfoSt->mp4SampleSoundDataPlayStartFlag > 0)
                {
                    if(pageId != gCurrentH264DecodePageId)
                    {
                        ff_csi_ahmi_i2s_stop(gCurrentH264DecodePageId);
                    }

                    gI2SOwner = I2S_OWN_BY_VIDEO;
                    h264BaseInfoSt->mp4SampleSoundDataFlag[idx] = 1;
                    h264BaseInfoSt->mp4SampleSoundDataWriteIdx = (idx == 0) ? 1 : 0;
                    idx = h264BaseInfoSt->mp4SampleSoundDataWriteIdx;

                    if(0 == h264BaseInfoSt->mp4SampleSoundDataFlag[idx])
                    {
                        ff_csi_ahmi_i2s_init(h264BaseInfoSt->configAudioSampleRate);
                        ff_csi_ahmi_i2s_play((uint16_t*)(audioBuffer), out_buffer_size);
                    }
                }
            }

        }

        av_packet_unref(&(h264BaseInfoSt->pkt));

        if(videoFrameFlag)
        {


            break;
        }
    }

    return 0;

    err:

        av_packet_unref(&(h264BaseInfoSt->pkt));
        return -1;
}

//void FFmpeg_Thread(void)
////static void ffmpeg_test(int argc, char**argv)
//{
//    rt_thread_t tid = RT_NULL;
//    tid = rt_thread_create("ffmpeg", ff_main, NULL, 40960, 14, 5);
//    if (tid != RT_NULL) {
//        rt_thread_startup(tid);
//    } else {
//        rt_kprintf("failed to create mount ffmpeg thread.\n");
//    }
//}
//MSH_CMD_EXPORT(ffmpeg_test, test ffmpeg);

uint16_t ff_databuffer[32] = {0};

extern uint8_t channelNum;
uint32_t ff_currentmusicSIZE = 0;
uint16_t* ff_currentmusicSTART = 0;
uint16_t* ff_currentmusicPos = 0;
static I2S_HandleTypeDef ff_hi2shandle = {.Instance = I2S};
volatile uint8_t FF_I2SInitFlag = 0;
extern uint8_t sI2SInitFlag;
void ff_csi_ahmi_i2s_init(uint32_t SampleRate)
{
    if(0 != FF_I2SInitFlag)
    {
        return ;
    }

    switch(SampleRate)
    {
    case I2S_AUDIOFREQ_8K:
    case I2S_AUDIOFREQ_11K:
    case I2S_AUDIOFREQ_12K:
    case I2S_AUDIOFREQ_16K:
    case I2S_AUDIOFREQ_22K:
    case I2S_AUDIOFREQ_24K:
    case I2S_AUDIOFREQ_32K:
    case I2S_AUDIOFREQ_44K:
    case I2S_AUDIOFREQ_48K:
    case I2S_AUDIOFREQ_96K:
    case I2S_AUDIOFREQ_192K:
    case I2S_AUDIOFREQ_256K:
        break;
    default:
        SampleRate = I2S_AUDIOFREQ_16K;//GC9002 system PLL is 480M, duty_h duty_l max 0xFF, can't support less than 16KHz
        break;
    }

    HAL_I2S_StructInit(&ff_hi2shandle.Init);

    ff_hi2shandle.Init.TxTriggerLevel = I2S_TRIGGER_LEVEL_2;
    ff_hi2shandle.Init.AudioFreq = SampleRate; //(SampleRate & AUDIO_OUT_SMAPLERATE_MASK);
    HAL_I2S_Init(&ff_hi2shandle);

    FF_I2SInitFlag = 1;

    sI2SInitFlag = 0;

}


void ff_csi_ahmi_i2s_stop(uint32_t pageId)
{
#ifndef USE_FFMPEG_LIB
    return ;
#endif
    if(gH264BaseInfoPtr[pageId].mp4SampleSoundDataPlayStartFlag > 0)
    {
        FF_I2SInitFlag = 0;
        gI2SOwner = I2S_OWN_BY_NONE;
        HAL_I2S_DeInit(&ff_hi2shandle);
        csi_hal_irq_disable(I2S_IRQn);
        gH264BaseInfoPtr[pageId].mp4SampleSoundDataPlayStartFlag = 0;


    }
}



void FF_I2S_IRQHandler(void)
{
    rt_interrupt_enter();

    int i = 0;
    __HAL_I2S_CHX_TX_CLEAR_OVRFLAG(&ff_hi2shandle, ff_hi2shandle.Init.Channel);

    if (((ff_hi2shandle.Instance->Chx[ff_hi2shandle.Init.Channel].ISR & I2S_FLAG_TXFE) == I2S_FLAG_TXFE) && (__HAL_I2S_CHX_GET_IT_SOURCE(&ff_hi2shandle, ff_hi2shandle.Init.Channel, I2S_IT_TXFEM) != RESET))
    {
        for(i = 0; i < (I2S_TX_FIFO_DEPTH - 1); i++)
        {

            ff_hi2shandle.Instance->Chx[ff_hi2shandle.Init.Channel].LTHR = ff_databuffer[channelNum*i];
            ff_hi2shandle.Instance->Chx[ff_hi2shandle.Init.Channel].RTHR = ff_databuffer[channelNum*i + (channelNum - 1)];

        }

        for(i = 0; i < (I2S_TX_FIFO_DEPTH - 1) * channelNum; i++)
        {
            ff_databuffer[i] = *ff_currentmusicPos;
            ff_currentmusicPos++;
        }

        if(((uint32_t)ff_currentmusicPos - (uint32_t)ff_currentmusicSTART) >= ff_currentmusicSIZE)
        {
            uint8_t idx = gH264BaseInfoPtr[gCurrentH264DecodePageId].mp4SampleSoundDataReadIdx;
            gH264BaseInfoPtr[gCurrentH264DecodePageId].mp4SampleSoundDataFlag[idx] = 0;
            gH264BaseInfoPtr[gCurrentH264DecodePageId].mp4SampleSoundDataReadIdx = (idx == 0) ? 1 : 0;
            idx = gH264BaseInfoPtr[gCurrentH264DecodePageId].mp4SampleSoundDataReadIdx;
            if(0 != gH264BaseInfoPtr[gCurrentH264DecodePageId].mp4SampleSoundDataFlag[idx])
            {
                ff_currentmusicSTART = (uint16_t *)(gH264BaseInfoPtr[gCurrentH264DecodePageId].mp4SampleSoundDataPtr[idx]);
                ff_currentmusicPos = ff_currentmusicSTART;
                ff_currentmusicSIZE = gH264BaseInfoPtr[gCurrentH264DecodePageId].mp4SampleSoundDataSize[idx];

                for(int i = 0; i < (I2S_TX_FIFO_DEPTH - 1) * channelNum; i++)
                {
                    ff_databuffer[i] = *ff_currentmusicPos;
                    ff_currentmusicPos++;
                }
            }
            else
            {
                csi_hal_irq_disable(I2S_IRQn);

            }
        }
    }

_end:
    rt_interrupt_leave();
}

void ff_csi_ahmi_i2s_play(uint16_t *MusicStart, uint32_t MusicSize)
{
    csi_hal_irq_disable(I2S_IRQn);

    ff_currentmusicSTART = MusicStart;
    ff_currentmusicPos = MusicStart;
    ff_currentmusicSIZE = MusicSize;

    for(int i = 0; i < (I2S_TX_FIFO_DEPTH - 1) * channelNum; i++)
    {
        ff_databuffer[i] = *ff_currentmusicPos;
        ff_currentmusicPos++;
    }

    csi_hal_irq_register(I2S_IRQn, FF_I2S_IRQHandler);
    csi_hal_irq_enable(I2S_IRQn);
    HAL_I2S_Transmit_IT(&ff_hi2shandle, (uint8_t*)ff_currentmusicSTART, ff_currentmusicSIZE);
}

