#pragma once

#include <stdint.h>

/**
 * @brief LED 工作模式
 */
typedef enum {
    LED_MODE_OFF        = 0, /**< 常灭 */
    LED_MODE_ON         = 1, /**< 常亮 */
    LED_MODE_SLOW_BLINK = 2, /**< 慢闪 (1 Hz) */
    LED_MODE_FAST_BLINK = 3, /**< 快闪 (5 Hz) */
    LED_MODE_SOS        = 4, /**< SOS 摩尔斯码 */
} led_mode_t;

/**
 * @brief 初始化 LED GPIO
 *
 * @param gpio_num  连接 LED 的 GPIO 编号
 */
void led_init(int gpio_num);

/**
 * @brief 设置 LED 工作模式
 *
 * @param mode  目标模式，见 led_mode_t
 */
void led_set_mode(led_mode_t mode);

/**
 * @brief LED 控制任务（传入 FreeRTOS xTaskCreate）
 *
 * 本任务在内部循环中根据当前模式控制 LED 输出，
 * 调用方需确保在调用本任务前已调用 led_init()。
 *
 * @param arg  未使用，传 NULL 即可
 */
void led_task(void *arg);
