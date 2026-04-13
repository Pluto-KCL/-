#pragma once

#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

/**
 * @brief 传感器采样结果
 */
typedef struct {
    int     raw_adc;       /**< ADC 原始读数 (0–4095, 12-bit) */
    float   voltage_v;     /**< 换算后的电压值（V） */
    float   temperature_c; /**< 换算后的温度（°C） */
} sensor_data_t;

/**
 * @brief 初始化 ADC 通道
 *
 * @param adc_channel  ADC1 通道编号（0–9），对应 GPIO 见数据手册
 *                     ESP32 默认：通道 6 → GPIO34
 */
void sensor_init(int adc_channel);

/**
 * @brief 读取一次传感器数据
 *
 * @param[out] out  输出采样结果
 * @return  0 成功，非 0 失败
 */
int sensor_read(sensor_data_t *out);

/**
 * @brief 传感器采集任务（传入 FreeRTOS xTaskCreate）
 *
 * 每隔 1 秒采样一次，将结果发送到 @p queue 队列。
 * 调用前需先调用 sensor_init()。
 *
 * @param arg  QueueHandle_t（强转为 void *），任务内部会向该队列写入 sensor_data_t
 */
void sensor_task(void *arg);
