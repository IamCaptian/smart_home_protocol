/*
 * Tuya Wi-Fi/BLE DP Dispatch — Basic Settings (DP 36~44)
 *
 * 设置项 DP 下发处理 → HOOCH Setting：
 *   36 背光开关          -> BACKLIGHT_SWITCH
 *   37 指示灯状态设置    -> KEY_STATUS_LIGHT
 *   38 上电状态设置      -> KEY_POWER_ON_STATUS
 *   39~44 各路上电状态   -> KEY_POWER_ON_STATE（channel = 1~6）
 *   30~35 开关1~6倒计时  -> KEY_COUNTDOWN（value = 秒, 0 = 取消; channel = 1~6）
 */
#ifndef TUYA_WIFI_BLE_BASIC_SETTING_H
#define TUYA_WIFI_BLE_BASIC_SETTING_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * @brief  处理设置项相关的涂鸦 DP 下发 (DPID_BACKLIGHT_SWITCH ~ DPID_RELAY_STATUS_6)
 * @param  dp_id   涂鸦 DP ID
 * @param  dp_data DP 数据指针
 * @param  dp_len  DP 数据长度
 * @return 1=已处理, 0=未匹配到
 */
uint8_t tuya_wifi_ble_dp_dispatch_setting(uint8_t dp_id,
                                          const uint8_t *dp_data,
                                          uint16_t dp_len);

#ifdef __cplusplus
}
#endif

#endif /* TUYA_WIFI_BLE_BASIC_SETTING_H */
