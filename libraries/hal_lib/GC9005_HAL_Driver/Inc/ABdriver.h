/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-05-19     Administrator       the first version
 */
#ifndef SOURCE_MAIN_ABDRIVER_H_
#define SOURCE_MAIN_ABDRIVER_H_

#include <stdint.h>
#include "rtconfig.h"

#include"gc9005_ddr_size.h"
#include"gc_heap_config.h"
#if defined(DDR_CAP_8M_MACRO)
//#error GC9508 does not support AB_driver
#elif defined(DDR_CAP_16M_MACRO)
#define FLASH_SIZE_16M
#elif defined(DDR_CAP_32M_MACRO)
#define FLASH_SIZE_32M
#elif defined(DDR_CAP_64M_MACRO)
#define FLASH_SIZE_64M
#endif
//默认FALSHSIZE为16M
#if !defined(FLASH_SIZE_16M) && !defined(FLASH_SIZE_32M) && !defined(FLASH_SIZE_64M)
#define FLASH_SIZE_16M
#endif
// A 侧地址：优先 Kconfig
#ifndef CPU0_FLASH_ADDR_A
#define CPU0_START_ADDRESS_A    (0xA0100000)
#else
#define CPU0_START_ADDRESS_A    CPU0_FLASH_ADDR_A
#endif

#ifndef CPU1_FLASH_ADDR_A
#define CPU1_START_ADDRESS_A    (0xA0180000)
#else
#define CPU1_START_ADDRESS_A    CPU1_FLASH_ADDR_A
#endif

#ifndef TEXTURE_FLASH_ADDR_A
#define TEXTURE_START_ADDRESS_A (0xA0400000)
#else
#define TEXTURE_START_ADDRESS_A TEXTURE_FLASH_ADDR_A
#endif

#ifndef TEXTURE_FLASH_OFFSET_A
#define TEXTURE_OFFSET_ADDRESS_A (0x00400000)
#else
#define TEXTURE_OFFSET_ADDRESS_A TEXTURE_FLASH_OFFSET_A
#endif
// B 侧地址：优先 Kconfig B 侧值，否则按 flash 大小计算
#if defined(CPU0_FLASH_ADDR_B)
#define CPU0_START_ADDRESS_B    CPU0_FLASH_ADDR_B
#elif defined(FLASH_SIZE_16M)
#define CPU0_START_ADDRESS_B    (0xA0800000)
#elif defined(FLASH_SIZE_32M)
#define CPU0_START_ADDRESS_B    (0xA1000000)
#elif defined(FLASH_SIZE_64M)
#define CPU0_START_ADDRESS_B    (0xA2000000)
#else
#warning "CPU0_START_ADDRESS_B is not defined, using default value"
#endif

#if defined(CPU1_FLASH_ADDR_B)
#define CPU1_START_ADDRESS_B    CPU1_FLASH_ADDR_B
#elif defined(FLASH_SIZE_16M)
#define CPU1_START_ADDRESS_B    (0xA0880000)
#elif defined(FLASH_SIZE_32M)
#define CPU1_START_ADDRESS_B    (0xA1080000)
#elif defined(FLASH_SIZE_64M)
#define CPU1_START_ADDRESS_B    (0xA2080000)
#else
#warning "CPU1_START_ADDRESS_B is not defined, using default value"
#endif

#if defined(TEXTURE_FLASH_ADDR_B)
#define TEXTURE_START_ADDRESS_B    TEXTURE_FLASH_ADDR_B
#elif defined(FLASH_SIZE_16M)
#define TEXTURE_START_ADDRESS_B    (0xA0B00000)
#elif defined(FLASH_SIZE_32M)
#define TEXTURE_START_ADDRESS_B    (0xA1300000)
#elif defined(FLASH_SIZE_64M)
#define TEXTURE_START_ADDRESS_B    (0xA2300000)
#else
#warning "TEXTURE_START_ADDRESS_B is not defined, using default value"
#endif

#if defined(TEXTURE_FLASH_OFFSET_B)
#define TEXTURE_OFFSET_ADDRESS_B    TEXTURE_FLASH_OFFSET_B
#elif defined(FLASH_SIZE_16M)
#define TEXTURE_OFFSET_ADDRESS_B    (0x00B00000)
#elif defined(FLASH_SIZE_32M)
#define TEXTURE_OFFSET_ADDRESS_B    (0x01300000)
#elif defined(FLASH_SIZE_64M)
#define TEXTURE_OFFSET_ADDRESS_B    (0x02300000)
#else
#warning "TEXTURE_OFFSET_ADDRESS_B is not defined, using default value"
#endif

// Flag 地址：Kconfig 可配，否则硬编码
#ifndef AB_FLAG_BASE
#define Cpu0LastNormalFlagAddr      0xA00F0000
#define Cpu1LastNormalFlagAddr      0xA00F1000
#define AcfLastNormalFlagAddr       0xA00F2000

#define Cpu0RunAddrFlagAddr         0xA00F3000
#define Cpu1RunAddrFlagAddr         0xA00F4000
#define AcfRunAddrFlagAddr          0xA00F5000

#define UpdateCpu0FlagAddr          0xA00F6000
#define UpdateCpu1FlagAddr          0xA00F7000
#define UpdateAcfFlagAddr           0xA00F8000

#define RollBackNumCpu0FlagAddr     0xA00F9000
#define RollBackNumCpu1FlagAddr     0xA00FA000
#define RollBackNumAcfFlagAddr      0xA00FB000

#else
#define Cpu0LastNormalFlagAddr    (AB_FLAG_BASE + 0x0000)
#define Cpu1LastNormalFlagAddr    (AB_FLAG_BASE + 0x1000)
#define AcfLastNormalFlagAddr     (AB_FLAG_BASE + 0x2000)

#define Cpu0RunAddrFlagAddr       (AB_FLAG_BASE + 0x3000)
#define Cpu1RunAddrFlagAddr       (AB_FLAG_BASE + 0x4000)
#define AcfRunAddrFlagAddr        (AB_FLAG_BASE + 0x5000)

#define UpdateCpu0FlagAddr        (AB_FLAG_BASE + 0x6000)
#define UpdateCpu1FlagAddr        (AB_FLAG_BASE + 0x7000)
#define UpdateAcfFlagAddr         (AB_FLAG_BASE + 0x8000)

#define RollBackNumCpu0FlagAddr   (AB_FLAG_BASE + 0x9000)
#define RollBackNumCpu1FlagAddr   (AB_FLAG_BASE + 0xA000)
#define RollBackNumAcfFlagAddr    (AB_FLAG_BASE + 0xB000)
#endif
#define APart  0
#define BPart  1

/*********************** UPGRADE PROCESS TAG ***********************/
#define INIT_CPU0_TAG                           (3000)
#define UPGRADE_SHRAEMEM_TAG_ID                 (0xA0A0)
#define UPGRADE_SHRAEMEM_TAG_VALUE              (0x0B0B)

#define CPU1_SUSPEND_SHAREMEM_TAG_ID            (0xC0C0)
#define CPU1_SUSPEND_SHAREMEM_TAG_VALUE         (0x0D0D)

#define CPU1_RECOVER_SHAREMEM_VALUE             (0x1010)
#define CPU1_RECOVER_END_SHAREMEM_TAG           (0x2020)
#define CPU1_RECOVER_END_SHAREMEM_VALUE         (0x0303)
/*********************** UPGRADE PROCESS TAG ***********************/

#ifdef __cplusplus
extern "C" {
#endif

uint32_t setFlagValue(uint32_t flagAddr,uint32_t flag);
uint32_t getFlagValue(uint32_t flagAddr);

void initABPart(void);

void initTexAddr(void);
void changeTexPart(void);
void initCpu0ABpart(void);
void changeCpu0StartPart(void);
void initCpu1ABpart(void);
void initCpu1TexABpart(void);
void changeCpu1StartPart(void);


uint32_t getCpu0StartAddr(void);
uint32_t getCpu0BakupStartAddr(void);
uint32_t getCpu1StartAddr(void);
uint32_t getCpu1BakupStartAddr(void);
uint32_t getTextureOffsetAddr(void);
uint32_t getTextureStartAddr(void);
uint32_t getTexBakupStartAddr(void);

#ifdef __cplusplus
}
#endif

#endif /* SOURCE_MAIN_ABDRIVER_H_ */
