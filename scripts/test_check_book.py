"""用真正损坏的最小书籍验证检查器拒绝缺图、错图、断链和坏 XML。"""
import base64
from collections import Counter
import importlib.util
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
import zipfile

spec = importlib.util.spec_from_file_location("check_book", Path(__file__).with_name("check-book.py"))
check = importlib.util.module_from_spec(spec)
spec.loader.exec_module(check)
PNG = base64.b64decode("iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8/x8AAwMCAO+j2ioAAAAASUVORK5CYII=")
EXPECTED = Counter({check.digest(PNG): 1})


class ContentChecks(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.body = '<html xmlns="http://www.w3.org/1999/xhtml"><body><h1 id="概念">概念</h1><img src="image.png" alt="闭合回路"/><a href="nav.xhtml#toc">目录</a></body></html>'
        self.items = {
            "mimetype": b"application/epub+zip",
            "META-INF/container.xml": b'<container xmlns="urn:oasis:names:tc:opendocument:xmlns:container"><rootfiles><rootfile full-path="EPUB/book.opf"/></rootfiles></container>',
            "EPUB/book.opf": b'<package xmlns="http://www.idpf.org/2007/opf"><manifest><item id="chapter" href="chapter.xhtml" media-type="application/xhtml+xml"/><item id="nav" href="nav.xhtml" media-type="application/xhtml+xml" properties="nav"/><item id="image" href="image.png" media-type="image/png"/></manifest><spine><itemref idref="chapter"/></spine></package>',
            "EPUB/chapter.xhtml": self.body.encode(),
            "EPUB/nav.xhtml": '<html xmlns="http://www.w3.org/1999/xhtml"><body><nav id="toc"><a href="chapter.xhtml#%E6%A6%82%E5%BF%B5">概念</a></nav></body></html>'.encode(),
            "EPUB/image.png": PNG,
        }

    def epub(self):
        path = self.root / "fixture.epub"
        with zipfile.ZipFile(path, "w") as archive:
            for name, data in self.items.items():
                archive.writestr(name, data, compress_type=zipfile.ZIP_STORED if name == "mimetype" else zipfile.ZIP_DEFLATED)
        return path

    def test_valid_image_and_cross_document_encoded_anchor(self):
        check.check_epub(self.epub(), EXPECTED)

    def test_missing_packaged_image(self):
        del self.items["EPUB/image.png"]
        with self.assertRaisesRegex(check.CheckError, "manifest 引用不存在"):
            check.check_epub(self.epub(), EXPECTED)

    def test_wrong_media_format_even_with_correct_count(self):
        self.items["EPUB/image.png"] = b"This is not a PNG"
        with self.assertRaisesRegex(check.CheckError, "图片格式"):
            check.check_epub(self.epub(), EXPECTED)

    def test_missing_body_image_even_when_resource_is_present(self):
        self.items["EPUB/chapter.xhtml"] = self.body.replace('<img src="image.png" alt="闭合回路"/>', "").encode()
        with self.assertRaisesRegex(check.CheckError, "插图未完整出现在正文"):
            check.check_epub(self.epub(), EXPECTED)

    def test_image_only_in_navigation_does_not_count_as_body(self):
        image = '<img src="image.png" alt="闭合回路"/>'
        self.items["EPUB/chapter.xhtml"] = self.body.replace(image, "").encode()
        self.items["EPUB/nav.xhtml"] = self.items["EPUB/nav.xhtml"].replace(b"</body>", image.encode() + b"</body>")
        with self.assertRaisesRegex(check.CheckError, "插图未完整出现在正文"):
            check.check_epub(self.epub(), EXPECTED)

    def test_image_only_in_non_spine_document_does_not_count_as_body(self):
        self.items["EPUB/chapter.xhtml"] = self.body.replace('<img src="image.png" alt="闭合回路"/>', "").encode()
        self.items["EPUB/unused.xhtml"] = self.body.encode()
        self.items["EPUB/book.opf"] = self.items["EPUB/book.opf"].replace(
            b"</manifest>", b'<item id="unused" href="unused.xhtml" media-type="application/xhtml+xml"/></manifest>'
        )
        with self.assertRaisesRegex(check.CheckError, "插图未完整出现在正文"):
            check.check_epub(self.epub(), EXPECTED)

    def test_missing_alt(self):
        self.items["EPUB/chapter.xhtml"] = self.body.replace(' alt="闭合回路"', "").encode()
        with self.assertRaisesRegex(check.CheckError, "alt"):
            check.check_epub(self.epub(), EXPECTED)

    def test_broken_chapter_anchor(self):
        self.items["EPUB/chapter.xhtml"] = self.body.replace("#toc", "#missing").encode()
        with self.assertRaisesRegex(check.CheckError, "内部锚点不存在"):
            check.check_epub(self.epub(), EXPECTED)

    def test_broken_xhtml(self):
        self.items["EPUB/chapter.xhtml"] = self.body.replace("</body>", "").encode()
        with self.assertRaisesRegex(check.CheckError, "XML 解析失败"):
            check.check_epub(self.epub(), EXPECTED)

    def test_missing_spine_target(self):
        self.items["EPUB/book.opf"] = self.items["EPUB/book.opf"].replace(b'idref="chapter"', b'idref="missing"')
        with self.assertRaisesRegex(check.CheckError, "spine 目标无效"):
            check.check_epub(self.epub(), EXPECTED)

    def test_html_requires_embedded_images(self):
        path = self.root / "fixture.html"
        path.write_text(self.body, encoding="utf-8")
        with self.assertRaisesRegex(check.CheckError, "HTML 图片必须内嵌"):
            check.check_html(path, EXPECTED)

    def test_html_source_image_and_anchor(self):
        path = self.root / "fixture.html"
        html = self.body.replace("image.png", "data:image/png;base64," + base64.b64encode(PNG).decode()).replace("nav.xhtml#toc", "#概念")
        path.write_text(html, encoding="utf-8")
        check.check_html(path, EXPECTED)

    def test_failed_build_preserves_previous_edition(self):
        source_scripts = Path(__file__).resolve().parent
        shutil.copytree(source_scripts, self.root / "scripts", ignore=shutil.ignore_patterns("__pycache__"))
        (self.root / "book").mkdir()
        (self.root / "assets/images").mkdir(parents=True)
        (self.root / "dist").mkdir()
        (self.root / "assets/images/cover.png").write_bytes(PNG)
        (self.root / "epub.css").write_text("body { color: black; }", encoding="utf-8")
        (self.root / "metadata.yaml").write_text("title: Fixture\nlanguage: en\ndate: 2026-09-05\n", encoding="utf-8")
        (self.root / "book/01.md").write_text("# Chapter\n\n![Missing image](../assets/images/missing.png)\n", encoding="utf-8")
        output = self.root / "dist/esp32-for-software-engineers.epub"
        output.write_bytes(b"previous edition must survive")
        result = subprocess.run(["bash", str(self.root / "scripts/build.sh")], cwd=self.root, capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(output.read_bytes(), b"previous edition must survive")
        self.assertEqual(list((self.root / "dist").glob(".book-*")), [])

    def test_markdown_chapter_links_become_internal_html_links(self):
        (self.root / "book").mkdir()
        first = self.root / "book/01.md"
        second = self.root / "book/02.md"
        first.write_text("# First\n\n[Next](02.md) / [Detail](02.md#detail)\n", encoding="utf-8")
        second.write_text("# Second\n\n## Detail\n", encoding="utf-8")
        lua_filter = Path(__file__).resolve().with_name("book-links.lua")
        result = subprocess.run(["pandoc", "--from=markdown+smart", "--to=html5", f"--lua-filter={lua_filter}", str(first), str(second)], cwd=self.root, capture_output=True, text=True, check=True)
        self.assertIn('href="#second"', result.stdout)
        self.assertIn('href="#detail"', result.stdout)
        self.assertNotIn('href="02.md', result.stdout)


if __name__ == "__main__":
    unittest.main()
