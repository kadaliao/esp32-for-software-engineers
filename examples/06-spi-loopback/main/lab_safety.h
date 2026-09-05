#pragma once

#include <stdbool.h>
#include "sdkconfig.h"
#include "esp_log.h"

#if !CONFIG_IDF_TARGET_ESP32S3
#error "This lab targets ESP32-S3 only"
#endif
#if !CONFIG_LAB_WIRING_CONFIRMED && !CONFIG_LAB_COMPILE_ONLY
#error "Review the board schematic and enable LAB_WIRING_CONFIRMED in menuconfig"
#endif
#if CONFIG_LAB_SPI_MOSI_GPIO < 0
#error "Configure LAB_SPI_MOSI_GPIO in menuconfig; no default wiring is provided"
#endif
#if CONFIG_LAB_SPI_MISO_GPIO < 0
#error "Configure LAB_SPI_MISO_GPIO in menuconfig; no default wiring is provided"
#endif
#if CONFIG_LAB_SPI_SCLK_GPIO < 0
#error "Configure LAB_SPI_SCLK_GPIO in menuconfig; no default wiring is provided"
#endif
#if CONFIG_LAB_SPI_CS_GPIO < 0
#error "Configure LAB_SPI_CS_GPIO in menuconfig; no default wiring is provided"
#endif

/* 编译用占位引脚不得进入任何外设初始化，即使误刷该镜像也只输出警告。 */
static inline bool lab_compile_only(void)
{
#if CONFIG_LAB_COMPILE_ONLY
    ESP_LOGW("lab", "COMPILE ONLY: placeholder pins; hardware lab will not run");
    /* volatile 保留硬件分支的编译和链接检查，不能被常量折叠整段删掉。 */
    volatile bool compile_only = true;
    return compile_only;
#else
    return false;
#endif
}
