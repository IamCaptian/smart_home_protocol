/*
 * Xiaomi 86 Box — 设置项处理
 *
 * 把 86box 协议中的按键类设置统一转换为 HOOCH 设置项:
 *   互控功能          -> HOOCH_PROTOCOL_SETTING_ITEM_INTERLOCK_FUNCTION
 *   通电后默认状态    -> HOOCH_PROTOCOL_SETTING_ITEM_KEY_POWER_ON_STATE
 *   转回弹/转无线开关 -> HOOCH_PROTOCOL_KeyMode (按键模式)
 *   设备名称          -> HOOCH_PROTOCOL_SETTING_ITEM_DEVICE_NAME
 *   按键名称/按键图标 -> HOOCH_PROTOCOL_KeyName
 */
#ifndef XIAOMI_86BOX_DEVICE_SETTING_H
#define XIAOMI_86BOX_DEVICE_SETTING_H

#include "xiaomi_86box_device_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 上电状态原值(灯 0x07 设置上电状态 / 开关 0x03 设置参数 参数1) */
typedef enum
{
    XIAOMI_86BOX_SETTING_POWER_ON_MEMORY  = 0U,    /* 断电记忆 */
    XIAOMI_86BOX_SETTING_POWER_ON_OFF     = 1U,    /* 上电关闭 */
    XIAOMI_86BOX_SETTING_POWER_ON_ON      = 2U,    /* 上电打开 */
    XIAOMI_86BOX_SETTING_POWER_ON_INVALID = 0xFFU, /* 无效 */
} xiaomi_86box_setting_power_on_t;

/* 按键模式原值(开关 0x03 设置参数 参数2) */
typedef enum
{
    XIAOMI_86BOX_SETTING_KEY_MODE_WIRED_WIRELESS = 0U,    /* 有线和无线开关 */
    XIAOMI_86BOX_SETTING_KEY_MODE_WIRELESS       = 1U,    /* 转无线开关 */
    XIAOMI_86BOX_SETTING_KEY_MODE_MOMENTARY      = 2U,    /* 转回弹(凌动)开关 */
    XIAOMI_86BOX_SETTING_KEY_MODE_INVALID        = 0xFFU, /* 无效 */
} xiaomi_86box_setting_key_mode_t;

/* 指定按键上电后状态: value=上电状态, channel=按键号, page 按设备类型填 */
void xiaomi_86box_setting_dispatch_power_on(uint8_t device_type,
                                            uint8_t key,
                                            uint8_t raw_state);

/* 按键模式设置: key=0 表示设备内全部按键 */
void xiaomi_86box_setting_dispatch_key_mode(uint8_t device_type,
                                            uint8_t key,
                                            uint8_t raw_power_on,
                                            uint8_t raw_mode);

/* 互控功能设置项 */
void xiaomi_86box_setting_dispatch_interlock(uint8_t raw_action);

/* 设备名称设置项 (UTF-8, 最长 HOOCH_PROTOCOL_SETTING_DEVICE_NAME_MAX_LENGTH 字节) */
void xiaomi_86box_setting_dispatch_device_name(const char *name);

/* 按键名称/按键图标 */
void xiaomi_86box_setting_dispatch_key_name(const HOOCH_PROTOCOL_KeyNameFrame_t *frame);

#ifdef __cplusplus
}
#endif

#endif /* XIAOMI_86BOX_DEVICE_SETTING_H */
