# 资料索引：知道去哪里查，比背住所有参数更重要

嵌入式知识有两类：低频变化的基础概念，以及随芯片、开发板、SDK 和组件版本变化的具体事实。前者可以通过本书建立心智模型；后者必须回到权威资料核对。下面列出本书写作和审校时使用的主要入口。

本版审校日期为 **2026-09-05**。小智设备端行为以提交 `0f6c435f6648f52717d2e7be7fbe70ae0a89687f` 为基线；社区服务端部署建议参考提交 `8a3c2c51a0e00ccc678fa76b42ed887014b7229b`。下文固定提交链接用于复查本书结论，仓库首页用于观察后续变化，两者用途不同。本书不把源码检查等同于真板实测，也不把“官方资料入口”当作对读者手中硬件修订版的确认。

## Espressif 官方资料

- [ESP-IDF Programming Guide 6.0](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/)：ESP32-S3 的 ESP-IDF 6.0 编程指南。
- [ESP32-S3 Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf)：电气特性、引脚、存储和外设能力的首要依据。
- [ESP32-S3 Technical Reference Manual](https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf)：寄存器、控制器和底层实现细节。
- [ESP-IDF Get Started](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/get-started/)：安装、创建工程、构建、烧录和监视。
- [GPIO & RTC GPIO](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/peripherals/gpio.html)：GPIO 输入输出、上下拉和中断 API。
- [Support for External RAM](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-guides/external-ram.html)：PSRAM 可访问时机、DMA 支持与描述符等限制。
- [esptool 基础命令](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/basic-commands.html)与[高级命令](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/advanced-commands.html)：第 7 章的整片读取、写回和 `verify-flash`；本书示例按 5.x 命令拼写，使用前核对本机 `--help`。
- [I2C](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/peripherals/i2c.html)：控制器、上拉、设备与总线 API。
- [SPI Master](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/peripherals/spi_master.html)：SPI 事务、DMA 与总线限制。
- [I2S](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/peripherals/i2s.html)：音频时钟、通道和 DMA。
- [ADC](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/peripherals/adc_oneshot.html)：一次采样、衰减与校准。
- [FreeRTOS](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/system/freertos.html)：ESP-IDF 中的任务、调度和 SMP 差异。
- [分区表](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-guides/partition-tables.html) 与 [OTA](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/system/ota.html)：Flash 布局、双槽升级和回滚。
- [Fatal Errors](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-guides/fatal-errors.html) 与 [JTAG Debugging](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-guides/jtag-debugging/)：崩溃解码和硬件调试。

## 小智设备端与实战派

- [`78/xiaozhi-esp32`](https://github.com/78/xiaozhi-esp32)：设备端源码首页；官方云的服务端实现并不包含在此仓库中。
- [固定版 README](https://github.com/78/xiaozhi-esp32/blob/0f6c435f6648f52717d2e7be7fbe70ae0a89687f/README_zh.md)与[自定义开发板指南](https://github.com/78/xiaozhi-esp32/blob/0f6c435f6648f52717d2e7be7fbe70ae0a89687f/docs/custom-board_zh.md)：项目边界、板型目录、配置和初始化。
- [实战派 config.h](https://github.com/78/xiaozhi-esp32/blob/0f6c435f6648f52717d2e7be7fbe70ae0a89687f/main/boards/lichuang-dev/config.h)与[板级初始化](https://github.com/78/xiaozhi-esp32/blob/0f6c435f6648f52717d2e7be7fbe70ae0a89687f/main/boards/lichuang-dev/lichuang_dev_board.cc)：第 9 章引脚数字、扩展器动作、显示和相机配置的直接依据。源码能证明输出位怎么写，网络名称和电路功能仍需原理图。
- [WebSocket 协议说明](https://github.com/78/xiaozhi-esp32/blob/0f6c435f6648f52717d2e7be7fbe70ae0a89687f/docs/websocket_zh.md)与[实现](https://github.com/78/xiaozhi-esp32/blob/0f6c435f6648f52717d2e7be7fbe70ae0a89687f/main/protocols/websocket_protocol.cc)：控制消息、Opus、版本 1/2/3 封装。说明文档包含简化流程；本书对参数读取与状态时序的判断以实现为准。
- [MQTT + UDP 协议](https://github.com/78/xiaozhi-esp32/blob/0f6c435f6648f52717d2e7be7fbe70ae0a89687f/docs/mqtt-udp_zh.md)：控制面与实时音频路径。
- [MCP 交互流程](https://github.com/78/xiaozhi-esp32/blob/0f6c435f6648f52717d2e7be7fbe70ae0a89687f/docs/mcp-protocol_zh.md)、[调度实现](https://github.com/78/xiaozhi-esp32/blob/0f6c435f6648f52717d2e7be7fbe70ae0a89687f/main/mcp_server.cc)与[返回值包装](https://github.com/78/xiaozhi-esp32/blob/0f6c435f6648f52717d2e7be7fbe70ae0a89687f/main/mcp_server.h)：工具发现、主循环回调，以及业务错误与 JSON-RPC 错误的区别。
- [音频 codec](https://github.com/78/xiaozhi-esp32/blob/0f6c435f6648f52717d2e7be7fbe70ae0a89687f/main/audio/codecs/box_audio_codec.cc)、[音频服务](https://github.com/78/xiaozhi-esp32/blob/0f6c435f6648f52717d2e7be7fbe70ae0a89687f/main/audio/audio_service.cc)与 [AFE 引擎](https://github.com/78/xiaozhi-esp32/blob/0f6c435f6648f52717d2e7be7fbe70ae0a89687f/main/audio/engines/afe_audio_engine.cc)：两通道 `MR`、重采样顺序、NS/AGC 配置和 AEC 运行条件。
- [嘉立创实战派开源硬件页面](https://oshwhub.com/li-chuang-kai-fa-ban/li-chuang-shi-zhan-pai-esp32-s3-kai-fa-ban)：原理图、PCB 和厂家资料入口。

## 音频与器件原始资料

- [ESP-SR AFE](https://docs.espressif.com/projects/esp-sr/en/latest/esp32s3/audio_front_end/README.html)：音频前端与输入通道排列，`M` 为麦克风，`R` 为播放参考；查组件 API 时还需匹配固件锁定的 ESP-SR 版本。
- [WakeNet](https://docs.espressif.com/projects/esp-sr/en/latest/esp32s3/wake_word_engine/README.html)与 [MultiNet](https://docs.espressif.com/projects/esp-sr/en/latest/esp32s3/speech_command_recognition/README.html)：分别理解唤醒词和有限命令词识别，避免把它们当成云端通用 ASR。
- [Opus RFC 6716](https://www.rfc-editor.org/rfc/rfc6716)：Opus 编码规范；[Ogg Opus RFC 7845](https://www.rfc-editor.org/rfc/rfc7845)解释文件容器。网络中的一个 Opus packet 不等于一份 Ogg 文件。
- [TI PCA9557 数据手册](https://www.ti.com/lit/ds/symlink/pca9557.pdf)：I2C 地址、输入/输出寄存器、方向位与电气约束。

## 社区后端实验资料

- [`xinnan-tech/xiaozhi-esp32-server`](https://github.com/xinnan-tech/xiaozhi-esp32-server)：社区服务端，与官方设备端和官方云分别标识。
- [固定版最简部署](https://github.com/xinnan-tech/xiaozhi-esp32-server/blob/8a3c2c51a0e00ccc678fa76b42ed887014b7229b/docs/Deployment.md)与 [ARM64 镜像构建](https://github.com/xinnan-tech/xiaozhi-esp32-server/blob/8a3c2c51a0e00ccc678fa76b42ed887014b7229b/docs/docker-build.md)：第 11 章阶段零的依据；部署命令、镜像架构与所需模型文件必须配套读取。
- [默认配置](https://github.com/xinnan-tech/xiaozhi-esp32-server/blob/8a3c2c51a0e00ccc678fa76b42ed887014b7229b/main/xiaozhi-server/config.yaml)：监听地址、公布给设备的 WebSocket URL、8000/8003 默认端口和个人覆盖配置的区别。配置节内的供应商、额度和模型列表随时可能变化，不作为长期价格或可用性承诺。
- [设备 OTA 实现](https://github.com/78/xiaozhi-esp32/blob/0f6c435f6648f52717d2e7be7fbe70ae0a89687f/main/ota.cc)与 [Application](https://github.com/78/xiaozhi-esp32/blob/0f6c435f6648f52717d2e7be7fbe70ae0a89687f/main/application.cc)：NVS `wifi/ota_url` 优先级、控制面响应落盘，以及 MQTT 优先于 WebSocket 的协议选择行为。

## 怎样阅读这些资料

先确认你正在使用的芯片、开发板修订版、ESP-IDF 版本和源码提交。然后按“开发板原理图 → 芯片数据手册 → ESP-IDF API → 驱动源码 → 实测波形”的顺序逐层核对。

遇到冲突时，优先级通常是：当前硬件修订版的原理图和勘误、芯片数据手册与勘误、当前 SDK 文档与源码、组件文档，最后才是论坛帖子和视频。社区经验适合发现线索，不适合作为电气极限或引脚事实的唯一依据。
