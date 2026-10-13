/**
  ******************************************************************************
  * @file   wifi_if.c
  * @author AIC software development team
  ******************************************************************************
*/
/**
 * @attention
 * Copyright (c) 2018-2024 AICSemi Ltd. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <rtthread.h>
#include <rtdevice.h>
//#include "bf0_hal.h"

#include "sdio_func.h"
#include "aicwf_sdio.h"
#include "osal_debug.h"
#include "wifi_cli.h"

struct rt_mmcsd_card *g_wifi_if_sdio = NULL;
struct sdio_func g_wifi_if_sdio_func0;
struct sdio_func g_wifi_if_sdio_func1;

static rt_int32_t wifi_if_sdio_probe(struct rt_mmcsd_card *card)
{
    rt_int32_t err;
    rt_uint32_t result = 0;
    uint8_t in_data;

    DBG_APP_INF("%s: card_type=%d, host_flags=0x%x\n", __func__, card->card_type, card->host->flags);

    g_wifi_if_sdio = card;
    g_wifi_if_sdio_func0.num = g_wifi_if_sdio->sdio_function[0]->num;
    g_wifi_if_sdio_func0.drv_priv = card;
    g_wifi_if_sdio_func1.num = g_wifi_if_sdio->sdio_function[1]->num;
    g_wifi_if_sdio_func1.drv_priv = card;

    aicwf_sdio_probe(&g_wifi_if_sdio_func1);

    return 0;
}

static rt_int32_t wifi_if_sdio_remove(struct rt_mmcsd_card *card)
{
    aicwf_sdio_remove(&g_wifi_if_sdio_func1);
    return 0;
}

static struct rt_sdio_device_id wifi_if_sdio_id[] = {
    #if defined(CONFIG_CHIP_AIC8800MC)
    {0, 0xc8a1, 0xc08d},
    #endif
    #if defined(CONFIG_CHIP_AIC8800M40)
    {0, 0xc8a1, 0x0082},
    #endif
};

static struct rt_sdio_driver wifi_if_sdio = {
    "aicwfsdio",
    wifi_if_sdio_probe,
    wifi_if_sdio_remove,
    wifi_if_sdio_id,
};

int wifi_if_sdio_init(void)
{
    DBG_APP_INF("%s\n", __func__);
    sdio_register_driver(&wifi_if_sdio);

    return 0;
}
//INIT_DEVICE_EXPORT(wifi_if_sdio_init);

int wifi_if_cli_start(void)
{
    return wifi_cli_init();
}
//INIT_APP_EXPORT(wifi_if_cli_start);

rt_err_t wifi_test(int argc, char** argv)
{
    int ret;
    ret = wifi_cli_handler(argc, argv);
    return ret;
}
//MSH_CMD_EXPORT(wifi_test, wifi_test);
