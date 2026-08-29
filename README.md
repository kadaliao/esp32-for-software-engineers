# 写给软件工程师的 ESP32 学习指南

一本面向硬件基础薄弱的软件工程师的中文 ESP32 电子书。从电压、电流和 GND 开始，逐步走到 ESP-IDF、FreeRTOS、GPIO、常见总线、调试、嘉立创实战派以及小智 AI 设备端的完整语音链路。

![电子书封面](assets/images/cover.png)

## 阅读

- [下载 EPUB](dist/esp32-for-software-engineers.epub)
- [从导读开始在线阅读](book/00-preface.md)
- [查看完整学习路线](book/01-roadmap.md)

EPUB 可使用 Apple Books、Calibre、KOReader、ReadEra 等阅读器打开，也可以通过 Calibre 转换为 Kindle 支持的格式。

## 内容

1. 入门导读与完整学习路线
2. 电压、电流、电阻、功率、GND、逻辑电平和上拉/下拉
3. 面包板、万用表、逻辑分析仪、示波器与焊接
4. MCU、CPU、Flash、RAM、PSRAM、GPIO、中断、PWM、ADC 与 DMA
5. UART、I2C、SPI、I2S 和 USB
6. ESP-IDF、CMake、Kconfig、sdkconfig 与 FreeRTOS
7. 六个渐进实验和系统化调试方法
8. 嘉立创实战派的显示、触摸、音频和摄像头
9. 小智设备端的配网、OTA、协议、Opus、AFE、AEC、VAD、WakeNet 与 MCP
10. 三个综合项目和后续进阶路线

全书约 24 万字符，EPUB 内含 30 个媒体文件，包含原创科技手绘风概念插图、危险提示、动手实验、验收标准和带答案自测。

## 构建

依赖 Pandoc 3.x：

```bash
brew install pandoc
make check
```

产物生成到：

```text
dist/esp32-for-software-engineers.epub
```

## 版本说明

- ESP-IDF 主线按 6.0 系列编写，并以 6.0.2 做过本地构建与实机验证。
- 板级案例对应 `78/xiaozhi-esp32` 的 `lichuang-dev`，参考提交 `0f6c435f6648f52717d2e7be7fbe70ae0a89687f`。
- 板型引脚和第三方组件会随上游演进。动手前应以当前源码、原理图和数据手册为准。
- `78/xiaozhi-esp32` 是开源设备端。小智官方云服务端实现并未随该仓库开源；书中提到的自建服务端属于社区实现。

## 插图

书中位图由 OpenAI 图像生成工具按统一的科技手绘风格生成，再进行本地排版、缩放和压缩。新增插图深入到电学、测量、内存、中断、总线、FreeRTOS、调试、启动和语音链路等具体小节。插图用于解释概念，不替代原理图、数据手册或厂家接线图；涉及真实引脚时，以原始工程资料为准。

## 安全与隐私

ESP32-S3 普通 GPIO 按 3.3 V 逻辑使用，不能直接接入 5 V 信号。测量、接线和焊接前请阅读书中的危险提示。

不要把 Wi-Fi 密码、云端令牌、完整串口日志或 Flash/NVS 备份提交到公开仓库。本仓库的 `.gitignore` 会排除常见固件和备份格式，但它不能替代提交前检查。

## 许可

正文、构建脚本和原创插图采用 [CC BY-SA 4.0](LICENSE) 许可。ESP32、ESP-IDF、小智及相关硬件/组件名称和商标属于各自权利人。
