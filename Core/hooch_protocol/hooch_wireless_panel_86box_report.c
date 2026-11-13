#include "hooch_wireless_panel_86box.h"
#include <string.h>

/* 保存当前一次无线面板上报的数据。 */
static HOOCH_PROTOCOL_WirelessPanel86boxFrame_t s_hooch_protocol_wireless_panel_86box_report_frame;

/* 保存外部注册的无线面板上报回调。 */
static HOOCH_PROTOCOL_WirelessPanel86boxReportCallback_t s_hooch_protocol_wireless_panel_86box_report_callback;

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

/* 有回调注册时，把最新上报数据通知出去。 */
static void HOOCH_PROTOCOL_WirelessPanel_NotifyReportCallback_86box(void)
{
    if (s_hooch_protocol_wireless_panel_86box_report_callback != 0)
    {
        s_hooch_protocol_wireless_panel_86box_report_callback(
            &s_hooch_protocol_wireless_panel_86box_report_frame);
    }
}

/* 初始化无线面板上报模块：清除回调并重置当前帧。 */
void HOOCH_PROTOCOL_WirelessPanel_Init_86box(void)
{
    s_hooch_protocol_wireless_panel_86box_report_callback = 0;
    HOOCH_PROTOCOL_WirelessPanel_Clear_86box();
}

/* 清空当前保存的无线面板上报数据（恢复默认值）。 */
void HOOCH_PROTOCOL_WirelessPanel_Clear_86box(void)
{
    s_hooch_protocol_wireless_panel_86box_report_frame.key =
        HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_KEY_INVALID;
    s_hooch_protocol_wireless_panel_86box_report_frame.state =
        HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_STATE_OFF;
    s_hooch_protocol_wireless_panel_86box_report_frame.control_item =
        HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_CONTROL_ITEM_INVALID;
    s_hooch_protocol_wireless_panel_86box_report_frame.source = HOOCH_PROTOCOL_SOURCE_INVALID;
    s_hooch_protocol_wireless_panel_86box_report_frame.sequence = 0U;
    s_hooch_protocol_wireless_panel_86box_report_frame.valid = 0U;
}

/* 上报无线面板按键状态并触发回调：对 key/state 做合法性校验，成功后更新序号与有效位。 */
HOOCH_PROTOCOL_WirelessPanel86boxResult_t HOOCH_PROTOCOL_WirelessPanel_ReportState_86box(
    HOOCH_PROTOCOL_WirelessPanel86boxKey_t key,
    HOOCH_PROTOCOL_WirelessPanel86boxState_t state)
{
    if ((HOOCH_PROTOCOL_WirelessPanel_IsValidKey_86box(key) == 0U) ||
        (HOOCH_PROTOCOL_WirelessPanel_IsValidState_86box(state) == 0U))
    {
        return HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_RESULT_INVALID_PARAM;
    }

    s_hooch_protocol_wireless_panel_86box_report_frame.key = key;
    s_hooch_protocol_wireless_panel_86box_report_frame.state = state;
    s_hooch_protocol_wireless_panel_86box_report_frame.control_item =
        HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_CONTROL_ITEM_STATE;
    s_hooch_protocol_wireless_panel_86box_report_frame.sequence++;
    s_hooch_protocol_wireless_panel_86box_report_frame.valid = 1U;

    HOOCH_PROTOCOL_WirelessPanel_NotifyReportCallback_86box();

    return HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_RESULT_OK;
}

/* 直接写入完整帧并触发回调。 */
HOOCH_PROTOCOL_WirelessPanel86boxResult_t HOOCH_PROTOCOL_WirelessPanel_SetFrame_86box(
    const HOOCH_PROTOCOL_WirelessPanel86boxFrame_t *frame)
{
    if ((frame == 0) ||
        (HOOCH_PROTOCOL_WirelessPanel_IsValidKey_86box(frame->key) == 0U) ||
        (HOOCH_PROTOCOL_WirelessPanel_IsValidState_86box(frame->state) == 0U))
    {
        return HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_RESULT_INVALID_PARAM;
    }

    s_hooch_protocol_wireless_panel_86box_report_frame.key = frame->key;
    s_hooch_protocol_wireless_panel_86box_report_frame.state = frame->state;
    s_hooch_protocol_wireless_panel_86box_report_frame.control_item = frame->control_item;
    s_hooch_protocol_wireless_panel_86box_report_frame.source = frame->source;
    if (frame->control_item == HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_CONTROL_ITEM_DEVICE_DESCRIPTOR)
    {
        (void)memcpy(s_hooch_protocol_wireless_panel_86box_report_frame.device_desc,
                     frame->device_desc,
                     sizeof(s_hooch_protocol_wireless_panel_86box_report_frame.device_desc));
    }
    s_hooch_protocol_wireless_panel_86box_report_frame.sequence = frame->sequence;
    s_hooch_protocol_wireless_panel_86box_report_frame.valid = 1U;

    HOOCH_PROTOCOL_WirelessPanel_NotifyReportCallback_86box();

    return HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_RESULT_OK;
}

/* 获取当前保存的无线面板上报数据帧（只读）。 */
const HOOCH_PROTOCOL_WirelessPanel86boxFrame_t *HOOCH_PROTOCOL_WirelessPanel_GetFrame_86box(void)
{
    return &s_hooch_protocol_wireless_panel_86box_report_frame;
}

/* 注册无线面板上报回调函数（允许覆盖已有回调）。 */
void HOOCH_PROTOCOL_WirelessPanel_RegisterReportCallback_86box(
    HOOCH_PROTOCOL_WirelessPanel86boxReportCallback_t callback)
{
    s_hooch_protocol_wireless_panel_86box_report_callback = callback;
}

/* 注销无线面板上报回调函数。 */
void HOOCH_PROTOCOL_WirelessPanel_UnregisterReportCallback_86box(void)
{
    s_hooch_protocol_wireless_panel_86box_report_callback = 0;
}
