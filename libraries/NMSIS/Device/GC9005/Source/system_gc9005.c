/******************************************************************************
 * @file     system_gc9005.c
 * @brief    NMSIS Nuclei Core Device Peripheral Access Layer Source File for
 *           Nuclei Demo SoC which support Nuclei N/NX class cores
 * @version  V1.00
 * @date     22. Nov 2019
 ******************************************************************************/
#include <stdint.h>
#include <stdio.h>
#include <rtthread.h>
#include "core_feature_base.h"
#include <gc9005_sdk_hal.h>
#include <gc90xx_hal.h>
#if defined(CONFIG_RUN_BOOTLOADER)||defined(CONFIG_RUN_CPU1)
#include "gc9005_flash.h"
#include <gc9005_uart.h>
#endif
/**
 * \defgroup  NMSIS_Core_SystemConfig       System Device Configuration
 * \brief Functions for system and clock setup available in system_<device>.c.
 * \details
 * Nuclei provides a template file **system_Device.c** that must be adapted by
 * the silicon vendor to match their actual device. As a <b>minimum requirement</b>,
 * this file must provide:
 *  -  A device-specific system configuration function, \ref SystemInit.
 *  -  A global variable that contains the system frequency, \ref SystemCoreClock.
 *  -  A global eclic configuration initialization, \ref ECLIC_Init.
 *  -  Global c library \ref _init and \ref _fini functions called right before calling main function.
 *  -  Vendor customized interrupt, exception and nmi handling code, see \ref NMSIS_Core_IntExcNMI_Handling
 *
 * The file configures the device and, typically, initializes the oscillator (PLL) that is part
 * of the microcontroller device. This file might export other functions or variables that provide
 * a more flexible configuration of the microcontroller system.
 *
 * And this file also provided common interrupt, exception and NMI exception handling framework template,
 * Silicon vendor can customize these template code as they want.
 *
 * \note Please pay special attention to the static variable \c SystemCoreClock. This variable might be
 * used throughout the whole system initialization and runtime to calculate frequency/time related values.
 * Thus one must assure that the variable always reflects the actual system clock speed.
 *
 * \attention
 * Be aware that a value stored to \c SystemCoreClock during low level initialization (i.e. \c SystemInit()) might get
 * overwritten by C libray startup code and/or .bss section initialization.
 * Thus its highly recommended to call \ref SystemCoreClockUpdate at the beginning of the user \c main() routine.
 *
 * @{
 */

/*----------------------------------------------------------------------------
  System Core Clock Variable
 *----------------------------------------------------------------------------*/
/* ToDo: initialize SystemCoreClock with the system core clock frequency value
         achieved after system intitialization.
         This means system core clock frequency after call to SystemInit() */
/**
 * \brief      Variable to hold the system core clock value
 * \details
 * Holds the system core clock, which is the system clock frequency supplied to the SysTick
 * timer and the processor core clock. This variable can be used by debuggers to query the
 * frequency of the debug timer or to configure the trace clock speed.
 *
 * \attention
 * Compilers must be configured to avoid removing this variable in case the application
 * program is not using it. Debugging systems require the variable to be physically
 * present in memory so that it can be examined to configure the debugger.
 */
uint32_t GetSystemCoreClock(void)
{
    return HAL_RCC_GetAHBClock();
}
/*----------------------------------------------------------------------------
  Clock functions
 *----------------------------------------------------------------------------*/
#if defined(CONFIG_RUN_BOOTLOADER)||defined(CONFIG_RUN_CPU1)
__ILM_CODE_2 void InitPrintUart(void)
{
#if defined(CPU0_BOOTLOADER_NO_LOG)
    return ;
#endif

    UART_InitTypeDef UART_InitStruct;

#if defined(HARDWARE_V1_1)
    *(uint32_t *)0x40005008 = 0x01000000;   //PB2 - UART0_TX
    *(uint32_t *)0x4000500C = 0x01000000;   //PB3 - UART0_RX
#else
    *(uint32_t *)0x40203000 = 0x04000000;   //PA0 - UART0_TX
    *(uint32_t *)0x40203004 = 0x04000000;   //PA1 - UART0_RX
#endif

    UART_StructInit(&UART_InitStruct);

    UART_Init(SOC_DEBUG_UART, &UART_InitStruct);
}

#define __CPU1_CODE   __attribute__((used, section(".cpu1code")))
#define CPU1StartRollCodeSize   24
__CPU1_CODE uint32_t CPU1StartRollCode[CPU1StartRollCodeSize] = {
    0x30047073,
    0x7ca0e073,
    0x30736541,
    0x00017ca5,
    0x41000537,
    0x00014108,
    0x410005b7,
    0x418c0591,
    0x04058613,
    0x30561073,
    0xde7d4110,
    0x00450613,
    0x96024210,
    0xa001a001,
    0xa001a001,
    0xa001a001,
    0xa001a001,
    0xa001a001,
    0xa001a001,
    0xa001a001,
    0xa001a001,
    0xa001a001,
    0xa001a001,
    0xa001a001,
};

void CPU1Init(void)
{
    uint32_t i = 0;

    uint32_t cpu1DataStartAddr = DRAM_CACHE->BaseAddr - 0x200;
    uint32_t cpu1CodeStartAddr = DRAM_CACHE->BaseAddr - 0x100;
    *((volatile uint32_t *)SHAREDRAM_BASE) = cpu1DataStartAddr;
    *((volatile uint32_t *)(SHAREDRAM_BASE+4)) = cpu1CodeStartAddr;

    *((uint32_t *)cpu1DataStartAddr) = 0;

    for(i = 0; i < CPU1StartRollCodeSize; i++)
    {
        *(uint32_t *)(cpu1CodeStartAddr + 4 * i) = CPU1StartRollCode[i];
    }

    //Flush Dcache
#if (defined (__DCACHE_PRESENT) && (__DCACHE_PRESENT == 1U))
    __RV_CSR_WRITE(CCM_UCOMMAND, DCACHE_WB_ALL);
#endif

    *((volatile uint32_t *)(0x41001074)) = cpu1CodeStartAddr;  //cpu_reset_vector
    *((volatile uint32_t *)(0x410010C0)) |= (1 << 30);  //cpu1 release rstn
    *((volatile uint32_t *)(0x41001038)) = 0x01;        //cpu1 clk enable
}

__ILM_CODE_2 void LDO_Calibrate(void)
{
    //use adc1_in7 to calibrate
    volatile uint32_t *adc1 = (volatile uint32_t *)0x40101800;
    volatile uint32_t *adjLdo = (volatile uint32_t *)0x4020101C;
#if defined(USE_CORE_VOLTAGE_1_1)
    const uint32_t targetAdcVal = 341;  //341=(1024/3.3)*1.1
#else
    const uint32_t targetAdcVal = 372;  //372=(1024/3.3)*1.2
#endif

    *adc1 &= ~0x1;  //adc disable
    *(adc1 + 3) = 7;  //adc use channel 7
    *adc1 |= 0x1;  //adc enable

    for(uint32_t i=0; i<5; i++)
    {
        *(adc1 + 1) |= 0x01;  //start
        while(!(*(adc1 + 1) & 0x1));  //wait done
        uint32_t tmp = *(adc1 + 4) & 0x3FF;
        UNUSED(tmp);
    }

    //adjLdo值越大则采集的adc值越小
    uint32_t maxFactor = 16;
    uint32_t minFactor = 0;
    uint32_t midFactor = (maxFactor + minFactor) >> 1;
    do {
        *adjLdo = midFactor;
        delay_nops(1000);
        *(adc1 + 1) |= 0x01;  //start
        while(!(*(adc1 + 1) & 0x1));  //wait done
        uint32_t val = *(adc1 + 4) & 0x3FF;
        delay_nops(1000);
        *(adc1 + 1) |= 0x01;  //start
        while(!(*(adc1 + 1) & 0x1));  //wait done
        val = *(adc1 + 4) & 0x3FF;
        if(val < targetAdcVal)
        {
            maxFactor = midFactor;
            midFactor = (maxFactor + minFactor) >> 1;
        }
        else
        {
            minFactor = midFactor;
            midFactor = (maxFactor + minFactor) >> 1;
        }
    } while((midFactor - minFactor) > 1);

    uint32_t diff[3] = {0, 0, 0};
    uint32_t tmpFactor[3] = {minFactor , midFactor, maxFactor};
    uint32_t minDiff = 0xFFFFFFFF;
    uint32_t targetFactor = 0;
    for(uint32_t i=0; i<3; i++)
    {
        *adjLdo = tmpFactor[i];
        delay_nops(1000);
        *(adc1 + 1) |= 0x01;  //start
        while(!(*(adc1 + 1) & 0x1));  //wait done
        uint32_t val = *(adc1 + 4) & 0x3FF;
        delay_nops(1000);
        *(adc1 + 1) |= 0x01;  //start
        while(!(*(adc1 + 1) & 0x1));  //wait done
        val = *(adc1 + 4) & 0x3FF;
        diff[i] = (val > targetAdcVal) ? (val - targetAdcVal) : (targetAdcVal - val);
        if(diff[i] < minDiff)
        {
            minDiff = diff[i];
            targetFactor = tmpFactor[i];
        }
    }

    *adjLdo = targetFactor;
}

__INIT_STAGE1_O2 void SysCLK_QSPI_DDR_Init(void)
{
    uint32_t cnt = 0;

    //config the CPU0 and CPU1 clock prescaler
    uint32_t tmp = RCC->CPU0_CTRL & (~RCC_CPU0_CTRL_PRES);
#if defined(USE_CORE_VOLTAGE_1_1)
    tmp |= CPU0_CLK_DIV_4;  //cpu freq is 300M
#else
    tmp |= CPU0_CLK_DIV_3;  //cpu freq is 400M
#endif
    RCC->CPU0_CTRL = tmp;

    //config the 48M peripheral clock prescaler
    tmp = RCC->CLK48_CTRL & (~RCC_CLK48_CTRL_PRES);
    RCC->CLK48_CTRL = tmp | CLK48_PRESCALER_25;

    //config QSPI clock prescaler
    tmp = RCC->QSPI_CTRL & (~RCC_QSPI_CTRL_PRES);
    RCC->QSPI_CTRL = tmp | (RCC_QSPI_CLK_DIV6 << 1);

    //config H264 clock prescaler
    tmp = RCC->H264_CTRL & (~RCC_H264_CTRL_PRES);
    RCC->H264_CTRL = tmp | (RCC_H264_CLK_DIV8 << 1);

    //config CAN FD clock prescaler
//    tmp = RCC->FD_CAN0_CTRL & (~RCC_FD_CAN0_CTRL_PRES);
//    RCC->FD_CAN0_CTRL = tmp | (RCC_FD_CAN_CLK_DIV36 << 1);
//    tmp = RCC->FD_CAN1_CTRL & (~RCC_FD_CAN1_CTRL_PRES);
//    RCC->FD_CAN1_CTRL = tmp | (RCC_FD_CAN_CLK_DIV36 << 1);

    //config I2S clock prescaler
//    tmp = RCC->I2S_CTRL & (~RCC_I2S_CTRL_DIV0);
//    RCC->I2S_CTRL = tmp | RCC_I2S_CLK_DIV17;

    //config systime clock
    if((RCC->SYS_CTRL & RCC_SYS_CTRL_CLK_SEL) == 0)
    {
        RCC->SYS_CTRL &= ~RCC_SYS_CTRL_CLK_SEL;
        //clock frequency = f_in*m/n/2^od
        /*
         * 1MHz <= f_in/n <= 50MHz
         * 500MHz <= f_in*m/n <= 1500MHz
         * M>=2, N>=1
         */
        uint8_t pll_n  = 1;
        uint8_t pll_m  = 50;
        uint8_t pll_od = 0;

        //config the system clock pll
        RCC->SYS_PLL_CTRL |= RCC_SYS_PLL_CTRL_PLL_PDRST;
        RCC->SYS_PLL_CTRL &= ~(RCC_SYS_PLL_CTRL_PLL_M | RCC_SYS_PLL_CTRL_PLL_N | RCC_SYS_PLL_CTRL_PLL_OD | RCC_SYS_PLL_CTRL_PLL_BP);
        RCC->SYS_PLL_CTRL |= ((pll_n << RCC_SYS_PLL_CTRL_PLL_N_Pos) |
                              (pll_m << RCC_SYS_PLL_CTRL_PLL_M_Pos) |
                              (pll_od << RCC_SYS_PLL_CTRL_PLL_OD_Pos));
        delay_nops(1);  // at least 10ns
        RCC->SYS_PLL_CTRL &= ~RCC_SYS_PLL_CTRL_PLL_PDRST;

        delay_nops(5);

        RCC->SYS_CTRL |= RCC_SYS_CTRL_CLK_SEL;
    }

    delay_nops(100);  //wait system clock select valid

    //enable qspi
    RCC->QSPI_CTRL |= RCC_QSPI_CLK_EN;

    //config ddr clock and initialize
    if((RCC->DDR_PLL_CTRL & 0xFFFF) == 0)
    {
        HAL_RCC_DDRCLKConfig();
        if(DDR_InitConfig() < 0)
        {
            HAL_RCC_SystemReset();  //software reset cpu0
        }
    }

    while(!(RCC->SYS_PLL_CTRL & RCC_SYS_PLL_CTRL_PLL_LOCKOUT))
    {
        if(++cnt > 10*10000)  //3ms
        {
            HAL_RCC_SystemReset();  //software reset cpu
        }
    }

//    //test code
//    uint32_t inputIOBase = 0x40005000 + 25*4;  //PB25 input mode
//    *(volatile uint32_t *)inputIOBase = 0x00010000;
//    while((*(volatile uint32_t *)inputIOBase & 0x00000002) != 0)  //if high level, stop
//    {
//        __NOP();
//    }
}

__ILM_CODE_2 void DDR_BistTest(void)
{
    uint32_t cnt = 0;

    *((volatile uint32_t*)(0x50000008)) = 0x20000000;   //ddr bist test start addr
#if 1
    *((volatile uint32_t*)(0x5000000C)) = 512 - 1;      //length, 64K=128*512
#else
    DDR_Real_Cap ddrCap = DDR_Capicity_Get();
    switch(ddrCap)
    {
    case DDR_CAP_8M:
        *((volatile uint32_t*)(0x5000000C)) = 0x10000 - 1;  //length, 8M=128*0x10000
        break;
    case DDR_CAP_16M:
        *((volatile uint32_t*)(0x5000000C)) = 0x20000 - 1;  //length, 16M=128*0x20000
        break;
    case DDR_CAP_32M:
        *((volatile uint32_t*)(0x5000000C)) = 0x40000 - 1;  //length, 64K=128*512
        break;
    case DDR_CAP_64M:
        *((volatile uint32_t*)(0x5000000C)) = 0x80000 - 1;  //length, 64M=128*0x80000
        break;
    default:
        *((volatile uint32_t*)(0x5000000C)) = 0x10000 - 1;  //length, 8M=128*0x10000
        break;
    }
#endif
    *((volatile uint32_t*)(0x50000000)) |= (1 << 8);    //start ddr bist test
    while((*((volatile uint32_t*)(0x50000004)) & 0x01) == 1)    //wait done bit clear
    {
        if(++cnt > 10*10000)  //3ms
        {
            HAL_RCC_SystemReset();  //software reset cpu
        }
    }
    cnt = 0;
    while((*((volatile uint32_t*)(0x50000004)) & 0x01) == 0)    //wait done bit set, test end
    {
        if(++cnt > 1000*10000)  //350ms
        {
            HAL_RCC_SystemReset();  //software reset cpu
        }
    }
    if((*((volatile uint32_t*)(0x50000004)) & 0x02) == 0x02)     //status register err bit
    {
        UART_SendData(SOC_DEBUG_UART, '@');
        UART_SendData(SOC_DEBUG_UART, 'b');
        UART_SendData(SOC_DEBUG_UART, 'i');
        UART_SendData(SOC_DEBUG_UART, 's');
        UART_SendData(SOC_DEBUG_UART, 't');UART_SendData(SOC_DEBUG_UART, '\r'); UART_SendData(SOC_DEBUG_UART, '\n');
        printU32(*((volatile uint32_t*)(0x50000010))); UART_SendData(SOC_DEBUG_UART, '\r'); UART_SendData(SOC_DEBUG_UART, '\n');
        printU32(*((volatile uint32_t*)(0x50000014))); UART_SendData(SOC_DEBUG_UART, '\r'); UART_SendData(SOC_DEBUG_UART, '\n');
        printU32(*((volatile uint32_t*)(0x50000018))); UART_SendData(SOC_DEBUG_UART, '\r'); UART_SendData(SOC_DEBUG_UART, '\n');
        printU32(*((volatile uint32_t*)(0x5000001C))); UART_SendData(SOC_DEBUG_UART, '\r'); UART_SendData(SOC_DEBUG_UART, '\n');
        printU32(*((volatile uint32_t*)(0x50000020))); UART_SendData(SOC_DEBUG_UART, '\r'); UART_SendData(SOC_DEBUG_UART, '\n');
        *((volatile uint32_t*)(0x50000010)) = 0;
        *((volatile uint32_t*)(0x50000014)) = 0;
        *((volatile uint32_t*)(0x50000018)) = 0;
        *((volatile uint32_t*)(0x5000001C)) = 0;
        *((volatile uint32_t*)(0x50000020)) = 0;
        *((volatile uint32_t*)(0x50000000)) &= ~(1 << 8);  //start bit clear
        delay_nops(10000);
        HAL_RCC_SystemReset();  //software reset cpu
    }
    else
    {
        UART_SendData(SOC_DEBUG_UART, 'p');
        UART_SendData(SOC_DEBUG_UART, 'a');
        UART_SendData(SOC_DEBUG_UART, 's');
        UART_SendData(SOC_DEBUG_UART, 's');
        UART_SendData(SOC_DEBUG_UART, '\r');
        UART_SendData(SOC_DEBUG_UART, '\n');
        *((volatile uint32_t*)(0x50000010)) = 0;
        *((volatile uint32_t*)(0x50000014)) = 0;
        *((volatile uint32_t*)(0x50000018)) = 0;
        *((volatile uint32_t*)(0x5000001C)) = 0;
        *((volatile uint32_t*)(0x50000020)) = 0;
        *((volatile uint32_t*)(0x50000000)) &= ~(1 << 8);  //start bit clear
        //HAL_RCC_SystemReset();  //software reset cpu
    }
}

/**
 * \brief      Function to Initialize the system.
 * \details
 * Initializes the microcontroller system. Typically, this function configures the
 * oscillator (PLL) that is part of the microcontroller device. For systems
 * with a variable clock speed, it updates the variable \ref SystemCoreClock.
 * SystemInit is called from the file <b>startup<i>_device</i></b>.
 */
__ILM_CODE_2 void SystemInit(void)
{
    /* ToDo: add code to initialize the system
     * Warn: do not use global variables because this function is called before
     * reaching pre-main. RW section maybe overwritten afterwards.
     */
    extern char _dlm_start;
    extern char _dlm_end;
    *((volatile uint32_t *)0x41001090) = 1;  //stop selfboot
    *((volatile uint32_t *)0x4010A230) = 0xFF;  //set firewall timeout, cpu block timeout will trigger exception  0xFF*160us
    *((volatile uint32_t *)0x4010B230) = 0xFF;  //set firewall timeout, cpu block timeout will trigger exception

#if (defined CPU0_BOOTLOADER)
    LDO_Calibrate();

    //clear all shared memory ram data，but not trigger interrupt
    for(uint32_t i=0U; i<((SHAREDRAM_SIZE-16)/4); i++)
    {
        *((volatile uint32_t *)SHAREDRAM_BASE + i) = 0;
    }
    //clear all nocache data in dlm space
    volatile uint32_t *dlmStartAddr = ((uint32_t*)&_dlm_start);
    volatile uint32_t *dlmEndAddr = ((uint32_t*)&_dlm_end);
    volatile uint32_t *pt = dlmStartAddr;
    while(pt < dlmEndAddr)
    {
        *pt++ = 0;
    }
#if defined(USE_B100IS_CHIP)
    //set gpiod driver strength
    *(volatile uint32_t *)0x40108B94 = 0x11;
    *(volatile uint32_t *)0x40108F94 = 0x11;
#endif

    InitPrintUart();

    UART_SendData(SOC_DEBUG_UART, '\r');
    UART_SendData(SOC_DEBUG_UART, '\n');
    UART_SendData(SOC_DEBUG_UART, 'b');
    UART_SendData(SOC_DEBUG_UART, 'o');
    UART_SendData(SOC_DEBUG_UART, 'o');
    UART_SendData(SOC_DEBUG_UART, 't');
    UART_SendData(SOC_DEBUG_UART, '\r');
    UART_SendData(SOC_DEBUG_UART, '\n');

    DDR_Capicity_Reconfig();
    DDR_BistTest();

    //Enable canfd_clk clk_32k sd_clk usb_clk12 and set canfd_rstn sd_rstn to 1 in boot code
    //There is a very small probability of CPU freezing when reset canfd while operating it
    uint32_t tmp = 0;
    tmp = RCC->FD_CAN0_CTRL | 0x01;
    RCC->FD_CAN0_CTRL = tmp;
    tmp = RCC->FD_CAN1_CTRL | 0x01;
    RCC->FD_CAN1_CTRL = tmp;
    tmp = RCC->SD_CTRL | 0x01;
    RCC->SD_CTRL = tmp;
    tmp = RCC->USB_CTRL | 0x10000;
    RCC->USB_CTRL = tmp;
    tmp = RCC->RSTN_CTRL | 0x4C;
    RCC->RSTN_CTRL = tmp;

#else
    //get clock value
    extern void HAL_RCC_GetCPU0CLK(void);
    HAL_RCC_GetCPU0CLK();
#endif
}
#else
/**
 * \brief      Function to Initialize the system.
 * \details
 * Initializes the microcontroller system. Typically, this function configures the
 * oscillator (PLL) that is part of the microcontroller device. For systems
 * with a variable clock speed, it updates the variable \ref SystemCoreClock.
 * SystemInit is called from the file <b>startup<i>_device</i></b>.
 */
void SystemInit(void)
{
    /* ToDo: add code to initialize the system
     * Warn: do not use global variables because this function is called before
     * reaching pre-main. RW section maybe overwritten afterwards.
     */

}
#endif

/**
 * \defgroup  NMSIS_Core_IntExcNMI_Handling   Interrupt and Exception and NMI Handling
 * \brief Functions for interrupt, exception and nmi handle available in system_<device>.c.
 * \details
 * Nuclei provide a template for interrupt, exception and NMI handling. Silicon Vendor could adapat according
 * to their requirement. Silicon vendor could implement interface for different exception code and
 * replace current implementation.
 *
 * @{
 */
/** \brief Max exception handler number, don't include the NMI(0xFFF) one */
#define MAX_SYSTEM_EXCEPTION_NUM        12
/**
 * \brief      Store the exception handlers for each exception ID
 * \note
 * - This SystemExceptionHandlers are used to store all the handlers for all
 * the exception codes Nuclei N/NX core provided.
 * - Exception code 0 - 11, totally 12 exceptions are mapped to SystemExceptionHandlers[0:11]
 * - Exception for NMI is also re-routed to exception handling(exception code 0xFFF) in startup code configuration, the handler itself is mapped to SystemExceptionHandlers[MAX_SYSTEM_EXCEPTION_NUM]
 */
static unsigned long SystemExceptionHandlers[MAX_SYSTEM_EXCEPTION_NUM + 1];

/**
 * \brief      Exception Handler Function Typedef
 * \note
 * This typedef is only used internal in this system_<Device>.c file.
 * It is used to do type conversion for registered exception handler before calling it.
 */
typedef void (*EXC_HANDLER)(unsigned long mcause, unsigned long sp);
#if !defined(CONFIG_RUN_BOOTLOADER)&&!defined(CONFIG_RUN_CPU1)
#ifdef RT_USING_FINSH
extern long list_thread(void);
#endif
#endif
/**
 * \brief      System Default Exception Handler
 * \details
 * This function provided a default exception and NMI handling code for all exception ids.
 * By default, It will just print some information for debug, Vendor can customize it according to its requirements.
 */
static void system_default_exception_handler(unsigned long mcause, unsigned long sp)
{
    #if defined(CONFIG_RUN_BOOTLOADER)||defined(CONFIG_RUN_CPU1)
    /* TODO: Uncomment this if you have implement printf function */
       PRINTF("\nSP    \t: 0x%08lx\n", sp);

       //mtvec save the address that cpu next step jump to
       PRINTF("mtvec  \t: 0x%08lx\n", __RV_CSR_READ(CSR_MTVEC));
       //mepc indicate trigger exception instruct
       //riscv privileged P36 3.1.15 Machine Exception Program Counter
       PRINTF("mepc   \t: 0x%08lx\n", __RV_CSR_READ(CSR_MEPC));
       //mie indicate the interrupt that cpu can process and must ignore
       PRINTF("mie    \t: 0x%08lx\n", __RV_CSR_READ(CSR_MIE));
       //mip indicate the interrupt that current process
       PRINTF("mip    \t: 0x%08lx\n", __RV_CSR_READ(CSR_MIP));
       //mtval riscv privileged P38 3.1.17 Machine Trap Value
       PRINTF("mtval  \t: 0x%08lx\n", __RV_CSR_READ(CSR_MTVAL));
       //mscratch save word size data
       PRINTF("mscratch\t: 0x%08lx\n", __RV_CSR_READ(CSR_MSCRATCH));
       //mstatus save global interrupt enable and other status
       PRINTF("mstatus \t: 0x%08lx\n", __RV_CSR_READ(CSR_MSTATUS));
       //mcause indicate the exception info
       //riscv privileged P36 3.1.16 Machine Cause Register
       PRINTF("mcause \t: 0x%08lx\n", mcause);
       PRINTF("mdcause \t: 0x%08lx\n", __RV_CSR_READ(CSR_MDCAUSE));
       if((unsigned int)mcause & 0x80000000)
       {//interrupt index
           PRINTF("Interrupt: [0x%x]\n\n", (unsigned int)mcause & 0x00000FFF);
       }
       else
       {//exception index
           PRINTF("Exception\t: [0x%x]\n\n", (unsigned int)mcause & 0x00000FFF);
       }
       while (1);
    #else
            PRINTF("\n");

            /* TODO: Uncomment this if you have implement printf function */
            PRINTF("SP          : 0x%08lx\n", sp);

            PRINTF("x1(ra)      : 0x%08lx\n", *(unsigned int*)(sp+0x00));
            PRINTF("x4(tp)      : 0x%08lx\n", *(unsigned int*)(sp+0x04));
            PRINTF("x5(t0)      : 0x%08lx\n", *(unsigned int*)(sp+0x08));
            PRINTF("x6(t1)      : 0x%08lx\n", *(unsigned int*)(sp+0x0C));
            PRINTF("x7(t2)      : 0x%08lx\n", *(unsigned int*)(sp+0x10));
            PRINTF("x10(a0)     : 0x%08lx\n", *(unsigned int*)(sp+0x14));
            PRINTF("x11(a1)     : 0x%08lx\n", *(unsigned int*)(sp+0x18));
            PRINTF("x12(a2)     : 0x%08lx\n", *(unsigned int*)(sp+0x1C));
            PRINTF("x13(a3)     : 0x%08lx\n", *(unsigned int*)(sp+0x20));
            PRINTF("x14(a4)     : 0x%08lx\n", *(unsigned int*)(sp+0x24));
            PRINTF("x15(a5)     : 0x%08lx\n", *(unsigned int*)(sp+0x28));
            PRINTF("PUSHMCAUSE  : 0x%08lx\n", *(unsigned int*)(sp+0x2C));
            PRINTF("PUSHMEPC    : 0x%08lx\n", *(unsigned int*)(sp+0x30));
            PRINTF("PUSHMSUBM   : 0x%08lx\n", *(unsigned int*)(sp+0x34));

        #ifndef __riscv_32e
            PRINTF("x16(a6)     : 0x%08lx\n", *(unsigned int*)(sp+0x38));
            PRINTF("x17(a7)     : 0x%08lx\n", *(unsigned int*)(sp+0x3C));
            PRINTF("x28(t3)     : 0x%08lx\n", *(unsigned int*)(sp+0x40));
            PRINTF("x29(t4)     : 0x%08lx\n", *(unsigned int*)(sp+0x44));
            PRINTF("x30(t5)     : 0x%08lx\n", *(unsigned int*)(sp+0x48));
            PRINTF("x31(t6)     : 0x%08lx\n", *(unsigned int*)(sp+0x4C));
            //PRINTF("x8(s0/fp)   : 0x%08lx\n", *(unsigned int*)(sp+0x50));
        #else
            //PRINTF("x8(s0/fp)   : 0x%08lx\n", *(unsigned int*)(sp+0x38));
        #endif
            //mtvec save the address that cpu next step jump to
            PRINTF("mtvec       : 0x%08lx\n", __RV_CSR_READ(CSR_MTVEC));
            //mepc indicate trigger exception instruct
            //riscv privileged P36 3.1.15 Machine Exception Program Counter
            PRINTF("mepc        : 0x%08lx\n", __RV_CSR_READ(CSR_MEPC));
            //mie indicate the interrupt that cpu can process and must ignore
            PRINTF("mie         : 0x%08lx\n", __RV_CSR_READ(CSR_MIE));
            //mip indicate the interrupt that current process
            PRINTF("mip         : 0x%08lx\n", __RV_CSR_READ(CSR_MIP));
            //mtval riscv privileged P38 3.1.17 Machine Trap Value
            PRINTF("mtval       : 0x%08lx\n", __RV_CSR_READ(CSR_MTVAL));
            //mscratch save word size data
            PRINTF("mscratch    : 0x%08lx\n", __RV_CSR_READ(CSR_MSCRATCH));
            //mstatus save global interrupt enable and other status
            PRINTF("mstatus     : 0x%08lx\n", __RV_CSR_READ(CSR_MSTATUS));
            //mcause indicate the exception info
            //riscv privileged P36 3.1.16 Machine Cause Register
            PRINTF("mcause      : 0x%08lx\n", mcause);
            PRINTF("mdcause     : 0x%08lx\n", __RV_CSR_READ(CSR_MDCAUSE));
            if((unsigned int)mcause & 0x80000000)
            {//interrupt index
                PRINTF("Interrupt   : [0x%x]\n\n", (unsigned int)mcause & 0x00000FFF);
            }
            else
            {//exception index
                PRINTF("Exception   : [0x%x]\n\n", (unsigned int)mcause & 0x00000FFF);
            }
        #ifdef RT_USING_FINSH
            list_thread();
        #endif
        #if(defined EXCE_RESET_CPU_CORE_EN && EXCE_RESET_CPU_CORE_EN == 1U)
            HAL_RCC_SystemReset();
        #endif
        while (1);
    #endif
}

/**
 * \brief      Initialize all the default core exception handlers
 * \details
 * The core exception handler for each exception id will be initialized to \ref system_default_exception_handler.
 * \note
 * Called in \ref _init function, used to initialize default exception handlers for all exception IDs
 */
static void Exception_Init(void)
{
    for (int i = 0; i < MAX_SYSTEM_EXCEPTION_NUM + 1; i++) {
        SystemExceptionHandlers[i] = (unsigned long)system_default_exception_handler;
    }
}

/**
 * \brief       Register an exception handler for exception code EXCn
 * \details
 * * For EXCn < \ref MAX_SYSTEM_EXCEPTION_NUM, it will be registered into SystemExceptionHandlers[EXCn-1].
 * * For EXCn == NMI_EXCn, it will be registered into SystemExceptionHandlers[MAX_SYSTEM_EXCEPTION_NUM].
 * \param   EXCn    See \ref EXCn_Type
 * \param   exc_handler     The exception handler for this exception code EXCn
 */
void Exception_Register_EXC(uint32_t EXCn, unsigned long exc_handler)
{
    if ((EXCn < MAX_SYSTEM_EXCEPTION_NUM) && (EXCn >= 0)) {
        SystemExceptionHandlers[EXCn] = exc_handler;
    } else if (EXCn == NMI_EXCn) {
        SystemExceptionHandlers[MAX_SYSTEM_EXCEPTION_NUM] = exc_handler;
    }
}

/**
 * \brief       Get current exception handler for exception code EXCn
 * \details
 * * For EXCn < \ref MAX_SYSTEM_EXCEPTION_NUM, it will return SystemExceptionHandlers[EXCn-1].
 * * For EXCn == NMI_EXCn, it will return SystemExceptionHandlers[MAX_SYSTEM_EXCEPTION_NUM].
 * \param   EXCn    See \ref EXCn_Type
 * \return  Current exception handler for exception code EXCn, if not found, return 0.
 */
unsigned long Exception_Get_EXC(uint32_t EXCn)
{
    if ((EXCn < MAX_SYSTEM_EXCEPTION_NUM) && (EXCn >= 0)) {
        return SystemExceptionHandlers[EXCn];
    } else if (EXCn == NMI_EXCn) {
        return SystemExceptionHandlers[MAX_SYSTEM_EXCEPTION_NUM];
    } else {
        return 0;
    }
}

/**
 * \brief      Common NMI and Exception handler entry
 * \details
 * This function provided a command entry for NMI and exception. Silicon Vendor could modify
 * this template implementation according to requirement.
 * \remarks
 * - RISCV provided common entry for all types of exception. This is proposed code template
 *   for exception entry function, Silicon Vendor could modify the implementation.
 * - For the core_exception_handler template, we provided exception register function \ref Exception_Register_EXC
 *   which can help developer to register your exception handler for specific exception number.
 */
uint32_t core_exception_handler(unsigned long mcause, unsigned long sp)
{
    uint32_t EXCn = (uint32_t)(mcause & 0X00000fff);
    EXC_HANDLER exc_handler;
    #if defined(CONFIG_RUN_BOOTLOADER)||defined(CONFIG_RUN_CPU1)
    HAL_RCC_SystemReset();
    #endif
    if ((EXCn < MAX_SYSTEM_EXCEPTION_NUM) && (EXCn >= 0)) {
        exc_handler = (EXC_HANDLER)SystemExceptionHandlers[EXCn];
    } else if (EXCn == NMI_EXCn) {
        exc_handler = (EXC_HANDLER)SystemExceptionHandlers[MAX_SYSTEM_EXCEPTION_NUM];
    } else {
        exc_handler = (EXC_HANDLER)system_default_exception_handler;
    }
    if (exc_handler != NULL) {
        exc_handler(mcause, sp);
    }
    return 0;
}
/** @} */ /* End of Doxygen Group NMSIS_Core_ExceptionAndNMI */

/** Banner Print for Nuclei SDK */
void SystemBannerPrint(void)
{
#if defined(NUCLEI_BANNER) && (NUCLEI_BANNER == 1)
#ifndef DOWNLOAD_MODE
#error DOWNLOAD_MODE is not defined via build system, please check!
#endif
    const char* download_modes[] = {"FLASHXIP", "FLASH", "ILM", "DDR"};
    printf("GC9005\r\n");
//    printf("Download Mode: %s\r\n", download_modes[DOWNLOAD_MODE]);
//    printf("CPU Frequency %lu Hz\r\n", SystemCoreClock);
#endif
}

/**
 * \brief initialize eclic config
 * \details
 * ECLIC needs be initialized after boot up,
 * Vendor could also change the initialization
 * configuration.
 */
void ECLIC_Init(void)
{
    /* Global Configuration about MTH and NLBits.
     * TODO: Please adapt it according to your system requirement.
     * This function is called in _init function */
    ECLIC_SetMth(0);
    ECLIC_SetCfgNlbits(__ECLIC_INTCTLBITS);
}

/**
 * \brief  Initialize a specific IRQ and register the handler
 * \details
 * This function set vector mode, trigger mode and polarity, interrupt level and priority,
 * assign handler for specific IRQn.
 * \param [in]  IRQn        NMI interrupt handler address
 * \param [in]  shv         \ref ECLIC_NON_VECTOR_INTERRUPT means non-vector mode, and \ref ECLIC_VECTOR_INTERRUPT is vector mode
 * \param [in]  trig_mode   see \ref ECLIC_TRIGGER_Type
 * \param [in]  lvl         interupt level
 * \param [in]  priority    interrupt priority
 * \param [in]  handler     interrupt handler, if NULL, handler will not be installed
 * \return       -1 means invalid input parameter. 0 means successful.
 * \remarks
 * - This function use to configure specific eclic interrupt and register its interrupt handler and enable its interrupt.
 * - If the vector table is placed in read-only section(FLASHXIP mode), handler could not be installed
 */
int32_t ECLIC_Register_IRQ(IRQn_Type IRQn, uint8_t shv, ECLIC_TRIGGER_Type trig_mode, uint8_t lvl, uint8_t priority, void* handler)
{
    if ((IRQn > SOC_INT_MAX) || (shv > ECLIC_VECTOR_INTERRUPT) \
        || (trig_mode > ECLIC_NEGTIVE_EDGE_TRIGGER)) {
        return -1;
    }

    /* set interrupt vector mode */
    ECLIC_SetShvIRQ(IRQn, shv);
    /* set interrupt trigger mode and polarity */
    ECLIC_SetTrigIRQ(IRQn, trig_mode);
    /* set interrupt level */
    ECLIC_SetLevelIRQ(IRQn, lvl);
    /* set interrupt priority */
    ECLIC_SetPriorityIRQ(IRQn, priority);
    if (handler != NULL) {
        /* set interrupt handler entry to vector table */
        ECLIC_SetVector(IRQn, (rv_csr_t)handler);
    }
    /* enable interrupt */
    ECLIC_EnableIRQ(IRQn);

#if defined(__DCACHE_PRESENT) && (__DCACHE_PRESENT == 1)
    if(NULL != handler)
    {
        __RV_CSR_WRITE(CCM_UCOMMAND, DCACHE_WB_ALL);  //Flush Dcache
    }
#endif

    return 0;
}
/** @} */ /* End of Doxygen Group NMSIS_Core_ExceptionAndNMI */

/**
 * \brief early init function before main
 * \details
 * This function is executed right before main function.
 * For RISC-V gnu toolchain, _init function might not be called
 * by __libc_init_array function, so we defined a new function
 * to do initialization
 */
__ILM_CODE_2 void _cache_init(void)
{
#if defined(__ICACHE_PRESENT) && (__ICACHE_PRESENT == 1)
    EnableICache();
#endif

#if defined(__DCACHE_PRESENT) && (__DCACHE_PRESENT == 1)
    EnableDCache();
    __RV_CSR_WRITE(CCM_UCOMMAND, DCACHE_WB_ALL);  //Flush Dcache
#endif
}

static void System_PMP_NULLGuard_Init(void)
{
    if (__PMP_PRESENT != 1) {
        return;
    }
    pmp_config cfg;

    cfg.protection = PMP_L;            /* L=1; R=W=X=0 */
    cfg.order      = 2;                /* order=2 (Actually hardware constraint, at least 10*11=2K protected) */
    cfg.base_addr  = 0x00000000UL;
    __set_PMPENTRYx(0, &cfg);
}


void _excep_eclic_init(void)
{
    ccm_FlushDCache();
#if !defined(CONFIG_RUN_BOOTLOADER)
    System_PMP_NULLGuard_Init();
#endif
    /* Initialize exception default handlers */
    Exception_Init();
    /* ECLIC initialization, mainly MTH and NLBIT */
    ECLIC_Init();
}

__attribute__((weak)) void my_func_test_finish() 
{

}  

/**
 * \brief finish function after main
 * \param [in]  status     status code return from main
 * \details
 * This function is executed right after main function.
 * For RISC-V gnu toolchain, _fini function might not be called
 * by __libc_fini_array function, so we defined a new function
 * to do initialization
 */
void _postmain_fini(int status)
{
    my_func_test_finish();
    /* TODO: Add your own finishing code here, called after main */
#ifdef SIMULATION_XLSPIKE
    extern void xlspike_exit(int status);
    xlspike_exit(status);
#endif
}

/**
 * \brief _init function called in __libc_init_array()
 * \details
 * This `__libc_init_array()` function is called during startup code,
 * user need to implement this function, otherwise when link it will
 * error init.c:(.text.__libc_init_array+0x26): undefined reference to `_init'
 * \note
 * Please use \ref _premain_init function now
 */
void _init(void)
{
    /* Don't put any code here, please use _premain_init now */
}

/**
 * \brief _fini function called in __libc_fini_array()
 * \details
 * This `__libc_fini_array()` function is called when exit main.
 * user need to implement this function, otherwise when link it will
 * error fini.c:(.text.__libc_fini_array+0x28): undefined reference to `_fini'
 * \note
 * Please use \ref _postmain_fini function now
 */
void _fini(void)
{
    /* Don't put any code here, please use _postmain_fini now */
}

/** @} */ /* End of Doxygen Group NMSIS_Core_SystemAndClock */
