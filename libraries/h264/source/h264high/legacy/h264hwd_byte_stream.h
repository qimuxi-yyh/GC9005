#ifndef H264HWD_BYTE_STREAM_H
#define H264HWD_BYTE_STREAM_H

#include "basetype.h"
#include "h264hwd_stream.h"

u32 h264bsdExtractNalUnit(const u8 * pByteStream, u32 len,
                          strmData_t * pStrmData, u32 * readBytes, u32 rlcMode);
const u8 *h264bsdFindNextStartCode(const u8 * pByteStream, u32 len);

#endif /* #ifdef H264HWD_BYTE_STREAM_H */
