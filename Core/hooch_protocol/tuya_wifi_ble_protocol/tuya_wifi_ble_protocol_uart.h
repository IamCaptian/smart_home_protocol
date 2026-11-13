#ifndef TUYA_WIFI_BLE_PROTOCOL_UART_H
#define TUYA_WIFI_BLE_PROTOCOL_UART_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "usart.h"
#include <stdint.h>

/*
 * Tuya Wi-Fi/BLE UART 协议 — 硬件抽象层
 * （对应 Zigbee 版的 tuya_protocol/tuya_protocol_uart.h）
 *
 * 1) TUYA_WIFI_BLE_TX_SEND — 多字节发送宏，可更换物理串口
 * 2) TUYA_WIFI_BLE_TX_BYTE — 单字节发送宏，供 SDK 的 uart_transmit_output() 使用
 *
 * 注意：本头文件会引入 stm32f1xx.h，必须排在涂鸦 SDK 头文件之前，
 *       否则 SDK 里的 ENABLE/DISABLE 宏会破坏 HAL 的同名枚举。
 */

/*----------------------------------------------------------
 *              UART 发送硬件抽象
 *   默认 USART2，可在此修改为其他串口（如 huart3）
 *--------------------------------------------------------*/
#ifndef TUYA_WIFI_BLE_TX_SEND
#define TUYA_WIFI_BLE_TX_SEND(buffer, length)   HAL_UART_Transmit(&huart2, (buffer), (length), 1000U)
#endif

#ifndef TUYA_WIFI_BLE_TX_BYTE
#define TUYA_WIFI_BLE_TX_BYTE(value)            TUYA_WIFI_BLE_TX_SEND(&(value), 1U)
#endif

#ifdef __cplusplus
}
#endif

#endif /* TUYA_WIFI_BLE_PROTOCOL_UART_H */
