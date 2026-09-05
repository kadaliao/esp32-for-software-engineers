#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
BOOK_DIR="$ROOT_DIR/book"
IMAGE_DIR="$ROOT_DIR/assets/images"
FORMAT="${1:-epub}"
case "$FORMAT" in epub|html) ;; *) echo "用法：$0 [epub|html]" >&2; exit 1 ;; esac
DIST_DIR="${BOOK_DIST_DIR:-$ROOT_DIR/dist}"

# Pandoc honors SOURCE_DATE_EPOCH when writing EPUB metadata and archive dates.
# The default matches this edition's publication date and keeps builds reproducible.
if [ -z "${SOURCE_DATE_EPOCH:-}" ]; then
  SOURCE_DATE_EPOCH="$(python3 - "$ROOT_DIR/metadata.yaml" <<'PY'
from datetime import date, datetime, timezone
from pathlib import Path
import re
import sys
text = Path(sys.argv[1]).read_text(encoding="utf-8")
match = re.search(r"^date:\s*(\d{4}-\d{2}-\d{2})\s*$", text, re.MULTILINE)
if not match:
    sys.exit("metadata.yaml 必须有 YYYY-MM-DD 格式的 date")
day = date.fromisoformat(match.group(1))
print(int(datetime(day.year, day.month, day.day, tzinfo=timezone.utc).timestamp()))
PY
)"
fi
export SOURCE_DATE_EPOCH

if ! command -v pandoc >/dev/null 2>&1; then
  echo "错误：未找到 pandoc。请先安装 Pandoc 3.x。" >&2
  exit 1
fi

set -- "$BOOK_DIR"/*.md
if [ ! -e "$1" ]; then
  echo "错误：$BOOK_DIR 中没有 Markdown 章节。" >&2
  exit 1
fi

mkdir -p "$DIST_DIR"
DIST_DIR="$(cd "$DIST_DIR" && pwd)"
OUTPUT="$DIST_DIR/esp32-for-software-engineers.$FORMAT"
TEMP_OUTPUT="$(mktemp "$DIST_DIR/.book-$FORMAT-XXXXXX")"
trap 'rm -f "$TEMP_OUTPUT"' EXIT

cover_args=()
if [ -f "$IMAGE_DIR/cover.png" ]; then
  cover_args=(--epub-cover-image="$IMAGE_DIR/cover.png")
elif [ -f "$IMAGE_DIR/cover.jpg" ]; then
  cover_args=(--epub-cover-image="$IMAGE_DIR/cover.jpg")
else
  echo "错误：缺少 assets/images/cover.png 或 cover.jpg。" >&2
  exit 1
fi

# book/*.md 由 shell 按文件名排序展开；数字前缀就是最终章节顺序。
format_args=()
if [ "$FORMAT" = epub ]; then
  format_args=(--to=epub3 --split-level=1 ${cover_args[@]+"${cover_args[@]}"})
else
  format_args=(--to=html5 --embed-resources --css="$ROOT_DIR/scripts/html.css")
fi
cd "$ROOT_DIR"
pandoc \
  --from=markdown+smart \
  --standalone \
  --fail-if-warnings \
  --toc \
  --toc-depth=3 \
  --metadata-file="$ROOT_DIR/metadata.yaml" \
  --css="$ROOT_DIR/epub.css" \
  --resource-path="$ROOT_DIR:$BOOK_DIR:$IMAGE_DIR" \
  --lua-filter="$ROOT_DIR/scripts/book-links.lua" \
  "${format_args[@]}" \
  "$@" \
  --output="$TEMP_OUTPUT"

python3 "$SCRIPT_DIR/check-book.py" "$TEMP_OUTPUT" --format "$FORMAT" --sources "$ROOT_DIR"
mv -f "$TEMP_OUTPUT" "$OUTPUT"

size_bytes="$(wc -c < "$OUTPUT" | tr -d ' ')"
echo "已生成：$OUTPUT ($size_bytes bytes)"
