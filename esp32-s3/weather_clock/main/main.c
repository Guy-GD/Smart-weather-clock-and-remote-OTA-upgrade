#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

// 定义一个标签，用于日志输出区分
static const char *TAG = "WeatherClock";

void app_main(void)
{
    int count = 0;
    
    // 打印启动信息
    ESP_LOGI(TAG, "System Started! Waiting for STM32...");

    while (1) {
        // 每隔1秒打印一次计数
        ESP_LOGI(TAG, "Running... Count: %d", count++);
        
        // 延时1000毫秒 (1秒)
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}