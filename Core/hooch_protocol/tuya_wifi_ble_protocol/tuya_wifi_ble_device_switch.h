/*
 * Tuya Wi-Fi/BLE DP Dispatch — Switch (DP 24~29 / 开关1~6)
 *
 * 开关 DP 下发处理：将涂鸦 bool 值转换为 HOOCH KeyStatusDispatch。
 */
#ifndef TUYA_WIFI_BLE_DEVICE_SWITCH_H
#define TUYA_WIFI_BLE_DEVICE_SWITCH_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * @brief  处理开关相关的涂鸦 DP 下发 (DPID_SWITCH_1 ~ DPID_SWITCH_6)
 * @param  dp_id   涂鸦 DP ID
 * @param  dp_data DP 数据指针
 * @param  dp_len  DP 数据长度
 * @return 1=已处理, 0=未匹配到
 */
uint8_t tuya_wifi_ble_dp_dispatch_switch(uint8_t dp_id,
                                         const uint8_t *dp_data,
                                         uint16_t dp_len);

#ifdef __cplusplus
}
#endif

#endif /* TUYA_WIFI_BLE_DEVICE_SWITCH_H */
