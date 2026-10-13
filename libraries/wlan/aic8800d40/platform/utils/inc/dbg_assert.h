/**
 ****************************************************************************************
 *
 * @file dbg_assert.h
 *
 * @brief File containing the definitions of the assertion macros.
 *
 ****************************************************************************************
 */

#ifndef _DBG_ASSERT_H_
#define _DBG_ASSERT_H_

/**
 ****************************************************************************************
 * @defgroup ASSERT ASSERT
 * @ingroup DEBUG
 * @brief Assertion management module
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#ifdef CONFIG_PLAT_THREADX
#include "global_types.h"

/// Assertions showing a critical error that could require a full system reset
#define AIC_ASSERT_ERR(cond)  ASSERT(cond)
#endif

#ifdef  CONFIG_PLAT_RTTHREAD
#ifdef RT_USING_ULOG
#include "ulog.h"
#define AIC_ASSERT_ERR  ASSERT
#endif /* RT_USING_ULOG */
#endif /* CONFIG_PLAT_RTTHREAD */

#endif // _DBG_ASSERT_H_
