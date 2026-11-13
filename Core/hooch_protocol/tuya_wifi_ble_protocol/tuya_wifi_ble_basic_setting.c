#include "hooch_protocol_config.h"

#if HOOCH_PROTOCOL_ENABLE_TUYA_WIFI_BLE

/*
 * Tuya Wi-Fi/BLE DP Dispatch — Basic Settings (DP 30~44)
 *
 * 30~35 开关1~6倒计时 -> KEY_COUNTDOWN（value = 秒, 0 = 取消; channel = 1~6）
 */
#include "tuya_wifi_ble_basic_setting.h"
#include "protocol_ty_wifi_ble.h"
#include "mcu_api_ty_wifi_ble.h"
#include "hooch_setting.h"

/* 填充 SettingFrame 公共字段 */
static void init_setting_frame(HOOCH_PROTOCOL_SettingFrame_t *sf,
                               HOOCH_PROTOCOL_SettingItem_t item,
                               uint32_t value)
{
    sf->item                 = item;
    sf->value                = value;
    sf->screen_off_time_type = HOOCH_PROTOCOL_SETTING_SCREEN_OFF_TIME_NEVER;
    sf->page                 = HOOCH_PROTOCOL_SETTING_PAGE_SWITCH;
    sf->param1               = 0U;
    sf->param2               = 0U;
    sf->param3               = 0U;
    sf->param4               = 0U;
    sf->sequence             = 0U;
    sf->valid                = 0U;
    sf->channel              = 0U;
}

/* ---- DP 36: 背光开关（bool） ---- */
static uint8_t handle_backlight_switch(uint16_t dp_len, const uint8_t *dp_data)
{
    unsigned char on = mcu_get_dp_download_bool(dp_data, dp_len);
    HOOCH_PROTOCOL_SettingFrame_t sf;
    init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_BACKLIGHT_SWITCH, on);
    sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    return 1U;
}

/* ---- DP 37: 指示灯状态设置（enum） ---- */
static uint8_t handle_light_mode(uint16_t dp_len, const uint8_t *dp_data)
{
    unsigned char mode = mcu_get_dp_download_enum(dp_data, dp_len);
    HOOCH_PROTOCOL_SettingFrame_t sf;
    init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_KEY_STATUS_LIGHT, mode);
    sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    return 1U;
}

/* ---- DP 38: 上电状态设置（enum，全部开关） ---- */
static uint8_t handle_relay_status(uint16_t dp_len, const uint8_t *dp_data)
{
    unsigned char status = mcu_get_dp_download_enum(dp_data, dp_len);
    HOOCH_PROTOCOL_SettingFrame_t sf;
    init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_KEY_POWER_ON_STATUS, status);
    sf.source = HOOCH_PROTOCOL_SOURCE_TUYA;
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    return 1U;
}

/* ---- DP 39~44: 开关1~6 上电状态（enum，逐路） ---- */
static uint8_t handle_relay_status_channel(uint8_t channel,
                                           uint16_t dp_len,
                                           const uint8_t *dp_data)
{
    unsigned char status = mcu_get_dp_download_enum(dp_data, dp_len);
    HOOCH_PROTOCOL_SettingFrame_t sf;
    init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_KEY_POWER_ON_STATE, status);
    sf.channel = channel;
    sf.source  = HOOCH_PROTOCOL_SOURCE_TUYA;
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    return 1U;
}

/* ---- DP 30~35: 开关1~6 倒计时（value，单位秒，0=取消） ---- */
static uint8_t handle_countdown_channel(uint8_t channel,
                                        uint16_t dp_len,
                                        const uint8_t *dp_data)
{
    uint32_t seconds = mcu_get_dp_download_value(dp_data, dp_len);
    HOOCH_PROTOCOL_SettingFrame_t sf;
    init_setting_frame(&sf, HOOCH_PROTOCOL_SETTING_ITEM_KEY_COUNTDOWN, seconds);
    sf.channel = channel;
    sf.source  = HOOCH_PROTOCOL_SOURCE_TUYA;
    (void)HOOCH_PROTOCOL_Setting_SetFrame(&sf);
    return 1U;
}

uint8_t tuya_wifi_ble_dp_dispatch_setting(uint8_t dp_id,
                                          const uint8_t *dp_data,
                                          uint16_t dp_len)
{
    switch (dp_id) {
    case DPID_COUNTDOWN_1:      return handle_countdown_channel(1U, dp_len, dp_data);
    case DPID_COUNTDOWN_2:      return handle_countdown_channel(2U, dp_len, dp_data);
    case DPID_COUNTDOWN_3:      return handle_countdown_channel(3U, dp_len, dp_data);
    case DPID_COUNTDOWN_4:      return handle_countdown_channel(4U, dp_len, dp_data);
    case DPID_COUNTDOWN_5:      return handle_countdown_channel(5U, dp_len, dp_data);
    case DPID_COUNTDOWN_6:      return handle_countdown_channel(6U, dp_len, dp_data);
    case DPID_BACKLIGHT_SWITCH: return handle_backlight_switch(dp_len, dp_data);
    case DPID_LIGHT_MODE:       return handle_light_mode(dp_len, dp_data);
    case DPID_RELAY_STATUS:     return handle_relay_status(dp_len, dp_data);
    case DPID_RELAY_STATUS_1:   return handle_relay_status_channel(1U, dp_len, dp_data);
    case DPID_RELAY_STATUS_2:   return handle_relay_status_channel(2U, dp_len, dp_data);
    case DPID_RELAY_STATUS_3:   return handle_relay_status_channel(3U, dp_len, dp_data);
    case DPID_RELAY_STATUS_4:   return handle_relay_status_channel(4U, dp_len, dp_data);
    case DPID_RELAY_STATUS_5:   return handle_relay_status_channel(5U, dp_len, dp_data);
    case DPID_RELAY_STATUS_6:   return handle_relay_status_channel(6U, dp_len, dp_data);
    default: break;
    }
    return 0U;
}

#endif /* HOOCH_PROTOCOL_ENABLE_TUYA_WIFI_BLE */
