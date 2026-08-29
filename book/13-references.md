# 资料索引：知道去哪里查，比背住所有参数更重要

嵌入式知识有两类：低频变化的基础概念，以及随芯片、开发板、SDK 和组件版本变化的具体事实。前者可以通过本书建立心智模型；后者必须回到权威资料核对。下面列出本书写作和审校时使用的主要入口。

## Espressif 官方资料

- [ESP-IDF Programming Guide 6.0](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/)：ESP32-S3 的 ESP-IDF 6.0 编程指南。
- [ESP32-S3 Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf)：电气特性、引脚、存储和外设能力的首要依据。
- [ESP32-S3 Technical Reference Manual](https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf)：寄存器、控制器和底层实现细节。
- [ESP-IDF Get Started](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/get-started/)：安装、创建工程、构建、烧录和监视。
- [GPIO & RTC GPIO](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/peripherals/gpio.html)：GPIO 输入输出、上下拉和中断 API。
- [I2C](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/peripherals/i2c.html)：控制器、上拉、设备与总线 API。
- [SPI Master](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/peripherals/spi_master.html)：SPI 事务、DMA 与总线限制。
- [I2S](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/peripherals/i2s.html)：音频时钟、通道和 DMA。
- [ADC](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/peripherals/adc_oneshot.html)：一次采样、衰减与校准。
- [FreeRTOS](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/system/freertos.html)：ESP-IDF 中的任务、调度和 SMP 差异。
- [分区表](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-guides/partition-tables.html) 与 [OTA](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/system/ota.html)：Flash 布局、双槽升级和回滚。
- [Fatal Errors](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-guides/fatal-errors.html) 与 [JTAG Debugging](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-guides/jtag-debugging/)：崩溃解码和硬件调试。

## 小智设备端与实战派

- [`78/xiaozhi-esp32`](https://github.com/78/xiaozhi-esp32)：本书小智设备端主线源码。
- [自定义开发板指南](https://github.com/78/xiaozhi-esp32/blob/main/docs/custom-board_zh.md)：板型目录、配置、初始化和 MCP 扩展。
- [WebSocket 协议](https://github.com/78/xiaozhi-esp32/blob/main/docs/websocket_zh.md)：控制消息与 Opus 二进制帧。
- [MQTT + UDP 协议](https://github.com/78/xiaozhi-esp32/blob/main/docs/mqtt-udp_zh.md)：控制面与实时音频路径。
- [MCP 交互流程](https://github.com/78/xiaozhi-esp32/blob/main/docs/mcp-protocol_zh.md) 与 [设备控制用法](https://github.com/78/xiaozhi-esp32/blob/main/docs/mcp-usage_zh.md)：工具发现、调用与 JSON-RPC 负载。
- [嘉立创实战派开源硬件页面](https://oshwhub.com/li-chuang-kai-fa-ban/li-chuang-shi-zhan-pai-esp32-s3-kai-fa-ban)：原理图、PCB 和厂家资料入口。

## 怎样阅读这些资料

先确认你正在使用的芯片、开发板修订版、ESP-IDF 版本和源码提交。然后按“开发板原理图 → 芯片数据手册 → ESP-IDF API → 驱动源码 → 实测波形”的顺序逐层核对。

遇到冲突时，优先级通常是：当前硬件修订版的原理图和勘误、芯片数据手册与勘误、当前 SDK 文档与源码、组件文档，最后才是论坛帖子和视频。社区经验适合发现线索，不适合作为电气极限或引脚事实的唯一依据。
