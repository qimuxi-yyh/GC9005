/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-08-28     huyt       the first version
 */
#ifndef _EY_INCLUDE_H_
#define _EY_INCLUDE_H_

/* 计算方法
 *  ref: 720p(1280*720) 720p≈2.5 Mbps
 *  1024*600 ==> 720p*(1024*600)/(1280*720)=1.7 Mbps
 * */
#ifndef MIRACAST_SCREEN_WIDTH
#define MIRACAST_SCREEN_WIDTH       1024
#endif /* MIRACAST_SCREEN_WIDTH */

#ifndef MIRACAST_SCREEN_HEIGHT
#define MIRACAST_SCREEN_HEIGHT      600
#endif /* MIRACAST_SCREEN_HEIGHT */

#ifndef MIRACAST_FRAME_RATE
#define MIRACAST_FRAME_RATE         25
#endif /* MIRACAST_FRAME_RATE */

#ifndef MIRACAST_BIT_PER_SECOND
#define MIRACAST_BIT_PER_SECOND     1500000
#endif /* MIRACAST_BIT_PER_SECOND */

#ifndef MIRACAST_DATA_QUE_COUNT
#define MIRACAST_DATA_QUE_COUNT     3
#endif /* MIRACAST_DATA_QUE_COUNT */

#ifndef MIRACAST_DATA_MAX_FRAME_SIZE
#define MIRACAST_DATA_MAX_FRAME_SIZE    384*1024
#endif /* MIRACAST_DATA_MAX_FRAME_SIZE */

#ifndef MIRACAST_TCP_JSON_SIZE_MAX
#define MIRACAST_TCP_JSON_SIZE_MAX     2048
#endif /* MIRACAST_TCP_JSON_SIZE_MAX */

#ifndef MIRACAST_TCP_BIN_SIZE_MAX
#define MIRACAST_TCP_BIN_SIZE_MAX      10240
#endif /* MIRACAST_TCP_JSON_SIZE_MAX */


//0-begin  1-recv head ing  2-recv timestamp ing  3-recv h264 data ing  4-data handle ing
enum ey_recv_state
{
    EY_RECV_STATE_BEGIN = 0,
    EY_RECV_STATE_HEAD = 1,

    EY_RECV_STATE_TS = 2,
    EY_RECV_STATE_H264 = 3,

    EY_RECV_STATE_JSON = 2,
    EY_RECV_STATE_BIN = 3,

    EY_RECV_STATE_HANDLE = 4,
};

enum ey_run_state
{
    EY_RUN_STATE_RESET = 0,
    EY_RUN_STATE_ACCEPT = 1,
    EY_RUN_STATE_START = 2,
    EY_RUN_STATE_STOP = 3,
};

enum ey_op_enum
{
    EY_JSON_OP_FUNCSWITCH = 0,
};

enum ey_json_type_phone
{
    EY_JSON_TYPE_PHONE_ANSWER = 0,
    EY_JSON_TYPE_PHONE_DROP = 1,
    EY_JSON_TYPE_PHONE_DIAL = 2,
};

enum ey_json_type_music
{
    EY_JSON_TYPE_MUSIC_PLAY = 0,
    EY_JSON_TYPE_MUSIC_PAUSE = 1,
    EY_JSON_TYPE_MUSIC_PREV = 2,
    EY_JSON_TYPE_MUSIC_NEXT = 3,
};

enum ey_json_type_light
{
    EY_JSON_TYPE_LIGHT_CLOSE = 0,
    EY_JSON_TYPE_LIGHT_OPEN = 1,
};

enum ey_json_type_car
{
    EY_JSON_TYPE_CAR_MOTO = 0,
    EY_JSON_TYPE_CAR_MOTO_ELE = 1,
};

enum ey_json_type_navi
{
    EY_JSON_TYPE_NAVI_AMAP = 0,
    EY_JSON_TYPE_NAVI_MAPBOX = 1,
    EY_JSON_TYPE_NAVI_GOOGLE = 2,
};

struct ey_car_info
{
    uint64_t timestamp;
    uint32_t speed;
    uint32_t rotarySpeed;
    uint8_t waterTemp;
    uint8_t oil;
    uint16_t energy;
    struct{
        float totalMileage;
        float subMileage[2];
        float maintainMileage;
    }mileage;
    uint32_t hisEvent[6];
    uint32_t curEvent[6];
    uint32_t gear;
};



int ey_json_rx_handle(const char *json_str, uint32_t len);
int ey_json_report(int fd, enum ey_op_enum op);

int ey_bin_rx_handle(const char bin[], uint32_t len);



#endif /* _EY_INCLUDE_H_ */
