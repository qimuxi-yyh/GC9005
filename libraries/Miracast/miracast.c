/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-02-27     huyt       the first version
 */
#include <rtthread.h>
#include <rtdevice.h>

#if(defined MIRACAST_TYPE_ERYANET)
#elif(defined MIRACAST_TYPE_ECTINY)
#include <ECTiny.h>
#endif /* MIRACAST_TYPE_ERYANET */



int start_miracast(int argc, char *argv[])
{
#if(defined MIRACAST_TYPE_ERYANET)
#elif(defined MIRACAST_TYPE_ECTINY)
    EC_startMirror();
#endif /* MIRACAST_TYPE_ERYANET */
}
MSH_CMD_EXPORT(start_miracast, start miracast);

int stop_miracast(int argc, char *argv[])
{
#if(defined MIRACAST_TYPE_ERYANET)
#elif(defined MIRACAST_TYPE_ECTINY)
    EC_stopMirror();
#endif /* MIRACAST_TYPE_ERYANET */
}
MSH_CMD_EXPORT(stop_miracast, stop miracast);

