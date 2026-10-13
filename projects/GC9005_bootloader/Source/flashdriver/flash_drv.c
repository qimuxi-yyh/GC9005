/**
 * @file flash_drv.c
 * @brief Thin physical flash adapter over GC9005 HAL or optional mock flash.
 */

#include "flash_cfg.h"

#include "flash_drv.h"

#include <string.h>
#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
#include "flash_drv_mock.h"
#endif


#ifdef CONFIG_FLASH_9005_CFG
#include "gc9005_flash.h"
#endif
#ifdef CONFIG_FLASH_9002_CFG
#include "gc9002_flash.h"
#endif

#if !CONFIG_FLASH_ENABLE_NOR_FLASH
#undef uint32_t
#undef uint16_t
#undef uint8_t
#endif

#define FLASH_DBG_TAG "FlaDrv"
#define FLASH_DBG_LEVEL FLASH_DBG_INFO
#include "flash_boot_log.h"
#include "flash_adapt.h"
#if CONFIG_FLASH_ENABLE_CHIP_SELECT && !CONFIG_FLASH_ENABLE_MOCK_BACKEND
#endif

extern FlashType TextureFlashType;
extern uint32_t FlashJedecID;
extern uint32_t TextureFlashSize;

extern FlashType qspi2_GetFlashType(void);
extern enum FlashState qspi_nand_page_write(unsigned long addr,
                                            unsigned long size,
                                            unsigned char *buffer);
extern enum FlashState qspi_nand_write(unsigned long addr,
                                       unsigned long size,
                                       unsigned char *buffer);
extern enum FlashState qspi_nand_read(unsigned long addr,
                                      unsigned long size,
                                      unsigned char *buffer);
extern enum FlashState qspi_gd_nand_page_write(unsigned long addr,
                                               unsigned long size,
                                               unsigned char *buffer);
extern enum FlashState qspi_gd_nand_write(unsigned long addr,
                                          unsigned long size,
                                          const unsigned char *buffer);
extern enum FlashState qspi_gd_nand_page_read(unsigned long addr,
                                              unsigned long size,
                                              unsigned char *buffer);
extern enum FlashState qspi_gd_nand_read(unsigned long addr,
                                         unsigned long size,
                                         unsigned char *buffer);
extern enum FlashState ext_flash_sector_erase(unsigned long addr);
extern enum FlashState qspi_gd_nand_erase(unsigned long addr);
extern enum FlashState qspi_nand_erase(unsigned long addr);
extern enum FlashState ext_nand_flash_read_bbm_marker(unsigned long addr,
                                                      unsigned long size,
                                                      unsigned char *buffer,
                                                      FlashType flashType);
extern enum FlashState qspi_zb_nand_debug_read_cache(uint32_t row_addr,
                                                     uint32_t column,
                                                     uint32_t size,
                                                     uint8_t *buffer,
                                                     uint8_t *status_out);
extern enum FlashState qspi_zb_nand_oob_write(uint16_t block, uint8_t page,
                                               uint8_t offset, uint8_t data);
extern enum FlashState inter_flash_write(unsigned long addr,
                                         unsigned long size,
                                         const unsigned char *buffer);

/** @brief Mask used to strip the CPU-visible XIP base from HAL raw addresses. */
#define FLASH_ADDR_MASK 0x0FFFFFFFu
/** @brief Feature flag: DRV detected a flash that supports IS25WP behavior. */
#define FLASH_INFO_FLAG_SUPPORTS_IS25WP 1u
/** @brief Delay after toggling chip select to let the external bus settle. */
#define FLASH_CHIP_SELECT_STABLE_MS 10u
/** @brief Delay after switching Flash1 power to let external circuitry settle. */
#define FLASH_EXT_POWER_STABLE_MS 50u

/** Current physical geometry discovered from GC9005 HAL or mock backend. */
#if !CONFIG_FLASH_ENABLE_NOR_FLASH
#define g_flash_info (*(flash_info_t *)CONFIG_FLASH_HYPERRAM_DRV_INFO_ADDR)
/** Minimal DRV-layer parameter snapshot returned upward during init. */
#define g_flash_drv_params (*(flash_base_param_t *)CONFIG_FLASH_HYPERRAM_DRV_PARAMS_ADDR)
/** Temporary page buffer used by raw NAND page-copy operation. */
#define g_flash_drv_copy_page_buffer ((uint8_t *)CONFIG_FLASH_HYPERRAM_DRV_COPY_PAGE_ADDR)
/** Requested physical chip selection, matching flash_id_t numeric values. */
#define g_flash_drv_selection (*(uint32_t *)(CONFIG_FLASH_HYPERRAM_DRV_STATE_ADDR + 0x00u))
/** Nonzero after a successful flash_drv_init() probe. */
#define g_flash_drv_initialized (*(uint8_t *)(CONFIG_FLASH_HYPERRAM_DRV_STATE_ADDR + 0x04u))
/** Software-side write-protect state used to reject mutating DRV calls. */
#define g_flash_drv_write_protected (*(uint8_t *)(CONFIG_FLASH_HYPERRAM_DRV_STATE_ADDR + 0x05u))
/** Last flash chip selection for which hardware QSPI was probed.
 *  Initialized to FLASH_ID_0 because startup assembly already calls
 *  init_texture_flash() for the default chip. */
#define g_flash_drv_hw_probed_for (*(uint32_t *)(CONFIG_FLASH_HYPERRAM_DRV_STATE_ADDR + 0x08u))
#else
static flash_info_t       g_flash_info;
static flash_base_param_t g_flash_drv_params;
static uint8_t            g_flash_drv_copy_page_buffer[CONFIG_FLASH_MAX_PAGE_SIZE];
static uint32_t           g_flash_drv_selection;
static uint8_t            g_flash_drv_initialized;
static uint8_t            g_flash_drv_write_protected;
static uint32_t           g_flash_drv_hw_probed_for = (uint32_t)FLASH_ID_0;
#endif

/**
 * @brief Clear cached DRV geometry, parameters, and write-protect state.
 *
 * @param None.
 * @return None.
 */
static void flash_drv_reset_state(void);
/**
 * @brief Select the physical flash chip before probing.
 *
 * @param id Flash chip ID requested by upper layers.
 * @return FLASH_STATUS_OK on success, or FLASH_STATUS_ENOTSUP if disabled.
 */
static int32_t flash_drv_select_chip(flash_id_t id);
static void flash_drv_select_active_chip(void);
/**
 * @brief Probe GC9005 HAL and fill raw physical geometry.
 *
 * @param info Output physical geometry structure.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
static int32_t flash_drv_probe(flash_info_t *info);
/**
 * @brief Validate the minimum geometry invariants required by upper layers.
 *
 * @param info Physical geometry to validate.
 * @return FLASH_STATUS_OK when valid, otherwise FLASH_STATUS_EINVAL/EALIGN.
 */
static int32_t flash_drv_validate_geometry(const flash_info_t *info);
/**
 * @brief Convert GC9005 HAL FlashState to flash_status_t.
 *
 * @param state HAL status value.
 * @return Unified flash_status_t value.
 */
static int32_t flash_drv_map_state(enum FlashState state);
/**
 * @brief Dispatch one NAND physical page program to the correct HAL routine.
 *
 * @param page_addr Raw byte address of the page.
 * @param len Number of bytes to program.
 * @param data Source buffer.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
static int32_t flash_drv_page_write(uint32_t page_addr, uint32_t len, const uint8_t *data);
/**
 * @brief Dispatch one NAND physical page read to the correct HAL routine.
 *
 * @param page_addr Raw byte address inside the page.
 * @param len Number of bytes to read.
 * @param data Destination buffer.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
static int32_t flash_drv_page_read(uint32_t page_addr, uint32_t len, uint8_t *data);
/**
 * @brief Dispatch one raw NAND physical block erase without HAL BBMLUT remap.
 *
 * @param addr Raw byte address inside the block to erase.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
static int32_t flash_drv_nand_erase_raw(uint32_t addr);
/**
 * @brief Fill flash_info_t from HAL global probe results.
 *
 * @param info Output physical geometry structure.
 * @return None.
 */
static void flash_drv_fill_info(flash_info_t *info);
/**
 * @brief Build the minimal DRV parameter snapshot from g_flash_info.
 *
 * @param None.
 * @return None.
 */
static void flash_drv_fill_params(void);
/**
 * @brief Fill human-readable flash name according to HAL flash type.
 *
 * @param info Geometry structure whose name field is updated.
 * @return None.
 */
static void flash_drv_fill_name(flash_info_t *info);
/**
 * @brief Check whether a HAL FlashType is NOR.
 *
 * @param type HAL flash type.
 * @return Nonzero for NOR, zero otherwise.
 */
static int flash_drv_is_nor_type(FlashType type);
/**
 * @brief Check whether a HAL FlashType is NAND.
 *
 * @param type HAL flash type.
 * @return Nonzero for NAND, zero otherwise.
 */
static int flash_drv_is_nand_type(FlashType type);
/**
 * @brief Check whether a HAL FlashType uses Winbond NAND page operations.
 *
 * @param type HAL flash type.
 * @return Nonzero for supported Winbond NAND types.
 */
static int flash_drv_is_wb_nand_type(FlashType type);
/**
 * @brief Check whether a HAL FlashType uses GD NAND page operations.
 *
 * @param type HAL flash type.
 * @return Nonzero for supported GD NAND types.
 */
static int flash_drv_is_gd_nand_type(FlashType type);
/**
 * @brief Read factory bad-block marker bytes from a NAND page's spare area.
 *
 * @param block_index Physical block index.
 * @param page_offset Page offset inside the block.
 * @param marker Destination marker buffer.
 * @param len Marker length in bytes.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
static int32_t flash_drv_read_bbm_marker(uint32_t block_index,
                                         uint32_t page_offset,
                                         uint8_t *marker,
                                         uint32_t len);
/**
 * @brief Round a value down to an alignment boundary.
 *
 * @param value Input value.
 * @param align Alignment size; zero disables alignment.
 * @return Aligned value.
 */
static uint32_t flash_align_down(uint32_t value, uint32_t align);
/**
 * @brief Round a value up to an alignment boundary.
 *
 * @param value Input value.
 * @param align Alignment size; zero disables alignment.
 * @return Aligned value.
 */
static uint32_t flash_align_up(uint32_t value, uint32_t align);

/**
 * @brief Initialize DRV layer and return minimal base parameters for upper layers.
 *
 * This function probes the underlying flash (HAL backend or mock backend),
 * validates the geometry, then snapshots a minimal parameter set into @p out.
 *
 * @param[in]  id   Flash chip selection requested by upper layers.
 * @param[out] out  Output base parameters. Must not be NULL.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_init(flash_id_t id, flash_base_param_t *out)
{
    int32_t status;

    FLASH_LOG_D("drv init enter id=%d", (int)id);

    if (out == 0)
    {
        FLASH_LOG_E("init invalid output");
        return FLASH_STATUS_EINVAL;
    }

    flash_drv_reset_state();
    status = flash_drv_select_chip(id);
    if (status != FLASH_STATUS_OK)
    {
        FLASH_LOG_E("select failed id=%d status=%d", (int)id, (int)status);
        return status;
    }

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    status = flash_drv_mock_init(&g_flash_info);
#else
    status = flash_drv_probe(&g_flash_info);
#endif
    if (status != FLASH_STATUS_OK)
    {
        FLASH_LOG_E("probe failed id=%d status=%d", (int)id, (int)status);
        flash_drv_reset_state();
        return status;
    }

    status = flash_drv_validate_geometry(&g_flash_info);
    if (status != FLASH_STATUS_OK)
    {
        FLASH_LOG_E("geometry invalid status=%d total=%lu page=%lu block=%lu",
                       (int)status,
                       (unsigned long)g_flash_info.total_size,
                       (unsigned long)g_flash_info.page_size,
                       (unsigned long)g_flash_info.block_size);
        flash_drv_reset_state();
        return status;
    }

    g_flash_drv_initialized = 1u;
    flash_drv_fill_params();
    *out = g_flash_drv_params;
    FLASH_LOG_I("init ok id=%d type=%d name=%s jedec=0x%08lx total=%lu page=%lu block=%lu blocks=%lu",
                   (int)id,
                   (int)g_flash_info.type,
                   g_flash_info.name,
                   (unsigned long)g_flash_info.jedec_id,
                   (unsigned long)g_flash_info.total_size,
                   (unsigned long)g_flash_info.page_size,
                   (unsigned long)g_flash_info.block_size,
                   (unsigned long)g_flash_info.block_count);
#ifdef CONFIG_FLASH_9005_CFG
    /* [DEBUG] dump QSPI controller configuration registers */
    FLASH_LOG_I("qspi regs CR=0x%08lx DRIR=0x%08lx DWICR=0x%08lx WCCR=0x%08lx DSCR=0x%08lx PageInfo=0x%08lx",
                   (unsigned long)DRAM_CACHE->CR,
                   (unsigned long)DRAM_CACHE->DRIR,
                   (unsigned long)DRAM_CACHE->DWICR,
                   (unsigned long)DRAM_CACHE->WCCR,
                   (unsigned long)DRAM_CACHE->DSCR,
                   (unsigned long)DRAM_CACHE->PageInfo);
#endif
    return FLASH_STATUS_OK;
}

/**
 * @brief Reset cached DRV state (init flag, write-protect flag, geometry, params).
 *
 * @param None.
 * @return None.
 */
static void flash_drv_reset_state(void)
{
    g_flash_drv_initialized = 0u;
    g_flash_drv_write_protected = 0u;
    g_flash_drv_hw_probed_for = 0xFFFFFFFFu;
    memset(&g_flash_info, 0, sizeof(g_flash_info));
    memset(&g_flash_drv_params, 0, sizeof(g_flash_drv_params));
}

/**
 * @brief Clear cached DRV state so the next init performs a fresh probe.
 *
 * @param None.
 * @return None.
 */
void flash_drv_deinit(void)
{
    flash_drv_reset_state();
}

/**
 * @brief Get the last successfully probed flash geometry.
 *
 * @param None.
 * @return Pointer to cached geometry when initialized; otherwise NULL.
 */
const flash_info_t *flash_drv_get_info(void)
{
    return g_flash_drv_initialized ? &g_flash_info : 0;
}

/**
 * @brief Read bytes from the physical flash through the DRV layer.
 *
 * @param[in]  addr Start address (byte address).
 * @param[out] data Destination buffer.
 * @param[in]  len  Number of bytes to read.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    int32_t status;

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_I("read enter addr=0x%08lx raw=0x%08lx len=%lu type=%d init=%d",
          (unsigned long)addr,
          (unsigned long)(addr & FLASH_ADDR_MASK),
          (unsigned long)len,
          (int)TextureFlashType,
          (int)g_flash_drv_initialized);
#endif
    if (!g_flash_drv_initialized)
    {
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("read exit addr=0x%08lx len=%lu status=%ld",
              (unsigned long)addr, (unsigned long)len, (long)FLASH_STATUS_EPERM);
#endif
        return FLASH_STATUS_EPERM;
    }

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    status = flash_drv_mock_read(addr, data, len);
#else
    flash_drv_select_active_chip();
    status = flash_drv_map_state(ext_flash_read((unsigned long)(addr & FLASH_ADDR_MASK),
                                                (unsigned long)len,
                                                data));
#endif
#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_I("read exit addr=0x%08lx raw=0x%08lx len=%lu status=%ld",
          (unsigned long)addr,
          (unsigned long)(addr & FLASH_ADDR_MASK),
          (unsigned long)len,
          (long)status);
#endif
    return status;
}

/**
 * @brief Write bytes to the physical flash through the DRV layer.
 *
 * This function only programs data. Erase ownership stays in
 * flash_drv_erase()/flash_drv_erase_unit() or the upper RMW/BBM layer.
 *
 * @param[in] addr Start address (byte address).
 * @param[in] data Source buffer.
 * @param[in] len  Number of bytes to write.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    int32_t status;
    uint32_t raw_addr;

    raw_addr = addr & FLASH_ADDR_MASK;

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("write enter addr=0x%08lx raw=0x%08lx len=%lu type=%d init=%d wp=%d",
          (unsigned long)addr,
          (unsigned long)raw_addr,
          (unsigned long)len,
          (int)TextureFlashType,
          (int)g_flash_drv_initialized,
          (int)g_flash_drv_write_protected);
#endif
    if (!g_flash_drv_initialized)
    {
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("write exit addr=0x%08lx len=%lu status=%ld",
              (unsigned long)addr, (unsigned long)len, (long)FLASH_STATUS_EPERM);
#endif
        FLASH_LOG_D("drv write exit addr=0x%08lx status=%d", (unsigned long)addr, (int)FLASH_STATUS_EPERM);
        return FLASH_STATUS_EPERM;
    }
    if (g_flash_drv_write_protected)
    {
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("write exit addr=0x%08lx len=%lu status=%ld",
              (unsigned long)addr, (unsigned long)len, (long)FLASH_STATUS_EPERM);
#endif
        FLASH_LOG_D("drv write exit addr=0x%08lx status=%d", (unsigned long)addr, (int)FLASH_STATUS_EPERM);
        return FLASH_STATUS_EPERM;
    }

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    status = flash_drv_mock_write(addr, data, len);
#else
    flash_drv_select_active_chip();
    status = flash_drv_map_state(ext_flash_write((unsigned long)raw_addr,
                                                 (unsigned long)len,
                                                 (unsigned char *)data));

#endif
#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_I("write exit addr=0x%08lx raw=0x%08lx len=%lu status=%ld",
          (unsigned long)addr,
          (unsigned long)raw_addr,
          (unsigned long)len,
          (long)status);
#endif
    FLASH_LOG_D("drv write exit addr=0x%08lx raw=0x%08lx pba=%lu len=%lu status=%d",
                   (unsigned long)addr,
                   (unsigned long)raw_addr,
                   (unsigned long)((g_flash_info.block_size == 0u) ? 0u : (raw_addr / g_flash_info.block_size)),
                   (unsigned long)len,
                   (int)status);
    return status;
}



/**
 * @brief Check whether a HAL FlashType corresponds to NOR flash.
 *
 * @param[in] type HAL flash type.
 * @return Nonzero for NOR; otherwise zero.
 */
static int flash_drv_is_nor_type(FlashType type)
{
#if CONFIG_FLASH_ENABLE_NOR_FLASH
    return (type == NOR) ||
           (type == NOR256) ||
           (type == NOR256_IS25WP) ||
           (type == NOR512) ||
           (type == S25FL127S);
#else
    (void)type;
    return 0;
#endif
}

/**
 * @brief Check whether a HAL FlashType corresponds to NAND flash.
 *
 * @param[in] type HAL flash type.
 * @return Nonzero for NAND; otherwise zero.
 */
static int flash_drv_is_nand_type(FlashType type)
{
    return (type == WB_NAND) ||
           (type == WB_NAND_2Gb) ||
           (type == GD_NAND_Q4) ||
           (type == GD_NAND_Q5) ||
           (type == GD_NAND_2Gb) ||
           (type == DS_NAND) ||
           (type == ZB_NAND);
}


/**
 * @brief Erase one physical erase unit that contains @p addr.
 *
 * NOR erases one sector. NAND erases one physical block.
 *
 * @param[in] addr Byte address inside the erase unit.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_erase_unit(uint32_t addr)
{
    int32_t status;
    uint32_t raw_addr;

    raw_addr = addr & FLASH_ADDR_MASK;

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_I("erase_unit enter addr=0x%08lx raw=0x%08lx type=%d media=%s unit=%lu init=%d wp=%d",
          (unsigned long)addr,
          (unsigned long)raw_addr,
          (int)TextureFlashType,
          flash_drv_is_nand_type(TextureFlashType) ? "nand_block" : "nor_sector",
          (unsigned long)g_flash_info.physical_erase_size,
          (int)g_flash_drv_initialized,
          (int)g_flash_drv_write_protected);
#endif
    if (!g_flash_drv_initialized)
    {
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("erase_unit exit addr=0x%08lx status=%ld",
              (unsigned long)addr, (long)FLASH_STATUS_EPERM);
#endif
        return FLASH_STATUS_EPERM;
    }
    if (g_flash_drv_write_protected)
    {
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("erase_unit exit addr=0x%08lx status=%ld",
              (unsigned long)addr, (long)FLASH_STATUS_EPERM);
#endif
        return FLASH_STATUS_EPERM;
    }

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    status = flash_drv_mock_erase_unit(addr);
#else
    flash_drv_select_active_chip();
    if (flash_drv_is_nand_type(TextureFlashType))
    {
        status = flash_drv_nand_erase_raw(raw_addr);
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("erase_unit exit addr=0x%08lx raw=0x%08lx media=nand_block status=%ld",
              (unsigned long)addr, (unsigned long)raw_addr, (long)status);
#endif
        return status;
    }

    status = flash_drv_map_state(ext_flash_sector_erase((unsigned long)raw_addr));
#endif
#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_I("erase_unit exit addr=0x%08lx raw=0x%08lx media=nor_sector status=%ld",
          (unsigned long)addr,
          (unsigned long)raw_addr,
          (long)status);
#endif
    return status;
}

/**
 * @brief Erase a range of flash.
 *
 * The actual erase range is aligned to the probed erase unit size.
 *
 * @param[in] addr Start address (byte address).
 * @param[in] len  Number of bytes to erase.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_erase(uint32_t addr, uint32_t len)
{
    uint32_t erase_addr;
    uint32_t erase_end;
    int32_t status;

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("erase enter addr=0x%08lx len=%lu unit=%lu type=%d init=%d wp=%d",
          (unsigned long)addr,
          (unsigned long)len,
          (unsigned long)g_flash_info.physical_erase_size,
          (int)TextureFlashType,
          (int)g_flash_drv_initialized,
          (int)g_flash_drv_write_protected);
#endif
    if (!g_flash_drv_initialized)
    {
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("erase exit addr=0x%08lx len=%lu status=%ld",
              (unsigned long)addr, (unsigned long)len, (long)FLASH_STATUS_EPERM);
#endif
        return FLASH_STATUS_EPERM;
    }
    if (g_flash_drv_write_protected)
    {
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("erase exit addr=0x%08lx len=%lu status=%ld",
              (unsigned long)addr, (unsigned long)len, (long)FLASH_STATUS_EPERM);
#endif
        return FLASH_STATUS_EPERM;
    }
    if (len == 0u)
    {
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("erase zero size addr=0x%08lx", (unsigned long)addr);
#endif
        return FLASH_STATUS_OK;
    }

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    status = flash_drv_mock_erase(addr, len);
#else
    erase_addr = flash_align_down(addr, g_flash_info.physical_erase_size);
    erase_end = flash_align_up(addr + len, g_flash_info.physical_erase_size);
#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_I("erase aligned start=0x%08lx end=0x%08lx unit=%lu",
          (unsigned long)erase_addr,
          (unsigned long)erase_end,
          (unsigned long)g_flash_info.physical_erase_size);
#endif
    while (erase_addr < erase_end)
    {
        status = flash_drv_erase_unit(erase_addr);
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }

        erase_addr += g_flash_info.physical_erase_size;
    }

    status = FLASH_STATUS_OK;
#endif
#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_I("erase exit addr=0x%08lx len=%lu status=%ld",
          (unsigned long)addr, (unsigned long)len, (long)status);
#endif
    return status;
}

/**
 * @brief Read unique device ID / UUID when supported.
 *
 * @param[out] uuid Destination buffer.
 * @param[in]  len  Number of bytes to read.
 *
 * @return FLASH_STATUS_OK on success; FLASH_STATUS_ENOTSUP if unsupported;
 *         otherwise a negative flash_status_t.
 */
int32_t flash_drv_read_uuid(uint8_t *uuid, uint32_t len)
{
    uint64_t uid64;
    uint32_t copy_len;
    uint32_t i;

    if (!g_flash_drv_initialized)
    {
        return FLASH_STATUS_EPERM;
    }
    if ((uuid == 0) && (len > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    return flash_drv_mock_read_uuid(uuid, len);
#else
    flash_drv_select_active_chip();
    uid64 = ext_flash_get_uid();
    if (uid64 == 0u)
    {
        return FLASH_STATUS_EIO;
    }

    copy_len = (len < 8u) ? len : 8u;
    for (i = 0u; i < copy_len; ++i)
    {
        uuid[i] = (uint8_t)(uid64 >> (i * 8u));
    }

    return FLASH_STATUS_OK;
#endif
}

/**
 * @brief Enable write protection for DRV operations (software gating + HAL).
 *
 * @param None.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_wp_set(void)
{
    int32_t status;

    if (!g_flash_drv_initialized)
    {
        return FLASH_STATUS_EPERM;
    }

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    status = flash_drv_mock_wp_set();
#else
    status = flash_drv_map_state(ext_flash_setWriteProtect());
#endif
    if (status == FLASH_STATUS_OK)
    {
        g_flash_drv_write_protected = 1u;
    }

    return status;
}

/**
 * @brief Disable write protection for DRV operations (software gating + HAL).
 *
 * @param None.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_wp_reset(void)
{
    int32_t status;

    if (!g_flash_drv_initialized)
    {
        return FLASH_STATUS_EPERM;
    }

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    status = flash_drv_mock_wp_reset();
#else
    status = flash_drv_map_state(ext_flash_clrWriteProtect());
#endif
    if (status == FLASH_STATUS_OK)
    {
        g_flash_drv_write_protected = 0u;
    }

    return status;
}

/**
 * @brief Check whether a NAND block is bad.
 *
 * @param[in] block_index Physical block index.
 * @return Nonzero when the block is bad; zero when good; negative flash_status_t on error.
 */
int32_t flash_drv_is_bad_block(uint32_t block_index)
{
#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    if (!g_flash_drv_initialized)
    {
        return FLASH_STATUS_EPERM;
    }

    return flash_drv_mock_is_bad_block(block_index);
#else
    uint8_t marker_page0[4];
    uint8_t marker_page1[4];
    int32_t status;

    if (!g_flash_drv_initialized)
    {
        return FLASH_STATUS_EPERM;
    }
    if (!flash_drv_is_nand_type(TextureFlashType))
    {
        return FLASH_STATUS_ENOTSUP;
    }

    if (block_index >= g_flash_info.block_count)
    {
        return FLASH_STATUS_EINVAL;
    }

    status = flash_drv_read_bbm_marker(block_index, 0u, marker_page0, sizeof(marker_page0));
    if (status != FLASH_STATUS_OK)
    {
        FLASH_LOG_E("is_bad_block: read marker failed blk=%lu page=0 status=%d",
              (unsigned long)block_index, (int)status);
        return status;
    }

    if ((TextureFlashType != ZB_NAND) && (g_flash_info.pages_per_block > 1u))
    {
        status = flash_drv_read_bbm_marker(block_index, 1u, marker_page1, sizeof(marker_page1));
        if (status != FLASH_STATUS_OK)
        {
            FLASH_LOG_E("is_bad_block: read marker failed blk=%lu page=1 status=%d",
                  (unsigned long)block_index, (int)status);
            return status;
        }
    }
    else
    {
        marker_page1[0] = 0xFFu;
    }

    if ((marker_page0[0] != 0xFFu) || (marker_page1[0] != 0xFFu))
    {
        FLASH_BOOT_LOG("drv bad block pba=%lu marker0=%02x marker1=%02x",
                       (unsigned long)block_index,
                       (unsigned int)marker_page0[0],
                       (unsigned int)marker_page1[0]);
        FLASH_LOG_I("is_bad pba=%lu m0=%02x m1=%02x",
                       (unsigned long)block_index,
                       (unsigned int)marker_page0[0],
                       (unsigned int)marker_page1[0]);
        return 1;
    }

    return 0;
#endif
}

int32_t flash_drv_debug_read_bbm_marker(uint32_t block_index,
                                        uint32_t page_offset,
                                        uint32_t marker_offset,
                                        uint8_t *marker,
                                        uint32_t len)
{
#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    (void)marker_offset;

    if (marker_offset != 0u)
    {
        return FLASH_STATUS_EINVAL;
    }
    if (flash_drv_mock_is_bad_block(block_index) > 0)
    {
        if ((marker == 0) || (len == 0u))
        {
            return FLASH_STATUS_EINVAL;
        }
        marker[0] = 0x00u;
        return FLASH_STATUS_OK;
    }
    if ((marker == 0) || (len == 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    memset(marker, 0xFF, len);
    return FLASH_STATUS_OK;
#else
    unsigned long addr;
    enum FlashState state;

    if (!g_flash_drv_initialized)
    {
        return FLASH_STATUS_EPERM;
    }
    if (!flash_drv_is_nand_type(TextureFlashType))
    {
        return FLASH_STATUS_ENOTSUP;
    }
    if ((marker == 0) || (len == 0u) ||
        (block_index >= g_flash_info.block_count) ||
        (page_offset >= g_flash_info.pages_per_block) ||
        ((marker_offset + len) > g_flash_info.oob_size))
    {
        return FLASH_STATUS_EINVAL;
    }

    addr = (unsigned long)(block_index * g_flash_info.block_size) +
           (unsigned long)(page_offset * g_flash_info.page_size) +
           (unsigned long)marker_offset;
    state = ext_nand_flash_read_bbm_marker(addr,
                                           (unsigned long)len,
                                           marker,
                                           TextureFlashType);
    return flash_drv_map_state(state);
#endif
}

int32_t flash_drv_debug_read_nand_cache(uint32_t row_addr,
                                        uint32_t column,
                                        uint8_t *data,
                                        uint32_t len,
                                        uint8_t *status_out)
{
#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    (void)row_addr;
    (void)column;
    (void)status_out;
    if ((data == 0) || (len == 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    memset(data, 0xFF, len);
    if (status_out != 0)
    {
        *status_out = 0u;
    }
    return FLASH_STATUS_OK;
#else
    enum FlashState state;

    if (!g_flash_drv_initialized)
    {
        return FLASH_STATUS_EPERM;
    }
    if ((TextureFlashType != ZB_NAND) || (data == 0) || (len == 0u) ||
        ((column + len) > (g_flash_info.page_size + g_flash_info.oob_size)))
    {
        return FLASH_STATUS_EINVAL;
    }

    state = qspi_zb_nand_debug_read_cache(row_addr, column, len, data, status_out);
    return flash_drv_map_state(state);
#endif
}

/**
 * @brief Mark a NAND block as bad (when supported).
 *
 * @param[in] block_index Physical block index to mark.
 * @return FLASH_STATUS_OK on success; FLASH_STATUS_ENOTSUP if not supported;
 *         otherwise a negative flash_status_t.
 */
int32_t flash_drv_mark_bad_block(uint32_t block_index)
{
    int32_t status;

    FLASH_BOOT_LOG("drv mark_bad enter pba=%lu", (unsigned long)block_index);

    if (!g_flash_drv_initialized)
    {
        FLASH_LOG_E("mark_bad not initialized pba=%lu", (unsigned long)block_index);
        return FLASH_STATUS_EPERM;
    }
    if (g_flash_drv_write_protected)
    {
        FLASH_LOG_E("mark_bad write protected pba=%lu", (unsigned long)block_index);
        return FLASH_STATUS_EPERM;
    }

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    status = flash_drv_mock_mark_bad_block(block_index);
    FLASH_BOOT_LOG("drv mark_bad mock pba=%lu status=%d", (unsigned long)block_index, (int)status);
    return status;
#else
    if (!flash_drv_is_nand_type(TextureFlashType))
    {
        FLASH_LOG_W("mark_bad not nand pba=%lu type=%d", (unsigned long)block_index, (int)TextureFlashType);
        return FLASH_STATUS_ENOTSUP;
    }
    if (block_index >= g_flash_info.block_count)
    {
        FLASH_LOG_E("mark_bad out of range pba=%lu blocks=%lu",
                       (unsigned long)block_index,
                       (unsigned long)g_flash_info.block_count);
        return FLASH_STATUS_EINVAL;
    }
    if (TextureFlashType == ZB_NAND)
    {
        status = flash_drv_map_state(qspi_zb_nand_oob_write((uint16_t)block_index, 0u, 0u, 0x00u));
        FLASH_BOOT_LOG("drv mark_bad oob pba=%lu status=%d", (unsigned long)block_index, (int)status);
        return status;
    }
    if ((TextureFlashType == GD_NAND_Q4) ||
        (TextureFlashType == GD_NAND_Q5) ||
        (TextureFlashType == GD_NAND_2Gb) ||
        (TextureFlashType == DS_NAND))
    {
        /*
         * GD-family chips keep internal ECC enabled by default; the HAL OOB
         * write temporarily disables ECC so the factory marker byte can be
         * programmed into spare[0], then restores the previous state.
         */
        status = flash_drv_map_state(qspi_gd_nand_oob_write((uint16_t)block_index, 0u, 0u, 0x00u));
        FLASH_BOOT_LOG("drv mark_bad oob pba=%lu status=%d", (unsigned long)block_index, (int)status);
        return status;
    }
    if ((TextureFlashType == WB_NAND) ||
        (TextureFlashType == WB_NAND_2Gb))
    {
        /*
         * WB-family chips keep internal ECC enabled by default; the HAL OOB
         * write temporarily disables ECC so the factory marker byte can be
         * programmed into spare[0], then restores the previous state.
         */
        status = flash_drv_map_state(qspi_wb_nand_oob_write((uint16_t)block_index, 0u, 0u, 0x00u));
        FLASH_BOOT_LOG("drv mark_bad oob pba=%lu status=%d", (unsigned long)block_index, (int)status);
        return status;
    }
    FLASH_LOG_W("mark_bad unsupported nand type=%d pba=%lu", (int)TextureFlashType, (unsigned long)block_index);
    return FLASH_STATUS_ENOTSUP;
#endif
}

/**
 * @brief Check whether a NAND page contains only erased values (0xFF).
 *
 * @param[in] page_index Physical page index.
 * @return Nonzero when page is free; zero when not free; negative flash_status_t on error.
 */
int32_t flash_drv_is_page_free(uint32_t page_index)
{
#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    if (!g_flash_drv_initialized)
    {
        return FLASH_STATUS_EPERM;
    }

    return flash_drv_mock_is_page_free(page_index);
#else
    uint8_t page_buf[256];
    uint32_t page_addr;
    uint32_t offset;
    uint32_t remaining;

    if (!g_flash_drv_initialized)
    {
        return FLASH_STATUS_EPERM;
    }
    if (!flash_drv_is_nand_type(TextureFlashType))
    {
        return FLASH_STATUS_ENOTSUP;
    }

    page_addr = page_index * g_flash_info.page_size;
    offset = 0u;
    remaining = g_flash_info.page_size;
    while (remaining > 0u)
    {
        uint32_t chunk = (remaining > sizeof(page_buf)) ? sizeof(page_buf) : remaining;
        uint32_t i;
        int32_t status = flash_drv_read(page_addr + offset, page_buf, chunk);

        if (status != FLASH_STATUS_OK)
        {
            return status;
        }

        for (i = 0u; i < chunk; ++i)
        {
            if (page_buf[i] != 0xFFu)
            {
                return 0;
            }
        }

        offset += chunk;
        remaining -= chunk;
    }

    return 1;
#endif
}

/**
 * @brief Program one NAND page.
 *
 * @param[in] page_index Physical page index.
 * @param[in] data       Source buffer (page data).
 * @param[in] len        Length to program. Must match page size.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_prog_page(uint32_t page_index, const uint8_t *data, uint32_t len)
{
    if (!g_flash_drv_initialized)
    {
        return FLASH_STATUS_EPERM;
    }
    if (g_flash_drv_write_protected)
    {
        return FLASH_STATUS_EPERM;
    }

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    return flash_drv_mock_prog_page(page_index, data, len);
#else
    if (!flash_drv_is_nand_type(TextureFlashType))
    {
        return FLASH_STATUS_ENOTSUP;
    }
    if (len != g_flash_info.page_size)
    {
        return FLASH_STATUS_EALIGN;
    }

    return flash_drv_page_write(page_index * g_flash_info.page_size, len, data);
#endif
}

/**
 * @brief Read bytes from one NAND page.
 *
 * @param[in]  page_index Physical page index.
 * @param[in]  offset     Byte offset within the page.
 * @param[out] data       Destination buffer.
 * @param[in]  len        Number of bytes to read.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_read_page(uint32_t page_index, uint32_t offset, uint8_t *data, uint32_t len)
{
    if (!g_flash_drv_initialized)
    {
        return FLASH_STATUS_EPERM;
    }

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    return flash_drv_mock_read_page(page_index, offset, data, len);
#else
    if (!flash_drv_is_nand_type(TextureFlashType))
    {
        return FLASH_STATUS_ENOTSUP;
    }
    if ((offset > g_flash_info.page_size) || ((g_flash_info.page_size - offset) < len))
    {
        return FLASH_STATUS_EINVAL;
    }

    return flash_drv_page_read((page_index * g_flash_info.page_size) + offset, len, data);
#endif
}

/**
 * @brief Copy one NAND page to another.
 *
 * @param[in] src_page_index Source page index.
 * @param[in] dst_page_index Destination page index.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_copy_page(uint32_t src_page_index, uint32_t dst_page_index)
{
    int32_t status;

    if (!g_flash_drv_initialized)
    {
        return FLASH_STATUS_EPERM;
    }
    if (g_flash_drv_write_protected)
    {
        return FLASH_STATUS_EPERM;
    }
    if (g_flash_info.page_size > CONFIG_FLASH_MAX_PAGE_SIZE)
    {
        return FLASH_STATUS_ENOMEM;
    }

    status = flash_drv_read_page(src_page_index, 0u, g_flash_drv_copy_page_buffer, g_flash_info.page_size);
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    return flash_drv_prog_page(dst_page_index, g_flash_drv_copy_page_buffer, g_flash_info.page_size);
}

/**
 * @brief Select the physical flash chip.
 *
 * This is a no-op when chip-select support is disabled.
 *
 * @param[in] id Requested flash selection.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
static int32_t flash_drv_select_chip(flash_id_t id)
{
    uint32_t selection = (uint32_t)id;

#if !CONFIG_FLASH_ENABLE_CHIP_SELECT
    if (selection != 0u)
    {
        return FLASH_STATUS_ENOTSUP;
    }
#endif

    g_flash_drv_selection = 0u;
#if CONFIG_FLASH_ENABLE_CHIP_SELECT
#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    g_flash_drv_selection = selection;
    return flash_drv_mock_select(selection);
#else

//宏控，工装支持，其他去除
#if CONFIG_FLASH_PROGRAM_FIXTURE

    if (selection == (uint32_t)FLASH_ID_1)
    {
        hw_board_ext_flash_connect();
    }
    else
    {
        hw_board_ext_flash_disconnect();
    }

    flash_adapt_delay_ms(FLASH_EXT_POWER_STABLE_MS);
    select_flash((FlashSelection)selection);
    flash_adapt_delay_ms(FLASH_CHIP_SELECT_STABLE_MS);
//
#endif
    g_flash_drv_selection = selection;
#endif
#endif

    return FLASH_STATUS_OK;
}

static void flash_drv_select_active_chip(void)
{
#if CONFIG_FLASH_ENABLE_CHIP_SELECT && !CONFIG_FLASH_ENABLE_MOCK_BACKEND
    select_flash((FlashSelection)g_flash_drv_selection);
    flash_adapt_delay_ms(FLASH_CHIP_SELECT_STABLE_MS);
#endif
}

/**
 * @brief Probe underlying flash through HAL and fill @p info.
 *
 * @param[out] info Output geometry structure.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
static int32_t flash_drv_probe(flash_info_t *info)
{
    enum FlashState state;

    memset(info, 0, sizeof(*info));

    if (g_flash_drv_selection != g_flash_drv_hw_probed_for)
    {
#if CONFIG_FLASH_ENABLE_CHIP_SELECT
        select_flash((FlashSelection)g_flash_drv_selection);
        flash_adapt_delay_ms(FLASH_CHIP_SELECT_STABLE_MS);
#endif
        state = init_texture_flash();
        if (state != FlashOK)
        {
            return flash_drv_map_state(state);
        }
        g_flash_drv_hw_probed_for = g_flash_drv_selection;
    }

#if CONFIG_FLASH_ENABLE_CHIP_SELECT
    select_flash((FlashSelection)g_flash_drv_selection);
    flash_adapt_delay_ms(FLASH_CHIP_SELECT_STABLE_MS);
#endif
    (void)qspi2_GetFlashType();

    if ((TextureFlashType == FLASH_TYPE_NULL) || (TextureFlashType >= FLASH_TYPE_END))
    {
        return FLASH_STATUS_EIO;
    }

    state = ext_flash_clrWriteProtect();
    if (state != FlashOK)
    {
        return flash_drv_map_state(state);
    }

    flash_drv_fill_info(info);
    FLASH_LOG_I("probe: type=%d name=%s jedec=0x%08lx size=%lu page=%lu block=%lu",
          (int)info->type,
          info->name,
          (unsigned long)info->jedec_id,
          (unsigned long)info->total_size,
          (unsigned long)info->page_size,
          (unsigned long)info->block_size);
    return FLASH_STATUS_OK;
}

/**
 * @brief Validate probed geometry invariants required by upper layers.
 *
 * @param[in] info Geometry to validate.
 * @return FLASH_STATUS_OK when valid; otherwise FLASH_STATUS_EINVAL/EALIGN.
 */
static int32_t flash_drv_validate_geometry(const flash_info_t *info)
{
    if ((info == 0) ||
        (info->total_size == 0u) ||
        (info->page_size == 0u) ||
        (info->block_size == 0u) ||
        (info->physical_erase_size == 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    if (((info->block_size % info->page_size) != 0u) ||
        ((info->total_size % info->block_size) != 0u))
    {
        return FLASH_STATUS_EALIGN;
    }

    return FLASH_STATUS_OK;
}

/**
 * @brief Map HAL FlashState to unified flash_status_t.
 *
 * @param[in] state HAL return state.
 * @return Unified flash_status_t value.
 */
static int32_t flash_drv_map_state(enum FlashState state)
{
    switch (state)
    {
        case FlashOK:
            return FLASH_STATUS_OK;
        case InvalidFlashType:
            return FLASH_STATUS_ENOTSUP;
        case BadBlockManageError:
            return FLASH_STATUS_EBADBLOCK;
        default:
            return FLASH_STATUS_EIO;
    }
}

/**
 * @brief Program one NAND page using the correct vendor HAL entrypoint.
 *
 * @param[in] page_addr Raw byte address of the page.
 * @param[in] len       Number of bytes to program.
 * @param[in] data      Source buffer.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
static int32_t flash_drv_page_write(uint32_t page_addr, uint32_t len, const uint8_t *data)
{
    enum FlashState state;
    uint32_t page_index;
    uint32_t pba;
    uint32_t page_in_block;

    page_index = (g_flash_info.page_size == 0u) ? 0u : (page_addr / g_flash_info.page_size);
    pba = (g_flash_info.pages_per_block == 0u) ? 0u : (page_index / g_flash_info.pages_per_block);
    page_in_block = (g_flash_info.pages_per_block == 0u) ? 0u : (page_index % g_flash_info.pages_per_block);
    if (page_in_block == 0u)
    {
        FLASH_BOOT_LOG("drv page_write block start pba=%lu page_index=%lu addr=0x%08lx len=%lu",
                       (unsigned long)pba,
                       (unsigned long)page_index,
                       (unsigned long)page_addr,
                       (unsigned long)len);
    }

    if (flash_drv_is_wb_nand_type(TextureFlashType))
    {
        /*
         * Route WB NAND page writes through the legacy HAL wrapper
         * (qspi_nand_write) instead of the raw page-level function. The
         * wrapper performs bad_block_address_remap() and IRQ protection,
         * matching the command sequence the bootloader's legacy upgrade
         * path has always used successfully. Calling qspi_nand_page_write
         * directly from this layer proved unreliable for WB_NAND_2Gb.
         */
        state = qspi_nand_write((unsigned long)page_addr,
                                (unsigned long)len,
                                (unsigned char *)data);
    }
    else if (flash_drv_is_gd_nand_type(TextureFlashType))
    {
        /*
         * Route GD NAND page writes through the legacy HAL wrapper
         * (qspi_gd_nand_write) instead of the raw page-level function.
         * Same rationale as the WB NAND branch above: the wrapper's
         * remap + IRQ-protected command sequence is the one the legacy
         * upgrade path has always used successfully.
         */
        {
            /* [DEBUG] log first 3 high-row (>128MB) GD writes */
            static uint32_t dbg_hi_cnt;
            if ((page_addr >= 0x08000000u) && (dbg_hi_cnt < 3u))
            {
                dbg_hi_cnt++;
                FLASH_LOG_I("gd high-row write addr=0x%08lx row=%lu len=%lu",
                               (unsigned long)page_addr,
                               (unsigned long)(page_addr >> 11),
                               (unsigned long)len);
            }
        }
        state = qspi_gd_nand_write((unsigned long)page_addr,
                                   (unsigned long)len,
                                   (unsigned char *)data);
    }
    else
    {
        state = ext_flash_write((unsigned long)(page_addr & FLASH_ADDR_MASK),
                                (unsigned long)len,
                                (unsigned char *)data);
    }

    if (state != FlashOK)
    {
        FLASH_LOG_E("page_write fail pba=%lu page_in_block=%lu state=%d",
                       (unsigned long)pba,
                       (unsigned long)page_in_block,
                       (int)state);
    }

    return flash_drv_map_state(state);
}

/**
 * @brief Read bytes using the correct vendor HAL entrypoint.
 *
 * @param[in]  page_addr Raw byte address.
 * @param[in]  len       Number of bytes to read.
 * @param[out] data      Destination buffer.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
static int32_t flash_drv_page_read(uint32_t page_addr, uint32_t len, uint8_t *data)
{
    enum FlashState state;

    if (flash_drv_is_wb_nand_type(TextureFlashType))
    {
        /*
         * Route WB NAND page reads through the legacy HAL wrapper
         * (qspi_nand_read) instead of the raw page-level function. See
         * the note in flash_drv_page_write() — the wrapper's command
         * sequence is the one proven to work for WB_NAND_2Gb.
         */
        state = qspi_nand_read((unsigned long)page_addr, (unsigned long)len, data);
    }
    else if (flash_drv_is_gd_nand_type(TextureFlashType))
    {
        /*
         * Route GD NAND page reads through the legacy HAL wrapper
         * (qspi_gd_nand_read) instead of the raw page-level function.
         * Same rationale as the WB NAND branch above.
         */
        state = qspi_gd_nand_read((unsigned long)page_addr, (unsigned long)len, data);
    }
    else
    {
        state = ext_flash_read((unsigned long)(page_addr & FLASH_ADDR_MASK), (unsigned long)len, data);
    }

    return flash_drv_map_state(state);
}

static int32_t flash_drv_nand_erase_raw(uint32_t addr)
{
    enum FlashState state;
    uint32_t pba;

    pba = (g_flash_info.block_size == 0u) ? 0u : (addr / g_flash_info.block_size);
    FLASH_LOG_I("drv nand erase raw pba=%lu addr=0x%08lx",
                   (unsigned long)pba,
                   (unsigned long)addr);

    if (flash_drv_is_wb_nand_type(TextureFlashType))
    {
        /*
         * Route WB NAND block erase through the legacy HAL wrapper
         * (ext_flash_erase) instead of the raw page-level function. The
         * wrapper clears the write-protect feature before erasing,
         * matching the command sequence the bootloader's legacy upgrade
         * path has always used successfully.
         */
        state = ext_flash_erase((unsigned long)addr);
    }
    else if (flash_drv_is_gd_nand_type(TextureFlashType))
    {
        /*
         * Route GD NAND block erase through the legacy HAL wrapper
         * (ext_flash_erase) instead of the raw page-level function.
         * The wrapper clears the write-protect feature before erasing,
         * matching the legacy upgrade path's command sequence.
         */
        state = ext_flash_erase((unsigned long)addr);
    }
    else
    {
        state = InvalidFlashType;
    }

    if (state != FlashOK)
    {
        FLASH_LOG_E("nand erase raw fail pba=%lu state=%d",
                       (unsigned long)pba,
                       (int)state);
    }

    return flash_drv_map_state(state);
}

/**
 * @brief Fill flash_info_t from HAL globals (type/size/geometry fields).
 *
 * @param[out] info Output geometry structure.
 * @return None.
 */
static void flash_drv_fill_info(flash_info_t *info)
{
    uint32_t block_size;
    uint32_t sector_size;

    memset(info, 0, sizeof(*info));
    info->type = flash_drv_is_nand_type(TextureFlashType) ? FLASH_TYPE_NAND : FLASH_TYPE_NOR;
    info->total_size = TextureFlashSize;
    info->page_size = (info->type == FLASH_TYPE_NAND) ? (uint32_t)NandFlashPageSize : (uint32_t)NorFlashPageSize;
    block_size = ext_get_flash_block_size();
    sector_size = ext_get_flash_sector_size();
    info->block_size = block_size;
    /* Iron rule: erase_unit is NOR sector and NAND block. If a later change
     * conflicts with this mapping, keep this mapping and fix the caller. */
    info->physical_erase_size = (info->type == FLASH_TYPE_NAND) ? block_size : sector_size;
    info->logical_erase_size  = info->physical_erase_size;
    info->block_count = info->total_size / info->block_size;
    info->pages_per_block = info->block_size / info->page_size;
    info->jedec_id = FlashJedecID;
    info->sector_size = (info->type == FLASH_TYPE_NAND) ? info->block_size : sector_size;
    info->uuid_size = 8u;

    if (info->type == FLASH_TYPE_NAND)
    {
        info->oob_size = 64u;
        info->ecc_step_size = 512u;
        info->ecc_strength = 1u;
    }
#if CONFIG_FLASH_ENABLE_NOR_FLASH
    else if (TextureFlashType == NOR256_IS25WP)
    {
        info->feature_flags = FLASH_INFO_FLAG_SUPPORTS_IS25WP;
    }
#endif

    flash_drv_fill_name(info);
    if (info->name[0] == '\0')
    {
        memcpy(info->name,
               (info->type == FLASH_TYPE_NAND) ? "NAND_FLASH" : "NOR_FLASH",
               (info->type == FLASH_TYPE_NAND) ? sizeof("NAND_FLASH") : sizeof("NOR_FLASH"));
    }
}

/**
 * @brief Fill the DRV base-parameter snapshot from the cached geometry.
 *
 * @param None.
 * @return None.
 */
static void flash_drv_fill_params(void)
{
    memset(&g_flash_drv_params, 0, sizeof(g_flash_drv_params));
    g_flash_drv_params.id = (flash_id_t)g_flash_drv_selection;
    g_flash_drv_params.type = g_flash_info.type;
    g_flash_drv_params.total_size = g_flash_info.total_size;
    g_flash_drv_params.page_size = g_flash_info.page_size;
    g_flash_drv_params.block_size = g_flash_info.block_size;
    g_flash_drv_params.erase_size = g_flash_info.physical_erase_size;
    g_flash_drv_params.block_count = g_flash_info.block_count;
    g_flash_drv_params.pages_per_block = g_flash_info.pages_per_block;
    g_flash_drv_params.jedec_id = g_flash_info.jedec_id;
    g_flash_drv_params.uuid_size = g_flash_info.uuid_size;
    if (g_flash_info.uuid_size > 0u)
    {
        memcpy(g_flash_drv_params.uuid, g_flash_info.uuid, g_flash_info.uuid_size);
    }
    memcpy(g_flash_drv_params.name, g_flash_info.name, sizeof(g_flash_drv_params.name));
}

/**
 * @brief Fill the human-readable flash name based on HAL FlashType.
 *
 * @param[in,out] info Geometry structure whose name field will be updated.
 * @return None.
 */
static void flash_drv_fill_name(flash_info_t *info)
{
    static const struct
    {
        FlashType type;
        const char *name;
    } names[] = {
        { WB_NAND, "WB_NAND" },
        { WB_NAND_2Gb, "WB_NAND_2Gb" },
        { GD_NAND_Q4, "GD_NAND_Q4" },
        { GD_NAND_Q5, "GD_NAND_Q5" },
        { GD_NAND_2Gb, "GD_NAND_2Gb" },
        { DS_NAND, "DS_NAND" },
        { ZB_NAND, "ZB_NAND" },
#if CONFIG_FLASH_ENABLE_NOR_FLASH
        { NOR, "NOR_16M" },
        { NOR256, "NOR_32M" },
        { NOR256_IS25WP, "IS25WP256" },
        { NOR512, "NOR_64M" },
        { S25FL127S, "S25FL127S" }
#endif
    };
    uint32_t i;

    for (i = 0u; i < (sizeof(names) / sizeof(names[0])); ++i)
    {
        if (names[i].type == TextureFlashType)
        {
            strncpy(info->name, names[i].name, sizeof(info->name) - 1u);
            return;
        }
    }
}

/**
 * @brief Check whether a HAL FlashType uses Winbond NAND page operations.
 *
 * @param[in] type HAL flash type.
 * @return Nonzero for Winbond NAND; otherwise zero.
 */
static int flash_drv_is_wb_nand_type(FlashType type)
{
    return (type == WB_NAND) || (type == WB_NAND_2Gb);
}

/**
 * @brief Check whether a HAL FlashType uses GD NAND page operations.
 *
 * @param[in] type HAL flash type.
 * @return Nonzero for supported GD NAND; otherwise zero.
 */
static int flash_drv_is_gd_nand_type(FlashType type)
{
    return (type == GD_NAND_Q4) ||
           (type == GD_NAND_Q5) ||
           (type == GD_NAND_2Gb) ||
           (type == DS_NAND) ||
           (type == ZB_NAND);
}

static int32_t flash_drv_read_bbm_marker(uint32_t block_index,
                                         uint32_t page_offset,
                                         uint8_t *marker,
                                         uint32_t len)
{
    unsigned long addr;
    enum FlashState state;

    if ((marker == 0) || (len == 0u) || (page_offset >= g_flash_info.pages_per_block))
    {
        return FLASH_STATUS_EINVAL;
    }

    addr = (unsigned long)(block_index * g_flash_info.block_size) +
           (unsigned long)(page_offset * g_flash_info.page_size);
    state = ext_nand_flash_read_bbm_marker(addr,
                                           (unsigned long)len,
                                           marker,
                                           TextureFlashType);
    return flash_drv_map_state(state);
}

/**
 * @brief Round a value down to an alignment boundary.
 *
 * @param[in] value Input value.
 * @param[in] align Alignment size; zero disables alignment.
 * @return Rounded-down value.
 */
/**
 * @brief Write one byte to NAND OOB (spare) area.
 *
 * @param[in] block_index Physical erase-block index.
 * @param[in] page_offset Page offset inside the block.
 * @param[in] offset      Byte offset within OOB area.
 * @param[in] data        Value to write.
 * @return FLASH_STATUS_OK on success; FLASH_STATUS_ENOTSUP if not supported;
 *         otherwise a negative flash_status_t.
 */
int32_t flash_drv_write_oob(uint32_t block_index, uint32_t page_offset,
                            uint32_t offset, uint8_t data)
{
#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    (void)block_index;
    (void)page_offset;
    (void)offset;
    (void)data;
    return FLASH_STATUS_ENOTSUP;
#else
    if (!g_flash_drv_initialized)
    {
        return FLASH_STATUS_EPERM;
    }
    if (g_flash_drv_write_protected)
    {
        return FLASH_STATUS_EPERM;
    }
    if (!flash_drv_is_nand_type(TextureFlashType))
    {
        return FLASH_STATUS_ENOTSUP;
    }
    if (block_index >= g_flash_info.block_count ||
        page_offset >= g_flash_info.pages_per_block ||
        offset >= g_flash_info.oob_size)
    {
        return FLASH_STATUS_EINVAL;
    }
    if (TextureFlashType == ZB_NAND)
    {
        return flash_drv_map_state(qspi_zb_nand_oob_write((uint16_t)block_index,
                                   (uint8_t)page_offset, (uint8_t)offset, data));
    }
    if (TextureFlashType == WB_NAND || TextureFlashType == WB_NAND_2Gb)
    {
        return flash_drv_map_state(qspi_wb_nand_oob_write((uint16_t)block_index,
                                   (uint8_t)page_offset, (uint8_t)offset, data));
    }
    if ((TextureFlashType == GD_NAND_Q4) ||
        (TextureFlashType == GD_NAND_Q5) ||
        (TextureFlashType == GD_NAND_2Gb) ||
        (TextureFlashType == DS_NAND))
    {
        return flash_drv_map_state(qspi_gd_nand_oob_write((uint16_t)block_index,
                                   (uint8_t)page_offset, (uint8_t)offset, data));
    }
    return FLASH_STATUS_ENOTSUP;
#endif
}

/**
 * @brief Read bytes from NAND OOB (spare) area.
 *
 * @param[in]  block_index Physical erase-block index.
 * @param[in]  page_offset Page offset inside the block.
 * @param[in]  offset      Byte offset within OOB area.
 * @param[out] data        Destination buffer.
 * @param[in]  len         Number of bytes to read.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_read_oob(uint32_t block_index, uint32_t page_offset,
                           uint32_t offset, uint8_t *data, uint32_t len)
{
#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    (void)block_index;
    (void)page_offset;
    if ((data == 0) || (len == 0u) || (offset != 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    if (flash_drv_mock_is_bad_block(block_index) > 0)
    {
        data[0] = 0x00u;
    }
    else
    {
        memset(data, 0xFF, len);
    }
    return FLASH_STATUS_OK;
#else
    return flash_drv_debug_read_bbm_marker(block_index, page_offset, offset, data, len);
#endif
}

static uint32_t flash_align_down(uint32_t value, uint32_t align)
{
    return (align == 0u) ? value : (value - (value % align));
}

/**
 * @brief Round a value up to an alignment boundary.
 *
 * @param[in] value Input value.
 * @param[in] align Alignment size; zero disables alignment.
 * @return Rounded-up value.
 */
static uint32_t flash_align_up(uint32_t value, uint32_t align)
{
    uint32_t remainder;

    if (align == 0u)
    {
        return value;
    }

    remainder = value % align;
    return (remainder == 0u) ? value : (value + align - remainder);
}
