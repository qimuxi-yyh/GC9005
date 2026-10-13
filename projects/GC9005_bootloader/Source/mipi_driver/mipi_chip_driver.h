/*
 * Copyright (c) 2006-2020, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author          Notes
 * 2024-07-26     mazy            first version
 *
 */

#ifndef __MIPI_CHIP_DRIVER_H__
#define __MIPI_CHIP_DRIVER_H__


void MIPIChip_DriverICReset(void);
int MIPIChip_DriverICInit(void);
int MIPIChip_DriverICDeinit(void);

#endif
