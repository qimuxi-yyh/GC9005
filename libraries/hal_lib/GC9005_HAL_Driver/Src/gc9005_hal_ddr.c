/*
 * Copyright (c) 2022-2050, GraphichinaSX Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2022-10-21     mazy         V1.0.1
 */
#include <gc90xx_hal.h>

#ifdef HAL_DDR_MODULE_ENABLED

__DDR_INIT void DDR_DCMDR_Write(uint32_t value, uint32_t delay)
{
    MEMCTRL->DCMDR = value;
    delay_nops(delay);
}

__DDR_INIT int DDR_InitConfig(void)
{
    uint32_t i = 0;
    uint32_t cnt = 0;
    uint32_t regVal = 0;
    uint32_t ddrDelay[3] = {MEM_CTRL_MCFG2R_RD_DELAY_1, MEM_CTRL_MCFG2R_RD_DELAY_2, MEM_CTRL_MCFG2R_RD_DELAY_0};

    uint32_t m = RCC->DDR_PLL_CTRL & RCC_DDR_PLL_CTRL_PLL_M_Msk;
    uint32_t od = RCC->DDR_PLL_CTRL & RCC_DDR_PLL_CTRL_PLL_OD_Msk;
    uint32_t ddrClk = (RCC_HSE_FrequencyMHZ * m) >> (od+1);
    uint32_t rate = 20 * 150 / ddrClk - 2;

    MEMCTRL->UCR = MEM_CTRL_UCR_POWER_DOWN;  //power down
    MEMCTRL->CLR    = 6;
    MEMCTRL->TDQSSR = 1;
    MEMCTRL->TMRDR  = 3;
    MEMCTRL->TRASR  = 11;
    MEMCTRL->TRCR   = 15;
    MEMCTRL->TRCDR  = 14;
    MEMCTRL->TRFCR  = (rate << 5) | 20;
    MEMCTRL->TRPR   = 0x1D;
    MEMCTRL->TRRDR  = 4;
    MEMCTRL->TWRR   = 4;
    MEMCTRL->TWTRR  = 2;
    MEMCTRL->TXPR   = 1;
    MEMCTRL->TXSRR  = 220;
    MEMCTRL->TESRR  = 10;
    MEMCTRL->UCR = MEM_CTRL_UCR_POWER_UP;  //power up
    while((MEMCTRL->USR & MEM_CTRL_USR_INIT_STATUS_Msk) != MEM_CTRL_USR_INIT_DONE)  //wait init done
    {
        if(++cnt > 10*10000)  //3ms
        {
            HAL_RCC_SystemReset();  //software reset cpu
        }
    }

    delay_nops(12000); //least delay 210us, in 300MHZ of cpu0 clock delay 366us if i increase from 0 to 10000

    MEMCTRL->MCR = DDR_64M_CONF_PARA;

    delay_nops(200);  //latest delay 1us

    MEMCTRL->RPR = 400;
    regVal = (3 << MEM_CTRL_DCMDR_MEMCMD_Pos);  //NOP
    DDR_DCMDR_Write(regVal, 100);
    regVal = 0;                                 //prechargeall
    DDR_DCMDR_Write(regVal, 100);
    regVal = (2 << MEM_CTRL_DCMDR_MEMCMD_Pos) | MEM_CTRL_DCMDR_BANK_ADDR_1;  //enable dll
    DDR_DCMDR_Write(regVal, 100);
    regVal = (2 << MEM_CTRL_DCMDR_MEMCMD_Pos) | (0x133U << MEM_CTRL_DCMDR_0_13_ADDR_Pos);  //reset dll, burst length 8 words, sequential, cas latency 3
    DDR_DCMDR_Write(regVal, 1000);                                   //wait dll lock stable
    regVal = 0;                                 //prechargeall
    DDR_DCMDR_Write(regVal, 100);
    regVal = (1 << MEM_CTRL_DCMDR_MEMCMD_Pos);  //autorefresh
    DDR_DCMDR_Write(regVal, 100);
    regVal = (1 << MEM_CTRL_DCMDR_MEMCMD_Pos);  //autorefresh
    DDR_DCMDR_Write(regVal, 100);
    regVal = (2 << MEM_CTRL_DCMDR_MEMCMD_Pos) | (0x33U << MEM_CTRL_DCMDR_0_13_ADDR_Pos);  //burst length 8 words, sequential, cas latency 3
    DDR_DCMDR_Write(regVal, 100);
    regVal = (2 << MEM_CTRL_DCMDR_MEMCMD_Pos) | (0x33U << MEM_CTRL_DCMDR_0_13_ADDR_Pos);  //burst length 8 words, sequential, cas latency 3
    DDR_DCMDR_Write(regVal, 100);

    for(uint32_t delayParIdx=0; delayParIdx<3; delayParIdx++)
    {
        MEMCTRL->MCCMDR = MEM_CTRL_MCCMDR_MEMC_CMD_PAUSE;
        delay_nops(1000);  //delay 36us
        MEMCTRL->MCCMDR = MEM_CTRL_MCCMDR_MEMC_CMD_CONFIG;
        delay_nops(1000);  //delay 36us
        MEMCTRL->MCFG2R = ddrDelay[delayParIdx] | MEM_CTRL_MCFG2R_MEM_TYPE_DDR;
        delay_nops(1000);  //delay 36us
        MEMCTRL->MCCMDR = MEM_CTRL_MCCMDR_MEMC_CMD_GO;
        #if defined(CONFIG_RUN_BOOTLOADER) || defined(CONFIG_RUN_CPU1)
        //write data
       for(i=0; i<16; i++)
       {
           *((volatile uint64_t *)(0x20000000 + i*8)) = 0x5AA55AA5 + (uint64_t)(i + 16*delayParIdx);
       }
        #else
        //write data
        for(i=0; i<16; i++)
        {
            *((volatile uint64_t *)(0x20000000 + i*8)) = (uint64_t)(i + 16*delayParIdx);
        }
        #endif
        //verify
        uint8_t dataMatchFlag = 1;
        for(i=0; i<16; i++)
        {
            #if defined(CONFIG_RUN_BOOTLOADER) || defined(CONFIG_RUN_CPU1)
            uint64_t targetVal = 0x5AA55AA5 + (uint64_t)(i + 16*delayParIdx);
            #else
            uint64_t targetVal = (uint64_t)(i + 16*delayParIdx);
            #endif
            uint64_t readVal = *((volatile uint64_t *)(0x20000000 + i*8));
            if(targetVal != readVal)
            {
                if(delayParIdx != 2)
                {
                    dataMatchFlag = 0;
                    break;
                }
                else
                {
                    return -1;
                }
            }
        }

        //ddr delay calibrate pass
        if(dataMatchFlag == 1)
        {
            return 0;
        }
    }
}

__ILM_CODE_2 void DDR_Capicity_Reconfig(void)
{
    uint32_t value[4];

    *(volatile uint32_t *)0x20000000 = 0;
    *(volatile uint32_t *)(0x20000000 + 0x200) = 0;
    *(volatile uint32_t *)(0x20000000 + 0x400) = 0;
    *(volatile uint32_t *)(0x20000000 + 0x2000000) = 0;

    *(volatile uint32_t *)0x20000000 = 0x12345678;

    value[0] = *(volatile uint32_t *)0x20000000;
    value[1] = *(volatile uint32_t *)(0x20000000 + 0x200);
    value[2] = *(volatile uint32_t *)(0x20000000 + 0x400);
    value[3] = *(volatile uint32_t *)(0x20000000 + 0x2000000);

    uint32_t ddrMCRNewVal;
    if(value[0] != value[2])
    {
        ddrMCRNewVal = DDR_64M_CONF_PARA;
    }
    else
    {
        if(value[0] != value[3])
        {
            ddrMCRNewVal = DDR_32M_CONF_PARA;
        }
        else
        {
            ddrMCRNewVal = (value[0] != value[1]) ? DDR_16M_CONF_PARA : DDR_8M_CONF_PARA;
        }
    }

    MEMCTRL->MCCMDR = MEM_CTRL_MCCMDR_MEMC_CMD_PAUSE;
    delay_nops(1000);  //delay 36us
    MEMCTRL->MCCMDR = MEM_CTRL_MCCMDR_MEMC_CMD_CONFIG;
    delay_nops(1000);  //delay 36us
    MEMCTRL->MCR = ddrMCRNewVal;
    delay_nops(1000);  //delay 36us
    MEMCTRL->MCCMDR = MEM_CTRL_MCCMDR_MEMC_CMD_GO;
}

__ILM_CODE_2 DDR_Real_Cap DDR_Capicity_Get(void)
{
    DDR_Real_Cap ddrCap;

    switch(MEMCTRL->MCR)
    {
    case DDR_8M_CONF_PARA:
        ddrCap = DDR_CAP_8M;
        break;
    case DDR_16M_CONF_PARA:
        ddrCap = DDR_CAP_16M;
        break;
    case DDR_32M_CONF_PARA:
        ddrCap = DDR_CAP_32M;
        break;
    case DDR_64M_CONF_PARA:
        ddrCap = DDR_CAP_64M;
        break;
    default:
        ddrCap = DDR_CAP_8M;
        break;
    }

    return ddrCap;
}

void DDR_Size_Verify(void)
{
    uint32_t memctrl_mcr_register_val = 0;

#ifdef DDR_CAP_8M_MACRO
    memctrl_mcr_register_val = DDR_8M_CONF_PARA;
#elif DDR_CAP_16M_MACRO
    memctrl_mcr_register_val = DDR_16M_CONF_PARA;
#elif DDR_CAP_32M_MACRO
    memctrl_mcr_register_val = DDR_32M_CONF_PARA;
#elif DDR_CAP_64M_MACRO
    memctrl_mcr_register_val = DDR_64M_CONF_PARA;
#else
    #error please define DDR_CAP_MACRO
#endif

    assert_param(memctrl_mcr_register_val == MEMCTRL->MCR);
}

#endif
