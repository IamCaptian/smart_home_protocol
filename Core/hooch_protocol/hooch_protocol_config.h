#ifndef HOOCH_PROTOCOL_CONFIG_H
#define HOOCH_PROTOCOL_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 协议模块裁剪配置
 *
 * 1 = 启用：模块源码参与编译，对外接口正常实现。
 * 0 = 关闭：该模块所有 .c 源码不参与编译（省 Flash/RAM）；
 *           工程外部仍会调用到的入口由 hooch_protocol_stub.c 提供空实现，
 *           调用方代码（main.c / 中断 / CLI 等）无需修改，链接不会报错。
 *
 * 修改后需重新编译整个工程；各模块开关互相独立，可任意组合。
 */

/* 涂鸦 Zigbee 串口协议（mcu_sdk） */
#ifndef HOOCH_PROTOCOL_ENABLE_TUYA
#define HOOCH_PROTOCOL_ENABLE_TUYA                   1
#endif

/* 涂鸦 Wi-Fi/BLE 串口协议（tuya_wifi_ble_protocol）
 * 与上面的 Zigbee 版二选一：两套 SDK 函数同名（hex_to_bcd / mcu_dp_*_update 等），
 * 同时启用会在链接阶段报重复定义 */
#ifndef HOOCH_PROTOCOL_ENABLE_TUYA_WIFI_BLE
#define HOOCH_PROTOCOL_ENABLE_TUYA_WIFI_BLE          0
#endif

#if (HOOCH_PROTOCOL_ENABLE_TUYA + HOOCH_PROTOCOL_ENABLE_TUYA_WIFI_BLE) > 1
#error "HOOCH_PROTOCOL_ENABLE_TUYA 与 HOOCH_PROTOCOL_ENABLE_TUYA_WIFI_BLE 只能启用一个"
#endif

/* Wi-Fi/BLE 版 SDK 自带的移植提示 #error 开关，接入工程后关闭 */
#if HOOCH_PROTOCOL_ENABLE_TUYA_WIFI_BLE
#ifndef CONFIG_TUYA_DISABLE_ALL_ERROR_MARCO
#define CONFIG_TUYA_DISABLE_ALL_ERROR_MARCO
#endif
#endif

/* KNX 面板串口协议 */
#ifndef HOOCH_PROTOCOL_ENABLE_KNX
#define HOOCH_PROTOCOL_ENABLE_KNX                    1
#endif

/* 小米智能屏 */
#ifndef HOOCH_PROTOCOL_ENABLE_XIAOMI_SMART_SCREEN
#define HOOCH_PROTOCOL_ENABLE_XIAOMI_SMART_SCREEN    1
#endif

/* 小米 86 盒子全面屏串口协议 */
#ifndef HOOCH_PROTOCOL_ENABLE_XIAOMI_86BOX
#define HOOCH_PROTOCOL_ENABLE_XIAOMI_86BOX           0 
#endif

/* HF 线控器 MODBUS-RTU 协议（本工程默认关闭，与原来的
 * HOOCH_PROTOCOL_ENABLE_HF_WIRED_CONTROLLER_485=0 保持一致） */
#ifndef HOOCH_PROTOCOL_ENABLE_HF_ZXK_MODBUS
#define HOOCH_PROTOCOL_ENABLE_HF_ZXK_MODBUS          0
#endif

/* HF 集控器自定义 485 协议 */
#ifndef HOOCH_PROTOCOL_ENABLE_HF_ZJK_MODBUS
#define HOOCH_PROTOCOL_ENABLE_HF_ZJK_MODBUS          1
#endif

#ifdef __cplusplus
}
#endif

#endif /* HOOCH_PROTOCOL_CONFIG_H */
