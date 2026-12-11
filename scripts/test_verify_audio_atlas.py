#!/usr/bin/env python3
"""Independent positive and negative fixtures for the offline atlas verifier."""
# SPDX-License-Identifier: GPL-2.0-or-later
import hashlib
import io
import json
import math
from pathlib import Path
import struct
import tempfile
import unittest
import wave
import zipfile

from verify_audio_atlas import verify


COMMIT = "a" * 40
ROM = b"synthetic ROM identity, not a playable cartridge"
THEMES = ("title", "dock", "navigation", "encounter", "quest", "victory", "retirement", "defeat")
FRAMES = 961


def wav_bytes(samples):
    output = io.BytesIO()
    with wave.open(output, "wb") as wav:
        wav.setnchannels(2)
        wav.setsampwidth(2)
        wav.setframerate(48000)
        wav.writeframes(b"".join(struct.pack("<hh", left * 256, right * 256)
                                 for left, right in samples))
    return output.getvalue()


def clip(name, category, level):
    # Exactly one nonzero stereo sample in the final partial 20-ms block.
    # Derive every expected measurement analytically, not from the verifier.
    samples = [(0, 0)] * 960 + [(level, -level)]
    raw = wav_bytes(samples)
    peak = round(20 * math.log10(level / 128), 2) if level else None
    rms = round(20 * math.log10(level / 128 / math.sqrt(FRAMES)), 2) if level else None
    ticks = {"music": [1, 0, 1, 0], "effect": [0, 1, 0, 0], "control": [0, 0, 0, 0]}[category]
    return raw, {
        "name": name, "file": name + ".wav", "category": category,
        "scenario_verified": True, "sha256": hashlib.sha256(raw).hexdigest(),
        "sample_frames": FRAMES, "sample_rate": 48000, "seconds": round(FRAMES / 48000, 4),
        "peak_dbfs": peak, "rms_dbfs": rms, "active_rms_dbfs": peak,
        "active_seconds": round(1 / 48000, 4) if level else 0.0,
        "rail_samples": 0, "rail_fraction": 0.0,
        "mean_pcm8": [round(level / FRAMES, 4), round(-level / FRAMES, 4)],
        "active_channel_ticks": ticks, "emulator_ticks": 2,
    }


class AtlasVerifierTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.atlas = self.root / "atlas"
        self.atlas.mkdir()
        self.rom = self.root / "candidate.gbc"
        self.rom.write_bytes(ROM)
        self.manifest = {
            "complete": True, "failures": [], "missing_clips": [],
            "source_commit": COMMIT, "rom_sha256": hashlib.sha256(ROM).hexdigest(),
            "audio_format": "stereo 16-bit PCM WAV, unnormalized signed 8-bit emulator samples scaled by 256",
            "physical_hardware_verified": False, "human_listening_accepted": False,
            "clips": [],
        }
        for i, name in enumerate(THEMES, 1):
            self.add_clip("music-" + name, "music", i)
        self.add_clip("sfx-test", "effect", 12)
        self.add_clip("mute-warp", "control", 0)
        self.manifest["expected_clip_count"] = len(self.manifest["clips"])
        for name in ("README.md", "listen.html"):
            (self.atlas / name).write_text("synthetic test fixture\n")
        self.write_manifest()

    def add_clip(self, name, category, level):
        raw, entry = clip(name, category, level)
        (self.atlas / entry["file"]).write_bytes(raw)
        self.manifest["clips"].append(entry)

    def write_manifest(self):
        (self.atlas / "manifest.json").write_text(json.dumps(self.manifest))

    def check(self, path=None, **kwargs):
        self.write_manifest()
        return verify(path or self.atlas, **kwargs)

    def reject(self, message, **kwargs):
        with self.assertRaisesRegex(ValueError, message):
            self.check(**kwargs)

    def test_directory_and_zip(self):
        expected = self.check(rom=self.rom, commit=COMMIT, minimum=10)
        self.assertEqual(expected["clips"], 10)
        self.assertEqual(expected["sample_frames"], FRAMES * 10)
        self.assertEqual(expected["peak_dbfs"], round(20 * math.log10(12 / 128), 2))
        self.assertTrue(expected["mute_pcm_exact_zero"])
        self.assertTrue(expected["rom_file_checked"] and expected["commit_checked"])
        self.assertFalse(expected["physical_hardware_verified"] or expected["human_listening_accepted"])
        archive = self.root / "atlas.zip"
        with zipfile.ZipFile(archive, "w") as out:
            for path in sorted(self.atlas.iterdir()):
                out.write(path, path.name)
        self.assertEqual(self.check(archive, rom=self.rom, commit=COMMIT, minimum=10), expected)

    def test_identity(self):
        self.reject("Wrong source commit", commit="b" * 40)
        self.rom.write_bytes(b"different")
        self.reject("Wrong ROM digest", rom=self.rom)
        self.reject("Wrong clip count", minimum=11)

    def test_partial(self):
        self.manifest["complete"] = False
        self.reject("Partial or failed atlas")

    def test_unverified_scenario(self):
        self.manifest["clips"][0]["scenario_verified"] = False
        self.reject("scenario unverified")

    def test_false_hardware_acceptance(self):
        self.manifest["physical_hardware_verified"] = True
        self.reject("cannot claim physical or human acceptance")

    def test_modified_pcm(self):
        raw = self.atlas / "music-title.wav"
        raw.write_bytes(raw.read_bytes() + b"modified")
        self.reject("WAV checksum mismatch")

    def test_false_active_rms(self):
        self.manifest["clips"][0]["active_rms_dbfs"] = 0.0
        self.reject("active_rms_dbfs reported")

    def test_rail_with_matching_hash(self):
        raw, entry = clip("sfx-test", "effect", 127)
        (self.atlas / entry["file"]).write_bytes(raw)
        self.manifest["clips"][-2] = entry
        self.reject("PCM rail hit")

    def test_audible_mute_with_matching_hash(self):
        raw, entry = clip("mute-warp", "control", 1)
        (self.atlas / entry["file"]).write_bytes(raw)
        self.manifest["clips"][-1] = entry
        self.reject("unexpected silence or muted PCM")

    def test_duplicate_theme_pcm(self):
        raw, entry = clip("music-dock", "music", 1)
        (self.atlas / entry["file"]).write_bytes(raw)
        self.manifest["clips"][1] = entry
        self.reject("Missing or duplicate theme")

    def test_extra_wav(self):
        (self.atlas / "extra.wav").write_bytes(b"extra")
        self.reject("Extra or missing WAV")

    def test_four_voice_score(self):
        self.manifest["music_channels"] = 4
        for entry in self.manifest["clips"]:
            if entry["category"] == "music":
                entry["active_channel_ticks"] = [1, 1, 1, 1]
        self.assertTrue(self.check()["verified"])
        for channel in range(4):
            with self.subTest(channel=channel):
                ticks = self.manifest["clips"][0]["active_channel_ticks"]
                ticks[channel] = 0
                self.reject("wrong music channels")
                ticks[channel] = 1

    def test_music_effect_leak(self):
        self.manifest["clips"][0]["active_channel_ticks"][1] = 1
        self.reject("wrong music channels")


if __name__ == "__main__":
    unittest.main()
