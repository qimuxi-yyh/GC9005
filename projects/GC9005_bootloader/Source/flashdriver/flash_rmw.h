/**
 * @file flash_rmw.h
 * @brief Logical erase-unit read-modify-write helper layer.
 *
 * Every write/erase preserves untouched bytes by reading one logical erase
 * unit, modifying the scratch buffer, erasing the unit, and writing the full
 * unit back immediately.
 */

#ifndef FLASH_RMW_H
#define FLASH_RMW_H

#include <stdint.h>
#include "flash_common.h"
#include "flash_cfg.h"

#if CONFIG_FLASH_ENABLE_RMW

/**
 * @brief Initialize the RMW scratch buffer and geometry view.
 *
 * @param id Physical flash chip to initialize through lower layers.
 * @param base_out Output DRV physical parameter snapshot.
 * @param bbm_out Output BBM parameter snapshot when BBM is enabled; required
 *        by this build when CONFIG_FLASH_ENABLE_BBM is 1.
 * @param rmw_out Output RMW-only parameter snapshot.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_rmw_init(flash_id_t id,
                       flash_base_param_t *base_out,
                       flash_bbm_param_t *bbm_out,
                       flash_rmw_param_t *rmw_out);

/**
 * @brief Clear RMW cached state and any dirty deferred window.
 *
 * @return None.
 */
void flash_rmw_deinit(void);

/**
 * @brief Read from the selected lower layer.
 *
 * @param addr Logical byte address.
 * @param data Destination buffer. Must be non-NULL when len is nonzero.
 * @param len Number of bytes to read.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_rmw_read(uint32_t addr, uint8_t *data, uint32_t len);

/**
 * @brief Write across logical erase units with data preservation.
 *
 * @param addr Logical byte address.
 * @param data Source buffer. Must be non-NULL when len is nonzero.
 * @param len Number of bytes to write.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_rmw_write(uint32_t addr, const uint8_t *data, uint32_t len);

/**
 * @brief Erase one logical erase unit.
 *
 * @param addr Any logical address inside the erase unit.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_rmw_erase_unit(uint32_t addr);

/**
 * @brief Erase a logical range while preserving non-targeted bytes when needed.
 *
 * @param addr Logical byte address.
 * @param size Number of bytes requested for erase.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_rmw_erase(uint32_t addr, uint32_t size);

/**
 * @brief Read UUID through the active lower layer.
 *
 * @param uuid Destination buffer. Must be non-NULL when len is nonzero.
 * @param len Maximum number of UUID bytes to copy.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_rmw_read_uuid(uint8_t *uuid, uint32_t len);

/**
 * @brief Enable write protection through the active lower layer.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_rmw_wp_set(void);

/**
 * @brief Disable write protection through the active lower layer.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_rmw_wp_reset(void);

/**
 * @brief Persist any deferred dirty erase-unit window.
 *
 * Immediate mode and a clean deferred cache return FLASH_STATUS_OK.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_rmw_flush(void);

/**
 * @brief Advance deferred auto-flush timing.
 *
 * @param ms Elapsed milliseconds since the previous call.
 */
void flash_rmw_tick(uint32_t ms);

#endif /* CONFIG_FLASH_ENABLE_RMW */

#endif /* FLASH_RMW_H */
