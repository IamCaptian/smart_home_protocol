/**
  ******************************************************************************
  * @file    hooch_cli_driver.c
  * @brief   基于UART1的CLI命令行驱动，仅保留配网、重置与人感上报命令
  *            tuya_join  : 发起配网（HOOCH_PROTOCOL_SETTING_REPORT_EVENT_NETWORK_JOIN）
  *            tuya_reset : 重置模组（HOOCH_PROTOCOL_SETTING_REPORT_EVENT_RESET）
  *            human_presence : 人感上报（HOOCH_PROTOCOL_SETTING_REPORT_EVENT_HUMAN_PRESENCE）
  ******************************************************************************
  */

#include "main.h"
#include "hooch_protocol.h"
#include "usart.h"
#include "user_printf.h"
#include <string.h>
#include <stdint.h>

/* ======================== 配置定义 ======================== */
#define CLI_RX_BUF_SIZE       128     /* CLI接收缓冲区大小 */
#define CLI_MAX_ARGS          16      /* 最大参数个数 */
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
static void cli_cmd_human_presence(int argc, char *argv[]);

/* ======================== 命令表 ======================== */
static const cli_cmd_t cli_cmd_table[] = {
    {"tuya_join",          "Tuya start network join",                        cli_cmd_tuya_join},
    {"tuya_reset",         "Tuya report reset (module reset)",               cli_cmd_tuya_reset},
    {"human_presence",     "Human presence report: human_presence [state(0/1)]", cli_cmd_human_presence},
};

#define CLI_CMD_COUNT  (sizeof(cli_cmd_table) / sizeof(cli_cmd_table[0]))

/* ======================== 私有函数 ======================== */

/**
 * @brief 通过UART1打印CLI输出
 */
static void cli_print(const char *str)
{
    UART1_SendString(str);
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
 * @brief 人感上报：发送 HUMAN_PRESENCE 设置上报事件
 * @note  payload 1 字节: 0-无感应 1-有人, 缺省为 1
 */
static void cli_cmd_human_presence(int argc, char *argv[])
{
    uint8_t presence = 1U;
    HOOCH_PROTOCOL_SettingResult_t result;
    char buf[64];

    if (argc > 2) {
        cli_print("[CLI] Usage: human_presence [state(0/1)]\r\n");
        cli_print("[CLI] Example: human_presence 1\r\n");
        return;
    }

    if (argc == 2) {
        if ((strcmp(argv[1], "0") != 0) && (strcmp(argv[1], "1") != 0)) {
            cli_print("[CLI] Invalid state, use 0/1\r\n");
            return;
        }
        presence = (uint8_t)(argv[1][0] - '0');
    }

    result = HOOCH_PROTOCOL_SettingReport_Send(
        HOOCH_PROTOCOL_SETTING_REPORT_EVENT_HUMAN_PRESENCE,
        &presence,
        1U);

    snprintf(buf, sizeof(buf), "[CLI] human_presence state=%u result: %u\r\n",
             (unsigned int)presence, (unsigned int)result);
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
    cli_print("  Commands: tuya_join / tuya_reset / human_presence [state(0/1)]\r\n");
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
