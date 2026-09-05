#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lab_safety.h"

void app_main(void)
{
    if (lab_compile_only()) return;
    const adc_channel_t channel = CONFIG_LAB_ADC_CHANNEL;
    int gpio = -1;
    ESP_ERROR_CHECK(adc_oneshot_channel_to_io(ADC_UNIT_1, channel, &gpio));
    ESP_ERROR_CHECK(GPIO_IS_VALID_GPIO(gpio) ? ESP_OK : ESP_ERR_INVALID_ARG);
    ESP_LOGI("adc", "ADC1 channel=%d maps to GPIO=%d; check this against your wiring", channel, gpio);
    const adc_oneshot_unit_init_cfg_t unit_cfg = {.unit_id = ADC_UNIT_1};
    adc_oneshot_unit_handle_t unit;
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_cfg, &unit));
    const adc_oneshot_chan_cfg_t chan_cfg = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(unit, channel, &chan_cfg));
    const adc_cali_curve_fitting_config_t cali_cfg = {
        .unit_id = ADC_UNIT_1,
        .chan = channel,
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    adc_cali_handle_t cali = NULL;
    esp_err_t err = adc_cali_create_scheme_curve_fitting(&cali_cfg, &cali);
    if (err == ESP_ERR_NOT_SUPPORTED) {
        ESP_LOGW("adc", "calibration unavailable; report raw values only");
    } else {
        ESP_ERROR_CHECK(err);
    }
    while (true) {
        int sum = 0;
        int min = 4095;
        int max = 0;
        int count = 0;
        for (int i = 0; i < 32; ++i) {
            int raw;
            err = adc_oneshot_read(unit, channel, &raw);
            if (err != ESP_OK) {
                ESP_LOGW("adc", "read failed: %s", esp_err_to_name(err));
                break;
            }
            sum += raw;
            if (raw < min) min = raw;
            if (raw > max) max = raw;
            ++count;
        }
        if (count > 0) {
            int average = sum / count;
            ESP_LOGI("adc", "samples=%d raw_avg=%d min=%d max=%d", count, average, min, max);
            if (cali != NULL) {
                int mv;
                ESP_ERROR_CHECK(adc_cali_raw_to_voltage(cali, average, &mv));
                ESP_LOGI("adc", "approximate=%dmV (calibrated mean code)", mv);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}
