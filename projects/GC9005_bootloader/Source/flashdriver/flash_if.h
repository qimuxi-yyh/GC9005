/**
 * @file flash_if.h
 * @brief Public logical-address API exposed to upper modules.
 */

#ifndef FLASH_IF_H
#define FLASH_IF_H

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#include "flash_common.h"
#include "flash_cfg.h"

/**
 * @brief Initialize the flash software library.
 *
 * @param id Physical flash chip to initialize.
 *
 * The library chooses the internal call chain automatically:
 * - NOR: `flash_if -> flash_drv` or `flash_if -> flash_rmw -> flash_drv`
 * - NAND: `flash_if -> flash_nand_bbm` or
 *         `flash_if -> flash_rmw -> flash_nand_bbm`
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_init(flash_id_t id);

/**
 * @brief Clear flash software state and require a fresh init before use.
 *
 * After this call, `flash_get_params()` must return NULL until `flash_init()`
 * succeeds again.
 */
void flash_deinit(void);

/**
 * @brief Read data from logical byte address space.
 *
 * @param addr Logical start address.
 * @param data Destination buffer. Must be non-NULL when len is nonzero.
 * @param len Number of bytes to read.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_read(uint32_t addr, uint8_t *data, uint32_t len);

/**
 * @brief Write data into logical byte address space.
 *
 * Cross-erase-unit writes are supported. When RMW is enabled, partial updates
 * preserve unrelated data inside the affected logical erase unit.
 *
 * @param addr Logical start address.
 * @param data Source buffer. Must be non-NULL when len is nonzero.
 * @param len Number of bytes to write.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_write(uint32_t addr, const uint8_t *data, uint32_t len);

/**
 * @brief Erase one minimal logical erase unit which contains `addr`.
 *
 * Iron rule: erase_unit means NOR sector and NAND block. If any later design
 * conflicts with this rule, this rule wins.
 *
 * @param addr Any logical address inside the erase unit to erase.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_erase_unit(uint32_t addr);

/**
 * @brief Erase a logical address range.
 *
 * When RMW is disabled, non-aligned `addr` or `size` may cause the enclosing
 * logical erase units to be erased directly, which can clear data outside the
 * caller-specified range.
 *
 * @param addr Logical start address.
 * @param size Number of bytes requested for erase.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_erase(uint32_t addr, uint32_t size);

/**
 * @brief Erase the whole initialized logical flash device.
 *
 * The operation uses the currently initialized flash context and erases the
 * full logical capacity exposed by the IF layer.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_chip_erase(void);

/**
 * @brief Persist any deferred RMW dirty window.
 *
 * When RMW deferred mode is disabled or no dirty window exists, this is a
 * successful no-op.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_flush(void);

/**
 * @brief Advance deferred RMW timers.
 *
 * Callers may invoke this periodically. Immediate mode treats it as a no-op.
 *
 * @param ms Elapsed milliseconds since the previous tick.
 */
void flash_tick(uint32_t ms);

/**
 * @brief Read flash UUID into caller-provided buffer.
 *
 * @param uuid Destination buffer. Must be non-NULL when len is nonzero.
 * @param len Maximum number of UUID bytes to copy.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_read_uuid(uint8_t *uuid, uint32_t len);

/**
 * @brief Enable flash write protection.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_wp_set(void);

/**
 * @brief Disable flash write protection.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_wp_reset(void);

/**
 * @brief Get the top-level flash parameter snapshot.
 *
 * The returned pointer is owned by the library. Callers must treat it as
 * read-only.
 *
 * @return Pointer to the current context after successful init, otherwise NULL.
 */
const flash_context_t *flash_get_params(void);



typedef void (*flash_adapt_delay_ms_fn)(uint32_t ms);
typedef void (*flash_adapt_vlog_fn)(const char *fmt, va_list args);

typedef struct
{
    flash_adapt_delay_ms_fn delay_ms;
    flash_adapt_vlog_fn vlog;
} flash_adapt_ops_t;

void flash_adapt_register(const flash_adapt_ops_t *ops);
void flash_adapt_delay_ms(uint32_t ms);
void flash_adapt_log(const char *fmt, ...);
void flash_adapt_vlog(const char *fmt, va_list args);

/**
 * @brief Export current BBM remaps to the DRAM cache hardware LUT.
 *
 * @details BBM keeps a full logical-to-physical array where identity mappings
 *          mean "read the same physical block as the logical block". The DRAM
 *          cache hardware LUT only needs explicit replacement pairs, so this
 *          helper filters out identity mappings and writes only entries where
 *          `logical_to_physical[lba] != lba`.
 *
 *          The GC9005 DRAM cache LUT has 32 slots. If the software BBT contains
 *          more active remaps than the hardware can represent, this function
 *          returns FLASH_STATUS_ENOMEM instead of silently truncating the table.
 *          Truncation would let hardware read a known bad block.
 *
 *          This function is called after BBM initialization and after a BBT
 *          persist caused by runtime remapping. Keeping both call sites ensures
 *          XIP/DRAM-cache reads see the same replacement table as software BBM.
 *
 */

int32_t flash_if_sync_dram_cache_lut(void);


#endif
