/**
  ******************************************************************************
  * @file    hooch_protocol_stub.c
  * @brief   协议模块裁剪空函数
  *
  * 当 hooch_protocol_config.h 中某个模块被关闭时，该模块的 .c 源码不参与编译；
  * 这里为工程外部仍会调用到的模块入口提供空实现，保证：
  *   1) 调用方代码（main.c / 中断 / CLI）不需要任何修改；
  *   2) 链接不会因缺少符号报错。
  *
  * 仅覆盖本工程实际调用到的入口；模块内部接口不会出现在这里。
  ******************************************************************************
  */

#include "hooch_protocol_config.h"

/* ======================= 涂鸦 Zigbee ======================= */
#if !HOOCH_PROTOCOL_ENABLE_TUYA

#include "mcu_api.h"
#include "tuya_report_callbacks.h"

void tuya_uart_init(void)
{
}

void uart_servive_rx_store(unsigned char value)
{
    (void)value;
}

void uart_service_parse(void)
{
}

#endif /* !HOOCH_PROTOCOL_ENABLE_TUYA */

/* ======================= KNX ======================= */
#if !HOOCH_PROTOCOL_ENABLE_KNX

#include "knx_protocol_uart.h"

void knx_uart_init(void)
{
}

void knx_uart_process(void)
{
}

void knx_uart_rxcallback(uint8_t data)
{
    (void)data;
}

#endif /* !HOOCH_PROTOCOL_ENABLE_KNX */

/* ======================= 小米全面屏 V1 ======================= */
#if !HOOCH_PROTOCOL_ENABLE_XIAOMI_SMART_SCREEN

#include "xiaomi_smart_screen_circular_bufferc.h"

void xiaoni_smart_screen_uart_init(void)
{
}

void xiaoni_smart_screen_uart_process(void)
{
}

void xiaoni_smart_screen_uart_rxcallback(uint8_t data)
{
    (void)data;
}

#endif /* !HOOCH_PROTOCOL_ENABLE_XIAOMI_SMART_SCREEN */

/* ======================= 小米 86 盒子 ======================= */
#if !HOOCH_PROTOCOL_ENABLE_XIAOMI_86BOX

#include "xiaomi_smart_screen_86box_buffer.h"
#include "xiaomi_smart_screen_86box_handle.h"

void xiaomi_86box_uart_init(void)
{
}

void xiaomi_86box_uart_process(void)
{
}

void xiaomi_86box_uart_rx_callback(uint8_t data)
{
    (void)data;
}

uint8_t xiaomi_86box_send_reset_module(void)
{
    return 0U;
}

uint8_t xiaomi_86box_send_report_ex(uint8_t report_type,
                                    uint8_t device_type,
                                    uint8_t device_id,
                                    uint8_t seq_id,
                                    uint8_t subcmd,
                                    const uint8_t *params,
                                    uint16_t params_len)
{
    (void)report_type;
    (void)device_type;
    (void)device_id;
    (void)seq_id;
    (void)subcmd;
    (void)params;
    (void)params_len;
    return 0U;
}

#endif /* !HOOCH_PROTOCOL_ENABLE_XIAOMI_86BOX */

/* ======================= HF 线控器 MODBUS ======================= */
#if !HOOCH_PROTOCOL_ENABLE_HF_ZXK_MODBUS

#include "hf_zxk_modbus_circular_buffer.h"

void hf_zxk_modbus_uart_init(void)
{
}

void hf_zxk_modbus_uart_process(void)
{
}

void hf_zxk_modbus_uart_rxcallback(uint8_t data)
{
    (void)data;
}
/* Issue_Ac_Attr.c 的 hooch_ext_ac_485_apply_by_type() 会按空调类型调用 */
void hf_zxk_modbus_set_enable(uint8_t enable)
{
    (void)enable;
}
void hf_zxk_modbus_set_query_addr(uint8_t slave_addr)
{
    (void)slave_addr;
}
#endif /* !HOOCH_PROTOCOL_ENABLE_HF_ZXK_MODBUS */

/* ======================= HF 集控器 485 ======================= */
#if !HOOCH_PROTOCOL_ENABLE_HF_ZJK_MODBUS

#include "hf_zjk_modbus_circular_buffer.h"

void hf_zjk_modbus_uart_init(void)
{
}

void hf_zjk_modbus_uart_process(void)
{
}

void hf_zjk_modbus_uart_rxcallback(uint8_t data)
{
    (void)data;
}

#endif /* !HOOCH_PROTOCOL_ENABLE_HF_ZJK_MODBUS */
