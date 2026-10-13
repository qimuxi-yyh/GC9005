#ifndef __H264DECAPI_E_H__
#define __H264DECAPI_E_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "h264decapi.h"


H264DecRet H264DecNextChPicture(H264DecInst decInst, u32 **pOutput, u32 *addr);


#ifdef __cplusplus
}
#endif

#endif/* __H264DECAPI_E_H__ */
