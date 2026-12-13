#!/usr/bin/env python3
"""Exercise the real host Makefile with small, executable C fixtures.

The fixture keeps the existing shared-object and standalone target recipes,
but replaces the game sources in a temporary tree. No compiler-cache layout
or stamp contents are assumed: executable output, UBSan, and output mtimes
show whether the requested sources and configuration were actually used.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
import hashlib
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile
import unittest


REPO = Path(__file__).resolve().parent.parent
MAKEFILE = REPO / "Makefile"
CC = os.environ.get("CC", "cc")
BASE_FLAGS = "-std=c99 -O0 -Wall -Wextra -Werror -Isrc -DHOST_BUILD_FLAG=11"
OPT_FLAGS = BASE_FLAGS.replace("-O0", "-O2")
VALUE_FLAGS = OPT_FLAGS.replace("HOST_BUILD_FLAG=11", "HOST_BUILD_FLAG=22")
SANITIZER_FLAGS = (VALUE_FLAGS + " -g -fsanitize=undefined"
                   " -fno-sanitize-recover=all -fno-omit-frame-pointer")

TARGETS = {
    "build/test_career": ("main_career", "original_market", "map_projection",
                          "quest_targets", "career_route"),
    "build/test_live_profiles": ("main_profiles", "original_market", "map_projection",
                                 "quest_targets", "career_route"),
    "build/test_audio_score": ("main_audio", "audio"),
    "build/test_achievement_ui": ("main_achievement", "achievement_ui",
                                  "achievement_skin", "achievement_badges"),
}
SHARED_TARGETS = ("build/test_career", "build/test_live_profiles")
HEADERS = {
    "tests/fixture_values.h": 31,
    "tests/career_route.h": 37,
    "tests/audio_host/gb/fixture_values.h": 41,
    "src/achievement_ui.h": 43,
    "src/achievement_skin.h": 47,
    "src/achievement_catalog.def": 53,
}
COMPONENT_HEADERS = {
    "original_market": "tests/fixture_values.h",
    "map_projection": "tests/fixture_values.h",
    "quest_targets": "tests/fixture_values.h",
    "career_route": "tests/career_route.h",
    "main_career": "tests/career_route.h",
    "main_profiles": "tests/career_route.h",
    "audio": "tests/audio_host/gb/fixture_values.h",
    "main_audio": "tests/audio_host/gb/fixture_values.h",
    "achievement_ui": "src/achievement_catalog.def",
    "achievement_badges": "src/achievement_catalog.def",
    "achievement_skin": "src/achievement_skin.h",
    "main_achievement": "src/achievement_ui.h",
}


def component_source(name):
    """Expose each translation unit's inputs and a real sanitizer probe."""
    return f"""
#include <limits.h>
#ifndef HOST_BUILD_FLAG
#define HOST_BUILD_FLAG 0
#endif
#ifndef HOST_BUILD_CC
#define HOST_BUILD_CC 0
#endif
#ifdef __OPTIMIZE__
#define HOST_BUILD_OPTIMIZED 1
#else
#define HOST_BUILD_OPTIMIZED 0
#endif
int {name}_value(unsigned field) {{
    const int values[] = {{HOST_BUILD_HEADER, HOST_BUILD_FLAG,
                           HOST_BUILD_OPTIMIZED, HOST_BUILD_CC}};
    return values[field];
}}
int {name}_overflow(void) {{
    volatile int value = INT_MAX;
    return value + 1;
}}
"""


def main_source(components):
    declarations = "".join(
        f"int {name}_value(unsigned);\nint {name}_overflow(void);\n"
        for name in components[1:])
    probes = "".join(
        f'    if (argc == 2 && strcmp(argv[1], "{name}") == 0) '
        f'return {name}_overflow();\n' for name in components)
    output = "".join(
        f'    printf("{name} %d %d %d %d\\n", {name}_value(0), '
        f'{name}_value(1), {name}_value(2), {name}_value(3));\n'
        for name in components)
    return ("#include <stdio.h>\n#include <string.h>\n" + declarations
            + component_source(components[0])
            + "int main(int argc, char **argv) {\n" + probes + output
            + "    return argc == 1 ? 0 : 2;\n}\n")


class HostBuildDependencies(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="starport-host-dependencies-")
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.env = os.environ.copy()
        # These tests start independent make processes, not recursive jobs in
        # the caller's jobserver or command-line variable overrides.
        for name in ("MAKEFLAGS", "MFLAGS", "MAKELEVEL", "MAKEOVERRIDES", "MAKEFILES"):
            self.env.pop(name, None)
        self.env["UBSAN_OPTIONS"] = "halt_on_error=1:print_stacktrace=0"
        self.header_values = HEADERS.copy()
        self.write("Makefile", MAKEFILE.read_text(encoding="utf-8"))
        for fragment in (REPO / "scripts").glob("*.mk"):
            self.write("scripts/" + fragment.name, fragment.read_text(encoding="utf-8"))
        for path, value in self.header_values.items():
            self.write_header(path, value)
        for path in ("src/audio.h", "src/audio_score.h", "src/achievement_catalog.h"):
            self.write(path, "/* Empty fixture prerequisite. */\n")
        self.write("tests/audio_host/gb/gb.h", '#include "fixture_values.h"\n')

        sources = {
            "src/original_market.c": "original_market",
            "src/map_projection.c": "map_projection",
            "src/quest_targets.c": "quest_targets",
            "tests/career_route.c": "career_route",
            "src/achievement_ui.c": "achievement_ui",
            "src/achievement_skin.c": "achievement_skin",
            "src/achievement_badges.c": "achievement_badges",
        }
        for path, component in sources.items():
            include = os.path.relpath(COMPONENT_HEADERS[component], str(Path(path).parent))
            self.write(path, f'#include "{include}"\n' + component_source(component))
        self.write("src/audio.c", '#include <gb/gb.h>\n' + component_source("audio"))
        mains = {
            "tests/test_career.c": "build/test_career",
            "tests/test_live_profiles.c": "build/test_live_profiles",
            "tests/test_audio_score.c": "build/test_audio_score",
            "tests/test_achievement_ui.c": "build/test_achievement_ui",
        }
        for path, target in mains.items():
            if target == "build/test_audio_score":
                include = "../src/audio.c"
            else:
                include = os.path.relpath(COMPONENT_HEADERS[TARGETS[target][0]], "tests")
            self.write(path, f'#include "{include}"\n' + main_source(TARGETS[target]))
        self.build()
        self.assert_values()

    def write(self, path, content):
        destination = self.root / path
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_text(content, encoding="utf-8")

    def write_header(self, path, value):
        self.header_values[path] = value
        self.write(path, f"#define HOST_BUILD_HEADER {value}\n")

    def build(self, flags=BASE_FLAGS, cc=None, targets=None, success=True):
        command = ["make", "--no-print-directory", "-j4", f"CC={CC if cc is None else cc}",
                   f"CFLAGS={flags}", "PROFILE_SOURCES=src/original_market.c",
                   *(TARGETS if targets is None else targets)]
        result = subprocess.run(command, cwd=self.root, env=self.env, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=60)
        diagnostic = f"{shlex.join(command)}\n{result.stdout}"
        if success:
            self.assertEqual(result.returncode, 0, diagnostic)
        else:
            self.assertNotEqual(result.returncode, 0,
                                "A cached target concealed an invalid compiler:\n" + diagnostic)
        return result

    def assert_values(self, flag=11, optimized=0, compiler=0):
        for target, components in TARGETS.items():
            result = subprocess.run([str(self.root / target)], cwd=self.root, env=self.env,
                                    text=True, capture_output=True, timeout=10)
            self.assertEqual(result.returncode, 0, f"{target}: {result.stdout}\n{result.stderr}")
            expected = "".join(
                f"{component} {self.header_values[COMPONENT_HEADERS[component]]} "
                f"{flag} {optimized} {compiler}\n" for component in components)
            self.assertEqual(result.stdout, expected, f"Stale compiled inputs in {target}")

    def snapshot(self):
        # Include objects and dependency outputs, independent of their directory
        # layout. Exclude cache metadata that a configuration check may inspect.
        paths = {self.root / target for target in TARGETS}
        paths.update(path for path in (self.root / "build").rglob("*")
                     if path.suffix in (".o", ".d"))
        return {str(path.relative_to(self.root)):
                (path.stat().st_mtime_ns, hashlib.sha256(path.read_bytes()).hexdigest())
                for path in sorted(paths)}

    def assert_noop(self, flags=BASE_FLAGS, cc=None):
        before = self.snapshot()
        self.build(flags=flags, cc=cc)
        self.assertEqual(self.snapshot(), before, "Unchanged make -j rebuilt host outputs")

    def assert_rebuilt(self, before, targets=TARGETS):
        after = self.snapshot()
        for target in targets:
            self.assertNotEqual(before[target], after[target], f"{target} was not rebuilt")

    def test_invalid_compiler_cannot_reuse_successful_outputs(self):
        missing = str(self.root / "compiler-that-does-not-exist")
        for target in TARGETS:
            with self.subTest(target=target):
                self.build(cc=missing, targets=[target], success=False)
        self.build()
        self.assert_values()
        self.assert_noop()

    def test_flags_compiler_and_returning_configurations(self):
        for flags, value in ((OPT_FLAGS, 11), (VALUE_FLAGS, 22)):
            with self.subTest(flags=flags):
                before = self.snapshot()
                self.build(flags=flags)
                self.assert_rebuilt(before)
                self.assert_values(flag=value, optimized=1)
                self.assert_noop(flags=flags)

        # This changes only sanitizer/debug flags, so numerical macro output
        # alone cannot prove fresh compilation. Probe every translation unit.
        before = self.snapshot()
        self.build(flags=SANITIZER_FLAGS)
        self.assert_rebuilt(before)
        self.assert_values(flag=22, optimized=1)
        seen = set()
        for target, components in TARGETS.items():
            for component in components:
                if component in seen:
                    continue
                seen.add(component)
                result = subprocess.run([str(self.root / target), component], cwd=self.root,
                                        env=self.env, text=True, capture_output=True, timeout=10)
                self.assertNotEqual(result.returncode, 0, f"Missing UBSan in {component}")
                self.assertIn("signed integer overflow", result.stderr,
                              f"Missing UBSan in {component}: {result.stdout}\n{result.stderr}")
        self.assert_noop(flags=SANITIZER_FLAGS)

        before = self.snapshot()
        self.build()
        self.assert_rebuilt(before)
        self.assert_values()
        self.assert_noop()

        # A valid compiler command change must also invalidate both recipe
        # types. The driver receives this macro through CC, not CFLAGS.
        changed_cc = CC + " -DHOST_BUILD_CC=7"
        before = self.snapshot()
        self.build(cc=changed_cc)
        self.assert_rebuilt(before)
        self.assert_values(compiler=7)
        self.assert_noop(cc=changed_cc)
        before = self.snapshot()
        self.build()
        self.assert_rebuilt(before)
        self.assert_values()
        self.assert_noop()

    def test_test_only_header_rebuilds_both_shared_consumers(self):
        before = self.snapshot()
        self.write_header("tests/career_route.h", 61)
        self.build()
        self.assert_rebuilt(before, SHARED_TARGETS)
        self.assert_values()
        self.assert_noop()
        # Returning to a previous configuration must retain the edited header.
        self.build(flags=OPT_FLAGS)
        self.assert_values(optimized=1)
        self.build()
        self.assert_values()
        self.assert_noop()

    def test_nested_standalone_header_and_catalog_definition(self):
        before = self.snapshot()
        self.write_header("tests/audio_host/gb/fixture_values.h", 67)
        self.build()
        self.assert_rebuilt(before, ["build/test_audio_score"])
        self.assert_values()
        self.assert_noop()
        before = self.snapshot()
        self.write_header("src/achievement_catalog.def", 71)
        self.build()
        self.assert_rebuilt(before, ["build/test_achievement_ui"])
        self.assert_values()
        self.assert_noop()

    def test_unchanged_parallel_build_is_noop(self):
        for _ in range(3):
            self.assert_noop()

    def test_makefile_edit_rebuilds_objects_and_binaries(self):
        before = self.snapshot()
        path = self.root / "Makefile"
        self.write("Makefile", path.read_text(encoding="utf-8") + "\n# Changed build recipe input.\n")
        self.build()
        self.assert_rebuilt(before)
        after = self.snapshot()
        for path in before:
            if path.endswith(".o"):
                self.assertNotEqual(before[path], after[path], f"{path} ignored a Makefile edit")
        self.assert_values()
        self.assert_noop()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default=CC, help="host compiler command (default: CC or cc)")
    parser.add_argument("--makefile", type=Path, default=MAKEFILE,
                        help="actual Makefile to exercise (default: this checkout)")
    options, unittest_args = parser.parse_known_args()
    CC = options.cc
    MAKEFILE = options.makefile.resolve()
    if not CC.strip():
        parser.error("--cc must name a compiler")
    unittest.main(argv=[sys.argv[0], *unittest_args], verbosity=2)
