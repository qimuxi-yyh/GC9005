#ifndef __GC90XX_CPU_CORE_H__
#define __GC90XX_CPU_CORE_H__

#include "gc9005_ddr_size.h"

#ifdef __cplusplus
extern "C" {
#endif


#define CORE_0
//#define CORE_1

#ifdef CORE_0
    #define CPU_CORE_0    0
#else
    #define CPU_CORE_1    1
#endif

//#if defined(CHIP_100PINS)
//#define USE_B100IS_CHIP
//#endif

//#define USE_CORE_VOLTAGE_1_1  //core voltage is 1.1V
#define USE_CORE_VOLTAGE_1_2  //core voltage is 1.2V

#define CPU0_BOOTLOADER     1


#define CPU0_BOOTLOADER_NO_LOG    1

//#define CPU0_DDR_FOR_DEBUG  //execute code in ddr for debug, only for flash

//#define CPU0_CODE_IN_SD_CARD  //execute code in sd card

#define EMBEDDED_GC9005                     //for Embedded GC9005
#define CONFIG_RUN_BOOTLOADER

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
