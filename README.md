# 写给软件工程师的 ESP32 学习指南

给会写程序、但不熟悉电路和硬件工具的读者。以 ESP32-S3、嘉立创实战派和小智 AI 为主线，从电压、电流、GND 和万用表，走到 ESP-IDF、FreeRTOS、接口总线、音频链路与社区自建后端。

![电子书封面](assets/images/cover.png)

## 先开始阅读

- [下载 v1.1.0 EPUB](https://github.com/kadaliao/esp32-for-software-engineers/releases/download/v1.1.0/esp32-for-software-engineers.epub)
- [下载离线 HTML 图文版](https://github.com/kadaliao/esp32-for-software-engineers/releases/download/v1.1.0/esp32-for-software-engineers.html)：图片已嵌入单个文件，下载后用浏览器打开，不需要联网加载图片。
- [从导读在线阅读](book/00-preface.md) · [学习路线与自测答案](book/01-roadmap.md) · [7 个独立实验工程](examples/README.md)
- [版本变化](CHANGELOG.md) · [本版审校与验证范围](docs/release-v1.1.0.md) · [所有发布文件与 SHA-256](https://github.com/kadaliao/esp32-for-software-engineers/releases/tag/v1.1.0)

只有开发板和 USB 线，也能先读基础概念、观察现有小智系统、构建零接线工程。需要外接元件时再逐步购置万用表、面包板、LED、电阻与按键。首次烧录前先完成第 7 章的备份和恢复准备。

## 阅读目录

| 阶段 | 内容 |
| --- | --- |
| 起步 | [导读](book/00-preface.md)、[学习路线](book/01-roadmap.md)：按装备选路径，安排第一周，做带参考答案的自测 |
| 硬件最小知识 | [电学](book/02-electricity.md)、[工具](book/03-tools.md)：逻辑电平、上拉、面包板、万用表、逻辑分析仪与示波器 |
| 理解芯片 | [MCU](book/04-mcu.md)、[接口总线](book/05-interfaces.md)：Flash/RAM/PSRAM、GPIO、中断、PWM、ADC、DMA、UART/I2C/SPI/I2S/USB |
| 开始动手 | [ESP-IDF](book/06-esp-idf.md)、[六个渐进实验](book/07-first-labs.md)、[系统化调试](book/08-debugging.md) |
| 读懂整机 | [嘉立创实战派](book/09-lichuang.md)、[小智设备端](book/10-xiaozhi.md)：板级事实、启动、语音处理、协议、状态机与 MCP |
| 独立完成项目 | [三个综合项目](book/11-projects.md)、[进阶方向](book/12-next-steps.md)：设备健康检查台、本地环境播报器 MCP 工具、可切换的本地小智实验后端 |
| 随用随查 | [权威资料索引](book/13-references.md)、[术语表](book/14-glossary.md) |

正文由 15 个 Markdown 文件组成。v1.1.0 含 **33 幅正文插图与 1 张封面**；真实接线以原理图、数据手册和紧邻图示的说明为准。

## 本版重点改进

- 补齐学习路径、自测参考答案与整片 Flash 备份、双读比较、哈希校验和恢复边界。
- 新增 7 个可独立构建的 ESP32-S3 工程：日志、GPIO、按键、PWM、ADC、I2C、SPI。外设引脚默认不配置，自动构建使用不会初始化外设的仅编译模式。
- 修正按键消抖、ADC 校准/饱和、I2C 超时、SPI 验收、内存诊断等影响动手结果的内容。
- 用固定提交核对板级与小智源码，明确代码证据、原理图事实和实机测量的区别；补足 Apple Silicon 自建社区后端的架构提示。
- 新增 GPIO 选择、消抖、ADC、后端验收 4 幅图，重绘面包板、万用表、I²C 开漏与接口对比 4 幅图；保留原有图文密度。
- 新增离线 HTML、正文图片哈希/引用检查、官方 EPUBCheck 严格验证与出版 CI。

## 构建电子书

需要 Python 3 和 Pandoc 3.x。本版与 CI 固定使用 **Pandoc 3.7.0.2**；其他版本可能产生不同排版和文件哈希。

```bash
# Homebrew 安装其当前版本，不保证与本版固定版本一致
brew install pandoc python
make all         # EPUB + 图片内嵌 HTML
make check       # 构建 EPUB 并检查图片、资源、章节引用和内部链接
make test-check  # 检查器正例/负例测试，需要 Pandoc
```

产物是 `dist/esp32-for-software-engineers.epub` 与 `dist/esp32-for-software-engineers.html`。EPUB 保留在仓库；较大的内嵌 HTML 随 Release 提供，不重复纳入 Git。构建失败不会覆盖已存在的对应格式文件。日期默认取自 `metadata.yaml`；同版复现时请使用相同 Pandoc 版本和 `SOURCE_DATE_EPOCH`。

正式发布还需 Java 运行时（本版使用 **Java 17**）及 [官方 W3C EPUBCheck 5.3.0](https://github.com/w3c/epubcheck/releases/tag/v5.3.0)。下载并解压完整压缩包，保留 JAR 旁的 `lib/`，再运行：

```bash
export EPUBCHECK_JAR="/path/to/epubcheck-5.3.0/epubcheck.jar"
# java 已在 PATH 上时无需设置；否则填入 Java 可执行文件路径
export EPUBCHECK_JAVA="/path/to/java"
make check-strict
```

严格检查缺少工具时会失败，不会跳过；EPUBCheck 的 warning 也作为发布失败处理。`.github/workflows/books.yml` 自动进行检查器测试、严格 EPUB 校验、HTML 构建和两次产物逐字节比较。

## 构建实验代码

安装并加载 ESP-IDF **6.0.2** 后：

```bash
make check-examples
```

脚本只在电脑上编译 7 个工程，并运行按键消抖的本机 C 测试；不访问串口、不烧录、不自动修改板卡。测试配置中的 GPIO 是占位值，**不是实战派推荐引脚**。实机实验请按 [examples/README.md](examples/README.md) 重新核对、配置和接线。示例编译属于本版的本地验证，当前出版 CI 不安装 ESP-IDF。

## 版本和阅读器边界

- 本版 7 个实验工程已用本地 ESP-IDF 6.0.2 工具链编译；完整环境标识、测试项目和未验证内容见[验证记录](docs/release-v1.1.0.md)。本轮没有烧录或硬件实测。
- 板级与设备端基线为 `78/xiaozhi-esp32` 提交 `0f6c435f6648f52717d2e7be7fbe70ae0a89687f`；社区服务端参考提交见第 13 章。上游变化后要重新核对，不宜直接用最新版行为解释本书的固定版代码。
- `78/xiaozhi-esp32` 是官方开源设备端；本书的自建后端是**社区兼容实现**，不能混称官方开源服务端。
- EPUB 格式校验通过不等于所有阅读器都能正确显示。此前曾遇到 Apple Books 图片需点击才显示，且另一部书也有同类现象；本版不声称已经修复其根因，也未重新完成 Apple Books 实测。遇到此问题可用离线 HTML 阅读。
- Kindle 未实测，未发布 AZW3/MOBI。若要转换，请使用自己版本的 Calibre 或 Kindle 导入流程，并抽查插图、代码块、目录及中文排版；不要把成功转换当成显示正常。

## 插图与安全

插图使用 OpenAI Image Generation 制作科技手绘风概念图，再逐图核对可见文字和概念关系；[本次插图修订记录](assets/ILLUSTRATIONS.md)说明用途与边界。它们不是实物照片、厂家接线图或精密测量波形。

ESP32-S3 普通 GPIO 使用 3.3 V 逻辑，不能直接接 5 V 信号。接线先断电；电压档并联、电流档串联；电流档不得跨接电源。开始前务必阅读危险提示。

不要提交 Wi-Fi 密码、云端令牌、完整设备日志或 Flash/NVS 备份。`.gitignore` 只能减少误提交，不能替代公开发布前检查。

## 许可

正文、教学代码、构建脚本和原创插图沿用 [CC BY-SA 4.0](LICENSE) 许可。第三方项目、组件及其商标属于各自权利人；本仓库不重新分发整份 ESP-IDF、小智固件或社区后端。
