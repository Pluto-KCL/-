#include "sensor.h"

#include <math.h>
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "SENSOR";

/* ------------------------------------------------------------------ */
/*  NTC 热敏电阻参数（10kΩ @ 25°C，B = 3950）                          */
/* ------------------------------------------------------------------ */
#define NTC_R25        10000.0f   /* 25°C 时电阻值 (Ω) */
#define NTC_B          3950.0f   /* B 系数 */
#define NTC_R_SERIES   10000.0f  /* 串联分压电阻 (Ω) */
#define ADC_VREF       3.3f      /* 参考电压 (V) */
#define ADC_FULL_SCALE 4095.0f   /* 12-bit 满量程 */
#define T25_K          298.15f   /* 25°C 对应开尔文温度 */

static adc_oneshot_unit_handle_t s_adc_handle;
static int s_channel;

/* ------------------------------------------------------------------ */
/*  公共 API                                                            */
/* ------------------------------------------------------------------ */

void sensor_init(int adc_channel)
{
    s_channel = adc_channel;

    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id  = ADC_UNIT_1,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_cfg, &s_adc_handle));

    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten    = ADC_ATTEN_DB_12,   /* 0–3.3 V 量程 */
        .bitwidth = ADC_BITWIDTH_12,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(s_adc_handle, adc_channel, &chan_cfg));

    ESP_LOGI(TAG, "ADC 初始化完成，通道 %d", adc_channel);
}

int sensor_read(sensor_data_t *out)
{
    if (out == NULL) {
        return -1;
    }

    int raw = 0;
    esp_err_t err = adc_oneshot_read(s_adc_handle, s_channel, &raw);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "ADC 读取失败: %s", esp_err_to_name(err));
        return -1;
    }

    /* 电压换算 */
    float voltage = (float)raw / ADC_FULL_SCALE * ADC_VREF;

    /* NTC 电阻值（分压公式：V_out = Vcc * R_NTC / (R_series + R_NTC)） */
    float r_ntc = NTC_R_SERIES * voltage / (ADC_VREF - voltage + 1e-6f);

    /* Steinhart–Hart 简化式（B 参数方程）：
     *   1/T = 1/T25 + (1/B) * ln(R / R25) */
    float temp_k = 1.0f / (1.0f / T25_K + logf(r_ntc / NTC_R25) / NTC_B);
    float temp_c = temp_k - 273.15f;

    out->raw_adc       = raw;
    out->voltage_v     = voltage;
    out->temperature_c = temp_c;

    return 0;
}

/* ------------------------------------------------------------------ */
/*  FreeRTOS 任务                                                       */
/* ------------------------------------------------------------------ */

void sensor_task(void *arg)
{
    QueueHandle_t queue = (QueueHandle_t)arg;
    sensor_data_t data;

    for (;;) {
        if (sensor_read(&data) == 0) {
            ESP_LOGI(TAG, "Temperature = %.1f °C  (raw=%d, %.2f V)",
                     data.temperature_c, data.raw_adc, data.voltage_v);

            /* 队列满时丢弃旧数据，保持最新值 */
            if (xQueueSend(queue, &data, 0) != pdTRUE) {
                sensor_data_t dummy;
                xQueueReceive(queue, &dummy, 0);
                xQueueSend(queue, &data, 0);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
