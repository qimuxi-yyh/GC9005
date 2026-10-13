/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-08-27     huyt       the first version
 */
#include <rtthread.h>
#include <rtdevice.h>
#include "drv_common.h"
#include "stdbool.h"

#define DBG_TAG     "T.EYB"
#define DBG_LVL     DBG_INFO
#include <rtdbg.h>

#ifdef MIRACAST_TYPE_ERYANET
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/select.h>
#include <netdb.h>
#include <netdev.h>

#include <port_sm.h>
#include "ey_include.h"

#ifdef PKG_USING_CJSON
#include "cJSON.h"
#endif /* PKG_USING_CJSON */

int ey_bin_rx_handle(const char bin[], uint32_t len)
{
    LOG_D("handle bin len:%d\n", len);
    return 0;
}

#endif /* MIRACAST_TYPE_ERYANET */
