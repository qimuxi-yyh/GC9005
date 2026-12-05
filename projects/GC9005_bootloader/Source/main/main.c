#include "main.h"
#include "ParsePara.h"
#include "display_reg.h"
#include "gc90x_display.h"
#include "DrawProgramBar.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "upgrade_c1.h"
#include "DiagMgr.h"
#include "cfg_c1.h"
#include "csi_hal_driver_flash.h"
#include "usb_config.h"
#include "usbh_core.h"
#include "lcd_init.h"
#include "drv_usbh.h"
#include "gc90x_ahmi.h"
#include <stdarg.h>
#include <stdio.h>
#if defined FLASH_DRIVER_SUB
/* Flash/BBM 相关初始化与测试已整体移至 APP/boot_flash_bbm.c (测试文件),
 * main() 仅通过 flash_bbm_boot_init 接口调用。 */
extern void flash_bbm_boot_init(void);
#endif
u16 gDisplayWidth = 800;
u16 gDisplayHeight = 480;
extern uint32_t SCREEN_WIDTH;
extern uint32_t SCREEN_HEIGHT;
extern void CPU1Init(void);


void HardwareInit(void)
{
    if(1 == CFG_Get_cfg_usb())
    {
        MonitorMSD_DPSta();
        usbh_initialize(USB_BUS_ID, SXW_USB_BASE);
    }

    /* Pre-Initialize LCD, if needed(like SPI LCD) */
    lcd_init();

    /* Default value.*/
//    uint32_t para[DisplayParaNumber] = {0,   //polarity
//                                        800, 480, 20, 10, 210, 22, 46, 23, 100, 3, 1, 0,  //diaplay
//                                        0,  //ResolutionType
//                                        1,  //crc
//                                        1, 5000, 0, 100, 50, 6000,  // BackLight
//                                        0, 4000, 300, 3000, 10,     //Buzzer
//                                        0, 0, 0, 0,         //TouchScreen
//                                        0,                  //System option
//                                        100, 100, 100,      //display contrast, brightness, saturation
//                                        1000                //ADC delay time
//                                        ,0,  //display output mode:RGB888
//                                        0,   //disable display channel1
//                                        0,
//                                        800, 480, 20, 10, 210, 22, 46, 23,  //diaplay
//                                        4    //Display prescaler
//                                        };

    /*1280x720触摸屏*/
    uint32_t para[DisplayParaNumber] = {0,   //polarity
                                                        1280, 720, 10, 5, 20, 5, 30, 62, 128, 3, 0, 0,  //diaplay
                                                        0,  //ResolutionType
                                                        1,  //crc
                                                        1, 5000, 0, 100, 50, 6000,  // BackLight
                                                        0, 4000, 300, 3000, 10,     //Buzzer
                                                        0, 0, 0, 0,         //TouchScreen
                                                        0,                  //System option
                                                        100, 100, 100,      //display contrast, brightness, saturation
                                                        1000                //ADC delay time
                                                        ,1,  //display output mode:RGB888
                                                        0,   //disable display channel1
                                                        0,
                                                        800, 480, 20, 10, 210, 22, 46, 23,  //diaplay
                                                        3    //Display prescaler
                                                        };

    DISPLAY_BinConfPar cfg;
    DISPLAY_BinConfPar ch1cfg;


    if(CFG_Get_sys_if_use_pro_bin())
    {   /* Get dislay parameter from product file. */
        UpgradeProductPara(BANK_WRITE_START_ADDR_PRODUCT_PARA, para);
        UpgradeProductPara(BANK_WRITE_START_ADDR_HWCONFIG, para);
    }

    if(CFG_Get_sys_if_use_display())
    {
        cfg.Hpixels = para[BINHPIXEL_VALUE];
        cfg.VLines = para[BINVLINES_VALUE];
        cfg.HSyncPW = para[BINHSYNCPW_VALUE];
        cfg.VSyncPW = para[BINVSYNCPW_VALUE];
        cfg.HFnPrch = para[BINHFNPRCH_VALUE];
        cfg.VFnPrch = para[BINVFNPRCH_VALUE];
        cfg.HBkPrch = para[BINHBKPRCH_VALUE];
        cfg.VBkPrch = para[BINVBKPRCH_VALUE];

        ch1cfg.Hpixels = para[BINCH2_HPIXEL_VALUE];
        ch1cfg.VLines = para[BINCH2_VLINES_VALUE];
        ch1cfg.HSyncPW = para[BINCH2_HSYNCPW_VALUE];
        ch1cfg.VSyncPW = para[BINCH2_VSYNCPW_VALUE];
        ch1cfg.HFnPrch = para[BINCH2_HFNPRCH_VALUE];
        ch1cfg.VFnPrch = para[BINCH2_VFNPRCH_VALUE];
        ch1cfg.HBkPrch = para[BINCH2_HBKPRCH_VALUE];
        ch1cfg.VBkPrch = para[BINCH2_VBKPRCH_VALUE];

        if(para[BINOUTPUT_MODE] == 2)
        {
            para[BINOUTPUT_MODE] = 1;
        }

        /* Initial Display & parameters by product.bin */
        InitDisplayByBin(
            para[BINPOLARITY],
            &cfg,
            para[BINOUTPUT_MODE],
            para[BINCH2_POLARITY],
            &ch1cfg,
            para[BINVCOMUTIPLY],
            para[BINCLKINDEVIDE],
            para[BINPLLOUTPUTDIVIDE],
            para[BINDISPLAY_DISPPRESCALER],
            FRAME_BASE_ADDR,
            FRAME_BASE_ADDR1);

        InitAHMI(para[BINDISPLAYROTATE]);
    }

#if defined(USE_AB_DRIVER)
    initABPart();
#endif
}

void SoftwareInit(void)
{
    UPG_Main_vInit();
}

static uint8_t buf_my_printf[512] = {0};
void my_printf(UART_TypeDef* UARTx, const char *fmt, ...)
{
    uint16_t i = 0;
    uint32_t n = 0;
    va_list args = {0};

    if((NULL == UARTx) || (NULL == fmt))
    {
        return;
    }

    va_start(args, fmt);
    n = vsnprintf(buf_my_printf, sizeof(buf_my_printf), fmt, args);

    if (n >= sizeof(buf_my_printf))
    {
        n = sizeof(buf_my_printf) - 1;
        buf_my_printf[n] = '\0';
    }
    va_end(args);

    for(i = 0; i < n; i++)
    {
        UART_SendData(UARTx, buf_my_printf[i]);
    }
}

int main(void)
{
    UPG_LOG("main\r\n");

#if defined FLASH_DRIVER_SUB
    /* BBM 入口 : 适配层注册 → flash 初始化
     → DRAM cache LUT 同步, 见 APP/boot_flash_bbm.c */
    flash_bbm_boot_init();
#else
    /* Call Flash initialization first, as some configuration need to be read from Flash */
    csi_hal_internal_flash_init();
#endif
    CPU1Init();
    /* CFG Initialization */
    CFG_vInit();

    /* Initial Hardware for System. */
    HardwareInit();

    /* Initial Software for System. */
    SoftwareInit();

    /* Start scheduler tasks for System. */
    vTaskStartScheduler();

    while (1)
    {
        vTaskDelay(10);
    }
}
