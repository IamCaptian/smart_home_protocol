#include "hooch_protocol_config.h"

#if HOOCH_PROTOCOL_ENABLE_TUYA

/*
 * Tuya DP Dispatch — Key Mode & Key Name (DP 139, 145)
 */
#include "tuya_device_key.h"
#include "protocol.h"
#include "hooch_key_mode.h"
#include "hooch_key_name.h"
#include "hooch_setting.h"
#include <string.h>

/* ---- DP 139: 按键模式 (raw: 2byte) ---- */
static unsigned char handle_key_mode(unsigned short dp_len, unsigned char *dp_data)
{
    /* dp_data[0]: 按键通道 (1-based: 1~8)，dp_data[1]: 按键模式 (0-based) */
    if (dp_len < 2U || dp_data[0] < 1U || dp_data[0] > 8U) return 0U;
    HOOCH_PROTOCOL_KeyModeKey_t key = (HOOCH_PROTOCOL_KeyModeKey_t)(dp_data[0]);

    /* Tuya 按键模式 → Hooch KeyModeType
     *  0~3: switch_1~4          → NORMAL_SWITCH + RELAY_CONFIG
     *  4~7: unreal_switch_1~4   → WIRELESS_SWITCH
     *  8~11:jog_1~4             → MOMENTARY_SWITCH
     *  12:  light               → DIMMER_SWITCH
     *  13:  curtain             → CURTAIN_SWITCH
     *  14:  scene               → SCENARIO_SWITCH */
    HOOCH_PROTOCOL_KeyModeType_t type;
    if (dp_data[1] <= 3U) {
        type = HOOCH_PROTOCOL_KEY_MODE_TYPE_NORMAL_SWITCH;
    } else if (dp_data[1] <= 7U) {
        type = HOOCH_PROTOCOL_KEY_MODE_TYPE_VIRTUAL_SWITCH;
    } else if (dp_data[1] <= 11U) {
        type = HOOCH_PROTOCOL_KEY_MODE_TYPE_MOMENTARY_SWITCH;
    } else if (dp_data[1] == 12U) {
        type = HOOCH_PROTOCOL_KEY_MODE_TYPE_DIMMER_SWITCH;
    } else if (dp_data[1] == 13U) {
        type = HOOCH_PROTOCOL_KEY_MODE_TYPE_CURTAIN_SWITCH;
    } else if (dp_data[1] == 14U) {
        type = HOOCH_PROTOCOL_KEY_MODE_TYPE_SCENARIO_SWITCH;
    }else {
        return 0U;
    }
    (void)HOOCH_PROTOCOL_KeyMode_Send(key, HOOCH_PROTOCOL_KEY_MODE_POWER_ON_MEMORY, type);

    /* 如果是 switch_1~4 (NORMAL_SWITCH)，同步进一次 RELAY_CONFIG  */
    if (dp_data[1] <= 3U) {
        HOOCH_PROTOCOL_SettingFrame_t sf;
        sf.item                 = HOOCH_PROTOCOL_SETTING_ITEM_KEY_RELAY_MAPPING;
        sf.value               = key;
        sf.screen_off_time_type = HOOCH_PROTOCOL_SETTING_SCREEN_OFF_TIME_INVALID;
        sf.page                = HOOCH_PROTOCOL_SETTING_PAGE_INVALID;
        sf.param1              = dp_data[1];
        sf.param2              = 0U;
        sf.param3              = 0U;
        sf.param4              = 0U;
        sf.sequence            = 0U;
        sf.valid               = 0U;
        (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    }

    /* 如果是 jog_1~4 (MOMENTARY_SWITCH)，也进一次 RELAY_CONFIG  */
    if (dp_data[1] >= 8U && dp_data[1] <= 11U) {
        HOOCH_PROTOCOL_SettingFrame_t sf;
        sf.item                 = HOOCH_PROTOCOL_SETTING_ITEM_KEY_RELAY_MAPPING;
        sf.value               = key;
        sf.screen_off_time_type = HOOCH_PROTOCOL_SETTING_SCREEN_OFF_TIME_INVALID;
        sf.page                = HOOCH_PROTOCOL_SETTING_PAGE_INVALID;
        sf.param1              = dp_data[1] - 8U;
        sf.param2              = 0U;
        sf.param3              = 0U;
        sf.param4              = 0U;
        sf.sequence            = 0U;
        sf.valid               = 0U;
        (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    }
    return 1U;
}

/* ---- DP 145: 按键名称 (raw) ----
 * Byte0: 按键通道(枚举: 1~8, switch_1~switch_8)
 * Byte1: 对应图标(0/1/2/3/4/5..)
 * Byte2: 字符串字节数(实测不含 '\0')
 * Byte3..: UTF-8 字符串
 * 末字节: 按键模式(0=开关类, 1=情景类)
 */
static unsigned char handle_key_name(unsigned short dp_len, unsigned char *dp_data)
{
    HOOCH_PROTOCOL_KeyNameFrame_t frame;
    unsigned char name_total_len;
    uint16_t copy_len;

    /* 通道 + 图标 + 字符串总字节数 + 至少 '\0' + 按键模式 */
    if (dp_len < 5U) return 0U;

    frame.key = (HOOCH_PROTOCOL_KeyNameKey_t)(dp_data[0]);
    frame.icon_index = (HOOCH_PROTOCOL_KeyNameIconIndex_t)dp_data[1];
    /* Key 1~4 → Page One, Key 5~8 → Page Two */
    if (frame.key >= HOOCH_PROTOCOL_KEY_NAME_KEY_1 && frame.key <= HOOCH_PROTOCOL_KEY_NAME_KEY_4) {
        frame.page = HOOCH_PROTOCOL_KEY_NAME_PAGE_ONE;
    } else if (frame.key >= HOOCH_PROTOCOL_KEY_NAME_KEY_5 && frame.key <= HOOCH_PROTOCOL_KEY_NAME_KEY_8) {
        frame.page = HOOCH_PROTOCOL_KEY_NAME_PAGE_TWO;
    } else {
        frame.page = HOOCH_PROTOCOL_KEY_NAME_PAGE_INVALID;
    }

    frame.delivery = (frame.key == HOOCH_PROTOCOL_KEY_NAME_KEY_INVALID)
                     ? HOOCH_PROTOCOL_KEY_NAME_DELIVERY_OFFSCREEN_TEXT
                     : HOOCH_PROTOCOL_KEY_NAME_DELIVERY_KEY;

    /* Byte2 为字符串字节数(实测不含 '\0'; 若含 '\0' 也兼容, 只是多拷一个 00) */
    name_total_len = dp_data[2];
    copy_len = (uint16_t)name_total_len;
    if (copy_len > (HOOCH_PROTOCOL_KEY_NAME_MAX_LENGTH - 1U))
        copy_len = (HOOCH_PROTOCOL_KEY_NAME_MAX_LENGTH - 1U);
    /* 末字节留给按键模式 */
    if (copy_len > (uint16_t)(dp_len - 4U))
        copy_len = (uint16_t)(dp_len - 4U);
    if (copy_len > 0U) {
        (void)memcpy(frame.name, &dp_data[3], copy_len);
    }
    frame.name[copy_len] = '\0';

    /* 末字节: 按键模式(0=开关类, 1=情景类) -> 图标类型 */
    frame.icon_type = HOOCH_PROTOCOL_KEY_NAME_ICON_TYPE_INVALID;
    if ((uint16_t)(3U + name_total_len) < dp_len) {
        switch (dp_data[3U + name_total_len]) {
        case 0U: frame.icon_type = HOOCH_PROTOCOL_KEY_NAME_ICON_TYPE_SWITCH; break;
        case 1U: frame.icon_type = HOOCH_PROTOCOL_KEY_NAME_ICON_TYPE_SCENE;  break;
        default: break;
        }
    }

    frame.sequence = 0U;
    frame.valid    = 0U;
    HOOCH_PROTOCOL_KeyName_SetFrame(&frame);
    return 1U;
}

unsigned char tuya_dp_dispatch_key(unsigned char dp_id, unsigned char dp_type,
                                   unsigned short dp_len, unsigned char *dp_data)
{
    (void)dp_type;

    switch (dp_id) {
    case DPID_KEY_MODE: return handle_key_mode(dp_len, dp_data);
    case DPID_KEY_NAME: return handle_key_name(dp_len, dp_data);
    default: break;
    }
    return 0U;
}

#endif /* HOOCH_PROTOCOL_ENABLE_TUYA */
