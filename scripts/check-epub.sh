#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
EPUB="${1:-$ROOT_DIR/dist/esp32-for-software-engineers.epub}"
python3 "$ROOT_DIR/scripts/check-book.py" "$EPUB" --sources "$ROOT_DIR"

if [ "${2:-}" = "--strict" ]; then
  if [ -z "${EPUBCHECK_JAR:-}" ] || [ ! -f "$EPUBCHECK_JAR" ]; then
    echo "错误：严格检查必须设置 EPUBCHECK_JAR，指向官方 W3C EPUBCheck 5.3.0 的 epubcheck.jar。" >&2
    echo "下载：https://github.com/w3c/epubcheck/releases/tag/v5.3.0（解压后保留 lib 目录）" >&2
    exit 1
  fi
  JAVA="${EPUBCHECK_JAVA:-java}"
  version="$("$JAVA" -jar "$EPUBCHECK_JAR" --version 2>&1)"
  if ! [[ "$version" =~ ^EPUBCheck[[:space:]]v?5\.3\.0([[:space:]]|$) ]]; then
    echo "错误：需要官方 EPUBCheck 5.3.0；实际为：$version" >&2
    exit 1
  fi
  "$JAVA" -jar "$EPUBCHECK_JAR" "$EPUB" --failonwarnings
else
  echo "以上为离线结构与内容检查，不等同于 EPUB 标准或阅读器验收；发布请运行 make check-strict。"
fi
