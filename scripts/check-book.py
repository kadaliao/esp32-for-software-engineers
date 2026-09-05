#!/usr/bin/env python3
"""离线检查本书 EPUB/自包含 HTML；不替代官方 W3C EPUBCheck 或阅读器测试。"""

import argparse
import base64
from collections import Counter
import hashlib
from html.parser import HTMLParser
import json
from pathlib import Path
import posixpath
import struct
import subprocess
import sys
from urllib.parse import unquote, urlsplit
import xml.etree.ElementTree as ET
import zipfile


class CheckError(Exception):
    pass


def require(condition, message):
    if not condition:
        raise CheckError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def image_type(data):
    if data.startswith(b"\x89PNG\r\n\x1a\n"):
        require(len(data) >= 45 and data[12:16] == b"IHDR", "PNG 缺少 IHDR")
        require(all(struct.unpack(">II", data[16:24])), "PNG 尺寸必须大于零")
        require(data[-12:] == b"\x00\x00\x00\x00IEND\xaeB`\x82", "PNG 缺少完整 IEND")
        return "image/png"
    if data.startswith(b"\xff\xd8\xff") and data.rstrip().endswith(b"\xff\xd9"):
        return "image/jpeg"
    if data.startswith((b"GIF87a", b"GIF89a")):
        return "image/gif"
    try:
        if ET.fromstring(data).tag == "{http://www.w3.org/2000/svg}svg":
            return "image/svg+xml"
    except ET.ParseError:
        pass
    raise CheckError("无法识别或不完整的 EPUB 图片格式（支持 PNG/JPEG/GIF/SVG）")


def source_images(root):
    """用同一个 Markdown 解析器列图，避免正则漏掉引用式、多行或转义语法。"""
    chapters = sorted((root / "book").glob("*.md"))
    require(chapters, "book/ 中没有章节")
    result = subprocess.run(
        ["pandoc", "--from=markdown+smart", "--to=json", *map(str, chapters)],
        capture_output=True, text=True, check=True,
    )
    images = []

    def walk(node):
        if isinstance(node, dict):
            if node.get("t") == "Image":
                target = urlsplit(node["c"][2][0])
                require(not target.scheme and not target.netloc, "正文插图必须使用本地资源")
                path = (root / "book" / unquote(target.path)).resolve()
                require(path.is_file(), f"Markdown 图片不存在：{path}")
                data = path.read_bytes()
                image_type(data)
                images.append(digest(data))
            for value in node.values():
                walk(value)
        elif isinstance(node, list):
            for value in node:
                walk(value)

    walk(json.loads(result.stdout))
    return Counter(images)


def check_source_images(expected, actual):
    missing = expected - actual
    require(not missing, f"源文档有 {sum(missing.values())} 处插图未完整出现在正文中（按文件 SHA-256 与引用次数比对）")


def local_target(document, href):
    url = urlsplit(href)
    if url.scheme or url.netloc:
        return None
    target = posixpath.normpath(posixpath.join(posixpath.dirname(document), unquote(url.path))) if url.path else document
    require(not target.startswith(("../", "/")), f"资源越出 EPUB：{document} → {href}")
    return target, unquote(url.fragment)


def check_epub(path, expected=None):
    with zipfile.ZipFile(path) as archive:
        entries = archive.infolist()
        names = {entry.filename for entry in entries}
        require(len(names) == len(entries), "EPUB 存在重复 ZIP 条目")
        require(entries and entries[0].filename == "mimetype", "EPUB 第一个条目必须为 mimetype")
        require(entries[0].compress_type == zipfile.ZIP_STORED, "mimetype 必须以非压缩方式存储")
        require(archive.read("mimetype") == b"application/epub+zip", "mimetype 内容错误")
        require(archive.testzip() is None, "EPUB ZIP 校验失败")

        def xml(name):
            require(name in names, f"EPUB 缺少资源：{name}")
            try:
                return ET.fromstring(archive.read(name))
            except ET.ParseError as error:
                raise CheckError(f"XML 解析失败：{name}: {error}") from error

        container = xml("META-INF/container.xml")
        roots = container.findall("{*}rootfiles/{*}rootfile")
        require(len(roots) == 1, "本书应只有一个 OPF rootfile")
        opf_path = roots[0].get("full-path", "")
        opf = xml(opf_path)
        manifest = {}
        by_path = {}
        documents = {}
        image_count = 0
        for item in opf.findall("{*}manifest/{*}item"):
            item_id = item.get("id")
            require(item_id and item_id not in manifest, "OPF manifest id 缺失或重复")
            target = local_target(opf_path, item.get("href", ""))
            require(target is not None and not target[1], "manifest 必须引用本地完整资源")
            name = target[0]
            require(name in names, f"manifest 引用不存在：{name}")
            require(name not in by_path, f"manifest 重复列出资源：{name}")
            media_type = item.get("media-type", "")
            manifest[item_id] = name
            by_path[name] = media_type
            if media_type in ("application/xhtml+xml", "application/x-dtbncx+xml", "image/svg+xml"):
                documents[name] = xml(name)
            if media_type.startswith("image/"):
                require(image_type(archive.read(name)) == media_type, f"图片实际格式与 manifest 不符：{name}")
                image_count += 1
        require(manifest, "OPF manifest 为空")
        nav_items = [item for item in opf.findall("{*}manifest/{*}item") if "nav" in item.get("properties", "").split()]
        require(len(nav_items) == 1 and nav_items[0].get("media-type") == "application/xhtml+xml", "必须有一个 XHTML 导航文档")
        spine = opf.findall("{*}spine/{*}itemref")
        require(spine, "OPF spine 为空")
        spine_documents = set()
        for item in spine:
            name = manifest.get(item.get("idref"))
            require(name and by_path[name] == "application/xhtml+xml", f"spine 目标无效：{item.get('idref')}")
            spine_documents.add(name)
        identifiers = {}
        for name, document in documents.items():
            ids = [node.get("id") for node in document.iter() if node.get("id") is not None]
            require(len(ids) == len(set(ids)), f"文档有重复锚点：{name}")
            identifiers[name] = set(ids)
        actual_images = Counter()
        links = 0
        for name, document in documents.items():
            for node in document.iter():
                tag = node.tag.rsplit("}", 1)[-1]
                if tag == "img":
                    require(node.get("alt", "").strip(), f"正文图片缺少有意义的 alt：{name}")
                    target = local_target(name, node.get("src", ""))
                    require(target is not None and target[0] in by_path, f"图片未在 EPUB 内打包：{name} → {node.get('src')}")
                    require(by_path[target[0]].startswith("image/"), f"img 目标不是图片：{target[0]}")
                    # 清单中的导航页/未进入阅读顺序的文档，不能补足正文漏图。
                    if name in spine_documents:
                        actual_images[digest(archive.read(target[0]))] += 1
                for attr in ("src", "href", "{http://www.w3.org/1999/xlink}href"):
                    if attr not in node.attrib:
                        continue
                    target = local_target(name, node.get(attr))
                    if target is None:
                        continue  # 外部链接由人工来源审核检查；离线构建不依赖网络。
                    destination, fragment = target
                    require(destination in by_path, f"内部资源/链接不存在或未列入 manifest：{name} → {node.get(attr)}")
                    if fragment:
                        require(fragment in identifiers.get(destination, set()), f"内部锚点不存在：{name} → {node.get(attr)}")
                    links += 1
        if expected is not None:
            check_source_images(expected, actual_images)
        return f"{len(documents)} 个 XML 内容文档，{image_count} 个图片资源，{sum(actual_images.values())} 处正文图片，{links} 个内部资源/链接"


class BookHTML(HTMLParser):
    def __init__(self):
        super().__init__()
        self.ids = set()
        self.links = []
        self.images = Counter()

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if "id" in attrs:
            require(attrs["id"] not in self.ids, f"HTML 重复锚点：{attrs['id']}")
            self.ids.add(attrs["id"])
        if tag == "img":
            require((attrs.get("alt") or "").strip(), "HTML 图片缺少 alt")
            uri = attrs.get("src") or ""
            require(uri.startswith("data:image/"), "HTML 图片必须内嵌，离线打开不能依赖外部文件")
            header, encoded = uri.split(",", 1)
            require(header.endswith(";base64"), "HTML 图片必须为 base64 数据")
            data = base64.b64decode(encoded, validate=True)
            require(header[5:-7] == image_type(data), "HTML 图片格式与 data URI 不符")
            self.images[digest(data)] += 1
        if tag == "a" and "href" in attrs:
            self.links.append(attrs["href"])
        if tag in ("script", "link"):
            require("src" not in attrs and "href" not in attrs, "HTML 仍依赖外部脚本或样式文件")


def check_html(path, expected=None):
    document = BookHTML()
    document.feed(path.read_text(encoding="utf-8"))
    for href in document.links:
        url = urlsplit(href)
        if not url.scheme and not url.netloc:
            require(not url.path and unquote(url.fragment) in document.ids, f"HTML 内部链接无效：{href}")
    if expected is not None:
        check_source_images(expected, document.images)
    return f"{sum(document.images.values())} 处内嵌正文图片，{len(document.ids)} 个锚点"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("book", type=Path)
    parser.add_argument("--sources", type=Path, help="与此仓库 book/*.md 的图片逐一比对")
    parser.add_argument("--format", choices=("epub", "html"))
    args = parser.parse_args()
    try:
        expected = source_images(args.sources) if args.sources else None
        checker = check_html if (args.format or args.book.suffix[1:]) == "html" else check_epub
        print(f"离线检查通过：{args.book}（{checker(args.book, expected)}）")
    except (CheckError, OSError, ValueError, KeyError, zipfile.BadZipFile, subprocess.CalledProcessError) as error:
        print(f"错误：{error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
