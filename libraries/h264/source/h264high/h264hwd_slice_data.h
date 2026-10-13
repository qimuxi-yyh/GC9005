#ifndef H264HWD_SLICE_DATA_H
#define H264HWD_SLICE_DATA_H


#include "h264hwd_container.h"
#include "basetype.h"
#include "h264hwd_stream.h"
#include "h264hwd_cfg.h"
#include "h264hwd_slice_header.h"
#include "h264hwd_storage.h"


u32 h264bsdDecodeSliceData( decContainer_t * pDecCont,  strmData_t *pStrmData,
    sliceHeader_t *pSliceHeader);

void h264bsdMarkSliceCorrupted(storage_t *pStorage, u32 firstMbInSlice);

#endif /* #ifdef H264HWD_SLICE_DATA_H */
