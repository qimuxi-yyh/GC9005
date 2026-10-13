////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer:     
//
// Create Date:   2015/11/17
// File Name:     Trace.h
// Project Name:  AHMISimulator
// 
// Revision:
// Revision 2.00 - File Created 2015/11/17 by...
// Additional Comments:
//    
// 
////////////////////////////////////////////////////////////////////////////////
///
#include "ahmifsHeap.h"

#ifdef __cplusplus
extern "C" {
#endif

void* ahmifsMalloc(size_t size)
{
#ifdef CPU0_BOOTLOADER
    return rt_malloc(size);
#else
    return gcMalloc(size);
#endif
}

void ahmifsFree(u8* ptr)
{
#ifdef CPU0_BOOTLOADER
    rt_free((void*)ptr);
#else
    return gcFree((void*)ptr);
#endif
}

#ifdef __cplusplus
}
#endif



