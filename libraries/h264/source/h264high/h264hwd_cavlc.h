#ifndef H264HWD_CAVLC_H
#define H264HWD_CAVLC_H


#include "basetype.h"
#include "h264hwd_stream.h"


u32 h264bsdDecodeResidualBlockCavlc(strmData_t * pStrmData,
                                    u16 * coeffLevel, i32 nc, u32 maxNumCoeff);

#endif /* #ifdef H264HWD_CAVLC_H */
