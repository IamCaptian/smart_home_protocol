#ifndef TUYA_WIFI_BLE_REPORT_CALLBACKS_H
#define TUYA_WIFI_BLE_REPORT_CALLBACKS_H

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
 * 涂鸦 Wi-Fi/BLE 协议初始化
 * 内部先调用 wifi_protocol_init()，再注册 Hooch 上报回调
 **********************************************************/
void tuya_wifi_ble_init(void);

#ifdef __cplusplus
}
#endif

#endif /* TUYA_WIFI_BLE_REPORT_CALLBACKS_H */
