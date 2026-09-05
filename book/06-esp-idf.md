# 第 6 章 ESP-IDF：把嵌入式工程看成一个小型软件系统

这一章使用 ESP-IDF 6.0.2，目标芯片是 ESP32-S3。手头的立创实战派开发板有 16 MB Flash、8 MB PSRAM，并带原生 USB-Serial/JTAG。后文的思想也适用于其他 ESP32 开发板，但芯片能力、引脚和分区表必须以具体板卡资料为准。

## 6.1 先建立正确的心智模型

对软件工程师而言，ESP-IDF 可以理解为四层东西的组合：

1. **交叉编译工具链**：在 Mac 或 PC 上运行编译器，生成给 ESP32-S3 执行的机器码。它类似“在 x86 CI 机器上构建 ARM 容器镜像”，只是目标不是服务器，而是微控制器。
2. **硬件抽象与驱动库**：GPIO、I2C、SPI、Wi-Fi 等 API。它们把芯片寄存器包装成更稳定的接口。
3. **FreeRTOS 运行时**：提供任务、队列、互斥锁、事件组、软件定时器等并发原语。它不像 Linux 那样有进程隔离和虚拟内存，更接近一个与应用静态链接的小型内核。
4. **构建、配置与调试工具**：CMake、Kconfig、`idf.py`、串口监视器、OpenOCD 和 GDB。

一次典型启动可以画成：

```text
上电/复位
  -> 芯片 ROM 启动代码
  -> 二级 bootloader
  -> 读取分区表
  -> 加载 app 分区中的固件
  -> 初始化 ESP-IDF 运行时
  -> 创建 main 任务
  -> 调用 app_main()
  -> 你的任务与系统任务共同运行
```

这里有三个容易误解的地方：

- `app_main()` 不是传统 C 程序的 `main()`，它运行在 ESP-IDF 已创建的 FreeRTOS 任务里。它可以返回，但你创建的其他任务仍会运行。
- 烧录的不是“一个文件覆盖整块 Flash”。通常至少有 bootloader、分区表和应用三个区域，还可能有 NVS、OTA、文件系统和 core dump 分区。
- ESP32-S3 的两个 CPU 核共享内存和外设。多任务不等于多进程，错误指针可以破坏其他任务的数据。

## 6.2 Flash、RAM 与 PSRAM

把存储分清，很多错误会立刻变得容易理解。

| 资源 | 类比 | 断电后保留 | 典型用途 |
| --- | --- | --- | --- |
| Flash | SSD | 是 | bootloader、固件、分区表、NVS、资源文件 |
| 片内 SRAM | 高速内存 | 否 | 栈、堆、实时数据、DMA 缓冲区 |
| PSRAM | 较慢的扩展内存 | 否 | 图像帧、大缓冲区、模型数据 |
| eFuse | 一次性或受限改写的硬件配置 | 是 | 安全启动、Flash 加密、芯片配置 |

16 MB Flash 表示可持久化容量，不表示程序可以获得 16 MB 堆。8 MB PSRAM 也不是所有 API 都能无条件使用：DMA、缓存关闭期间可访问性、对齐和性能都会影响放置位置。需要能力约束时使用 `heap_caps_malloc()`，例如要求内部 RAM 或 DMA 能访问的内存；普通业务对象再考虑 `malloc()`。

开发阶段不要随意烧写 eFuse。普通 Flash 可以备份和重刷，某些 eFuse 位一旦烧断就不能恢复。

## 6.3 一个最小 ESP-IDF 项目

仓库的 `examples/00-hello/` 是这一节的完整可构建工程，包含下面的 CMake 和源码。它不配置任何外接 GPIO，只输出版本信息和五次心跳；初学时先完成这个零接线实验，再进入第 7 章。以下代码块用于解释各文件职责，复制工程时以仓库完整文件为准。

```text
hello-idf/
├── CMakeLists.txt
├── sdkconfig.defaults       # 建议提交：团队希望采用的配置默认值
├── partitions.csv           # 可选：自定义 Flash 分区
└── main/
    ├── CMakeLists.txt
    ├── Kconfig.projbuild    # 可选：项目自己的配置菜单
    └── app_main.c
```

项目根目录的 `CMakeLists.txt` 通常只有：

```cmake
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(hello_idf)
```

`main/CMakeLists.txt` 把源码注册成组件：

```cmake
idf_component_register(
    SRCS "app_main.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES esp_system
)
```

`app_main.c`：

```c
#include "esp_log.h"

static const char *TAG = "hello";

void app_main(void)
{
    ESP_LOGI(TAG, "Hello from ESP32-S3");
}
```

ESP-IDF 的 **component** 很像一个带显式依赖的内部库。一个规范组件通常有自己的源码、公开头文件、`CMakeLists.txt` 和可选的 Kconfig。业务增大后，不要把所有文件继续塞进 `main/`：例如可以拆成 `sensor_service`、`audio_pipeline`、`network_client`。组件边界能够缩短增量构建时间，也能把公开接口和内部实现分开。

`REQUIRES` 表示公共依赖，依赖组件也会暴露给当前组件的使用者；`PRIV_REQUIRES` 表示仅实现内部需要。这与现代 CMake 的 `PUBLIC`/`PRIVATE` 传播语义相似。

## 6.4 CMake、Kconfig 与 sdkconfig 各管什么

这三个名字经常一起出现，但职责不同：

- **CMake** 决定“编译哪些源码、依赖哪些组件、如何生成目标”。
- **Kconfig** 定义“用户可以配置哪些选项、选项类型、默认值与依赖关系”。
- **sdkconfig** 保存最终解析出的配置，默认位于项目根目录；通过 CMake 的 `SDKCONFIG` 参数可以放到独立位置。构建目录中的 `config/sdkconfig.h` 是供 C/C++ 使用的派生文件。

例如给实验增加一组引脚选项。这里特意用 `-1` 表示“尚未选择”，不提供任何看似方便但可能占用板载外设的默认 GPIO：

```kconfig
menu "Learning labs"

config LAB_LED_GPIO
    int "External LED GPIO (-1 means unconfigured)"
    range -1 48
    default -1
    help
        GPIO connected to an external LED through a current-limiting resistor.
        Select it only after checking the exact board schematic.

config LAB_BUTTON_GPIO
    int "External button GPIO (-1 means unconfigured)"
    range -1 48
    default -1

config LAB_ADC_CHANNEL
    int "ADC1 channel (-1 means unconfigured)"
    range -1 9
    default -1

config LAB_I2C_SDA_GPIO
    int "External I2C SDA GPIO (-1 means unconfigured)"
    range -1 48
    default -1

config LAB_I2C_SCL_GPIO
    int "External I2C SCL GPIO (-1 means unconfigured)"
    range -1 48
    default -1

config LAB_SPI_MOSI_GPIO
    int "SPI MOSI GPIO (-1 means unconfigured)"
    range -1 48
    default -1

config LAB_SPI_MISO_GPIO
    int "SPI MISO GPIO (-1 means unconfigured)"
    range -1 48
    default -1

config LAB_SPI_SCLK_GPIO
    int "SPI SCLK GPIO (-1 means unconfigured)"
    range -1 48
    default -1

config LAB_SPI_CS_GPIO
    int "SPI CS GPIO (-1 means unconfigured)"
    range -1 48
    default -1

endmenu
```

`range -1 48` 只限制数字的语法范围，**不是安全引脚白名单**。ESP32-S3 的部分编号不存在，实战派又占用了大量真实 GPIO。每个实验都必须同时做两层检查：用 `GPIO_IS_VALID_OUTPUT_GPIO()` 等宏拒绝无效能力，再用当前修订版原理图排除板载 LCD、摄像头、音频、Flash、PSRAM、USB 和启动绑带信号。

代码中通过生成的 `sdkconfig.h` 使用，并让未配置状态在编译期失败：

```c
#include "sdkconfig.h"
#if CONFIG_LAB_LED_GPIO < 0
#error "Select a schematic-verified external LED GPIO in menuconfig"
#endif
gpio_set_level(CONFIG_LAB_LED_GPIO, 1);
```

配置文件还有一个容易踩的坑：`sdkconfig.defaults` 只为尚未确定的选项提供默认值，不会自动覆盖现有 `sdkconfig`。改了 defaults 后若效果没变，先看最终配置，不要反复烧录同一份旧参数。本仓库批量编译脚本给每个工程使用独立配置，避免实验之间串用选项。

推荐的版本控制策略是：

- 提交 `sdkconfig.defaults`，它表达项目意图。
- 只有项目确实要求锁定完整配置时才提交 `sdkconfig`；否则不同 ESP-IDF 小版本可能产生大量无意义差异。
- 不提交 `build/`。
- 修改目标芯片后先清理构建缓存。

常用配置流程：

```bash
idf.py set-target esp32s3
idf.py menuconfig
idf.py build
```

`menuconfig` 保存后会更新 `sdkconfig`。若想查看某个 `CONFIG_...` 从哪里来，可以在菜单里按 `/` 搜索符号；它会显示定义位置、依赖与当前值。不要手改由构建系统生成的 `sdkconfig.h`，下一次构建会覆盖它。

## 6.5 idf.py 实际做了什么

`idf.py` 是多个底层工具的统一入口：

![源码经过配置、编译、链接和分区生成镜像，再烧录到 Flash 并由串口监视](../assets/images/06-build-flash-monitor.png)

```bash
idf.py set-target esp32s3        # 选择芯片，通常会重建配置
idf.py menuconfig                # 打开配置界面
idf.py build                     # 配置 CMake、编译并生成镜像
idf.py size                      # 查看静态内存与镜像占用摘要
idf.py size-components           # 按组件查看占用
idf.py -p <PORT> flash           # 把镜像写入对应 Flash 地址
idf.py -p <PORT> monitor         # 查看日志并解析崩溃地址
idf.py -p <PORT> flash monitor   # 串联烧录与监视
idf.py fullclean                 # 删除当前构建缓存，慎用但不影响源码
```

构建输出中最值得看的是：是否成功、应用镜像大小、目标分区容量和剩余空间。`build/` 里常见的 `.elf` 包含符号和调试信息，适合 GDB 与地址解析；`.bin` 是烧录镜像。排障时不要只留下 `.bin`，没有匹配版本的 ELF，调用栈地址很难还原为源代码行。

端口名不属于项目常量。macOS 可能显示为 `/dev/cu.usbmodem...`，Linux 常见 `/dev/ttyACM...`，Windows 使用 `COM...`，重新插拔后还可能变化。公开脚本应允许通过参数或环境变量传入，而不是写死某台电脑的设备名。

原生 USB-Serial/JTAG 把两种能力放在芯片 USB 外设中：一条逻辑通道可作为串口控制台，另一条可被 OpenOCD/JTAG 使用。它省去外置 USB 转串口芯片，但应用错误配置 USB 引脚、进入深睡眠或关闭相关外设时，连接行为可能改变。无法自动进入下载模式时，按住 BOOT，再短按 RESET，随后松开 BOOT，可让芯片进入 ROM 下载模式。

## 6.6 FreeRTOS：不是“在单片机里跑几个线程”那么简单

![FreeRTOS 任务通过队列、事件组、定时器和互斥锁协作，中断只负责快速递交通知](../assets/images/06-freertos-cooperation.png)

这张图不要理解成所有任务同时占用 CPU。它表达的是职责分离与通信：调度器根据就绪状态和优先级安排运行，阻塞中的任务不消耗忙等时间。

### 任务

任务由函数、栈、优先级和任务控制块组成：

```c
static void heartbeat_task(void *arg)
{
    while (true) {
        ESP_LOGI("heartbeat", "alive");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void app_main(void)
{
    BaseType_t result = xTaskCreate(heartbeat_task, "heartbeat", 3072, NULL, 5, NULL);
    configASSERT(result == pdPASS);
}
```

`vTaskDelay()` 是让当前任务阻塞，把 CPU 交给其他任务；忙等循环则会白白消耗 CPU，并可能触发看门狗。栈大小在 ESP-IDF FreeRTOS API 中按**字节**理解，不要机械套用其他 FreeRTOS 移植版按 word 计数的经验。优先级越大越先运行，但“所有任务都设高优先级”只会制造饥饿。

这段任务片段还需包含 `stdbool.h`、`esp_log.h`、`freertos/FreeRTOS.h` 和 `freertos/task.h`。创建任务会消耗栈和控制块内存，所以必须检查返回值；否则内存不足时程序可能继续运行，却一直等不到该任务发出的事件。

适合任务的场景是持续拥有一个状态机或需要阻塞等待，例如网络连接、音频处理。一次很短的状态更新通常无需单独建任务。

### 队列

队列是任务和中断之间最重要的消息边界之一。它复制固定大小的数据项，因此不要把栈上临时缓冲区的指针随意丢进队列：

```c
typedef struct {
    uint32_t gpio_num;
    int level;
    int64_t timestamp_us;
} button_event_t;

static QueueHandle_t button_queue;

void app_main(void)
{
    button_queue = xQueueCreate(8, sizeof(button_event_t));
    configASSERT(button_queue != NULL);
}
```

从 ISR 发送时使用带 `FromISR` 后缀的 API，并通过返回参数决定是否请求任务切换。ISR 中不能做日志格式化、动态分配、I2C 事务等耗时工作；正确模式是“ISR 只采样和投递，任务负责处理”。

### 事件组

事件组是一组 bit，适合表达多个布尔条件：

```text
BIT0 = Wi-Fi 已连接
BIT1 = 时间已同步
BIT2 = 服务端已认证
```

任务可以等待任意 bit 或全部 bit。它适合广播“状态已经成立”，但不携带数据，也不会记录同一事件发生了几次。需要保留每次传感器采样时用队列；只关心“系统是否已经就绪”时用事件组。

### 软件定时器

FreeRTOS 软件定时器的回调由 timer service task 执行，不是硬件中断。回调必须短小、不能长时间阻塞，否则其他软件定时器也会延迟。适合 LED 状态更新、超时标记和周期性轻任务；严格微秒级波形应使用硬件定时器、GPTimer、RMT 或外设自身能力。

### 互斥锁与临界区

互斥锁保护任务上下文中的共享资源，并带有优先级继承；临界区用于极短的、不可被并发打断的代码。不要在持锁期间进行网络请求或等待队列。中断与任务共享数据时，仅加 `volatile` 不会自动获得原子性、内存顺序或一致性；应使用适合 ESP-IDF 的原子操作、临界区或消息传递。

## 6.7 从 `lichuang-dev` 看真实板级工程

小智固件的 `lichuang-dev` 板级实现展示了一个复杂产品如何组织外设：I2C 总线上连接音频 codec、触摸和 PCA9557 GPIO 扩展器；SPI 驱动 ST7789 LCD；摄像头使用并行数据线；音频数据使用 I2S；BOOT 键进入应用状态机。

这也说明“某个 GPIO 空着”不能凭肉眼判断。实战派板载器件占用了大量引脚，部分总线还会共享 SDA/SCL。做本书基础实验时，优先使用独立的最小实验工程，并根据原理图确认引脚；不要把网上针对裸 ESP32-S3 的接线表直接套到这块板上。尤其避免随意驱动 Flash/PSRAM、USB、启动绑带和板载电源控制相关引脚。

## 6.8 一个可维护的应用骨架

推荐让驱动、服务和应用状态机分层：

```text
app_main
  -> board_init()          只做板级资源初始化
  -> sensor_service_start()
  -> ui_service_start()
  -> network_service_start()
  -> app_controller_start()

驱动/ISR -> 队列 -> 服务任务 -> 事件或业务消息 -> 控制器
```

每个初始化函数返回 `esp_err_t`，调用方决定失败是可降级还是必须终止。使用 `ESP_ERROR_CHECK()` 很方便，但它在错误时会主动触发 abort 和重启，不适合所有产品路径。例如显示屏缺失可能允许设备继续联网，Flash 分区损坏则可能必须停止。

日志应包含稳定 TAG、关键状态和错误码：

```c
esp_err_t err = sensor_start();
if (err != ESP_OK) {
    ESP_LOGE(TAG, "sensor start failed: %s", esp_err_to_name(err));
    return err;
}
```

不要打印 Wi-Fi 密码、令牌、完整设备标识等敏感信息。公开项目的示例日志也应使用占位值。

## 6.9 本章检查点

### 给软件工程师的术语翻译表

嵌入式资料里许多词并不神秘，只是观察系统的角度不同：

- **寄存器**：芯片内部具有固定地址和位定义的控制/状态存储单元。它不像数据库记录那样随意组织；写错某一位可能改变整个外设行为。驱动 API 的价值之一，就是把寄存器读写包装成有类型、有约束的操作。
- **外设**：集成在芯片里的专用硬件模块，例如 UART、SPI 控制器、ADC、定时器。它不是外接设备的同义词。SPI 控制器是片内外设，SPI 屏幕才是外接器件。
- **时钟**：数字电路推进状态的节拍来源。CPU 时钟、外设时钟和通信总线时钟可能不同。配置 1 MHz SPI 时钟不是把 CPU 降到 1 MHz。
- **中断**：硬件要求 CPU 暂停当前执行流并运行短处理程序的机制。它类似高优先级回调，但具有严格的上下文限制，也不存在普通线程那样自由阻塞的条件。
- **轮询**：软件反复读取状态判断事情是否发生。低频简单场景可用，持续忙轮询会浪费 CPU。阻塞式驱动内部也可能轮询，但会配合超时或调度机制。
- **DMA**：外设和内存之间直接搬运数据，减少 CPU 逐字节复制。DMA 不是“自动更快”的开关，它要求缓冲区位于可访问内存、保持有效并满足对齐等约束。
- **上拉/下拉**：用电阻给没有被主动驱动的信号一个默认电平。它解决输入悬空，不是强制把任意输出变成高或低。
- **高阻态**：引脚近似断开，既不主动拉高也不主动拉低。输入模式通常接近高阻，所以悬空输入会受噪声影响而随机变化。
- **有效高/有效低**：某功能在高电平还是低电平时成立。低有效信号常写成 `RESET_N`、`/CS` 或带横线的符号。代码里的 `true` 未必等于物理引脚输出高电平。
- **采样率**：每秒取得多少个样本；**位宽**表示每个样本的数字精细程度。24 kHz、16 bit 单声道原始音频每秒至少约 48 kB，还未计协议和缓冲开销。
- **波特率**：串行链路每秒符号变化的速率。常见 UART 在简单配置下可近似理解成比特率，但它不是 CPU 运行速度，也不等于应用有效字节吞吐量。
- **超时**：系统愿意等待外部事件的上限。超时不是根因，只说明预期事件没有在期限内出现；后续仍需区分设备未响应、总线卡死、任务没调度或期限设置不合理。
- **看门狗**：要求系统周期性证明“仍有进展”的硬件/软件监督器。它像健康检查，但失败时通常直接产生诊断甚至复位，而不是返回一个普通 HTTP 错误。
- **启动绑带引脚**：芯片在复位瞬间读取这些引脚，决定下载模式等启动配置。应用启动后它可能还能作为 GPIO，但外接电路不能在复位时把它拉到错误状态。

### 配置变化如何进入最终固件

软件工程师常会疑惑：“我在菜单里改了一个值，为什么 C 代码就变了？”完整链路是：组件的 `Kconfig` 声明符号；配置工具解析依赖与默认值，把选择写进 `sdkconfig`；构建阶段生成 `sdkconfig.h` 和 CMake 可见的配置；预处理器再决定常量和条件编译分支。某些配置还会影响链接脚本、分区和 bootloader，因此它不总是普通运行时开关。

这也解释了配置排障的三个动作：先在 `sdkconfig` 确认最终值，再从构建日志确认对应组件确实重编译，最后从运行日志确认新镜像确实启动。只看菜单界面不足以证明设备已经运行新配置。

### 时间单位与阻塞语义

FreeRTOS API 经常使用 tick，不直接使用毫秒。`pdMS_TO_TICKS(100)` 把毫秒转换为当前 tick 频率下的整数。短于一个 tick 的请求可能被舍入；周期任务若每次“做完工作再延迟 100 ms”，执行耗时会累积到周期中。需要稳定节拍时可使用 `vTaskDelayUntil()`，它以目标唤醒时刻为基准。

阻塞不等于卡死。任务等待队列时，调度器可以运行其他任务；忙循环才持续占用 CPU。设计任务时应明确它在什么事件上睡眠、由谁唤醒、最长等待多久、超时后进入什么状态。这样的任务比散布延时和全局变量更容易测试。

完成本章后，应能回答：

1. 为什么 `.elf` 和 `.bin` 都要保留？
2. `sdkconfig.defaults` 与最终 `sdkconfig` 有什么区别？
3. 为什么 ISR 不直接读取 I2C 传感器？
4. 队列和事件组分别适合传递什么？
5. PSRAM 为什么不能被简单理解成“更大的普通内存”？

官方参考：

- [ESP-IDF 6.0 编程指南](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/)
- [构建系统](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-guides/build-system.html)
- [项目配置与 Kconfig](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/kconfig-reference.html)
- [ESP-IDF FreeRTOS](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/system/freertos_idf.html)
