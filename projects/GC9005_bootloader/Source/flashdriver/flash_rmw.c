/**
 * @file flash_rmw.c
 * @brief Generic logical erase-unit RMW layer for both NOR and NAND paths.
 */

#include "flash_cfg.h"

#include "flash_rmw.h"

#include <string.h>
#include "flash_drv.h"
#define FLASH_DBG_TAG "FlaDrv.RMW"
#define FLASH_DBG_LEVEL FLASH_DBG_INFO
#include "flash_boot_log.h"
#if CONFIG_FLASH_ENABLE_BBM
#include "flash_nand_bbm.h"
#endif

#ifdef CONFIG_FLASH_9002_CFG
#include "flash_compat.h"
#endif

#if CONFIG_FLASH_ENABLE_RMW

/**
 * @brief Lower-layer operations used by the RMW dispatcher.
 *
 * @details RMW uses one generic helper to invoke either the NAND BBM layer or
 *          the raw DRV layer depending on the probed flash type.
 */
typedef enum
{
    FLASH_RMW_LOWER_READ = 0,    /**< Read bytes from active lower layer. */
    FLASH_RMW_LOWER_WRITE,       /**< Write bytes through active lower layer. */
    FLASH_RMW_LOWER_ERASE_UNIT,  /**< Erase one lower-layer logical unit. */
    FLASH_RMW_LOWER_READ_UUID,   /**< Read UUID through active lower layer. */
    FLASH_RMW_LOWER_WP_SET,      /**< Enable write protection below RMW. */
    FLASH_RMW_LOWER_WP_RESET     /**< Disable write protection below RMW. */
} flash_rmw_lower_op_t;

/** Scratch buffer holding one logical erase unit during RMW operations. */
#if !CONFIG_FLASH_ENABLE_NOR_FLASH
#define g_flash_rmw_buffer ((uint8_t *)CONFIG_FLASH_HYPERRAM_RMW_BUFFER_ADDR)
#else
static uint8_t g_flash_rmw_buffer[CONFIG_FLASH_RMW_BUFFER_SIZE];  /* NandFlashBlockSize = 128KB */
#endif
/** Active logical erase-unit size selected during init. */
static uint32_t g_flash_rmw_erase_size;
/** Active lower-layer media type, used to route NAND through BBM. */
static flash_type_t g_flash_rmw_type;
/** Nonzero after successful RMW init. */
static int g_flash_rmw_initialized;
/** RMW-only parameter snapshot returned upward during init. */
static flash_rmw_param_t g_flash_rmw_params;
/** Nonzero when the single deferred RMW window contains unflushed data. */
static uint8_t g_flash_rmw_dirty_valid;
/** Start address of the current deferred dirty window. */
static uint32_t g_flash_rmw_dirty_window_start;
/** Elapsed time since the current deferred dirty window was last modified. */
static uint32_t g_flash_rmw_dirty_elapsed_ms;

/**
 * @brief Clear cached RMW state and parameters.
 *
 * @param None.
 * @return None.
 */
static void flash_rmw_reset_state(void);
/**
 * @brief Round a value down to a logical erase-unit boundary.
 *
 * @param value Input value.
 * @param align Alignment size; zero disables alignment.
 * @return Aligned value.
 */
static uint32_t flash_rmw_align_down(uint32_t value, uint32_t align);
/**
 * @brief Verify that RMW has been initialized.
 *
 * @param None.
 * @return FLASH_STATUS_OK when ready, otherwise FLASH_STATUS_EPERM.
 */
static int32_t flash_rmw_check_ready(void);
/**
 * @brief Route one operation to DRV or BBM depending on active flash type.
 *
 * @param op Lower-layer operation selector.
 * @param addr Logical address for read/write/erase operations.
 * @param data Mutable buffer used by read and UUID operations.
 * @param const_data Source buffer used by write operations.
 * @param len Operation byte count.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
static int32_t flash_rmw_lower_access(flash_rmw_lower_op_t op,
                                      uint32_t addr,
                                      uint8_t *data,
                                      const uint8_t *const_data,
                                      uint32_t len);
static const char *flash_rmw_op_name(flash_rmw_lower_op_t op);
/**
 * @brief Rewrite one logical erase window with caller updates merged in.
 *
 * @param window_start Start address of the logical erase unit.
 * @param update_offset Offset inside the window to replace.
 * @param update_size Number of bytes to replace.
 * @param data Source bytes copied into the scratch window.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
static int32_t flash_rmw_rewrite_window(uint32_t window_start,
                                        uint32_t update_offset,
                                        uint32_t update_size,
                                        const uint8_t *data);
static int32_t flash_rmw_nand_read_bytes(uint32_t addr, uint8_t *data, uint32_t len);
static void flash_rmw_nand_read_cache_invalidate(void);
static int flash_rmw_window_contains(uint32_t window_start, uint32_t addr);
static int32_t flash_rmw_write_full_window(uint32_t window_start, const uint8_t *data);
static int32_t flash_rmw_load_dirty_window(uint32_t window_start,
                                           uint32_t update_offset,
                                           uint32_t update_size,
                                           const uint8_t *data);
static int32_t flash_rmw_flush_dirty_window(void);
static int32_t flash_rmw_deferred_write_window(uint32_t window_start,
                                               uint32_t update_offset,
                                               uint32_t update_size,
                                               const uint8_t *data);
static int32_t flash_rmw_read_from_dirty_window(uint32_t addr, uint8_t *data, uint32_t len);
#if CONFIG_FLASH_ENABLE_BBM
static void flash_rmw_fill_bbm_config(const flash_base_param_t *base, flash_nand_bbm_config_t *cfg);
static void flash_rmw_fill_bbm_params(const flash_base_param_t *base, flash_bbm_param_t *bbm);
static uint32_t g_flash_rmw_nand_read_cache_lba;
static int g_flash_rmw_nand_read_cache_valid;
#endif

/**
 * @brief Initialize the RMW layer and snapshot parameters for upper layers.
 *
 * RMW provides erase-window rewrite semantics for NOR devices. When BBM is
 * enabled, this initializer may route through BBM for NAND; otherwise NAND is
 * rejected.
 *
 * @param[in]  id       Flash chip selection requested by upper layers.
 * @param[out] base_out Output DRV base parameters (must not be NULL).
 * @param[out] bbm_out  Output BBM parameters when BBM is enabled (must not be NULL when used).
 * @param[out] rmw_out  Output RMW parameters (must not be NULL).
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_rmw_init(flash_id_t id,
                       flash_base_param_t *base_out,
                       flash_bbm_param_t *bbm_out,
                       flash_rmw_param_t *rmw_out)
{
    flash_bbm_param_t bbm_params;
    flash_base_param_t base_params;
    uint32_t logical_erase_size;
    int32_t status;

    FLASH_LOG_I("rmw init enter id=%d", (int)id);

    if ((base_out == 0) || (rmw_out == 0))
    {
        return FLASH_STATUS_EINVAL;
    }

    if (g_flash_rmw_initialized && g_flash_rmw_dirty_valid)
    {
        status = flash_rmw_flush_dirty_window();
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }
    }

    flash_rmw_reset_state();
    memset(&bbm_params, 0, sizeof(bbm_params));
    memset(&base_params, 0, sizeof(base_params));

#if CONFIG_FLASH_ENABLE_BBM
    if (bbm_out == 0)
    {
        return FLASH_STATUS_EINVAL;
    }

    status = flash_drv_init(id, &base_params);
    if (status != FLASH_STATUS_OK)
    {
        FLASH_LOG_E("init drv failed id=%d status=%d", (int)id, (int)status);
        return status;
    }

    FLASH_LOG_I("rmw drv ready type=%d name=%s total=%lu block=%lu page=%lu",
                   (int)base_params.type,
                   base_params.name,
                   (unsigned long)base_params.total_size,
                   (unsigned long)base_params.block_size,
                   (unsigned long)base_params.page_size);

    if (base_params.type == FLASH_TYPE_NAND)
    {
        flash_nand_bbm_config_t cfg;

        flash_rmw_fill_bbm_config(&base_params, &cfg);
        FLASH_LOG_I("rmw bbm init total_blocks=%lu pages_per_block=%lu page=%lu pool_min=%u",
                       (unsigned long)cfg.total_blocks,
                       (unsigned long)cfg.pages_per_block,
                       (unsigned long)cfg.page_data_size,
                       (unsigned int)cfg.remap_pool_min);
        status = flash_nand_bbm_init(&cfg);
        if (status != FLASH_STATUS_OK)
        {
            FLASH_LOG_E("BBM init failed id=%d status=%d", (int)id, (int)status);
            return status;
        }
        flash_rmw_fill_bbm_params(&base_params, &bbm_params);
        g_flash_rmw_type = FLASH_TYPE_NAND;
        logical_erase_size = base_params.block_size;
    }
    else
    {
        g_flash_rmw_type = base_params.type;
        logical_erase_size = base_params.erase_size;
        memset(&bbm_params, 0, sizeof(bbm_params));
    }
#else
    (void)bbm_out;
    status = flash_drv_init(id, &base_params);
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }
    if (base_params.type == FLASH_TYPE_NAND)
    {
        return FLASH_STATUS_ENOTSUP;
    }

    g_flash_rmw_type = base_params.type;
    logical_erase_size = base_params.erase_size;
#endif

    if (logical_erase_size > CONFIG_FLASH_RMW_BUFFER_SIZE)
    {
        return FLASH_STATUS_ENOMEM;
    }

    g_flash_rmw_erase_size = logical_erase_size;
    g_flash_rmw_initialized = 1;

    memset(&g_flash_rmw_params, 0, sizeof(g_flash_rmw_params));
    g_flash_rmw_params.unit_size = logical_erase_size;
    g_flash_rmw_params.buffer_size = CONFIG_FLASH_RMW_BUFFER_SIZE;
    g_flash_rmw_params.cross_unit_write_supported = 1u;
    *base_out = base_params;
#if CONFIG_FLASH_ENABLE_BBM
    *bbm_out = bbm_params;
#endif
    *rmw_out = g_flash_rmw_params;
    FLASH_LOG_I("Init erase_size=%lu buf=%lu type=%d",
          (unsigned long)g_flash_rmw_erase_size,
          (unsigned long)CONFIG_FLASH_RMW_BUFFER_SIZE,
          (int)g_flash_rmw_type);
    return FLASH_STATUS_OK;
}

/**
 * @brief Reset RMW internal state and cached parameter snapshot.
 *
 * @param None.
 * @return None.
 */
static void flash_rmw_reset_state(void)
{
    if (g_flash_rmw_dirty_valid)
    {
        FLASH_LOG_W("rmw reset with dirty data -- %lu bytes uncommitted",
                       (unsigned long)g_flash_rmw_erase_size);
    }
    g_flash_rmw_initialized = 0;
    g_flash_rmw_erase_size = 0u;
    g_flash_rmw_type = FLASH_TYPE_NOR;
    g_flash_rmw_dirty_valid = 0u;
    g_flash_rmw_dirty_window_start = 0u;
    g_flash_rmw_dirty_elapsed_ms = 0u;
#if CONFIG_FLASH_ENABLE_BBM
    flash_rmw_nand_read_cache_invalidate();
#endif
    memset(&g_flash_rmw_params, 0, sizeof(g_flash_rmw_params));
}

/**
 * @brief Clear RMW cached state and any dirty deferred window.
 *
 * @param None.
 * @return None.
 */
void flash_rmw_deinit(void)
{
    flash_rmw_reset_state();
}

/**
 * @brief Read bytes through the RMW layer.
 *
 * @param[in]  addr Start address (byte address).
 * @param[out] data Destination buffer.
 * @param[in]  len  Number of bytes to read.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_rmw_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    uint32_t window_start;
    uint32_t window_offset;
    uint32_t chunk;
    int32_t status;

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("read enter addr=0x%08lx len=%lu unit=%lu type=%d",
          (unsigned long)addr,
          (unsigned long)len,
          (unsigned long)g_flash_rmw_erase_size,
          (int)g_flash_rmw_type);
#endif
    status = flash_rmw_check_ready();
    if (status != FLASH_STATUS_OK)
    {
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("read not_ready status=%ld", (long)status);
#endif
        return status;
    }

    if ((data == 0) && (len > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }

#if (CONFIG_FLASH_RMW_MODE == CONFIG_FLASH_RMW_MODE_DEFERRED)
    /* If the read range extends beyond the dirty window, flush now.
     * A deferred flush failure inside the loop would happen after
     * earlier iterations have already memcpy'd data into the caller's
     * buffer — making the failure indistinguishable from partial
     * success.  By flushing first we guarantee the caller buffer is
     * untouched on error. */
    if (g_flash_rmw_dirty_valid)
    {
        uint32_t read_end = addr + len - 1u;
        uint32_t dirty_end = g_flash_rmw_dirty_window_start +
                             g_flash_rmw_erase_size - 1u;

        if (addr < g_flash_rmw_dirty_window_start || read_end > dirty_end)
        {
            status = flash_rmw_flush_dirty_window();
            if (status != FLASH_STATUS_OK)
            {
                return status;
            }
        }
    }
#endif

    while (len > 0u)
    {
        window_start = flash_rmw_align_down(addr, g_flash_rmw_erase_size);
        window_offset = addr - window_start;
        chunk = g_flash_rmw_erase_size - window_offset;
        if (chunk > len)
        {
            chunk = len;
        }

#if (CONFIG_FLASH_RMW_MODE == CONFIG_FLASH_RMW_MODE_DEFERRED)
        if (flash_rmw_window_contains(window_start, addr))
        {
            status = flash_rmw_read_from_dirty_window(addr, data, chunk);
        }
        else
#endif
        {
#if (CONFIG_FLASH_RMW_MODE == CONFIG_FLASH_RMW_MODE_DEFERRED)
            if (g_flash_rmw_dirty_valid)
            {
                status = flash_rmw_flush_dirty_window();
                if (status != FLASH_STATUS_OK)
                {
                    return status;
                }
            }
#endif
            status = flash_rmw_lower_access(FLASH_RMW_LOWER_READ, addr, data, 0, chunk);
        }
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }

        addr += chunk;
        data += chunk;
        len -= chunk;
    }

    status = FLASH_STATUS_OK;
#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("read exit addr=0x%08lx len=%lu status=%ld",
          (unsigned long)addr, (unsigned long)len, (long)status);
#endif
    return status;
}

/**
 * @brief Write bytes through the RMW layer.
 *
 * This splits writes across logical erase windows and rewrites each window by
 * read-modify-erase-write using the internal scratch buffer.
 *
 * @param[in] addr Start address (byte address).
 * @param[in] data Source buffer (may be NULL when @p len is 0).
 * @param[in] len  Number of bytes to write.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_rmw_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    uint32_t original_addr = addr;
    uint32_t original_len = len;
    uint32_t window_start;
    uint32_t window_offset;
    uint32_t update_size;
    int32_t status;

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("write enter addr=0x%08lx len=%lu unit=%lu type=%d",
          (unsigned long)addr,
          (unsigned long)len,
          (unsigned long)g_flash_rmw_erase_size,
          (int)g_flash_rmw_type);
#endif
    status = flash_rmw_check_ready();
    if (status != FLASH_STATUS_OK)
    {
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("write not_ready status=%ld", (long)status);
#endif
        return status;
    }

    if ((data == 0) && (len > 0u))
    {
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("write invalid addr=0x%08lx len=%lu",
              (unsigned long)addr, (unsigned long)len);
#endif
        return FLASH_STATUS_EINVAL;
    }

    while (len > 0u)
    {
        window_start = flash_rmw_align_down(addr, g_flash_rmw_erase_size);
        window_offset = addr - window_start;
        update_size = g_flash_rmw_erase_size - window_offset;
        if (update_size > len)
        {
            update_size = len;
        }

#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_D("write window start=0x%08lx offset=%lu update=%lu remaining=%lu",
              (unsigned long)window_start,
              (unsigned long)window_offset,
              (unsigned long)update_size,
              (unsigned long)len);
#endif
#if (CONFIG_FLASH_RMW_MODE == CONFIG_FLASH_RMW_MODE_DEFERRED)
        status = flash_rmw_deferred_write_window(window_start, window_offset, update_size, data);
#else
        status = flash_rmw_rewrite_window(window_start, window_offset, update_size, data);
#endif
        if (status != FLASH_STATUS_OK)
        {
#if CONFIG_FLASH_TRACE_OPS
            FLASH_LOG_I("write window failed start=0x%08lx status=%ld",
                  (unsigned long)window_start, (long)status);
#endif
            return status;
        }

        addr += update_size;
        data += update_size;
        len -= update_size;
    }

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("write exit addr=0x%08lx len=%lu status=%ld",
          (unsigned long)original_addr, (unsigned long)original_len, (long)FLASH_STATUS_OK);
#endif
    return FLASH_STATUS_OK;
}

/**
 * @brief Erase one logical erase unit that contains @p addr.
 *
 * @param[in] addr Byte address inside the logical unit.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_rmw_erase_unit(uint32_t addr)
{
    int32_t status;
    uint32_t aligned_addr;

    status = flash_rmw_check_ready();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    aligned_addr = flash_rmw_align_down(addr, g_flash_rmw_erase_size);
#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_I("erase_unit addr=0x%08lx aligned=0x%08lx unit=%lu type=%d",
          (unsigned long)addr,
          (unsigned long)aligned_addr,
          (unsigned long)g_flash_rmw_erase_size,
          (int)g_flash_rmw_type);
#endif
#if (CONFIG_FLASH_RMW_MODE == CONFIG_FLASH_RMW_MODE_DEFERRED)
    if (flash_rmw_window_contains(aligned_addr, aligned_addr))
    {
        g_flash_rmw_dirty_valid = 0u;
        g_flash_rmw_dirty_elapsed_ms = 0u;
        flash_rmw_nand_read_cache_invalidate();
    }
    else
    {
        status = flash_rmw_flush_dirty_window();
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }
    }
#endif
    status = flash_rmw_lower_access(FLASH_RMW_LOWER_ERASE_UNIT,
                                    aligned_addr,
                                    0,
                                    0,
                                    0u);
#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_I("erase_unit exit aligned=0x%08lx status=%ld",
          (unsigned long)aligned_addr, (long)status);
#endif
    return status;
}

/**
 * @brief Erase a range through the RMW layer.
 *
 * @param[in] addr Start address (byte address).
 * @param[in] size Number of bytes to erase.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_rmw_erase(uint32_t addr, uint32_t size)
{
    uint32_t erase_start;
    uint32_t erase_end;
    uint32_t window_start;
    uint32_t clear_offset;
    uint32_t clear_size;
    int32_t status;

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_I("erase enter addr=0x%08lx size=%lu unit=%lu type=%d",
          (unsigned long)addr,
          (unsigned long)size,
          (unsigned long)g_flash_rmw_erase_size,
          (int)g_flash_rmw_type);
#endif
    status = flash_rmw_check_ready();
    if (status != FLASH_STATUS_OK)
    {
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("erase not_ready status=%ld", (long)status);
#endif
        return status;
    }

    if (size == 0u)
    {
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("erase zero size addr=0x%08lx", (unsigned long)addr);
#endif
        return FLASH_STATUS_OK;
    }

    erase_start = addr;
    erase_end = addr + size;
    window_start = flash_rmw_align_down(erase_start, g_flash_rmw_erase_size);

    while (window_start < erase_end)
    {
        clear_offset = 0u;
        clear_size = g_flash_rmw_erase_size;

        if (window_start < erase_start)
        {
            clear_offset = erase_start - window_start;
            clear_size = g_flash_rmw_erase_size - clear_offset;
        }

        if ((window_start + clear_offset + clear_size) > erase_end)
        {
            clear_size = erase_end - (window_start + clear_offset);
        }

#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("erase window start=0x%08lx clear_offset=%lu clear_size=%lu erase_end=0x%08lx",
              (unsigned long)window_start,
              (unsigned long)clear_offset,
              (unsigned long)clear_size,
              (unsigned long)erase_end);
#endif
        if ((clear_offset == 0u) && (clear_size == g_flash_rmw_erase_size))
        {
#if (CONFIG_FLASH_RMW_MODE == CONFIG_FLASH_RMW_MODE_DEFERRED)
            if (flash_rmw_window_contains(window_start, window_start))
            {
                g_flash_rmw_dirty_valid = 0u;
                g_flash_rmw_dirty_elapsed_ms = 0u;
                flash_rmw_nand_read_cache_invalidate();
            }
            else
            {
                status = flash_rmw_flush_dirty_window();
                if (status != FLASH_STATUS_OK)
                {
                    return status;
                }
            }
#endif
            status = flash_rmw_lower_access(FLASH_RMW_LOWER_ERASE_UNIT, window_start, 0, 0, 0u);
            if (status != FLASH_STATUS_OK)
            {
                return status;
            }

            window_start += g_flash_rmw_erase_size;
            continue;
        }

#if (CONFIG_FLASH_RMW_MODE == CONFIG_FLASH_RMW_MODE_DEFERRED)
        if (flash_rmw_window_contains(window_start, window_start))
        {
            memset(&g_flash_rmw_buffer[clear_offset], 0xFF, clear_size);
            g_flash_rmw_dirty_elapsed_ms = 0u;
            window_start += g_flash_rmw_erase_size;
            continue;
        }

        status = flash_rmw_flush_dirty_window();
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }
#endif
        status = flash_rmw_lower_access(FLASH_RMW_LOWER_READ,
                                        window_start,
                                        g_flash_rmw_buffer,
                                        0,
                                        g_flash_rmw_erase_size);
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }

        memset(&g_flash_rmw_buffer[clear_offset], 0xFF, clear_size);

        status = flash_rmw_lower_access(FLASH_RMW_LOWER_ERASE_UNIT, window_start, 0, 0, 0u);
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }

        status = flash_rmw_lower_access(FLASH_RMW_LOWER_WRITE,
                                        window_start,
                                        0,
                                        g_flash_rmw_buffer,
                                        g_flash_rmw_erase_size);
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }

        window_start += g_flash_rmw_erase_size;
    }

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_I("erase exit addr=0x%08lx size=%lu status=%ld",
          (unsigned long)addr, (unsigned long)size, (long)FLASH_STATUS_OK);
#endif
    return FLASH_STATUS_OK;
}

/**
 * @brief Read UUID/unique ID through the RMW layer.
 *
 * @param[out] uuid Destination buffer.
 * @param[in]  len  Number of bytes to read.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_rmw_read_uuid(uint8_t *uuid, uint32_t len)
{
    int32_t status;

    status = flash_rmw_check_ready();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    if ((uuid == 0) && (len > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }

    return flash_rmw_lower_access(FLASH_RMW_LOWER_READ_UUID, 0u, uuid, 0, len);
}

/**
 * @brief Enable write protection through the RMW lower layer.
 *
 * @param None.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_rmw_wp_set(void)
{
    int32_t status;

    status = flash_rmw_check_ready();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

#if (CONFIG_FLASH_RMW_MODE == CONFIG_FLASH_RMW_MODE_DEFERRED)
    status = flash_rmw_flush_dirty_window();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }
#endif
    return flash_rmw_lower_access(FLASH_RMW_LOWER_WP_SET, 0u, 0, 0, 0u);
}

/**
 * @brief Disable write protection through the RMW lower layer.
 *
 * @param None.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_rmw_wp_reset(void)
{
    int32_t status;

    status = flash_rmw_check_ready();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    return flash_rmw_lower_access(FLASH_RMW_LOWER_WP_RESET, 0u, 0, 0, 0u);
}

/**
 * @brief Persist the current deferred dirty window.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_rmw_flush(void)
{
    int32_t status;

    status = flash_rmw_check_ready();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    return flash_rmw_flush_dirty_window();
}

/**
 * @brief Advance deferred auto-flush timing.
 *
 * @param ms Elapsed milliseconds since the previous call.
 */
void flash_rmw_tick(uint32_t ms)
{
#if (CONFIG_FLASH_RMW_MODE == CONFIG_FLASH_RMW_MODE_DEFERRED)
    if (!g_flash_rmw_initialized || !g_flash_rmw_dirty_valid)
    {
        return;
    }

    if ((CONFIG_FLASH_RMW_AUTO_FLUSH_MS == 0u) ||
        (g_flash_rmw_dirty_elapsed_ms >= CONFIG_FLASH_RMW_AUTO_FLUSH_MS) ||
        ((CONFIG_FLASH_RMW_AUTO_FLUSH_MS - g_flash_rmw_dirty_elapsed_ms) <= ms))
    {
        (void)flash_rmw_flush_dirty_window();
    }
    else
    {
        g_flash_rmw_dirty_elapsed_ms += ms;
    }
#else
    (void)ms;
#endif
}

/**
 * @brief Round a value down to an alignment boundary.
 *
 * @param[in] value Input value.
 * @param[in] align Alignment size; zero disables alignment.
 * @return Rounded-down value.
 */
static uint32_t flash_rmw_align_down(uint32_t value, uint32_t align)
{
    if (align == 0u)
    {
        return value;
    }

    return value - (value % align);
}

/**
 * @brief Verify RMW layer has been initialized.
 *
 * @param None.
 * @return FLASH_STATUS_OK when ready; otherwise FLASH_STATUS_EPERM.
 */
static int32_t flash_rmw_check_ready(void)
{
    if (!g_flash_rmw_initialized)
    {
        return FLASH_STATUS_EPERM;
    }

    return FLASH_STATUS_OK;
}

static int32_t flash_rmw_lower_access(flash_rmw_lower_op_t op,
                                      uint32_t addr,
                                      uint8_t *data,
                                      const uint8_t *const_data,
                                      uint32_t len)
{
    int32_t status;

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("lower enter op=%s addr=0x%08lx len=%lu type=%d",
          flash_rmw_op_name(op),
          (unsigned long)addr,
          (unsigned long)len,
          (int)g_flash_rmw_type);
#endif
    switch (op)
    {
    case FLASH_RMW_LOWER_READ:
#if CONFIG_FLASH_ENABLE_BBM
        if (g_flash_rmw_type == FLASH_TYPE_NAND)
        {
            status = flash_rmw_nand_read_bytes(addr, data, len);
            break;
        }
#endif
        status = flash_drv_read(addr, data, len);
        break;

    case FLASH_RMW_LOWER_WRITE:
#if CONFIG_FLASH_ENABLE_BBM
        if (g_flash_rmw_type == FLASH_TYPE_NAND)
        {
            if ((len % g_flash_rmw_erase_size) != 0u)
            {
                status = FLASH_STATUS_EALIGN;
                break;
            }
            flash_rmw_nand_read_cache_invalidate();
            FLASH_LOG_I("rmw lower write addr=0x%08lx lba=%lu count=%lu len=%lu",
                           (unsigned long)addr,
                           (unsigned long)(addr / g_flash_rmw_erase_size),
                           (unsigned long)(len / g_flash_rmw_erase_size),
                           (unsigned long)len);
            status = flash_nand_bbm_write(addr / g_flash_rmw_erase_size,
                                          const_data,
                                          len / g_flash_rmw_erase_size);
            break;
        }
#endif
        status = flash_drv_write(addr, const_data, len);
        break;

    case FLASH_RMW_LOWER_ERASE_UNIT:
#if CONFIG_FLASH_ENABLE_BBM
        if (g_flash_rmw_type == FLASH_TYPE_NAND)
        {
            if ((addr % g_flash_rmw_erase_size) != 0u)
            {
                status = FLASH_STATUS_EALIGN;
                break;
            }
            flash_rmw_nand_read_cache_invalidate();
            FLASH_LOG_I("rmw lower erase addr=0x%08lx lba=%lu unit=%lu",
                           (unsigned long)addr,
                           (unsigned long)(addr / g_flash_rmw_erase_size),
                           (unsigned long)g_flash_rmw_erase_size);
            status = flash_nand_bbm_erase(addr / g_flash_rmw_erase_size, 1u);
            break;
        }
#endif
        status = flash_drv_erase_unit(addr);
        break;

    case FLASH_RMW_LOWER_READ_UUID:
#if CONFIG_FLASH_ENABLE_BBM
        if (g_flash_rmw_type == FLASH_TYPE_NAND)
        {
            status = flash_drv_read_uuid(data, len);
            break;
        }
#endif
        status = flash_drv_read_uuid(data, len);
        break;

    case FLASH_RMW_LOWER_WP_SET:
#if CONFIG_FLASH_ENABLE_BBM
        if (g_flash_rmw_type == FLASH_TYPE_NAND)
        {
            status = flash_drv_wp_set();
            break;
        }
#endif
        status = flash_drv_wp_set();
        break;

    case FLASH_RMW_LOWER_WP_RESET:
#if CONFIG_FLASH_ENABLE_BBM
        if (g_flash_rmw_type == FLASH_TYPE_NAND)
        {
            status = flash_drv_wp_reset();
            break;
        }
#endif
        status = flash_drv_wp_reset();
        break;

    default:
        status = FLASH_STATUS_EINVAL;
        break;
    }

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("lower exit op=%s addr=0x%08lx len=%lu status=%ld",
          flash_rmw_op_name(op),
          (unsigned long)addr,
          (unsigned long)len,
          (long)status);
#endif
    return status;
}

static const char *flash_rmw_op_name(flash_rmw_lower_op_t op)
{
    switch (op)
    {
    case FLASH_RMW_LOWER_READ:
        return "read";
    case FLASH_RMW_LOWER_WRITE:
        return "write";
    case FLASH_RMW_LOWER_ERASE_UNIT:
        return "erase_unit";
    case FLASH_RMW_LOWER_READ_UUID:
        return "read_uuid";
    case FLASH_RMW_LOWER_WP_SET:
        return "wp_set";
    case FLASH_RMW_LOWER_WP_RESET:
        return "wp_reset";
    default:
        return "unknown";
    }
}

static int32_t flash_rmw_nand_read_bytes(uint32_t addr, uint8_t *data, uint32_t len)
{
    uint32_t block_size = g_flash_rmw_erase_size;
    uint32_t lba;
    uint32_t offset;
    uint32_t chunk;
    int32_t status;

    if ((data == 0) && (len > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    if (len == 0u)
    {
        return FLASH_STATUS_OK;
    }

    while (len > 0u)
    {
        lba = addr / block_size;
        offset = addr % block_size;
        chunk = block_size - offset;
        if (chunk > len)
        {
            chunk = len;
        }

        if ((offset == 0u) && (chunk == block_size))
        {
            status = flash_nand_bbm_read(lba, data, 1u);
        }
        else
        {
            if (!g_flash_rmw_nand_read_cache_valid ||
                (g_flash_rmw_nand_read_cache_lba != lba))
            {
                status = flash_nand_bbm_read(lba, g_flash_rmw_buffer, 1u);
                if (status == FLASH_STATUS_OK)
                {
                    g_flash_rmw_nand_read_cache_lba = lba;
                    g_flash_rmw_nand_read_cache_valid = 1;
                }
            }
            else
            {
                status = FLASH_STATUS_OK;
            }

            if (status == FLASH_STATUS_OK)
            {
                memcpy(data, &g_flash_rmw_buffer[offset], chunk);
            }
        }
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }

        addr += chunk;
        data += chunk;
        len -= chunk;
    }

    return FLASH_STATUS_OK;
}

static void flash_rmw_nand_read_cache_invalidate(void)
{
#if CONFIG_FLASH_ENABLE_BBM
    g_flash_rmw_nand_read_cache_valid = 0;
    g_flash_rmw_nand_read_cache_lba = 0u;
#endif
}

static int flash_rmw_window_contains(uint32_t window_start, uint32_t addr)
{
    (void)addr;
    return (g_flash_rmw_dirty_valid &&
            (g_flash_rmw_dirty_window_start == window_start));
}

static int32_t flash_rmw_write_full_window(uint32_t window_start, const uint8_t *data)
{
    int32_t status;

    status = flash_rmw_lower_access(FLASH_RMW_LOWER_ERASE_UNIT, window_start, 0, 0, 0u);
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    return flash_rmw_lower_access(FLASH_RMW_LOWER_WRITE,
                                  window_start,
                                  0,
                                  data,
                                  g_flash_rmw_erase_size);
}

static int32_t flash_rmw_load_dirty_window(uint32_t window_start,
                                           uint32_t update_offset,
                                           uint32_t update_size,
                                           const uint8_t *data)
{
    int32_t status;

    status = flash_rmw_lower_access(FLASH_RMW_LOWER_READ,
                                    window_start,
                                    g_flash_rmw_buffer,
                                    0,
                                    g_flash_rmw_erase_size);
    flash_rmw_nand_read_cache_invalidate();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    if (update_size > 0u)
    {
        memcpy(&g_flash_rmw_buffer[update_offset], data, update_size);
    }

    g_flash_rmw_dirty_valid = 1u;
    g_flash_rmw_dirty_window_start = window_start;
    g_flash_rmw_dirty_elapsed_ms = 0u;
    return FLASH_STATUS_OK;
}

static int32_t flash_rmw_flush_dirty_window(void)
{
    int32_t status;

    if (!g_flash_rmw_dirty_valid)
    {
        return FLASH_STATUS_OK;
    }

    status = flash_rmw_write_full_window(g_flash_rmw_dirty_window_start,
                                         g_flash_rmw_buffer);
    if (status == FLASH_STATUS_OK)
    {
        g_flash_rmw_dirty_valid = 0u;
        g_flash_rmw_dirty_elapsed_ms = 0u;
    }

    return status;
}

static int32_t flash_rmw_deferred_write_window(uint32_t window_start,
                                               uint32_t update_offset,
                                               uint32_t update_size,
                                               const uint8_t *data)
{
    int32_t status;

    if (flash_rmw_window_contains(window_start, window_start))
    {
        if (update_size > 0u)
        {
            memcpy(&g_flash_rmw_buffer[update_offset], data, update_size);
        }
        g_flash_rmw_dirty_elapsed_ms = 0u;
        if ((update_offset == 0u) && (update_size == g_flash_rmw_erase_size))
        {
            return flash_rmw_flush_dirty_window();
        }
        return FLASH_STATUS_OK;
    }

    status = flash_rmw_flush_dirty_window();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    if ((update_offset == 0u) && (update_size == g_flash_rmw_erase_size))
    {
        return flash_rmw_write_full_window(window_start, data);
    }

    return flash_rmw_load_dirty_window(window_start, update_offset, update_size, data);
}

static int32_t flash_rmw_read_from_dirty_window(uint32_t addr, uint8_t *data, uint32_t len)
{
    uint32_t offset;

    if (!g_flash_rmw_dirty_valid)
    {
        return FLASH_STATUS_EINVAL;
    }

    offset = addr - g_flash_rmw_dirty_window_start;
    if ((offset > g_flash_rmw_erase_size) || ((g_flash_rmw_erase_size - offset) < len))
    {
        return FLASH_STATUS_EINVAL;
    }

    memcpy(data, &g_flash_rmw_buffer[offset], len);
    return FLASH_STATUS_OK;
}

static int32_t flash_rmw_rewrite_window(uint32_t window_start,
                                        uint32_t update_offset,
                                        uint32_t update_size,
                                        const uint8_t *data)
{
    int32_t status;

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_I("rewrite enter window=0x%08lx offset=%lu update=%lu unit=%lu",
          (unsigned long)window_start,
          (unsigned long)update_offset,
          (unsigned long)update_size,
          (unsigned long)g_flash_rmw_erase_size);
#endif
    if ((update_offset == 0u) && (update_size == g_flash_rmw_erase_size))
    {
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("rewrite full-window skip lower read window=0x%08lx",
              (unsigned long)window_start);
#endif
        return flash_rmw_write_full_window(window_start, data);
    }

    status = flash_rmw_lower_access(FLASH_RMW_LOWER_READ,
                                    window_start,
                                    g_flash_rmw_buffer,
                                    0,
                                    g_flash_rmw_erase_size);
    flash_rmw_nand_read_cache_invalidate();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    if (update_size > 0u)
    {
        memcpy(&g_flash_rmw_buffer[update_offset], data, update_size);
    }

    status = flash_rmw_lower_access(FLASH_RMW_LOWER_ERASE_UNIT, window_start, 0, 0, 0u);
    if (status != FLASH_STATUS_OK)
    {
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_I("rewrite erase failed window=0x%08lx status=%ld",
              (unsigned long)window_start, (long)status);
#endif
        return status;
    }

    status = flash_rmw_lower_access(FLASH_RMW_LOWER_WRITE,
                                    window_start,
                                    0,
                                    g_flash_rmw_buffer,
                                    g_flash_rmw_erase_size);
#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_I("rewrite exit window=0x%08lx status=%ld",
          (unsigned long)window_start, (long)status);
#endif
    return status;
}

#if CONFIG_FLASH_ENABLE_BBM
static void flash_rmw_fill_bbm_config(const flash_base_param_t *base, flash_nand_bbm_config_t *cfg)
{
    memset(cfg, 0, sizeof(*cfg));
    cfg->total_blocks = base->block_count;
    cfg->pages_per_block = base->pages_per_block;
    cfg->page_data_size = base->page_size;
    cfg->remap_pool_min = (uint8_t)CONFIG_FLASH_BBM_REMAP_POOL_MIN;
}

static void flash_rmw_fill_bbm_params(const flash_base_param_t *base, flash_bbm_param_t *bbm)
{
    flash_nand_bbm_debug_t debug;

    memset(bbm, 0, sizeof(*bbm));
    memset(&debug, 0, sizeof(debug));
    flash_nand_bbm_get_debug(&debug);
    bbm->logical_block_count = flash_nand_bbm_get_capacity();
    bbm->logical_capacity = bbm->logical_block_count * base->block_size;
    bbm->remap_pool_start = debug.pool_start;
    bbm->remap_pool_count = debug.pool_size;
    bbm->free_remap_count = debug.pool_free_count;
    bbm->factory_bad_count = debug.factory_bad_count;
    bbm->worn_bad_count = debug.worn_bad_count;
}
#endif

#endif /* CONFIG_FLASH_ENABLE_RMW */
