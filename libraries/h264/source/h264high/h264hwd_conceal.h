#ifndef __H264HWD_CONCEAL_H__
#define __H264HWD_CONCEAL_H__

#include "basetype.h"
#include "h264hwd_slice_header.h"
#include "h264hwd_storage.h"
#include "h264hwd_asic.h"


void h264bsdConceal(storage_t *pStorage, DecAsicBuffers_t * pAsicBuff,
                   u32 sliceType);

#endif /* __H264HWD_CONCEAL_H__ */
