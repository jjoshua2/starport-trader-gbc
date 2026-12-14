#!/usr/bin/env python3
"""Record original Starport Trader APU output from the shipping ROM.

Use real controller input and existing production-codec fixtures. No ROM
patches, direct APU writes, generated substitute music or normalized audio.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
from contextlib import contextmanager
import hashlib
from html import escape
import importlib.metadata
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
import traceback
import wave

import numpy as np
from pyboy import PyBoy
from emulator_defeat_test import graphical_footer, open_title_menu, open_hub_option, press, screen_lines, title_state
from emulator_interrupted_save import cartridge
from emulator_quest_offers_review import configure as configure_production_story
from emulator_encounter_actions import encounter_options, hub_state, open_orbital_quantity
from emulator_audio_test import THEMES, check_score_lengths
from emulator_crew_test import select_shipyard

NR12, NR22, NR43, NR51, NR52 = 0xFF12, 0xFF17, 0xFF22, 0xFF25, 0xFF26
MUSIC, EFFECT, BASS, NOISE, MASTER = 0x05, 0x02, 0x04, 0x08, 0x80


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def require(p, label):
    rows = screen_lines(p)
    assert label in rows, (label, rows)


def buttons(p, *keys):
    for key in keys:
        press(p, key)


def music_off(p):
    open_title_menu(p)
    press(p, "right")
    require(p, "Select: Music ON")
    press(p, "select")
    require(p, "Select: Music OFF")
    press(p, "b")


def dbfs(value):
    return round(20 * float(np.log10(value / 128)), 2) if value else None


class Atlas:
    def __init__(self, rom, planner, out, commit):
        self.bass_frames = check_score_lengths()
        self.rom = rom.resolve()
        self.planner = planner.resolve()
        self.out = out
        self.commit = commit
        self.entries = []
        self.failures = []
        self.session_number = 0
        out.mkdir(parents=True, exist_ok=True)
        assert not (out / "manifest.json").exists(), "Choose a new audio atlas directory"

    @contextmanager
    def session(self, fixture=None, boot=True):
        self.session_number += 1
        first_entry = len(self.entries)
        session_id = f"{self.session_number}: {fixture or 'fresh career'}"
        with TemporaryDirectory(prefix="starport-audio-atlas-") as tmp:
            rom = Path(tmp) / "capture.gbc"
            shutil.copyfile(self.rom, rom)
            if fixture:
                data = subprocess.check_output([str(self.planner), fixture])
                assert len(data) == 32768, (fixture, len(data))
                rom.with_suffix(".gbc.ram").write_bytes(data)
            p = PyBoy(str(rom), window="null", sound_emulated=True, sound_sample_rate=48000)
            p.set_emulation_speed(0)
            try:
                if boot:
                    p.tick(420, render=False)
                    assert title_state(p) is not None, screen_lines(p)
                try:
                    yield p
                except Exception as exc:
                    # Keep independent later scenarios runnable. A failed
                    # session is explicitly provisional, not a pass.
                    self.failures.append({"session": session_id, "error": str(exc)})
                    traceback.print_exc()
                    for entry in self.entries[first_entry:]:
                        entry["scenario_verified"] = False
                else:
                    for entry in self.entries[first_entry:]:
                        entry["scenario_verified"] = True
                for entry in self.entries[first_entry:]:
                    entry["session"] = session_id
            finally:
                p.stop(save=False)

    def record(self, p, name, frames, *, category, scenario, button=None,
               music=None, effect=None, noise=None, silence=False, hold=2):
        """Copy only valid stereo samples immediately after each emulator tick."""
        assert name not in {e["name"] for e in self.entries}
        assert p.sound.raw_buffer_format == "b"
        if category == "music":
            theme = name.removeprefix("music-")
            loop = THEMES[theme][1]
            bass_frames = 0
        before = screen_lines(p)
        chunks, active = [], [0, 0, 0, 0]
        music_seen = effect_seen = noise_seen = False
        hits, patches, starts = [], [], []
        was_playing = False
        if button:
            p.button_press(button)
        try:
            for i in range(frames):
                p.tick(1, render=False)
                if button and i == hold - 1:
                    p.button_release(button)
                data = p.sound.ndarray
                assert data.ndim == 2 and data.shape[1] == 2 and data.dtype == np.int8
                # ndarray is a view of the valid part of PyBoy's signed 8-bit
                # buffer; LCD transitions can generate short frames. Preserve
                # those samples and do not include stale buffer capacity.
                chunks.append(data.copy())
                state = p.memory[NR52]
                for ch in range(4):
                    active[ch] += bool(state & (1 << ch))
                if category == "effect":
                    if state & NOISE and (not hits or hits[-1] != p.memory[NR43]):
                        hits.append(p.memory[NR43])
                    if state & EFFECT:
                        if not was_playing:
                            starts.append(i)
                        if not patches or patches[-1] != p.memory[NR22]:
                            patches.append(p.memory[NR22])
                    was_playing = bool(state & EFFECT)
                if category == "music":
                    if i < loop and state & BASS:
                        bass_frames += 1
                    if state & EFFECT:
                        assert p.memory[NR22] == 0x23, (name, "unexpected pulse patch")
                    if state & NOISE:
                        assert p.memory[NR43] in (0x67, 0x35, 0x15, 0x24, 0x5C), (name, "unexpected drum")
                if music is not None:
                    music_seen |= bool((state & MUSIC) == MUSIC and p.memory[NR12] == music)
                if effect is not None:
                    effect_seen |= bool(state & EFFECT and p.memory[NR22] == effect)
                if noise is not None:
                    noise_seen |= bool(state & NOISE and p.memory[NR43] == noise)
                if silence:
                    assert not (state & MASTER), "Master sound unexpectedly enabled"
        finally:
            if button:
                p.button_release(button)
        if category == "music":
            assert bass_frames == self.bass_frames[theme], (theme, bass_frames, self.bass_frames[theme])
        if name == "sfx-held-scroll":
            assert len(starts) >= 5 and min(np.diff(starts)) >= 9, starts
        if name in ("sfx-shield-impact", "sfx-hull-impact", "sfx-heavy-stop", "sfx-shield-stop"):
            shot = 0x39 if name == "sfx-hull-impact" else 0x2b
            assert hits[:2] == [shot, noise], (name, hits)
            if name.endswith("-stop"):
                assert 0x54 in patches, (name, patches)
        data = np.concatenate(chunks, axis=0)
        assert len(data) > 0
        assert music is None or music_seen, (name, "expected music not observed", screen_lines(p))
        assert effect is None or effect_seen, (name, "expected pulse effect not observed", screen_lines(p))
        assert noise is None or noise_seen, (name, "expected noise effect not observed", screen_lines(p))
        if category == "music":
            assert all(active), (name, "missing music voice", active)
        if category == "effect":
            assert not active[0] and not active[2], (name, "music leaked into isolated effect", active)
            assert not (p.memory[NR52] & (EFFECT | NOISE)), (name, "effect stuck on")
        if silence:
            assert not data.any(), "Muted capture contained nonzero PCM"
        else:
            assert data.any(), (name, "silent recording")
        samples = data.astype(np.int16)
        peak = int(np.max(np.abs(samples)))
        # Whole-clip RMS includes intentional silence after short effects.
        # Also calculate an active-window RMS: contiguous 20 ms windows
        # with any nonzero PCM. Retain genuine zero crossings within each.
        squared = samples.astype(np.float64) ** 2
        rms = float(np.sqrt(np.mean(squared)))
        window = max(1, p.sound.sample_rate // 50)
        starts = np.arange(0, len(samples), window)
        energy = np.add.reduceat(squared.sum(axis=1), starts)
        counts = np.diff(np.append(starts, len(samples)))
        audible = energy > 0
        active_rms = float(np.sqrt(energy[audible].sum() / (2 * counts[audible].sum()))) if audible.any() else 0.0
        active_seconds = float(counts[audible].sum() / p.sound.sample_rate)
        rails = int(np.count_nonzero((samples == -128) | (samples == 127)))
        # WAV is signed 16-bit little endian, preserving the original 8-bit
        # amplitude on both channels. No normalization, fades or DC removal.
        pcm = (samples * 256).astype("<i2", copy=False)
        path = self.out / (name + ".wav")
        with wave.open(str(path), "wb") as wav:
            wav.setnchannels(2)
            wav.setsampwidth(2)
            wav.setframerate(p.sound.sample_rate)
            wav.writeframes(pcm.tobytes())
        with wave.open(str(path), "rb") as wav:
            assert wav.getnchannels() == 2 and wav.getsampwidth() == 2
            assert wav.getframerate() == p.sound.sample_rate and wav.getnframes() == len(data)
        entry = {
            "name": name, "file": path.name, "category": category, "scenario": scenario,
            "sample_rate": p.sound.sample_rate, "sample_frames": len(data),
            "seconds": round(len(data) / p.sound.sample_rate, 4), "emulator_ticks": frames,
            "peak_dbfs": dbfs(peak), "rms_dbfs": dbfs(rms),
            "active_rms_dbfs": dbfs(active_rms),
            "active_seconds": round(active_seconds, 4),
            "rail_samples": rails, "rail_fraction": round(rails / samples.size, 8),
            "mean_pcm8": [round(float(v), 4) for v in samples.mean(axis=0)],
            "active_channel_ticks": active, "sha256": sha(path),
            "screen_before": before, "screen_after": screen_lines(p),
        }
        self.entries.append(entry)
        print(f"{name}: {entry['seconds']:.2f}s, peak {entry['peak_dbfs']} dBFS, "
              f"RMS {entry['rms_dbfs']} dBFS, active RMS {entry['active_rms_dbfs']} dBFS, "
              f"rails {rails}, APU {active}", flush=True)
        return entry

    def theme(self, p, name, scenario):
        envelope, loop = THEMES[name]
        # Let transition effects settle, but keep the actual loop phase.
        p.tick(180, render=False)
        self.record(p, "music-" + name, loop + 60, category="music",
                    scenario=scenario, music=envelope)

    def effect(self, p, name, button, scenario, *, envelope=None, polynomial=None):
        p.tick(90, render=False)
        assert not (p.memory[NR52] & (MUSIC | EFFECT | NOISE)), (name, "previous audio still active")
        return self.record(p, "sfx-" + name, 120, category="effect", scenario=scenario,
                           button=button, effect=envelope, noise=polynomial)

    def finish(self):
        expected_music = {"music-" + name for name in THEMES}
        expected = expected_music | {"title-motif-and-entrance", "mix-continuous-combat", "mute-warp"} | {
            "sfx-" + name for name in (
                "point-down", "point-up", "ready", "compare",
                "beam", "burst", "morgan", "clearance", "fine", "bribe", "ransom",
                "skill", "strange", "training", "assignment", "clue", "failed", "jackpot",
                "pod", "switch-on", "switch-off", "moon", "retire", "singularity",
                "fuel", "repair", "ship", "track", "untrack", "hire", "dismiss",
                "salvage", "shield-stop", "heavy-stop", "held-scroll",
                "confirm", "cancel", "landing", "contact", "hull-impact",
                "bank-borrow", "bank-repay", "denied", "save",
                "real-market-buy", "real-market-sell", "real-service", "quest-reward",
                "navigation-click", "buy", "warp", "sell", "service",
                "equipment", "laser", "shield-impact", "opponent-destruction",
                "newspaper", "cargo-disposal", "manual-retreat", "pirate-surrender",
                "reactor-pass-loss", "reactor-pass-rescue",
                "reactor-orbit-loss", "reactor-orbit-rescue", "reactor-orbit-cancel-rescue",
                "reactor-warp-loss", "reactor-warp-rescue", "reactor-warp-rescue-reduced",
            )
        }
        actual = {e["name"] for e in self.entries}
        missing = sorted(expected - actual)
        unexpected = sorted(actual - expected)
        if missing or unexpected or len(actual) != len(self.entries):
            self.failures.append({"session": "atlas inventory", "error":
                f"missing={missing}, unexpected={unexpected}, duplicates={len(self.entries)-len(actual)}"})
        if len({e["sha256"] for e in self.entries if e["category"] == "music"}) != len(THEMES):
            self.failures.append({"session": "music inventory", "error": "Eight distinct theme hashes required"})
        if {p.name for p in self.out.glob("*.wav")} != {e["file"] for e in self.entries}:
            self.failures.append({"session": "WAV inventory", "error": "Extra or missing WAV files"})
        complete = not self.failures and all(e.get("scenario_verified") is True for e in self.entries)
        manifest = {
            "complete": complete, "expected_clip_count": len(expected),
            "missing_clips": missing, "failures": self.failures,
            "source_commit": self.commit, "rom_sha256": sha(self.rom),
            "emulator": "PyBoy " + importlib.metadata.version("pyboy"),
            "audio_format": "stereo 16-bit PCM WAV, unnormalized signed 8-bit emulator samples scaled by 256",
            "music_channels": 4,
            "physical_hardware_verified": False, "human_listening_accepted": False,
            "clips": self.entries,
        }
        (self.out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
        write_listening_page(self.out, manifest)
        lines = [
            "# Starport Trader — actual ROM audio atlas", "",
            "**Complete native capture**" if complete else
            "**PARTIAL DIAGNOSTIC CAPTURE — not a passing audio atlas.**",
            f"Captured {len(self.entries)} of {len(expected)} planned clips.", "",
            f"Source: {self.commit}", f"ROM SHA-256: {manifest['rom_sha256']}", "",
            "Extract the complete artifact ZIP, then open [listen.html](listen.html) in your browser.",
            "The page uses only the local WAVs; no internet, external scripts or normalization.",
            "Listen at the same player volume. Each music clip spans at least one",
            "complete loop, starting at the actual current phase. Effects include real controller input",
            "and redraw timing; the drill is explicitly a simulation. No audio normalization.",
            "Peak/RMS are relative to the emulator PCM range. Active RMS excludes completely silent",
            "20 ms windows, so short effects can be compared without their trailing silence.",
            "Rail hits are a screening signal, not proof of physical speaker clipping.",
            "Human listening and Chromatic verification remain open.", "",
            "| Clip | Scenario | Session verified | Seconds | Peak dBFS | RMS dBFS | Active RMS dBFS | Rail samples |",
            "| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |",
        ]
        for e in self.entries:
            peak = e["peak_dbfs"] if e["peak_dbfs"] is not None else "silence"
            rms = e["rms_dbfs"] if e["rms_dbfs"] is not None else "silence"
            active_rms = e["active_rms_dbfs"] if e["active_rms_dbfs"] is not None else "silence"
            verified = "yes" if e.get("scenario_verified") else "incomplete"
            lines.append(f"| [{e['name']}]({e['file']}) | {e['scenario']} | {verified} | {e['seconds']:.2f} | "
                         f"{peak} | {rms} | {active_rms} | {e['rail_samples']} |")
        if self.failures:
            lines.extend(["", "## Capture failures", ""])
            for failure in self.failures:
                lines.append(f"- {failure['session']}: {failure['error']}")
        (self.out / "README.md").write_text("\n".join(lines) + "\n")
        if not complete:
            raise AssertionError(f"PARTIAL audio atlas: {len(self.entries)}/{len(expected)} clips; "
                                 f"{len(self.failures)} failures; see manifest.json")
        print(f"PASS: captured {len(self.entries)} actual-ROM clips, including all eight music scenes", flush=True)


def write_listening_page(out, manifest):
    """A self-contained offline player using relative WAV links."""
    categories = (
        ("music", "Background music"),
        ("transition", "Title and transitions"),
        ("mixed", "Music and effects together"),
        ("effect", "Isolated sound effects"),
        ("control", "Mute control"),
    )
    lines = [
        '<!doctype html><html lang="en"><head><meta charset="utf-8">',
        '<meta name="viewport" content="width=device-width, initial-scale=1">',
        '<title>Starport Trader — Audio review</title>',
        '<style>',
        ':root{color-scheme:dark;background:#101723;color:#e6edf5;font:16px/1.55 system-ui,sans-serif}',
        'body{max-width:1000px;margin:0 auto;padding:24px} h1,h2,h3{line-height:1.2}',
        'h1{font-size:2rem} h2{margin-top:2rem;border-bottom:1px solid #465366;padding-bottom:8px}',
        'h3{font-size:1.05rem;margin:0 0 8px} a{color:#a5dcff}',
        '.clips{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,300px),1fr));gap:12px}',
        'article{padding:14px;border:1px solid #3c495a;border-radius:10px;background:#1a2432}',
        'audio{width:100%;margin-top:10px} .meta{font-size:.85rem;color:#becddd}',
        'code{overflow-wrap:anywhere} dl{display:grid;grid-template-columns:1fr auto;gap:4px 12px}',
        'dt,dd{margin:0} dd{font-variant-numeric:tabular-nums} .rail{color:#ffd08c}',
        '</style></head><body>',
        '<h1>Starport Trader audio review</h1>',
        '<p><strong>Complete native capture.</strong></p>' if manifest["complete"] else
        '<p class="rail"><strong>PARTIAL DIAGNOSTIC CAPTURE.</strong> '
        'Some scenarios failed. Only listen for debugging; this is not a passing atlas.</p>',
        '<p>Actual Game Boy Color ROM recordings. Keep the player volume the same for comparisons; '
        'the audio has not been normalized. Extract the whole ZIP before opening this page.</p>',
        '<p class="meta">Commit <code>' + escape(manifest["source_commit"]) + '</code><br>ROM SHA-256 <code>'
        + escape(manifest["rom_sha256"]) + '</code><br>' + escape(manifest["emulator"]) + '</p>',
        '<p><a href="manifest.json">Clip hashes and full diagnostics</a> · <a href="README.md">Text index</a></p>',
    ]

    def fmt(value):
        return "silent" if value is None else f"{value:.1f} dBFS"

    for category, heading in categories:
        lines.append("<h2>" + escape(heading) + '</h2><div class="clips">')
        for entry in manifest["clips"]:
            if entry["category"] != category:
                continue
            name = escape(entry["name"])
            file = escape(entry["file"], quote=True)
            assert Path(entry["file"]).name == entry["file"] and (out / entry["file"]).is_file()
            rails = entry["rail_samples"]
            lines.extend([
                '<article><h3>' + name + '</h3>',
                '<div class="meta">' + escape(entry["scenario"]) + '</div>',
                '<div class="rail">Incomplete scenario; not verified.</div>' if not entry.get("scenario_verified") else '',
                '<audio controls preload="none" aria-label="' + name + '" src="' + file + '">'
                '<a href="' + file + '">Download WAV</a></audio>',
                '<dl><dt>Duration</dt><dd>' + f'{entry["seconds"]:.2f} s</dd>',
                '<dt>Peak</dt><dd>' + fmt(entry["peak_dbfs"]) + '</dd>',
                '<dt>Whole-clip RMS</dt><dd>' + fmt(entry["rms_dbfs"]) + '</dd>',
                '<dt>Active RMS</dt><dd>' + fmt(entry["active_rms_dbfs"]) + '</dd>',
                '<dt>Rail samples</dt><dd class="' + ('rail' if rails else '') + '">' + str(rails) + '</dd></dl>',
                '<a href="' + file + '" download>Download original WAV</a></article>',
            ])
        lines.append('</div>')
    lines.extend([
        '<p class="meta">Active RMS ignores wholly silent 20 ms windows. Rail samples flag possible '
        'digital saturation, not measured hardware clipping. Human and physical Chromatic acceptance remain open.</p>',
        # Avoid overlapping clips if a listener starts another one. Native
        # audio controls remain functional without JavaScript.
        '<script>document.addEventListener("play",e=>{if(e.target.tagName==="AUDIO")'
        'document.querySelectorAll("audio").forEach(a=>{if(a!==e.target)a.pause()})},true)</script>',
        '</body></html>',
    ])
    (out / "listen.html").write_text("\n".join(lines) + "\n", encoding="utf-8")


def capture_music(atlas):
    with atlas.session(boot=False) as p:
        for _ in range(420):
            p.tick(1, render=False)
            if p.memory[NR51] == 0xFF:
                break
        else:
            raise AssertionError("APU did not initialize")
        atlas.record(p, "title-motif-and-entrance", 180, category="transition",
                     scenario="Cold boot after APU initialization", effect=0x62)
        assert title_state(p) == "empty"
        atlas.theme(p, "title", "Cold title screen")
        press(p, "start", settle=6000)
        require(p, "Credits: 1000")
        atlas.theme(p, "dock", "New career landed at the spaceport")
        open_hub_option(p, "GALAXY MAP")
        atlas.theme(p, "navigation", "Actual galaxy chart")
    with atlas.session("--continuous-attack") as p:
        press(p, "a", settle=1200)
        require(p, "Battle round: 0")
        atlas.theme(p, "encounter", "Resume prepared hostile encounter")
        atlas.record(p, "mix-continuous-combat", 150, category="mixed",
                     scenario="Real automatic combat with encounter music", button="select",
                     music=THEMES["encounter"][0], noise=0x2B)
        assert "Battle round: 0" not in screen_lines(p)
    with atlas.session("--powercut-moon") as p:
        press(p, "a", settle=1200)
        buttons(p, "select", "a")
        require(p, "YOUR MOON")
        atlas.theme(p, "quest", "Prepared Utopia claim dialogue")
        press(p, "a", settle=1200)
        require(p, "MOON CLAIMED")
        atlas.theme(p, "victory", "Actual moon victory committed by A")
    for name, fixture, label in (
        ("retirement", "--ending-retired", "CAREER COMPLETE"),
        ("defeat", "--ending-defeated", "SHIP DESTROYED"),
    ):
        with atlas.session(fixture) as p:
            press(p, "a", settle=1200)
            require(p, label)
            atlas.theme(p, name, "Resume production-codec " + name + " result")


def focus_encounter_option(p, name):
    """Move to a displayed option without executing the recorded action."""
    for _ in range(5):
        options = encounter_options(p)
        names = [option[0] for option in options]
        assert name in names, (name, names, screen_lines(p))
        selected = [option[1] for option in options].index(True)
        target = names.index(name)
        if selected == target:
            return
        press(p, "down" if target > selected else "up")
    raise AssertionError(("encounter option not focused", name, screen_lines(p)))


def capture_reactor_outcomes(atlas):
    # Prepared initial voyage states; every final action runs through
    # the normal controller and real game rules, not an injected ending.
    for name, fixture, action, rescue, reduced in (
        ("pass-loss", "--enc-action-meltdown-pass", "pass", False, False),
        ("pass-rescue", "--enc-action-meltdown-pass-pod", "pass", True, False),
        ("orbit-loss", "--enc-action-meltdown-buy", "buy", False, False),
        ("orbit-rescue", "--enc-action-meltdown-buy-pod", "buy", True, False),
        ("orbit-cancel-rescue", "--enc-action-meltdown-buy-pod", "cancel", True, False),
        ("warp-loss", "--audio-meltdown-quiet", "warp", False, False),
        ("warp-rescue", "--audio-meltdown-quiet-pod", "warp", True, False),
        ("warp-rescue-reduced", "--audio-meltdown-quiet-pod", "warp", True, True),
    ):
        with atlas.session(fixture) as p:
            music_off(p)
            if reduced:
                press(p, "right")
                require(p, "Reduced motion: OFF")
                press(p, "a")
                require(p, "Reduced motion: ON")
                press(p, "b")
            press(p, "a", settle=1200)
            before = cartridge(p)
            button = "a"
            if action == "warp":
                open_hub_option(p, "GALAXY MAP")
                press(p, "a")
                require(p, "MELTDOWN THIS WARP!")
            elif action == "pass":
                require(p, "SPACE ENCOUNTER")
                focus_encounter_option(p, "PASS")
            else:
                assert open_orbital_quantity(p) == ("BUY", 30, "Water")
                if action == "cancel":
                    button = "b"
            p.tick(90, render=False)
            atlas.record(p, "sfx-reactor-" + name, 240, category="effect",
                         scenario="Committed reactor meltdown: " + name,
                         button=button, effect=0x56 if rescue else None,
                         noise=None if rescue else 0x75)
            committed = cartridge(p)
            assert committed[:8192] != before[:8192] and committed[8192:] == before[8192:]
            if rescue:
                assert any(row.startswith("Flea ") for row in screen_lines(p)), screen_lines(p)
                press(p, "select")
                require(p, "Reactor melted down")
            else:
                require(p, "SHIP DESTROYED")


def capture_arrivals(atlas):
    for name, fixture in (("landing", "--autosave-quiet-voyage"), ("contact", "--audio-first-contact")):
        with atlas.session(fixture) as p:
            music_off(p)
            press(p, "a", settle=1200)
            open_hub_option(p, "GALAXY MAP")
            if name == "landing":
                atlas.effect(p, "confirm", "a", "Open warp confirmation", envelope=0x52)
                assert any(row.startswith("Target:") for row in screen_lines(p))
                atlas.effect(p, "cancel", "b", "Return to galaxy chart", envelope=0x32)
                require(p, "GALAXY MAP SEL: View")
            press(p, "a")
            # The approach itself is 48 ticks. Record through the checkpoint
            # and the destination cue, which has a distinct patch from warp.
            atlas.record(p, "sfx-" + name, 240, category="effect",
                         scenario="Real warp through " + name, button="a",
                         effect=0x44 if name == "landing" else 0x43,
                         noise=0x64 if name == "landing" else None)
            if name == "landing":
                assert hub_state(p) is not None, screen_lines(p)
            else:
                require(p, "SPACE ENCOUNTER")


def capture_context(atlas):
    with atlas.session("--quick-service") as p:
        music_off(p)
        press(p, "a", settle=1200)
        open_hub_option(p, "SERVICE SHIP")
        buttons(p, "up", "up")
        atlas.effect(p, "fuel", "a", "Fill tank only", polynomial=0x52)
        require(p, "Fuel: 14/14")
        require(p, "Hull: 80/100")
        press(p, "down")
        atlas.effect(p, "repair", "a", "Repair with remaining credits", polynomial=0x3A)
        require(p, "Hull: 95/100")
        require(p, "Credits: 0")
    with atlas.session("--dock-upgrade") as p:
        music_off(p)
        press(p, "a", settle=1200)
        open_hub_option(p, "SHIPYARD")
        select_shipyard(p, "BUY SHIP")
        atlas.effect(p, "compare", "select", "Compare ships in the showroom", envelope=0x23)
        require(p, "Select: Showroom")
        press(p,"select")
        for _ in range(7):
            if screen_lines(p)[1] == "Termite":
                break
            press(p, "down")
        press(p, "a")
        require(p, "A: Confirm B: Cancel")
        atlas.effect(p, "ship", "a", "Trade Gnat for Termite", polynomial=0x63)
        require(p, "Termite SHIPYARD")
    with atlas.session("--quest-navigator") as p:
        music_off(p)
        press(p, "a", settle=1200)
        before = cartridge(p)
        buttons(p, "select", "right")
        atlas.effect(p, "track", "a", "Lock navigation onto Utopia", envelope=0x43)
        assert screen_lines(p)[5].endswith("TRACKED")
        atlas.effect(p, "untrack", "a", "Clear navigation target", envelope=0x32)
        assert screen_lines(p)[1].endswith("Nav:All")
        assert before == cartridge(p)
    with atlas.session("--named-crew") as p:
        music_off(p)
        press(p, "a", settle=1200)
        buttons(p, "select", "left")
        atlas.effect(p, "hire", "a", "Welcome Alyssa aboard", envelope=0x43)
        require(p, "Berths: 1/1")
        buttons(p, "down", "a")
        require(p, "Confirm dismissal?")
        atlas.effect(p, "dismiss", "a", "Confirm crew departure", envelope=0x33)
        require(p, "Berths: 0/1")
    with atlas.session("--continuous-wreck") as p:
        music_off(p)
        press(p, "a", settle=1200)
        buttons(p, "a", "down")
        require(p, "> SALVAGE HOLD")
        atlas.effect(p, "salvage", "a", "Recover cargo from a wreck", polynomial=0x49)
        assert hub_state(p) is not None, screen_lines(p)
    for kind, reason, noise in (("shield", "SHIELDS DOWN", 0x19), ("heavy", "HEAVY HIT", 0x45)):
        with atlas.session("--continuous-" + kind + "-stop") as p:
            music_off(p)
            press(p, "a", settle=1200)
            atlas.effect(p, kind + "-stop", "select", "Auto pause after " + reason.lower(),
                         polynomial=noise, envelope=0x54)
            require(p, "PAUSED: " + reason)
    with atlas.session("--market-local-event") as p:
        music_off(p)
        press(p, "a", settle=1200)
        open_hub_option(p, "MARKET")
        p.tick(90, render=False)
        before = cartridge(p)
        atlas.record(p, "sfx-held-scroll", 150, category="effect", button="down", hold=120,
                     effect=0x31, scenario="Hold Down through accelerated market scrolling")
        assert before == cartridge(p)


def capture_details(atlas):
    with atlas.session() as p:
        music_off(p)
        press(p,"select")
        require(p,"NEW COMMANDER")
        before=cartridge(p)
        atlas.effect(p,"point-down","left","Free a Pilot point",envelope=0x32)
        require(p,"Spend 1 more point")
        buttons(p,"left","down")
        atlas.effect(p,"point-up","right","Assign a Fighter point",envelope=0x32)
        require(p,"Spend 1 more point")
        atlas.effect(p,"ready","right","All 20 points assigned",envelope=0x43)
        require(p,"20/20 points ready")
        assert before==cartridge(p)
    # Record actual decisions. The open bottle must not give away the outcome.
    initial = None
    for variant, name, result in (("good", "skill", "Skill tonic taken"),
                                  ("old", "strange", "Strange tonic taken")):
        with atlas.session("--campaign-tonic-" + variant) as p:
            music_off(p)
            press(p, "a", settle=1200)
            press(p, "down")
            require(p, "> DRINK TONIC")
            if initial is None:
                initial = screen_lines(p)
            assert screen_lines(p) == initial
            atlas.effect(p, name, "a", result, envelope=0x44 if variant == "good" else 0x32)
            require(p, result)
    with atlas.session("--campaign-ahab") as p:
        music_off(p)
        press(p, "a", settle=1200)
        press(p, "down")
        require(p, "> MEET CAPTAIN")
        press(p, "a")
        assert graphical_footer(p) == "A: Meet B: Cancel", screen_lines(p)
        atlas.effect(p, "training", "a", "Captain Ahab teaches a skill", envelope=0x44)
        assert hub_state(p) is not None, screen_lines(p)
    for fixture, name, menu, result, patch in (
        ("inspect", "clearance", "ALLOW INSPECTION", "Inspection cleared", 0x45),
        ("bribe-poor", "fine", "ALLOW INSPECTION", "Cargo confiscated", 0x55),
        ("bribe", "bribe", "OFFER BRIBE", "Patrol let you pass", 0x35),
        ("blackmail", "ransom", "PAY RANSOM", "Ransom paid/owed", 0x55),
    ):
        with atlas.session("--enc-action-" + fixture) as p:
            music_off(p)
            press(p, "a", settle=1200)
            focus_encounter_option(p, menu)
            # Isolate the outcome cue from the initial confirmation sound.
            if name == "fine":
                press(p, "a")
                rows = screen_lines(p)
                assert rows[11] == "Fine 250 cr", rows
                assert graphical_footer(p) == "A: Inspect B: Cancel", rows
            elif name in ("bribe", "ransom"):
                press(p, "a")
                action = "Bribe" if name == "bribe" else "Pay"
                assert graphical_footer(p) == f"A: {action} B: Cancel", screen_lines(p)
            atlas.effect(p, name, "a", result, envelope=patch)
            require(p, result)
    for variant, name, noise in (("beam", "beam", 0x39), ("military", "burst", 0x3B),
                                 ("morgan", "morgan", 0x47)):
        with atlas.session("--continuous-style-" + variant) as p:
            music_off(p)
            press(p, "a", settle=1200)
            require(p, "Battle round: 0")
            atlas.effect(p, name, "a", variant.title() + " volley and impact", polynomial=noise)
            require(p, "Battle round: 1")
    for fixture, name, patch in (
        ("monster-offer", "assignment", 0x45), ("monster-reward", "quest-reward", 0x63),
        ("dragonfly-clue", "clue", 0x34), ("experiment-failed", "failed", 0x55),
    ):
        with atlas.session("--campaign-" + fixture) as p:
            music_off(p)
            press(p, "a", settle=1200)
            buttons(p, "select", "a")
            atlas.effect(p, name, "a", "Quest event " + fixture, envelope=patch)
            require(p, "Event completed")
    with atlas.session("--campaign-experiment-reward") as p:
        music_off(p)
        press(p, "a", settle=1200)
        buttons(p, "select", "a", "a", "b", "b")
        open_hub_option(p, "GALAXY MAP")
        buttons(p, "select", "down", "a")
        require(p, "Use singularity?")
        atlas.record(p, "sfx-singularity", 240, button="a", category="effect",
                     scenario="Use the singularity after stopping the experiment", noise=0x58)
    with atlas.session("--ship-quote-clean") as p:
        music_off(p)
        press(p, "a", settle=1200)
        open_hub_option(p, "BANK")
        press(p, "right")
        require(p, "SHIP COVERAGE")
        atlas.effect(p, "pod", "a", "Install escape pod", polynomial=0x4B)
        require(p, "Escape pod: READY")
        for state, status in (("on", "ACTIVE"), ("off", "OFF")):
            atlas.effect(p, "switch-" + state, "a", "Insurance " + state, envelope=0x34)
            require(p, "Policy: " + status)
    with atlas.session("--powercut-moon") as p:
        music_off(p)
        press(p, "a", settle=1200)
        buttons(p, "select", "a")
        require(p, "YOUR MOON")
        atlas.effect(p, "moon", "a", "Claim a moon at Utopia", envelope=0x56)
        # The fixed two-second audio capture can end during descent.
        # Let the victory screen settle without recording more sound.
        p.tick(120, render=False)
        require(p, "MOON CLAIMED")
    with atlas.session("--market-local-event") as p:
        music_off(p)
        press(p, "a", settle=1200)
        open_hub_option(p, "CAREER")
        press(p, "a")
        require(p, "CONFIRM RETIREMENT")
        atlas.effect(p, "retire", "a", "Retirement sign-off", envelope=0x45)
        p.tick(120, render=False)  # Let the skippable harbor settle.
        require(p, "CAREER COMPLETE")


def capture_effects(atlas):
    with atlas.session() as p:
        music_off(p)
        press(p, "start", settle=6000)
        require(p, "Credits: 1000")
        open_hub_option(p, "BANK")
        atlas.effect(p, "bank-borrow", "a", "Real 500-credit loan", envelope=0x42)
        assert any(row.startswith("Debt:") and row.endswith("500") for row in screen_lines(p))
        atlas.effect(p, "bank-repay", "select", "Real loan repayment", envelope=0x43)
        assert any(row.startswith("Debt:") and row.endswith("0") for row in screen_lines(p))
        atlas.effect(p, "denied", "select", "Repayment refused with zero debt", envelope=0x61)
        press(p, "b")
        atlas.effect(p, "save", "start", "Actual manual port save", envelope=0x46)
    # Use real game transactions in addition to the deterministic drill.
    # The established market fixture has a legal quote of 2/1 for water
    # and 20 units in stock. The one-unit purchase and sale change the
    # actual cargo hold and stock, never an injected UI state.
    with atlas.session("--market-local-event") as p:
        music_off(p)
        press(p, "a", settle=1200)
        open_hub_option(p, "MARKET")
        rows = screen_lines(p)
        assert rows[4].split()[-2:] == ["2", "20"], rows
        press(p, "a")
        atlas.effect(p, "real-market-buy", "a", "Committed real market purchase of one Water", envelope=0x53)
        assert screen_lines(p)[4].split()[-1] == "19", screen_lines(p)
        press(p, "right")
        assert screen_lines(p)[4].split()[-1] == "1", screen_lines(p)
        press(p, "a")
        atlas.effect(p, "real-market-sell", "a", "Committed real market sale of one Water", envelope=0x52)
        assert screen_lines(p)[4].split()[-1] == "0", screen_lines(p)
    with atlas.session("--quick-service") as p:
        music_off(p)
        press(p, "a", settle=1200)
        open_hub_option(p, "SERVICE SHIP")
        require(p, "Total: 25 cr")
        atlas.effect(p, "real-service", "a", "Actual affordable combined fuel and repair", polynomial=0x3B)
        assert screen_lines(p)[4:7] == ["Credits: 0", "Fuel: 14/14", "Hull: 95/100"], screen_lines(p)
    # Actual uncommon outcomes, isolated from random travel length by the
    # same production-codec fixtures already used by the gameplay tests.
    with atlas.session("--news-browse") as p:
        music_off(p)
        press(p, "a", settle=1200)
        buttons(p, "select", "select")
        require(p, "LOCAL EDITION")
        require(p, "THE GALAXY IN PRINT")
        require(p, "A: Buy B: Cancel")
        atlas.effect(p, "newspaper", "a", "Actual manual newspaper purchase", polynomial=0x12)
        require(p, "HEADLINE 1")
    with atlas.session("--market-unquoted-good") as p:
        music_off(p)
        press(p, "a", settle=1200)
        open_hub_option(p, "MARKET")
        buttons(p, "right", "up")
        rows = screen_lines(p)
        assert rows[13].startswith(">") and rows[13].split()[-1] == "1", rows
        credits = int(rows[2].split(":")[-1])
        press(p, "select")
        require(p, "Dump: Robots")
        atlas.effect(p, "cargo-disposal", "a", "Paid disposal of an unquoted commodity", polynomial=0x54)
        rows = screen_lines(p)
        assert rows[13].split()[-1] == "0" and int(rows[2].split(":")[-1]) == credits - 15, rows
    with atlas.session("--continuous-flee") as p:
        music_off(p)
        press(p, "a", settle=1200)
        require(p, "Battle round: 0")
        focus_encounter_option(p, "FLEE")
        atlas.effect(p, "manual-retreat", "a", "Actual manual retreat attempt", polynomial=0x65)
        require(p, "Battle round: 1")
        require(p, "> FLEE")
    with atlas.session("--enc-action-surrender") as p:
        music_off(p)
        press(p, "a", settle=1200)
        require(p, "PIRATE SHIP")
        focus_encounter_option(p, "SURRENDER CARGO")
        press(p, "a")
        assert graphical_footer(p) == "A: Surrender B: Cancel", screen_lines(p)
        atlas.effect(p, "pirate-surrender", "a", "Actual cargo surrender to a pirate", envelope=0x54)
        require(p, "Cargo surrendered")
        assert hub_state(p) == (1000, 0), screen_lines(p)
    with atlas.session("--campaign-lottery") as p:
        music_off(p)
        press(p, "a", settle=1200)
        require(p, "Credits: 1000")
        buttons(p, "select", "a")
        require(p, "LOTTERY WINNER")
        atlas.effect(p, "jackpot", "a", "Actual lottery event reward", envelope=0x63)
        require(p, "Event completed")
        buttons(p, "b", "b")
        require(p, "Credits: 2000")
    with atlas.session() as p:
        music_off(p)
        press(p, "right")
        require(p, "Select: Music OFF")
        before = cartridge(p)
        press(p, "down")
        atlas.effect(p, "navigation-click", "left", "Flight Academy menu navigation", envelope=0x31)
        press(p, "a")
        atlas.effect(p, "buy", "a", "Flight Academy simulated cargo buy", envelope=0x53)
        buttons(p, "right", "a")
        atlas.effect(p, "warp", "a", "Flight Academy simulated warp", polynomial=0x55)
        require(p, "TRAINING PORT B")
        buttons(p, "left", "right", "a")
        atlas.effect(p, "sell", "a", "Flight Academy simulated cargo sale", envelope=0x52)
        require(p, "SERVICE SHIP")
        atlas.effect(p, "service", "a", "Flight Academy simulated fuel and repair", polynomial=0x3B)
        buttons(p, "a", "a")
        atlas.effect(p, "equipment", "a", "Flight Academy simulated laser fitting", polynomial=0x2A)
        require(p, "PRACTICE CONTACT")
        atlas.effect(p, "laser", "a", "Flight Academy simulated attack", polynomial=0x2B)
        require(p, "AUTO PAUSED")
        assert cartridge(p) == before, "Practice recording changed a career"
    for name, fixture, polynomial, label in (
        ("hull-impact", "--continuous-style-wear", 0x45, "Battle round: 1"),
        ("shield-impact", "--continuous-shield-only", 0x19, "Battle round: 1"),
        ("opponent-destruction", "--continuous-wreck", 0x66, "Opponent defeated"),
    ):
        with atlas.session(fixture) as p:
            music_off(p)
            press(p, "a", settle=1200)
            require(p, "Battle round: 0")
            atlas.effect(p, name, "a", "Real committed encounter round from " + fixture,
                         polynomial=polynomial)
            require(p, label)
    with atlas.session() as p:
        open_title_menu(p)
        press(p, "b")
        press(p, "right")
        press(p, "down")
        buttons(p, "left", "a", "a", "right", "a")
        atlas.record(p, "mute-warp", 120, category="control",
                     scenario="Flight Academy warp with master sound disabled",
                     button="a", silence=True)
        require(p, "TRAINING PORT B")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--commit", required=True)
    args = parser.parse_args()
    # The default production ROM contains all ten batches of native
    # illustrated quest dialogues. Use the exact same expected decoder
    # configuration as emulator_production_quests.py; never infer labels
    # from an arbitrary map or disable the actual tile/art assertions.
    configure_production_story(10, True)
    atlas = Atlas(args.rom, args.planner, args.output, args.commit)
    try:
        capture_music(atlas)
        capture_arrivals(atlas)
        capture_context(atlas)
        capture_details(atlas)
        capture_effects(atlas)
        capture_reactor_outcomes(atlas)
    except Exception as exc:
        atlas.failures.append({"session": "capture setup", "error": str(exc)})
        traceback.print_exc()
    atlas.finish()


if __name__ == "__main__":
    main()
