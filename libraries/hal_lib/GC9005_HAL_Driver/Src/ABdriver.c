/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-05-19     Administrator       the first version
 */
#include "ABdriver.h"
#include "csi_hal_driver_flash.h"

#ifdef CPU0_BOOTLOADER
#include "upgrade_ce.h"
#include "upgrade_ci.h"
#endif
volatile uint32_t Cpu0StartAddr;
volatile uint32_t Cpu1StartAddr;
volatile uint32_t TextureStartAddr;
volatile uint32_t TextureOffsetAddr;

uint32_t setFlagValue(uint32_t flagAddr,uint32_t flag)
{
    if(flagAddr > 0xA0000000)
    {
#ifdef CONFIG_RUN_CPU1
    while(csi_hal_internal_flash_take_sem_for_driver() != 1);
#endif
    csi_hal_internal_flash_ClearWriteProtect();
    csi_hal_interal_flash_sector_erase(flagAddr);
    csi_hal_internal_flash_write(flagAddr, 4, (uint8_t*)&(flag));
    csi_hal_internal_flash_SetWriteProtect();
#ifdef CONFIG_RUN_CPU1
    csi_hal_internal_flash_give_sem_for_driver();
#endif
    }
    else
    {
        *(uint32_t*)(flagAddr) =  flag;
    }

    return flag;
}

uint32_t getFlagValue(uint32_t flagAddr)
{
    uint32_t flag;

    if(flagAddr > 0xA0000000)
        csi_hal_internal_flash_read(flagAddr, 4, (uint8_t*)&(flag));
    else
        flag = *(uint32_t*)(flagAddr);

    return flag;
}

void initABPart(void)
{
#ifdef CPU0_BOOTLOADER
    uint32_t Cpu0LastNormalAddrFlag = getFlagValue(Cpu0LastNormalFlagAddr);
    uint32_t Cpu1LastNormalAddrFlag = getFlagValue(Cpu1LastNormalFlagAddr);
    uint32_t AcfLastNormalAddrFlag = getFlagValue(AcfLastNormalFlagAddr);

    UPG_LOG("Cpu0LastNormalAddrFlag = %d \r\n", Cpu0LastNormalAddrFlag);
    UPG_LOG("Cpu1LastNormalAddrFlag = %d \r\n", Cpu1LastNormalAddrFlag);
    UPG_LOG("AcfLastNormalAddrFlag  = %d \r\n", AcfLastNormalAddrFlag);

    uint32_t RollBackNumCpu0 = getFlagValue(RollBackNumCpu0FlagAddr);
    if(0xFFFFFFFF == RollBackNumCpu0) RollBackNumCpu0 = 0;
    uint32_t RollBackNumCpu1 = getFlagValue(RollBackNumCpu1FlagAddr);
    if(0xFFFFFFFF == RollBackNumCpu1) RollBackNumCpu1 = 0;
    uint32_t RollBackNumAcf  = getFlagValue(RollBackNumAcfFlagAddr);
    if(0xFFFFFFFF == RollBackNumAcf) RollBackNumAcf = 0;

    uint32_t Cpu0RunAddrFlag = getFlagValue(Cpu0RunAddrFlagAddr);
    uint32_t Cpu1RunAddrFlag = getFlagValue(Cpu1RunAddrFlagAddr);
    uint32_t AcfRunAddrFlag  = getFlagValue(AcfRunAddrFlagAddr);

    UPG_LOG("Cpu0RunAddrFlag = %d \r\n", Cpu0RunAddrFlag);
    UPG_LOG("Cpu1RunAddrFlag = %d \r\n", Cpu1RunAddrFlag);
    UPG_LOG("AcfRunAddrFlag  = %d \r\n", AcfRunAddrFlag);

    uint32_t UpdateCpu0Flag = getFlagValue(UpdateCpu0FlagAddr);
    uint32_t UpdateCpu1Flag = getFlagValue(UpdateCpu1FlagAddr);
    uint32_t UpdateAcfFlag  = getFlagValue(UpdateAcfFlagAddr);
    UPG_LOG("UpdateCpu0Flag = %d \r\n", UpdateCpu0Flag);
    UPG_LOG("UpdateCpu1Flag = %d \r\n", UpdateCpu1Flag);
    UPG_LOG("UpdateAcfFlag  = %d \r\n", UpdateAcfFlag);

    if((Cpu0RunAddrFlag == APart) || (Cpu0RunAddrFlag == BPart))
    {
        //从运行分区启动
        Cpu0StartAddr = (Cpu0RunAddrFlag == BPart) ? CPU0_START_ADDRESS_B : CPU0_START_ADDRESS_A;
        UPG_LOG("Cpu0StartAddr = 0x%x \r\n", Cpu0StartAddr);
        //增加回滚次数

        //没有回滚分区时，计数不增加
        if(Cpu0LastNormalAddrFlag == APart || Cpu0LastNormalAddrFlag== BPart)
        {
            setFlagValue(RollBackNumCpu0FlagAddr, ++RollBackNumCpu0);
        }
        else {
            RollBackNumCpu0 = 0;
            setFlagValue(RollBackNumCpu0FlagAddr, 0);
        }

        UPG_LOG("RollBackNumCpu0 = %d \r\n", RollBackNumCpu0);

        //判断是否需要回滚
        if(RollBackNumCpu0 >= 3)
        {
            if(UpdateCpu0Flag == 1)
            {
                setFlagValue(Cpu0RunAddrFlagAddr, Cpu0LastNormalAddrFlag);
                setFlagValue(UpdateCpu0FlagAddr, 0);
                setFlagValue(RollBackNumCpu0FlagAddr, 0);
                Cpu0RunAddrFlag =  Cpu0LastNormalAddrFlag;
            }
        }

        Cpu0StartAddr = (Cpu0RunAddrFlag == BPart) ? CPU0_START_ADDRESS_B : CPU0_START_ADDRESS_A;
        UPG_LOG("Cpu0StartAddr = 0x%x \r\n", Cpu0StartAddr);
    }
    else {
        Cpu0RunAddrFlag = APart;
       // setFlagValue(Cpu0RunAddrFlagAddr, Cpu0RunAddrFlag);
        Cpu0StartAddr = CPU0_START_ADDRESS_A;

        /* 标志位未初始化时，检查A区是否有代码，有则把回滚区默认设为A区 */
        if (Cpu0LastNormalAddrFlag != APart && Cpu0LastNormalAddrFlag != BPart) {
            char versionCheck[8] = {0};
            csi_hal_internal_flash_read(CPU0_START_ADDRESS_A + CPU0_VERSION_OFFSET, 4, (uint8_t*)&versionCheck);
            if((versionCheck[0] == '1') && (versionCheck[1] == '.') && (versionCheck[2] == '1') && (versionCheck[3] == '0')) {
                setFlagValue(Cpu0LastNormalFlagAddr, APart);
                setFlagValue(Cpu0RunAddrFlagAddr, APart);
                Cpu0LastNormalAddrFlag = APart;
                UPG_LOG("Cpu0LastNormal set to APart (A has code)\r\n");
            }
        }
    }

    if((Cpu1RunAddrFlag == APart) || (Cpu1RunAddrFlag == BPart))
    {
        //从运行分区启动
        Cpu1StartAddr = (Cpu1RunAddrFlag == BPart) ? CPU1_START_ADDRESS_B : CPU1_START_ADDRESS_A;
        UPG_LOG("Cpu1StartAddr = 0x%x \r\n", Cpu1StartAddr);

        //增加回滚次数
        //setFlagValue(RollBackNumCpu1FlagAddr, ++RollBackNumCpu1);
        if(Cpu1LastNormalAddrFlag == APart || Cpu1LastNormalAddrFlag== BPart)
        {
            setFlagValue(RollBackNumCpu1FlagAddr, ++RollBackNumCpu1);
        }
        else {
            RollBackNumCpu1 = 0;
            setFlagValue(RollBackNumCpu1FlagAddr, 0);
        }
        UPG_LOG("RollBackNumCpu1 = %d \r\n", RollBackNumCpu1);

        if(RollBackNumCpu1 >= 3)
        {
            if(UpdateCpu1Flag == 1)
            {
                setFlagValue(Cpu1RunAddrFlagAddr, Cpu1LastNormalAddrFlag);
                setFlagValue(UpdateCpu1FlagAddr, 0);
                setFlagValue(RollBackNumCpu1FlagAddr, 0);
                Cpu1RunAddrFlag =  Cpu1LastNormalAddrFlag;
            }
        }

        Cpu1StartAddr = (Cpu1RunAddrFlag == BPart) ? CPU1_START_ADDRESS_B : CPU1_START_ADDRESS_A;
        UPG_LOG("Cpu1StartAddr = 0x%x \r\n", Cpu1StartAddr);
    }
    else {
            Cpu1RunAddrFlag = APart;
            //setFlagValue(Cpu1RunAddrFlagAddr, Cpu1RunAddrFlag);
            Cpu1StartAddr = CPU1_START_ADDRESS_A;

            /* 标志位未初始化时，检查A区是否有代码，有则把回滚区默认设为A区 */
            if (Cpu1LastNormalAddrFlag != APart && Cpu1LastNormalAddrFlag != BPart) {
                char versionCheck[8] = {0};
                csi_hal_internal_flash_read(CPU1_START_ADDRESS_A + CPU1_VERSION_OFFSET, 4, (uint8_t*)&versionCheck);
                if((versionCheck[0] == '1') && (versionCheck[1] == '.') && (versionCheck[2] == '1') && (versionCheck[3] == '0')){
                    setFlagValue(Cpu1LastNormalFlagAddr, APart);
                    setFlagValue(Cpu1RunAddrFlagAddr, APart);
                    Cpu1LastNormalAddrFlag = APart;
                    UPG_LOG("Cpu1LastNormal set to APart (A has code)\r\n");
                }
            }
    }
    if((AcfRunAddrFlag == APart) || (AcfRunAddrFlag == BPart))
    {
        //从运行分区启动
        TextureStartAddr = (AcfRunAddrFlag == BPart) ? TEXTURE_START_ADDRESS_B : TEXTURE_START_ADDRESS_A;
        TextureOffsetAddr = (AcfRunAddrFlag == BPart) ? TEXTURE_OFFSET_ADDRESS_B : TEXTURE_OFFSET_ADDRESS_A;
        UPG_LOG("TextureStartAddr = 0x%x \r\n", TextureStartAddr);
        UPG_LOG("TextureOffsetAddr = 0x%x \r\n", TextureOffsetAddr);

        //增加回滚次数
        //setFlagValue(RollBackNumAcfFlagAddr,  ++RollBackNumAcf);
        if(AcfLastNormalAddrFlag == APart || AcfLastNormalAddrFlag == BPart)
        {
            setFlagValue(RollBackNumAcfFlagAddr,  ++RollBackNumAcf);
        }
        else {
            RollBackNumAcf = 0;
             setFlagValue(RollBackNumAcfFlagAddr, 0);
        }
        UPG_LOG("RollBackNumAcf  = %d \r\n", RollBackNumAcf);

        if(RollBackNumAcf >= 3)
        {
            if(UpdateAcfFlag == 1)
            {
                setFlagValue(AcfRunAddrFlagAddr, AcfLastNormalAddrFlag);
                setFlagValue(UpdateAcfFlagAddr, 0);
                setFlagValue(RollBackNumAcfFlagAddr, 0);
                AcfRunAddrFlag = AcfLastNormalAddrFlag;
            }
        }

        TextureStartAddr = (AcfRunAddrFlag == BPart) ? TEXTURE_START_ADDRESS_B : TEXTURE_START_ADDRESS_A;
        TextureOffsetAddr = (AcfRunAddrFlag == BPart) ? TEXTURE_OFFSET_ADDRESS_B : TEXTURE_OFFSET_ADDRESS_A;
        UPG_LOG("TextureStartAddr = 0x%x \r\n", TextureStartAddr);
        UPG_LOG("TextureOffsetAddr = 0x%x \r\n", TextureOffsetAddr);
    }
    //tex可以没有启动地址,在cpu1中初始化

#endif
}

void initCpu0ABpart(void)
{
    setFlagValue(RollBackNumCpu0FlagAddr, 0);

    uint32_t Cpu0RunAddrFlag = getFlagValue(Cpu0RunAddrFlagAddr);
    uint32_t UpdateCpu0Flag = getFlagValue(UpdateCpu0FlagAddr);
    if(UpdateCpu0Flag == 1)
    {
        setFlagValue(Cpu0LastNormalFlagAddr, Cpu0RunAddrFlag);
        setFlagValue(UpdateCpu0FlagAddr, 0);
    }
}

void changeCpu0StartPart(void)
{
#ifdef CPU0_BOOTLOADER
    UPG_LOG("changeCpu0StartPart \r\n");
#endif

    uint32_t Cpu0RunAddrFlag = getFlagValue(Cpu0RunAddrFlagAddr);

    if((Cpu0RunAddrFlag != APart) && (Cpu0RunAddrFlag != BPart))
    {
        Cpu0RunAddrFlag = APart;
        Cpu0StartAddr = CPU0_START_ADDRESS_A;
    }
    else
    {
        Cpu0RunAddrFlag = (Cpu0RunAddrFlag == APart) ? BPart : APart;
        Cpu0StartAddr = (Cpu0RunAddrFlag == BPart) ? CPU0_START_ADDRESS_B : CPU0_START_ADDRESS_A;
    }

    setFlagValue(Cpu0RunAddrFlagAddr, Cpu0RunAddrFlag);
    setFlagValue(UpdateCpu0FlagAddr, 1);
    setFlagValue(RollBackNumCpu0FlagAddr, 0);
}

void initCpu1ABpart(void)
{
    setFlagValue(RollBackNumCpu1FlagAddr, 0);

    uint32_t Cpu1RunAddrFlag = getFlagValue(Cpu1RunAddrFlagAddr);
    uint32_t UpdateCpu1Flag = getFlagValue(UpdateCpu1FlagAddr);
    if(UpdateCpu1Flag == 1)
    {
        setFlagValue(Cpu1LastNormalFlagAddr, Cpu1RunAddrFlag);
        setFlagValue(UpdateCpu1FlagAddr, 0);
    }
}

void initCpu1TexABpart(void)
{
    setFlagValue(RollBackNumCpu1FlagAddr, 0);
    setFlagValue(RollBackNumAcfFlagAddr, 0);

    uint32_t Cpu1RunAddrFlag = getFlagValue(Cpu1RunAddrFlagAddr);
    uint32_t UpdateCpu1Flag = getFlagValue(UpdateCpu1FlagAddr);
    if(UpdateCpu1Flag == 1)
    {
        setFlagValue(Cpu1LastNormalFlagAddr, Cpu1RunAddrFlag);
        setFlagValue(UpdateCpu1FlagAddr, 0);
    }

    uint32_t AcfRunAddrFlag  = getFlagValue(AcfRunAddrFlagAddr);
    uint32_t UpdateAcfFlag  = getFlagValue(UpdateAcfFlagAddr);
    if(UpdateAcfFlag == 1)
    {
        setFlagValue(AcfLastNormalFlagAddr, AcfRunAddrFlag);
        setFlagValue(UpdateAcfFlagAddr, 0);
    }
}

void changeCpu1StartPart(void)
{
#ifdef CPU0_BOOTLOADER
    UPG_LOG("changeCpu1StartPart \r\n");
#endif

    uint32_t Cpu1RunAddrFlag = getFlagValue(Cpu1RunAddrFlagAddr);

    if((Cpu1RunAddrFlag != APart) && (Cpu1RunAddrFlag != BPart))
    {
        Cpu1RunAddrFlag = APart;
        Cpu1StartAddr = CPU1_START_ADDRESS_A;
    }
    else
    {
        Cpu1RunAddrFlag = (Cpu1RunAddrFlag == APart) ? BPart : APart;
        Cpu1StartAddr = (Cpu1RunAddrFlag == BPart) ? CPU1_START_ADDRESS_B : CPU1_START_ADDRESS_A;
    }

    setFlagValue(Cpu1RunAddrFlagAddr, Cpu1RunAddrFlag);
    setFlagValue(UpdateCpu1FlagAddr, 1);

    setFlagValue(RollBackNumCpu1FlagAddr, 0);
}

void initTexAddr(void)
{
    uint32_t AcfRunAddrFlag = getFlagValue(AcfRunAddrFlagAddr);

    TextureStartAddr  = (AcfRunAddrFlag == BPart) ? TEXTURE_START_ADDRESS_B  : TEXTURE_START_ADDRESS_A;
    TextureOffsetAddr = (AcfRunAddrFlag == BPart) ? TEXTURE_OFFSET_ADDRESS_B : TEXTURE_OFFSET_ADDRESS_A;
#ifdef CONFIG_RUN_CPU1
    rt_kprintf("TextureStartAddr :%0x \r\n",TextureStartAddr);
#endif
}

void changeTexPart(void)
{
#ifdef CPU0_BOOTLOADER
    UPG_LOG("changeTexPart \r\n");
#endif

    uint32_t AcfRunAddrFlag  = getFlagValue(AcfRunAddrFlagAddr);

    if((AcfRunAddrFlag != APart) && (AcfRunAddrFlag != BPart))
    {
        AcfRunAddrFlag = APart;
        TextureStartAddr = TEXTURE_START_ADDRESS_A;
        TextureOffsetAddr = TEXTURE_OFFSET_ADDRESS_A;
    }
    else
    {
        AcfRunAddrFlag = (AcfRunAddrFlag == APart) ? BPart : APart;
        TextureStartAddr = (AcfRunAddrFlag == BPart) ? TEXTURE_START_ADDRESS_B : TEXTURE_START_ADDRESS_A;
        TextureOffsetAddr = (AcfRunAddrFlag == BPart) ? TEXTURE_OFFSET_ADDRESS_B : TEXTURE_OFFSET_ADDRESS_A;
    }

    setFlagValue(AcfRunAddrFlagAddr, AcfRunAddrFlag);
#ifdef CONFIG_RUN_CPU1
    rt_kprintf("AcfRunAddrFlag :%d \r\n",AcfRunAddrFlag);
#endif
    setFlagValue(UpdateAcfFlagAddr, 1);

    //回滚次数归0
    setFlagValue(RollBackNumAcfFlagAddr, 0);
}

uint32_t getCpu0StartAddr(void)
{
    return Cpu0StartAddr;
}

uint32_t getCpu0BakupStartAddr(void)
{
    uint32_t Cpu0RunAddrFlag = getFlagValue(Cpu0RunAddrFlagAddr);
    uint32_t Cpu0BakupStartAddr = (Cpu0RunAddrFlag == APart) ? CPU0_START_ADDRESS_B : CPU0_START_ADDRESS_A;
    return Cpu0BakupStartAddr;
}

uint32_t getCpu1StartAddr(void)
{
    return Cpu1StartAddr;
}

uint32_t getCpu1BakupStartAddr(void)
{
    uint32_t Cpu1RunAddrFlag = getFlagValue(Cpu1RunAddrFlagAddr);
    uint32_t Cpu1BakupStartAddr = (Cpu1RunAddrFlag == APart) ? CPU1_START_ADDRESS_B : CPU1_START_ADDRESS_A;
    return Cpu1BakupStartAddr;
}

uint32_t getTextureOffsetAddr(void)
{
    return TextureOffsetAddr;
}

uint32_t getTextureStartAddr(void)
{
    return TextureStartAddr;
}

uint32_t getTexBakupStartAddr(void)
{
    uint32_t AcfRunAddrFlag  = getFlagValue(AcfRunAddrFlagAddr);
    uint32_t TextureStartAddr = (AcfRunAddrFlag == APart) ? TEXTURE_START_ADDRESS_B : TEXTURE_START_ADDRESS_A;
#ifdef CONFIG_RUN_CPU1
    rt_kprintf("BakupStartAddr :%0x \r\n",TextureStartAddr);
#endif
    return TextureStartAddr;
}
