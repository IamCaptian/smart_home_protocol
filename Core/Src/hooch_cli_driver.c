/**
  ******************************************************************************
  * @file    hooch_cli_driver.c
  * @brief   基于UART1的CLI命令行驱动，仅保留涂鸦(Tuya)配网与情景上报测试命令
  *            tuya_join  : 发起配网（HOOCH_PROTOCOL_SETTING_REPORT_EVENT_NETWORK_JOIN）
  *            tuya_reset : 重置模组（HOOCH_PROTOCOL_SETTING_REPORT_EVENT_RESET）
  *            tuya_scene : 情景上报（HOOCH_PROTOCOL_SceneReport_Send，1~8）
  *            tuya_weather : 涂鸦天气查询（设置上报事件 GET_WEATHER，0~3）
  *            key_status : 按键开关上报（HOOCH_PROTOCOL_KeyStatus_ReportState，1~16 / 0或1）
  *            wireless_panel : 无线面板开关上报（HOOCH_PROTOCOL_WirelessPanel_ReportState_86box，1~3 / 0或1）
  *            tuya_unsup : 不支持属性上报（HOOCH_PROTOCOL_UnsupportedAttribute_SendAttributes，位掩码 bit0~bit9）
  ******************************************************************************
  */

#include "main.h"
#include "hooch_protocol.h"
#include "xiaomi_smart_screen_86box_buffer.h"
#include "xiaomi_smart_screen_86box_handle.h"
#include "usart.h"
#include "user_printf.h"
#include <string.h>
#include <stdint.h>
#include <stdlib.h>

/* ======================== 配置定义 ======================== */
#define CLI_RX_BUF_SIZE       128     /* CLI接收缓冲区大小 */
#define CLI_MAX_ARGS          16      /* 最大参数个数(xm86_raw 最多 5+8 个参数) */
#define CLI_PROMPT            "hooch> "

/* ======================== 私有变量 ======================== */
static uint8_t cli_rx_buf[CLI_RX_BUF_SIZE];  /* 命令行缓冲区 */
static uint16_t cli_rx_index = 0;             /* 命令行索引 */
static uint8_t cli_cmd_ready = 0;             /* 命令就绪标志 */

/* 中断接收FIFO */
#define CLI_FIFO_SIZE  64
static volatile uint8_t cli_fifo[CLI_FIFO_SIZE];
static volatile uint8_t cli_fifo_head = 0;
static volatile uint8_t cli_fifo_tail = 0;

/* ======================== 命令表定义 ======================== */
typedef void (*cli_cmd_func_t)(int argc, char *argv[]);

typedef struct {
    const char *name;         /* 命令名称 */
    const char *help;         /* 帮助信息 */
    cli_cmd_func_t handler;   /* 命令处理函数 */
} cli_cmd_t;

/* ======================== 命令处理函数声明 ======================== */
static void cli_cmd_tuya_join(int argc, char *argv[]);
static void cli_cmd_tuya_reset(int argc, char *argv[]);
static void cli_cmd_relay_switch(int argc, char *argv[]);
static void cli_cmd_tuya_scene(int argc, char *argv[]);
static void cli_cmd_tuya_switch(int argc, char *argv[]);
static void cli_cmd_tuya_weather(int argc, char *argv[]);
static void cli_cmd_key_status(int argc, char *argv[]);
static void cli_cmd_wireless_panel(int argc, char *argv[]);
static void cli_cmd_light_status(int argc, char *argv[]);
static void cli_cmd_light_status_page(int argc, char *argv[]);
static void cli_cmd_light_brightness(int argc, char *argv[]);
static void cli_cmd_light_brightness_page(int argc, char *argv[]);
static void cli_cmd_light_colortemp(int argc, char *argv[]);
static void cli_cmd_light_colortemp_page(int argc, char *argv[]);
static void cli_cmd_light_status_addr(int argc, char *argv[]);
static void cli_cmd_light_brightness_addr(int argc, char *argv[]);
static void cli_cmd_light_colortemp_addr(int argc, char *argv[]);
static void cli_cmd_curtain_state(int argc, char *argv[]);
static void cli_cmd_curtain_switch_page(int argc, char *argv[]);
static void cli_cmd_curtain_stop_page(int argc, char *argv[]);
static void cli_cmd_curtain_percent_page(int argc, char *argv[]);
static void cli_cmd_ac_power(int argc, char *argv[]);
static void cli_cmd_ac_mode(int argc, char *argv[]);
static void cli_cmd_ac_mode_addr(int argc, char *argv[]);
static void cli_cmd_ac_fan(int argc, char *argv[]);
static void cli_cmd_ac_temp(int argc, char *argv[]);
static void cli_cmd_tuya_unsup(int argc, char *argv[]);
static void cli_cmd_xm86_reset(int argc, char *argv[]);
static void cli_cmd_xm86_reset_module(int argc, char *argv[]);
static void cli_cmd_xm86_raw(int argc, char *argv[]);

/* ======================== 命令表 ======================== */
static const cli_cmd_t cli_cmd_table[] = {
    {"tuya_join",          "Tuya start network join",                        cli_cmd_tuya_join},
    {"tuya_reset",         "Tuya report reset (module reset)",               cli_cmd_tuya_reset},
    {"relay_switch",       "Relay switch report: relay_switch ch(1~8) state(0/1)", cli_cmd_relay_switch},
    // {"tuya_switch",        "Switch report: tuya_switch key(1~8) state(0/1)", cli_cmd_tuya_switch},
    // {"tuya_scene",         "Scene report: tuya_scene key (1~8)",             cli_cmd_tuya_scene},
    // {"tuya_unsup",         "Unsupported attr report: tuya_unsup mask(bit0~bit9)", cli_cmd_tuya_unsup},
    // {"tuya_weather",       "Tuya weather query: tuya_weather [type(0~3)]",   cli_cmd_tuya_weather},
    // {"key_status",         "Key state report: key_status key(1~16) state(0/1)", cli_cmd_key_status},
    // {"wireless_panel",     "Wireless panel report: wireless_panel key(1~3) state(0/1)", cli_cmd_wireless_panel},
    // {"light_status",       "Light switch report: light_status key(1~16) state(0/1)", cli_cmd_light_status},
    // {"light_status_page",  "Light switch report(type2): light_status_page page key(1~16) state(0/1)", cli_cmd_light_status_page},
    // {"light_brightness",   "Light brightness report: light_brightness key(1~16) (1~100)", cli_cmd_light_brightness},
    // {"light_brightness_page", "Light brightness report(type2): light_brightness_page page key(1~16) (1~100)", cli_cmd_light_brightness_page},
    // {"light_colortemp",    "Light color temp report: light_colortemp key(1~16) (2700~6400)", cli_cmd_light_colortemp},
    // {"light_colortemp_page", "Light color temp report(type2): light_colortemp_page page key(1~16) percent(0~100)", cli_cmd_light_colortemp_page},
    {"light_status_addr",     "Light switch report(type3): light_status_addr addr(0~65535) state(0~255)", cli_cmd_light_status_addr},
    {"light_brightness_addr", "Light brightness report(type3): light_brightness_addr addr(0~65535) brightness(0~65535)", cli_cmd_light_brightness_addr},
    {"light_colortemp_addr",  "Light color temp report(type3): light_colortemp_addr addr(0~65535) color_temp(0~65535)", cli_cmd_light_colortemp_addr},
    // {"curtain_state",      "Curtain full report: curtain_state key(1~3) state(0/1/2) set(0~100) cur(0~100)", cli_cmd_curtain_state},
    // {"curtain_switch_page", "Curtain switch report(type2): curtain_switch_page page key(1~16) state(0/1)", cli_cmd_curtain_switch_page},
    // {"curtain_stop_page",  "Curtain stop report(type2): curtain_stop_page page key(1~16) state(0/1/2)", cli_cmd_curtain_stop_page},
    // {"curtain_percent_page", "Curtain percent report(type2): curtain_percent_page page key(1~16) percent(0~100)", cli_cmd_curtain_percent_page},
    // {"ac_power",           "AC power control: ac_power ch(1~16) state(0/1)",   cli_cmd_ac_power},
    // {"ac_mode",            "AC mode control: ac_mode ch(1~16) mode(1~4)",      cli_cmd_ac_mode},
    {"ac_mode_addr",       "AC mode report by addr: ac_mode_addr addr(0~65535) mode(1~5)", cli_cmd_ac_mode_addr},
    // {"ac_fan",             "AC fan control: ac_fan ch(1~16) fan(1~4)",         cli_cmd_ac_fan},
    // {"ac_temp",            "AC temp control: ac_temp ch(1~16) temp(16~32)",    cli_cmd_ac_temp},
    // {"xm86_reset",         "86box report reset status (0x86)",               cli_cmd_xm86_reset},
    // {"xm86_reset_module",  "86box reset module (0x83, clears pairing)",       cli_cmd_xm86_reset_module},
    // {"xm86_raw",           "86box raw 0x44: rt type id seq subcmd [d0..d7]",  cli_cmd_xm86_raw},
};



/*
bit0 不支持空调 0x001 `tuya_unsup 0x001` 
bit1 不支持新风 0x002 `tuya_unsup 0x002` 
bit2 不支持地暖 0x004 `tuya_unsup 0x004` 
bit3 不支持温度 0x008 `tuya_unsup 0x008` 
bit4 不支持湿度 0x010 `tuya_unsup 0x010` 
bit5 不支持人感灵敏度 0x020 `tuya_unsup 0x020` 
bit6 不支持震动 0x040 `tuya_unsup 0x040` 
bit7 不支持换壁纸 0x080 `tuya_unsup 0x080` 
bit8 不支持 5-8 路继电器 0x100 `tuya_unsup 
0x100` bit9 不支持氛围灯 0x200 `tuya_unsup 0x200`*/

#define CLI_CMD_COUNT  (sizeof(cli_cmd_table) / sizeof(cli_cmd_table[0]))

/* ======================== 私有函数 ======================== */

/**
 * @brief 通过UART1打印CLI输出
 */
static void cli_print(const char *str)
{
    UART1_SendString(str);
}

static uint8_t cli_parse_u8_arg(const char *str, uint8_t *value)
{
    char *endptr;
    unsigned long parsed_value;

    if (str == NULL || value == NULL) {
        return 0;
    }

    parsed_value = strtoul(str, &endptr, 0);
    if (str[0] == '\0' || endptr == NULL || *endptr != '\0' || parsed_value > 0xFFUL) {
        return 0;
    }

    *value = (uint8_t)parsed_value;
    return 1;
}

static uint8_t cli_parse_u16_arg(const char *str, uint16_t *value)
{
    char *endptr;
    unsigned long parsed_value;

    if (str == NULL || value == NULL) {
        return 0;
    }

    parsed_value = strtoul(str, &endptr, 0);
    if (str[0] == '\0' || endptr == NULL || *endptr != '\0' || parsed_value > 0xFFFFUL) {
        return 0;
    }

    *value = (uint16_t)parsed_value;
    return 1;
}

/**
 * @brief 解析命令行，将字符串分割为参数
 * @param cmd_line 命令行字符串
 * @param argv 参数数组
 * @return 参数个数
 */
static int cli_parse_args(char *cmd_line, char *argv[])
{
    int argc = 0;
    char *p = cmd_line;

    while (*p && argc < CLI_MAX_ARGS) {
        /* 跳过空格 */
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0') break;

        argv[argc++] = p;

        /* 找到下一个空格 */
        while (*p && *p != ' ' && *p != '\t') p++;
        if (*p) {
            *p = '\0';
            p++;
        }
    }

    return argc;
}

/* ======================== 命令处理函数实现 ======================== */

/**
 * @brief 涂鸦配网：发送 NETWORK_JOIN 设置上报事件
 */
static void cli_cmd_tuya_join(int argc, char *argv[])
{
    HOOCH_PROTOCOL_SettingResult_t result;
    char buf[64];

    (void)argc;
    (void)argv;

    result = HOOCH_PROTOCOL_SettingReport_Send(
        HOOCH_PROTOCOL_SETTING_REPORT_EVENT_NETWORK_JOIN,
        NULL,
        0U);

    snprintf(buf, sizeof(buf), "[CLI] tuya_join result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 涂鸦重置：发送 RESET 设置上报事件
 * @note  触发 HOOCH_PROTOCOL_SETTING_REPORT_EVENT_RESET,
 *        由涂鸦 Wi-Fi/BLE 设置上报回调执行 mcu_reset_wifi() 重置模组
 */
static void cli_cmd_tuya_reset(int argc, char *argv[])
{
    HOOCH_PROTOCOL_SettingResult_t result;
    char buf[64];

    (void)argc;
    (void)argv;

    result = HOOCH_PROTOCOL_SettingReport_Send(
        HOOCH_PROTOCOL_SETTING_REPORT_EVENT_RESET,
        NULL,
        0U);

    snprintf(buf, sizeof(buf), "[CLI] tuya_reset result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 继电器开关上报：relay_switch ch(1~8) state(0/1)
 * @note  调用 HOOCH_PROTOCOL_Relay_SendSwitch，经涂鸦上报回调转 DP：
 *        ch1~4 → DPID_SWITCH_1~4，ch5~8 → DPID_RELAY_5~8
 */
static void cli_cmd_relay_switch(int argc, char *argv[])
{
    uint8_t channel_value;
    uint8_t state_value;
    HOOCH_PROTOCOL_RelayResult_t result;
    char buf[80];

    if (argc != 3) {
        cli_print("[CLI] Usage: relay_switch ch(1~8) state(0/1)\r\n");
        cli_print("[CLI] Example: relay_switch 1 1\r\n");
        return;
    }

    if ((!cli_parse_u8_arg(argv[1], &channel_value)) ||
        (channel_value < 1U) || (channel_value > 8U)) {
        cli_print("[CLI] Invalid channel, use 1~8\r\n");
        return;
    }

    if ((!cli_parse_u8_arg(argv[2], &state_value)) || (state_value > 1U)) {
        cli_print("[CLI] Invalid state, use 0/1\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_Relay_SendSwitch(
        (HOOCH_PROTOCOL_RelayChannel_t)channel_value,
        (state_value == 1U) ? HOOCH_PROTOCOL_RELAY_SWITCH_ON
                            : HOOCH_PROTOCOL_RELAY_SWITCH_OFF);

    snprintf(buf, sizeof(buf), "[CLI] relay_switch ch=%u state=%u result: %u\r\n",
             (unsigned int)channel_value, (unsigned int)state_value, (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 调光灯开关上报：上报指定灯(1~16)的开关状态(0/1)
 */
static void cli_cmd_light_status(int argc, char *argv[])
{
    uint8_t key_value;
    uint8_t state_value;
    HOOCH_PROTOCOL_DimmerLightResult_t result;
    char buf[64];

    if (argc != 3) {
        cli_print("[CLI] Usage: light_status key(1~16) state(0/1)\r\n");
        cli_print("[CLI] Example: light_status 1 1\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &key_value) || key_value < 1U ||
        key_value > HOOCH_PROTOCOL_DIMMER_LIGHT_KEY_COUNT) {
        cli_print("[CLI] Invalid key, use 1~16\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &state_value) || state_value > 1U) {
        cli_print("[CLI] Invalid state, use 0/1\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_DimmerLight_SendSwitch(
        (HOOCH_PROTOCOL_DimmerLightKey_t)key_value,
        (state_value == 1U) ? HOOCH_PROTOCOL_DIMMER_LIGHT_SWITCH_ON
                            : HOOCH_PROTOCOL_DIMMER_LIGHT_SWITCH_OFF);

    snprintf(buf, sizeof(buf), "[CLI] light_status result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 调光灯开关上报（类型2：页面+通道+数值）
 * @note  light_status_page page key state
 */
static void cli_cmd_light_status_page(int argc, char *argv[])
{
    uint8_t page_value;
    uint8_t key_value;
    uint8_t state_value;
    HOOCH_PROTOCOL_DimmerLightResult_t result;
    char buf[64];

    if (argc != 4) {
        cli_print("[CLI] Usage: light_status_page page(0~255) key(1~16) state(0/1)\r\n");
        cli_print("[CLI] Example: light_status_page 0 1 1\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &page_value)) {
        cli_print("[CLI] Invalid page, use 0~255\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &key_value) || key_value < 1U ||
        key_value > HOOCH_PROTOCOL_DIMMER_LIGHT_KEY_COUNT) {
        cli_print("[CLI] Invalid key, use 1~16\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[3], &state_value) || state_value > 1U) {
        cli_print("[CLI] Invalid state, use 0/1\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_DimmerLight_SendSwitchPage(
        page_value,
        (HOOCH_PROTOCOL_DimmerLightKey_t)key_value,
        (state_value == 1U) ? HOOCH_PROTOCOL_DIMMER_LIGHT_SWITCH_ON
                            : HOOCH_PROTOCOL_DIMMER_LIGHT_SWITCH_OFF);

    snprintf(buf, sizeof(buf), "[CLI] light_status_page result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 调光灯亮度上报：上报指定灯(1~16)的亮度(1~100)
 */
static void cli_cmd_light_brightness(int argc, char *argv[])
{
    uint8_t key_value;
    uint8_t brightness_value;
    HOOCH_PROTOCOL_DimmerLightResult_t result;
    char buf[64];

    if (argc != 3) {
        cli_print("[CLI] Usage: light_brightness key(1~16) brightness(1~100)\r\n");
        cli_print("[CLI] Example: light_brightness 1 85\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &key_value) || key_value < 1U ||
        key_value > HOOCH_PROTOCOL_DIMMER_LIGHT_KEY_COUNT) {
        cli_print("[CLI] Invalid key, use 1~16\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &brightness_value) ||
        brightness_value < 1U || brightness_value > 100U) {
        cli_print("[CLI] Invalid brightness, use 1~100\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_DimmerLight_SendBrightness(
        (HOOCH_PROTOCOL_DimmerLightKey_t)key_value, brightness_value);

    snprintf(buf, sizeof(buf), "[CLI] light_brightness result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 调光灯亮度上报（类型2：页面+通道+数值）
 * @note  light_brightness_page page key brightness(1~100)
 */
static void cli_cmd_light_brightness_page(int argc, char *argv[])
{
    uint8_t page_value;
    uint8_t key_value;
    uint8_t brightness_value;
    HOOCH_PROTOCOL_DimmerLightResult_t result;
    char buf[64];

    if (argc != 4) {
        cli_print("[CLI] Usage: light_brightness_page page(0~255) key(1~16) brightness(1~100)\r\n");
        cli_print("[CLI] Example: light_brightness_page 0 1 85\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &page_value)) {
        cli_print("[CLI] Invalid page, use 0~255\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &key_value) || key_value < 1U ||
        key_value > HOOCH_PROTOCOL_DIMMER_LIGHT_KEY_COUNT) {
        cli_print("[CLI] Invalid key, use 1~16\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[3], &brightness_value) ||
        brightness_value < 1U || brightness_value > 100U) {
        cli_print("[CLI] Invalid brightness, use 1~100\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_DimmerLight_SendBrightnessPage(
        page_value, (HOOCH_PROTOCOL_DimmerLightKey_t)key_value, brightness_value);

    snprintf(buf, sizeof(buf), "[CLI] light_brightness_page result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 调光灯色温上报：上报指定灯(1~16)的色温(2700~6400K)
 */
static void cli_cmd_light_colortemp(int argc, char *argv[])
{
    uint8_t key_value;
    uint16_t color_temp_value;
    HOOCH_PROTOCOL_DimmerLightResult_t result;
    char buf[64];

    if (argc != 3) {
        cli_print("[CLI] Usage: light_colortemp key(1~16) color_temp(2700~6400)\r\n");
        cli_print("[CLI] Example: light_colortemp 1 2700\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &key_value) || key_value < 1U ||
        key_value > HOOCH_PROTOCOL_DIMMER_LIGHT_KEY_COUNT) {
        cli_print("[CLI] Invalid key, use 1~16\r\n");
        return;
    }

    if (!cli_parse_u16_arg(argv[2], &color_temp_value) ||
        color_temp_value < 2700U || color_temp_value > 6400U) {
        cli_print("[CLI] Invalid color temp, use 2700~6400\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_DimmerLight_SendColorTemperature(
        (HOOCH_PROTOCOL_DimmerLightKey_t)key_value, color_temp_value);

    snprintf(buf, sizeof(buf), "[CLI] light_colortemp result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 调光灯色温上报（类型2：页面+通道+数值）
 * @note  light_colortemp_page page key percent(0~100)
 *        协议值域 0~100：0=全黄 100=全白
 */
static void cli_cmd_light_colortemp_page(int argc, char *argv[])
{
    uint8_t page_value;
    uint8_t key_value;
    uint8_t percent_value;
    HOOCH_PROTOCOL_DimmerLightResult_t result;
    char buf[80];

    if (argc != 4) {
        cli_print("[CLI] Usage: light_colortemp_page page(0~255) key(1~16) percent(0~100)\r\n");
        cli_print("[CLI] Example: light_colortemp_page 2 1 50\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &page_value)) {
        cli_print("[CLI] Invalid page, use 0~255\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &key_value) || key_value < 1U ||
        key_value > HOOCH_PROTOCOL_DIMMER_LIGHT_KEY_COUNT) {
        cli_print("[CLI] Invalid key, use 1~16\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[3], &percent_value) || percent_value > 100U) {
        cli_print("[CLI] Invalid percent, use 0~100\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_DimmerLight_SendColorTemperaturePage(
        page_value, (HOOCH_PROTOCOL_DimmerLightKey_t)key_value, percent_value);

    snprintf(buf, sizeof(buf), "[CLI] light_colortemp_page percent=%u result: %u\r\n",
             (unsigned int)percent_value, (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 调光灯开关上报（类型3：地址+数值）
 * @note  light_status_addr addr(0~65535) state(0/1)，addr 支持十进制或0x十六进制
 */
static void cli_cmd_light_status_addr(int argc, char *argv[])
{
    uint16_t address_value;
    uint8_t state_value;
    HOOCH_PROTOCOL_DimmerLightResult_t result;
    char buf[80];

    if (argc != 3) {
        cli_print("[CLI] Usage: light_status_addr addr(0~65535) state(0~255)\r\n");
        cli_print("[CLI] Example: light_status_addr 0x1234 1\r\n");
        return;
    }

    if (!cli_parse_u16_arg(argv[1], &address_value)) {
        cli_print("[CLI] Invalid address, use 0~65535 or 0x0000~0xFFFF\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &state_value)) {
        cli_print("[CLI] Invalid state, use 0~255\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_DimmerLight_SendSwitchAddr(
        address_value,
        (state_value == 1U) ? HOOCH_PROTOCOL_DIMMER_LIGHT_SWITCH_ON
                            : HOOCH_PROTOCOL_DIMMER_LIGHT_SWITCH_OFF);

    snprintf(buf, sizeof(buf), "[CLI] light_status_addr addr=%u state=%u result: %u\r\n",
             (unsigned int)address_value, (unsigned int)state_value, (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 调光灯亮度上报（类型3：地址+数值）
 * @note  light_brightness_addr addr(0~65535) brightness(1~100)
 */
static void cli_cmd_light_brightness_addr(int argc, char *argv[])
{
    uint16_t address_value;
    uint16_t brightness_value;
    HOOCH_PROTOCOL_DimmerLightResult_t result;
    char buf[80];

    if (argc != 3) {
        cli_print("[CLI] Usage: light_brightness_addr addr(0~65535) brightness(0~65535)\r\n");
        cli_print("[CLI] Example: light_brightness_addr 0x1234 85\r\n");
        return;
    }

    if (!cli_parse_u16_arg(argv[1], &address_value)) {
        cli_print("[CLI] Invalid address, use 0~65535 or 0x0000~0xFFFF\r\n");
        return;
    }

    if (!cli_parse_u16_arg(argv[2], &brightness_value)) {
        cli_print("[CLI] Invalid brightness, use 0~65535 or 0x0000~0xFFFF\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_DimmerLight_SendBrightnessAddr(address_value, brightness_value);

    snprintf(buf, sizeof(buf), "[CLI] light_brightness_addr addr=%u brightness=%u result: %u\r\n",
             (unsigned int)address_value, (unsigned int)brightness_value, (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 调光灯色温上报（类型3：地址+数值）
 * @note  light_colortemp_addr addr(0~65535) color_temp(2700~6400K)
 */
static void cli_cmd_light_colortemp_addr(int argc, char *argv[])
{
    uint16_t address_value;
    uint16_t color_temp_value;
    HOOCH_PROTOCOL_DimmerLightResult_t result;
    char buf[80];

    if (argc != 3) {
        cli_print("[CLI] Usage: light_colortemp_addr addr(0~65535) color_temp(0~65535)\r\n");
        cli_print("[CLI] Example: light_colortemp_addr 0x1234 2700\r\n");
        return;
    }

    if (!cli_parse_u16_arg(argv[1], &address_value)) {
        cli_print("[CLI] Invalid address, use 0~65535 or 0x0000~0xFFFF\r\n");
        return;
    }

    if (!cli_parse_u16_arg(argv[2], &color_temp_value)) {
        cli_print("[CLI] Invalid color temp, use 0~65535 or 0x0000~0xFFFF\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_DimmerLight_SendColorTemperatureAddr(address_value, color_temp_value);

    snprintf(buf, sizeof(buf), "[CLI] light_colortemp_addr addr=%u color_temp=%u result: %u\r\n",
             (unsigned int)address_value, (unsigned int)color_temp_value, (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 窗帘类型4全量上报：key(1~3) state(0-打开 1-暂停 2-关闭) set_travel current_travel
 */
static void cli_cmd_curtain_state(int argc, char *argv[])
{
    uint8_t key_value;
    uint8_t state_value;
    uint8_t set_travel_value;
    uint8_t current_travel_value;
    HOOCH_PROTOCOL_CurtainResult_t result;
    char buf[64];

    if (argc != 5) {
        cli_print("[CLI] Usage: curtain_state key(1~3) state(0/1/2) set(0~100) cur(0~100)\r\n");
        cli_print("[CLI] Example: curtain_state 1 0 100 60\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &key_value) || key_value < 1U || key_value > 3U) {
        cli_print("[CLI] Invalid key, use 1~3\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &state_value) || state_value > 2U) {
        cli_print("[CLI] Invalid state, use 0/1/2\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[3], &set_travel_value) || set_travel_value > 100U) {
        cli_print("[CLI] Invalid set travel, use 0~100\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[4], &current_travel_value) || current_travel_value > 100U) {
        cli_print("[CLI] Invalid current travel, use 0~100\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_Curtain_SendState(
        (HOOCH_PROTOCOL_CurtainKey_t)key_value,
        state_value,
        set_travel_value,
        current_travel_value);

    snprintf(buf, sizeof(buf), "[CLI] curtain_state result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 窗帘开关上报（类型2：页面+通道+数值）
 * @note  curtain_switch_page page key state(0/1)
 */
static void cli_cmd_curtain_switch_page(int argc, char *argv[])
{
    uint8_t page_value;
    uint8_t key_value;
    uint8_t state_value;
    HOOCH_PROTOCOL_CurtainResult_t result;
    char buf[80];

    if (argc != 4) {
        cli_print("[CLI] Usage: curtain_switch_page page(0~255) key(1~16) state(0/1)\r\n");
        cli_print("[CLI] Example: curtain_switch_page 3 1 1\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &page_value)) {
        cli_print("[CLI] Invalid page, use 0~255\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &key_value) || key_value < 1U ||
        key_value > HOOCH_PROTOCOL_CURTAIN_KEY_COUNT) {
        cli_print("[CLI] Invalid key, use 1~16\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[3], &state_value) || state_value > 1U) {
        cli_print("[CLI] Invalid state, use 0/1\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_Curtain_SendSwitchPage(
        page_value,
        (HOOCH_PROTOCOL_CurtainKey_t)key_value,
        (state_value == 1U) ? HOOCH_PROTOCOL_CURTAIN_SWITCH_ON
                            : HOOCH_PROTOCOL_CURTAIN_SWITCH_OFF);

    snprintf(buf, sizeof(buf), "[CLI] curtain_switch_page state=%u result: %u\r\n",
             (unsigned int)state_value, (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 窗帘停止上报（类型2：页面+通道+数值）
 * @note  curtain_stop_page page key state(0=关 1=开 2=停)
 */
static void cli_cmd_curtain_stop_page(int argc, char *argv[])
{
    uint8_t page_value;
    uint8_t key_value;
    uint8_t state_value;
    HOOCH_PROTOCOL_CurtainResult_t result;
    char buf[80];

    if (argc != 4) {
        cli_print("[CLI] Usage: curtain_stop_page page(0~255) key(1~16) state(0/1/2)\r\n");
        cli_print("[CLI] state: 0-close 1-open 2-stop; Example: curtain_stop_page 3 1 2\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &page_value)) {
        cli_print("[CLI] Invalid page, use 0~255\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &key_value) || key_value < 1U ||
        key_value > HOOCH_PROTOCOL_CURTAIN_KEY_COUNT) {
        cli_print("[CLI] Invalid key, use 1~16\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[3], &state_value) || state_value > 2U) {
        cli_print("[CLI] Invalid state, use 0/1/2\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_Curtain_SendStopPage(
        page_value, (HOOCH_PROTOCOL_CurtainKey_t)key_value, state_value);

    snprintf(buf, sizeof(buf), "[CLI] curtain_stop_page state=%u result: %u\r\n",
             (unsigned int)state_value, (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 窗帘开合百分比上报（类型2：页面+通道+数值）
 * @note  curtain_percent_page page key percent(0~100)
 */
static void cli_cmd_curtain_percent_page(int argc, char *argv[])
{
    uint8_t page_value;
    uint8_t key_value;
    uint8_t percent_value;
    HOOCH_PROTOCOL_CurtainResult_t result;
    char buf[80];

    if (argc != 4) {
        cli_print("[CLI] Usage: curtain_percent_page page(0~255) key(1~16) percent(0~100)\r\n");
        cli_print("[CLI] Example: curtain_percent_page 3 1 60\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &page_value)) {
        cli_print("[CLI] Invalid page, use 0~255\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &key_value) || key_value < 1U ||
        key_value > HOOCH_PROTOCOL_CURTAIN_KEY_COUNT) {
        cli_print("[CLI] Invalid key, use 1~16\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[3], &percent_value) || percent_value > 100U) {
        cli_print("[CLI] Invalid percent, use 0~100\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_Curtain_SendPercentPage(
        page_value, (HOOCH_PROTOCOL_CurtainKey_t)key_value, percent_value);

    snprintf(buf, sizeof(buf), "[CLI] curtain_percent_page percent=%u result: %u\r\n",
             (unsigned int)percent_value, (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 空调开关控制：ac_power ch(1~16) state(0/1)
 */
static void cli_cmd_ac_power(int argc, char *argv[])
{
    uint8_t channel_value;
    uint8_t state_value;
    HOOCH_PROTOCOL_AirConditionerResult_t result;
    char buf[64];

    if (argc != 3) {
        cli_print("[CLI] Usage: ac_power ch(1~16) state(0/1)\r\n");
        cli_print("[CLI] Example: ac_power 1 1\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &channel_value) || channel_value < 1U || channel_value > 16U) {
        cli_print("[CLI] Invalid channel, use 1~16\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &state_value) || state_value > 1U) {
        cli_print("[CLI] Invalid state, use 0/1\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_AirConditioner_SendPower(
        channel_value,
        (state_value == 1U) ? HOOCH_PROTOCOL_AIR_CONDITIONER_POWER_ON
                            : HOOCH_PROTOCOL_AIR_CONDITIONER_POWER_OFF);

    snprintf(buf, sizeof(buf), "[CLI] ac_power result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 空调模式控制：ac_mode ch(1~16) mode(1~4)
 * @note  mode: 1-制冷 2-送风 3-除湿 4-制热
 */
static void cli_cmd_ac_mode(int argc, char *argv[])
{
    uint8_t channel_value;
    uint8_t mode_value;
    HOOCH_PROTOCOL_AirConditionerResult_t result;
    char buf[64];

    if (argc != 3) {
        cli_print("[CLI] Usage: ac_mode ch(1~16) mode(1~4)\r\n");
        cli_print("[CLI] mode: 1-cool 2-fan 3-dry 4-heat\r\n");
        cli_print("[CLI] Example: ac_mode 1 1\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &channel_value) || channel_value < 1U || channel_value > 16U) {
        cli_print("[CLI] Invalid channel, use 1~16\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &mode_value) || mode_value < 1U || mode_value > 4U) {
        cli_print("[CLI] Invalid mode, use 1~4\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_AirConditioner_SendMode(
        channel_value, (HOOCH_PROTOCOL_AirConditionerMode_t)mode_value);

    snprintf(buf, sizeof(buf), "[CLI] ac_mode result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 空调模式上报（地址版）：ac_mode_addr addr(0~65535) mode(1~5)
 * @note  mode: 1-制冷 2-送风 3-除湿 4-制热 5-自动；addr 支持十进制或0x十六进制
 */
static void cli_cmd_ac_mode_addr(int argc, char *argv[])
{
    uint16_t address_value;
    uint8_t mode_value;
    HOOCH_PROTOCOL_AirConditionerResult_t result;
    char buf[80];

    if (argc != 3) {
        cli_print("[CLI] Usage: ac_mode_addr addr(0~65535) mode(0~5)\r\n");
        cli_print("[CLI] mode: 0-invalid 1-cool 2-fan 3-dry 4-heat 5-auto\r\n");
        cli_print("[CLI] Example: ac_mode_addr 0x1234 1\r\n");
        return;
    }

    if (!cli_parse_u16_arg(argv[1], &address_value)) {
        cli_print("[CLI] Invalid address, use 0~65535 or 0x0000~0xFFFF\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &mode_value) || mode_value > 5U) {
        cli_print("[CLI] Invalid mode, use 0~5\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_AirConditioner_SendModeAddr(
        address_value, (HOOCH_PROTOCOL_AirConditionerMode_t)mode_value);

    snprintf(buf, sizeof(buf), "[CLI] ac_mode_addr addr=%u mode=%u result: %u\r\n",
             (unsigned int)address_value, (unsigned int)mode_value, (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 空调风速控制：ac_fan ch(1~16) fan(1~4)
 * @note  fan: 1-自动 2-低风 3-中风 4-高风（协议值，内部转换为 HOOCH 风速枚举）
 */
static void cli_cmd_ac_fan(int argc, char *argv[])
{
    uint8_t channel_value;
    uint8_t fan_value;
    HOOCH_PROTOCOL_AirConditionerFanSpeed_t fan_speed;
    HOOCH_PROTOCOL_AirConditionerResult_t result;
    char buf[64];

    if (argc != 3) {
        cli_print("[CLI] Usage: ac_fan ch(1~16) fan(1~4)\r\n");
        cli_print("[CLI] fan: 1-auto 2-low 3-mid 4-high\r\n");
        cli_print("[CLI] Example: ac_fan 1 1\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &channel_value) || channel_value < 1U || channel_value > 16U) {
        cli_print("[CLI] Invalid channel, use 1~16\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &fan_value) || fan_value < 1U || fan_value > 4U) {
        cli_print("[CLI] Invalid fan, use 1~4\r\n");
        return;
    }

    switch (fan_value) {
    case 1U:  fan_speed = HOOCH_PROTOCOL_AIR_CONDITIONER_FAN_SPEED_AUTO;   break;
    case 2U:  fan_speed = HOOCH_PROTOCOL_AIR_CONDITIONER_FAN_SPEED_LOW;    break;
    case 3U:  fan_speed = HOOCH_PROTOCOL_AIR_CONDITIONER_FAN_SPEED_MEDIUM; break;
    default:  fan_speed = HOOCH_PROTOCOL_AIR_CONDITIONER_FAN_SPEED_HIGH;   break;
    }

    result = HOOCH_PROTOCOL_AirConditioner_SendFanSpeed(channel_value, fan_speed);

    snprintf(buf, sizeof(buf), "[CLI] ac_fan result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 空调温度控制：ac_temp ch(1~16) temp(16~32)
 */
static void cli_cmd_ac_temp(int argc, char *argv[])
{
    uint8_t channel_value;
    uint16_t temperature_value;
    HOOCH_PROTOCOL_AirConditionerResult_t result;
    char buf[64];

    if (argc != 3) {
        cli_print("[CLI] Usage: ac_temp ch(1~16) temp(16~32)\r\n");
        cli_print("[CLI] Example: ac_temp 1 26\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &channel_value) || channel_value < 1U || channel_value > 16U) {
        cli_print("[CLI] Invalid channel, use 1~16\r\n");
        return;
    }

    if (!cli_parse_u16_arg(argv[2], &temperature_value) ||
        temperature_value < 16U || temperature_value > 32U) {
        cli_print("[CLI] Invalid temperature, use 16~32\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_AirConditioner_SendTemperature(channel_value, temperature_value);

    snprintf(buf, sizeof(buf), "[CLI] ac_temp result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 86 盒子模组：上报重置状态(0x86)
 * @note  触发 HOOCH_PROTOCOL_SETTING_REPORT_EVENT_RESET,
 *        由 86box setting_report 回调发送 0x86 重置状态帧给全面屏
 */
static void cli_cmd_xm86_reset(int argc, char *argv[])
{
    HOOCH_PROTOCOL_SettingResult_t result;
    char buf[64];

    (void)argc;
    (void)argv;

    result = HOOCH_PROTOCOL_SettingReport_Send(
        HOOCH_PROTOCOL_SETTING_REPORT_EVENT_RESET,
        NULL,
        0U);

    snprintf(buf, sizeof(buf), "[CLI] xm86_reset result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 86 盒子模组：重置模块(0x83)
 * @note  直接向模组下发 0x83(数据 1), 模组会清掉配网信息并上报 0x86
 */
static void cli_cmd_xm86_reset_module(int argc, char *argv[])
{
    uint8_t result;
    char buf[64];

    (void)argc;
    (void)argv;

    result = xiaomi_86box_send_reset_module();

    snprintf(buf, sizeof(buf), "[CLI] xm86_reset_module result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 86 盒子模组：直接下发一帧 0x44 自定义参数帧(现场调试用)
 * @note  xm86_raw <rt> <type> <id> <seq> <subcmd> [d0 ... d7]
 *        rt = 上报类型: 0-本地设备 / 1-米家设备
 */
static void cli_cmd_xm86_raw(int argc, char *argv[])
{
    uint8_t params[8];
    uint8_t report_type;
    uint8_t type;
    uint8_t id;
    uint8_t seq;
    uint8_t subcmd;
    uint8_t count = 0U;
    uint8_t result;
    int i;
    char buf[80];

    if (argc < 6) {
        cli_print("[CLI] Usage: xm86_raw rt type id seq subcmd [d0..d7]\r\n");
        cli_print("[CLI] rt: 0=local 1=mijia; Example: xm86_raw 0 0xB1 1 1 1 1\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &report_type) || !cli_parse_u8_arg(argv[2], &type) ||
        !cli_parse_u8_arg(argv[3], &id) || !cli_parse_u8_arg(argv[4], &seq) ||
        !cli_parse_u8_arg(argv[5], &subcmd)) {
        cli_print("[CLI] Invalid header, use 0~255\r\n");
        return;
    }

    for (i = 6; (i < argc) && (count < (uint8_t)sizeof(params)); i++) {
        if (!cli_parse_u8_arg(argv[i], &params[count])) {
            cli_print("[CLI] Invalid data byte, use 0~255\r\n");
            return;
        }
        count++;
    }

    result = xiaomi_86box_send_report_ex(report_type, type, id, seq, subcmd,
                                         params, count);

    snprintf(buf, sizeof(buf), "[CLI] xm86_raw rt=%u type=0x%02X id=%u seq=%u sub=0x%02X len=%u result: %u\r\n",
             (unsigned int)report_type, (unsigned int)type, (unsigned int)id,
             (unsigned int)seq, (unsigned int)subcmd, (unsigned int)count,
             (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 情景上报：发送指定按键(1~8)的场景触发
 */
static void cli_cmd_tuya_scene(int argc, char *argv[])
{
    uint8_t key_value;
    HOOCH_PROTOCOL_SceneReportResult_t result;
    char buf[64];

    if (argc != 2) {
        cli_print("[CLI] Usage: tuya_scene key (1~8)\r\n");
        cli_print("[CLI] Example: tuya_scene 1\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &key_value) || key_value < 1U || key_value > 8U) {
        cli_print("[CLI] Invalid key, use 1~8\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_SceneReport_Send((HOOCH_PROTOCOL_SceneReportKey_t)key_value);

    snprintf(buf, sizeof(buf), "[CLI] tuya_scene result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 开关上报：上报指定开关(1~8)的开关状态(0/1)
 */
static void cli_cmd_tuya_switch(int argc, char *argv[])
{
    uint8_t key_value;
    uint8_t state_value;
    HOOCH_PROTOCOL_KeyStatusResult_t result;
    char buf[64];

    if (argc != 3) {
        cli_print("[CLI] Usage: tuya_switch key(1~8) state(0/1)\r\n");
        cli_print("[CLI] Example: tuya_switch 1 1\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &key_value) || key_value < 1U || key_value > 8U) {
        cli_print("[CLI] Invalid key, use 1~8\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &state_value) || state_value > 1U) {
        cli_print("[CLI] Invalid state, use 0/1\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_KeyStatus_ReportState(
        (HOOCH_PROTOCOL_KeyStatusKey_t)key_value,
        (state_value == 1U) ? HOOCH_PROTOCOL_KEY_STATUS_STATE_ON
                            : HOOCH_PROTOCOL_KEY_STATUS_STATE_OFF);

    snprintf(buf, sizeof(buf), "[CLI] tuya_switch result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 涂鸦获取天气：通过设置上报事件触发涂鸦天气/城市查询(0x3A)
 * @note  type: 0-温湿度/天气概况+7天预报 1-风向 2-城市 3-区县，缺省为0
 */
static void cli_cmd_tuya_weather(int argc, char *argv[])
{
    uint8_t weather_type = 0U;
    HOOCH_PROTOCOL_SettingReportEvent_t event = HOOCH_PROTOCOL_SETTING_REPORT_EVENT_GET_WEATHER;
    HOOCH_PROTOCOL_SettingResult_t result;
    char buf[80];

    if (argc > 2) {
        cli_print("[CLI] Usage: tuya_weather [type(0~3)]\r\n");
        cli_print("[CLI] type: 0-weather 1-wind 2-city 3-area\r\n");
        return;
    }

    if (argc == 2) {
        if (!cli_parse_u8_arg(argv[1], &weather_type) || weather_type > 3U) {
            cli_print("[CLI] Invalid type, use 0~3\r\n");
            return;
        }
    }

    switch (weather_type) {
    case 0U:  event = HOOCH_PROTOCOL_SETTING_REPORT_EVENT_GET_WEATHER; break;
    case 1U:  event = HOOCH_PROTOCOL_SETTING_REPORT_EVENT_GET_WIND;    break;
    case 2U:  event = HOOCH_PROTOCOL_SETTING_REPORT_EVENT_GET_CITY;    break;
    default:  event = HOOCH_PROTOCOL_SETTING_REPORT_EVENT_GET_AREA;    break;
    }

    result = HOOCH_PROTOCOL_SettingReport_Send(event, NULL, 0U);

    snprintf(buf, sizeof(buf), "[CLI] tuya_weather type=%u event=%u result: %u\r\n",
             (unsigned int)weather_type, (unsigned int)event, (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 按键开关上报：上报指定按键(1~16)的开关状态(0/1)
 */
static void cli_cmd_key_status(int argc, char *argv[])
{
    uint8_t key_value;
    uint8_t state_value;
    HOOCH_PROTOCOL_KeyStatusResult_t result;
    char buf[64];

    if (argc != 3) {
        cli_print("[CLI] Usage: key_status key(1~16) state(0/1)\r\n");
        cli_print("[CLI] Example: key_status 1 1\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &key_value) || key_value < 1U ||
        key_value > HOOCH_PROTOCOL_KEY_STATUS_KEY_COUNT) {
        cli_print("[CLI] Invalid key, use 1~16\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &state_value) || state_value > 1U) {
        cli_print("[CLI] Invalid state, use 0/1\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_KeyStatus_ReportState(
        (HOOCH_PROTOCOL_KeyStatusKey_t)key_value,
        (state_value == 1U) ? HOOCH_PROTOCOL_KEY_STATUS_STATE_ON
                            : HOOCH_PROTOCOL_KEY_STATUS_STATE_OFF);

    snprintf(buf, sizeof(buf), "[CLI] key_status result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 无线面板开关上报：上报指定按键(1~3)的开关状态(0/1)
 */
static void cli_cmd_wireless_panel(int argc, char *argv[])
{
    uint8_t key_value;
    uint8_t state_value;
    HOOCH_PROTOCOL_WirelessPanel86boxResult_t result;
    char buf[64];

    if (argc != 3) {
        cli_print("[CLI] Usage: wireless_panel key(1~3) state(0/1)\r\n");
        cli_print("[CLI] Example: wireless_panel 1 1\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[1], &key_value) || key_value < 1U ||
        key_value > HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_KEY_COUNT) {
        cli_print("[CLI] Invalid key, use 1~3\r\n");
        return;
    }

    if (!cli_parse_u8_arg(argv[2], &state_value) || state_value > 1U) {
        cli_print("[CLI] Invalid state, use 0/1\r\n");
        return;
    }

    result = HOOCH_PROTOCOL_WirelessPanel_ReportState_86box(
        (HOOCH_PROTOCOL_WirelessPanel86boxKey_t)key_value,
        (state_value == 1U) ? HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_STATE_ON
                            : HOOCH_PROTOCOL_WIRELESS_PANEL_86BOX_STATE_OFF);

    snprintf(buf, sizeof(buf), "[CLI] wireless_panel result: %u\r\n", (unsigned int)result);
    cli_print(buf);
}

/**
 * @brief 不支持属性上报：按位掩码(bit0~bit9)上报自身不支持项
 * @note  掩码展开为属性列表(位号+1)后调用 SendAttributes，
 *        帧内其余字段由各通道上报回调自行填充
 */
static void cli_cmd_tuya_unsup(int argc, char *argv[])
{
    HOOCH_PROTOCOL_UnsupportedAttribute_t list[10];
    HOOCH_PROTOCOL_SettingResult_t result;
    char *endptr;
    unsigned long mask;
    uint8_t count = 0U;
    uint8_t i;
    char buf[80];

    if (argc != 2) {
        cli_print("[CLI] Usage: tuya_unsup mask(bit0~bit9, e.g. 0x41)\r\n");
        cli_print("[CLI] bit0 AC, bit1 fresh air, bit2 floor heating, bit3 temperature, bit4 humidity\r\n");
        cli_print("[CLI] bit5 presence sensitivity, bit6 vibration, bit7 wallpaper, bit8 relay 5-8, bit9 ambience light\r\n");
        return;
    }

    mask = strtoul(argv[1], &endptr, 0);
    if (argv[1][0] == '\0' || endptr == NULL || *endptr != '\0' || mask > 0x3FFUL) {
        cli_print("[CLI] Invalid mask, use 0x000~0x3FF\r\n");
        return;
    }

    /* 位号 -> 属性编号(位号+1)，其余槽位填 NONE 作为列表结束标志 */
    for (i = 0U; i < 10U; i++) {
        if ((mask & (1UL << i)) != 0UL) {
            list[count++] = (HOOCH_PROTOCOL_UnsupportedAttribute_t)(i + 1U);
        }
    }
    while (count < (uint8_t)(sizeof(list) / sizeof(list[0]))) {
        list[count++] = HOOCH_PROTOCOL_UNSUPPORTED_ATTRIBUTE_NONE;
    }

    result = HOOCH_PROTOCOL_UnsupportedAttribute_SendAttributes(
        list[0], list[1], list[2], list[3], list[4],
        list[5], list[6], list[7], list[8], list[9]);

    snprintf(buf, sizeof(buf), "[CLI] tuya_unsup mask=0x%03X result: %u\r\n",
             (unsigned int)mask, (unsigned int)result);
    cli_print(buf);
}

/* ======================== 公共接口函数 ======================== */

/**
 * @brief CLI初始化
 */
void Hooch_CLI_Init(void)
{
    cli_rx_index = 0;
    cli_cmd_ready = 0;
    memset(cli_rx_buf, 0, CLI_RX_BUF_SIZE);

    /* 使能UART1接收中断 */
    __HAL_UART_CLEAR_FLAG(&huart1, UART_FLAG_RXNE | UART_FLAG_ORE | UART_FLAG_FE | UART_FLAG_NE);
    __HAL_UART_ENABLE_IT(&huart1, UART_IT_RXNE);

    cli_print("\r\n");
    cli_print("========================================\r\n");
    cli_print("  Hooch CLI v1.0\r\n");
    cli_print("  Commands: key_status / light_status  key(1~16) state(0/1)\r\n");
    cli_print("            wireless_panel key(1~3) state(0/1)\r\n");
    cli_print("            light_brightness key(1~16) 1~100 / light_colortemp key(1~16) 2700~6400\r\n");
    cli_print("            light_status_page page(0~255) key(1~16) state(0/1)\r\n");
    cli_print("            light_brightness_page page(0~255) key(1~16) 1~100\r\n");
    cli_print("            light_colortemp_page page(0~255) key(1~16) percent(0~100)\r\n");
    cli_print("            curtain_state key(1~3) state(0/1/2) set(0~100) cur(0~100)\r\n");
    cli_print("            curtain_switch_page page(0~255) key(1~16) state(0/1)\r\n");
    cli_print("            curtain_stop_page page(0~255) key(1~16) state(0/1/2)\r\n");
    cli_print("            curtain_percent_page page(0~255) key(1~16) percent(0~100)\r\n");
    cli_print("            tuya_join / tuya_reset / relay_switch ch(1~8) state(0/1) / tuya_weather [type(0~3)] / tuya_switch key(1~8) state(0/1) / tuya_scene key(1~8) / tuya_unsup mask(bit0~bit9)\r\n");
    cli_print("            ac_power ch state(0/1) / ac_mode ch mode(1~4) / ac_fan ch fan(1~4) / ac_temp ch temp(16~32)\r\n");
    cli_print("             xm86_reset / xm86_reset_module / xm86_raw rt type id seq subcmd [d0..d7]\r\n");
    cli_print("========================================\r\n");
    cli_print(CLI_PROMPT);
}

/**
 * @brief CLI接收字节回调(在USART1中断中调用)
 * @note  中断中只做FIFO缓存，不做任何发送操作，避免阻塞丢字符
 * @param data 接收到的字节
 */
void Hooch_CLI_RxCallback(uint8_t data)
{
    uint8_t next_head = (cli_fifo_head + 1) % CLI_FIFO_SIZE;
    if (next_head != cli_fifo_tail) {
        cli_fifo[cli_fifo_head] = data;
        cli_fifo_head = next_head;
    }
}

/**
 * @brief 从FIFO取一个字节
 * @param data 输出字节指针
 * @return 1取到数据，0无数据
 */
static uint8_t cli_fifo_pop(uint8_t *data)
{
    if (cli_fifo_head == cli_fifo_tail) return 0;
    *data = cli_fifo[cli_fifo_tail];
    cli_fifo_tail = (cli_fifo_tail + 1) % CLI_FIFO_SIZE;
    return 1;
}

/**
 * @brief CLI命令处理(在主循环中调用)
 * @note  负责从FIFO取字节、回显、组装命令行、执行命令
 */
void Hooch_CLI_Process(void)
{
    uint8_t ch;

    /* 从FIFO逐字节取出并处理 */
    while (cli_fifo_pop(&ch)) {
        if (cli_cmd_ready) continue;  /* 命令待执行，丢弃新输入 */

        if (ch == '\r' || ch == '\n') {
            if (cli_rx_index > 0) {
                cli_rx_buf[cli_rx_index] = '\0';
                cli_cmd_ready = 1;
            }
            UART1_SendChar('\r');
            UART1_SendChar('\n');
        } else if (ch == '\b' || ch == 0x7F) {
            if (cli_rx_index > 0) {
                cli_rx_index--;
                UART1_SendChar('\b');
                UART1_SendChar(' ');
                UART1_SendChar('\b');
            }
        } else {
            if (cli_rx_index < CLI_RX_BUF_SIZE - 1) {
                cli_rx_buf[cli_rx_index++] = ch;
                UART1_SendChar(ch);
            }
        }
    }

    /* 如果有命令就绪，执行 */
    if (!cli_cmd_ready) return;

    char *argv[CLI_MAX_ARGS];
    int argc;
    uint8_t cmd_found = 0;

    argc = cli_parse_args((char *)cli_rx_buf, argv);

    if (argc > 0) {
        for (uint8_t i = 0; i < CLI_CMD_COUNT; i++) {
            if (strcmp(argv[0], cli_cmd_table[i].name) == 0) {
                cli_cmd_table[i].handler(argc, argv);
                cmd_found = 1;
                break;
            }
        }

        if (!cmd_found) {
            cli_print("[CLI] Unknown cmd: ");
            cli_print(argv[0]);
            cli_print("\r\n");
        }
    }

    /* 重置缓冲区，打印提示符 */
    cli_rx_index = 0;
    cli_cmd_ready = 0;
    memset(cli_rx_buf, 0, CLI_RX_BUF_SIZE);
    cli_print(CLI_PROMPT);
}
