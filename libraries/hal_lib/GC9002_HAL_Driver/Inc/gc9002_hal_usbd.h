#ifndef GC90X_HAL_USBD_H
#define GC90X_HAL_USBD_H

#include <stdint.h>
#include <stdbool.h>

/*!< endpoint address */
#define CDC_IN_EP  0x82
#define CDC_OUT_EP 0x01
#define CDC_INT_EP 0x83


void cdc_acm_init(void);

bool cdc_acm_data_send_with_dtr_test(void);

bool isUsbHost(void);

void cdc_acm_deinit(void );



#endif