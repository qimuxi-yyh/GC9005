#ifndef H264HWD_IMAGE_H
#define H264HWD_IMAGE_H


#include "basetype.h"
#include "dwl.h"


typedef struct
{
    DWLLinearMem_t *data;
    u32 width;
    u32 height;
    u32 picStruct;
} image_t;


#endif /* #ifdef H264HWD_IMAGE_H */
