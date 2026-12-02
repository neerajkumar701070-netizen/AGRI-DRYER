"""Keep the requested layout and documentation's local links usable."""

import re
import unittest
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


if __name__ == "__main__":
    unittest.main()
