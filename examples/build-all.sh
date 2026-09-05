#!/usr/bin/env bash
set -euo pipefail

# 仅配置和编译，绝不调用 flash、monitor、串口或板卡探测。
examples_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if ! command -v idf.py >/dev/null 2>&1; then
    printf '请先加载 ESP-IDF 6.0.2 的 export.sh。\n' >&2
    exit 1
fi
if ! idf.py --version | grep -Eq 'ESP-IDF v6\.0\.2($|[- ])'; then
    printf '本批示例要求 ESP-IDF 6.0.2；请切换工具链后重试。\n' >&2
    exit 1
fi

if [[ $# -gt 1 ]]; then
    printf '用法：bash examples/build-all.sh [独立构建目录]\n' >&2
    exit 2
fi
build_root="${1:-$(mktemp -d "${TMPDIR:-/tmp}/esp32-guide-labs.XXXXXX")}"
mkdir -p "$build_root"
build_root="$(cd "$build_root" && pwd)"
printf '仅编译；日志与配置保存在：%s\n' "$build_root"

"${CC:-cc}" -std=c11 -Wall -Wextra -Werror "$examples_dir/02-button/test_debounce.c" \
    -o "$build_root/test-debounce"
"$build_root/test-debounce"

for project in 00-hello 01-gpio-led 02-button 03-pwm 04-adc 05-i2c-scan 06-spi-loopback; do
    output="$build_root/$project"
    mkdir -p "$output"
    # 数字只用于编译 API，绝非任何开发板的推荐接线；启动即返回保护由源码提供。
    {
        if [[ "$project" != 00-hello ]]; then
            printf '%s\n' 'CONFIG_LAB_COMPILE_ONLY=y'
        fi
        case "$project" in
            01-gpio-led|03-pwm) printf '%s\n' 'CONFIG_LAB_LED_GPIO=1' ;;
            02-button) printf '%s\n' 'CONFIG_LAB_BUTTON_GPIO=1' ;;
            04-adc) printf '%s\n' 'CONFIG_LAB_ADC_CHANNEL=0' ;;
            05-i2c-scan) printf '%s\n' 'CONFIG_LAB_I2C_SDA_GPIO=1' 'CONFIG_LAB_I2C_SCL_GPIO=2' ;;
            06-spi-loopback) printf '%s\n' 'CONFIG_LAB_SPI_MOSI_GPIO=1' 'CONFIG_LAB_SPI_MISO_GPIO=2' \
                'CONFIG_LAB_SPI_SCLK_GPIO=3' 'CONFIG_LAB_SPI_CS_GPIO=4' ;;
        esac
    } > "$output/compile-only.defaults"
    # defaults 不覆盖已有 sdkconfig；重建专用构建区的配置，确保仅编译保护始终打开。
    cp "$output/compile-only.defaults" "$output/sdkconfig"
    printf '构建 %s ...\n' "$project"
    if idf.py -C "$examples_dir/$project" -B "$output/build" \
        -D "SDKCONFIG=$output/sdkconfig" \
        -D "SDKCONFIG_DEFAULTS=$examples_dir/$project/sdkconfig.defaults;$output/compile-only.defaults" \
        build > "$output/build.log" 2>&1; then
        printf '通过：%s\n' "$project"
    else
        tail -n 65 "$output/build.log" >&2
        printf '失败：%s；完整日志：%s\n' "$project" "$output/build.log" >&2
        exit 1
    fi
done
printf '消抖逻辑测试和 7 个工程编译通过。此结果不代表烧录、接线、外设或实机行为已验证。\n'
