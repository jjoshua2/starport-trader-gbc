#!/usr/bin/env python3
"""Independently validate an actual-ROM audio atlas directory or ZIP."""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
from contextlib import contextmanager
import hashlib
import io
import json
import math
from pathlib import Path
import re
import wave
import zipfile

import numpy as np

THEMES = {"title", "dock", "navigation", "encounter", "quest", "victory", "retirement", "defeat"}
FORMAT = "stereo 16-bit PCM WAV, unnormalized signed 8-bit emulator samples scaled by 256"


def require(condition, message):
    if not condition:
        raise ValueError(message)


@contextmanager
def source(path):
    if path.is_dir():
        yield set(p.name for p in path.iterdir() if p.is_file()), lambda name: (path / name).read_bytes()
    else:
        with zipfile.ZipFile(path) as archive:
            names = archive.namelist()
            require(len(names) == len(set(names)), "Duplicate ZIP entries")
            yield set(names), archive.read


def dbfs(energy, count):
    return round(10 * math.log10(energy / count / (128 ** 2)), 2) if energy else None


def metrics(raw, clip, music_channels=2):
    name = clip["name"]
    with wave.open(io.BytesIO(raw), "rb") as wav:
        frames = wav.getnframes()
        require((wav.getnchannels(), wav.getsampwidth(), wav.getframerate(), wav.getcomptype()) ==
                (2, 2, 48000, "NONE"), name + ": wrong WAV format")
        require(frames == clip["sample_frames"] and frames > 0, name + ": wrong frame count")
        pcm = wav.readframes(frames)
    require(len(pcm) == frames * 4, name + ": truncated PCM")
    data = np.frombuffer(pcm, dtype="<i2").astype(np.int64).reshape(-1, 2)
    require(not (data % 256).any(), name + ": not original signed 8-bit scaled PCM")
    data //= 256
    require(data.min() >= -128 and data.max() <= 127, name + ": invalid PCM range")
    rails = int(np.count_nonzero((data == -128) | (data == 127)))
    require(rails == 0, name + ": PCM rail hit (digital headroom regression)")
    energy = (data * data).sum(axis=1)
    # Compute integer energy per independent 20-ms block, including the
    # last partial block. No normalization, filtering or channel summing.
    window = 960
    full = frames // window
    blocks = energy[:full * window].reshape(-1, window).sum(axis=1)
    active_frames = int(np.count_nonzero(blocks)) * window
    if energy[full * window:].sum():
        active_frames += frames % window
    total = int(energy.sum())
    active = bool(total)
    require(active == (name != "mute-warp"), name + ": unexpected silence or muted PCM")
    ticks = clip["active_channel_ticks"]
    require(len(ticks) == 4 and all(type(t) is int and 0 <= t <= clip["emulator_ticks"] for t in ticks),
            name + ": invalid channel tick counts")
    category = clip["category"]
    if category == "music":
        expected = [True, music_channels == 4, True, music_channels == 4]
        require(list(map(bool, ticks)) == expected, name + ": wrong music channels")
    elif category == "effect":
        require(not ticks[0] and not ticks[2] and (ticks[1] or ticks[3]), name + ": wrong effect channels")
    elif category == "control":
        require(name == "mute-warp" and not any(ticks), name + ": invalid mute control")
    else:
        require(category in ("mixed", "transition") and any(ticks), name + ": invalid category")
    return {
        "sample_rate": 48000,
        "seconds": round(frames / 48000, 4),
        "peak_dbfs": dbfs(int(np.abs(data).max()) ** 2, 1),
        "rms_dbfs": dbfs(total, frames * 2),
        "active_rms_dbfs": dbfs(total, active_frames * 2),
        "active_seconds": round(active_frames / 48000, 4),
        "rail_samples": rails,
        "rail_fraction": 0.0,
        "mean_pcm8": [round(int(v) / frames, 4) for v in data.sum(axis=0)],
    }


def verify(path, *, rom=None, commit=None, minimum=1):
    with source(path) as (names, read):
        require("manifest.json" in names and {"README.md", "listen.html"} <= names, "Incomplete atlas files")
        manifest = json.loads(read("manifest.json"))
        require(manifest["complete"] is True and not manifest["failures"] and not manifest["missing_clips"],
                "Partial or failed atlas")
        require(manifest["audio_format"] == FORMAT, "Unsupported audio format")
        require(re.fullmatch(r"[0-9a-f]{40}", manifest["source_commit"]), "Invalid source commit")
        require(re.fullmatch(r"[0-9a-f]{64}", manifest["rom_sha256"]), "Invalid ROM digest")
        require(manifest["physical_hardware_verified"] is False and manifest["human_listening_accepted"] is False,
                "Emulator atlas cannot claim physical or human acceptance")
        if commit is not None:
            require(commit == manifest["source_commit"], "Wrong source commit")
        if rom is not None:
            require(hashlib.sha256(rom.read_bytes()).hexdigest() == manifest["rom_sha256"], "Wrong ROM digest")
        # Archives predating the four-voice score reserve 2 and 4 for effects.
        music_channels = manifest.get("music_channels", 2)
        require(music_channels in (2, 4), "Unknown music channel count")
        clips = manifest["clips"]
        require(len(clips) == manifest["expected_clip_count"] and len(clips) >= minimum, "Wrong clip count")
        seen, themes, theme_hashes = set(), set(), set()
        sample_frames, peaks = 0, []
        for clip in clips:
            name = clip["name"]
            require(re.fullmatch(r"[a-z0-9]+(?:-[a-z0-9]+)*", name), "Invalid clip name")
            require(name not in seen and clip["file"] == name + ".wav", "Duplicate or invalid clip filename")
            seen.add(name)
            require(clip["scenario_verified"] is True, name + ": scenario unverified")
            raw = read(clip["file"])
            digest = hashlib.sha256(raw).hexdigest()
            require(digest == clip["sha256"], name + ": WAV checksum mismatch")
            measured = metrics(raw, clip, music_channels)
            for key, value in measured.items():
                require(clip[key] == value, f"{name}: {key} reported {clip[key]!r}, measured {value!r}")
            if clip["category"] == "music":
                themes.add(name)
                theme_hashes.add(digest)
            sample_frames += clip["sample_frames"]
            if measured["peak_dbfs"] is not None:
                peaks.append(measured["peak_dbfs"])
        require(themes == {"music-" + name for name in THEMES} and len(theme_hashes) == len(THEMES), "Missing or duplicate theme")
        require("mute-warp" in seen and next(c for c in clips if c["name"] == "mute-warp")["category"] == "control",
                "Missing master-mute control")
        require({n for n in names if n.lower().endswith(".wav")} == {n + ".wav" for n in seen}, "Extra or missing WAV")
        return {"verified": True, "source_commit": manifest["source_commit"], "rom_sha256": manifest["rom_sha256"],
                "rom_file_checked": rom is not None, "commit_checked": commit is not None, "clips": len(clips),
                "sample_frames": sample_frames, "seconds": round(sample_frames / 48000, 4),
                "peak_dbfs": max(peaks), "rail_samples": 0, "mute_pcm_exact_zero": True,
                "physical_hardware_verified": False, "human_listening_accepted": False}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("atlas", type=Path)
    parser.add_argument("--rom", type=Path)
    parser.add_argument("--commit")
    parser.add_argument("--minimum-clips", type=int, default=1)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    try:
        result = verify(args.atlas, rom=args.rom, commit=args.commit, minimum=args.minimum_clips)
    except (ValueError, TypeError, KeyError, OSError, EOFError, wave.Error, zipfile.BadZipFile) as exc:
        parser.exit(1, f"Audio atlas verification failed: {exc}\n")
    payload = json.dumps(result, indent=2) + "\n"
    if args.report:
        args.report.write_text(payload)
    print(payload, end="")


if __name__ == "__main__":
    main()
