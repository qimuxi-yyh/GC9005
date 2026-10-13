#ifndef __H264HWD_REGDRV_H__
#define __H264HWD_REGDRV_H__

#include "basetype.h"
#include "regdrv.h"

#define DEC_X170_ALIGN_MASK         0x07

#define DEC_X170_MODE_H264          0x00

#define DEC_X170_IRQ_DEC_RDY        0x01
#define DEC_X170_IRQ_BUS_ERROR      0x02
#define DEC_X170_IRQ_BUFFER_EMPTY   0x04
#define DEC_X170_IRQ_ASO            0x08
#define DEC_X170_IRQ_STREAM_ERROR   0x10
#define DEC_X170_IRQ_TIMEOUT        0x40

#endif  /* __H264HWD_REGDRV_H__ */
