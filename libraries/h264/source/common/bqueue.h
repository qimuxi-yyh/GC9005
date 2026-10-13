#ifndef BQUEUE_H_DEFINED
#define BQUEUE_H_DEFINED

#include "basetype.h"

typedef struct
{
    u32 *picI;
    u32 ctr;
    u32 queueSize;
    u32 prevAnchorSlot;
} bufferQueue_t;

#define BQUEUE_UNUSED (u32)(0xffffffff)

u32  BqueueInit( bufferQueue_t *bq, u32 numBuffers );
void BqueueRelease( bufferQueue_t *bq );
u32  BqueueNext( bufferQueue_t *bq, u32 ref0, u32 ref1, u32 ref2, u32 bPic );
void BqueueDiscard( bufferQueue_t *bq, u32 buffer );

#endif /* BQUEUE_H_DEFINED */
