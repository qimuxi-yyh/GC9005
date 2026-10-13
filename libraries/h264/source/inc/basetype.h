#ifndef __BASETYPE_H__
#define __BASETYPE_H__

#include <stdio.h>

typedef unsigned char  u8;
typedef signed char    i8;
typedef unsigned short u16;
typedef signed short   i16;
typedef unsigned int   u32;
typedef signed int     i32;

/* SW decoder 16 bits types */
#if defined(VC1SWDEC_16BIT) || defined(MP4ENC_ARM11)
typedef unsigned short u16x;
typedef signed short   i16x;
#else
typedef unsigned int   u16x;
typedef signed int     i16x;
#endif

#endif /* __BASETYPE_H__ */
