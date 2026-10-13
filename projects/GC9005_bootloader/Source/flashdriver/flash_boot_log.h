/**
 * @file flash_boot_log.h
 * @brief UART log adapter for bootloader flash diagnostics.
 */

#ifndef FLASH_BOOT_LOG_H
#define FLASH_BOOT_LOG_H

#include "flash_if.h"

#ifndef FLASH_BOOT_LOG_ENABLE
#define FLASH_BOOT_LOG_ENABLE 1
#endif

/* Flash private debug levels. */
#define FLASH_DBG_ERROR   0
#define FLASH_DBG_WARNING 1
#define FLASH_DBG_INFO    2
#define FLASH_DBG_LOG     3

#ifndef FLASH_DBG_ENABLE
#define FLASH_DBG_ENABLE
#endif

#ifndef FLASH_DBG_TAG
#define FLASH_DBG_TAG     "FLASH"
#endif

#ifndef FLASH_DBG_LEVEL
#define FLASH_DBG_LEVEL   FLASH_DBG_WARNING
#endif

#ifdef FLASH_DBG_ENABLE

#if FLASH_BOOT_LOG_ENABLE
#ifdef FLASH_DBG_COLOR
#define FLASH_DBG_COLOR(n)       flash_adapt_log("\033["#n"m")
#define FLASH_DBG_LOG_HDR(lvl_name, color_n) \
    flash_adapt_log("\033["#color_n"m[FLASH][" FLASH_DBG_TAG "/" lvl_name "] ")
#define FLASH_DBG_LOG_END        flash_adapt_log("\033[0m\r\n")
#else
#define FLASH_DBG_COLOR(n)
#define FLASH_DBG_LOG_HDR(lvl_name, color_n) \
    flash_adapt_log("[FLASH][" FLASH_DBG_TAG "/" lvl_name "] ")
#define FLASH_DBG_LOG_END        flash_adapt_log("\r\n")
#endif

#define flash_dbg_log(level, fmt, ...)                         \
    if ((level) <= FLASH_DBG_LEVEL)                            \
    {                                                          \
        switch(level)                                          \
        {                                                      \
            case FLASH_DBG_ERROR:   FLASH_DBG_LOG_HDR("E", 31); break; \
            case FLASH_DBG_WARNING: FLASH_DBG_LOG_HDR("W", 33); break; \
            case FLASH_DBG_INFO:    FLASH_DBG_LOG_HDR("I", 32); break; \
            case FLASH_DBG_LOG:     FLASH_DBG_LOG_HDR("D", 0);  break; \
            default: break;                                    \
        }                                                      \
        flash_adapt_log(fmt, ##__VA_ARGS__);                   \
        FLASH_DBG_COLOR(0);                                    \
    }

#define flash_dbg_here                                          \
    if (FLASH_DBG_LEVEL >= FLASH_DBG_LOG)                       \
    {                                                          \
        flash_adapt_log("[FLASH][" FLASH_DBG_TAG "] Here %s:%d\r\n", \
                             __FUNCTION__, __LINE__);          \
    }

#define flash_dbg_log_line(lvl, color_n, fmt, ...)              \
    do                                                         \
    {                                                          \
        FLASH_DBG_LOG_HDR(lvl, color_n);                       \
        flash_adapt_log("L:%d, " fmt, __LINE__, ##__VA_ARGS__); \
        FLASH_DBG_LOG_END;                                     \
    }                                                          \
    while (0)

#define flash_dbg_raw(...) flash_adapt_log(__VA_ARGS__)
#else
#define flash_dbg_log(level, fmt, ...)
#define flash_dbg_here
#define flash_dbg_log_line(lvl, color_n, fmt, ...)
#define flash_dbg_raw(...)
#endif

#else
#define flash_dbg_log(level, fmt, ...)
#define flash_dbg_here
#define flash_dbg_log_line(lvl, color_n, fmt, ...)
#define flash_dbg_raw(...)
#endif /* FLASH_DBG_ENABLE */

#if (FLASH_DBG_LEVEL >= FLASH_DBG_LOG)
#define FLASH_LOG_D(fmt, ...) flash_dbg_log_line("D", 0, fmt, ##__VA_ARGS__)
#else
#define FLASH_LOG_D(...)
#endif

#if (FLASH_DBG_LEVEL >= FLASH_DBG_INFO)
#define FLASH_LOG_I(fmt, ...) flash_dbg_log_line("I", 32, fmt, ##__VA_ARGS__)
#else
#define FLASH_LOG_I(...)
#endif

#if (FLASH_DBG_LEVEL >= FLASH_DBG_WARNING)
#define FLASH_LOG_W(fmt, ...) flash_dbg_log_line("W", 33, fmt, ##__VA_ARGS__)
#else
#define FLASH_LOG_W(...)
#endif

#if (FLASH_DBG_LEVEL >= FLASH_DBG_ERROR)
#define FLASH_LOG_E(fmt, ...) flash_dbg_log_line("E", 31, fmt, ##__VA_ARGS__)
#else
#define FLASH_LOG_E(...)
#endif

#define FLASH_LOG_RAW(...) flash_dbg_raw(__VA_ARGS__)
#define FLASH_LOG_HEX(name, width, buf, size)

#if FLASH_BOOT_LOG_ENABLE
#define FLASH_BOOT_LOG(fmt, ...) FLASH_LOG_D(fmt, ##__VA_ARGS__)
#else
#define FLASH_BOOT_LOG(...)
#endif

#endif
