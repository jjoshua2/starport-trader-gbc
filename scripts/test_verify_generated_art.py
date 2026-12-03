#!/usr/bin/env python3
"""Regression tests for generated-art checkout portability and isolation."""
# SPDX-License-Identifier: GPL-2.0-or-later
from contextlib import redirect_stdout
import io
from pathlib import Path
import tempfile
import unittest

from verify_generated_art import verify


class GeneratedArtVerification(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        (self.root / "src").mkdir()
        (self.root / "scripts").mkdir()
        self.header = self.root / "src" / "fixture.h"
        self.lf = b"/* scripts/generate_fixture_tiles.py */\n#define PIXEL 42\n"
        self.crlf = self.lf.replace(b"\n", b"\r\n")
        self.header.write_bytes(self.crlf)

    def generator(self, data, extra=""):
        (self.root / "scripts" / "generate_fixture_tiles.py").write_bytes(
            ("from pathlib import Path\n"
             f"Path('src/fixture.h').write_bytes({data!r})\n" + extra).encode("ascii"))

    def run_verify(self):
        with redirect_stdout(io.StringIO()):
            verify(self.root)

    def test_lf_and_crlf_checkout(self):
        for checkout in (self.lf, self.crlf):
            for generated in (self.lf, self.crlf):
                with self.subTest(checkout=checkout, generated=generated):
                    self.header.write_bytes(checkout)
                    self.generator(generated)
                    self.run_verify()
                    self.assertEqual(self.header.read_bytes(), checkout)

    def test_content_changes_are_detected(self):
        for data in (self.lf.replace(b"42", b"43"), self.lf.rstrip(b"\n"),
                     self.lf.replace(b"\n", b"\r")):
            with self.subTest(data=data):
                self.generator(data)
                with self.assertRaisesRegex(ValueError, "changed=.*fixture.h"):
                    self.run_verify()
                self.assertEqual(self.header.read_bytes(), self.crlf)

    def test_unrelated_file_is_byte_exact(self):
        other = self.root / "src" / "ordinary.c"
        other.write_bytes(b"int value;\r\n")
        self.generator(self.lf, "Path('src/ordinary.c').write_bytes(b'int value;\\n')\n")
        with self.assertRaisesRegex(ValueError, "changed=.*ordinary.c"):
            self.run_verify()
        self.assertEqual(other.read_bytes(), b"int value;\r\n")

    def test_other_generators_output_is_byte_exact(self):
        other = self.root / "src" / "other.h"
        data = b"/* scripts/generate_other_tiles.py */\r\n"
        other.write_bytes(data)
        (self.root / "scripts" / "generate_other_tiles.py").write_bytes(
            f"from pathlib import Path\nPath('src/other.h').write_bytes({data!r})\n".encode("ascii"))
        lf = data.replace(b"\r\n", b"\n")
        self.generator(self.lf, f"Path('src/other.h').write_bytes({lf!r})\n")
        with self.assertRaisesRegex(ValueError, "changed=.*other.h"):
            self.run_verify()
        self.assertEqual(other.read_bytes(), data)

    def test_generator_without_tiles_suffix(self):
        self.generator(self.lf)
        header = self.root / "src" / "label_font.h"
        data = b"/* scripts/generate_label_font.py */\n#define WIDTH 6\n"
        header.write_bytes(data)
        generator = self.root / "scripts" / "generate_label_font.py"
        generator.write_text(f"from pathlib import Path\nPath('src/label_font.h').write_bytes({data!r})\n")
        self.run_verify()
        header.write_bytes(data.replace(b"6", b"7"))
        with self.assertRaisesRegex(ValueError, "changed=.*label_font.h"):
            self.run_verify()
        generator.unlink()
        with self.assertRaisesRegex(ValueError, "missing generator generate_label_font.py"):
            self.run_verify()

    def test_missing_and_extra_files_are_detected(self):
        self.generator(self.lf, "Path('src/fixture.h').unlink()\n")
        with self.assertRaisesRegex(ValueError, "missing=.*fixture.h"):
            self.run_verify()
        self.generator(self.lf, "Path('src/extra.h').write_bytes(b'extra')\n")
        with self.assertRaisesRegex(ValueError, "extra=.*extra.h"):
            self.run_verify()


if __name__ == "__main__":
    unittest.main()
