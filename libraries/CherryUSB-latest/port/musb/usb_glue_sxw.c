/*
 * Copyright (c) 2024, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "usb_config.h"
#include "stdint.h"
#include "usb_musb_reg.h"

extern void USBH_IRQHandler(uint8_t busid);
extern void USBD_IRQHandler(uint8_t busid);

#if defined(USE_USB_1_1)

// clang-format off
static struct musb_fifo_cfg musb_device_table[] = {
{ .ep_num =  0, .style = FIFO_TXRX, .maxpacket = 64, },
{ .ep_num =  1, .style = FIFO_TX,   .maxpacket = 128, },
{ .ep_num =  1, .style = FIFO_RX,   .maxpacket = 128, },
{ .ep_num =  2, .style = FIFO_TX,   .maxpacket = 128, },
{ .ep_num =  2, .style = FIFO_RX,   .maxpacket = 128, },
{ .ep_num =  3, .style = FIFO_TX,   .maxpacket = 128, },
{ .ep_num =  3, .style = FIFO_RX,   .maxpacket = 128, },
};

static struct musb_fifo_cfg musb_host_table[] = {
{ .ep_num =  0, .style = FIFO_TXRX, .maxpacket = 64, },
{ .ep_num =  1, .style = FIFO_TX,   .maxpacket = 128, },
{ .ep_num =  1, .style = FIFO_RX,   .maxpacket = 128, },
{ .ep_num =  2, .style = FIFO_TX,   .maxpacket = 128, },
{ .ep_num =  2, .style = FIFO_RX,   .maxpacket = 128, },
{ .ep_num =  3, .style = FIFO_TX,   .maxpacket = 128, },
{ .ep_num =  3, .style = FIFO_RX,   .maxpacket = 128, },
};
// clang-format on

#else

// clang-format off
static struct musb_fifo_cfg musb_device_table[] = {
{ .ep_num =  0, .style = FIFO_TXRX, .maxpacket = 64, },
{ .ep_num =  1, .style = FIFO_TX,   .maxpacket = 512, },
{ .ep_num =  1, .style = FIFO_RX,   .maxpacket = 512, },
{ .ep_num =  2, .style = FIFO_TX,   .maxpacket = 512, },
{ .ep_num =  2, .style = FIFO_RX,   .maxpacket = 512, },
{ .ep_num =  3, .style = FIFO_TX,   .maxpacket = 512, },
{ .ep_num =  3, .style = FIFO_RX,   .maxpacket = 512, },
};

static struct musb_fifo_cfg musb_host_table[] = {
{ .ep_num =  0, .style = FIFO_TXRX, .maxpacket = 64, },
{ .ep_num =  1, .style = FIFO_TX,   .maxpacket = 512, },
{ .ep_num =  1, .style = FIFO_RX,   .maxpacket = 512, },
{ .ep_num =  2, .style = FIFO_TX,   .maxpacket = 512, },
{ .ep_num =  2, .style = FIFO_RX,   .maxpacket = 512, },
{ .ep_num =  3, .style = FIFO_TX,   .maxpacket = 512, },
{ .ep_num =  3, .style = FIFO_RX,   .maxpacket = 512, },
};
// clang-format on

#endif

uint8_t usbd_get_musb_fifo_cfg(struct musb_fifo_cfg **cfg)
{
    *cfg = musb_device_table;
    return sizeof(musb_device_table) / sizeof(musb_device_table[0]);
}

uint8_t usbh_get_musb_fifo_cfg(struct musb_fifo_cfg **cfg)
{
    *cfg = musb_host_table;
    return sizeof(musb_host_table) / sizeof(musb_host_table[0]);
}

uint32_t usb_get_musb_ram_size(void)
{
    return 6144;
}

void usbd_musb_delay_ms(uint8_t ms)
{
    /* implement later */
}

void MUSBHFSC_IRQHandler(void)
{
    rt_interrupt_enter();
#ifdef RT_USING_USB_HOST
    USBH_IRQHandler(USB_BUS_ID);
#elif defined(RT_USING_USB_DEVICE)
    USBD_IRQHandler(USB_BUS_ID);
#endif
    rt_interrupt_leave();
}
