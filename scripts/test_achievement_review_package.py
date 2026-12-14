#!/usr/bin/env python3
"""Host-side positive and negative review-package metadata checks (no emulator)."""
from binascii import crc_hqx
import json
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
import zipfile

from package_achievement_review import REQUIRED, check_profile, package, save_budget, sha
from verify_release_package import GAME_ROM
from inspect_sram import BANK, HEADER


class PackageTest(unittest.TestCase):
    def setUp(self):
        rom = bytearray(4 * 1024 * 1024)
        rom[0x148] = 7
        self.rom = bytes(rom)
        self.digest = sha(self.rom)
        self.config = "\n".join(("-DST_ACHIEVEMENT_REVIEW", "-DST_ACHIEVEMENT_SAVE_LAB",
                                  "-DST_ALWAYS_DOUBLE_SPEED", "-Wm-yo256"))
        self.noi = "\n".join(f"DEF _{name} 0x{bank:02X}4000" for bank, name in enumerate(sorted(REQUIRED), 1))

    def test_full_review_profile(self):
        self.assertEqual(set(check_profile(self.rom, self.digest, self.config, self.noi)), REQUIRED)

    def test_reject_changed_or_wrong_rom(self):
        with self.assertRaisesRegex(ValueError, "changed"):
            check_profile(self.rom, "0" * 64, self.config, self.noi)
        short = self.rom[:2 * 1024 * 1024]
        with self.assertRaisesRegex(ValueError, "4 MiB"):
            check_profile(short, sha(short), self.config, self.noi)

    def test_reject_wrong_clock_or_profile(self):
        for flag in ("-DST_ALWAYS_DOUBLE_SPEED", "-DST_ACHIEVEMENT_REVIEW", "-DST_ACHIEVEMENT_SAVE_LAB"):
            with self.subTest(flag=flag), self.assertRaisesRegex(ValueError, "configuration"):
                check_profile(self.rom, self.digest, self.config.replace(flag, ""), self.noi)
        with self.assertRaisesRegex(ValueError, "configuration"):
            check_profile(self.rom, self.digest, self.config+"\n-DST_FORCE_NORMAL_SPEED", self.noi)

    def test_reject_missing_or_invalid_symbols(self):
        with self.assertRaisesRegex(ValueError, "missing"):
            check_profile(self.rom, self.digest, self.config, "\n".join(self.noi.splitlines()[1:]))
        with self.assertRaisesRegex(ValueError, "outside"):
            check_profile(self.rom, self.digest, self.config, self.noi.replace("0x014000", "0x018000"))
        with self.assertRaisesRegex(ValueError, "Duplicate"):
            check_profile(self.rom, self.digest, self.config, self.noi+"\n"+self.noi)

    @staticmethod
    def record(schema, length, sequence):
        payload = bytes(length-HEADER)
        header = b"STG1" + schema.to_bytes(2, "little") + len(payload).to_bytes(2, "little") + sequence.to_bytes(4, "little")
        return header + crc_hqx(header[4:]+payload, 0xffff).to_bytes(2, "little") + payload

    def sram(self, schema=0xaa1b, stride=3200):
        raw = bytearray(4 * BANK)
        raw[:2*stride] = self.record(schema, stride, 1) + self.record(schema, stride, 2)
        return raw

    def test_budget_from_two_crc_records(self):
        result = save_budget(self.sram(), 0xaa1b)
        self.assertEqual(result["record_bytes"], 3200)
        self.assertEqual(result["unallocated_bytes_per_bank_excluding_three_reserved"], BANK-3-6400)

    def test_reject_incompatible_or_torn_save(self):
        with self.assertRaisesRegex(ValueError, "schema"):
            save_budget(self.sram(19), 0xaa1b)
        with self.assertRaisesRegex(ValueError, "schema"):
            save_budget(self.sram(0xaa1a), 0xaa1b)
        raw = self.sram()
        raw[3200+HEADER] ^= 1
        with self.assertRaisesRegex(ValueError, "CRC-valid"):
            save_budget(raw, 0xaa1b)
        with self.assertRaisesRegex(ValueError, "real saved career"):
            save_budget(bytes(4*BANK), 0xaa1b)


    def test_package_contents_and_atomic_failure(self):
        # A synthetic structural fixture exercises the real packaging path;
        # it is not a playable ROM or a substitute for native CI.
        with tempfile.TemporaryDirectory(prefix="review-package-test-") as tmp:
            root = Path(tmp)
            old = Path.cwd()
            os.chdir(root)
            try:
                def git(*args):
                    return subprocess.check_output(["git", *args], stderr=subprocess.STDOUT)
                git("init", "-q")
                git("config", "user.name", "Fixture")
                git("config", "user.email", "fixture@example.invalid")
                (root / "src").mkdir()
                (root / "src/save_codec.h").write_text("#define ST_SAVE_VERSION 0xaa1bu\n")
                (root / "LICENSE").write_text("Fixture license text\n")
                git("add", "src", "LICENSE")
                git("commit", "-qm", "synthetic source fixture")
                commit = git("rev-parse", "HEAD").decode().strip()
                data = bytearray(self.rom)
                data[0x104:0x134] = bytes.fromhex(
                    "ce ed 66 66 cc 0d 00 0b 03 73 00 83 00 0c 00 0d 00 08 11 1f 88 89 00 0e dc cc 6e e6 dd dd d9 99 bb bb 67 63 6e 0e ec cc dd dc 99 9f bb b9 33 3e")
                data[0x143], data[0x147], data[0x149] = 0xc0, 0x1b, 3
                data[0x14d] = (-sum(data[0x134:0x14d])-25) % 256
                data[0x14e:0x150] = (sum(data) % 65536).to_bytes(2, "big")
                rom = root / "review.gbc"
                rom.write_bytes(data)
                rom.with_suffix(".noi").write_text(self.noi)
                (root / "review.gbc.build-config").write_text(self.config)
                def area(name, start, size):
                    return f"{name} {start:08X} {size:08X} = {size}. bytes (REL,CON)\n"
                sections = "".join(area(name, 0x200+32*i, 32) for i, name in enumerate(
                    ("_CODE", "_HOME", "_INITIALIZER", "_GSINIT", "_GSFINAL")))
                sections += "".join(area(f"_CODE_{bank}", (bank << 16)+0x4000, 32) for bank in range(1,16))
                rom.with_suffix(".map").write_text(sections)
                ram = root / "private.ram"
                ram.write_bytes(self.sram())
                output = root / "output"
                from PIL import Image
                from write_acceptance_record import review_identity
                captures = root / "achievement-ui"
                captures.mkdir()
                for name in ("mastery", "sector", "accord", "broadside", "integrated-menu", "integrated-trade-unlock", "legacy-contract-offer",
                             "legacy-contract-paid", "legacy-lifetime", "ng-challenge-ranking",
                             "ng-impossible-plus-ranking", "ng-result-restored"):
                    Image.new("RGB", (160, 144)).save(captures / (name + ".png"))
                # Wrong tested digest must leave no output at all.
                with self.assertRaisesRegex(ValueError, "changed"):
                    package(rom, "0"*64, ram, output, captures)
                self.assertFalse(output.exists())
                package(rom, sha(data), ram, output, captures)
                self.assertEqual({p.name for p in output.iterdir()}, {
                    GAME_ROM, "source.zip", "LICENSE", "source-commit.txt", "SHA256SUMS",
                    "STATUS.txt", "review-build.json", "rom-bank-budget.json"})
                self.assertEqual((output / GAME_ROM).read_bytes(), data)
                manifest = json.loads((output / "review-build.json").read_text())
                self.assertEqual(manifest["source_commit"], commit)
                for suffix in (".map", ".noi", ".gbc.build-config"):
                    (root / ("starport-trader-preview" + suffix)).write_bytes(
                        (root / ("review" + suffix)).read_bytes())
                self.assertEqual(review_identity(output, root, commit)["native_screenshots"], 12)
                with self.assertRaisesRegex(ValueError, "commit mismatch"):
                    review_identity(output, root, "b"*40)
                shot = captures / "legacy-lifetime.png"
                shot.write_bytes(b"corrupted")
                with self.assertRaisesRegex(ValueError, "digest mismatch"):
                    review_identity(output, root, commit)
                shot.unlink()
                with self.assertRaisesRegex(ValueError, "Missing native"):
                    review_identity(output, root, commit)
                self.assertFalse(manifest["hardware_verified"])
                self.assertEqual(manifest["save_budget"]["schema"], 0xaa1b)
                with zipfile.ZipFile(output / "source.zip") as archive:
                    self.assertEqual(archive.comment.decode(), commit)
                    self.assertFalse(any(name.endswith(".ram") for name in archive.namelist()))
                with self.assertRaisesRegex(ValueError, "already exists"):
                    package(rom, sha(data), ram, output, captures)
            finally:
                os.chdir(old)


if __name__ == "__main__":
    unittest.main()
