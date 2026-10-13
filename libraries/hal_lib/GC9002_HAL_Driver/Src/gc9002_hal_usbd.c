#include "gc90xx_hal.h"
#include "core_rv32.h"
#include "csi_irq.h"


#include "FreeRTOS.h"
#include "task.h"
#include "ff.h"
#include "diskio.h"

#include "gc9002_hal_usbd.h"

#include "usbd_core.h"
#include "usbd_cdc.h"
#include "gc90xx_hal.h"



#define MAX_READ_BUFFER_SIZE 100
#define USBD_VID           0x0324
#define USBD_PID           0x0324
#define USBD_MAX_POWER     100
#define USBD_LANGID_STRING 1033
#define USBD_LANGID_STRING 1033

/*!< config descriptor size */
#define USB_CONFIG_SIZE (9 + CDC_ACM_DESCRIPTOR_LEN)

/*!< global descriptor */
static const uint8_t cdc_descriptor[] = {
	
	
    USB_DEVICE_DESCRIPTOR_INIT(USB_2_0, 0xef, 0x02, 0x01, USBD_VID, USBD_PID, 0x0200, 0x01),
    USB_CONFIG_DESCRIPTOR_INIT(USB_CONFIG_SIZE, 0x02, 0x01, USB_CONFIG_BUS_POWERED, USBD_MAX_POWER),
    CDC_ACM_DESCRIPTOR_INIT(0x00, CDC_INT_EP, CDC_OUT_EP, CDC_IN_EP, 0x02),
    ///////////////////////////////////////
    /// string0 descriptor
    ///////////////////////////////////////
    USB_LANGID_INIT(USBD_LANGID_STRING),
    ///////////////////////////////////////
    /// string1 descriptor
    ///////////////////////////////////////
    0x14,                       /* bLength */
    USB_DESCRIPTOR_TYPE_STRING, /* bDescriptorType */
    'C', 0x00,                  /* wcChar0 */
    'h', 0x00,                  /* wcChar1 */
    'e', 0x00,                  /* wcChar2 */
    'r', 0x00,                  /* wcChar3 */
    'r', 0x00,                  /* wcChar4 */
    'y', 0x00,                  /* wcChar5 */
    'U', 0x00,                  /* wcChar6 */
    'S', 0x00,                  /* wcChar7 */
    'B', 0x00,                  /* wcChar8 */
    ///////////////////////////////////////
    /// string2 descriptor
    ///////////////////////////////////////
    0x26,                       /* bLength */
    USB_DESCRIPTOR_TYPE_STRING, /* bDescriptorType */
    's', 0x00,                  /* wcChar0 */
    'x', 0x00,                  /* wcChar1 */
    'w', 0x00,                  /* wcChar2 */
    '-', 0x00,                  /* wcChar3 */
    'a', 0x00,                  /* wcChar4 */
    'd', 0x00,                  /* wcChar5 */
    'm', 0x00,                  /* wcChar6 */
    'i', 0x00,                  /* wcChar7 */
    'n', 0x00,                  /* wcChar8 */
    '_', 0x00,                  /* wcChar9 */
    'C', 0x00,                  /* wcChar10 */
    'D', 0x00,                  /* wcChar11 */
    'C', 0x00,                  /* wcChar12 */
    '_', 0x00,                  /* wcChar13 */
    'D', 0x00,                  /* wcChar14 */
    'E', 0x00,                  /* wcChar15 */
    'M', 0x00,                  /* wcChar16 */
    'O', 0x00,                  /* wcChar17 */
    ///////////////////////////////////////
    /// string3 descriptor
    ///////////////////////////////////////
    0x16,                       /* bLength */
    USB_DESCRIPTOR_TYPE_STRING, /* bDescriptorType */
    '2', 0x00,                  /* wcChar0 */
    '0', 0x00,                  /* wcChar1 */
    '2', 0x00,                  /* wcChar2 */
    '2', 0x00,                  /* wcChar3 */
    '1', 0x00,                  /* wcChar4 */
    '2', 0x00,                  /* wcChar5 */
    '3', 0x00,                  /* wcChar6 */
    '4', 0x00,                  /* wcChar7 */
    '5', 0x00,                  /* wcChar8 */
    '6', 0x00,                  /* wcChar9 */


    0x00
};

USB_NOCACHE_RAM_SECTION USB_MEM_ALIGNX uint8_t read_buffer[MAX_READ_BUFFER_SIZE];
USB_NOCACHE_RAM_SECTION USB_MEM_ALIGNX uint8_t read_buffer_bak[MAX_READ_BUFFER_SIZE];

volatile bool ep_tx_busy_flag = false;
volatile bool connected = false;

extern void usbd_Parse_data(uint8_t *data,uint32_t size);

#ifdef CONFIG_USB_HS
#define CDC_MAX_MPS 512
#else
#define CDC_MAX_MPS 64
#endif

void usbd_configure_done_callback(void)
{

    usbd_ep_start_read(CDC_OUT_EP, read_buffer,MAX_READ_BUFFER_SIZE);
	
	connected =true;
	
	
}

void usbd_cdc_acm_bulk_out(uint8_t ep, uint32_t nbytes)
{

    USB_LOG_RAW("actual out len:%d ,\r\n", nbytes);
	memcpy(read_buffer_bak,read_buffer, MAX_READ_BUFFER_SIZE);
	usbd_ep_start_read(CDC_OUT_EP, read_buffer, MAX_READ_BUFFER_SIZE);
	#if(defined CONFIG_RUN_BOOTLOADER && CONFIG_RUN_BOOTLOADER == 1U)	
	
	usbd_Parse_data(read_buffer_bak, nbytes);
	#endif
	
	
	
	

}

void usbd_cdc_acm_bulk_in(uint8_t ep, uint32_t nbytes)
{
    //USB_LOG_RAW("actual in len:%d,ep: %04x\r\n", nbytes,ep);

    if ((nbytes % CDC_MAX_MPS) == 0 && nbytes) {
        /* send zlp */
        usbd_ep_start_write(CDC_IN_EP, NULL, 0);
    } else {	
        ep_tx_busy_flag = false;
    }
}


int  usbd_cdc_acm_write_in(const uint8_t *data, uint32_t data_len)
{

	int ret = usbd_ep_start_write(CDC_IN_EP, data, data_len);
	return  ret;
	
    
}

 
/*!< endpoint call back */
struct usbd_endpoint cdc_out_ep = {
    .ep_addr = CDC_OUT_EP,
    .ep_cb = usbd_cdc_acm_bulk_out
};

struct usbd_endpoint cdc_in_ep = {
    .ep_addr = CDC_IN_EP,
    .ep_cb = usbd_cdc_acm_bulk_in
};

struct usbd_interface intf0;
struct usbd_interface intf1;

void cdc_acm_init(void)
{
	
    usbd_desc_register(cdc_descriptor);
    usbd_add_interface(usbd_cdc_acm_init_intf(&intf0));
    usbd_add_interface(usbd_cdc_acm_init_intf(&intf1));
    usbd_add_endpoint(&cdc_out_ep);
    usbd_add_endpoint(&cdc_in_ep);
    usbd_initialize();
}

volatile uint8_t dtr_enable = 0;

void usbd_cdc_acm_set_dtr(uint8_t intf, bool dtr)
{
    if (dtr) {
        dtr_enable = 1;
    } else {
        dtr_enable = 0;
    }
}



extern void USBH_IRQHandler(void);
extern void USBD_IRQHandler();
extern bool isUsbHost();



#if(defined CONFIG_CSI_NON_VECTOR && CONFIG_CSI_NON_VECTOR == 1U)
void OTG_IRQHandler(void)
#else
__attribute__ ((interrupt ("machine"))) void OTG_IRQHandler(void)
{
#if(defined CONFIG_RUN_BOOTLOADER && CONFIG_RUN_BOOTLOADER == 1U)
	
#if(!(defined CONFIG_CSI_NON_VECTOR && CONFIG_CSI_NON_VECTOR == 1U))
	CSI_VECTOR_IRQ_ENTER_SP_SWITCH();
#endif
	
	CSI_INTRPT_ENTER();
	
	if(isUsbHost())
	{
		USBH_IRQHandler();
	}
	else {
		USBD_IRQHandler();
	}


    CSI_INTRPT_EXIT();

#if(!(defined CONFIG_CSI_NON_VECTOR && CONFIG_CSI_NON_VECTOR == 1U))
	CSI_VECTOR_IRQ_EXIT_SP_SWITCH();
#endif
#endif
}
#endif


void usb_dc_low_level_init(uint8_t if_use_enable,GPIO_TypeDef* port,uint32_t pin)
{
	printf("usb_dc_low_level_init\n");
	
	#if defined (HARDWARE_VERSION_V1_1)
	uint32_t vbus_en_pin = GPIO_PIN_12;
#else
	uint32_t vbus_en_pin = GPIO_PIN_17;
#endif
#if(defined CONFIG_RUN_BOOTLOADER && CONFIG_RUN_BOOTLOADER == 1U)
    uint32_t insert_check_pin;
    GPIO_TypeDef* vbus_en_port;
    GPIO_TypeDef* insert_check_port;
#endif 
	//vbus_en must be set high level
	GPIO_InitTypeDef GPIO_InitStruct = {0};

//	__HAL_RCC_USB_CLK_DISABLE();
//    __HAL_RCC_USB_CLK_ENABLE();
	#if(defined CONFIG_RUN_BOOTLOADER && CONFIG_RUN_BOOTLOADER == 1U)
    if(if_use_enable)
    {
        vbus_en_pin = pin;
        vbus_en_port = port;

        GPIO_InitStruct.Pin = vbus_en_pin;
    	HAL_GPIO_Init(vbus_en_port, &GPIO_InitStruct);
    	HAL_GPIO_WritePin(vbus_en_port, vbus_en_pin, GPIO_PIN_SET);
    }
	#endif
	union _USB_CTRL tempreg;
	tempreg.reg_u32val = RCC->USB_CTRL.reg_u32val;
	tempreg.bit.usb_vbus_val = 0;
	tempreg.bit.usb_vbus_busses = 0;
	tempreg.bit.usb_vbus_lo = 0;
	tempreg.bit.usb_vbus_inter = 1;
	RCC->USB_CTRL.reg_u32val = tempreg.reg_u32val;
	
	vTaskDelay(10);
	
	tempreg.bit.usb_vbus_val = 1;
	tempreg.bit.usb_vbus_busses = 1;
	tempreg.bit.usb_vbus_lo = 1;
	tempreg.bit.usb_vbus_inter = 1;
	RCC->USB_CTRL.reg_u32val = tempreg.reg_u32val;

    __HAL_RCC_USB_CLK_ENABLE();
   // HAL_RCC_RSTN(RCC_USB_RSTN);

#if(defined CONFIG_CSI_NON_VECTOR && CONFIG_CSI_NON_VECTOR == 1U)
    csi_clic_register_irq(OTG_IRQn, CLIC_NON_VECTOR_INTERRUPT, CLIC_LEVEL_TRIGGER, 2, 3, OTG_IRQHandler);
#else
    csi_clic_register_irq(OTG_IRQn, CLIC_VECTOR_INTERRUPT, CLIC_LEVEL_TRIGGER, 2, 3, OTG_IRQHandler);
#endif
}
static bool bCached = false;
static bool bIsHost = false;

extern uint8_t getCid();	
bool isUsbHost()
{
	
#if(defined CONFIG_RUN_BOOTLOADER && CONFIG_RUN_BOOTLOADER == 1U)
		

	if (!bCached)
	{
	
		bIsHost = (getCid() == 0);
		bCached = true;
	}
#endif
	return bIsHost;


}


void cdc_acm_deinit(void )
{
	__HAL_RCC_USB_CLK_DISABLE();
	
	
	
	uint32_t usb_reset = 4u;

	HAL_RCC_RSTN(usb_reset);
	usbd_deinitialize();

    return ;
}


