#ifndef H264HWD_STREAM_H
#define H264HWD_STREAM_H


#include "basetype.h"


typedef struct
{
    const u8 *pStrmBuffStart;   /* pointer to start of stream buffer */
    const u8 *pStrmCurrPos;  /* current read address in stream buffer */
    u32 bitPosInWord;        /* bit position in stream buffer byte */
    u32 strmBuffSize;        /* size of stream buffer (bytes) */
    u32 strmBuffReadBits;    /* number of bits read from stream buffer */
    u32 removeEmul3Byte;     /* signal the pre-removal of emulation prevention 3 bytes */
    u32 emulByteCount;       /* counter incremented for each removed byte */
} strmData_t;


u32 h264bsdGetBits(strmData_t * pStrmData, u32 numBits);

u32 h264bsdShowBits(strmData_t * pStrmData, u32 numBits);

u32 h264bsdFlushBits(strmData_t * pStrmData, u32 numBits);

u32 h264bsdIsByteAligned(strmData_t *);

#endif /* #ifdef H264HWD_STREAM_H */
