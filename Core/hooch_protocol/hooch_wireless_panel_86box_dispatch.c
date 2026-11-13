#include "hooch_wireless_panel_86box.h"
#include <string.h>

/* 保存当前一次无线面板下发的数据。 */
static HOOCH_PROTOCOL_WirelessPanel86boxFrame_t s_hooch_protocol_wireless_panel_86box_dispatch_frame;

/* 保存外部注册的无线面板下发通知回调。 */
static HOOCH_PROTOCOL_WirelessPanel86boxCallback_t s_hooch_protocol_wireless_panel_86box_dispatch_callback;

static uint8_t HOOCH_PROTOCOL_WirelessPanel_IsValidKey_86box(
    HOOCH_PROTOCOL_WirelessPanel86boxKey_t key)
{
    return (uint8_t)((key >= HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_KEY_1) &&
                     (key <= HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_KEY_3));
}

static uint8_t HOOCH_PROTOCOL_WirelessPanel_IsValidState_86box(
    HOOCH_PROTOCOL_WirelessPanel86boxState_t state)
{
    return (uint8_t)((state == HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_STATE_OFF) ||
                     (state == HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_STATE_ON));
}

/* 有回调注册时，把最新下发数据通知出去。 */
static void HOOCH_PROTOCOL_WirelessPanel_NotifyDispatchCallback_86box(void)
{
    if (s_hooch_protocol_wireless_panel_86box_dispatch_callback != 0)
    {
        s_hooch_protocol_wireless_panel_86box_dispatch_callback(
            &s_hooch_protocol_wireless_panel_86box_dispatch_frame);
    }
}

/* 注册无线面板下发回调函数（允许覆盖已有回调）。 */
void HOOCH_PROTOCOL_WirelessPanel_RegisterCallback_86box(
    HOOCH_PROTOCOL_WirelessPanel86boxCallback_t callback)
{
    s_hooch_protocol_wireless_panel_86box_dispatch_callback = callback;
}

/* 注销无线面板下发回调函数。 */
void HOOCH_PROTOCOL_WirelessPanel_UnregisterCallback_86box(void)
{
    s_hooch_protocol_wireless_panel_86box_dispatch_callback = 0;
}

/* 下发无线面板按键开关状态并触发回调。 */
HOOCH_PROTOCOL_WirelessPanel86boxResult_t HOOCH_PROTOCOL_WirelessPanel_DispatchState_86box(
    HOOCH_PROTOCOL_WirelessPanel86boxKey_t key,
    HOOCH_PROTOCOL_WirelessPanel86boxState_t state)
{
    if ((HOOCH_PROTOCOL_WirelessPanel_IsValidKey_86box(key) == 0U) ||
        (HOOCH_PROTOCOL_WirelessPanel_IsValidState_86box(state) == 0U))
    {
        return HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_RESULT_INVALID_PARAM;
    }

    s_hooch_protocol_wireless_panel_86box_dispatch_frame.key = key;
    s_hooch_protocol_wireless_panel_86box_dispatch_frame.state = state;
    s_hooch_protocol_wireless_panel_86box_dispatch_frame.control_item =
        HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_CONTROL_ITEM_STATE;
    s_hooch_protocol_wireless_panel_86box_dispatch_frame.sequence++;
    s_hooch_protocol_wireless_panel_86box_dispatch_frame.valid = 1U;

    HOOCH_PROTOCOL_WirelessPanel_NotifyDispatchCallback_86box();

    return HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_RESULT_OK;
}

/* 写入完整的无线面板下发数据帧并触发回调。 */
HOOCH_PROTOCOL_WirelessPanel86boxResult_t HOOCH_PROTOCOL_WirelessPanel_DispatchFrame_86box(
    const HOOCH_PROTOCOL_WirelessPanel86boxFrame_t *frame)
{
    if ((frame == 0) ||
        (HOOCH_PROTOCOL_WirelessPanel_IsValidKey_86box(frame->key) == 0U) ||
        (HOOCH_PROTOCOL_WirelessPanel_IsValidState_86box(frame->state) == 0U))
    {
        return HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_RESULT_INVALID_PARAM;
    }

    s_hooch_protocol_wireless_panel_86box_dispatch_frame.key = frame->key;
    s_hooch_protocol_wireless_panel_86box_dispatch_frame.state = frame->state;
    s_hooch_protocol_wireless_panel_86box_dispatch_frame.control_item = frame->control_item;
    s_hooch_protocol_wireless_panel_86box_dispatch_frame.source = frame->source;
    if (frame->control_item == HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_CONTROL_ITEM_DEVICE_DESCRIPTOR)
    {
        /* 设备描述：整段拷贝(24 byte, UTF-8) */
        (void)memcpy(s_hooch_protocol_wireless_panel_86box_dispatch_frame.device_desc,
                     frame->device_desc,
                     sizeof(s_hooch_protocol_wireless_panel_86box_dispatch_frame.device_desc));
    }
    s_hooch_protocol_wireless_panel_86box_dispatch_frame.sequence++;
    s_hooch_protocol_wireless_panel_86box_dispatch_frame.valid = 1U;

    HOOCH_PROTOCOL_WirelessPanel_NotifyDispatchCallback_86box();

    return HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_RESULT_OK;
}
