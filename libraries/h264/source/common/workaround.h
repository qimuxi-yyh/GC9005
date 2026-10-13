#ifndef WORKAROUND_H_DEFINED
#define WORKAROUND_H_DEFINED

#include "basetype.h"

/* Union containing structures to hold different formats' workarounds. */
typedef union workaround_s 
{
    struct {
        u32 stuffing;
        u32 startCode;
    } mpeg;
    struct {
        u32 multibuffer;
    } rv;
    struct {
        u32 frameNum;
    } h264;
} workaround_t;

#ifndef HANTRO_TRUE
    #define HANTRO_TRUE     (1)
#endif /* HANTRO_TRUE */

#ifndef HANTRO_FALSE
    #define HANTRO_FALSE    (0)
#endif /* HANTRO_FALSE*/

void InitWorkarounds(u32 decMode, workaround_t *pWorkarounds );
void PrepareStuffingWorkaround( u8 *pDecOut, u32 vopWidth, u32 vopHeight );
u32  ProcessStuffingWorkaround( u8 * pDecOut, u8 * pRefPic, u32 vopWidth, 
                                u32 vopHeight );
void PrepareStartCodeWorkaround( u8 *pDecOut, u32 vopWidth, u32 vopHeight,
    u32 topField );
u32  ProcessStartCodeWorkaround( u8 *pDecOut, u32 vopWidth, u32 vopHeight,
    u32 topField );

#endif /* WORKAROUND_H_DEFINED */
