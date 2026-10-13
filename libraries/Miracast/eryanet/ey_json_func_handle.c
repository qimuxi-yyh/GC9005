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

#define DBG_TAG     "EYJ"
#define DBG_LVL     DBG_LOG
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

int ey_json_rx_handle(const char *json_str, uint32_t len)
{
#if 0
    LOG_D("handle json_str:%s, len:%d\n", json_str, len);
    cJSON *root = cJSON_Parse(json_str);
    if (!root)
    {
        const char *err = cJSON_GetErrorPtr();
        LOG_E("cJSON_Parse err: %s\n", err);
        return -1;
    }

    cJSON *fun = cJSON_GetObjectItemCaseSensitive(root, "fun");
    if (cJSON_IsString(fun) && fun->valuestring)
    {
        LOG_D("fun = %s\n", fun->valuestring);
    }



    cJSON_Delete(root);
#endif
    return 0;
}

int ey_json_report(int fd, enum ey_op_enum op)
{
#if 0
    switch (op) {
        case EY_JSON_OP_FUNCSWITCH: {
            cJSON *root = cJSON_CreateObject();
            cJSON_AddStringToObject(root, "fun", "funSwitch");
            const char *items[] = {"callLog", "addressBook", "message", "music", "weather", "recorder", "tbt", "cross", "lane", "closeDefUI", "closeTBTUI"};
            cJSON *data = cJSON_CreateStringArray(items, sizeof(items)/sizeof(items[0]));
            cJSON_AddItemToObject(root, "data", data);

            char *json_str = cJSON_Print(root);
            LOG_D("json_str:%s", json_str);
            if(send(fd, json_str, rt_strlen(json_str), 0) <= 0)
            {
                LOG_E("send error.");
            }
            /* 释放内存 */
            if(json_str != NULL)
                cJSON_free(json_str);
            if(root != NULL)
                cJSON_Delete(root);
        }break;
        default:
            break;
    }
#endif
    return 0;
}

// 3.2 only Android support
int ey_json_phone_report(int fd, enum ey_json_type_phone type, const char * const num)
{
    cJSON *root = NULL;

    root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "fun", "phone");
    cJSON_AddStringToObject(root, "type", (type == EY_JSON_TYPE_PHONE_ANSWER ? "0" : (type == EY_JSON_TYPE_PHONE_DROP ? "1" : "2")));
    cJSON_AddStringToObject(root, "num", num);
    char *json_str = cJSON_Print(root);

    LOG_D("json_str:%s", json_str);
    if(send(fd, json_str, rt_strlen(json_str), 0) <= 0)
    {
        LOG_E("send error.");
    }

    if(json_str != NULL)
        cJSON_free(json_str);
    if(root != NULL)
        cJSON_Delete(root);
}

// 3.7
int ey_json_music_report(int fd, enum ey_json_type_music type, uint32_t progress_ms)
{
    cJSON *root = NULL;

    root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "fun", "music");
    cJSON_AddStringToObject(root, "type", (type == EY_JSON_TYPE_MUSIC_PLAY ? "0" : (type == EY_JSON_TYPE_MUSIC_PAUSE ? "1" : (type == EY_JSON_TYPE_MUSIC_PREV ? "2" : "3"))));

    cJSON *data = cJSON_CreateObject();
    char progress[12];
    rt_memset(progress, 0, sizeof(progress));
    sprintf(progress, "%d", progress_ms);
    cJSON_AddStringToObject(data, "progress", progress);
    cJSON_AddItemToObject(root, "data", data);

    char *json_str = cJSON_Print(root);

    LOG_D("json_str:%s", json_str);
    if(send(fd, json_str, rt_strlen(json_str), 0) <= 0)
    {
        LOG_E("send error.");
    }

    if(json_str != NULL)
        cJSON_free(json_str);
    if(root != NULL)
        cJSON_Delete(root);
}

// 3.9
int ey_json_light_report(int fd, enum ey_json_type_light type)
{
    cJSON *root = NULL;

    root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "fun", "light");
    cJSON_AddStringToObject(root, "type", (type == EY_JSON_TYPE_LIGHT_CLOSE ? "0" : "1"));

    char *json_str = cJSON_Print(root);

    LOG_D("json_str:%s", json_str);
    if(send(fd, json_str, rt_strlen(json_str), 0) <= 0)
    {
        LOG_E("send error.");
    }

    if(json_str != NULL)
        cJSON_free(json_str);
    if(root != NULL)
        cJSON_Delete(root);
}

// 3.9
int ey_json_car_report(int fd, enum ey_json_type_car type)
{
    cJSON *root = NULL;

    root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "fun", "carType");
    cJSON_AddStringToObject(root, "type", (type == EY_JSON_TYPE_CAR_MOTO ? "c0101_o" : "c0101_e"));

    char *json_str = cJSON_Print(root);

    LOG_D("json_str:%s", json_str);
    if(send(fd, json_str, rt_strlen(json_str), 0) <= 0)
    {
        LOG_E("send error.");
    }

    if(json_str != NULL)
        cJSON_free(json_str);
    if(root != NULL)
        cJSON_Delete(root);
}

// 3.11
int ey_json_navi_report(int fd, enum ey_json_type_navi type)
{
    cJSON *root = NULL;

    root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "fun", "navi");
    cJSON_AddStringToObject(root, "type", (type == EY_JSON_TYPE_NAVI_AMAP ? "0" : (type == EY_JSON_TYPE_NAVI_MAPBOX ? "1" : "2")));

    char *json_str = cJSON_Print(root);

    LOG_D("json_str:%s", json_str);
    if(send(fd, json_str, rt_strlen(json_str), 0) <= 0)
    {
        LOG_E("send error.");
    }

    if(json_str != NULL)
        cJSON_free(json_str);
    if(root != NULL)
        cJSON_Delete(root);
}

// 3.17
int ey_json_tire_report(int fd, uint32_t front, uint32_t behind, uint32_t fmini, uint32_t fmax, uint32_t bmini, uint32_t bmax)
{
    cJSON *root = NULL;

    root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "fun", "tire");

    char value[12];
    // front
    rt_memset(value, 0, sizeof(value));
    sprintf(value, "%d", front);
    cJSON_AddStringToObject(root, "front", value);
    // behind
    rt_memset(value, 0, sizeof(value));
    sprintf(value, "%d", behind);
    cJSON_AddStringToObject(root, "behind", value);
    // fmini
    rt_memset(value, 0, sizeof(value));
    sprintf(value, "%d", fmini);
    cJSON_AddStringToObject(root, "fmini", value);
    // fmax
    rt_memset(value, 0, sizeof(value));
    sprintf(value, "%d", fmax);
    cJSON_AddStringToObject(root, "fmax", value);
    // bmini
    rt_memset(value, 0, sizeof(value));
    sprintf(value, "%d", bmini);
    cJSON_AddStringToObject(root, "bmini", value);
    // bmax
    rt_memset(value, 0, sizeof(value));
    sprintf(value, "%d", bmax);
    cJSON_AddStringToObject(root, "bmax", value);

    char *json_str = cJSON_Print(root);

    LOG_D("json_str:%s", json_str);
    if(send(fd, json_str, rt_strlen(json_str), 0) <= 0)
    {
        LOG_E("send error.");
    }

    if(json_str != NULL)
        cJSON_free(json_str);
    if(root != NULL)
        cJSON_Delete(root);
}
// 3.20
int ey_json_info_report(int fd, const struct ey_car_info *info)
{
    cJSON *root = NULL;

    root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "fun", "info");

    cJSON *data = cJSON_CreateObject();
    char value[16];

    rt_memset(value, 0, sizeof(value));
    sprintf(value, "%ld", info->timestamp);
    cJSON_AddStringToObject(data, "timestamp", value);

    rt_memset(value, 0, sizeof(value));
    sprintf(value, "%d", info->speed);
    cJSON_AddStringToObject(data, "speed", value);

    rt_memset(value, 0, sizeof(value));
    sprintf(value, "%d", info->rotarySpeed);
    cJSON_AddStringToObject(data, "rotarySpeed", value);

    rt_memset(value, 0, sizeof(value));
    sprintf(value, "%d", info->waterTemp);
    cJSON_AddStringToObject(data, "waterTemp", value);

    rt_memset(value, 0, sizeof(value));
    sprintf(value, "%d", info->oil);
    cJSON_AddStringToObject(data, "oil", value);

    rt_memset(value, 0, sizeof(value));
    sprintf(value, "%d", info->energy);
    cJSON_AddStringToObject(data, "energy", value);

    cJSON *mileage = cJSON_CreateObject();

    rt_memset(value, 0, sizeof(value));
    sprintf(value, "%f", info->mileage.totalMileage);
    cJSON_AddStringToObject(data, "totalMileage", value);

    char str_arr[2][12];
    char *items[2];
    rt_memset(str_arr, 0, sizeof(str_arr));
    rt_memset(items, 0, sizeof(items));
    for (int i = 0; i < sizeof(items)/sizeof(items[0]); ++i) {
        sprintf(str_arr[i], "%f", info->mileage.subMileage[i]);
        items[i] = str_arr[i];
    }
    cJSON *subMileage = cJSON_CreateStringArray((const char *const *)items, sizeof(items)/sizeof(items[0]));
    cJSON_AddItemToObject(mileage, "subMileage", subMileage);

    rt_memset(value, 0, sizeof(value));
    sprintf(value, "%f", info->mileage.maintainMileage);
    cJSON_AddStringToObject(mileage, "maintainMileage", value);

    cJSON_AddItemToObject(data, "mileage", mileage);

    if(info->hisEvent[0] == 0)
    {
        cJSON_AddItemToObject(root, "hisEvent", cJSON_CreateArray());
    }
    else
    {
        uint8_t index = 0;
        char str_arr2[6][12];
        char *items2[6];
        rt_memset(str_arr2, 0, sizeof(str_arr2));
        rt_memset(items2, 0, sizeof(items2));
        for (int i = 0; i < sizeof(info->hisEvent)/sizeof(info->hisEvent[0]); ++i) {
            if(info->hisEvent[i])
            {
                sprintf(str_arr2[index], "%d", info->hisEvent[i]);
                items2[index] = str_arr2[index];
            }
        }
        cJSON *hisEvent = cJSON_CreateStringArray((const char *const *)items2, index);
        cJSON_AddItemToObject(mileage, "hisEvent", hisEvent);
    }



    cJSON_AddItemToObject(root, "data", data);
}

#endif /* MIRACAST_TYPE_ERYANET */
