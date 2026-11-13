#ifndef HOOCH_WIRELESS_PANEL_86BOX_H
#define HOOCH_WIRELESS_PANEL_86BOX_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "hooch_protocol_common.h"

/* 无线面板按键数量：app 上"无线面板"模块固定 3 个按键(开关1/开关2/开关3)。 */
#define HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_KEY_COUNT    3U

/* 无线面板接口返回结果 */
typedef enum
{
    HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_RESULT_OK = 0U,          /* 执行成功 */
    HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_RESULT_ERROR,            /* 通用错误 */
    HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_RESULT_INVALID_PARAM,    /* 参数非法 */
} HOOCH_PROTOCOL_WirelessPanel86boxResult_t;

/* 无线面板按键编号（协议侧对应设备类型 0xB2 的设备ID）。 */
typedef enum
{
    HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_KEY_INVALID = 0U, /* 无效按键 */
    HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_KEY_1 = 1U,       /* 开关1 */
    HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_KEY_2,            /* 开关2 */
    HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_KEY_3,            /* 开关3 */
} HOOCH_PROTOCOL_WirelessPanel86boxKey_t;

/* 按键状态枚举（关/开）。 */
typedef enum
{
    HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_STATE_OFF = 0U, /* 关 */
    HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_STATE_ON  = 1U, /* 开 */
} HOOCH_PROTOCOL_WirelessPanel86boxState_t;

/* 无线面板控制项 */
typedef enum
{
    HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_CONTROL_ITEM_INVALID = 0U, /* 无效控制项 */
    HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_CONTROL_ITEM_STATE,        /* 仅更新按键状态 */
    HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_CONTROL_ITEM_DEVICE_DESCRIPTOR, /* 仅更新设备描述字符串(24 byte, UTF-8) */
} HOOCH_PROTOCOL_WirelessPanel86boxControlItem_t;

/* 无线面板数据帧描述 */
typedef struct
{
    HOOCH_PROTOCOL_WirelessPanel86boxKey_t key;      /* 按键编号 */
    HOOCH_PROTOCOL_WirelessPanel86boxState_t state;  /* 当前按键状态 */
    HOOCH_PROTOCOL_WirelessPanel86boxControlItem_t control_item; /* 本次控制项 */
    HOOCH_PROTOCOL_Source_t source;                  /* 消息来源 */
    uint8_t sequence;                                /* 更新序号 */
    uint8_t valid;                                   /* 当前数据是否有效 */
    uint8_t device_desc[24];                         /* 设备描述符 */
} HOOCH_PROTOCOL_WirelessPanel86boxFrame_t;

/* 无线面板上报回调函数类型 */
typedef void (*HOOCH_PROTOCOL_WirelessPanel86boxReportCallback_t)(
    const HOOCH_PROTOCOL_WirelessPanel86boxFrame_t *frame);

/* 无线面板下发回调函数类型 */
typedef void (*HOOCH_PROTOCOL_WirelessPanel86boxCallback_t)(
    const HOOCH_PROTOCOL_WirelessPanel86boxFrame_t *frame);

/* ---------------- 上报（屏 -> 外部） ---------------- */

/* 初始化无线面板上报模块 */
void HOOCH_PROTOCOL_WirelessPanel_Init_86box(void);

/* 清空当前缓存的无线面板上报数据 */
void HOOCH_PROTOCOL_WirelessPanel_Clear_86box(void);

/* 获取当前缓存的无线面板上报数据帧 */
const HOOCH_PROTOCOL_WirelessPanel86boxFrame_t *HOOCH_PROTOCOL_WirelessPanel_GetFrame_86box(void);

/* 上报无线面板按键开关状态（仅按键+状态） */
HOOCH_PROTOCOL_WirelessPanel86boxResult_t HOOCH_PROTOCOL_WirelessPanel_ReportState_86box(
    HOOCH_PROTOCOL_WirelessPanel86boxKey_t key,
    HOOCH_PROTOCOL_WirelessPanel86boxState_t state);

/* 直接写入完整的无线面板上报帧 */
HOOCH_PROTOCOL_WirelessPanel86boxResult_t HOOCH_PROTOCOL_WirelessPanel_SetFrame_86box(
    const HOOCH_PROTOCOL_WirelessPanel86boxFrame_t *frame);

/* 注册无线面板上报回调函数 */
void HOOCH_PROTOCOL_WirelessPanel_RegisterReportCallback_86box(
    HOOCH_PROTOCOL_WirelessPanel86boxReportCallback_t callback);

/* 注销无线面板上报回调函数 */
void HOOCH_PROTOCOL_WirelessPanel_UnregisterReportCallback_86box(void);

/* ---------------- 下发（外部 -> 屏） ---------------- */

/* 下发无线面板按键开关状态 */
HOOCH_PROTOCOL_WirelessPanel86boxResult_t HOOCH_PROTOCOL_WirelessPanel_DispatchState_86box(
    HOOCH_PROTOCOL_WirelessPanel86boxKey_t key,
    HOOCH_PROTOCOL_WirelessPanel86boxState_t state);

/* 写入完整的无线面板下发数据帧 */
HOOCH_PROTOCOL_WirelessPanel86boxResult_t HOOCH_PROTOCOL_WirelessPanel_DispatchFrame_86box(
    const HOOCH_PROTOCOL_WirelessPanel86boxFrame_t *frame);

/* 注册无线面板下发回调函数 */
void HOOCH_PROTOCOL_WirelessPanel_RegisterCallback_86box(
    HOOCH_PROTOCOL_WirelessPanel86boxCallback_t callback);

/* 注销无线面板下发回调函数 */
void HOOCH_PROTOCOL_WirelessPanel_UnregisterCallback_86box(void);

#ifdef __cplusplus
}
#endif

#endif /* HOOCH_WIRELESS_PANEL_86BOX_H */
