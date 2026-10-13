// See LICENSE for license details.

#ifndef _GC9005_FLASH_H
#define _GC9005_FLASH_H

#include "gc9005.h"
#include "ABdriver.h"

#ifdef __cplusplus
extern "C" {
#endif

enum FlashState
{
    FlashOK=0,
    InvalidFlashType,
    DelayCalibError,
    NoACFinFlash,
    BadBlockManageError,
    OtherError
};

typedef enum FlashTypeTag
{
    FLASH_TYPE_NULL= 0,
    NOR,
    WB_NAND,
    WB_NAND_2Gb,
    GD_NAND_Q4,
    GD_NAND_Q5,
    GD_NAND_2Gb,
    DS_NAND,
    ZB_NAND,
    NOR256,
    NOR512,
    S25FL127S,
    NOR256_IS25WP,
    FLASH_TYPE_END,
}FlashType;

typedef enum FlashUIDTypeTag
{
    UID_FLASH_TYPE_NULL= 0,
    UID_WB_NOR,
    UID_GD_NOR,
    UID_WB_NAND,
    UID_GD_NAND,
    UID_DS_NAND,
    UID_ZB_NAND,
    UID_FLASH_TYPE_END,
}FlashUIDType;

typedef enum FlashSelectedTag
{
    FLASH_SELECTION_0 = 0,
    FLASH_SELECTION_1,
//    FLASH_SELECTION_2,
//    FLASH_SELECTION_3,
}FlashSelection;

typedef struct bbmlutTag
{
    uint16_t lba;         /* Logical Block Address */
    uint16_t pba;         /* Physical Block Address */
} bbmlut;

#define DRAM_CACHE_USE_TIMEOUT  (1)
#define DRAM_CACHE_TIMEOUT_MAX  (0x50000)

#define QSPI_MAIN_BASE          (0x40106000)
#define QSPI_MAIN               ((QSPI_TypeDef *) QSPI_MAIN_BASE)
#define DRAM_CACHE              ((QSPI_TypeDef *) QSPI_MAIN_BASE)

#define COLUMN_ADDR_LEN 11
#define QSPI_NAND_BUFFER_LEN (2048)
#define QSPI2_NOR_BUFFER_LEN (2048)

#define NandFlashBlockSize      (128 * 1024)
#define NandFlashPageSize       (2048)
#define FlashSectorSize         (4096)
#define NandFlashSectorAddrMask (0xFFFFF000)
#define NandFlashBlockAddrMask  (0xFFFE0000)
#define NorFlashPageSize        (256)

#define DRAM_CACHE_BUFFER_ADDR (0x42000000)


#if defined(USE_AB_DRIVER)
#define TextureStartOffset     getTextureOffsetAddr()
#else
#if defined(DDR_CAP_8M_MACRO)
#define TextureStartOffset     (0x300000)
#else
#define TextureStartOffset     (0x400000)
#endif
#endif




#define FlashMapSpaceSize      (0x800000)

#define NAND_FLASH_BBMLUT_FLAG1             0x4C4D4242  /* LMBB */
#define NAND_FLASH_BBMLUT_FLAG2             0x5AA55455  /* TU */
#define NAND_FLASH_BBMLUT_STORAGE_TIMES     16
#define NAND_FLASH_BBMLUT_MAX_SIZE          32
#define NAND_FLASH_BLOCK_SIZE               NandFlashBlockSize

#if  defined(CPU0_BOOTLOADER)
#define TextureDataStartAddr   0
#else
#define TextureDataStartAddr   TextureStartOffset
#endif

#define  PAGE_SIZE_1KB      0
#define  PAGE_SIZE_2KB      1
#define  PAGE_SIZE_4KB      2
#define  PAGE_SIZE_8KB      3
#define  USING_NOR_FLASH    (1<<2)
#define  USING_NAND_FLASH   (0<<2)

#define DRAMCACHE_SIZE_2M   (0x1)
#define DRAMCACHE_SIZE_4M   (0x3)
#define DRAMCACHE_SIZE_6M   (0x7)
#define DRAMCACHE_SIZE_8M   (0xF)

uint32_t ext_get_flash_block_size(void);
uint32_t ext_get_flash_sector_size(void);
enum FlashState init_texture_flash(void);
enum FlashState set_flash_parameters(void);
enum FlashState ext_flash_setWriteProtect(void);
enum FlashState ext_flash_clrWriteProtect(void);
enum FlashState ext_flash_erase(unsigned long addr);
enum FlashState ext_flash_sector_erase(unsigned long addr);
enum FlashState ext_flash_write(unsigned long addr, unsigned long size, const unsigned char *buffer);
enum FlashState ext_flash_read(unsigned long addr, unsigned long size, unsigned char *buffer);
enum FlashState inter_flash_write(unsigned long addr, unsigned long size, const unsigned char *buffer);
enum FlashState ext_flash_gzip_self_adaption(void);

enum FlashState qspi_gd_nand_write(unsigned long addr, unsigned long size, const unsigned char *buffer);
enum FlashState qspi_nand_page_read(unsigned long addr, unsigned long size, unsigned char *buffer);
enum FlashState qspi_nand_write_interface(unsigned long addr, unsigned long size, const unsigned char *buffer);
enum FlashState ext_nand_write(unsigned long addr, unsigned long size, const unsigned char *buffer);

uint32_t bad_block_address_remap(uint32_t la);
enum FlashState check_bad_block(FlashType flashType);
enum FlashState bad_block_read_lut(FlashType type);
enum FlashState flash_bbm_init(FlashType flashType);

uint64_t ext_flash_get_uid(void);
uint64_t get_flash_uid(void);
uint32_t GetBadBlockMangeState(void);

void set_flash_uid(uint64_t uid);
void select_flash(FlashSelection selection);
enum FlashState qspi_wb_nand_oob_write(uint16_t block, uint8_t page, uint8_t offset, uint8_t data);
enum FlashState qspi_gd_nand_oob_write(uint16_t block, uint8_t page, uint8_t offset, uint8_t data);
enum FlashState qspi_wb_nand_oob_read(unsigned long addr, unsigned long size, unsigned char *buffer);
enum FlashState qspi_gd_nand_oob_read(unsigned long addr, unsigned long size, unsigned char *buffer);
enum FlashState qspi_wb_nand_block_erase(uint16_t block);
enum FlashState qspi_gd_nand_block_erase(uint16_t block);
void test_zb_nand_oob_write(void);

#ifdef __cplusplus
}
#endif
#endif /* _DEMOSOC_UART_H */
