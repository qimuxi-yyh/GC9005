#ifndef __GC90XX_CPU_CORE_H__
#define __GC90XX_CPU_CORE_H__

#include "gc9005_ddr_size.h"

#ifdef __cplusplus
extern "C" {
#endif


//#define CORE_0
#define CORE_1

#ifdef CORE_0
    #define CPU_CORE_0    0
#else
    #define CPU_CORE_1    1
#endif

//#define CPU0_BOOTLOADER     1

//#define USE_SECOND_FLASH     1
#define EMBEDDED_GC9005                     //for Embedded GC9005
#define CONFIG_RUN_CPU1
//#define SYSTEM_FREERTOS                   //for Embedded GC9005 FreeRTOS
#define SYSTEM_RTTHREAD                     //for Embedded GC9005 RTThread
#ifdef SYSTEM_RTTHREAD
#define PRINTF rt_kprintf
#else
#define PRINTF printf
#endif


#ifdef __cplusplus
}
#endif
#endif /* __GC90XX_CPU_CORE_H__ */
