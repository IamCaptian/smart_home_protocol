#include "hooch_protocol_config.h"

#if HOOCH_PROTOCOL_ENABLE_XIAOMI_86BOX

/*
 * Xiaomi 86 Box — 设置项处理
 */
#include "xiaomi_86box_device_setting.h"

#include <string.h>

/* 填充设置帧公共字段 */
static void xiaomi_86box_setting_frame_init(HOOCH_PROTOCOL_SettingFrame_t *frame,
                                            HOOCH_PROTOCOL_SettingItem_t item)
{
    memset(frame, 0, sizeof(*frame));
    frame->item = item;
    frame->page = HOOCH_PROTOCOL_SETTING_PAGE_INVALID;
    frame->screen_off_time_type = HOOCH_PROTOCOL_SETTING_SCREEN_OFF_TIME_INVALID;
    frame->param1 = 0xFFU;
    frame->param2 = 0xFFU;
    frame->param3 = 0xFFU;
    frame->param4 = 0xFFU;
    frame->source = HOOCH_PROTOCOL_SOURCE_XIAOMI;
}

/* 86box 上电状态原值 -> HOOCH 按键模式上电状态 */
static HOOCH_PROTOCOL_KeyModePowerOnStatus_t xiaomi_86box_setting_power_on_status(
    uint8_t raw_state)
{
    switch (raw_state)
    {
    case XIAOMI_86BOX_SETTING_POWER_ON_MEMORY:
        return HOOCH_PROTOCOL_KEY_MODE_POWER_ON_MEMORY;
    case XIAOMI_86BOX_SETTING_POWER_ON_OFF:
        return HOOCH_PROTOCOL_KEY_MODE_POWER_ON_OFF;
    case XIAOMI_86BOX_SETTING_POWER_ON_ON:
        return HOOCH_PROTOCOL_KEY_MODE_POWER_ON_ON;
    default:
        return HOOCH_PROTOCOL_KEY_MODE_POWER_ON_INVALID;
    }
}

/* 86box 按键模式原值 -> HOOCH 按键模式类型 */
static HOOCH_PROTOCOL_KeyModeType_t xiaomi_86box_setting_key_mode_type(uint8_t raw_mode)
{
    switch (raw_mode)
    {
    case XIAOMI_86BOX_SETTING_KEY_MODE_WIRED_WIRELESS:
        return HOOCH_PROTOCOL_KEY_MODE_TYPE_WIRED_WIRELESS_SWITCH;
    case XIAOMI_86BOX_SETTING_KEY_MODE_WIRELESS:
        return HOOCH_PROTOCOL_KEY_MODE_TYPE_WIRELESS_SWITCH;
    case XIAOMI_86BOX_SETTING_KEY_MODE_MOMENTARY:
        return HOOCH_PROTOCOL_KEY_MODE_TYPE_DYNAMIC_SWITCH; /* 凌动(回弹)开关 */
    default:
        return HOOCH_PROTOCOL_KEY_MODE_TYPE_INVALID;
    }
}

void xiaomi_86box_setting_dispatch_power_on(uint8_t device_type,
                                            uint8_t key,
                                            uint8_t raw_state)
{
    HOOCH_PROTOCOL_SettingFrame_t frame;

    if (raw_state > (uint8_t)XIAOMI_86BOX_SETTING_POWER_ON_ON)
    {
        return;
    }

    xiaomi_86box_setting_frame_init(&frame,
                                    HOOCH_PROTOCOL_SETTING_ITEM_KEY_POWER_ON_STATE);
    frame.value = raw_state;
    frame.channel = key;
    frame.page = xiaomi_86box_page_from_device_type(device_type);
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&frame);

    xiaomi_86box_cache_set(device_type, key,
                           XIAOMI_86BOX_CACHE_POWER_ON, raw_state);
}

void xiaomi_86box_setting_dispatch_key_mode(uint8_t device_type,
                                            uint8_t key,
                                            uint8_t raw_power_on,
                                            uint8_t raw_mode)
{
    HOOCH_PROTOCOL_KeyModePowerOnStatus_t power_on =
        xiaomi_86box_setting_power_on_status(raw_power_on);
    HOOCH_PROTOCOL_KeyModeType_t type = xiaomi_86box_setting_key_mode_type(raw_mode);
    uint8_t first_key;
    uint8_t last_key;
    uint8_t index;

    if (power_on == HOOCH_PROTOCOL_KEY_MODE_POWER_ON_INVALID)
    {
        return;
    }

    if (key == 0U)
    {
        first_key = 1U;
        last_key = XIAOMI_86BOX_SWITCH_KEY_COUNT;
    }
    else
    {
        first_key = key;
        last_key = key;
    }

    for (index = first_key; index <= last_key; index++)
    {
        if (type != HOOCH_PROTOCOL_KEY_MODE_TYPE_INVALID)
        {
            (void)HOOCH_PROTOCOL_KeyMode_Send((HOOCH_PROTOCOL_KeyModeKey_t)index,
                                              power_on, type);
        }

        xiaomi_86box_setting_dispatch_power_on(device_type, index, raw_power_on);
    }
}

void xiaomi_86box_setting_dispatch_interlock(uint8_t raw_action)
{
    HOOCH_PROTOCOL_SettingFrame_t frame;

    xiaomi_86box_setting_frame_init(&frame,
                                    HOOCH_PROTOCOL_SETTING_ITEM_INTERLOCK_FUNCTION);
    frame.value = raw_action;
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&frame);
}

void xiaomi_86box_setting_dispatch_device_name(const char *name)
{
    HOOCH_PROTOCOL_SettingFrame_t frame;
    size_t name_len;

    if (name == NULL)
    {
        return;
    }

    name_len = strlen(name);
    if (name_len > HOOCH_PROTOCOL_SETTING_DEVICE_NAME_MAX_LENGTH)
    {
        name_len = HOOCH_PROTOCOL_SETTING_DEVICE_NAME_MAX_LENGTH;
    }

    xiaomi_86box_setting_frame_init(&frame,
                                    HOOCH_PROTOCOL_SETTING_ITEM_DEVICE_NAME);
    memcpy(frame.device_name, name, name_len);
    frame.device_name[name_len] = '\0';
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&frame);
}

void xiaomi_86box_setting_dispatch_key_name(const HOOCH_PROTOCOL_KeyNameFrame_t *frame)
{
    if (frame == NULL)
    {
        return;
    }

    (void)HOOCH_PROTOCOL_KeyName_SetFrame(frame);
}

#endif /* HOOCH_PROTOCOL_ENABLE_XIAOMI_86BOX */
