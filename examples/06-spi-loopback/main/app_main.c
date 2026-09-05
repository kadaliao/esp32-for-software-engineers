#include <stdint.h>
#include <string.h>
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_err.h"
#include "lab_safety.h"

void app_main(void)
{
    if (lab_compile_only()) return;
    const int pins[] = {CONFIG_LAB_SPI_MOSI_GPIO, CONFIG_LAB_SPI_MISO_GPIO,
                        CONFIG_LAB_SPI_SCLK_GPIO, CONFIG_LAB_SPI_CS_GPIO};
    for (unsigned i = 0; i < 4; ++i) {
        bool valid = i == 1 ? GPIO_IS_VALID_GPIO(pins[i]) : GPIO_IS_VALID_OUTPUT_GPIO(pins[i]);
        ESP_ERROR_CHECK(valid ? ESP_OK : ESP_ERR_INVALID_ARG);
        for (unsigned j = 0; j < i; ++j) {
            ESP_ERROR_CHECK(pins[i] != pins[j] ? ESP_OK : ESP_ERR_INVALID_ARG);
        }
    }
    const spi_bus_config_t bus_cfg = {
        .mosi_io_num = pins[0],
        .miso_io_num = pins[1],
        .sclk_io_num = pins[2],
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4,
    };
    /* 4 字节回环无需 DMA；后续大数据实验再学习 DMA 缓冲区约束。 */
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus_cfg, SPI_DMA_DISABLED));
    const spi_device_interface_config_t dev_cfg = {
        .clock_speed_hz = 1000000,
        .mode = 0,
        .spics_io_num = pins[3],
        .queue_size = 1,
    };
    spi_device_handle_t dev;
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev_cfg, &dev));
    spi_transaction_t t = {
        .flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA,
        .length = 32,
        .tx_data = {0x55, 0xAA, 0x00, 0xFF},
    };
    ESP_ERROR_CHECK(spi_device_transmit(dev, &t));
    ESP_LOGI("spi", "rx=%02X %02X %02X %02X", t.rx_data[0], t.rx_data[1], t.rx_data[2], t.rx_data[3]);
    bool matched = memcmp(t.tx_data, t.rx_data, sizeof(t.tx_data)) == 0;
    if (matched) {
        ESP_LOGI("spi", "LOOPBACK PASS (controller only; no sensor verified)");
    } else {
        ESP_LOGE("spi", "LOOPBACK FAIL; check MOSI-MISO jumper and configured pins");
    }
    ESP_ERROR_CHECK(spi_bus_remove_device(dev));
    ESP_ERROR_CHECK(spi_bus_free(SPI2_HOST));
}
