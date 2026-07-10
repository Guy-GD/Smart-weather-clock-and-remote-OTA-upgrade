#ifndef __USER_UART_H
#define __USER_UART_H

#include "stm32f10x.h"

/* ================================================================
 * 协议常量
 * ================================================================ */
#define FRAME_HEADER         0xAA
#define CMD_WEATHER          0x01
#define CMD_TIME             0x02
#define MAX_PACKET_LEN       16
#define UART_QUEUE_LEN       64

#define PACKET_WEATHER_LEN   6
#define PACKET_TIME_LEN      10
#define WEATHER_DATA_LEN     2
#define TIME_DATA_LEN        6

#define DATA_TIMEOUT_MS      10
#define OFFLINE_TIMEOUT_S    180

/* ================================================================
 * 状态机状态
 * ================================================================ */
typedef enum {
    STATE_WAIT_HEADER  = 0,
    STATE_WAIT_CMD     = 1,
    STATE_WAIT_LENGTH  = 2,
    STATE_WAIT_DATA    = 3,
    STATE_WAIT_CHECKSUM= 4
} ParserState_t;

/* ================================================================
 * 天气数据
 * ================================================================ */
typedef struct {
    int8_t  temperature;
    uint8_t weather_code;
    uint8_t is_valid;
} WeatherData_t;

/* ================================================================
 * 时间数据
 * ================================================================ */
typedef struct {
    uint8_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint8_t is_valid;
} TimeData_t;

/* ================================================================
 * 连接状态
 * ================================================================ */
typedef enum {
    CONNECT_STATUS_ONLINE  = 0,
    CONNECT_STATUS_OFFLINE = 1
} ConnectStatus_t;

/* ================================================================
 * 天气代码上限
 * ================================================================ */
#define WEATHER_CODE_MAX    38
#define WEATHER_CODE_NONE   99

/* ================================================================
 * 对外 API（供 TFT 显示等模块调用）
 * ================================================================ */
void UserUART_Init(void);

const WeatherData_t* UserUART_GetWeather(void);
const TimeData_t*    UserUART_GetTime(void);
ConnectStatus_t      UserUART_GetConnectStatus(void);
const char*          UserUART_WeatherCodeToString(uint8_t code);

#endif /* __USER_UART_H */