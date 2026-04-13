/**
 * @file main.c
 * @brief ESP32 嵌入式小项目入口
 *
 * 功能：
 *   1. 传感器任务：每秒采样 ADC（NTC 热敏电阻），将温度数据写入队列
 *   2. LED 任务：根据当前模式驱动 GPIO2 LED
 *   3. 主控任务：从队列读取温度，按阈值自动切换 LED 模式
 *
 * LED 模式与温度对应关系：
 *   T < 30 °C  → 慢闪（正常）
 *   30–50 °C   → 快闪（注意）
 *   > 50 °C    → SOS（告警）
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"

#include "led_control.h"
#include "sensor.h"

static const char *TAG = "MAIN";

/* ------------------------------------------------------------------ */
/*  硬件配置                                                            */
/* ------------------------------------------------------------------ */
#define LED_GPIO        2    /* 板载 LED */
#define SENSOR_CHANNEL  6    /* ADC1 通道 6 → GPIO34 */

/* ------------------------------------------------------------------ */
/*  温度告警阈值（°C）                                                  */
/* ------------------------------------------------------------------ */
#define TEMP_WARN_LOW   30.0f
#define TEMP_WARN_HIGH  50.0f

/* ------------------------------------------------------------------ */
/*  主控任务                                                            */
/* ------------------------------------------------------------------ */
static void main_task(void *arg)
{
    QueueHandle_t queue = (QueueHandle_t)arg;
    sensor_data_t data;

    for (;;) {
        if (xQueueReceive(queue, &data, pdMS_TO_TICKS(2000)) == pdTRUE) {
            led_mode_t mode;

            if (data.temperature_c < TEMP_WARN_LOW) {
                mode = LED_MODE_SLOW_BLINK;
                ESP_LOGI(TAG, "温度正常 (%.1f °C) → 慢闪", data.temperature_c);
            } else if (data.temperature_c < TEMP_WARN_HIGH) {
                mode = LED_MODE_FAST_BLINK;
                ESP_LOGW(TAG, "温度偏高 (%.1f °C) → 快闪", data.temperature_c);
            } else {
                mode = LED_MODE_SOS;
                ESP_LOGE(TAG, "温度过高 (%.1f °C) → SOS!", data.temperature_c);
            }

            led_set_mode(mode);
        } else {
            /* 超时未收到数据，可能传感器故障，进入 SOS 模式 */
            ESP_LOGE(TAG, "传感器超时，切换到 SOS 模式");
            led_set_mode(LED_MODE_SOS);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  应用入口                                                            */
/* ------------------------------------------------------------------ */
void app_main(void)
{
    ESP_LOGI(TAG, "嵌入式小项目启动");

    /* 初始化外设 */
    led_init(LED_GPIO);
    sensor_init(SENSOR_CHANNEL);

    /* 创建传感器数据队列（深度为 1，只保留最新值） */
    QueueHandle_t sensor_queue = xQueueCreate(1, sizeof(sensor_data_t));
    if (sensor_queue == NULL) {
        ESP_LOGE(TAG, "队列创建失败，系统停止");
        return;
    }

    /* 创建 FreeRTOS 任务 */
    xTaskCreate(led_task,    "led_task",    2048, NULL,         5, NULL);
    xTaskCreate(sensor_task, "sensor_task", 4096, sensor_queue, 4, NULL);
    xTaskCreate(main_task,   "main_task",   4096, sensor_queue, 3, NULL);

    ESP_LOGI(TAG, "所有任务已启动");
}
