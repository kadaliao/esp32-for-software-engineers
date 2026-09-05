#include <stdbool.h>
#include "driver/gpio.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lab_safety.h"

void app_main(void)
{
    if (lab_compile_only()) return;
    const gpio_num_t led = CONFIG_LAB_LED_GPIO;
    ESP_ERROR_CHECK(GPIO_IS_VALID_OUTPUT_GPIO(led) ? ESP_OK : ESP_ERR_INVALID_ARG);
    ESP_ERROR_CHECK(gpio_set_level(led, 0));
    const gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << led,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&cfg));
    bool on = false;
    while (true) {
        on = !on;
        ESP_ERROR_CHECK(gpio_set_level(led, on));
        ESP_LOGI("gpio", "LED=%s GPIO=%d", on ? "ON" : "OFF", led);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
