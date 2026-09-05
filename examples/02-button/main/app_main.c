#include <stdint.h>
#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lab_safety.h"
#include "debounce.h"

static TaskHandle_t button_task_handle;

/* 使用普通 ISR service，未声称本函数或 GPIO 调用具有 IRAM-safe 保证。 */
static void button_isr(void *arg)
{
    BaseType_t wake = pdFALSE;
    vTaskNotifyGiveFromISR(button_task_handle, &wake);
    if (wake) portYIELD_FROM_ISR();
}

void app_main(void)
{
    if (lab_compile_only()) return;
    const gpio_num_t pin = CONFIG_LAB_BUTTON_GPIO;
    ESP_ERROR_CHECK(GPIO_IS_VALID_GPIO(pin) ? ESP_OK : ESP_ERR_INVALID_ARG);
    const gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << pin,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&cfg));
    button_task_handle = xTaskGetCurrentTaskHandle();
    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_isr_handler_add(pin, button_isr, NULL));
    ESP_ERROR_CHECK(gpio_set_intr_type(pin, GPIO_INTR_ANYEDGE));
    ESP_ERROR_CHECK(gpio_intr_enable(pin));

    int initial = gpio_get_level(pin);
    button_debounce_t state = {
        .candidate = initial,
        .stable = initial,
        .changed_at = esp_timer_get_time(),
    };
    const TickType_t poll_ticks = pdMS_TO_TICKS(5) > 0 ? pdMS_TO_TICKS(5) : 1;
    ESP_LOGI("button", "initial=%s", state.stable == 0 ? "pressed" : "released");
    while (true) {
        /* 通知可以合并边沿；真实电平由任务重读，不能把边沿数当点击数。 */
        uint32_t edges = ulTaskNotifyTake(pdTRUE, poll_ticks);
        int raw = gpio_get_level(pin);
        int64_t now = esp_timer_get_time();
        if (button_debounce_sample(&state, raw, edges > 0, now)) {
            ESP_LOGI("button", "stable=%s", state.stable == 0 ? "pressed" : "released");
        }
    }
}
