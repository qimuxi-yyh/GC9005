#ifndef __GC90XX_DDR_SIZE_H__
#define __GC90XX_DDR_SIZE_H__

#ifdef __cplusplus
extern "C" {
#endif
#include "rtconfig.h"
#include "gc_heap_config.h"
#if defined(GC9005_DDR_08MB)
#define DDR_CAP_8M_MACRO        1
#elif defined(GC9005_DDR_16MB)
#define DDR_CAP_16M_MACRO        1
#elif defined(GC9005_DDR_32MB)
#define DDR_CAP_32M_MACRO        1
#elif defined(GC9005_DDR_64MB)
#define DDR_CAP_64M_MACRO        1
#endif


#ifdef __cplusplus
}
#endif
#endif /* __GC90XX_DDR_SIZE_H__ */
