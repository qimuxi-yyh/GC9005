#ifndef __FFMPEG_PRO_MP4_H__
#define __FFMPEG_PRO_MP4_H__



#ifdef __cplusplus
extern "C" {
#endif

void FFMPEG_EnvInit(void);
int  FFMPEG_CodecInit(uint32_t pageId);
void FFMPEG_CodecDeinit(uint32_t pageId);
int  FFMPEG_GetMP4FrameData(uint32_t pageId);
void ff_csi_ahmi_i2s_init(uint32_t SampleRate);
void ff_csi_ahmi_i2s_stop(uint32_t pageId);
void ff_csi_ahmi_i2s_play(uint16_t *MusicStart, uint32_t MusicSize);

#ifdef __cplusplus
}
#endif

#endif
