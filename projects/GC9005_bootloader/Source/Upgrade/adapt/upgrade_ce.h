/**
  ******************************************************************************
  * @file    upgrade_ce.h
  * @author  Zhu Jiahai
  * @version V1.0.0
  * @date    05-01-2021
  * @brief   The external configuration head file of Upgrade module
  *          
  ******************************************************************************
	*/
	
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __UPGRADE_CE_H
#define __UPGRADE_CE_H

#ifdef __cplusplus
 extern "C" {
#endif
	
/* Includes ------------------------------------------------------------------*/
//#include "core_rv32.h"
#include <csi_config.h>
//#include "csi_irq.h"
//#include "csi_irq_vectors.h"
#include "gc90xx_hal.h"
#include <rthw.h>
#include "gc9005_uart.h"
#include "gc9005_sdk_hal.h"


#if(defined CPU0_BOOTLOADER_NO_LOG && CPU0_BOOTLOADER_NO_LOG == 1U)
#define UPG_LOG(...)   
#else
void my_printf(UART_TypeDef* UARTx, const char *fmt, ...);
#define UPG_LOG(fmt, ...) my_printf(SOC_DEBUG_UART, fmt, ##__VA_ARGS__)
#endif


/* Config if need verify data correction by reading data after write */
#define UPG_VERIFY_READ_AFTER_WRITE                         (0)

/* Config if bootloader need verify data correction by reading data after write */
#define UPG_BOOT_VERIFY_READ_AFTER_WRITE                    (0)

#define UPG_ASSERT(x)                                        if((x) == 0) { rt_hw_interrupt_disable(); while(1); }

#ifdef __cplusplus
}
#endif

#endif /* __UPGRADE_CE_H */




