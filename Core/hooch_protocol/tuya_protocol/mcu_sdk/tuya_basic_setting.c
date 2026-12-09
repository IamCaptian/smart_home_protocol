#include "hooch_protocol_config.h"

#if HOOCH_PROTOCOL_ENABLE_TUYA

/*
 * Tuya DP Dispatch — Basic Settings (DP 140, 141, 142, 143, 144, 146, 148, 149)
 *
 * 注：DP 132/133(地暖/空调温度上下限) 已由 tuya_device_floor.c / tuya_device_air.c
 *     接管（同时分发到设备帧与设置项），此处不再重复处理。
 */
#include "tuya_basic_setting.h"
#include "protocol.h"
#include "hooch_setting.h"
#include "hooch_key_mode.h"
#include "hooch_air_conditioner.h"
#include "hooch_fresh_air.h"
#include "hooch_floor_heating.h"
#include "hooch_curtain.h"
#include "hooch_protocol_common.h"

/* 填充 SettingFrame 公共字段 */
static void init_setting_frame(HOOCH_PROTOCOL_SettingFrame_t *sf,
                               HOOCH_PROTOCOL_SettingItem_t item,
                               unsigned char value)
{
    sf->item                 = item;
    sf->value               = value;
    sf->screen_off_time_type = HOOCH_PROTOCOL_SETTING_SCREEN_OFF_TIME_NEVER;
    sf->page                = HOOCH_PROTOCOL_SETTING_PAGE_SWITCH;
    sf->param1              = 0U;
    sf->param2              = 0U;
    sf->param3              = 0U;
    sf->param4              = 0U;
    sf->sequence            = 0U;
    sf->valid               = 0U;
}

/* ---- DP 144: 主题（enum） ---- */
static unsigned char handle_theme(unsigned short dp_len, unsigned char *dp_data)
{
    unsigned char theme_val = mcu_get_dp_download_enum(dp_data, dp_len);
    HOOCH_PROTOCOL_SettingFrame_t sf;
    init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_THEME, theme_val);
    sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    return 1U;
}

/* ---- DP 146: 童锁（bool） ---- */
static unsigned char handle_child_lock(unsigned short dp_len, unsigned char *dp_data)
{
    unsigned char locked = mcu_get_dp_download_bool(dp_data, dp_len);
    HOOCH_PROTOCOL_SettingFrame_t sf;
    init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_KEY_CHILD_LOCK, locked);
    sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    return 1U;
}



/* ---- DP 141: 点动时间 (raw: 3byte) ---- */
static unsigned char handle_jog_time(unsigned short dp_len, unsigned char *dp_data)
{
    if (dp_len < 3U) return 1U;
    HOOCH_PROTOCOL_SettingFrame_t sf;
    init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_KEY_JOG_TIME, dp_data[0]);
    sf.param1 =  (dp_data[1] == 0U) ? 1U : 0U;  //常开/常闭: 涂鸦 0/1 取反后再下发
    sf.param2 =  (uint16_t)(dp_data[2] << 8) | dp_data[3];//涂鸦时间为ms
    sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    return 1U;
}

/* ---- DP 140: 页面管理 (raw: 5byte) ---- */
static unsigned char handle_page_mgr(unsigned short dp_len, unsigned char *dp_data)
{
    if (dp_len < 5U) return 1U;

    static const HOOCH_PROTOCOL_SettingPage_t page_map[5] = {
        HOOCH_PROTOCOL_SETTING_PAGE_PAGE1,
        HOOCH_PROTOCOL_SETTING_PAGE_PAGE2,
        HOOCH_PROTOCOL_SETTING_PAGE_AIR_CONDITIONER,
        HOOCH_PROTOCOL_SETTING_PAGE_FRESH_AIR, 
        HOOCH_PROTOCOL_SETTING_PAGE_FLOOR_HEATING, 
    };

    unsigned char i;
    for (i = 0U; i < 5U; i++) {
        HOOCH_PROTOCOL_SettingFrame_t sf;

        init_setting_frame(&sf,
            (dp_data[i] == 0U)
                ? HOOCH_PROTOCOL_SETTING_ITEM_DELETE_PAGE
                : HOOCH_PROTOCOL_SETTING_ITEM_ADD_PAGE,
            dp_data[i]);
        sf.page   = page_map[i];
        sf.param1 = i;
        sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
        (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    }
    return 1U;
}

/* ---- DP 148: 页面同步（enum） ---- */
static unsigned char handle_page_sync(unsigned short dp_len, unsigned char *dp_data)
{
    unsigned char val = mcu_get_dp_download_enum(dp_data, dp_len);
    static const HOOCH_PROTOCOL_SettingPage_t page_map[] = {
        HOOCH_PROTOCOL_SETTING_PAGE_PAGE1,
        HOOCH_PROTOCOL_SETTING_PAGE_PAGE2,
        HOOCH_PROTOCOL_SETTING_PAGE_AIR_CONDITIONER,
        HOOCH_PROTOCOL_SETTING_PAGE_FRESH_AIR,  /* fresh_air */
        HOOCH_PROTOCOL_SETTING_PAGE_FLOOR_HEATING,  /* floor_heating */
    };
    HOOCH_PROTOCOL_SettingFrame_t sf;
    init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_CURRENT_DISPLAY_PAGE, val);
    sf.page = (val < 5U) ? page_map[val] : HOOCH_PROTOCOL_SETTING_PAGE_INVALID;
    sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    return 1U;
}

/* ---- DP 149: 总开总关（bool） ---- */
static unsigned char handle_master_sw(unsigned short dp_len, unsigned char *dp_data)
{
    unsigned char sw = mcu_get_dp_download_bool(dp_data, dp_len);
    HOOCH_PROTOCOL_SettingFrame_t sf;
    init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_MASTER_SW, sw);
    sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    return 1U;
}

/* ---- DP 142: 基础设置 (raw: 16byte) ----
 * 布局: [0]上电状态 [1]振动开关 [2]人感上报开关 [3]人感开关 [4]人感倒计时
 *       [5]人感灵敏度 [6-8]指示灯颜色RGB888 [9]指示灯亮度 [10]背光亮度
 *       [11]关闭指示灯 [12]屏幕待机样式 [13-15]水机对应关系
 */
static unsigned char handle_base_set(unsigned short dp_len, unsigned char *dp_data)
{
    if (dp_len < 13U) return 1U;

    /* 新增基础设置字段: 在表末尾加一行 { item, offset, width } 即可,
     * 循环内会自动完成下发。
     * 仅适用于 dp[offset] 直接就是 value 的字段(或 width=3 的 RGB888 拼接);
     * 需要符号扩展 / 查表映射的字段, 仍要单独写一个处理块。 */
    static const struct {
        HOOCH_PROTOCOL_SettingItem_t item;
        unsigned char offset;
        unsigned char width;   /* 字段字节数: RGB888 为 3, 其余为 1 */
    } dispatch_table[] = {
        { HOOCH_PROTOCOL_SETTING_ITEM_KEY_POWER_ON_STATUS,      0U,  1U },
        { HOOCH_PROTOCOL_SETTING_ITEM_VIBRATION_SWITCH,         1U,  1U },
        { HOOCH_PROTOCOL_SETTING_ITEM_SENSOR_REPORT,            2U,  1U },
        { HOOCH_PROTOCOL_SETTING_ITEM_SENSOR_SWITCH,            3U,  1U },
        { HOOCH_PROTOCOL_SETTING_ITEM_SCREEN_OFF_TIME,          4U,  1U },
        { HOOCH_PROTOCOL_SETTING_ITEM_SENSOR_SENSITIVITY,       5U,  1U },
        { HOOCH_PROTOCOL_SETTING_ITEM_INDICATOR_LIGHT_COLOR,    6U,  3U }, /* RGB888: dp[6]/dp[7]/dp[8] */
        { HOOCH_PROTOCOL_SETTING_ITEM_BACKLIGHT_BRIGHTNESS,     9U,  1U }, /* 指示灯亮度 */
        { HOOCH_PROTOCOL_SETTING_ITEM_SCREEN_BRIGHTNESS,        10U, 1U }, /* 背光亮度 */
        { HOOCH_PROTOCOL_SETTING_ITEM_INDICATOR_LIGHT_SWITCH,   11U, 1U }, /* 关闭指示灯 */
        { HOOCH_PROTOCOL_SETTING_ITEM_SCREENSAVER_TYPE,         12U, 1U }, /* 屏幕待机样式 */
    };

    /* 屏幕待机样式: 涂鸦 0=待机熄屏, 1~12=类型一~类型十二 */
    static const HOOCH_PROTOCOL_SettingStandbyStyle_t standby_style_map[] = {
        HOOCH_PROTOCOL_SETTING_STANDBY_STYLE_OFF,              /* 0  待机熄屏 */
        HOOCH_PROTOCOL_SETTING_STANDBY_STYLE_SCREENSAVER_1,    /* 1  类型一 */
        HOOCH_PROTOCOL_SETTING_STANDBY_STYLE_SCREENSAVER_2,    /* 2  类型二 */
        HOOCH_PROTOCOL_SETTING_STANDBY_STYLE_SCREENSAVER_3,    /* 3  类型三 */
        HOOCH_PROTOCOL_SETTING_STANDBY_STYLE_SCREENSAVER_4,    /* 4  类型四 */
        HOOCH_PROTOCOL_SETTING_STANDBY_STYLE_SCREENSAVER_5,    /* 5  类型五 */
        HOOCH_PROTOCOL_SETTING_STANDBY_STYLE_SCREENSAVER_6,    /* 6  类型六 */
        HOOCH_PROTOCOL_SETTING_STANDBY_STYLE_SCREENSAVER_7,    /* 7  类型七 */
        HOOCH_PROTOCOL_SETTING_STANDBY_STYLE_SCREENSAVER_8,    /* 8  类型八 */
        HOOCH_PROTOCOL_SETTING_STANDBY_STYLE_SCREENSAVER_9,    /* 9  类型九 */
        HOOCH_PROTOCOL_SETTING_STANDBY_STYLE_SCREENSAVER_10,   /* 10 类型十 */
        HOOCH_PROTOCOL_SETTING_STANDBY_STYLE_SCREENSAVER_11,   /* 11 类型十一 */
        HOOCH_PROTOCOL_SETTING_STANDBY_STYLE_SCREENSAVER_12,   /* 12 类型十二 */
    };
    unsigned char i;

    for (i = 0U; i < sizeof(dispatch_table) / sizeof(dispatch_table[0]); i++) {
        const unsigned char offset = dispatch_table[i].offset;
        const unsigned char width  = dispatch_table[i].width;
        HOOCH_PROTOCOL_SettingFrame_t sf;

        init_setting_frame(&sf, dispatch_table[i].item, 0U);

        if (width == 3U) {
            /* RGB888: R=dp[offset], G=dp[offset+1], B=dp[offset+2] */
            sf.value = ((uint32_t)dp_data[offset] << 16)
                     | ((uint32_t)dp_data[offset + 1U] << 8)
                     |  (uint32_t)dp_data[offset + 2U];
        } else {
            sf.value = dp_data[offset];
        }

        /* 熄屏时间: 0 表示永不熄屏, 非 0 表示按数值熄屏, 数值放入 value */
        if (dispatch_table[i].item == HOOCH_PROTOCOL_SETTING_ITEM_SCREEN_OFF_TIME) {
            sf.screen_off_time_type = (sf.value == 0U)
                                    ? HOOCH_PROTOCOL_SETTING_SCREEN_OFF_TIME_NEVER
                                    : HOOCH_PROTOCOL_SETTING_SCREEN_OFF_TIME_VALUE;
        }

        /* 屏幕待机样式: 按涂鸦 0~12 映射到待机样式枚举, 超出范围不下发 */
        if (dispatch_table[i].item == HOOCH_PROTOCOL_SETTING_ITEM_SCREENSAVER_TYPE) {
            if (sf.value >= sizeof(standby_style_map) / sizeof(standby_style_map[0])) {
                continue;
            }
            sf.value = (uint32_t)standby_style_map[sf.value];
        }

        sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
        (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    }

    /* 水机对应关系(dp[13..15]): dp[13]=设备类型(0空调 1地暖 2新风),
     * dp[14]=功能(0水阀 1低速 2中速 3高速),
     * dp[15]=继电器MASK(bit0~bit4 对应继电器1~5, 1=吸合) */
    if (dp_len >= 16U) {
        const unsigned char dev        = dp_data[13];
        const unsigned char function   = dp_data[14];
        const unsigned char relay_mask = dp_data[15];

        switch (dev) {
        case 0U: { /* 空调 */
            HOOCH_PROTOCOL_AirConditionerFrame_t af;
            memset(&af, 0, sizeof(af));
            af.channel      = relay_mask;   /* 复用 channel 承接继电器位图 */
            af.control_item = HOOCH_PROTOCOL_AIR_CONDITIONER_CONTROL_ITEM_WATER_UNIT_RELAY_MAP;
            af.value        = function;
            af.source       = HOOCH_PROTOCOL_SOURCE_TUYA;
            (void)HOOCH_PROTOCOL_AirConditioner_DispatchFrame(&af);
            break;
        }
        case 1U: { /* 地暖 */
            HOOCH_PROTOCOL_FloorHeatingFrame_t ff;
            memset(&ff, 0, sizeof(ff));
            ff.channel      = relay_mask;   /* 复用 channel 承接继电器位图 */
            ff.control_item = HOOCH_PROTOCOL_FLOOR_HEATING_CONTROL_ITEM_WATER_UNIT_RELAY_MAP;
            ff.value        = function;
            ff.source       = HOOCH_PROTOCOL_SOURCE_TUYA;
            (void)HOOCH_PROTOCOL_FloorHeating_DispatchFrame(&ff);
            break;
        }
        case 2U: { /* 新风 */
            HOOCH_PROTOCOL_FreshAirFrame_t nf;
            memset(&nf, 0, sizeof(nf));
            nf.channel      = relay_mask;   /* 复用 channel 承接继电器位图 */
            nf.control_item = HOOCH_PROTOCOL_FRESH_AIR_CONTROL_ITEM_WATER_UNIT_RELAY_MAP;
            nf.value        = function;
            nf.source       = HOOCH_PROTOCOL_SOURCE_TUYA;
            (void)HOOCH_PROTOCOL_FreshAir_DispatchFrame(&nf);
            break;
        }
        default:
            break;
        }
    }
    return 1U;
}

/* ---- 涂鸦「绑定类型」→ Hooch 设备类型 ----
 * 涂鸦: 0-水机 1-WX线控 2-WX集控 3-WX485线控 4-WX485集控
 * Hooch: 1-水机 2-HF线控 3-HF线控485 4-HF集控485
 *       (AirConditioner/FreshAir/FloorHeating 三家 Type 枚举取值一致)
 * 注: 涂鸦 WX集控 与 WX485集控 在 Hooch 侧合并为 HF集控485; 未知取值按无效处理。
 */
static HOOCH_PROTOCOL_AirConditionerType_t map_bind_type(unsigned char raw)
{
    switch (raw) {
    case 0U: return HOOCH_PROTOCOL_AIR_CONDITIONER_TYPE_WATER_UNIT;
    case 1U: return HOOCH_PROTOCOL_AIR_CONDITIONER_TYPE_HF_WIRED_CONTROLLER;
    case 2U: /* fall through: WX集控 与 WX485集控 合并 */
    case 4U: return HOOCH_PROTOCOL_AIR_CONDITIONER_TYPE_HF_CENTRAL_CONTROL_485;
    case 3U: return HOOCH_PROTOCOL_AIR_CONDITIONER_TYPE_HF_WIRED_CONTROLLER_485;
    default: return HOOCH_PROTOCOL_AIR_CONDITIONER_TYPE_INVALID;
    }
}

/* 空调绑定类型与集控地址：拆成两项分别下发，集控地址同时直写集控模块 */
static void dispatch_ac_bind(unsigned char raw_type, unsigned char address)
{
    HOOCH_PROTOCOL_AirConditionerFrame_t frame;

    memset(&frame, 0, sizeof(frame));
    frame.channel = 1U;    /* 涂鸦单空调：固定通道 1 */
    frame.source  = HOOCH_PROTOCOL_SOURCE_TUYA;

    frame.control_item = HOOCH_PROTOCOL_AIR_CONDITIONER_CONTROL_ITEM_AC_TYPE;
    frame.value        = (uint16_t)map_bind_type(raw_type);
    if (frame.value != (uint16_t)HOOCH_PROTOCOL_AIR_CONDITIONER_TYPE_INVALID) {
        (void)HOOCH_PROTOCOL_AirConditioner_DispatchFrame(&frame);
    }

    frame.control_item = HOOCH_PROTOCOL_AIR_CONDITIONER_CONTROL_ITEM_CENTRAL_CONTROL_ADDRESS;
    frame.value        = address;
    (void)HOOCH_PROTOCOL_AirConditioner_DispatchFrame(&frame);

    /* 同时直接写入集控模块（不经过空调上报回调），供周期查询单台内机状态使用 */
    hf_zjk_modbus_set_current_ac_addr((uint16_t)address);
}

/* 新风绑定类型与集控地址：拆成两项分别下发 */
static void dispatch_fresh_air_bind(unsigned char raw_type, unsigned char address)
{
    HOOCH_PROTOCOL_FreshAirFrame_t frame;

    memset(&frame, 0, sizeof(frame));
    frame.channel = 1U;    /* 涂鸦单新风：固定通道 1 */
    frame.source  = HOOCH_PROTOCOL_SOURCE_TUYA;

    frame.control_item = HOOCH_PROTOCOL_FRESH_AIR_CONTROL_ITEM_TYPE;
    frame.value        = (uint16_t)(HOOCH_PROTOCOL_FreshAirType_t)map_bind_type(raw_type);
    if (frame.value != (uint16_t)HOOCH_PROTOCOL_FRESH_AIR_TYPE_INVALID) {
        (void)HOOCH_PROTOCOL_FreshAir_DispatchFrame(&frame);
    }

    frame.control_item = HOOCH_PROTOCOL_FRESH_AIR_CONTROL_ITEM_CENTRAL_CONTROL_ADDRESS;
    frame.value        = address;
    (void)HOOCH_PROTOCOL_FreshAir_DispatchFrame(&frame);
}

/* 地暖绑定类型与集控地址：拆成两项分别下发 */
static void dispatch_floor_bind(unsigned char raw_type, unsigned char address)
{
    HOOCH_PROTOCOL_FloorHeatingFrame_t frame;

    memset(&frame, 0, sizeof(frame));
    frame.channel = 1U;    /* 涂鸦单地暖：固定通道 1 */
    frame.source  = HOOCH_PROTOCOL_SOURCE_TUYA;

    frame.control_item = HOOCH_PROTOCOL_FLOOR_HEATING_CONTROL_ITEM_TYPE;
    frame.value        = (uint16_t)(HOOCH_PROTOCOL_FloorHeatingType_t)map_bind_type(raw_type);
    if (frame.value != (uint16_t)HOOCH_PROTOCOL_FLOOR_HEATING_TYPE_INVALID) {
        (void)HOOCH_PROTOCOL_FloorHeating_DispatchFrame(&frame);
    }

    frame.control_item = HOOCH_PROTOCOL_FLOOR_HEATING_CONTROL_ITEM_CENTRAL_CONTROL_ADDRESS;
    frame.value        = address;
    (void)HOOCH_PROTOCOL_FloorHeating_DispatchFrame(&frame);
}

/* 空调阀常开常闭：0=常开 1=常闭，经空调控制项下发 */
static void dispatch_ac_relay_type(unsigned char relay_type)
{
    HOOCH_PROTOCOL_AirConditionerFrame_t frame;

    memset(&frame, 0, sizeof(frame));
    frame.channel      = 1U;    /* 涂鸦单空调：固定通道 1 */
    frame.source       = HOOCH_PROTOCOL_SOURCE_TUYA;
    frame.control_item = HOOCH_PROTOCOL_AIR_CONDITIONER_CONTROL_ITEM_RELAY_TYPE;
    frame.value        = relay_type;
    (void)HOOCH_PROTOCOL_AirConditioner_DispatchFrame(&frame);
}

/* 地暖阀常开常闭：0=常开 1=常闭，经地暖控制项下发 */
static void dispatch_floor_relay_type(unsigned char relay_type)
{
    HOOCH_PROTOCOL_FloorHeatingFrame_t frame;

    memset(&frame, 0, sizeof(frame));
    frame.channel      = 1U;    /* 涂鸦单地暖：固定通道 1 */
    frame.source       = HOOCH_PROTOCOL_SOURCE_TUYA;
    frame.control_item = HOOCH_PROTOCOL_FLOOR_HEATING_CONTROL_ITEM_RELAY_TYPE;
    frame.value        = relay_type;
    (void)HOOCH_PROTOCOL_FloorHeating_DispatchFrame(&frame);
}

/* 窗帘行程反向：1byte 位图, bit0~bit7 对应窗帘1~8, 1=反向 0=不反向 */
static void dispatch_curtain_travel_reverse(unsigned char reverse_map)
{
    HOOCH_PROTOCOL_CurtainFrame_t frame;
    unsigned char i;

    memset(&frame, 0, sizeof(frame));
    frame.source       = HOOCH_PROTOCOL_SOURCE_TUYA;
    frame.control_item = HOOCH_PROTOCOL_CURTAIN_CONTROL_ITEM_TRAVEL_REVERSE;

    for (i = 0U; i < 8U; i++) {
        frame.key   = (HOOCH_PROTOCOL_CurtainKey_t)(HOOCH_PROTOCOL_CURTAIN_KEY_1 + i);
        frame.value = (uint16_t)((reverse_map >> i) & 0x01U);
        (void)HOOCH_PROTOCOL_Curtain_DispatchFrame(&frame);
    }
}

/* ---- DP 143: 高级设置 (raw: 8byte 旧版本 / 14byte 新版本) ----
 * 布局: [0]指示灯高亮 0~100
 *       [1-5]页面排序(5byte "12345")
 *       [6]温度传感器矫正(int8 -10~+10)
 *       [7]湿度传感器矫正(int8 -20%~+20%)
 *       [8]空调绑定类型  [9]空调地址
 *       [10]新风绑定类型 [11]新风地址
 *       [12]地暖绑定类型 [13]地暖地址
 *       [14]面板页面锁(0/1)
 *       [15-16]不支持功能项(2byte 大端, bit0~bit9, 仅上报使用, 此处不解析)
 *       [17]氛围灯特效(1呼吸 2色彩交替 3快亮快灭 4灯光环绕)
 *       [18]氛围灯亮度与开关(bit7 使能, bit0-6 亮度10~100)
 *       [19]按键指示灯效果(1默认 2呼吸)
 *       [20]空调阀常开常闭(0常开 1常闭)
 *       [21]地暖阀常开常闭(0常开 1常闭)
 *       [22]窗帘行程反向(1byte 位图, bit0~bit7 对应窗帘1~8, 1反向 0不反向)
 * 注: [8]~[22] 为新增字段, 旧固件仅下发 8byte/14byte/16byte/18byte, 长度不足时跳过。
 */
static unsigned char handle_adv_set(unsigned short dp_len, unsigned char *dp_data)
{
    static const HOOCH_PROTOCOL_SettingKeyBacklightEffect_t effect_map[5] = {

        HOOCH_PROTOCOL_SETTING_KEY_BACKLIGHT_EFFECT_DEFAULT,     /* 1 默认 */
        HOOCH_PROTOCOL_SETTING_KEY_BACKLIGHT_EFFECT_BREATHING,       /* 2 呼吸 */
        HOOCH_PROTOCOL_SETTING_KEY_BACKLIGHT_EFFECT_COLOR_ALTERNATE, /* 3 色彩交替 */
        HOOCH_PROTOCOL_SETTING_KEY_BACKLIGHT_EFFECT_FAST_BLINK,      /* 4 快亮快灭 */
        HOOCH_PROTOCOL_SETTING_KEY_BACKLIGHT_EFFECT_LIGHT_ROTATION,  /* 5 灯光环绕 */
    };



    HOOCH_PROTOCOL_SettingFrame_t sf;

    /* 新增高级设置字段的写法(以新增 [20][21] 两字节字段为例):
     *   1) 在上方帧布局注释里补一行 [20-21];
     *   2) 在下面按偏移递增插入一个块:
     *        if (dp_len >= 22U) {
     *            init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_XXX, 0U);
     *            sf.value  = ((uint32_t)dp_data[20] << 8) | dp_data[21];
     *            sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
     *            (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
     *        }
     * 注: 每个字段必须先做 dp_len 长度守卫, 否则短帧会读到 dp_data 之外。 */

    if (dp_len < 8U) return 1U;

    /* [0] 指示灯高亮 0~100 */
    init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_BACKLIGHT_BRIGHTNESS_HIGHLIGHT,
                       dp_data[0]);
    sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);

    /* [1-5] 页面排序 (5byte) */
    init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_PAGE_ORDER, 0U);
    memset(sf.data, 0, sizeof(sf.data));
    memcpy(sf.data, &dp_data[1], 5U);
    sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);

    /* [6] 温度传感器矫正: int8 符号扩展后存入 value */
    init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_TEMPERATURE_CALIBRATION, 0U);
    sf.value = (uint32_t)(int32_t)(int8_t)dp_data[6];
    sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);

    /* [7] 湿度传感器矫正: int8 符号扩展后存入 value */
    init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_HUMIDITY_CALIBRATION, 0U);
    sf.value = (uint32_t)(int32_t)(int8_t)dp_data[7];
    sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);

    /* ---- 以下为新增字段，旧固件只下发 8byte，长度不足时跳过 ---- */
    if (dp_len >= 14U) {

        /* [8][9] 空调绑定类型 / 空调地址 */
        dispatch_ac_bind(dp_data[8], dp_data[9]);

        /* [10][11] 新风绑定类型 / 新风地址 */
        dispatch_fresh_air_bind(dp_data[10], dp_data[11]);

        /* [12][13] 地暖绑定类型 / 地暖地址 */
        dispatch_floor_bind(dp_data[12], dp_data[13]);
    }

    /* [14] 面板页面锁 0/1 (长度不足时跳过) */
    if (dp_len >= 16U) {
        init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_PANEL_PAGE_LOCK, dp_data[14]);
        sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
        (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    }

    /* [15-16] 为不支持功能项(仅上报使用, 不解析) */

    /* [17] 氛围灯特效: 涂鸦 1~4 转换为 HOOCH 枚举 (长度不足时跳过) */
    if (dp_len >= 18U) {
        init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_KEY_BACKLIGHT_EFFECT, 0U);
        sf.value = (dp_data[17] >= 1U && dp_data[17] <= 4U)
                 ? (uint32_t)effect_map[dp_data[17] - 1U]
                 : (uint32_t)HOOCH_PROTOCOL_SETTING_KEY_BACKLIGHT_EFFECT_INVALID;
        sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
        (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    }

    /* [18] 氛围灯亮度与开关: bit7=开关(1开/0关), bit0-6=亮度(10~100)
     *      同一字节拆成两个设置项下发 (长度不足时跳过) */
    if (dp_len >= 19U) {
        init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_AMBIENCE_LIGHT_EFFECT_SWITCH,
                           ((dp_data[18] & 0x80U) != 0U) ? 1U : 0U);
        sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
        (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);

        init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_AMBIENCE_LIGHT_BRIGHTNESS,
                           (unsigned char)(dp_data[18] & 0x7FU));
        sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
        (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    }

    /* [19] 按键指示灯效果: 涂鸦 1-默认 2-呼吸 转换为 HOOCH 枚举 (长度不足时跳过) */
    if (dp_len >= 20U) {
        init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_KEY_INDICATOR_LIGHT_EFFECT, 0U);
        switch (dp_data[19]) {
        case 1U:
            sf.value = (uint32_t)HOOCH_PROTOCOL_SETTING_KEY_BACKLIGHT_EFFECT_DEFAULT;
            break;
        case 2U:
            sf.value = (uint32_t)HOOCH_PROTOCOL_SETTING_KEY_BACKLIGHT_EFFECT_BREATHING;
            break;
        default:
            sf.value = (uint32_t)HOOCH_PROTOCOL_SETTING_KEY_BACKLIGHT_EFFECT_INVALID;
            break;
        }
        sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
        (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    }

    /* [20] 空调阀常开常闭: 0=常开 1=常闭 (长度不足时跳过) */
    if (dp_len >= 21U) {
        dispatch_ac_relay_type(dp_data[20]);
    }

    /* [21] 地暖阀常开常闭: 0=常开 1=常闭 (长度不足时跳过) */
    if (dp_len >= 22U) {
        dispatch_floor_relay_type(dp_data[21]);
    }

    /* [22] 窗帘行程反向: 1byte 位图, bit0~bit7 对应窗帘1~8 (长度不足时跳过) */
    if (dp_len >= 23U) {
        dispatch_curtain_travel_reverse(dp_data[22]);
    }

    return 1U;
}





unsigned char tuya_dp_dispatch_setting(unsigned char dp_id, unsigned char dp_type,
                                       unsigned short dp_len, unsigned char *dp_data)
{
    (void)dp_type;

    switch (dp_id) {
    case DPID_THEME:      return handle_theme(dp_len, dp_data);
    case DPID_CHILD_LOCK: return handle_child_lock(dp_len, dp_data);
    case DPID_JOG_TIME:   return handle_jog_time(dp_len, dp_data);
    case DPID_PAGE_MGR:   return handle_page_mgr(dp_len, dp_data);
    case DPID_PAGE_SYNC:  return handle_page_sync(dp_len, dp_data);
    case DPID_MASTER_SW:  return handle_master_sw(dp_len, dp_data);
    case DPID_BASE_SET:   return handle_base_set(dp_len, dp_data);
    case DPID_ADV_SET:    return handle_adv_set(dp_len, dp_data);
    default: break;
    }
    return 0U;
}

#endif /* HOOCH_PROTOCOL_ENABLE_TUYA */
