/**
 * @file flash_drv_mock.c
 * @brief Optional in-memory flash model for shell and software-only verification.
 */

#include "flash_drv_mock.h"

#include <string.h>

#include "flash_cfg.h"

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND

static uint64_t FlashUID64;

__attribute__((weak)) void set_flash_uid(uint64_t uid)
{
    FlashUID64 = uid;
}

/**
 * @brief Private process-wide RAM-backed mock flash state.
 *
 * @details This structure models a single physical flash chip in memory.
 *          The storage array holds the raw byte contents. A compact bitmap
 *          tracks bad erase blocks to validate BBM behavior at higher layers.
 */
struct flash_mock_context
{
    flash_info_t info;        /**< Mock physical geometry and identity. */
    uint8_t storage[CONFIG_FLASH_MOCK_TOTAL_SIZE]; /**< RAM array modeling flash contents. */
    uint8_t uuid[CONFIG_FLASH_MOCK_UUID_SIZE];     /**< Deterministic mock UUID bytes. */
    uint8_t bad_block_bitmap[(CONFIG_FLASH_MOCK_TOTAL_SIZE / CONFIG_FLASH_MOCK_BLOCK_SIZE + 7u) / 8u]; /**< One bit per mock block. */
    int write_protected;      /**< Nonzero when mock write/erase operations are blocked. */
    int initialized;          /**< Nonzero after storage and geometry have been initialized. */
};
typedef struct flash_mock_context flash_mock_context_t;

/** Single process-wide mock flash instance. */
#ifndef CONFIG_FLASH_MOCK_USE_DDR_STORAGE
#define CONFIG_FLASH_MOCK_USE_DDR_STORAGE 1
#endif

#if CONFIG_FLASH_MOCK_USE_DDR_STORAGE
static flash_mock_context_t g_flash_mock_context __attribute__((section(".ddr_bss")));
#else
static flash_mock_context_t g_flash_mock_context;
#endif
static int g_flash_mock_test_geometry_override;
static flash_type_t g_flash_mock_test_type_override;
static uint32_t g_flash_mock_test_page_size_override;
static uint32_t g_flash_mock_test_block_size_override;
static uint32_t g_flash_mock_test_block_count_override;

/**
 * @brief Round a value down to an alignment boundary.
 *
 * @param value Input value.
 * @param align Alignment size in bytes. When zero, no alignment is applied.
 *
 * @return The largest value <= @p value that is aligned to @p align.
 */
static uint32_t flash_mock_align_down(uint32_t value, uint32_t align);
/**
 * @brief Round a value up to an alignment boundary.
 *
 * @param value Input value.
 * @param align Alignment size in bytes. When zero, no alignment is applied.
 *
 * @return The smallest value >= @p value that is aligned to @p align.
 */
static uint32_t flash_mock_align_up(uint32_t value, uint32_t align);
/**
 * @brief Get number of mock physical erase blocks.
 *
 * @return Number of blocks in the mock backend.
 */
static uint32_t flash_mock_block_count(void);
/**
 * @brief Validate a mock physical block index.
 *
 * @param block_index Physical erase-block index.
 *
 * @return Nonzero when valid, otherwise zero.
 */
static int flash_mock_is_block_index_valid(uint32_t block_index);
/**
 * @brief Mark one mock block as bad (internal helper).
 *
 * @param block_index Physical erase-block index.
 *
 * @return None.
 */
static void flash_mock_mark_bad_block_internal(uint32_t block_index);
/**
 * @brief Query mock bad-block bitmap (internal helper).
 *
 * @param block_index Physical erase-block index.
 *
 * @return Nonzero if bad, zero if good.
 */
static int flash_mock_is_bad_block_internal(uint32_t block_index);
/**
 * @brief Validate a byte range against mock capacity.
 *
 * @param addr Start byte offset.
 * @param len Byte count.
 *
 * @return FLASH_STATUS_OK when in range, otherwise FLASH_STATUS_EINVAL.
 */
static int flash_mock_validate_range(uint32_t addr, uint32_t len);
/**
 * @brief Validate a range and reject ranges touching bad blocks.
 *
 * @param addr Start byte offset.
 * @param len Byte count.
 *
 * @return FLASH_STATUS_OK when safe, FLASH_STATUS_EBADBLOCK when range
 *         touches any bad block, or FLASH_STATUS_EINVAL for range errors.
 */
static int flash_mock_validate_block_range(uint32_t addr, uint32_t len);

/**
 * @brief Initialize the mock backend and provide the mock flash geometry.
 *
 * On first call this seeds the RAM-backed storage array, assigns a deterministic
 * UUID, and marks a configurable number of tail blocks as bad (NAND mode only).
 *
 * @param[out] info Output mock geometry. Must not be NULL.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_mock_init(flash_info_t *info)
{
    uint32_t index;
    uint32_t block_count;

    if (info == 0)
    {
        return FLASH_STATUS_EINVAL;
    }

    if (!g_flash_mock_context.initialized)
    {
        memset(&g_flash_mock_context, 0, sizeof(g_flash_mock_context));
        memset(g_flash_mock_context.storage, 0xFF, sizeof(g_flash_mock_context.storage));

        g_flash_mock_context.info.type = CONFIG_FLASH_MOCK_TYPE;
        g_flash_mock_context.info.total_size = CONFIG_FLASH_MOCK_TOTAL_SIZE;
        g_flash_mock_context.info.page_size = CONFIG_FLASH_MOCK_PAGE_SIZE;
        g_flash_mock_context.info.block_size = CONFIG_FLASH_MOCK_BLOCK_SIZE;
        g_flash_mock_context.info.physical_erase_size = CONFIG_FLASH_MOCK_BLOCK_SIZE;
        g_flash_mock_context.info.logical_erase_size = CONFIG_FLASH_MOCK_LOGICAL_ERASE_SIZE;
        g_flash_mock_context.info.uuid_size = CONFIG_FLASH_MOCK_UUID_SIZE;
        g_flash_mock_context.info.block_count = CONFIG_FLASH_MOCK_TOTAL_SIZE / CONFIG_FLASH_MOCK_BLOCK_SIZE;
        g_flash_mock_context.info.pages_per_block = CONFIG_FLASH_MOCK_BLOCK_SIZE / CONFIG_FLASH_MOCK_PAGE_SIZE;
        g_flash_mock_context.info.jedec_id = (CONFIG_FLASH_MOCK_TYPE == FLASH_TYPE_NAND) ? 0x00EFAB21u : 0x00C22018u;
        g_flash_mock_context.info.sector_size = (CONFIG_FLASH_MOCK_TYPE == FLASH_TYPE_NAND) ? CONFIG_FLASH_MOCK_BLOCK_SIZE : CONFIG_FLASH_MOCK_LOGICAL_ERASE_SIZE;
        g_flash_mock_context.info.oob_size = (CONFIG_FLASH_MOCK_TYPE == FLASH_TYPE_NAND) ? 64u : 0u;
        g_flash_mock_context.info.ecc_step_size = (CONFIG_FLASH_MOCK_TYPE == FLASH_TYPE_NAND) ? 512u : 0u;
        g_flash_mock_context.info.ecc_strength = (CONFIG_FLASH_MOCK_TYPE == FLASH_TYPE_NAND) ? 1u : 0u;

        for (index = 0u; index < CONFIG_FLASH_MOCK_UUID_SIZE; ++index)
        {
            g_flash_mock_context.uuid[index] = (uint8_t)(0xA0u + index);
            g_flash_mock_context.info.uuid[index] = g_flash_mock_context.uuid[index];
        }

        if (CONFIG_FLASH_MOCK_TYPE == FLASH_TYPE_NAND)
        {
            memcpy(g_flash_mock_context.info.name, "MockNandFlash", sizeof("MockNandFlash"));
        }
        else
        {
            memcpy(g_flash_mock_context.info.name, "MockNorFlash", sizeof("MockNorFlash"));
        }

        block_count = g_flash_mock_context.info.block_count;
        for (index = 0u; (index < CONFIG_FLASH_MOCK_BAD_BLOCK_COUNT) && (index < block_count); ++index)
        {
            flash_mock_mark_bad_block_internal((block_count - 1u) - index);
        }

        g_flash_mock_context.initialized = 1;
    }

    if (g_flash_mock_test_geometry_override)
    {
        g_flash_mock_context.info.type = g_flash_mock_test_type_override;
        if (g_flash_mock_test_page_size_override != 0u)
        {
            g_flash_mock_context.info.page_size = g_flash_mock_test_page_size_override;
        }
        if (g_flash_mock_test_block_size_override != 0u)
        {
            g_flash_mock_context.info.block_size = g_flash_mock_test_block_size_override;
            g_flash_mock_context.info.physical_erase_size = g_flash_mock_test_block_size_override;
            g_flash_mock_context.info.logical_erase_size = g_flash_mock_test_block_size_override;
            g_flash_mock_context.info.sector_size = g_flash_mock_test_block_size_override;
        }
        if (g_flash_mock_context.info.page_size != 0u)
        {
            g_flash_mock_context.info.pages_per_block =
                g_flash_mock_context.info.block_size / g_flash_mock_context.info.page_size;
        }
        if (g_flash_mock_test_block_count_override != 0u)
        {
            g_flash_mock_context.info.block_count = g_flash_mock_test_block_count_override;
        }
    }

    *info = g_flash_mock_context.info;
    return FLASH_STATUS_OK;
}

/**
 * @brief Read bytes from the RAM-backed mock flash storage.
 *
 * @param[in]  addr Start byte offset.
 * @param[out] data Destination buffer (may be NULL when @p len is 0).
 * @param[in]  len  Number of bytes to read.
 *
 * @return FLASH_STATUS_OK on success; otherwise FLASH_STATUS_EINVAL.
 */
int32_t flash_drv_mock_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    if ((data == 0) && (len > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }

    if (flash_mock_validate_range(addr, len) != FLASH_STATUS_OK)
    {
        return FLASH_STATUS_EINVAL;
    }

    if (len > 0u)
    {
        memcpy(data, &g_flash_mock_context.storage[addr], len);
    }

    return FLASH_STATUS_OK;
}

/**
 * @brief Program bytes into the RAM-backed mock flash storage.
 *
 * The mock enforces typical flash programming rule: bits may only transition
 * from 1 to 0 without an erase.
 *
 * @param[in] addr Start byte offset.
 * @param[in] data Source buffer (may be NULL when @p len is 0).
 * @param[in] len  Number of bytes to program.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_mock_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    uint32_t index;
    uint8_t original_value;
    uint8_t written_value;

    if ((data == 0) && (len > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }

    if (g_flash_mock_context.write_protected)
    {
        return FLASH_STATUS_EPERM;
    }

    if (flash_mock_validate_block_range(addr, len) != FLASH_STATUS_OK)
    {
        return FLASH_STATUS_EBADBLOCK;
    }

    for (index = 0u; index < len; ++index)
    {
        original_value = g_flash_mock_context.storage[addr + index];
        written_value = data[index];
        if ((uint8_t)(original_value & written_value) != written_value)
        {
            return FLASH_STATUS_EIO;
        }
    }

    for (index = 0u; index < len; ++index)
    {
        g_flash_mock_context.storage[addr + index] &= data[index];
    }

    return FLASH_STATUS_OK;
}

/**
 * @brief Erase one erase unit in the mock backend.
 *
 * @param[in] addr Byte offset within the erase unit to erase.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_mock_erase_unit(uint32_t addr)
{
    uint32_t unit_start;

    if (g_flash_mock_context.write_protected)
    {
        return FLASH_STATUS_EPERM;
    }

    unit_start = flash_mock_align_down(addr, g_flash_mock_context.info.physical_erase_size);
    if (flash_mock_validate_block_range(unit_start, g_flash_mock_context.info.physical_erase_size) != FLASH_STATUS_OK)
    {
        return FLASH_STATUS_EBADBLOCK;
    }

    memset(&g_flash_mock_context.storage[unit_start], 0xFF, g_flash_mock_context.info.physical_erase_size);
    return FLASH_STATUS_OK;
}

/**
 * @brief Erase a range in the mock backend.
 *
 * The range is aligned to erase-unit boundaries.
 *
 * @param[in] addr Start byte offset.
 * @param[in] len  Number of bytes to erase.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_mock_erase(uint32_t addr, uint32_t len)
{
    uint32_t erase_addr;
    uint32_t erase_end;
    int32_t status;

    if (len == 0u)
    {
        return FLASH_STATUS_OK;
    }

    erase_addr = flash_mock_align_down(addr, g_flash_mock_context.info.physical_erase_size);
    erase_end = flash_mock_align_up(addr + len, g_flash_mock_context.info.physical_erase_size);
    while (erase_addr < erase_end)
    {
        status = flash_drv_mock_erase_unit(erase_addr);
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }

        erase_addr += g_flash_mock_context.info.physical_erase_size;
    }

    return FLASH_STATUS_OK;
}

/**
 * @brief Read the deterministic mock UUID.
 *
 * @param[out] uuid Destination buffer (may be NULL when @p len is 0).
 * @param[in]  len  Number of bytes to read.
 *
 * @return FLASH_STATUS_OK on success; otherwise FLASH_STATUS_EINVAL.
 */
int32_t flash_drv_mock_read_uuid(uint8_t *uuid, uint32_t len)
{
    uint32_t copy_size;

    if ((uuid == 0) && (len > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }

    copy_size = (len < g_flash_mock_context.info.uuid_size) ? len : g_flash_mock_context.info.uuid_size;
    if (copy_size > 0u)
    {
        memcpy(uuid, g_flash_mock_context.uuid, copy_size);
    }

    return FLASH_STATUS_OK;
}

/**
 * @brief Enable mock write protection.
 *
 * @param None.
 * @return FLASH_STATUS_OK always.
 */
int32_t flash_drv_mock_wp_set(void)
{
    g_flash_mock_context.write_protected = 1;
    return FLASH_STATUS_OK;
}

/**
 * @brief Disable mock write protection.
 *
 * @param None.
 * @return FLASH_STATUS_OK always.
 */
int32_t flash_drv_mock_wp_reset(void)
{
    g_flash_mock_context.write_protected = 0;
    return FLASH_STATUS_OK;
}

/**
 * @brief Test whether a mock erase block is marked bad.
 *
 * @param[in] block_index Physical block index.
 * @return 1 if bad, 0 if good, or a negative flash_status_t on error.
 */
int32_t flash_drv_mock_is_bad_block(uint32_t block_index)
{
    if (!flash_mock_is_block_index_valid(block_index))
    {
        return FLASH_STATUS_EINVAL;
    }

    return flash_mock_is_bad_block_internal(block_index) ? 1 : 0;
}

/**
 * @brief Mark one mock erase block as bad.
 *
 * @param[in] block_index Physical block index.
 * @return FLASH_STATUS_OK on success; otherwise FLASH_STATUS_EINVAL.
 */
int32_t flash_drv_mock_mark_bad_block(uint32_t block_index)
{
    if (!flash_mock_is_block_index_valid(block_index))
    {
        return FLASH_STATUS_EINVAL;
    }

    flash_mock_mark_bad_block_internal(block_index);
    return FLASH_STATUS_OK;
}

/**
 * @brief Check whether a mock page is entirely erased (0xFF).
 *
 * @param[in] page_index Physical page index.
 * @return 1 if free, 0 if not free, or a negative flash_status_t on error.
 */
int32_t flash_drv_mock_is_page_free(uint32_t page_index)
{
    uint32_t page_addr;
    uint32_t index;

    page_addr = page_index * g_flash_mock_context.info.page_size;
    if (flash_mock_validate_range(page_addr, g_flash_mock_context.info.page_size) != FLASH_STATUS_OK)
    {
        return FLASH_STATUS_EINVAL;
    }

    for (index = 0u; index < g_flash_mock_context.info.page_size; ++index)
    {
        if (g_flash_mock_context.storage[page_addr + index] != 0xFFu)
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Program one full mock page.
 *
 * @param[in] page_index Physical page index.
 * @param[in] data       Source page buffer.
 * @param[in] len        Must equal mock page size.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_mock_prog_page(uint32_t page_index, const uint8_t *data, uint32_t len)
{
    uint32_t page_addr;

    if (len != g_flash_mock_context.info.page_size)
    {
        return FLASH_STATUS_EALIGN;
    }

    page_addr = page_index * g_flash_mock_context.info.page_size;
    return flash_drv_mock_write(page_addr, data, len);
}

/**
 * @brief Read bytes from a mock page.
 *
 * @param[in]  page_index Physical page index.
 * @param[in]  offset     Byte offset within the page.
 * @param[out] data       Destination buffer (may be NULL when @p len is 0).
 * @param[in]  len        Number of bytes to read.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
int32_t flash_drv_mock_read_page(uint32_t page_index, uint32_t offset, uint8_t *data, uint32_t len)
{
    uint32_t page_addr;

    if (offset > g_flash_mock_context.info.page_size)
    {
        return FLASH_STATUS_EINVAL;
    }

    if ((g_flash_mock_context.info.page_size - offset) < len)
    {
        return FLASH_STATUS_EINVAL;
    }

    page_addr = (page_index * g_flash_mock_context.info.page_size) + offset;
    if ((data == 0) && (len > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }

    if (flash_mock_validate_range(page_addr, len) != FLASH_STATUS_OK)
    {
        return FLASH_STATUS_EINVAL;
    }

    if (len > 0u)
    {
        memcpy(data, &g_flash_mock_context.storage[page_addr], len);
    }

    return FLASH_STATUS_OK;
}

/**
 * @brief Select mock flash chip (currently a no-op).
 *
 * @param[in] selection Chip selection value.
 * @return FLASH_STATUS_OK always.
 */
int32_t flash_drv_mock_select(uint32_t selection)
{
    (void)selection;
    return FLASH_STATUS_OK;
}

int32_t flash_drv_mock_test_reset(void)
{
    g_flash_mock_test_geometry_override = 0;
    g_flash_mock_test_type_override = CONFIG_FLASH_MOCK_TYPE;
    g_flash_mock_test_page_size_override = 0u;
    g_flash_mock_test_block_size_override = 0u;
    g_flash_mock_test_block_count_override = 0u;
    memset(&g_flash_mock_context, 0, sizeof(g_flash_mock_context));
    return FLASH_STATUS_OK;
}

int32_t flash_drv_mock_test_override_geometry(flash_type_t type, uint32_t page_size, uint32_t block_size, uint32_t block_count)
{
    g_flash_mock_test_geometry_override = 1;
    g_flash_mock_test_type_override = type;
    g_flash_mock_test_page_size_override = page_size;
    g_flash_mock_test_block_size_override = block_size;
    g_flash_mock_test_block_count_override = block_count;
    memset(&g_flash_mock_context, 0, sizeof(g_flash_mock_context));
    return FLASH_STATUS_OK;
}

int32_t flash_drv_mock_test_clear_bad_blocks(void)
{
    memset(g_flash_mock_context.bad_block_bitmap, 0, sizeof(g_flash_mock_context.bad_block_bitmap));
    return FLASH_STATUS_OK;
}

int32_t flash_drv_mock_test_poke(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((data == 0) && (len > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }

    if (flash_mock_validate_range(addr, len) != FLASH_STATUS_OK)
    {
        return FLASH_STATUS_EINVAL;
    }

    if (len > 0u)
    {
        memcpy(&g_flash_mock_context.storage[addr], data, len);
    }

    return FLASH_STATUS_OK;
}

/**
 * @brief Round a value down to an alignment boundary.
 *
 * @param[in] value Input value.
 * @param[in] align Alignment size; zero disables alignment.
 * @return Rounded-down value.
 */
static uint32_t flash_mock_align_down(uint32_t value, uint32_t align)
{
    if (align == 0u)
    {
        return value;
    }

    return value - (value % align);
}

/**
 * @brief Round a value up to an alignment boundary.
 *
 * @param[in] value Input value.
 * @param[in] align Alignment size; zero disables alignment.
 * @return Rounded-up value.
 */
static uint32_t flash_mock_align_up(uint32_t value, uint32_t align)
{
    uint32_t remainder;

    if (align == 0u)
    {
        return value;
    }

    remainder = value % align;
    if (remainder == 0u)
    {
        return value;
    }

    return value + (align - remainder);
}

/**
 * @brief Get mock physical block count.
 *
 * @param None.
 * @return Block count.
 */
static uint32_t flash_mock_block_count(void)
{
    return CONFIG_FLASH_MOCK_TOTAL_SIZE / CONFIG_FLASH_MOCK_BLOCK_SIZE;
}

/**
 * @brief Validate a mock block index.
 *
 * @param[in] block_index Block index.
 * @return Nonzero when valid; otherwise zero.
 */
static int flash_mock_is_block_index_valid(uint32_t block_index)
{
    return (block_index < flash_mock_block_count()) ? 1 : 0;
}

/**
 * @brief Mark one mock block as bad (bitmap helper).
 *
 * @param[in] block_index Block index to mark.
 * @return None.
 */
static void flash_mock_mark_bad_block_internal(uint32_t block_index)
{
    uint32_t byte_index;
    uint32_t bit_offset;

    if (!flash_mock_is_block_index_valid(block_index))
    {
        return;
    }

    byte_index = block_index / 8u;
    bit_offset = block_index % 8u;
    g_flash_mock_context.bad_block_bitmap[byte_index] |= (uint8_t)(1u << bit_offset);
}

/**
 * @brief Check whether one mock block is marked bad (bitmap helper).
 *
 * @param[in] block_index Block index to test.
 * @return Nonzero if bad; otherwise zero.
 */
static int flash_mock_is_bad_block_internal(uint32_t block_index)
{
    uint32_t byte_index;
    uint32_t bit_offset;

    if (!flash_mock_is_block_index_valid(block_index))
    {
        return 1;
    }

    byte_index = block_index / 8u;
    bit_offset = block_index % 8u;
    return ((g_flash_mock_context.bad_block_bitmap[byte_index] >> bit_offset) & 0x01u) ? 1 : 0;
}

/**
 * @brief Validate that a byte range fits within mock capacity.
 *
 * @param[in] addr Start byte offset.
 * @param[in] len  Byte count.
 * @return FLASH_STATUS_OK when in range; otherwise FLASH_STATUS_EINVAL.
 */
static int flash_mock_validate_range(uint32_t addr, uint32_t len)
{
    if ((len > 0u) && (addr >= g_flash_mock_context.info.total_size))
    {
        return FLASH_STATUS_EINVAL;
    }

    if ((len > 0u) && ((g_flash_mock_context.info.total_size - addr) < len))
    {
        return FLASH_STATUS_EINVAL;
    }

    return FLASH_STATUS_OK;
}

/**
 * @brief Validate a byte range and reject ranges that touch any bad blocks.
 *
 * @param[in] addr Start byte offset.
 * @param[in] len  Byte count.
 * @return FLASH_STATUS_OK when safe; otherwise FLASH_STATUS_EBADBLOCK/FLASH_STATUS_EINVAL.
 */
static int flash_mock_validate_block_range(uint32_t addr, uint32_t len)
{
    uint32_t start_block;
    uint32_t end_block;
    uint32_t block_index;

    if (flash_mock_validate_range(addr, len) != FLASH_STATUS_OK)
    {
        return FLASH_STATUS_EINVAL;
    }

    if (len == 0u)
    {
        return FLASH_STATUS_OK;
    }

    start_block = addr / g_flash_mock_context.info.block_size;
    end_block = (addr + len - 1u) / g_flash_mock_context.info.block_size;

    for (block_index = start_block; block_index <= end_block; ++block_index)
    {
        if (flash_mock_is_bad_block_internal(block_index))
        {
            return FLASH_STATUS_EBADBLOCK;
        }
    }

    return FLASH_STATUS_OK;
}

#endif
