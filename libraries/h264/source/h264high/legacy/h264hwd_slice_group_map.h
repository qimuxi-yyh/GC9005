#ifndef H264HWD_SLICE_GROUP_MAP_H
#define H264HWD_SLICE_GROUP_MAP_H


#include "basetype.h"
#include "h264hwd_pic_param_set.h"


void h264bsdDecodeSliceGroupMap(
  u32 *map,
  picParamSet_t *pps,
  u32 sliceGroupChangeCycle,
  u32 picWidth,
  u32 picHeight);

#endif /* #ifdef H264HWD_SLICE_GROUP_MAP_H */
