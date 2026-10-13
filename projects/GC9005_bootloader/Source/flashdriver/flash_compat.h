/**
 * @file flash_compat.h
 * @brief NAND: route upgrade flash calls through IF+BBM for LBA->PBA remapping.
 *
 *        All HAL-level flash read/write/erase/init calls are redirected to the
 *        IF layer (flash_if.c), which routes NAND operations through BBM
 *        (flash_nand_bbm.c) for transparent bad-block management.
 *
 *        Upgrade code passes DRAM_CACHE memory-mapped addresses (0x08xxxxxx).
 *        IF/BBM expects NAND byte offsets (0 .. logical_capacity).  The
 *        FLASH_NORM_ADDR helper strips the 0x08000000 base before the call
 *        enters the IF layer so that BBM address checks pass.
 *
 *        NOR: macros inactive (direct HAL calls).
 */
#ifndef FLASH_COMPAT_H
#define FLASH_COMPAT_H

#ifdef CONFIG_FLASH_9002_CFG

#include "flash_if.h"

/*
 * flash_hal_bbm_set_bypass() is a no-op on GC9280.
 *
 * Bootloader uses DRV BBM (flash_nand_bbm.c) for all LBA→PBA mapping
 * and never calls bad_block_address_remap().  CPU1 always needs HAL
 * BBM active (bypass=0) so that bad_block_address_remap() translates
 * logical→physical via the shared table.  The original on/off toggle
 * served no purpose — g_hal_bbm_bypass stays at its default (0).
 *
 * Define CONFIG_FLASH_HAL_BBM_BYPASS to restore the original behaviour
 * (runtime bypass toggle via g_hal_bbm_bypass).
 */
#ifndef CONFIG_FLASH_HAL_BBM_BYPASS
#define flash_hal_bbm_set_bypass(bypass)  ((void)(bypass))
#endif

/*
 * Strip the CQSPI DRAM_CACHE memory-map base (0x08000000) from addresses
 * so they fall within the BBM logical address space (0 .. logical_capacity).
 *
 * Physical NAND byte offsets (already below 0x08000000) pass through unchanged.
 */
#define FLASH_NORM_ADDR(addr) \
    (((addr) >= 0x08000000u) ? ((addr) - 0x08000000u) : (addr))

/* ---- read / write -------------------------------------------------------- */
#define csi_hal_internal_flash_read(addr, len, buf)       flash_read(FLASH_NORM_ADDR(addr), (buf), (len))
#define csi_hal_internal_flash_write(addr, len, buf)      flash_write(FLASH_NORM_ADDR(addr), (buf), (len))
#define csi_hal_extern_flash_read(addr, len, buf)         flash_read(FLASH_NORM_ADDR(addr), (buf), (len))
#define csi_hal_extern_flash_write(addr, len, buf)        flash_write(FLASH_NORM_ADDR(addr), (buf), (len))

/* ---- erase — route through BBM per the GC9005 reference pattern --------- */
#define csi_hal_internal_flash_block_erase(addr)          flash_erase(FLASH_NORM_ADDR(addr), TextureFlashBlockSize)
#define csi_hal_extern_flash_block_erase(addr)            flash_erase(FLASH_NORM_ADDR(addr), TextureFlashBlockSize)
#define csi_hal_extern_flash_sector_erase(addr)           flash_erase(FLASH_NORM_ADDR(addr), CodeFlashSectorSize)
#define csi_hal_interal_flash_sector_erase(addr)          flash_erase(FLASH_NORM_ADDR(addr), CodeFlashSectorSize)

/* ---- init — flash_init() is called once during upgrade init ------------- */
#define csi_hal_internal_flash_init()                     /* no-op: done by flash_init */
#define csi_hal_extern_flash_init()                       /* no-op: done by flash_init */

#endif /* CHIP_GC9002_NandFlash */

#endif /* FLASH_COMPAT_H */
