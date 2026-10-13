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

#ifndef AHMIFSHEAP__H
#define AHMIFSHEAP__H

#include "ahmifsType.h"
#include "gc90xx_cpu_core.h"

#ifdef CPU0_BOOTLOADER
#include "rtthread.h"
#else
#include "gc90x_heap.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define ahmifs_memcpy rt_memcpy
#define ahmifs_memset rt_memset

void* ahmifsMalloc(size_t size);
void ahmifsFree(u8* ptr);


#ifdef __cplusplus
}
#endif


#endif


