"""Keep the requested layout and documentation's local links usable."""

import re
import unittest
import xml.etree.ElementTree as ET
from html.parser import HTMLParser
from urllib.parse import unquote, urlsplit

from scripts.common import ROOT


class RepositoryTests(unittest.TestCase):
    def test_screenshot_layout_has_real_content(self):
        for name in ("arduino-ide", "compliance", "demo", "docs", "future", "media", "production",
                     "scripts", "src", "tools", "variants/esp32-s3"):
            with self.subTest(directory=name):
                directory = ROOT / name
                self.assertTrue(directory.is_dir())
                self.assertTrue(any(file.is_file() for file in directory.rglob("*")))
        for name in (".gitignore", "ADVANCED-IDEAS.txt", "CHANGELOG.md", "LICENSE", "README.md", "platformio.ini"):
            with self.subTest(file=name):
                self.assertGreater((ROOT / name).stat().st_size, 0)

    def test_local_markdown_links_resolve(self):
        files = list(ROOT.glob("*.md"))
        for name in ("arduino-ide", "compliance", "demo", "docs", "future", "media", "production",
                     "scripts", "tools", "variants", ".github"):
            files.extend((ROOT / name).rglob("*.md"))
        for file in files:
            # Deliberately supports the simple inline links used in these docs, not arbitrary Markdown.
            for target in re.findall(r"!?\[[^\]]*\]\(([^\s)]+)\)", file.read_text(encoding="utf-8")):
                url = urlsplit(target)
                if url.scheme or target.startswith("#"):
                    continue
                path = file.parent / unquote(url.path)
                with self.subTest(file=file.relative_to(ROOT), target=target):
                    self.assertTrue(path.exists(), f"broken local link: {target}")


    def test_full_manual_reference_layout_and_diagrams(self):
        for name in ("PARAMETERS.md", "PIN-CONFIG.txt", "PIN-MAP.md", "PINS-S3-PCF2.md",
                     "SPEC-USER-DOCUMENTATION.md", "WIRING-S3-PCF.txt", "datasheet.md", "index.html",
                     "design-code.svg", "design-system.svg", "design-workflow.svg",
                     "design-workflow.drawio", "wiring-diagram.svg", "manual/README.md"):
            with self.subTest(name=name):
                self.assertGreater((ROOT / "docs" / name).stat().st_size, 0)
        for path in [*(ROOT / "docs").glob("*.svg"), ROOT / "docs/design-workflow.drawio"]:
            self.assertIsNotNone(ET.parse(path).getroot())

    def test_static_document_index_links_are_local_and_resolve(self):
        class Links(HTMLParser):
            links = []
            def handle_starttag(self, tag, attrs):
                self.links.extend(value for name, value in attrs if name in ("href", "src"))
        parser = Links()
        parser.feed((ROOT / "docs/index.html").read_text())
        for target in parser.links:
            with self.subTest(target=target):
                self.assertFalse(urlsplit(target).scheme)
                self.assertTrue((ROOT / "docs" / unquote(urlsplit(target).path)).exists())


if __name__ == "__main__":
    unittest.main()
