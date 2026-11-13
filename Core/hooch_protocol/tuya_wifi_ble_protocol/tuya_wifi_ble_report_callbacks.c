#include "hooch_protocol_config.h"

#if HOOCH_PROTOCOL_ENABLE_TUYA_WIFI_BLE

/***********************************************************
 * @file     tuya_wifi_ble_report_callbacks.c
 * @brief    涂鸦 Wi-Fi/BLE 上报回调实现：将 Hooch 协议层上报数据转换为涂鸦 DP 更新
 *           （对应 Zigbee 版的 tuya_report_callbacks.c）
 **********************************************************/

#include <stddef.h>
#include <stdint.h>

#include "protocol_ty_wifi_ble.h"
#include "mcu_api_ty_wifi_ble.h"
#include "hooch_key_status.h"
#include "hooch_scene_report.h"
#include "hooch_setting_report.h"
#include "tuya_wifi_ble_report_callbacks.h"

/***********************************************************
 * Helper: 将 Hooch 按键编号 (1~6) 映射到涂鸦开关 DPID
 *   Key: 1→DPID_SWITCH_1(24) ... 6→DPID_SWITCH_6(29)
 **********************************************************/
static unsigned char switch_key_to_dp_id(unsigned char key)
{
    switch (key) {
    case 1U: return DPID_SWITCH_1;
    case 2U: return DPID_SWITCH_2;
    case 3U: return DPID_SWITCH_3;
    case 4U: return DPID_SWITCH_4;
    case 5U: return DPID_SWITCH_5;
    case 6U: return DPID_SWITCH_6;
    default: break;
    }
    return 0U; /* invalid */
}

/***********************************************************
 * 按键状态上报回调
 *   frame->key   : 按键编号 1~6
 *   frame->state : 0=关, 1=开
 *   → mcu_dp_bool_update(DPID_SWITCH_x, state)
 **********************************************************/
static void tuya_wifi_ble_key_status_report(
    const HOOCH_PROTOCOL_KeyStatusFrame_t *frame)
{
    unsigned char dp_id;

    if (frame == NULL) {
        return;
    }

    dp_id = switch_key_to_dp_id((unsigned char)frame->key);
    if (dp_id == 0U) {
        return;
    }

    (void)mcu_dp_bool_update(dp_id,
        (frame->state == HOOCH_PROTOCOL_KEY_STATUS_STATE_ON) ? 1U : 0U);
}

/***********************************************************
 * 情景上报回调
 *   frame->key : 情景按键编号 1~16
 *   → mcu_dp_enum_update(DPID_SCENE_x, 0)
 **********************************************************/
static void tuya_wifi_ble_scene_report(
    const HOOCH_PROTOCOL_SceneReportFrame_t *frame)
{
    unsigned char key;

    if (frame == NULL) {
        return;
    }

    key = (unsigned char)frame->key;
    if (key < 1U || key > 16U) {
        return;
    }

    (void)mcu_dp_enum_update((unsigned char)(DPID_SCENE_1 + key - 1U), 0U);
}

/***********************************************************
 * 设置上报回调
 *   配网 / 重置 → 复位模组重新配网
 *   其余事件 Wi-Fi/BLE 版暂不处理（时间、天气等需在 protocol.h 打开对应宏）
 **********************************************************/
static void tuya_wifi_ble_setting_report(
    HOOCH_PROTOCOL_SettingReportEvent_t event,
    const void *data,
    uint16_t data_len)
{
    (void)data;
    (void)data_len;

    switch (event) {
    case HOOCH_PROTOCOL_SETTING_REPORT_EVENT_NETWORK_JOIN:
    case HOOCH_PROTOCOL_SETTING_REPORT_EVENT_RESET:
        mcu_reset_wifi();
        break;
    default:
        break;
    }
}

/***********************************************************
 * 涂鸦 Wi-Fi/BLE 协议初始化：协议初始化 + 上报回调注册
 **********************************************************/
void tuya_wifi_ble_init(void)
{
    wifi_protocol_init();

    HOOCH_PROTOCOL_KeyStatus_RegisterReportCallback(tuya_wifi_ble_key_status_report);
    HOOCH_PROTOCOL_SceneReport_RegisterReportCallback(tuya_wifi_ble_scene_report);
    HOOCH_PROTOCOL_SettingReport_RegisterCallback(tuya_wifi_ble_setting_report);
}

#endif /* HOOCH_PROTOCOL_ENABLE_TUYA_WIFI_BLE */
