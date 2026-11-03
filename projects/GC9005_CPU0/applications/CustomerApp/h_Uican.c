#include "h_Uican.h"
#include "h_can.h"

/*==========================================================
 * 1. UI 寄存器、业务状态及默认值
 *==========================================================*/

/* 当前为占位寄存器，协议确定后修改这里。 */
#define UI_REG_DISABLE 6000

#define UI_REG_ACC 4001U
#define UI_REG_PWR 4000U
#define UI_REG_MODE 5001

#define UI_REG_VEHICLE 5000

#define UI_REG_SIM_SPEED 1009
#define VEHICLE_NOT_SELECTED 255

#define VEHICLE_BRONCO 1
#define VEHICLE_TESLA 2
#define VEHICLE_WRANGLER_JL 3
#define VEHICLE_WRANGLER_JK 4
#define VEHICLE_LC250_SINNA 5
#define VEHICLE_RAM_RHO 6
#define VEHICLE_SIENNA 7
#define VEHICLE_ALPHARD 8
#define VEHICLE_OLD_SIENNA 9
#define VEHICLE_HIACE 10
#define VEHICLE_DN_UTV 11

#define UI_REG_SPEED30_SET 1200
#define UI_REG_SPEED30_FC 1201
#define UI_REG_SPEED30_FR 1202
#define UI_REG_SPEED30_RC 1203
#define UI_REG_SPEED30_RR 1204

#define UI_REG_SPEED60_SET 1210
#define UI_REG_SPEED60_FC 1211
#define UI_REG_SPEED60_FR 1212
#define UI_REG_SPEED60_RC 1213
#define UI_REG_SPEED60_RR 1214

#define UI_REG_SPEED90_SET 1220
#define UI_REG_SPEED90_FC 1221
#define UI_REG_SPEED90_FR 1222
#define UI_REG_SPEED90_RC 1223
#define UI_REG_SPEED90_RR 1224

#define UI_REG_SPEED120_SET 1230
#define UI_REG_SPEED120_FC 1231
#define UI_REG_SPEED120_FR 1232
#define UI_REG_SPEED120_RC 1233
#define UI_REG_SPEED120_RR 1234

#define UI_REG_FC_REPLY 1240
#define UI_REG_FR_REPLY 1241
#define UI_REG_RC_REPLY 1242
#define UI_REG_RR_REPLY 1243

#define UI_REG_PITCH 1250
#define UI_REG_ROLL 1251

// typedef struct
// {
//     uint32_t reg_id;

// }UiRegMap_t;

typedef struct
{
    uint8_t model;
    uint8_t speed;
    uint8_t fc;
    uint8_t fr;
    uint8_t rc;
    uint8_t rr;
} CantxState_t;

typedef struct
{
    uint8_t model;
    uint8_t fc_reply;
    uint8_t rc_reply;
    uint8_t fr_reply;
    uint8_t rr_reply;
    uint8_t pitch;
    uint8_t roll;
} CantxReply_t;

static CantxState_t s_speed_states[4]; /* 0: 30, 1: 60, 2: 90, 3: 120 */
static CantxReply_t s_reply;

/*发送标志*/
static rt_bool_t s_speed30_active = RT_FALSE;
static rt_bool_t s_speed60_active = RT_FALSE;
static rt_bool_t s_speed90_active = RT_FALSE;
static rt_bool_t s_speed120_active = RT_FALSE;

static rt_bool_t s_reply_active = RT_FALSE;

static rt_bool_t s_model_active = RT_FALSE;

/* UI 的业务值；不是 CAN 数据字节。 */
static uint8_t s_vehicle = VEHICLE_NOT_SELECTED;
static uint8_t s_drive_mode = 0;
static uint8_t s_sim_speed = 60;

/*只允许当前选择车型组发送*/
static rt_bool_t s_bronco_active = RT_FALSE;
static rt_bool_t s_tesla_active = RT_FALSE;
static rt_bool_t s_wrangler_JL_active = RT_FALSE;
static rt_bool_t s_wrangler_Jk_active = RT_FALSE;
static rt_bool_t s_lc250_sinna_active = RT_FALSE;
static rt_bool_t s_ram_rho_active = RT_FALSE;
static rt_bool_t s_sienna_active = RT_FALSE;
static rt_bool_t s_alphard_active = RT_FALSE;
static rt_bool_t s_old_sienna_active = RT_FALSE;
static rt_bool_t s_hiace_active = RT_FALSE;
static rt_bool_t s_dn_utv_active = RT_FALSE;

static rt_bool_t s_model_broadcast_active = RT_FALSE;

/* 车型报文发送总开关，上电默认关闭。 */
static rt_bool_t s_vehicle_send_enable = RT_FALSE;

typedef struct
{
    uint8_t ACC_ON;
} CanTxACCState_t;

typedef struct
{
    uint8_t PWR_ON;
} CanTxPWRState_t;

static CanTxACCState_t acc_state;
static CanTxPWRState_t pwr_state;

/* Start 只设置使能，计时状态由 UserTask 管理。 */
static volatile rt_bool_t s_enabled = RT_FALSE;
static rt_bool_t s_clock_ready = RT_FALSE;

static uint32_t s_enqueue_fail_count;
static rt_tick_t s_last_report_tick;

/*==========================================================
 * 2. 模式与档位互斥辅助函数
 *==========================================================*/
enum
{
    PROFILE_SPEED30 = 0,
    PROFILE_SPEED60,
    PROFILE_SPEED90,
    PROFILE_SPEED120,
    PROFILE_REPLY,
    PROFILE_NONE = -1
};

static void Select_Active_Profile(int profile)
{
    s_speed30_active = (profile == PROFILE_SPEED30);
    s_speed60_active = (profile == PROFILE_SPEED60);
    s_speed90_active = (profile == PROFILE_SPEED90);
    s_speed120_active = (profile == PROFILE_SPEED120);
    s_reply_active = (profile == PROFILE_REPLY);
}

/* 刷新车型使能标志 */
static void Update_Vehicle_Active_Flags(void)
{
    s_bronco_active = s_vehicle_send_enable && (s_vehicle == VEHICLE_BRONCO);

    s_tesla_active = s_vehicle_send_enable && (s_vehicle == VEHICLE_TESLA);

    s_wrangler_JL_active = s_vehicle_send_enable && (s_vehicle == VEHICLE_WRANGLER_JL);

    s_wrangler_Jk_active = s_vehicle_send_enable && (s_vehicle == VEHICLE_WRANGLER_JK);

    s_lc250_sinna_active = s_vehicle_send_enable && (s_vehicle == VEHICLE_LC250_SINNA);

    s_ram_rho_active = s_vehicle_send_enable && (s_vehicle == VEHICLE_RAM_RHO);

    s_sienna_active = s_vehicle_send_enable && (s_vehicle == VEHICLE_SIENNA);

    s_alphard_active = s_vehicle_send_enable && (s_vehicle == VEHICLE_ALPHARD);

    s_old_sienna_active = s_vehicle_send_enable && (s_vehicle == VEHICLE_OLD_SIENNA);

    s_hiace_active = s_vehicle_send_enable && (s_vehicle == VEHICLE_HIACE);

    s_dn_utv_active = s_vehicle_send_enable && (s_vehicle == VEHICLE_DN_UTV);

    /* 新增：仅在 烈马 / 特斯拉 / LC250 车型下使能该通用 0x615 模式广播 */
    s_model_broadcast_active = (s_bronco_active || s_tesla_active || s_lc250_sinna_active);
}

/*==========================================================
 * 3. 静态寄存器映射表（表驱动处理常规纯数据寄存器）
 *==========================================================*/
typedef struct
{
    uint32_t reg_id;
    uint32_t max_val;
    uint8_t *dest_var;
    rt_bool_t *active_flag;
} UiRegMap_t;

static const UiRegMap_t c_reg_map[] =
    {
        /* 电源与 ACC */
        {UI_REG_ACC, 1, &acc_state.ACC_ON, RT_NULL},
        {UI_REG_PWR, 1, &pwr_state.PWR_ON, RT_NULL},
        /* Speed30 减震参数 */
        {UI_REG_SPEED30_FC, 30, &s_speed_states[0].fc, &s_speed30_active},
        {UI_REG_SPEED30_FR, 30, &s_speed_states[0].fr, &s_speed30_active},
        {UI_REG_SPEED30_RC, 30, &s_speed_states[0].rc, &s_speed30_active},
        {UI_REG_SPEED30_RR, 30, &s_speed_states[0].rr, &s_speed30_active},
        /* Speed60 减震参数 */
        {UI_REG_SPEED60_FC, 30, &s_speed_states[1].fc, &s_speed60_active},
        {UI_REG_SPEED60_FR, 30, &s_speed_states[1].fr, &s_speed60_active},
        {UI_REG_SPEED60_RC, 30, &s_speed_states[1].rc, &s_speed60_active},
        {UI_REG_SPEED60_RR, 30, &s_speed_states[1].rr, &s_speed60_active},
        /* Speed90 减震参数 */
        {UI_REG_SPEED90_FC, 30, &s_speed_states[2].fc, &s_speed90_active},
        {UI_REG_SPEED90_FR, 30, &s_speed_states[2].fr, &s_speed90_active},
        {UI_REG_SPEED90_RC, 30, &s_speed_states[2].rc, &s_speed90_active},
        {UI_REG_SPEED90_RR, 30, &s_speed_states[2].rr, &s_speed90_active},
        /* Speed120 减震参数 */
        {UI_REG_SPEED120_FC, 30, &s_speed_states[3].fc, &s_speed120_active},
        {UI_REG_SPEED120_FR, 30, &s_speed_states[3].fr, &s_speed120_active},
        {UI_REG_SPEED120_RC, 30, &s_speed_states[3].rc, &s_speed120_active},
        {UI_REG_SPEED120_RR, 30, &s_speed_states[3].rr, &s_speed120_active},
        /* 反馈与姿态参数 */
        {UI_REG_RC_REPLY, 60, &s_reply.rc_reply, &s_reply_active},
        {UI_REG_FR_REPLY, 60, &s_reply.fr_reply, &s_reply_active},
        {UI_REG_RR_REPLY, 60, &s_reply.rr_reply, &s_reply_active},
        {UI_REG_PITCH, 6, &s_reply.pitch, &s_reply_active},
        {UI_REG_ROLL, 6, &s_reply.roll, &s_reply_active}};

/*==========================================================
 * 4. UI 更新入口（精简至 60 行，杜绝穿透 Bug）
 *==========================================================*/
rt_bool_t CanTxApp_HandleUiWrite(uint32_t reg_id, uint32_t value)
{
    /* 1. 处理带模式联动、车型切换或互斥选择的特殊寄存器 */
    switch (reg_id)
    {
    case UI_REG_DISABLE:
        s_vehicle_send_enable = (value == 1);

        Update_Vehicle_Active_Flags();
        return RT_TRUE;
    case UI_REG_VEHICLE:
        if (value >= VEHICLE_NOT_SELECTED)
        {
            break;
        }

        /* 车型发生变化：停止上一次触发的参数报文。 */
        if (s_vehicle != (uint8_t)value)
        {
            Select_Active_Profile(PROFILE_NONE);
        }

        s_vehicle = (uint8_t)value;
        s_drive_mode = 0;
        Update_Vehicle_Active_Flags();
        return RT_TRUE;

    case UI_REG_MODE:
        s_drive_mode = (uint8_t)value;
        for (int i = 0; i < 4; i++)
            s_speed_states[i].model = (uint8_t)value;
        s_reply.model = (uint8_t)value;
        s_model_active = RT_TRUE;
        return RT_TRUE;

    case UI_REG_SIM_SPEED:
        s_sim_speed = (uint16_t)value;
        return RT_TRUE;

    /* 4 个速度 SET 触发互斥 */
    case UI_REG_SPEED30_SET:
        if (value > 250)
            break;
        s_speed_states[0].speed = (uint8_t)value;
        Select_Active_Profile(PROFILE_SPEED30);
        return RT_TRUE;

    case UI_REG_SPEED60_SET:
        if (value > 255)
            break;
        s_speed_states[1].speed = (uint8_t)value;
        Select_Active_Profile(PROFILE_SPEED60);
        return RT_TRUE;

    case UI_REG_SPEED90_SET:
        if (value > 255)
            break;
        s_speed_states[2].speed = (uint8_t)value;
        Select_Active_Profile(PROFILE_SPEED90);
        return RT_TRUE;

    case UI_REG_SPEED120_SET:
        if (value > 255)
            break;
        s_speed_states[3].speed = (uint8_t)value;
        Select_Active_Profile(PROFILE_SPEED120);
        return RT_TRUE;

    case UI_REG_FC_REPLY:
        if (value > 60)
            break;
        s_reply.fc_reply = (uint8_t)value;
        Select_Active_Profile(PROFILE_REPLY);

        return RT_TRUE;

    default:
        break;
    }
    /* 2. 其余纯数据赋值寄存器查表处理 */
    for (size_t i = 0; i < sizeof(c_reg_map) / sizeof(c_reg_map[0]); i++)
    {
        const UiRegMap_t *item = &c_reg_map[i];
        if (item->reg_id == reg_id)
        {
            if (value > item->max_val)
            {
                rt_kprintf("[CAN-UI] reject reg=%lu value=%lu (max=%lu)\r\n",
                           (unsigned long)reg_id, (unsigned long)value, (unsigned long)item->max_val);
                return RT_TRUE;
            }
            *(item->dest_var) = (uint8_t)value;
            if (item->active_flag != RT_NULL)
            {
                *(item->active_flag) = RT_TRUE;
            }
            return RT_TRUE;
        }
    }
    return RT_FALSE; /* 不是本模块的寄存器 */
}

static const uint8_t s_key_tx_default [8]=
{
    0x11, 0x22, 0x00, 0x44, 0x55, 0x66, 0x77, 0x88
};
static uint8_t key_tx_data[8];

void Keypress_Handle(uint8_t data)
{
    key_tx_data[2] = data;
}

/*==========================================================
 * 3. 组帧函数
 *
 * 字节位置、位域、大小端在这里修改。
 * 每个函数填写完整的 8 字节数据。
 *==========================================================*/

/* ACC报文 0x4A5。 */
static void CanTx_BuildACC(uint8_t data[8])
{
    static const uint8_t default_data[8] =
        {
            0x00U, 0x00U, 0x88U, 0x08U,
            0x66U, 0x99U, 0x80U, 0x70U};

    /* 先恢复完整默认数据。 */
    rt_memcpy(data, default_data, sizeof(default_data));

    /* ACC 开启时，第二个字节变成 0x80。 */
    if (acc_state.ACC_ON == 1)
    {
        data[1] = 0x80U;
    }
}
/* PWR报文 0x777。 */
static void CanTx_BuildPWR(uint8_t data[8])
{
    static const uint8_t default_data[8] =
        {
            0x00, 0x00, 0x07, 0x08,
            0x7F, 0xD8, 0x80, 0x70};

    /* 先恢复完整默认数据。 */
    rt_memcpy(data, default_data, sizeof(default_data));

    /* PWR 开启时，第四个字节变成 0x80。 */
    if (pwr_state.PWR_ON == 1)
    {
        data[3] = 0x60U;
    }
}

/* speed30set报文 0x610。 */
static void CanTx_BuildSpeed30(uint8_t data[8])
{
    rt_memset(data, 0, 8U);

    data[1] = s_speed_states[0].model;
    data[2] = s_speed_states[0].speed;

    data[3] = s_speed_states[0].fc;
    data[4] = s_speed_states[0].fr;
    data[5] = s_speed_states[0].rc;
    data[6] = s_speed_states[0].rr;
}

/* speed60set报文 0x611。 */
static void CanTx_BuildSpeed60(uint8_t data[8])
{
    rt_memset(data, 0, 8U);

    data[1] = s_speed_states[1].model;
    data[2] = s_speed_states[1].speed;

    data[3] = s_speed_states[1].fc;
    data[4] = s_speed_states[1].fr;
    data[5] = s_speed_states[1].rc;
    data[6] = s_speed_states[1].rr;
}

/* speed90set报文 0x612。 */
static void CanTx_BuildSpeed90(uint8_t data[8])
{
    rt_memset(data, 0, 8U);

    data[1] = s_speed_states[2].model;
    data[2] = s_speed_states[2].speed;

    data[3] = s_speed_states[2].fc;
    data[4] = s_speed_states[2].fr;
    data[5] = s_speed_states[2].rc;
    data[6] = s_speed_states[2].rr;
}

/* speed120set报文 0x613。 */
static void CanTx_BuildSpeed120(uint8_t data[8])
{
    rt_memset(data, 0, 8U);

    data[1] = s_speed_states[3].model;
    data[2] = s_speed_states[3].speed;

    data[3] = s_speed_states[3].fc;
    data[4] = s_speed_states[3].fr;
    data[5] = s_speed_states[3].rc;
    data[6] = s_speed_states[3].rr;
}

/* reply_set报文 0x614。 */
static void CanTx_BuildReply(uint8_t data[8])
{
    rt_memset(data, 0, 8U);

    data[1] = s_reply.model;
    data[2] = s_reply.fc_reply;

    data[3] = s_reply.rc_reply;
    data[4] = s_reply.fr_reply;
    data[5] = s_reply.rr_reply;
    data[6] = s_reply.pitch;
    data[7] = s_reply.roll;
}

/* model报文 0x615。 */
static void CanTx_BuildModel(uint8_t data[8])
{
    rt_memset(data, 0, 8U);

    data[1] = s_reply.model;
}

/*烈马ACC：0x3B3*/
static void CanTx_BuildBroncoACC(uint8_t data[8])
{
    rt_memset(data, 0, 8);

    if (acc_state.ACC_ON == 1)
    {
        data[0] = 0x40;
    }
    else
    {
        data[0] = 0x10;
    }
}

/* 烈马驾驶模式：0x420。 */
static void CanTx_BuildBroncoMode(uint8_t data[8])
{
    rt_memset(data, 0, 8);

    switch (s_drive_mode)
    {
    case 0:
        data[7] = 0x00;
        break; /* 标准 */
    case 1:
        data[7] = 0x18;
        break; /* 经济 */
    case 2:
        data[7] = 0x28;
        break; /* 防滑 */
    case 3:
        data[7] = 0x38;
        break; /* 泥地 */
    case 4:
        data[7] = 0x40;
        break; /* 沙地 */
    case 5:
        data[7] = 0x88;
        break; /* 巴哈 */
    case 6:
        data[7] = 0x48;
        break; /* 攀爬 */
    default:
        break;
    }
}

/* 烈马仿真速度：0x202，速度 = 原始值 × 0.01。 */
static void CanTx_BuildBroncoSimSpeed(uint8_t data[8])
{
    uint16_t raw_speed;

    rt_memset(data, 0, 8U);

    raw_speed = (uint16_t)(s_sim_speed * 100U);
    data[6] = (uint8_t)(raw_speed >> 8);
    data[7] = (uint8_t)(raw_speed & 0xFFU);
}

/* 特斯拉 ACC：0x118。 */
static void CanTx_BuildTeslaACC(uint8_t data[8])
{
    rt_memset(data, 0, 8U);

    if (acc_state.ACC_ON == 1U)
    {
        data[2] = 0x20U;
    }
    /* OFF 的状态码为 0，保持 data[2] = 0。 */
}

/* 特斯拉驾驶模式：0x293，data[0] 的低2位。 */
static void CanTx_BuildTeslaMode(uint8_t data[8])
{
    rt_memset(data, 0, 8U);

    /* 0=Comfort，1=Normal，2=Sport。 */
    data[0] = s_drive_mode;
}

/* 特斯拉仿真速度：0x257，速度 = 原始值 × 0.08 - 40。 */
static void CanTx_BuildTeslaSimSpeed(uint8_t data[8])
{
    uint16_t raw_speed;

    rt_memset(data, 0, 8);

    /* 原始值 = (速度 + 40) / 0.08。
     * 改成整数计算；加4用于除以8时四舍五入。
     */
    raw_speed = (uint16_t)(((s_sim_speed + 40) * 100 + 4) / 8);

    /* 12位小端信号，从 data[1] 的 bit4 开始。
     * 原始值最低4位放 data[1] 高4位，其余8位放 data[2]。
     */
    data[1] = (uint8_t)((raw_speed & 0x000F) << 4);
    data[2] = (uint8_t)(raw_speed >> 4);
}

/*牧马人JL  ACC：0x3B3*/
static void CanTx_BuildWranglerJLACC(uint8_t data[8])
{
    rt_memset(data, 0, 8);

    if (acc_state.ACC_ON == 1)
    {
        data[1] = 0x00;
    }
    else
    {
        data[1] = 0x01;
    }
}

/*牧马人JL  MODE：0x615*/
static void CanTx_BuildWranglerJLMODE(uint8_t data[8])
{
    rt_memset(data, 0, 8);

    switch (s_drive_mode)
    {
    case 0:
        data[1] = 0x00;
        break; // comfort
    case 1:
        data[1] = 0x01;
        break; // normal
    case 2:
        data[1] = 0x02;
        break; // sport
    default:
        break;
    }
}

/*牧马人仿真速度 ：0x85,  速度= 原始值 x 0.037*/
static void CanTx_BuildWranglerJLSimSpeed(uint8_t data[8])
{
    uint16_t raw_speed;

    rt_memset(data, 0, 8);

    /* 整数换算，+18u用于除以37时四舍五入 */
    raw_speed = (uint16_t)(((uint32_t)s_sim_speed * 1000u + 18) / 37);

    data[3] = (uint8_t)(raw_speed >> 8);
    data[4] = (uint8_t)(raw_speed & 0xFF);
}

/*牧马人JK  ACC：0x20B*/
static void CanTx_BuildWranglerJKACC(uint8_t data[8])
{
    rt_memset(data, 0, 8);

    if (acc_state.ACC_ON == 1)
    {
        data[0] = 0x80;
    }
    else
    {
        data[0] = 0x00;
    }
}

/*牧马人JK  MODE：0x615*/
static void CanTx_BuildWranglerJKMODE(uint8_t data[8])
{
    rt_memset(data, 0, 8);

    switch (s_drive_mode)
    {
    case 0:
        data[1] = 0x00;
        break; // comfort
    case 1:
        data[1] = 0x01;
        break; // normal
    case 2:
        data[1] = 0x02;
        break; // sport
    default:
        break;
    }
}

/*牧马人JK仿真速度 ：0x85,  */
static void CanTx_BuildWranglerJKSimSpeed(uint8_t data[8])
{
    uint16_t raw_speed;

    rt_memset(data, 0, 8);

    raw_speed = (uint16_t)((uint32_t)s_sim_speed * 125u);

    data[2] = (uint8_t)((raw_speed >> 8) & 0xFF);
    data[3] = (uint8_t)(raw_speed & 0xFF);
}

/*LC250 SINNA  ACC：0x610*/
static void CanTx_BuildLC250_SINNAACC(uint8_t data[8])
{
    rt_memset(data, 0, 8);

    data[4] = (acc_state.ACC_ON == 1) ? 0x10 : 0x00;
}

/*LC250 SINNA  speed：0xD7*/
static void CanTx_BuildLC250_SINNASPEED(uint8_t data[8])
{
    uint16_t raw_speed;

    rt_memset(data, 0, 8);

    raw_speed = (uint16_t)((uint32_t)s_sim_speed * 100);
    data[3] = (uint8_t)((raw_speed >> 8) & 0xFF);
    data[4] = (uint8_t)(raw_speed & 0xFF);
}

/*LC250 MODE  51E*/
static void CanTx_BuildLC250_MODE(uint8_t data[8])
{
    rt_memset(data, 0, 8);

    switch (s_drive_mode)
    {
    case 0:
        data[0] = 0x00;
        break; /* 标准 */
    case 1:
        data[0] = 0x06;
        break; /* 经济 */
    case 2:
        data[0] = 0x02;
        break; /* 运动 */
    default:
        break;
    }
}

/*RAM_RHO    speed ：0x201*/
static void CanTx_BuildRAMRHOSPEED(uint8_t data[8])
{
    uint16_t raw_speed;

    rt_memset(data, 0, 8);

    raw_speed = (uint16_t)((uint32_t)(s_sim_speed * 100 + 26) / 53);
    data[6] = (uint8_t)((raw_speed >> 8) & 0x01);
    data[7] = (uint8_t)(raw_speed & 0xFF);
}

/* RAM_RHO MODE：0x615*/
static void CanTx_BuildRAMRHOMODE(uint8_t data[8])
{
    rt_memset(data, 0, 8);

    switch (s_drive_mode)
    {
    case 0:
        data[1] = 0x00;
        break; // comfort
    case 1:
        data[1] = 0x01;
        break; // normal
    case 2:
        data[1] = 0x02;
        break; // sport
    default:
        break;
    }
}

/*RAM_RHO    acc ：0x2EF*/
static void CanTx_BuildRAMRHOACC(uint8_t data[8])
{
    rt_memset(data, 0, 8);

    data[4] = (acc_state.ACC_ON == 1) ? 0x02 : 0x00;
}

/* SINNA  ACC：0x610*/
static void CanTx_BuildLSINNA_ACC(uint8_t data[8])
{
    rt_memset(data, 0, 8);

    data[4] = (acc_state.ACC_ON == 1) ? 0x10 : 0x00;
}

/* SEINNA MODE：0x615*/
static void CanTx_BuildSINNA_MODE(uint8_t data[8])
{
    rt_memset(data, 0, 8);

    switch (s_drive_mode)
    {
    case 0:
        data[1] = 0x00;
        break; // comfort
    case 1:
        data[1] = 0x01;
        break; // normal
    case 2:
        data[1] = 0x02;
        break; // sport
    default:
        break;
    }
}

/* SINNA  speed：0xD7*/
static void CanTx_BuildSINNA_SPEED(uint8_t data[8])
{
    uint16_t raw_speed;

    rt_memset(data, 0, 8);

    raw_speed = (uint16_t)((uint32_t)s_sim_speed * 100);
    data[3] = (uint8_t)((raw_speed >> 8) & 0xFF);
    data[4] = (uint8_t)(raw_speed & 0xFF);
}

/* ALPHARD   SPEED*/
static void CanTx_BuildALPHARD_SPEED(uint8_t data[8])
{
    uint16_t raw_speed;

    rt_memset(data, 0, 8);

    raw_speed = (uint16_t)((uint32_t)s_sim_speed * 100);
    data[5] = (uint8_t)((raw_speed >> 8) & 0xFF);
    data[6] = (uint8_t)(raw_speed & 0xFF);
}

/* ALPHARD   MODE*/
static void CanTx_BuildALPHARD_MODE(uint8_t data[8])
{
    switch (s_drive_mode)
    {
    case 0:
        data[1] = 0x00;
        break; // comfort
    case 1:
        data[1] = 0x01;
        break; // normal
    case 2:
        data[1] = 0x02;
        break; // sport
    default:
        break;
    }
}

/* ALPHARD   ACC*/
static void CanTx_BuildALPHARD_ACC(uint8_t data[8])
{
    rt_memset(data, 0, 8);

    data[2] = (acc_state.ACC_ON == 1) ? 0x40 : 0x00;
}

/* OLD_SEINNA   SPEED*/
static void CanTx_BuildOLD_SEINNA_SPEED(uint8_t data[8])
{
    uint16_t raw_speed;

    rt_memset(data, 0, 8);

    raw_speed = (uint16_t)((uint32_t)s_sim_speed * 100);
    data[5] = (uint8_t)((raw_speed >> 8) & 0xFF);
    data[6] = (uint8_t)(raw_speed & 0xFF);
}

/* OLD_SEINNA   ACC*/
static void CanTx_BuildOLD_SEINNA_ACC(uint8_t data[8])
{
    rt_memset(data, 0, 8);

    data[4] = (acc_state.ACC_ON == 1) ? 0x20 : 0x00;
}

/*OLD_SEINNA  MODE*/
static void CanTx_BuildOLD_SEINNA_MODE(uint8_t data[8])
{
    switch (s_drive_mode)
    {
    case 0:
        data[1] = 0x00;
        break; // comfort
    case 1:
        data[1] = 0x01;
        break; // normal
    case 2:
        data[1] = 0x02;
        break; // sport
    default:
        break;
    }
}

/* HIACE   SPEED*/
static void CanTx_BuildHIACE_SPEED(uint8_t data[8])
{
    uint16_t raw_speed;

    rt_memset(data, 0, 8);

    raw_speed = (uint16_t)((uint32_t)s_sim_speed * 100);
    data[5] = (uint8_t)((raw_speed >> 8) & 0xFF);
    data[6] = (uint8_t)(raw_speed & 0xFF);
}

/* HIACE   ACC*/
static void CanTx_BuildHIACE_ACC(uint8_t data[8])
{
    rt_memset(data, 0, 8);

    data[4] = (acc_state.ACC_ON == 1) ? 0x20 : 0x00;
}

/*HIACE  MODE*/
static void CanTx_BuildHIACE_MODE(uint8_t data[8])
{
    switch (s_drive_mode)
    {
    case 0:
        data[1] = 0x00;
        break; // comfort
    case 1:
        data[1] = 0x01;
        break; // normal
    case 2:
        data[1] = 0x02;
        break; // sport
    default:
        break;
    }
}

/*DN_UTV   0x126*/
static void CanTx_BuildDN(uint8_t data[8])
{
    uint16_t raw_speed;

    switch (s_drive_mode)
    {
    case 0:
        data[3] = 0x00;
        break; // comfort
    case 1:
        data[3] = 0x04;
        break; // normal
    case 2:
        data[3] = 0x08;
        break; // sport
    default:
        break;
    }

    data[2] = (acc_state.ACC_ON == 1) ? 0x80 : 0x00;

    raw_speed = (uint16_t)((uint32_t)s_sim_speed * 10);
    data[5] = (uint8_t)((raw_speed >> 8) & 0xFF);
    data[6] = (uint8_t)(raw_speed & 0xFF);
}


static void CanTx_Build(uint8_t data[8])
{
    rt_memcpy(data, key_tx_data, 8);
}


/*==========================================================
 * 4. 报文配置表
 *
 * 总线、ID、周期及组帧函数在这里关联。
 * 当前统一为标准、经典 CAN、8 字节数据帧。
 *==========================================================*/

typedef void (*CanTxBuildFunc_t)(uint8_t data[8]);

typedef struct
{
    CanBus_t bus;
    uint32_t id;
    uint32_t period_ms;
    CanTxBuildFunc_t build;

    /*
     * RT_NULL：上电自动发送。
     * 指向标志：标志为 TRUE 才发送。
     */
    const rt_bool_t *enable_flag;

    /* 运行状态。 */
    rt_tick_t next_tick;
    rt_bool_t running; /*用于区分刚启用还是已经在周期运行*/
} CanTxJob_t;

static CanTxJob_t s_jobs[] =
    {
        {.bus = CAN_BUS_0,
         .id = 0x610,
         .period_ms = 100,
         .build = CanTx_BuildSpeed30,
         .enable_flag = &s_speed30_active},
        {.bus = CAN_BUS_0,
         .id = 0x611,
         .period_ms = 100,
         .build = CanTx_BuildSpeed60,
         .enable_flag = &s_speed60_active},
        {.bus = CAN_BUS_0,
         .id = 0x612,
         .period_ms = 100,
         .build = CanTx_BuildSpeed90,
         .enable_flag = &s_speed90_active},
        {.bus = CAN_BUS_0,
         .id = 0x613,
         .period_ms = 100,
         .build = CanTx_BuildSpeed120,
         .enable_flag = &s_speed120_active},
        {.bus = CAN_BUS_0,
         .id = 0x614,
         .period_ms = 100,
         .build = CanTx_BuildReply,
         .enable_flag = &s_reply_active},
        {.bus = CAN_BUS_0,
         .id = 0x615,
         .period_ms = 100,
         .build = CanTx_BuildModel,
         .enable_flag = &s_model_broadcast_active},
        {.bus = CAN_BUS_1,
         .id = 0x3B3,
         .period_ms = 100,
         .build = CanTx_BuildBroncoACC,
         .enable_flag = &s_bronco_active},
        {.bus = CAN_BUS_1,
         .id = 0x420,
         .period_ms = 100,
         .build = CanTx_BuildBroncoMode,
         .enable_flag = &s_bronco_active},
        {.bus = CAN_BUS_1,
         .id = 0x202,
         .period_ms = 100,
         .build = CanTx_BuildBroncoSimSpeed,
         .enable_flag = &s_bronco_active},
        /* 特斯拉：只有 s_tesla_active 为 TRUE 时发送。 */
        {
            .bus = CAN_BUS_1,
            .id = 0x118,
            .period_ms = 100,
            .build = CanTx_BuildTeslaACC,
            .enable_flag = &s_tesla_active},
        {.bus = CAN_BUS_1,
         .id = 0x293,
         .period_ms = 100,
         .build = CanTx_BuildTeslaMode,
         .enable_flag = &s_tesla_active},
        {.bus = CAN_BUS_1,
         .id = 0x257,
         .period_ms = 100,
         .build = CanTx_BuildTeslaSimSpeed,
         .enable_flag = &s_tesla_active},
        {.bus = CAN_BUS_1,
         .id = 0x085,
         .period_ms = 100,
         .build = CanTx_BuildWranglerJLSimSpeed,
         .enable_flag = &s_wrangler_JL_active},
        {.bus = CAN_BUS_0,
         .id = 0x615,
         .period_ms = 100,
         .build = CanTx_BuildWranglerJLMODE,
         .enable_flag = &s_wrangler_JL_active},
        {.bus = CAN_BUS_1,
         .id = 0x077,
         .period_ms = 100,
         .build = CanTx_BuildWranglerJLACC,
         .enable_flag = &s_wrangler_JL_active},
        {.bus = CAN_BUS_1,
         .id = 0x20B,
         .period_ms = 100,
         .build = CanTx_BuildWranglerJKACC,
         .enable_flag = &s_wrangler_Jk_active},
        {.bus = CAN_BUS_0,
         .id = 0x615,
         .period_ms = 100,
         .build = CanTx_BuildWranglerJKMODE,
         .enable_flag = &s_wrangler_Jk_active},
        {.bus = CAN_BUS_1,
         .id = 0x211,
         .period_ms = 100,
         .build = CanTx_BuildWranglerJKSimSpeed,
         .enable_flag = &s_wrangler_Jk_active},
        {.bus = CAN_BUS_1,
         .id = 0x0D7,
         .period_ms = 100,
         .build = CanTx_BuildLC250_SINNASPEED,
         .enable_flag = &s_lc250_sinna_active},
        {.bus = CAN_BUS_1,
         .id = 0x51E,
         .period_ms = 100,
         .build = CanTx_BuildLC250_MODE,
         .enable_flag = &s_lc250_sinna_active},
        {.bus = CAN_BUS_1,
         .id = 0x610,
         .period_ms = 100,
         .build = CanTx_BuildLC250_SINNAACC,
         .enable_flag = &s_lc250_sinna_active},
        {.bus = CAN_BUS_1,
         .id = 0x201,
         .period_ms = 100,
         .build = CanTx_BuildRAMRHOSPEED,
         .enable_flag = &s_ram_rho_active},
        {.bus = CAN_BUS_1,
         .id = 0x2EF,
         .period_ms = 100,
         .build = CanTx_BuildRAMRHOACC,
         .enable_flag = &s_ram_rho_active},
        {.bus = CAN_BUS_0,
         .id = 0x615,
         .period_ms = 100,
         .build = CanTx_BuildRAMRHOMODE,
         .enable_flag = &s_ram_rho_active},
        {.bus = CAN_BUS_1,
         .id = 0x0D7,
         .period_ms = 100,
         .build = CanTx_BuildSINNA_SPEED,
         .enable_flag = &s_sienna_active},
        {.bus = CAN_BUS_0,
         .id = 0x615,
         .period_ms = 100,
         .build = CanTx_BuildSINNA_MODE,
         .enable_flag = &s_sienna_active},
        {.bus = CAN_BUS_1,
         .id = 0x610,
         .period_ms = 100,
         .build = CanTx_BuildLSINNA_ACC,
         .enable_flag = &s_sienna_active},
        {.bus = CAN_BUS_1,
         .id = 0x0B4,
         .period_ms = 100,
         .build = CanTx_BuildALPHARD_SPEED,
         .enable_flag = &s_alphard_active},
        {.bus = CAN_BUS_0,
         .id = 0x615,
         .period_ms = 100,
         .build = CanTx_BuildALPHARD_MODE,
         .enable_flag = &s_alphard_active},
        {.bus = CAN_BUS_1,
         .id = 0x4A5,
         .period_ms = 100,
         .build = CanTx_BuildALPHARD_ACC,
         .enable_flag = &s_alphard_active},
        {.bus = CAN_BUS_1,
         .id = 0x620,
         .period_ms = 100,
         .build = CanTx_BuildOLD_SEINNA_ACC,
         .enable_flag = &s_old_sienna_active},
        {.bus = CAN_BUS_1,
         .id = 0x0B4,
         .period_ms = 100,
         .build = CanTx_BuildOLD_SEINNA_SPEED,
         .enable_flag = &s_old_sienna_active},
        {.bus = CAN_BUS_0,
         .id = 0x615,
         .period_ms = 100,
         .build = CanTx_BuildOLD_SEINNA_MODE,
         .enable_flag = &s_old_sienna_active},
        {.bus = CAN_BUS_1,
         .id = 0x620,
         .period_ms = 100,
         .build = CanTx_BuildHIACE_ACC,
         .enable_flag = &s_hiace_active},
        {.bus = CAN_BUS_1,
         .id = 0x0B4,
         .period_ms = 100,
         .build = CanTx_BuildHIACE_SPEED,
         .enable_flag = &s_hiace_active},
        {.bus = CAN_BUS_0,
         .id = 0x615,
         .period_ms = 100,
         .build = CanTx_BuildHIACE_MODE,
         .enable_flag = &s_hiace_active},
        {.bus = CAN_BUS_1,
         .id = 0x126,
         .period_ms = 100,
         .build = CanTx_BuildDN,
         .enable_flag = &s_dn_utv_active},
         {.bus = CAN_BUS_1,
         .id = 0x111,
         .period_ms = 100,
         .build = CanTx_Build,
         .enable_flag = RT_NULL}

};

#define CAN_TX_JOB_COUNT \
    (sizeof(s_jobs) / sizeof(s_jobs[0]))

/*==========================================================
 * 5. 初始化、启动及周期处理
 *==========================================================*/

void CanTxApp_Init(void)
{
    uint32_t i;

    s_vehicle = VEHICLE_NOT_SELECTED;
    s_drive_mode = 0U;
    s_sim_speed = 60U;

    s_vehicle_send_enable = RT_FALSE;

    /* 彻底修复：完整重置所有车型使能标志 */
    Update_Vehicle_Active_Flags();

    Select_Active_Profile(PROFILE_NONE);

    s_model_active = RT_FALSE;
    acc_state = (CanTxACCState_t){.ACC_ON = 0};
    pwr_state = (CanTxPWRState_t){.PWR_ON = 0};
    s_enabled = RT_FALSE;
    s_clock_ready = RT_FALSE;
    s_enqueue_fail_count = 0U;
    s_last_report_tick = 0U;

    rt_memcpy(key_tx_data, s_key_tx_default, sizeof(key_tx_data));

    for (i = 0U; i < CAN_TX_JOB_COUNT; i++)
    {
        s_jobs[i].next_tick = 0U;
        s_jobs[i].running = RT_FALSE;
    }
}

void CanTxApp_Start(void)
{
    if (s_enabled == RT_FALSE)
    {
        s_enabled = RT_TRUE;
        rt_kprintf("[CAN-TX] enabled\r\n");
    }
}

/*打印报文函数*/
/* 当前用于打印经典 CAN 的 8 字节报文。 */
static void CanTx_PrintPrepared(CanBus_t bus,
                                const CanFrame_t *frame)
{
    rt_kprintf(
        "[CAN-PREP] CAN%u ID=0x%03lX LEN=%u "
        "DATA=%02X %02X %02X %02X %02X %02X %02X %02X\r\n",
        (unsigned int)bus,
        (unsigned long)frame->id,
        (unsigned int)frame->length,
        (unsigned int)frame->data[0],
        (unsigned int)frame->data[1],
        (unsigned int)frame->data[2],
        (unsigned int)frame->data[3],
        (unsigned int)frame->data[4],
        (unsigned int)frame->data[5],
        (unsigned int)frame->data[6],
        (unsigned int)frame->data[7]);
}

void CanTxApp_Process(void)
{
    CanFrame_t frame;
    rt_tick_t now;
    rt_tick_t period_tick;
    rt_tick_t elapsed;
    uint32_t i;

    /* 系统未启动，或者6000开关关闭：所有报文停止提交。 */
    if ((s_enabled == RT_FALSE) ||
        (s_vehicle_send_enable == RT_FALSE))
    {
        /* 再次开启时，从当前时刻重新开始计时。 */
        s_clock_ready = RT_FALSE;
        return;
    }

    // if (s_enabled == RT_FALSE)
    // {
    //     return;
    // }

    now = rt_tick_get();

    if (s_clock_ready == RT_FALSE)
    {
        for (i = 0U; i < CAN_TX_JOB_COUNT; i++)
        {
            /* 首帧立即发送。 */
            s_jobs[i].next_tick = now;
        }

        s_last_report_tick = now;
        s_clock_ready = RT_TRUE;
    }

    for (i = 0U; i < CAN_TX_JOB_COUNT; i++)
    {
        /* 周期为 0，表示停发。 */
        if (s_jobs[i].period_ms == 0U)
        {
            continue;
        }

        /*
         * 尚未满足启用条件：不组帧、不发送。
         */
        if ((s_jobs[i].enable_flag != RT_NULL) &&
            (*s_jobs[i].enable_flag == RT_FALSE))
        {
            s_jobs[i].running = RT_FALSE;
            continue;
        }

        /*
         * 第一次启用：
         * 首帧立即发送，从这里开始建立周期。
         *
         * 后续 UI 更新不会再次进入这里，
         * 因而不会重置发送节拍。
         */
        if (s_jobs[i].running == RT_FALSE)
        {
            s_jobs[i].next_tick = now;
            s_jobs[i].running = RT_TRUE;
        }

        period_tick = rt_tick_from_millisecond(
            (rt_int32_t)s_jobs[i].period_ms);

        if (period_tick == 0U)
        {
            period_tick = 1U;
        }

        /*
         * 未到期时，无符号相减会得到很大的值。
         * 此判断同时处理 tick 回绕。
         *
         * 配置周期应小于半个 tick 计数范围。
         */
        elapsed = (rt_tick_t)(now - s_jobs[i].next_tick);

        if (elapsed > RT_TICK_MAX / 2U)
        {
            continue;
        }

        /*
         * 沿原节拍推进。
         * 错过多个周期时只发一次最新状态，
         * 不连续补发历史报文。
         */
        s_jobs[i].next_tick +=
            (elapsed / period_tick + 1U) * period_tick;

        rt_memset(&frame, 0, sizeof(frame));

        frame.id = s_jobs[i].id;
        frame.length = 8U;

        s_jobs[i].build(frame.data);

        /* 打印本次准备发送的完整报文。 */
        // CanTx_PrintPrepared(s_jobs[i].bus, &frame);

        if (Can_Send(s_jobs[i].bus, &frame) != 0)
        {
            s_enqueue_fail_count++;
        }
    }

    /* 发送提交失败时，每秒汇总一次。 */
    now = rt_tick_get();

    if ((rt_tick_t)(now - s_last_report_tick) >=
        rt_tick_from_millisecond(1000))
    {
        s_last_report_tick = now;

        if (s_enqueue_fail_count != 0U)
        {
            rt_kprintf(
                "[CAN-TX] enqueue_fail=%lu\r\n",
                (unsigned long)s_enqueue_fail_count);

            s_enqueue_fail_count = 0U;
        }
    }
}
