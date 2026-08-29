#!/usr/bin/env bash
set -euo pipefail

EPUB="${1:-dist/esp32-for-software-engineers.epub}"
inventory="$(mktemp)"
listing="$(mktemp)"
trap 'rm -f "$inventory" "$listing"' EXIT

for tool in unzip zipinfo; do
  if ! command -v "$tool" >/dev/null 2>&1; then
    echo "错误：检查 EPUB 需要 ${tool}。" >&2
    exit 1
  fi
done

unzip -tq "$EPUB" >/dev/null
zipinfo -1 "$EPUB" > "$inventory"
unzip -lv "$EPUB" > "$listing"

first_entry="$(sed -n '1p' "$inventory")"
if [ "$first_entry" != "mimetype" ]; then
  echo "错误：EPUB 的第一个条目不是 mimetype。" >&2
  exit 1
fi

if ! sed -n '4p' "$listing" | grep -Eq 'Stored +20 +0% .* mimetype$'; then
  echo "错误：mimetype 条目没有按 EPUB 要求以非压缩方式存储。" >&2
  exit 1
fi

for entry in \
  META-INF/container.xml \
  EPUB/content.opf \
  EPUB/nav.xhtml \
  EPUB/toc.ncx \
  EPUB/text/cover.xhtml; do
  if ! grep -qx "$entry" "$inventory"; then
    echo "错误：EPUB 缺少 ${entry}。" >&2
    exit 1
  fi
done

media_count="$(grep -c '^EPUB/media/' "$inventory")"
if [ "$media_count" -lt 10 ]; then
  echo "错误：预期至少 10 个内嵌媒体文件，实际为 ${media_count}。" >&2
  exit 1
fi

if command -v xmllint >/dev/null 2>&1; then
  for entry in META-INF/container.xml EPUB/content.opf EPUB/nav.xhtml EPUB/toc.ncx; do
    unzip -p "$EPUB" "$entry" | xmllint --noout -
  done
fi

if command -v epubcheck >/dev/null 2>&1; then
  epubcheck "$EPUB"
else
  echo "提示：未安装 epubcheck，已完成 ZIP、清单、媒体和 XML 检查。"
fi

echo "EPUB 检查通过：${EPUB}（媒体文件 ${media_count} 个）"
