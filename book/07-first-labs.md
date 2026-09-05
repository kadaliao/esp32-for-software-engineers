# 第 7 章 第一组实验：让电信号逐步变成软件对象

这一组实验按 GPIO 输出、按键输入、PWM、ADC、I2C、SPI 递进。重点不是抄代码，而是建立“物理连接—外设配置—驱动调用—可观测结果”的完整链路。

本版为六个实验补齐了独立工程，目录是 `examples/01-gpio-led` 到 `examples/06-spi-loopback`；另外提供 `examples/00-hello` 作为无需接线的起点。每个工程包含 CMake、Kconfig、默认配置和完整源码，不必把零散片段拼进小智固件。

阅读时先看本章解释，再打开对应工程。正文代码用于突出关键机制；**可构建文件以仓库 `examples/` 为准**。本版对七个工程进行电脑端编译验证，接线、烧录和外设行为仍需读者按实际板卡验收，不能把“编译通过”当作“实机通过”。

## 7.1 实验前的安全规则

### 电压、电流和地

ESP32-S3 的普通 GPIO 是 **3.3 V 逻辑**，不耐受 5 V。5 V 模块的信号线不能因为“插得上”就直接接到 GPIO。模块标注的 VCC 是供电电压，逻辑电平还需查看数据手册。

电压是两点之间的电势差，所以外接模块通常必须和开发板 **共地**：开发板 GND 与模块 GND 相连。没有共同参考点，所谓高、低电平就没有可靠含义。

GPIO 能提供的电流有限。LED 必须串联限流电阻，电机、继电器、灯带、扬声器等负载不能由 GPIO 直接供电，应使用晶体管/MOSFET/驱动芯片和独立电源，并考虑反向电动势。

### 面包板和万用表

面包板内部不是所有孔都相通。以第 3 章图中的坐标为例，同一编号的 A～E 五孔是一组、F～J 五孔是另一组，中间沟槽隔开两组；不要仅凭“横向/纵向”猜连通性。两侧电源轨也可能中间断开。断电后把万用表拨到通断档，可以确认孔之间是否相连。

测电压时万用表与被测点**并联**：黑表笔接 GND，红表笔接信号点；不要把电流档直接跨接电源，这相当于短路。改线、换档位前先断电。

### 先确认引脚

立创实战派不是裸芯片最小板。它的 LCD、摄像头、音频 codec、触摸、USB、Flash 和 PSRAM 已占用许多引脚。后文使用 `CONFIG_LAB_*_GPIO` 表示“由你在 Kconfig 中选择、并经原理图确认的可用引脚”，不宣称某个数字在所有板卡上安全。

小智 `lichuang-dev` 配置出现 GPIO 48 的 LED 宏，但宏本身不能证明器件类型或当前固件正在驱动它，见第 9 章的证据边界。BOOT 键为 GPIO 0，同时与启动模式有关。基础实验最好使用独立 LED、按键和经核对的扩展排针。修改前保留可恢复固件，实验工程与产品工程分开。

第 6 章说明了 `CONFIG_LAB_*` 的含义，完整工程各自附带所需 Kconfig，引脚与 ADC channel 默认均为 `-1`。开始实验前建立一张“用途、开发板排针名、芯片 GPIO/ADC channel、原理图网络名、是否被板载外设占用”的表，再执行 `idf.py menuconfig`。除了填入确认过的数字，还要启用 `LAB_WIRING_CONFIRMED`；否则源码拒绝编译。这个确认项不会自动检查电路，不要为了通过编译而随便填值。

在已安装并加载 ESP-IDF 6.0.2 的终端中，可以先单独检查工程：

```bash
cd examples/00-hello
idf.py set-target esp32s3
idf.py build
```

回到仓库根目录运行 `bash examples/build-all.sh`，可在独立临时目录批量检查全部工程。脚本使用 `LAB_COMPILE_ONLY` 和占位数字，生成的外设程序启动后会在初始化前返回；占位配置**不是推荐接线**。实际实验要在自己的工程配置中重新核对引脚、关闭仅编译模式、完成固件备份，再执行第 6 章的烧录步骤。

### 第一次烧录前：留下经过校验的退路

下面是 **esptool 5.x 的操作范例**，适用于你有权操作、未启用 Flash 加密或 Secure Boot 的普通 ESP32-S3 学习板；本书本次审校仅检查了命令文档，没有在你的板上执行这些命令。若不确定安全特性、读取被禁止或芯片型号不符，先停止并查厂家恢复流程，不要加 `--force`，更不要尝试修改 eFuse。

先退出串口监视器和其他占用串口的软件，断开实验接线，只保留稳定 USB 供电与数据连接。按板卡说明进入下载模式；串口名称应从自己的电脑确认，macOS 常见 `/dev/cu.*`、Linux 常见 `/dev/ttyACM*`、Windows 为 `COM*`。下面的 `PORT` 是占位符，不要原样使用。

```bash
PORT="替换成实际串口"
esptool version
esptool --chip esp32s3 --port "$PORT" chip-id
esptool --chip esp32s3 --port "$PORT" flash-id
esptool --chip esp32s3 --port "$PORT" get-security-info
```

记录芯片、Flash 容量和安全状态。**16 MiB 只是本书主线板的示例，不是 ESP32-S3 的统一容量**；只有 `flash-id` 与厂家资料都确认 16 MiB 时，下面的 `16777216` 才适用。其他容量必须换成实测字节数（1 MiB = 1,048,576 bytes）。在仓库外的私人目录运行下面的 macOS/Linux 命令，新建一个不会覆盖旧备份的子目录：

```bash
backup_dir="$(mktemp -d ./esp32-flash-backup.XXXXXX)"
flash_bytes=16777216  # 仅用于已确认的 16 MiB 板
esptool --chip esp32s3 --port "$PORT" --baud 115200 \
  --after no-reset read-flash 0 "$flash_bytes" "$backup_dir/flash.bin"
esptool --chip esp32s3 --port "$PORT" --baud 115200 \
  --before no-reset --after no-reset \
  read-flash 0 "$flash_bytes" "$backup_dir/flash-second-read.bin"
wc -c "$backup_dir/flash.bin" "$backup_dir/flash-second-read.bin"
cmp "$backup_dir/flash.bin" "$backup_dir/flash-second-read.bin"
(cd "$backup_dir" && shasum -a 256 flash.bin > SHA256SUMS && shasum -a 256 -c SHA256SUMS)
```

两次读取之间不要复位、断电或运行应用；否则 NVS、日志等可写分区可能变化，无法直接比较。`--after no-reset` 用来留在下载环境，第二条的 `--before no-reset` 避免重新复位。若工具报告连接失败，先解决问题并重新做完整双读，不要把半截文件当备份。Linux 没有 `shasum` 时可用 `sha256sum flash.bin > SHA256SUMS`、`sha256sum -c SHA256SUMS`；Windows 可用 PowerShell `Get-FileHash -Algorithm SHA256` 与文件长度检查，双读原则相同。

验收必须同时满足：两份文件都恰好等于识别出的 Flash 字节数，`cmp` 退出码为 0，哈希校验为 `OK`，文件可从私人备份位置重新打开。双读一致证明读取稳定，哈希用于发现日后文件损坏；它们都不能保证厂家固件本来就健康，也不等于已做恢复演练。完整 Flash 可能包含 Wi-Fi 密码、设备身份和令牌，不要提交到本书或其他公开仓库。

**恢复是有意覆盖，不是验证命令。** 仅当你确实要回退到备份状态、确认是同一块板且安全特性/eFuse 未改变时，才可将校验通过的整片备份从地址 `0` 写回；这会覆盖实验之后的固件和配置。保留原厂恢复包和板卡下载模式说明。普通未加密 ESP32-S3 的范例是：

```bash
# 这是恢复操作：人工核对目标串口和板卡后，才执行整个子 shell
(
  set -e  # 文件校验、写入或比对任一步失败就停止
  (cd "$backup_dir" && shasum -a 256 -c SHA256SUMS)
  esptool --chip esp32s3 --port "$PORT" --baud 115200 \
    --after no-reset write-flash --flash-mode keep --flash-freq keep --flash-size keep \
    0 "$backup_dir/flash.bin"
  esptool --chip esp32s3 --port "$PORT" --baud 115200 \
    --before no-reset --after no-reset verify-flash 0 "$backup_dir/flash.bin"
)
```

不要先 `erase-flash`；正常写入会擦除需要写的扇区，不需要额外整片擦除。`keep` 保留镜像头中的 Flash 参数，避免为恢复随意改参数。写后比对成功，再按厂家说明复位并检查启动、原有显示/音频与联网功能。Flash 备份不包含 eFuse 的可逆副本，无法撤销烧断的 eFuse，也不是跨板克隆身份的工具。如果要在恢复前保留实验数据，应另做一份新的、独立命名的备份。

只在电脑运行 `idf.py build` 不需要先写板。没有确认退路时，先学习源码、编译和现有系统观察即可。

### 通用实验闭环

![安全实验闭环从画接线开始，经过断电复核、构建烧录和测量，最后留下记录](../assets/images/07-lab-safety-loop.png)

每个实验都执行：

```text
画接线图 -> 断电接线 -> 通断档复核 -> 限流/电压复核
-> 编译 -> 上电烧录 -> 看串口日志 -> 测量信号
-> 记录预期与实际 -> 故意制造一个安全故障并定位
```

不要同时改变接线、代码和配置。一次只改一个变量，才知道结果由什么引起。

## 7.2 实验一：GPIO 点亮 LED

### 要理解的概念

GPIO 是 General Purpose Input/Output。输出模式下，软件控制引脚接近 0 V 或 3.3 V；输入模式下，软件读取外部电平。高电平不等于“有无限电流”，GPIO 是逻辑信号源，不是电源模块。

接线：

```text
实验 GPIO ---- 330 Ω 电阻 ---->| LED ---- GND
                               长脚       短脚
```

电阻和 LED 前后顺序不影响串联限流。若 LED 反接，它通常不亮，但不要用更高电压“试试看”。

### 代码

完整工程：`examples/01-gpio-led/`。这里用的是普通两脚 LED；若手头器件是可寻址 RGB LED，则需按其数据手册发送专用时序，不能直接套用本例高低电平控制。

```c
#include "driver/gpio.h"
#include <stdbool.h>
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

static const char *TAG = "lab_gpio";

void app_main(void)
{
#if CONFIG_LAB_LED_GPIO < 0
#error "Configure an external LED GPIO first"
#endif
    const gpio_num_t led = CONFIG_LAB_LED_GPIO;
    ESP_ERROR_CHECK(GPIO_IS_VALID_OUTPUT_GPIO(led) ? ESP_OK : ESP_ERR_INVALID_ARG);
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << led,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&cfg));

    bool on = false;
    while (true) {
        on = !on;
        ESP_ERROR_CHECK(gpio_set_level(led, on));
        ESP_LOGI(TAG, "LED=%s", on ? "ON" : "OFF");
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
```

在组件依赖中加入 `esp_driver_gpio`。预期是每秒完成一次亮灭周期。用万用表直流电压档测 GPIO 对 GND，读数会在接近 0 V 和 3.3 V 间变化；普通表刷新慢，可能看到跳动或平均值。

### 有意排错

- LED 不亮但 GPIO 有 3.3 V：检查 LED 极性、地线、电阻是否误用成很大阻值。
- GPIO 始终为 0 V：检查配置项是否对应接线引脚、是否被板载外设占用、日志是否实际运行。
- 重启后短暂闪烁：启动阶段 GPIO 可能处于输入、高阻或被 ROM 使用，不能假设上电瞬间就是应用配置。

## 7.3 实验二：按键、中断和消抖

![每次发现边沿或电平变化就重新计时，持续稳定后才确认按下或释放；中断次数不等于点击次数](../assets/images/07-button-debounce.png)

按键按下时金属触点会在几毫秒内多次接触和断开，软件看到的可能不是一次干净跳变，而是 `101010...`。这叫机械抖动。

一种接线是使用内部上拉：

```text
3.3 V
  |
[芯片内部上拉电阻]
  |
GPIO -------- 按键 -------- GND
```

未按下读到 1，按下读到 0，这叫**低电平有效**。内部上拉阻值容差较大，适合按键，不适合要求精确偏置的模拟电路。

完整工程：`examples/02-button/`。中断像操作系统里的硬件事件回调，但限制更严格。本实验的 ISR 只通知任务“有边沿发生”，任务重读实际电平并做消抖。下面是核心逻辑片段；输入、上拉、ISR 注册和头文件都在完整工程中：

```c
static TaskHandle_t button_task_handle;

static void button_isr(void *arg)
{
    BaseType_t wake = pdFALSE;
    vTaskNotifyGiveFromISR(button_task_handle, &wake);
    if (wake) portYIELD_FROM_ISR();
}

// 在输入与中断初始化之后，由任务执行：
int candidate = gpio_get_level(pin);
int stable = candidate;
int64_t changed_at = esp_timer_get_time();
const TickType_t poll_ticks = pdMS_TO_TICKS(5) > 0 ? pdMS_TO_TICKS(5) : 1;
while (true) {
    uint32_t edges = ulTaskNotifyTake(pdTRUE, poll_ticks);
    int raw = gpio_get_level(pin);
    int64_t now = esp_timer_get_time();
    if (edges > 0 || raw != candidate) {
        candidate = raw;
        changed_at = now;
    } else if (candidate != stable && now - changed_at >= 30000) {
        stable = candidate;
        ESP_LOGI("button", "stable=%s", stable == 0 ? "pressed" : "released");
    }
}
```

“接受第一条边沿、忽略其后 30 ms”只是节流，不保证最终状态正确：释放边沿可能恰好落在忽略窗口里，软件便一直认为按键按住。本例每次看到新边沿或新电平都会重新计时；直到电平至少 30 ms 未再变化才报告稳定状态。短于消抖窗口的脉冲按设计不算点击，任务通知次数也不等于点击次数。

完整工程先禁用输入中断，设置当前任务句柄、安装 `gpio_install_isr_service(0)` 并注册处理函数，最后启用双边沿中断，避免通知一个尚未就绪的任务。这里没有使用 `ESP_INTR_FLAG_IRAM`，也不把仅加 `IRAM_ATTR` 误说成整条 ISR 调用链都能在 Flash cache 关闭时执行。

产品中还需定义语义：点击在按下还是释放时确认？长按多久成立？双击窗口多大？把“原始边沿”“稳定按键状态”“点击/长按事件”分成三层，业务代码就无需直接处理抖动。

## 7.4 实验三：用 PWM 调光

数字 GPIO 只有高和低。PWM 通过快速开关制造平均能量：一个周期内高电平所占比例叫占空比。25% 占空比表示四分之一时间为高。LED 和人眼会把足够快的闪烁感知为较暗的常亮。

完整工程：`examples/03-pwm/`。ESP-IDF 用 LEDC 外设产生 PWM。频率与占空比分辨率互相制约：固定时钟下，更高频率通常意味着可用计数位数更少。LED 调光先选 5 kHz 和 10 bit，计数周期是 1024，最大占空比参数使用 1023。

```c
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

void app_main(void)
{
#if CONFIG_LAB_LED_GPIO < 0
#error "Configure an external LED GPIO first"
#endif
    ESP_ERROR_CHECK(GPIO_IS_VALID_OUTPUT_GPIO(CONFIG_LAB_LED_GPIO)
                        ? ESP_OK : ESP_ERR_INVALID_ARG);
    ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));

    ledc_channel_config_t channel = {
        .gpio_num = CONFIG_LAB_LED_GPIO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&channel));

    while (true) {
        for (uint32_t duty = 0; duty < 1024; duty += 16) {
            ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE,
                                          LEDC_CHANNEL_0, duty));
            ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE,
                                              LEDC_CHANNEL_0));
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
}
```

依赖为 `esp_driver_ledc` 和本例用于验证引脚的 `esp_driver_gpio`。上面片段连续渐亮后回到零；完整工程先每秒切换一档，便于观察 0%、25%、50%、75% 和接近 100% 的波形，再由你改成平滑渐变。逻辑分析仪会看到频率固定、脉冲宽度变化。万用表可能显示近似平均电压，但这不等于 GPIO 真正输出了连续模拟电压。若要驱动无源蜂鸣器，可改变频率产生音调；若要控制舵机，需按舵机数据手册设置周期与脉宽，且单独供电并共地。

## 7.5 实验四：ADC 读取模拟电压

![ADC 的原始码经校准换算为近似电压，但分辨率不等于准确度，饱和信号无法靠校准恢复](../assets/images/07-adc-calibration.png)

ADC 把连续电压映射为数字码。位数只是理论量化级数，不等于同等精度；参考电压偏差、衰减、噪声、输入阻抗和非线性都会影响结果。

完整工程：`examples/04-adc/`。可用 10 kΩ 电位器生成可调电压，但需要区分“不会超过供电电压”和“处于有效测量范围”：ESP32-S3 在 12 dB 衰减档的量程约到 3.1 V，不能把 3.3 V 端点当作线性有效读数。

入门接法是 `3.3 V → 2.2 kΩ 电阻 → 10 kΩ 电位器 → GND`，电位器滑臂接经原理图确认的 ADC 引脚。忽略负载时，上限约为 `3.3 × 10 / (2.2 + 10) = 2.70 V`。先给分压电路供电、但暂不连接 ADC，用万用表核实真实范围；确认后断电连接 ADC，再上电采样。输入阻抗、器件容差仍会影响精度。绝对不要让 ADC 输入超过芯片允许范围。

ESP-IDF 6.0 推荐使用 oneshot 驱动做低速单次采样，并在支持时配合校准驱动把原始码转换成近似毫伏：

```c
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

void app_main(void)
{
#if CONFIG_LAB_ADC_CHANNEL < 0
#error "Configure an ADC1 channel that maps to a safe exposed GPIO"
#endif
    adc_oneshot_unit_handle_t unit;
    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = ADC_UNIT_1,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_cfg, &unit));

    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(
        unit, CONFIG_LAB_ADC_CHANNEL, &chan_cfg));

    while (true) {
        int sum = 0;
        for (int i = 0; i < 32; ++i) {
            int raw;
            ESP_ERROR_CHECK(adc_oneshot_read(
                unit, CONFIG_LAB_ADC_CHANNEL, &raw));
            sum += raw;
        }
        ESP_LOGI("adc", "average raw=%d", sum / 32);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}
```

这里配置的是 ADC **channel**，不是随意填 GPIO 号；必须查 ESP32-S3 的 GPIO—ADC 通道映射。完整工程用 `adc_oneshot_channel_to_io()` 打印所选通道对应的 GPIO，并记录原始值的均值、最小值和最大值。组件依赖包括 `esp_adc`。连续波形、高采样率需要 continuous 驱动和 DMA，不应把 oneshot 放进无延时死循环冒充示波器。

上面的片段只显示原始码。完整工程还创建 `adc_cali_create_scheme_curve_fitting()` 校准句柄，再用 `adc_cali_raw_to_voltage()` 转为近似毫伏；若芯片校准支持不可用，会明确报告只输出 raw。不要直接用 `raw / 4095 × 3300` 冒充校准，校准也不意味着万用表级精度。

实验步骤：先用万用表测滑臂真实电压，再记录 ADC 原始值；逐步旋转电位器，画出电压—原始码曲线。32 次平均会降低随机噪声，却修复不了接线错误、超量程和系统性非线性。

## 7.6 实验五：I2C 扫描与传感器识别的边界

完整工程：`examples/05-i2c-scan/`。本实验实现地址扫描；芯片 ID 和测量寄存器的读取要按你选定传感器的数据手册追加，不提供一个声称适配所有传感器的寄存器地址。

I2C 是两根信号线的共享总线：SCL 是时钟，SDA 是数据。两根线通常是开漏输出，设备只能主动拉低，释放后的高电平由上拉电阻产生。这让多个设备可以共享总线，也解释了为什么缺少上拉时波形上升缓慢或一直异常。

每个从设备有地址。地址不是 GPIO，也不是“第几个设备”。资料可能用 7 位地址，也可能给出把读写位拼进去的 8 位值；ESP-IDF 新 I2C master API 的 `.device_address` 使用 7 位地址，遇到 `0x82` 之类数值时必须确认数据手册语义，不能盲抄。

接线：VCC 电压符合模块要求，GND 共地，SCL/SDA 接到经确认的实验 GPIO。许多模块已带上拉，多个模块并接会让等效电阻变小；不是上拉越多越好。

ESP-IDF 6.0 的新 master API：

```c
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_log.h"
#include "sdkconfig.h"

void app_main(void)
{
#if CONFIG_LAB_I2C_SDA_GPIO < 0 || CONFIG_LAB_I2C_SCL_GPIO < 0
#error "Configure schematic-verified external I2C pins first"
#endif
    ESP_ERROR_CHECK(
        GPIO_IS_VALID_OUTPUT_GPIO(CONFIG_LAB_I2C_SDA_GPIO) &&
        GPIO_IS_VALID_OUTPUT_GPIO(CONFIG_LAB_I2C_SCL_GPIO) &&
        CONFIG_LAB_I2C_SDA_GPIO != CONFIG_LAB_I2C_SCL_GPIO
            ? ESP_OK : ESP_ERR_INVALID_ARG);
    i2c_master_bus_handle_t bus;
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = CONFIG_LAB_I2C_SDA_GPIO,
        .scl_io_num = CONFIG_LAB_I2C_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = false, // 使用已核对的外部上拉
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &bus));

    for (uint8_t address = 0x08; address <= 0x77; ++address) {
        esp_err_t err = i2c_master_probe(bus, address, 50);
        if (err == ESP_OK) {
            ESP_LOGI("i2c", "found 7-bit address 0x%02X", address);
        } else if (err != ESP_ERR_NOT_FOUND) {
            ESP_LOGE("i2c", "scan stopped at 0x%02X: %s",
                     address, esp_err_to_name(err));
            break;
        }
    }
    ESP_ERROR_CHECK(i2c_del_master_bus(bus));
}
```

内部上拉通常较弱，完整工程要求模块已有合适上拉，或按总线电容和速率设计外部上拉到 3.3 V。`ESP_ERR_NOT_FOUND` 表示该地址没有 ACK；`ESP_ERR_TIMEOUT` 则提示超时，常需检查总线电平、上拉和接线，不能静默当作“无设备”跳过。扫描首次只接一个已知模块，不要把地址探测当作对任何未知设备都完全无副作用的操作。

扫描只能说明某地址做出了 ACK，不能证明芯片型号、寄存器内容和数据单位都正确。下一步应按传感器数据手册读取 WHO_AM_I/芯片 ID（如果该芯片提供），再读取数据寄存器，并明确字节序、补码、量程和换算系数。

若扫描不到设备，按顺序检查：共地与供电、SDA/SCL 是否接反、7/8 位地址混淆、上拉、引脚复用、总线是否被某设备拉死。逻辑分析仪可直接显示 START、地址、读写位、ACK/NACK 和 STOP，是理解 I2C 的最佳工具之一。

## 7.7 实验六：SPI 回环与外设事务

SPI 常见四根信号线：SCLK 时钟、MOSI 主机发出、MISO 主机接收、CS 片选。它没有统一地址机制，每个设备通常有独立 CS。SPI mode 由 CPOL/CPHA 决定采样边沿；模式错误时可能读到稳定但错误的数据。

完整工程：`examples/06-spi-loopback/`。初学时可做物理回环：选择安全引脚，把 MOSI 与 MISO 用跳线相连，发送已知字节并核对接收。SCLK 与 CS 可以接逻辑分析仪观察，不接 GND 或其他输出。下面是总线与事务骨架；四个 SPI 配置项必须是互不相同的 GPIO，任一项未配置都会在编译期失败：

```c
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_err.h"
#include "sdkconfig.h"

#if CONFIG_LAB_SPI_MOSI_GPIO < 0 || CONFIG_LAB_SPI_MISO_GPIO < 0 || \
    CONFIG_LAB_SPI_SCLK_GPIO < 0 || CONFIG_LAB_SPI_CS_GPIO < 0
#error "Configure schematic-verified SPI pins first"
#endif

void app_main(void)
{
    ESP_ERROR_CHECK(
        GPIO_IS_VALID_OUTPUT_GPIO(CONFIG_LAB_SPI_MOSI_GPIO) &&
        GPIO_IS_VALID_GPIO(CONFIG_LAB_SPI_MISO_GPIO) &&
        GPIO_IS_VALID_OUTPUT_GPIO(CONFIG_LAB_SPI_SCLK_GPIO) &&
        GPIO_IS_VALID_OUTPUT_GPIO(CONFIG_LAB_SPI_CS_GPIO)
            ? ESP_OK : ESP_ERR_INVALID_ARG);

    spi_bus_config_t bus_cfg = {
        .mosi_io_num = CONFIG_LAB_SPI_MOSI_GPIO,
        .miso_io_num = CONFIG_LAB_SPI_MISO_GPIO,
        .sclk_io_num = CONFIG_LAB_SPI_SCLK_GPIO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 64,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus_cfg, SPI_DMA_DISABLED));

    spi_device_interface_config_t dev_cfg = {
        .clock_speed_hz = 1 * 1000 * 1000,
        .mode = 0,
        .spics_io_num = CONFIG_LAB_SPI_CS_GPIO,
        .queue_size = 1,
    };

    spi_device_handle_t dev;
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev_cfg, &dev));

    uint8_t tx[] = {0x55, 0xAA, 0x00, 0xFF};
    uint8_t rx[sizeof(tx)] = {0};
    spi_transaction_t transaction = {
        .length = sizeof(tx) * 8, // 单位是 bit，不是 byte
        .tx_buffer = tx,
        .rx_buffer = rx,
    };
    ESP_ERROR_CHECK(spi_device_transmit(dev, &transaction));

    for (size_t i = 0; i < sizeof(tx); ++i) {
        ESP_ERROR_CHECK(tx[i] == rx[i] ? ESP_OK : ESP_ERR_INVALID_RESPONSE);
    }
}
```

这个 4 字节实验关闭 DMA，让读者先理解事务本身。完整工程还检查四个 GPIO 是否重复，并输出接收字节、比较结果，最后释放总线。以后处理大缓冲区、启用 DMA 时，再检查 DMA 能力、对齐和生命周期；事务未结束前不能释放或改写缓冲区。高频 SPI 的跳线过长、没有良好地回流路径时会出现过冲、串扰和采样错误；先从 1 MHz 开始，确认协议正确后再提速。

逻辑分析仪验证四件事：CS 是否只在一帧期间有效、时钟频率、mode 的采样边沿、发送字节是否符合预期。若回环成功而真实外设失败，重点转向 CS、mode、命令格式、上电时序和电气电平。

## 7.8 综合实验：旋钮控制呼吸灯，按键切换模式

把前面的能力组成一个小系统：

```text
ADC 采样任务 --亮度消息--> 控制任务 --占空比--> LEDC
按键 ISR --原始边沿--> 按键任务 --模式消息--^
软件定时器 --动画 tick------------------------^
```

要求：

1. ADC 任务每 50 ms 采样一次，只发送最新值，队列满时不无限等待。
2. 按键 ISR 不打印日志，按键任务完成消抖并发送模式切换事件。
3. 控制任务是 LED 状态的唯一所有者，避免多个上下文同时改 LEDC。
4. “手动模式”用电位器控制亮度；“呼吸模式”由定时 tick 更新曲线。
5. 每 5 秒打印一次堆余量和各任务栈高水位，而不是每个采样都刷屏。

这是开放练习题，仓库交付的六个独立实验是它的组成材料，没有把未完成的集成代码标成成品。它训练的是架构：把采样、事件解释、状态所有权和执行器输出分开。先断电移除电位器再上电时，ADC 通常仍会成功返回悬空读数，不能期待驱动自动报告“设备拔出”。想可靠识别断线，需要设计偏置/检测电路及合理的输入范围；软件可以拒绝不合理值并保留按键响应。若队列满，应有计数器反映丢失，而不是悄悄卡死。

## 7.9 如何读原理图并把它变成接线计划

原理图不是器件摆放图，而是电气连接关系图。同名网络即使画在不同页面也表示电气相连。第一次读板卡原理图，可以按下面的顺序：

1. 找电源页，确认 USB 5 V 如何变成 3.3 V，哪些器件使用独立电源域。
2. 找 ESP32-S3 符号，沿目标 GPIO 的网络名追到连接器或板载器件。
3. 搜索同一网络名的全部出现位置，确认没有隐藏的复用负载。
4. 检查信号附近是否有上拉、下拉、串联电阻、电平转换或测试点。
5. 查看连接器的物理针脚编号，再对照 PCB 丝印，防止“原理图第一个引脚”被误当成“板上左上角第一个孔”。

原理图中的 `NC` 通常表示未连接，不能理解成固定低电平。电源符号表示网络归属，不表示所有同电压电源都可以承受相同电流。一个 GPIO 同时连到排针与 LCD 控制脚时，即使排针方便使用，也不能在 LCD 工作期间任意翻转。

把接线计划写成表，比边看视频边插线更可靠：

| 外接端 | 板卡端 | 电气意义 | 上电前检查 |
| --- | --- | --- | --- |
| 模块 VCC | 3.3 V | 模块供电 | 模块是否支持 3.3 V |
| 模块 GND | GND | 共同参考地 | 通断档确认 |
| 模块 SDA | 已确认 GPIO | I2C 数据 | 是否已有上拉、是否被占用 |
| 模块 SCL | 已确认 GPIO | I2C 时钟 | 是否已有上拉、是否被占用 |

### 每个实验的量化验收

“亮了”“能读到”只能算冒烟测试。更好的验收标准是：

- GPIO：连续运行十分钟无异常复位；输出高低电平与日志一致；复位期间行为有记录。
- 按键：单击一百次无明显重复或丢失；长按不会被误判成大量点击；按住开机时不破坏下载模式。
- PWM：逻辑分析仪测得频率误差在预期范围；0%、50%、接近 100% 占空比波形符合设置；调光过程不阻塞其他任务。
- ADC：至少记录五个万用表电压点与对应原始值；输入固定时给出均值和波动范围；断开输入后能解释悬空读数。
- I2C：基础验收为扫描地址与模块资料一致、超时和 NACK 能区分；进阶时按具体芯片手册读取 ID/数据寄存器。断电移除模块再上电，应报告找不到设备或明确错误。
- SPI：回环数据逐字节一致；逻辑分析仪确认 CS、mode、频率。断电后移除 MOSI-MISO 跳线再上电，可观察失配。纯回环没有独立从设备，改 mode 可能依旧通过，不能用它验证真实从设备的模式兼容性。

### 从“能跑”进阶到“可恢复”

真实设备会遇到松动、短暂噪声和器件复位。外设任务不能默认每次交易都成功。对瞬时错误可有限次重试，并使用退避；连续失败后应释放并重新初始化总线或进入降级状态。重试必须有上限和计数，不能让系统永远卡在初始化。

区分错误类型同样重要：参数非法属于程序缺陷，不应不断重试；NACK 可能是设备未就绪或地址错误；timeout 可能是总线被拉死。每种错误都用相同“再试一次”处理，会把诊断证据抹掉。

## 7.10 实验记录模板

每次实验留下以下内容：

```text
实验目标：
板卡与固件提交：
ESP-IDF 版本：
接线与电压：
关键 sdkconfig：
预期现象：
实际现象：
串口关键日志：
万用表/逻辑分析仪证据：
故障注入与结论：
仍不理解的问题：
```

这不是形式主义。嵌入式错误同时横跨硬件、配置、时序和代码；没有固件版本与接线记录，很容易把昨天的结论错误套到今天的环境。

官方参考：

- [GPIO](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/peripherals/gpio.html)
- [LEDC PWM](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/peripherals/ledc.html)
- [ADC](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/peripherals/adc_oneshot.html)
- [I2C](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/peripherals/i2c.html)
- [SPI Master](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/api-reference/peripherals/spi_master.html)
