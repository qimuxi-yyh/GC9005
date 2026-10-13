/**
 * @file flash_if.c
 * @brief Public logical-address entry points for upper modules.
 */

#include "flash_cfg.h"

#include "flash_if.h"

#include <string.h>
#include "flash_drv.h"
#define FLASH_DBG_TAG "FlaDrv.If"
#define FLASH_DBG_LEVEL FLASH_DBG_INFO
#include "flash_boot_log.h"
#if CONFIG_FLASH_ENABLE_BBM
#include "flash_nand_bbm.h"
#endif
#if CONFIG_FLASH_ENABLE_RMW
#include "flash_rmw.h"
#endif

#ifdef CONFIG_FLASH_9005_CFG
#include "flash_adapt.h"
#endif
#ifdef CONFIG_FLASH_9002_CFG
#include "flash_compat.h"
#endif



#define FLASH_XIP_BASE 0xA0000000u

/** Top-level context containing each layer's minimal parameter snapshot. */
#if !CONFIG_FLASH_ENABLE_NOR_FLASH
#define g_flash_ctx (*(flash_context_t *)CONFIG_FLASH_HYPERRAM_IF_CONTEXT_ADDR)
#else
static flash_context_t g_flash_ctx;
#endif
static uint32_t flash_if_normalize_addr(uint32_t addr);

#if CONFIG_FLASH_ENABLE_BBM
extern uint8_t NandFlashBuffer[];

#if !CONFIG_FLASH_ENABLE_RMW
static void flash_if_fill_bbm_config(const flash_base_param_t *base, flash_nand_bbm_config_t *cfg);
static void flash_if_fill_bbm_params(const flash_base_param_t *base, flash_bbm_param_t *bbm);
#endif
static void flash_if_nand_cache_invalidate(void);
static int32_t flash_if_nand_read(uint32_t addr, uint8_t *data, uint32_t len);
static int32_t flash_if_nand_write(uint32_t addr, const uint8_t *data, uint32_t len);
static int32_t flash_if_nand_erase_range(uint32_t addr, uint32_t size);

#if !CONFIG_FLASH_ENABLE_NOR_FLASH
#define g_flash_if_nand_cache_lba (*(uint32_t *)(CONFIG_FLASH_HYPERRAM_IF_STATE_ADDR + 0x00u))
#define g_flash_if_nand_cache_valid (*(int *)(CONFIG_FLASH_HYPERRAM_IF_STATE_ADDR + 0x04u))
#else
static uint32_t g_flash_if_nand_cache_lba;
static int      g_flash_if_nand_cache_valid;
#endif
#endif

static uint32_t flash_if_normalize_addr(uint32_t addr)
{
    return (addr >= FLASH_XIP_BASE) ? (addr - FLASH_XIP_BASE) : addr;
}

/**
 * @brief Initialize the flash software library.
 *
 * @param id Physical flash chip to initialize.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_init(flash_id_t id)
{
    int32_t status;

    FLASH_LOG_D("init enter id=%d", (int)id);

    if ((id != FLASH_ID_0) && (id != FLASH_ID_1))
    {
        FLASH_LOG_E("init invalid id=%d", (int)id);
        return FLASH_STATUS_EINVAL;
    }

    memset(&g_flash_ctx, 0, sizeof(g_flash_ctx));

#if CONFIG_FLASH_ENABLE_RMW
#if CONFIG_FLASH_ENABLE_BBM
    status = flash_rmw_init(id, &g_flash_ctx.base, &g_flash_ctx.bbm, &g_flash_ctx.rmw);
#else
    status = flash_rmw_init(id, &g_flash_ctx.base, 0, &g_flash_ctx.rmw);
#endif
    if (status != FLASH_STATUS_OK)
    {
        FLASH_LOG_E("init rmw failed id=%d status=%d", (int)id, (int)status);
        return status;
    }
#if CONFIG_FLASH_ENABLE_BBM
    g_flash_ctx.ifx.logical_capacity = (g_flash_ctx.base.type == FLASH_TYPE_NAND) ?
        g_flash_ctx.bbm.logical_capacity : g_flash_ctx.base.total_size;
#else
    g_flash_ctx.ifx.logical_capacity = g_flash_ctx.base.total_size;
#endif
    g_flash_ctx.ifx.logical_erase_size = g_flash_ctx.rmw.unit_size;
#else
#if CONFIG_FLASH_ENABLE_BBM
    status = flash_drv_init(id, &g_flash_ctx.base);
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }
    if (g_flash_ctx.base.type == FLASH_TYPE_NAND)
    {
        flash_nand_bbm_config_t cfg;

        flash_if_fill_bbm_config(&g_flash_ctx.base, &cfg);
        status = flash_nand_bbm_init(&cfg);
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }
        flash_if_fill_bbm_params(&g_flash_ctx.base, &g_flash_ctx.bbm);
        g_flash_ctx.ifx.logical_capacity = g_flash_ctx.bbm.logical_capacity;
        g_flash_ctx.ifx.logical_erase_size = g_flash_ctx.base.block_size;
    }
    else
    {
        g_flash_ctx.ifx.logical_capacity = g_flash_ctx.base.total_size;
        g_flash_ctx.ifx.logical_erase_size = g_flash_ctx.base.erase_size;
    }
#else
    status = flash_drv_init(id, &g_flash_ctx.base);
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }
    /* When BBM is disabled, NAND is treated like NOR: no bad-block
     * management, logical address equals physical address directly.
     * Worn/factory-bad blocks are not remapped â€?higher layers must
     * handle failures if they attempt to use a bad block. */
    g_flash_ctx.ifx.logical_capacity = g_flash_ctx.base.total_size;
    g_flash_ctx.ifx.logical_erase_size = g_flash_ctx.base.erase_size;
#endif
#endif

    FLASH_LOG_I("init ok id=%d cap=%lu ersz=%lu rmw=%d nand=%d type=%d",
          (int)id,
          (unsigned long)g_flash_ctx.ifx.logical_capacity,
          (unsigned long)g_flash_ctx.ifx.logical_erase_size,
          (int)CONFIG_FLASH_ENABLE_RMW,
          (int)(g_flash_ctx.base.type == FLASH_TYPE_NAND),
          (int)g_flash_ctx.base.type);
    FLASH_LOG_D("init detail id=%d type=%d name=%s cap=%lu erase=%lu rmw=%d bbm=%d",
                   (int)id,
                   (int)g_flash_ctx.base.type,
                   g_flash_ctx.base.name,
                   (unsigned long)g_flash_ctx.ifx.logical_capacity,
                   (unsigned long)g_flash_ctx.ifx.logical_erase_size,
                   (int)CONFIG_FLASH_ENABLE_RMW,
                   (int)CONFIG_FLASH_ENABLE_BBM);
#if CONFIG_FLASH_ENABLE_BBM
    if (g_flash_ctx.base.type == FLASH_TYPE_NAND)
    {
        FLASH_LOG_I("bbm summary logical_blocks=%lu pool_start=%lu pool_count=%lu pool_free=%lu factory=%lu worn=%lu",
                       (unsigned long)g_flash_ctx.bbm.logical_block_count,
                       (unsigned long)g_flash_ctx.bbm.remap_pool_start,
                       (unsigned long)g_flash_ctx.bbm.remap_pool_count,
                       (unsigned long)g_flash_ctx.bbm.free_remap_count,
                       (unsigned long)g_flash_ctx.bbm.factory_bad_count,
                       (unsigned long)g_flash_ctx.bbm.worn_bad_count);
    }
#endif
    return FLASH_STATUS_OK;
}

/**
 * @brief Clear flash software state and require a fresh init before use.
 *
 * @param None.
 * @return None.
 */
void flash_deinit(void)
{
#if CONFIG_FLASH_ENABLE_RMW
    flash_rmw_deinit();
#endif
#if CONFIG_FLASH_ENABLE_BBM
    flash_if_nand_cache_invalidate();
    flash_nand_bbm_deinit();
#endif
    flash_drv_deinit();
    memset(&g_flash_ctx, 0, sizeof(g_flash_ctx));
}

/**
 * @brief Read bytes through the configured IF path.
 *
 * @param addr Logical start address.
 * @param data Destination buffer.
 * @param len Number of bytes to read.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    int32_t status;

    addr = flash_if_normalize_addr(addr);
#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("read enter addr=0x%08lx len=%lu rmw=%d nand=%d type=%d",
          (unsigned long)addr,
          (unsigned long)len,
          (int)CONFIG_FLASH_ENABLE_RMW,
          (int)(g_flash_ctx.base.type == FLASH_TYPE_NAND),
          (int)g_flash_ctx.base.type);
#endif
#if CONFIG_FLASH_ENABLE_RMW
    status = flash_rmw_read(addr, data, len);
#else
#if CONFIG_FLASH_ENABLE_BBM
    if (g_flash_ctx.base.type == FLASH_TYPE_NAND)
    {
        status = flash_if_nand_read(addr, data, len);
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_D("read exit addr=0x%08lx len=%lu status=%ld",
              (unsigned long)addr, (unsigned long)len, (long)status);
#endif
        return status;
    }
#endif

    status = flash_drv_read(addr, data, len);
#endif

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("read exit addr=0x%08lx len=%lu status=%ld",
          (unsigned long)addr, (unsigned long)len, (long)status);
#endif
    return status;
}

/**
 * @brief Write bytes through the configured IF path.
 *
 * @param addr Logical start address.
 * @param data Source buffer.
 * @param len Number of bytes to write.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    int32_t status;

    addr = flash_if_normalize_addr(addr);
#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("write enter addr=0x%08lx len=%lu rmw=%d nand=%d type=%d",
          (unsigned long)addr,
          (unsigned long)len,
          (int)CONFIG_FLASH_ENABLE_RMW,
          (int)(g_flash_ctx.base.type == FLASH_TYPE_NAND),
          (int)g_flash_ctx.base.type);
#endif
#if CONFIG_FLASH_ENABLE_RMW
    status = flash_rmw_write(addr, data, len);
#else
#if CONFIG_FLASH_ENABLE_BBM
    if (g_flash_ctx.base.type == FLASH_TYPE_NAND)
    {
        status = flash_if_nand_write(addr, data, len);
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_D("write exit addr=0x%08lx len=%lu status=%ld",
              (unsigned long)addr, (unsigned long)len, (long)status);
#endif
        return status;
    }
#endif

    status = flash_drv_write(addr, data, len);
#endif

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("write exit addr=0x%08lx len=%lu status=%ld",
          (unsigned long)addr, (unsigned long)len, (long)status);
#endif
    return status;
}

/**
 * @brief Erase one logical erase unit through the configured IF path.
 *
 * @param addr Logical address inside the erase unit.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_erase_unit(uint32_t addr)
{
    int32_t status;

    addr = flash_if_normalize_addr(addr);
#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("erase_unit enter addr=0x%08lx rmw=%d nand=%d type=%d",
          (unsigned long)addr,
          (int)CONFIG_FLASH_ENABLE_RMW,
          (int)(g_flash_ctx.base.type == FLASH_TYPE_NAND),
          (int)g_flash_ctx.base.type);
#endif
#if CONFIG_FLASH_ENABLE_RMW
    status = flash_rmw_erase_unit(addr);
#else
#if CONFIG_FLASH_ENABLE_BBM
    if (g_flash_ctx.base.type == FLASH_TYPE_NAND)
    {
        flash_if_nand_cache_invalidate();
        status = flash_nand_bbm_erase(addr / g_flash_ctx.base.block_size, 1u);
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_D("erase_unit exit addr=0x%08lx status=%ld",
              (unsigned long)addr, (long)status);
#endif
        return status;
    }
#endif

    status = flash_drv_erase_unit(addr);
#endif

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("erase_unit exit addr=0x%08lx status=%ld",
          (unsigned long)addr, (long)status);
#endif
    return status;
}

/**
 * @brief Erase a logical range through the configured IF path.
 *
 * @param addr Logical start address.
 * @param size Number of bytes requested for erase.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_erase(uint32_t addr, uint32_t size)
{
    int32_t status;

    addr = flash_if_normalize_addr(addr);
#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("erase enter addr=0x%08lx size=%lu rmw=%d nand=%d type=%d ersz=%lu",
          (unsigned long)addr,
          (unsigned long)size,
          (int)CONFIG_FLASH_ENABLE_RMW,
          (int)(g_flash_ctx.base.type == FLASH_TYPE_NAND),
          (int)g_flash_ctx.base.type,
          (unsigned long)g_flash_ctx.ifx.logical_erase_size);
#endif
#if CONFIG_FLASH_ENABLE_RMW
    status = flash_rmw_erase(addr, size);
#else
#if CONFIG_FLASH_ENABLE_BBM
    if (g_flash_ctx.base.type == FLASH_TYPE_NAND)
    {
        status = flash_if_nand_erase_range(addr, size);
#if CONFIG_FLASH_TRACE_OPS
        FLASH_LOG_D("erase exit addr=0x%08lx size=%lu status=%ld",
              (unsigned long)addr, (unsigned long)size, (long)status);
#endif
        return status;
    }
#endif

    status = flash_drv_erase(addr, size);
#endif

#if CONFIG_FLASH_TRACE_OPS
    FLASH_LOG_D("erase exit addr=0x%08lx size=%lu status=%ld",
          (unsigned long)addr, (unsigned long)size, (long)status);
#endif
    return status;
}

/**
 * @brief Erase the whole initialized logical flash device.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_chip_erase(void)
{
    const flash_context_t *params;

    params = flash_get_params();
    if (params == 0)
    {
        return FLASH_STATUS_EPERM;
    }
    if (params->ifx.logical_capacity == 0u)
    {
        return FLASH_STATUS_EINVAL;
    }

    return flash_erase(0u, params->ifx.logical_capacity);
}

/**
 * @brief Persist any deferred RMW dirty window.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_flush(void)
{
#if CONFIG_FLASH_ENABLE_RMW
    return flash_rmw_flush();
#else
    return FLASH_STATUS_OK;
#endif
}

/**
 * @brief Advance deferred RMW timers.
 *
 * @param ms Elapsed milliseconds since the previous tick.
 */
void flash_tick(uint32_t ms)
{
#if CONFIG_FLASH_ENABLE_RMW
    flash_rmw_tick(ms);
#else
    (void)ms;
#endif
}

/**
 * @brief Read UUID through the configured IF path.
 *
 * @param uuid Destination buffer.
 * @param len Maximum UUID bytes to copy.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_read_uuid(uint8_t *uuid, uint32_t len)
{
#if CONFIG_FLASH_ENABLE_RMW
    return flash_rmw_read_uuid(uuid, len);
#else
#if CONFIG_FLASH_ENABLE_BBM
    if (g_flash_ctx.base.type == FLASH_TYPE_NAND)
    {
        return flash_drv_read_uuid(uuid, len);
    }
#endif

    return flash_drv_read_uuid(uuid, len);
#endif
}

/**
 * @brief Enable write protection through the configured IF path.
 *
 * @param None.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_wp_set(void)
{
#if CONFIG_FLASH_ENABLE_RMW
    return flash_rmw_wp_set();
#else
#if CONFIG_FLASH_ENABLE_BBM
    if (g_flash_ctx.base.type == FLASH_TYPE_NAND)
    {
        return flash_drv_wp_set();
    }
#endif

    return flash_drv_wp_set();
#endif
}

/**
 * @brief Disable write protection through the configured IF path.
 *
 * @param None.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_wp_reset(void)
{
#if CONFIG_FLASH_ENABLE_RMW
    return flash_rmw_wp_reset();
#else
#if CONFIG_FLASH_ENABLE_BBM
    if (g_flash_ctx.base.type == FLASH_TYPE_NAND)
    {
        return flash_drv_wp_reset();
    }
#endif

    return flash_drv_wp_reset();
#endif
}

#if !CONFIG_FLASH_ENABLE_NOR_FLASH
#define g_flash_adapt_ops (*(flash_adapt_ops_t *)CONFIG_FLASH_HYPERRAM_ADAPT_OPS_ADDR)
#else
static flash_adapt_ops_t g_flash_adapt_ops;
#endif

void flash_adapt_register(const flash_adapt_ops_t *ops)
{
    if (ops == NULL)
    {
        g_flash_adapt_ops.delay_ms = NULL;
        g_flash_adapt_ops.vlog = NULL;
        return;
    }

    g_flash_adapt_ops = *ops;
}

void flash_adapt_delay_ms(uint32_t ms)
{
    if (g_flash_adapt_ops.delay_ms != 0)
    {
        g_flash_adapt_ops.delay_ms(ms);
        return;
    }

    //rt_thread_mdelay(ms);
}

void flash_adapt_vlog(const char *fmt, va_list args)
{
    //char log_buf[256];

    if (g_flash_adapt_ops.vlog != 0)
    {
        g_flash_adapt_ops.vlog(fmt, args);
        return;
    }

    //(void)vsnprintf(log_buf, sizeof(log_buf), fmt, args);
    //log_buf[sizeof(log_buf) - 1u] = '\0';
    //UPG_LOG("%s", log_buf);
}

void flash_adapt_log(const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    flash_adapt_vlog(fmt, args);
    va_end(args);
}

int32_t flash_if_sync_dram_cache_lut(void)
{
#if CONFIG_FLASH_DRAM_CACHE
	return flash_sync_dram_cache_lut();
#else
	return 0;
#endif
}



/**
 * @brief Get top-level flash parameter snapshot.
 */
const flash_context_t *flash_get_params(void)
{
    if (g_flash_ctx.ifx.logical_erase_size == 0u)
    {
        return 0;
    }

    return &g_flash_ctx;
}

#if CONFIG_FLASH_ENABLE_BBM
#if !CONFIG_FLASH_ENABLE_RMW
static void flash_if_fill_bbm_config(const flash_base_param_t *base, flash_nand_bbm_config_t *cfg)
{
    memset(cfg, 0, sizeof(*cfg));
    cfg->total_blocks = base->block_count;
    cfg->pages_per_block = base->pages_per_block;
    cfg->page_data_size = base->page_size;
    cfg->remap_pool_min = (uint8_t)CONFIG_FLASH_BBM_REMAP_POOL_MIN;
}

static void flash_if_fill_bbm_params(const flash_base_param_t *base, flash_bbm_param_t *bbm)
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

static void flash_if_nand_cache_invalidate(void)
{
    g_flash_if_nand_cache_valid = 0;
    g_flash_if_nand_cache_lba = 0u;
}


#if !CONFIG_FLASH_ENABLE_NOR_FLASH
static int32_t flash_if_nand_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    uint32_t block_size = g_flash_ctx.base.block_size;
    uint32_t page_size = g_flash_ctx.base.page_size;
    uint32_t pages_per_block = g_flash_ctx.base.pages_per_block;
    uint32_t logical_capacity = g_flash_ctx.bbm.logical_capacity;
    uint32_t lba;
    uint32_t offset;
    uint32_t chunk;
    uint32_t pba;
    uint32_t page_offset;
    uint32_t page_index;
    uint32_t page_chunk;
    int32_t status;

    if ((data == 0) && (len > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    if ((page_size == 0u) || (pages_per_block == 0u) || (block_size == 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    if ((len > 0u) && ((addr >= logical_capacity) || ((logical_capacity - addr) < len)))
    {
        return FLASH_STATUS_EINVAL;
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

            if (status != FLASH_STATUS_OK)
            {
                return status;
            }
            addr += chunk;
            data += chunk;
            len -= chunk;
            continue;
        }

        status = flash_nand_bbm_get_physical_block(lba, &pba);
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }

        while (chunk > 0u)
        {
            page_offset = offset % page_size;
            page_chunk = page_size - page_offset;
            if (page_chunk > chunk)
            {
                page_chunk = chunk;
            }
            page_index = (pba * pages_per_block) + (offset / page_size);

            status = flash_drv_read_page(page_index, page_offset, data, page_chunk);
            if (status != FLASH_STATUS_OK)
            {
                return status;
            }

            offset += page_chunk;
            addr += page_chunk;
            data += page_chunk;
            len -= page_chunk;
            chunk -= page_chunk;
        }
    }

    return FLASH_STATUS_OK;
}

static int32_t flash_if_nand_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    uint32_t block_size = g_flash_ctx.base.block_size;
    uint32_t page_size = g_flash_ctx.base.page_size;
    uint32_t pages_per_block = g_flash_ctx.base.pages_per_block;
    uint32_t logical_capacity = g_flash_ctx.bbm.logical_capacity;
    uint32_t lba;
    uint32_t offset;
    uint32_t chunk;
    uint32_t pba;
    uint32_t page_index;
    uint32_t page_left;
    const uint8_t *page_data;
    int32_t status;

    if ((data == 0) && (len > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    if ((page_size == 0u) || (pages_per_block == 0u) || (block_size == 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    if ((len > 0u) && ((addr >= logical_capacity) || ((logical_capacity - addr) < len)))
    {
        return FLASH_STATUS_EINVAL;
    }

    flash_if_nand_cache_invalidate();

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
            status = flash_nand_bbm_write(lba, data, 1u);
        }
        else if (((offset % page_size) == 0u) && ((chunk % page_size) == 0u))
        {
            //UART_SendData(UART0, 'D');
            //printU32(lba);
            //UART_SendData(UART0, ':');
            //printU32(offset);
            //UART_SendData(UART0, ':');
            //printU32(chunk);
            //UART_SendData(UART0, ' ');

            status = flash_nand_bbm_get_physical_block(lba, &pba);
			//UART_SendData(UART0, 'p');
			//printU32(pba);
            page_left = chunk;
            page_data = data;
            while ((status == FLASH_STATUS_OK) && (page_left > 0u))
            {
                page_index = (pba * pages_per_block) + (offset / page_size);
                status = flash_drv_prog_page(page_index, page_data, page_size);
                offset += page_size;
                page_data += page_size;
                page_left -= page_size;
            }
        }
        else
        {
            status = flash_nand_bbm_read(lba, NandFlashBuffer, 1u);
            if (status == FLASH_STATUS_OK)
            {
                memcpy(&NandFlashBuffer[offset], data, chunk);
                status = flash_nand_bbm_write(lba, NandFlashBuffer, 1u);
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
#else
static int32_t flash_if_nand_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    uint32_t block_size = g_flash_ctx.base.block_size;
    uint32_t logical_capacity = g_flash_ctx.bbm.logical_capacity;
    uint32_t lba;
    uint32_t offset;
    uint32_t chunk;
    int32_t status;

    if ((data == 0) && (len > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    if ((len > 0u) && ((addr >= logical_capacity) || ((logical_capacity - addr) < len)))
    {
        return FLASH_STATUS_EINVAL;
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
            if (!g_flash_if_nand_cache_valid || (g_flash_if_nand_cache_lba != lba))
            {
                status = flash_nand_bbm_read(lba, NandFlashBuffer, 1u);
                if (status == FLASH_STATUS_OK)
                {
                    g_flash_if_nand_cache_lba = lba;
                    g_flash_if_nand_cache_valid = 1;
                }
            }
            else
            {
                status = FLASH_STATUS_OK;
            }

            if (status == FLASH_STATUS_OK)
            {
                memcpy(data, &NandFlashBuffer[offset], chunk);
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

static int32_t flash_if_nand_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    uint32_t block_size = g_flash_ctx.base.block_size;
    uint32_t logical_capacity = g_flash_ctx.bbm.logical_capacity;
    uint32_t lba;
    uint32_t offset;
    uint32_t chunk;
    int32_t status;

    if ((data == 0) && (len > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    if ((len > 0u) && ((addr >= logical_capacity) || ((logical_capacity - addr) < len)))
    {
        return FLASH_STATUS_EINVAL;
    }

    flash_if_nand_cache_invalidate();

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
            status = flash_nand_bbm_write(lba, data, 1u);
        }
        else
        {
            status = flash_nand_bbm_read(lba, NandFlashBuffer, 1u);
            if (status == FLASH_STATUS_OK)
            {
                memcpy(&NandFlashBuffer[offset], data, chunk);
                status = flash_nand_bbm_write(lba, NandFlashBuffer, 1u);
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

#endif
static int32_t flash_if_nand_erase_range(uint32_t addr, uint32_t size)
{
    uint32_t block_size = g_flash_ctx.base.block_size;
    uint32_t logical_capacity = g_flash_ctx.bbm.logical_capacity;
    uint32_t erase_start;
    uint32_t erase_end;

    if (size == 0u)
    {
        return FLASH_STATUS_OK;
    }
    if ((addr >= logical_capacity) || ((logical_capacity - addr) < size))
    {
        return FLASH_STATUS_EINVAL;
    }

    flash_if_nand_cache_invalidate();

    erase_start = (addr / block_size) * block_size;
    erase_end = ((addr + size + block_size - 1u) / block_size) * block_size;
    return flash_nand_bbm_erase(erase_start / block_size, (erase_end - erase_start) / block_size);
}
#endif
