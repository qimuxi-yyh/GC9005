#ifndef __H264HWD_EXPORTS_H__
#define __H264HWD_EXPORTS_H__
    
#include "h264hwd_asic.h"
#include "h264hwd_storage.h"

u32 h264bsdDecodeMacroblock(storage_t * pStorage, u32 mbNum, i32 * qpY,
                                 DecAsicBuffers_t * pAsicBuff);

u32 PrepareIntraPrediction(mbStorage_t * pMb, macroblockLayer_t * mbLayer,
                             u32 constrainedIntraPred,
                             DecAsicBuffers_t * pAsicBuff);

u32 PrepareInterPrediction(mbStorage_t * pMb, macroblockLayer_t * pMbLayer,
                             dpbStorage_t * dpb, DecAsicBuffers_t * pAsicBuff);

#endif  /* __H264HWD_EXPORTS_H__ */
