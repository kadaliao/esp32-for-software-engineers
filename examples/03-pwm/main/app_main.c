#include <stdint.h>
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lab_safety.h"

void app_main(void)
{
    if (lab_compile_only()) return;
    ESP_ERROR_CHECK(GPIO_IS_VALID_OUTPUT_GPIO(CONFIG_LAB_LED_GPIO)
                    ? ESP_OK : ESP_ERR_INVALID_ARG);
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));
    const ledc_channel_config_t channel = {
        .gpio_num = CONFIG_LAB_LED_GPIO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&channel));
    const uint32_t levels[] = {0, 256, 512, 768, 1023, 768, 512, 256};
    while (true) {
        for (unsigned i = 0; i < sizeof(levels) / sizeof(levels[0]); ++i) {
            ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, levels[i]));
            ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
            ESP_LOGI("pwm", "frequency=5000Hz duty=%lu/1024", (unsigned long)levels[i]);
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }
}
