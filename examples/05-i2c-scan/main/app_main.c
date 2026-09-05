#include <stdint.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_err.h"
#include "lab_safety.h"

void app_main(void)
{
    if (lab_compile_only()) return;
    const int sda = CONFIG_LAB_I2C_SDA_GPIO;
    const int scl = CONFIG_LAB_I2C_SCL_GPIO;
    ESP_ERROR_CHECK(GPIO_IS_VALID_OUTPUT_GPIO(sda) && GPIO_IS_VALID_OUTPUT_GPIO(scl)
                    && sda != scl ? ESP_OK : ESP_ERR_INVALID_ARG);
    const i2c_master_bus_config_t cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = sda,
        .scl_io_num = scl,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = false,
    };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&cfg, &bus));
    unsigned found = 0;
    bool complete = true;
    for (uint8_t address = 0x08; address <= 0x77; ++address) {
        esp_err_t err = i2c_master_probe(bus, address, 50);
        if (err == ESP_OK) {
            ++found;
            ESP_LOGI("i2c", "ACK at 7-bit address 0x%02X", address);
        } else if (err == ESP_ERR_NOT_FOUND) {
            continue;
        } else {
            complete = false;
            ESP_LOGE("i2c", "scan stopped at 0x%02X: %s; check power, pull-ups and wiring",
                     address, esp_err_to_name(err));
            break;
        }
    }
    ESP_LOGI("i2c", "scan_complete=%s found=%u; ACK does not identify a sensor",
             complete ? "yes" : "no", found);
    ESP_ERROR_CHECK(i2c_del_master_bus(bus));
}
