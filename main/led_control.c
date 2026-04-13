#include "led_control.h"

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "LED";

static int s_gpio_num = 2;          /* 默认使用板载 LED (GPIO2) */
static volatile led_mode_t s_mode = LED_MODE_OFF;

/* ------------------------------------------------------------------ */
/*  内部辅助：输出高/低电平                                             */
/* ------------------------------------------------------------------ */
static inline void led_on(void)  { gpio_set_level(s_gpio_num, 1); }
static inline void led_off(void) { gpio_set_level(s_gpio_num, 0); }

/* ------------------------------------------------------------------ */
/*  公共 API                                                            */
/* ------------------------------------------------------------------ */

void led_init(int gpio_num)
{
    s_gpio_num = gpio_num;

    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << gpio_num),
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&cfg);
    led_off();
    ESP_LOGI(TAG, "LED 初始化完成，GPIO%d", gpio_num);
}

void led_set_mode(led_mode_t mode)
{
    if (s_mode != mode) {
        s_mode = mode;
        ESP_LOGI(TAG, "模式切换 -> %d", (int)mode);
    }
}

/* ------------------------------------------------------------------ */
/*  SOS 模式：· · · — — — · · ·                                        */
/* ------------------------------------------------------------------ */
static void blink_sos(void)
{
    const int dot_ms  = 120;
    const int dash_ms = 360;
    const int gap_ms  = 120;
    const int word_gap = 840;

    int i;
    /* S : · · · */
    for (i = 0; i < 3; i++) {
        led_on();  vTaskDelay(pdMS_TO_TICKS(dot_ms));
        led_off(); vTaskDelay(pdMS_TO_TICKS(gap_ms));
    }
    vTaskDelay(pdMS_TO_TICKS(gap_ms));

    /* O : — — — */
    for (i = 0; i < 3; i++) {
        led_on();  vTaskDelay(pdMS_TO_TICKS(dash_ms));
        led_off(); vTaskDelay(pdMS_TO_TICKS(gap_ms));
    }
    vTaskDelay(pdMS_TO_TICKS(gap_ms));

    /* S : · · · */
    for (i = 0; i < 3; i++) {
        led_on();  vTaskDelay(pdMS_TO_TICKS(dot_ms));
        led_off(); vTaskDelay(pdMS_TO_TICKS(gap_ms));
    }
    vTaskDelay(pdMS_TO_TICKS(word_gap));
}

/* ------------------------------------------------------------------ */
/*  FreeRTOS 任务                                                       */
/* ------------------------------------------------------------------ */

void led_task(void *arg)
{
    (void)arg;

    for (;;) {
        switch (s_mode) {
        case LED_MODE_OFF:
            led_off();
            vTaskDelay(pdMS_TO_TICKS(100));
            break;

        case LED_MODE_ON:
            led_on();
            vTaskDelay(pdMS_TO_TICKS(100));
            break;

        case LED_MODE_SLOW_BLINK:   /* 1 Hz：亮 500ms / 灭 500ms */
            led_on();
            vTaskDelay(pdMS_TO_TICKS(500));
            led_off();
            vTaskDelay(pdMS_TO_TICKS(500));
            break;

        case LED_MODE_FAST_BLINK:   /* 5 Hz：亮 100ms / 灭 100ms */
            led_on();
            vTaskDelay(pdMS_TO_TICKS(100));
            led_off();
            vTaskDelay(pdMS_TO_TICKS(100));
            break;

        case LED_MODE_SOS:
            blink_sos();
            break;

        default:
            vTaskDelay(pdMS_TO_TICKS(100));
            break;
        }
    }
}
