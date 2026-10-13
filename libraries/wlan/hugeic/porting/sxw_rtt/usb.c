#include "os_porting.h"
#include "usb.h"
#include "queue.h"
#include "drv_usbh.h"

struct usb_device_id {
    rt_uint16_t idVendor;
    rt_uint16_t idProduct;
};

static const struct usb_device_id hgic_usb_wdev_ids[] = {
#ifdef HGIC_WLAN_4001
    {USB_DEVICE(HGIC_VENDOR_ID, HGIC_WLAN_4001)},
#endif
#ifdef HGIC_WLAN_4002
    {USB_DEVICE(HGIC_VENDOR_ID, HGIC_WLAN_4002)},
#endif
#ifdef HGIC_WLAN_4102
    {USB_DEVICE(HGIC_VENDOR_ID, HGIC_WLAN_4102)},
#endif
#ifdef HGIC_WLAN_4103
    {USB_DEVICE(HGIC_VENDOR_ID, HGIC_WLAN_4103)},
#endif
#ifdef HGIC_WLAN_4104
    {USB_DEVICE(HGIC_VENDOR_ID, HGIC_WLAN_4104)},
#endif
#ifdef HGIC_WLAN_8400
    {USB_DEVICE(HGIC_VENDOR_ID, HGIC_WLAN_8400)},
#endif
#ifdef HGIC_WLAN_8410
    {USB_DEVICE(HGIC_VENDOR_ID, HGIC_WLAN_8410)},
#endif
#ifdef HGIC_WLAN_8000
    {USB_DEVICE(HGIC_VENDOR_ID, HGIC_WLAN_8000)},
#endif
    { /* end: all zeroes */             },
};

typedef void urb_t;
typedef void usb_device_t;
typedef void usb_interface_t;
typedef int (*reinit_callback)(void *bus);

struct hgic_usb {
    struct usbh_txw *usbh;
    struct usb_device_id *id;
    usbh_complete_callback_t in_cb;
    usbh_complete_callback_t out_cb;
    void *in_arg;
    void *out_arg;
    int in_status;
    int out_status;
    unsigned int status;
};

struct hc_os_usb {
    struct hgic_usb udev;
    void *intf;
    void *intf_data;
    volatile int init_flag;
    rt_thread_t urb_in_cb_task;
    rt_thread_t urb_out_cb_task;
    struct rt_messagequeue out_mq;
    struct rt_messagequeue in_mq;
    rt_uint8_t out_msg_pool[128];
    rt_uint8_t in_msg_pool[128];
};

enum hgic_usb_state {
    HGIC_USB_STATE_DISCONNECT,
    HGIC_USB_STATE_INITED,
    HGIC_USB_STATE_RUNNING,
};

#ifndef BIT
#define BIT(nr)         (1UL << (nr))
#endif

#define HGIC_USB_STATUS_STOP    BIT(0)
#define HGIC_USB_STATUS_ERR     BIT(1)

#ifndef hgic_dbg
#define hgic_dbg(fmt, ...) PRINTF("%s:%d::"fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#endif

#ifndef hgic_err
#define hgic_err(fmt, ...) PRINTF("%s:%d::"fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#endif

extern int   hgic_usb_submit_rx_urbs(struct hgic_usb *usbdev);
extern void  hgic_state_remove(void *arg);
extern int   hgic_usb_stop(usb_device_t *dev);
extern void *hgic_usb_get_bus_priv(usb_device_t *dev);

static struct hc_os_usb g_hc_usb;

void debug_set_io(int id, int lvl)
{

    *((volatile unsigned int *)(GPIOC_BASE + 4*id)) = (lvl == 0 ? 0 : 1);
}

urb_t *sys_usb_alloc_urb(int iso_packets, int mem_flags)
{
    if (mem_flags) {// rx
        return &g_hc_usb.udev.usbh->urbin;
    } else {
        return &g_hc_usb.udev.usbh->urbout;
    }
}

void sys_usb_free_urb(urb_t *urb)
{
    (void)(urb);
    return;
}

void sys_usb_kill_urb(urb_t *urb)
{
    (void)urb;
    return;
}

void sys_usb_unlink_urb(urb_t *urb)
{
    (void)urb;
    return;
}

//void hgic_print_hex(char *buf, int len)
//{
//    int i = 0;
//
//    PRINTF("\r\n\r\n");
//    PRINTF("buf:0x%p\r\n", buf);
//    for (i = 0; i < len; i++) {
//        if (i > 0 && i % 16 == 0) { PRINTF("\r\n"); }
//        else if (i > 0 && i % 8 == 0) { PRINTF("  "); }
//        PRINTF("%02x ", buf[i] & 0xff);
//    }
//    PRINTF("\r\n\r\n");
//}

void usbh_in_complete_callback(void *arg, int nbytes)
{
    struct hc_os_usb *os_usb = (struct hc_os_usb *)arg;
    int result = RT_EOK;
    result = rt_mq_send(&os_usb->in_mq, &nbytes, 4);
    if (result != RT_EOK)
    {
        hgic_err("in mq send err\n");
    }
}

void usbh_out_complete_callback(void *arg, int nbytes)
{
    struct hc_os_usb *os_usb = (struct hc_os_usb *)arg;
    int result = RT_EOK;
    result = rt_mq_send(&os_usb->out_mq, &nbytes, 4);
    if (result != RT_EOK)
    {
        hgic_err("out mq send err\n");
    }
}

void sys_usb_fill_bulk_urb(urb_t *urb,
                           usb_device_t *dev,
                           usbh_pipe_t pipe,
                           void *transfer_buffer,
                           int buffer_length,
                           void *complete_fn,
                           void *context,
                           int flag)
{
    void *complete_func = NULL;
    struct hc_os_usb *os_usb = rt_container_of(dev, struct hc_os_usb, udev);
    uint32_t timeout = 5000;
    if(flag) {
        os_usb->udev.in_cb = complete_fn;
        os_usb->udev.in_arg = context;
        timeout = RT_WAITING_FOREVER;
        complete_func = usbh_in_complete_callback;
    } else {
        os_usb->udev.out_cb = complete_fn;
        os_usb->udev.out_arg = context;
        complete_func = usbh_out_complete_callback;
//        if(buffer_length >= 512)
//            hgic_print_hex(transfer_buffer, 512);
    }
    usbh_bulk_urb_fill(urb, pipe, transfer_buffer, buffer_length, timeout, complete_func, os_usb);
}

int sys_usb_submit_urb(urb_t *urb, int mem_flags)
{
//    if(urb == &g_hc_usb.udev.usbh->urbin)
//    {
//        rt_kprintf("submit in\n");
//    } else {
//        rt_kprintf("submit out\n");
//    }
    return usbh_submit_urb_async(urb);
}

usbh_pipe_t sys_usb_sndbulkpipe(usb_device_t *dev, unsigned int endpoint)
{
    struct hc_os_usb *os_usb = rt_container_of(dev, struct hc_os_usb, udev);
    return os_usb->udev.usbh->bulkout;
}

usbh_pipe_t sys_usb_rcvbulkpipe(usb_device_t *dev, unsigned int endpoint)
{
    struct hc_os_usb *os_usb = rt_container_of(dev, struct hc_os_usb, udev);
    return os_usb->udev.usbh->bulkin;
}

usb_device_t *sys_interface_to_usbdev(usb_device_t *dev)
{
    struct hc_os_usb *os_usb = rt_container_of(dev, struct hc_os_usb, udev);
    return &os_usb->udev;
}

void *sys_usbdev_to_dev(usb_device_t *udev)
{
    return udev;
}

void sys_usb_set_intfdata(usb_device_t *dev, void *data)
{
    struct hc_os_usb *os_usb = rt_container_of(dev, struct hc_os_usb, udev);
    os_usb->intf_data = data;
}

void *sys_usb_get_intfdata(usb_device_t *dev)
{
    struct hc_os_usb *os_usb = rt_container_of(dev, struct hc_os_usb, udev);
    return os_usb->intf_data;
}

void *sys_usb_get_dev(usb_device_t *udev)
{
    return udev;
}

unsigned short usb_get_vendor(usb_device_id_t *id)
{
    struct usb_device_id *dev_id = (struct usb_device_id *)id;
    return dev_id->idVendor;
}

unsigned short usb_get_product(usb_device_id_t *id)
{
    struct usb_device_id *dev_id = (struct usb_device_id *)id;
    return dev_id->idProduct;
}

struct hgics_usb {
    usb_device_t *udev;
    uint32_t   ep_in, ep_out;
    uint32_t   ep_out_size, ep_in_size;
    uint32_t   status;
};
void hgic_usb_init_endpoint(void *udev, usb_interface_t *iface)
{
    (void)udev;
    (void)iface;
    struct hgics_usb *dev = (struct hgics_usb *)udev;
    dev->ep_in_size = 512;
    dev->ep_out_size = 512;
}

void *urb_get_context(urb_t *urb)
{
    struct usbh_urb *purb = (struct usbh_urb *)urb;
    if (purb == NULL) {
        hgic_err("Input param error!\n");
        return NULL;
    }
    return purb->arg;
}

void urb_set_xfer_flags(urb_t *urb, unsigned int flags)
{
    struct usbh_urb *purb = (struct usbh_urb *)urb;
    purb->transfer_flags |= flags;
}

extern void hgic_usb_queue_init(usb_interface_t *intf);
static int hgic_usb_reinit(void *bus)
{
    struct hgic_usb *usbdev = &g_hc_usb.udev;
    int ret = 0;

    hgic_dbg("Wakeup,reinit...\n");
    hgic_usb_queue_init(usbdev);
    usbdev->usbh   =  txw_dev_probe(0);
    usbdev->status &= ~HGIC_USB_STATUS_STOP;
    usbdev->status &= ~HGIC_USB_STATUS_ERR;
    ret = hgic_usb_submit_rx_urbs(sys_usb_get_intfdata(usbdev));
    hgic_dbg("<---Leave\n");
    return ret;
}

int sys_usb_probe(void)
{
    struct hc_os_usb *os_usb = &g_hc_usb;

    os_usb->udev.usbh = txw_dev_probe(0);
    if (os_usb->udev.usbh != NULL)
    {
        os_usb->udev.status |= (1 << HGIC_USB_STATE_RUNNING);
        return 0;
    }
    return -1;
}

static void os_hgic_usb_disconnect(struct hgic_usb *dev)
{
    struct hc_os_usb *os_usb = rt_container_of(dev, struct hc_os_usb, udev);
    int ret = 0;
    if (!os_usb) {
        return;
    }
    hgic_dbg("Disconnect hgusb:%p,intf_data:%p,%p\n", os_usb, os_usb->intf, dev);
    hgic_usb_stop(dev);
    dev->status &= ~(1 << HGIC_USB_STATE_RUNNING);
    dev->status |= (1 << HGIC_USB_STATE_DISCONNECT);
    hgic_state_remove(hgic_usb_get_bus_priv(dev));
    hgic_dbg("Leave\n");
}

rt_align(64) static unsigned char _dma_rxbuff[HGIC_USB_PKT_MAX_LEN];
unsigned char *hgic_usb_alloc_dma_rxbuff(unsigned int len, unsigned int flags)
{
//    return MALLOC_ALIGN(len, 64);
    return _dma_rxbuff;
}
void hgic_usb_free_dma_rxbuff(unsigned char *ptr)
{
    (void)ptr;
//    FREE_ALIGN(ptr);
}
extern void mem_alloc_hook(void **ptr, rt_size_t size);
extern void mem_free_hook(void **ptr);
#define TEST_DEBUG_TRACE 0


unsigned char *hgic_alloc_dma_txbuff(unsigned int len, unsigned int flags, void *func, unsigned int line)
{
//    unsigned char *ptr = MALLOC(len);
    unsigned char *ptr = MALLOC_ALIGN(len, 64);
#if(defined TEST_DEBUG_TRACE && TEST_DEBUG_TRACE == 1U)
    mem_alloc_hook_trace((void **)&ptr, count, func, line);
#endif
    return ptr;
}

void hgic_free_dma_txbuff(unsigned char *ptr)
{
//    FREE(ptr);
    FREE_ALIGN(ptr);
#if(defined TEST_DEBUG_TRACE && TEST_DEBUG_TRACE == 1U)
    mem_free_hook((void **)&ptr);
#endif
}

#define THREAD_PRIORITY         8
#define THREAD_STACK_SIZE       2048
#define THREAD_TIMESLICE        20

static void usb_urb_in_cb_task(void *arg)
{
    struct hc_os_usb *hc_usb = arg;
    RT_ASSERT(hc_usb != NULL);
    while(1)
    {
#if defined(RT_VERSION_CHECK) && (RTTHREAD_VERSION >= RT_VERSION_CHECK(5, 0, 1))
        if (rt_mq_recv(&hc_usb->in_mq, &hc_usb->udev.in_status, 4, RT_WAITING_FOREVER) > 0)
#else
        if (rt_mq_recv(&hc_usb->in_mq, &hc_usb->udev.in_status, 4, RT_WAITING_FOREVER) == RT_EOK)
#endif
        {
//            hgic_dbg("in:%d\n", hc_usb->udev.in_status);
            if(hc_usb->udev.in_cb)
            {
//                debug_set_io(1, 0);
//                rt_kprintf("clpt in\n");
                hc_usb->udev.in_cb(hc_usb->udev.in_arg, hc_usb->udev.in_status);
            }
        }
    }
}

static void usb_urb_out_cb_task(void *arg)
{
    struct hc_os_usb *hc_usb = arg;
    RT_ASSERT(hc_usb != NULL);
    while(1)
    {
#if defined(RT_VERSION_CHECK) && (RTTHREAD_VERSION >= RT_VERSION_CHECK(5, 0, 1))
        if (rt_mq_recv(&hc_usb->out_mq, &hc_usb->udev.out_status, 4, RT_WAITING_FOREVER) > 0)
#else
        if (rt_mq_recv(&hc_usb->out_mq, &hc_usb->udev.out_status, 4, RT_WAITING_FOREVER) == RT_EOK)
#endif
        {
            if(hc_usb->udev.out_cb)
            {
//                debug_set_io(3, 0);
//                rt_kprintf("clpt out\n");
                hc_usb->udev.out_cb(hc_usb->udev.out_arg, hc_usb->udev.out_status);
            }
        }
    }
}

extern int hgic_usb_probe(usb_interface_t *intf, const struct usb_device_id *id,reinit_callback cb);
int sys_usb_init(void)
{
    rt_err_t result;
    int ret = 0;
    struct hc_os_usb *hc_usb = &g_hc_usb;
    hgic_dbg("Enter\n");
    MEMSET(hc_usb, 0, sizeof(struct hc_os_usb));

    struct usbh_txw *usbh = NULL;
    rt_device_t dev = rt_device_find(USB_HOST_DEVICE);
    if (dev != RT_NULL && dev->type == RT_Device_Class_USBHost)
    {
        rt_device_init(dev);
    }
    usbh = txw_dev_probe(0);
    if (usbh != NULL)
    {
        hc_usb->udev.id = (struct usb_device_id *)&hgic_usb_wdev_ids[HGICS_DEVICE_ID_SEL];
        if(hc_usb->udev.id->idVendor != usbh->hport->device_desc.idVendor ||
           hc_usb->udev.id->idProduct != usbh->hport->device_desc.idProduct)
        {
            hgic_err("Device vendor and product  is not matched.\n");
            ret = -1;
        } else {
            hc_usb->udev.usbh = usbh;
            if(hc_usb->init_flag == 0)
            {
                result = rt_mq_init(&hc_usb->out_mq, "outmqt",
                                        &hc_usb->out_msg_pool[0],       /* 内存池指向 msg_pool */
                                        4,                              /* 每个消息的大小是 4 字节 */
                                        sizeof(hc_usb->out_msg_pool),   /* 内存池的大小是 msg_pool 的大小 */
                                        RT_IPC_FLAG_PRIO);              /* 如果有多个线程等待，优先级大小的方法分配消息 */
                if (result != RT_EOK)
                {
                    hgic_err("init out message queue failed.\n");
                    return -1;
                }
                result = rt_mq_init(&hc_usb->in_mq, "inmqt",
                                        &hc_usb->in_msg_pool[0],        /* 内存池指向 msg_pool */
                                        4,                              /* 每个消息的大小是 4 字节 */
                                        sizeof(hc_usb->in_msg_pool),    /* 内存池的大小是 msg_pool 的大小 */
                                        RT_IPC_FLAG_PRIO);              /* 如果有多个线程等待，优先级大小的方法分配消息 */
                if (result != RT_EOK)
                {
                    hgic_err("init in message queue failed.\n");
                    return -1;
                }
                hc_usb->urb_in_cb_task = rt_thread_create("urb_in",
                                                    usb_urb_in_cb_task, hc_usb,
                                                    THREAD_STACK_SIZE,
                                                    THREAD_PRIORITY-1, THREAD_TIMESLICE);
                ASSERT(hc_usb->urb_in_cb_task != RT_NULL);
                rt_thread_startup(hc_usb->urb_in_cb_task);

                hc_usb->urb_out_cb_task = rt_thread_create("urb_out",
                                                    usb_urb_out_cb_task, hc_usb,
                                                    THREAD_STACK_SIZE,
                                                    THREAD_PRIORITY, THREAD_TIMESLICE);
                ASSERT(hc_usb->urb_out_cb_task != RT_NULL);
                rt_thread_startup(hc_usb->urb_out_cb_task);
                hc_usb->init_flag = 1;
            }
            hgic_usb_probe((usb_interface_t *)&hc_usb->udev, (const struct usb_device_id *)hc_usb->udev.id, hgic_usb_reinit);
        }
    }

    hgic_dbg("Leave\n");
    return ret;
}

void sys_usb_exit(void)
{
    hgic_dbg("Enter\n");
    hgic_dbg("Leave\n");
}
