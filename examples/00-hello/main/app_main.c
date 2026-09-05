#include "esp_log.h"
#include "esp_system.h"
#include "esp_app_desc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void app_main(void)
{
    const esp_app_desc_t *app = esp_app_get_description();
    ESP_LOGI("hello", "project=%s version=%s IDF=%s reset=%d",
             app->project_name, app->version, app->idf_ver, esp_reset_reason());
    for (unsigned count = 1; count <= 5; ++count) {
        ESP_LOGI("hello", "heartbeat=%u; no external GPIO configured", count);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    ESP_LOGI("hello", "app_main returns; this is normal, not a crash");
}
