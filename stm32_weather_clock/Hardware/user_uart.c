#include "user_uart.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <string.h>

/* ================================================================
 * 阶段1：静态变量 - 队列、任务句柄
 * ================================================================ */
static QueueHandle_t uart_queue        = NULL;
static TaskHandle_t   uart_task_handle  = NULL;

/* ================================================================
 * 阶段2：协议解析状态机 - 内部变量
 * ================================================================ */
static ParserState_t parser_state  = STATE_WAIT_HEADER;
static uint8_t       packet_buf[MAX_PACKET_LEN];
static uint8_t       packet_idx    = 0;
static uint8_t       data_len      = 0;
static uint8_t       checksum_acc  = 0;

/* ================================================================
 * 阶段3：业务数据 - 天气、时间、连接状态
 * ================================================================ */
static WeatherData_t   g_weather;
static TimeData_t      g_time;
static TickType_t      g_last_valid_tick = 0; /* 上次收到有效包的系统tick */

/* ================================================================
 * 阶段3：天气代码 → 字符串映射表
 * ================================================================ */
static const char* weather_strings[] = {
    [0]  = "晴",
    [1]  = "多云",
    [2]  = "阴",
    [3]  = "阵雨",
    [4]  = "雷阵雨",
    [5]  = "雷阵雨伴有冰雹",
    [6]  = "雨夹雪",
    [7]  = "小雨",
    [8]  = "中雨",
    [9]  = "大雨",
    [10] = "暴雨",
    [11] = "大暴雨",
    [12] = "特大暴雨",
    [13] = "阵雪",
    [14] = "小雪",
    [15] = "中雪",
    [16] = "大雪",
    [17] = "暴雪",
    [18] = "雾",
    [19] = "冻雨",
    [20] = "沙尘暴",
    [21] = "小到中雨",
    [22] = "中到大雨",
    [23] = "大到暴雨",
    [24] = "暴雨到大暴雨",
    [25] = "大暴雨到特大暴雨",
    [26] = "小到中雪",
    [27] = "中到大雪",
    [28] = "大到暴雪",
    [29] = "浮尘",
    [30] = "扬沙",
    [31] = "强沙尘暴",
    [32] = "浓雾",
    [33] = "强浓雾",
    [34] = "中度霾",
    [35] = "重度霾",
    [36] = "严重霾",
    [37] = "大暴雨",
    [38] = "特大暴雨",
};

#define WEATHER_STRING_COUNT \
    (sizeof(weather_strings) / sizeof(weather_strings[0]))

/* ================================================================
 * 阶段3：前向声明（供阶段2的 FSM 校验通过后调用）
 * ================================================================ */
static void Handle_Weather(const uint8_t *data);
static void Handle_TimeSync(const uint8_t *data);

/* ================================================================
 * 阶段1：USART1 GPIO 初始化 (PA9=TX, PA10=RX)
 * ================================================================ */
static void USART1_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
}

/* ================================================================
 * 阶段1：USART1 外设初始化
 * ================================================================ */
static void USART1_Config(void)
{
    USART_InitTypeDef USART_InitStructure;

    USART_DeInit(USART1);

    USART_InitStructure.USART_BaudRate            = 115200;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl  = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &USART_InitStructure);

    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART1, ENABLE);
}

/* ================================================================
 * 阶段1：NVIC 中断优先级配置
 * configMAX_SYSCALL_INTERRUPT_PRIORITY = 191 → ST库优先级 = 11
 * USART1 取 13 > 11，确保 ISR 中可安全调用 FreeRTOS API
 * ================================================================ */
static void USART1_NVIC_Init(void)
{
    NVIC_InitTypeDef NVIC_InitStructure;

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    NVIC_InitStructure.NVIC_IRQChannel                    = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority  = 13;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority         = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                 = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/* ================================================================
 * 阶段1：中断服务函数 - DR → xQueueSendFromISR
 * ================================================================ */
void USART1_IRQHandler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        uint8_t byte = (uint8_t)USART_ReceiveData(USART1);
        xQueueSendFromISR(uart_queue, &byte, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

/* ================================================================
 * 阶段2：状态机重置
 * ================================================================ */
static void Parser_Reset(void)
{
    parser_state  = STATE_WAIT_HEADER;
    packet_idx    = 0;
    data_len      = 0;
    checksum_acc  = 0;
}

/* ================================================================
 * 阶段2：协议解析任务 - 五状态 FSM
 *
 *   HEADER → CMD → LENGTH → DATA → CHECKSUM → 分发 → HEADER
 *   任意异常 → Parser_Reset() → HEADER
 *
 * 边界条件：
 *   - Length > MAX_PACKET_LEN     → 重置
 *   - CMD 非 0x01/0x02            → 重置
 *   - 校验和不匹配                → 重置
 *   - DATA 每字节 10ms 超时       → 重置
 *   - CMD/LENGTH/CHECKSUM 50ms超时 → 重置
 * ================================================================ */
static void UART_ParseTask(void *pvParameters)
{
    uint8_t byte;
    (void)pvParameters;

    for (;;)
    {
        switch (parser_state)
        {
            case STATE_WAIT_HEADER:
                if (xQueueReceive(uart_queue, &byte, portMAX_DELAY) == pdTRUE)
                {
                    if (byte == FRAME_HEADER)
                    {
                        packet_buf[0]  = byte;
                        packet_idx     = 1;
                        checksum_acc   = byte;
                        parser_state   = STATE_WAIT_CMD;
                    }
                }
                break;

            case STATE_WAIT_CMD:
                if (xQueueReceive(uart_queue, &byte, pdMS_TO_TICKS(50)) == pdTRUE)
                {
                    if (byte != CMD_WEATHER && byte != CMD_TIME)
                    {
                        Parser_Reset();
                        break;
                    }
                    packet_buf[packet_idx++] = byte;
                    checksum_acc            += byte;
                    parser_state             = STATE_WAIT_LENGTH;
                }
                else
                {
                    Parser_Reset();
                }
                break;

            case STATE_WAIT_LENGTH:
                if (xQueueReceive(uart_queue, &byte, pdMS_TO_TICKS(50)) == pdTRUE)
                {
                    if (byte > MAX_PACKET_LEN)
                    {
                        Parser_Reset();
                        break;
                    }
                    data_len                 = byte;
                    packet_buf[packet_idx++] = byte;
                    checksum_acc            += byte;
                    parser_state             = STATE_WAIT_DATA;
                }
                else
                {
                    Parser_Reset();
                }
                break;

            case STATE_WAIT_DATA:
                if (xQueueReceive(uart_queue, &byte,
                                  pdMS_TO_TICKS(DATA_TIMEOUT_MS)) == pdTRUE)
                {
                    packet_buf[packet_idx++] = byte;
                    checksum_acc            += byte;

                    if (packet_idx >= (3 + data_len))
                    {
                        parser_state = STATE_WAIT_CHECKSUM;
                    }
                }
                else
                {
                    Parser_Reset();
                }
                break;

            case STATE_WAIT_CHECKSUM:
                if (xQueueReceive(uart_queue, &byte, pdMS_TO_TICKS(50)) == pdTRUE)
                {
                    if (byte != (checksum_acc & 0xFF))
                    {
                        Parser_Reset();
                        break;
                    }

                    /* 校验通过，业务分发 */
                    switch (packet_buf[1])
                    {
                        case CMD_WEATHER:
                            Handle_Weather(&packet_buf[3]);
                            break;
                        case CMD_TIME:
                            Handle_TimeSync(&packet_buf[3]);
                            break;
                        default:
                            break;
                    }

                    Parser_Reset();
                }
                else
                {
                    Parser_Reset();
                }
                break;

            default:
                Parser_Reset();
                break;
        }
    }
}

/* ================================================================
 * 阶段3：天气数据处理
 *
 * 协议字段：
 *   data[0] = int8_t  温度 (-128 ~ +127 ℃)
 *   data[1] = uint8_t 天气代码 (0~38, 99=无)
 *
 * 边界条件：int8_t 直接赋值，不经过 uint8_t 中间转换
 * ================================================================ */
static void Handle_Weather(const uint8_t *data)
{
    /* data[0] 是有符号温度，直接赋值给 int8_t */
    g_weather.temperature  = (int8_t)data[0];
    g_weather.weather_code = data[1];
    g_weather.is_valid     = 1;
    g_last_valid_tick      = xTaskGetTickCount();
}

/* ================================================================
 * 阶段3：时间同步处理
 *
 * 协议字段：
 *   data[0] = uint8_t 年 (后两位, 2026→26)
 *   data[1] = uint8_t 月 (1~12)
 *   data[2] = uint8_t 日 (1~31)
 *   data[3] = uint8_t 时 (0~23)
 *   data[4] = uint8_t 分 (0~59)
 *   data[5] = uint8_t 秒 (0~59)
 *
 * 同步 STM32 RTC：设置 RTC 计数器
 * ================================================================ */
static void Handle_TimeSync(const uint8_t *data)
{
    uint32_t rtc_counter;

    g_time.year     = data[0];
    g_time.month    = data[1];
    g_time.day      = data[2];
    g_time.hour     = data[3];
    g_time.minute   = data[4];
    g_time.second   = data[5];
    g_time.is_valid = 1;
    g_last_valid_tick = xTaskGetTickCount();

    /* 更新 STM32 RTC */
    rtc_counter =  (uint32_t)g_time.hour   * 3600
                 + (uint32_t)g_time.minute * 60
                 + (uint32_t)g_time.second;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
    PWR_BackupAccessCmd(ENABLE);

    RTC_WaitForLastTask();
    RTC_SetCounter(rtc_counter);
    RTC_WaitForLastTask();

    PWR_BackupAccessCmd(DISABLE);
}

/* ================================================================
 * 阶段3：总初始化 - GPIO/USART/NVIC/Queue/Task
 * ================================================================ */
void UserUART_Init(void)
{
    /* 初始化业务数据 */
    memset(&g_weather, 0, sizeof(g_weather));
    memset(&g_time,    0, sizeof(g_time));
    g_last_valid_tick = xTaskGetTickCount();

    USART1_GPIO_Init();
    USART1_Config();
    USART1_NVIC_Init();

    uart_queue = xQueueCreate(UART_QUEUE_LEN, sizeof(uint8_t));

    if (uart_queue != NULL)
    {
        xTaskCreate(UART_ParseTask, "UART_Task", 256,
                    NULL, 1, &uart_task_handle);
    }
}

/* ================================================================
 * 阶段3：对外 API - 获取最新天气数据
 * 返回常量指针，外部只读
 * ================================================================ */
const WeatherData_t* UserUART_GetWeather(void)
{
    return &g_weather;
}

/* ================================================================
 * 阶段3：对外 API - 获取最新时间数据
 * ================================================================ */
const TimeData_t* UserUART_GetTime(void)
{
    return &g_time;
}

/* ================================================================
 * 阶段3：对外 API - 获取连接状态
 * 超过 OFFLINE_TIMEOUT_S 秒未收到有效包 → 判定离线
 * ================================================================ */
ConnectStatus_t UserUART_GetConnectStatus(void)
{
    TickType_t elapsed;

    if (g_last_valid_tick == 0)
    {
        return CONNECT_STATUS_OFFLINE;
    }

    elapsed = xTaskGetTickCount() - g_last_valid_tick;

    if (elapsed >= pdMS_TO_TICKS(OFFLINE_TIMEOUT_S * 1000))
    {
        return CONNECT_STATUS_OFFLINE;
    }

    return CONNECT_STATUS_ONLINE;
}

/* ================================================================
 * 阶段3：对外 API - 天气代码转字符串
 * 越界代码返回 "无"
 * ================================================================ */
const char* UserUART_WeatherCodeToString(uint8_t code)
{
    if (code == WEATHER_CODE_NONE)
    {
        return "无";
    }
    if (code >= WEATHER_STRING_COUNT)
    {
        return "无";
    }
    return weather_strings[code];
}