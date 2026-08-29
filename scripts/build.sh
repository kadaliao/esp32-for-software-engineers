#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
BOOK_DIR="$ROOT_DIR/book"
IMAGE_DIR="$ROOT_DIR/assets/images"
DIST_DIR="$ROOT_DIR/dist"
OUTPUT="$DIST_DIR/esp32-for-software-engineers.epub"

# Pandoc honors SOURCE_DATE_EPOCH when writing EPUB metadata and archive dates.
# The default matches this edition's publication date and keeps builds reproducible.
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1787961600}"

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

cover_args=()
if [ -f "$IMAGE_DIR/cover.png" ]; then
  cover_args=(--epub-cover-image="$IMAGE_DIR/cover.png")
elif [ -f "$IMAGE_DIR/cover.jpg" ]; then
  cover_args=(--epub-cover-image="$IMAGE_DIR/cover.jpg")
fi

# book/*.md 由 shell 按文件名排序展开；数字前缀就是最终章节顺序。
pandoc \
  --from=markdown+smart \
  --to=epub3 \
  --standalone \
  --toc \
  --toc-depth=3 \
  --split-level=1 \
  --metadata-file="$ROOT_DIR/metadata.yaml" \
  --css="$ROOT_DIR/epub.css" \
  --resource-path="$ROOT_DIR:$BOOK_DIR:$IMAGE_DIR" \
  ${cover_args[@]+"${cover_args[@]}"} \
  "$@" \
  --output="$OUTPUT"

size_bytes="$(wc -c < "$OUTPUT" | tr -d ' ')"
echo "已生成：$OUTPUT ($size_bytes bytes)"
