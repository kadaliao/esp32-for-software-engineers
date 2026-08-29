# 第 7 章 第一组实验：让电信号逐步变成软件对象

这一组实验按 GPIO 输出、按键输入、PWM、ADC、I2C、SPI 递进。重点不是抄代码，而是建立“物理连接—外设配置—驱动调用—可观测结果”的完整链路。

## 7.1 实验前的安全规则

### 电压、电流和地

ESP32-S3 的普通 GPIO 是 **3.3 V 逻辑**，不耐受 5 V。5 V 模块的信号线不能因为“插得上”就直接接到 GPIO。模块标注的 VCC 是供电电压，逻辑电平还需查看数据手册。

电压是两点之间的电势差，所以外接模块通常必须和开发板 **共地**：开发板 GND 与模块 GND 相连。没有共同参考点，所谓高、低电平就没有可靠含义。

GPIO 能提供的电流有限。LED 必须串联限流电阻，电机、继电器、灯带、扬声器等负载不能由 GPIO 直接供电，应使用晶体管/MOSFET/驱动芯片和独立电源，并考虑反向电动势。

### 面包板和万用表

面包板内部不是所有孔都相通。通常同一编号的五孔纵列相通，两侧电源轨横向相通，但有些电源轨中间断开。断电后把万用表拨到通断档，可以确认孔之间是否相连。

测电压时万用表与被测点**并联**：黑表笔接 GND，红表笔接信号点；不要把电流档直接跨接电源，这相当于短路。改线、换档位前先断电。

### 先确认引脚

立创实战派不是裸芯片最小板。它的 LCD、摄像头、音频 codec、触摸、USB、Flash 和 PSRAM 已占用许多引脚。后文使用 `CONFIG_LAB_*_GPIO` 表示“由你在 Kconfig 中选择、并经原理图确认的可用引脚”，不宣称某个数字在所有板卡上安全。

板载 RGB LED 在小智 `lichuang-dev` 配置中标记为 GPIO 48，BOOT 键为 GPIO 0；但 GPIO 0 同时与启动模式有关。基础实验最好使用独立 LED、按键和安全的扩展排针，避免影响现有小智固件。修改前保留可恢复固件，实验工程与产品工程分开。

第 6 章给出了本章全部 `CONFIG_LAB_*` 的 Kconfig 定义，默认均为 `-1`。开始实验前建立一张“用途、开发板排针名、芯片 GPIO/ADC channel、原理图网络名、是否被板载外设占用”的表，再执行 `idf.py menuconfig`。不要为了让示例通过编译而随便填一个数字。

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

```c
#include "driver/gpio.h"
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

中断像操作系统里的硬件事件回调，但限制更严格。ISR 只记录时间和投递队列，任务完成消抖和业务逻辑。下面这段专门展示 ISR 与任务之间的机制，**不是独立的完整 `main.c`**；你还需要用 `CONFIG_LAB_BUTTON_GPIO` 配置输入、上拉和中断，并在启用中断前创建队列与任务：

```c
#include "driver/gpio.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

typedef struct {
    int level;
    int64_t at_us;
} edge_event_t;

static QueueHandle_t edge_queue;

static void IRAM_ATTR button_isr(void *arg)
{
    gpio_num_t pin = (gpio_num_t)(intptr_t)arg;
    edge_event_t event = {
        .level = gpio_get_level(pin),
        .at_us = esp_timer_get_time(),
    };
    BaseType_t wake = pdFALSE;
    xQueueSendFromISR(edge_queue, &event, &wake);
    if (wake) {
        portYIELD_FROM_ISR();
    }
}

static void button_task(void *arg)
{
    edge_event_t event;
    int64_t last_accepted_us = 0;
    while (xQueueReceive(edge_queue, &event, portMAX_DELAY)) {
        if (event.at_us - last_accepted_us < 30000) {
            continue; // 30 ms 消抖窗口
        }
        last_accepted_us = event.at_us;
        printf("button %s\n", event.level == 0 ? "pressed" : "released");
    }
}
```

初始化时先以 `#if CONFIG_LAB_BUTTON_GPIO < 0` 拒绝未配置状态，再用 `GPIO_IS_VALID_GPIO()` 验证编号；随后把按键设为 `GPIO_MODE_INPUT`、启用上拉、选择 `GPIO_INTR_ANYEDGE`，安装一次 `gpio_install_isr_service(0)`，再用 `gpio_isr_handler_add(CONFIG_LAB_BUTTON_GPIO, button_isr, (void *)(intptr_t)CONFIG_LAB_BUTTON_GPIO)` 注册处理函数。队列要在启用中断前创建。

这个时间窗算法便于学习，但产品中还需定义语义：一次点击应在按下还是释放时确认？长按多久成立？双击窗口多大？建议把“原始边沿”“稳定按键状态”“点击/长按事件”分成三层，不要让业务代码处理抖动。

## 7.4 实验三：用 PWM 调光

数字 GPIO 只有高和低。PWM 通过快速开关制造平均能量：一个周期内高电平所占比例叫占空比。25% 占空比表示四分之一时间为高。LED 和人眼会把足够快的闪烁感知为较暗的常亮。

ESP-IDF 用 LEDC 外设产生 PWM。频率与占空比分辨率互相制约：固定时钟下，更高频率通常意味着可用计数位数更少。LED 调光可先选 5 kHz 和 13 bit。

```c
#include "driver/gpio.h"
#include "driver/ledc.h"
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
        .duty_resolution = LEDC_TIMER_13_BIT,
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
        for (uint32_t duty = 0; duty < 8192; duty += 64) {
            ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE,
                                          LEDC_CHANNEL_0, duty));
            ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE,
                                              LEDC_CHANNEL_0));
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
}
```

依赖为 `esp_driver_ledc`。逻辑分析仪会看到频率固定、脉冲宽度逐渐增加。万用表可能显示近似平均电压，但这不等于 GPIO 真正输出了连续模拟电压。若要驱动无源蜂鸣器，可改变频率产生音调；若要控制舵机，需按舵机数据手册设置周期与脉宽，且单独供电并共地。

## 7.5 实验四：ADC 读取模拟电压

ADC 把连续电压映射为数字码。位数只是理论量化级数，不等于同等精度；参考电压偏差、衰减、噪声、输入阻抗和非线性都会影响结果。

最安全的输入是 10 kΩ 电位器：两端接 3.3 V 与 GND，中间滑臂接一个经原理图确认支持 ADC 的 GPIO。绝对不要让 ADC 输入超过芯片允许范围。

ESP-IDF 6.0 推荐使用 oneshot 驱动做低速单次采样，并在支持时配合校准驱动把原始码转换成近似毫伏：

```c
#include "esp_adc/adc_oneshot.h"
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

这里配置的是 ADC **channel**，不是随意填 GPIO 号；必须查 ESP32-S3 的 GPIO—ADC 通道映射。组件依赖包括 `esp_adc`。连续波形、高采样率需要 continuous 驱动和 DMA，不应把 oneshot 放进无延时死循环冒充示波器。

实验步骤：先用万用表测滑臂真实电压，再记录 ADC 原始值；逐步旋转电位器，画出电压—原始码曲线。32 次平均会降低随机噪声，却修复不了接线错误、超量程和系统性非线性。

## 7.6 实验五：I2C 扫描和读传感器

I2C 是两根信号线的共享总线：SCL 是时钟，SDA 是数据。两根线通常是开漏输出，设备只能主动拉低，释放后的高电平由上拉电阻产生。这让多个设备可以共享总线，也解释了为什么缺少上拉时波形上升缓慢或一直异常。

每个从设备有地址。地址不是 GPIO，也不是“第几个设备”。资料可能用 7 位地址，也可能给出把读写位拼进去的 8 位值；ESP-IDF 新 I2C master API 的 `.device_address` 使用 7 位地址，遇到 `0x82` 之类数值时必须确认数据手册语义，不能盲抄。

接线：VCC 电压符合模块要求，GND 共地，SCL/SDA 接到经确认的实验 GPIO。许多模块已带上拉，多个模块并接会让等效电阻变小；不是上拉越多越好。

ESP-IDF 6.0 的新 master API：

```c
#include "driver/i2c_master.h"
#include "esp_log.h"

void app_main(void)
{
#if CONFIG_LAB_I2C_SDA_GPIO < 0 || CONFIG_LAB_I2C_SCL_GPIO < 0
#error "Configure schematic-verified external I2C pins first"
#endif
    i2c_master_bus_handle_t bus;
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = CONFIG_LAB_I2C_SDA_GPIO,
        .scl_io_num = CONFIG_LAB_I2C_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &bus));

    for (uint8_t address = 0x08; address <= 0x77; ++address) {
        esp_err_t err = i2c_master_probe(bus, address, 50);
        if (err == ESP_OK) {
            ESP_LOGI("i2c", "found 7-bit address 0x%02X", address);
        } else if (err != ESP_ERR_TIMEOUT && err != ESP_ERR_NOT_FOUND) {
            ESP_LOGW("i2c", "probe 0x%02X: %s",
                     address, esp_err_to_name(err));
        }
    }
}
```

内部上拉通常较弱，只适合短线、低速验证；可靠硬件应按总线电容和速率设计外部上拉。扫描只能说明某地址做出了 ACK，不能证明芯片型号、寄存器内容和数据单位都正确。下一步应按传感器数据手册读取 WHO_AM_I/芯片 ID，再读取数据寄存器，并明确字节序、补码、量程和换算系数。

若扫描不到设备，按顺序检查：共地与供电、SDA/SCL 是否接反、7/8 位地址混淆、上拉、引脚复用、总线是否被某设备拉死。逻辑分析仪可直接显示 START、地址、读写位、ACK/NACK 和 STOP，是理解 I2C 的最佳工具之一。

## 7.7 实验六：SPI 回环与外设事务

SPI 常见四根信号线：SCLK 时钟、MOSI 主机发出、MISO 主机接收、CS 片选。它没有统一地址机制，每个设备通常有独立 CS。SPI mode 由 CPOL/CPHA 决定采样边沿；模式错误时可能读到稳定但错误的数据。

初学时可做物理回环：选择安全引脚，把 MOSI 与 MISO 用跳线相连，发送已知字节并核对接收。下面是一段完整的总线与事务骨架；它依赖第 6 章定义的四个 SPI 配置项，任一项未配置都会在编译期失败：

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
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus_cfg, SPI_DMA_CH_AUTO));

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

使用 DMA 时，缓冲区需满足 DMA 能力、对齐和生命周期要求。事务未结束前不能释放或改写缓冲区。高频 SPI 的跳线过长、没有良好地回流路径时会出现过冲、串扰和采样错误；先从 1 MHz 开始，确认协议正确后再提速。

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

这个实验训练的是架构而不只是外设：把采样、事件解释、状态所有权和执行器输出分开。若拔掉电位器，系统应记录 ADC 异常但继续响应按键；若队列满，应有计数器反映丢失，而不是悄悄卡死。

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
- I2C：扫描地址与数据手册一致；能读取芯片 ID；拔掉模块后返回明确错误且系统不崩溃。
- SPI：回环数据逐字节一致；逻辑分析仪确认 CS、mode、频率；故意切错 mode 后能观察并解释失败。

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
