#!/usr/bin/env python3
"""Exercise the real Makefile host cache in a disposable source tree."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
FLAGS = "-std=c99 -O2 -Wall -Wextra -Werror -Isrc"
TARGETS = (
    "build/test_ui_input",              # shared-object link
    "build/test_audio_score",           # direct compile
    "build/obj/tests/career_route.o",
    "build/obj/tests/test_career.o",
)
OUTPUTS = TARGETS + ("build/obj/tests/test_ui_input.o",)


def check_cache(compiler):
    with tempfile.TemporaryDirectory(prefix="starport-host-cache-") as tmp:
        root = Path(tmp)
        shutil.copy2(ROOT / "Makefile", root)
        for directory in ("src", "tests"):
            shutil.copytree(ROOT / directory, root / directory)
        (root / "scripts").mkdir()
        shutil.copy2(ROOT / "scripts/quest_scene_sources.mk", root / "scripts")

        # Isolate nested make from inherited jobserver/command-line settings.
        env = os.environ.copy()
        for key in ("MAKEFLAGS", "MFLAGS", "MAKEOVERRIDES", "MAKELEVEL", "GNUMAKEFLAGS"):
            env.pop(key, None)

        def build(cc=compiler, flags=FLAGS, targets=TARGETS, fails=False):
            cmd = ["make", "-j4", "-k", "CC=" + cc, "CFLAGS=" + flags, *targets]
            result = subprocess.run(cmd, cwd=root, env=env, text=True,
                                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            if fails:
                assert result.returncode != 0 and cc in result.stdout, result.stdout
            else:
                assert result.returncode == 0, result.stdout
            return result.stdout

        def timestamps():
            return {name: (root / name).stat().st_mtime_ns for name in OUTPUTS}

        def rebuilt(before, after, names=OUTPUTS):
            for name in names:
                assert after[name] > before[name], "stale output: " + name

        build()
        original = timestamps()
        build()
        assert timestamps() == original, "unchanged build recompiled"

        instrumented = FLAGS + " -g -fsanitize=undefined"
        build(flags=instrumented)
        instrumented_times = timestamps()
        rebuilt(original, instrumented_times)
        build(flags=instrumented)
        assert timestamps() == instrumented_times, "unchanged instrumented build recompiled"

        # Both shared and directly compiled executable paths must attempt
        # the new compiler rather than returning a false successful build.
        missing = str(root / "missing-compiler")
        log = build(cc=missing, flags=instrumented, fails=True)
        assert "test_ui_input.c" in log and "test_audio_score.c" in log, log

        build()
        recovered = timestamps()
        rebuilt(instrumented_times, recovered)
        build()
        assert timestamps() == recovered, "unchanged recovered build recompiled"

        header = root / "tests/career_route.h"
        with header.open("a", encoding="utf-8") as f:
            f.write("\n/* host-cache regression: harmless header edit */\n")
        build()
        updated = timestamps()
        rebuilt(recovered, updated, TARGETS[2:])
        build()
        assert timestamps() == updated, "unchanged header recompiled"

        print("PASS: host compiler, sanitizer flags, test headers and incremental builds")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default="cc")
    check_cache(parser.parse_args().cc)
