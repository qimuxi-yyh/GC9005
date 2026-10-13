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
#include <stdio.h>

#ifdef HAL_EFUSE_MODULE_ENABLED

/**
 * @brief. write 32bit to eFuse
 * @param. data: 32bit data to be write
 * @param. addr: address in eFuse. Every 32bit own one address.
 *                  valid value is [0,31]
 * @retval. none.
 */
void HAL_EFuse_Write(EFuse_TypeDef *eFuse, uint32_t data,uint8_t addr)
{
    if((addr < 32) && (data != 0U))
    {
        eFuse->data[addr] = data;
    }
}


/**
 * @brief. read 32bit from eFuse
 * @param. addr:address in eFuse. Every 32bit own one address.
 *              valid value is [0,31]
 * @retval. 32bit data read from eFuse.
 */
uint32_t HAL_EFuse_Read(EFuse_TypeDef *eFuse, uint8_t addr)
{
    if(addr < 32 )
    {
        return eFuse->data[addr];
    }
    return 0;
}

/* Hexadecimal to Base 36 conversion */
int dec16_to_36(uint16_t val, char *out)
{
    const char tab[36+1] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    char buf[5];               /* 最多 4 位 + '\0' */
    int  i = 0;

    do {
        buf[i++] = tab[val % 36];
        val /= 36;
    } while (val);

    /* 逆序到用户缓冲区 */
    int len = i;
    while (i--)
        *out++ = buf[i];
    *out = '\0';
    return len;                /* 返回字符串长度 */
}
#if !defined(CONFIG_RUN_BOOTLOADER)&& !defined(CONFIG_RUN_CPU1)
void int_to_hex_str(unsigned int num, char *str)
{
    const char *digits = "0123456789ABCDEF";
    char temp[9];
    int i = 0, j = 0;

    if (num == 0) {
        str[0] = '0';
        str[1] = '\0';
        return;
    }

    while (num > 0) {
        temp[i++] = digits[num % 16];
        num /= 16;
    }

    // 反转
    while (i > 0) {
        str[j++] = temp[--i];
    }
    str[j] = '\0';
}
#endif
void HAL_EFuse_ReadInfo(EFuse_TypeDef *eFuse, struct EFuse_InfoType *info)
{
    uint8_t data_u8[20];
    uint32_t data_u32[5];
    memset(info, 0, sizeof(struct EFuse_InfoType));

    for (int i = 0; i < 5; ++i) {
        data_u32[i] = HAL_EFuse_Read(eFuse, i);
        WriteUint32_BigEndian(&data_u8[4*i], data_u32[i]);
    }

    info->manufacture_id = data_u8[0];
    info->lot_id_len = dec16_to_36(ReadUint16_BigEndian(&data_u8[1]), info->lot_id) & 0xFF;
    if(info->lot_id_len <= 3)
    {
        snprintf(&info->lot_id[info->lot_id_len], sizeof(info->lot_id)-info->lot_id_len, "%d", ReadUint16_BigEndian(&data_u8[3]));
    }
    info->wafer_id = data_u8[5];
    info->die_x = data_u8[6];
    info->die_y = data_u8[7];
    info->version_soft = data_u8[8];
    info->machine_id = data_u8[9];
    info->year = data_u8[10];
    info->month = data_u8[11];
    info->day = data_u8[12];
    info->version_ic = data_u8[13];
    info->crc32[0] = data_u8[14];
    info->crc32[1] = data_u8[15];
    info->crc32[2] = data_u8[16];
    info->crc32[3] = data_u8[17];
    info->fixed_val[0] = data_u8[18];
    info->fixed_val[1] = data_u8[19];
}
#if !defined(CONFIG_RUN_BOOTLOADER)&& !defined(CONFIG_RUN_CPU1)
static char UUID[36] = {0};
const char* HAL_EFuse_ReadUUID32(void)
{
    if(UUID[35] != 0x12) {
        uint32_t data_u32[4];
        for (int i = 0; i < 4; ++i) {
            data_u32[i] = HAL_EFuse_Read(GC_EFuse, i);
            snprintf(&UUID[8*i], 9, "%08X", data_u32[i]);
#if 0
            rt_kprintf("%08X\n", data_u32[i]);
            rt_kprintf("%s\n", UUID);
#endif
        }
        UUID[32] = 0;
        UUID[35] = 0x12;
    }
    return UUID;
}
const char* HAL_EFuse_ReadUUID24(void)
{
    if(UUID[35] != 0x34)
    {
        struct EFuse_InfoType info = {.crc32 = 0};
        int index = 0;
        uint32_t value = 0;
        HAL_EFuse_ReadInfo(GC_EFuse, &info);
        for (int i = 0; i < 4; ++i) {
            if(i < info.lot_id_len)
            {
                UUID[index++] = info.lot_id[i];
            } else {
                UUID[index++] = 'X';
            }
        }

        if(info.wafer_id < 36)
        {
            dec16_to_36(info.wafer_id, &UUID[index++]);
        } else {
            UUID[index++] = '0';
        }

        if(info.version_soft < 16)
        {
            int_to_hex_str(info.version_soft, &UUID[index++]);
        } else {
            UUID[index++] = 'G';
        }
        if(info.machine_id < 16)
        {
            int_to_hex_str(info.machine_id, &UUID[index++]);
        } else {
            UUID[index++] = 'G';
        }
        if(info.version_ic < 16)
        {
            int_to_hex_str(info.version_ic, &UUID[index++]);
        } else {
            UUID[index++] = 'G';
        }

        int_to_hex_str(info.year >> 4, &UUID[index++]);
        int_to_hex_str(info.year & 0xF, &UUID[index++]);

        if(info.month <= 12)
        {
            int_to_hex_str(info.month, &UUID[index++]);
        } else {
            UUID[index++] = '0';
        }

        if(info.day <= 31)
        {
            dec16_to_36(info.day, &UUID[index++]);
        } else {
            UUID[index++] = '0';
        }

        int_to_hex_str(info.die_x >> 4, &UUID[index++]);
        int_to_hex_str(info.die_x & 0xF, &UUID[index++]);
        int_to_hex_str(info.die_y >> 4, &UUID[index++]);
        int_to_hex_str(info.die_y & 0xF, &UUID[index++]);

        for(int i = 7; i >= 0; i--)
        {
            int_to_hex_str((ReadUint32_BigEndian(info.crc32) >> 4*i) & 0xF, &UUID[index++]);
        }
#if 0
        rt_kprintf("lot_id:%s\n", info.lot_id);
        rt_kprintf("wafer_id:%d\n", info.wafer_id);
        rt_kprintf("year:%02X\n", info.year);
        rt_kprintf("month:%02X\n", info.month);
        rt_kprintf("day:%02X\n", info.day);

        rt_kprintf("version_soft:%d\n", info.version_soft);
        rt_kprintf("machine_id:%d\n", info.machine_id);
#endif
    }
#if 0
    rt_kprintf("UUID:\n");
    for(int i = 0; i < sizeof(UUID); i++)
    {
        if((i % 4) == 0 && i != 0)
        {
            rt_kprintf("-");
        }
        rt_kprintf("%c", UUID[i]);
    }
    rt_kprintf("\n%s\n", UUID);
#endif
    UUID[32] = 0;
    UUID[35] = 0x34;
    return UUID;
}
#endif
#endif
