#!/usr/bin/env python3
"""RGB555 contrast floors for explicit text inks, not art or physical screens."""
# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1] / "src"
RGB = r"RGB\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\)"


def palette(filename, name, count):
    source = re.sub(r"/\*.*?\*/|//[^\n]*", "", (ROOT / filename).read_text(), flags=re.S)
    body = re.search(r"\bpalette_color_t\s+" + name + r"\s*(?:\[[^\]]*\])+\s*=\s*\{(.*?)\};", source, re.S)
    assert body, (filename, name)
    body = body.group(1)
    for alias, value in re.findall(r"^[ \t]*#define[ \t]+(\w+)[ \t]+(RGB\([^\n]*?\))", source, re.M):
        body = re.sub(r"\b" + alias + r"\b", value, body)
    colors = [tuple(map(int, match)) for match in re.findall(RGB, body)]
    assert len(colors) == count * 4, (filename, name, colors)
    assert not re.sub(r"[\s,{}]", "", re.sub(RGB, "", body)), (filename, name, body)
    assert all(0 <= c <= 31 for rgb in colors for c in rgb)
    return [colors[i:i+4] for i in range(0, len(colors), 4)]


def luminance(rgb):
    channels = [c / 31 for c in rgb]
    linear = [v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055)**2.4 for v in channels]
    return sum(c * w for c, w in zip(linear, (0.2126, 0.7152, 0.0722)))


def check(label, bg, fg, minimum):
    lo, hi = sorted((luminance(bg), luminance(fg)))
    ratio = (hi + 0.05) / (lo + 0.05)
    assert ratio >= minimum, (label, ratio, minimum)
    print(f"{label}: {ratio:.3f}:1 (minimum {minimum}:1)")


def main():
    for filename, name, count, index, minimum in (
        ("service_tip_ui.c", "tip_colors", 3, 2, 7.0),
        ("service_ui.c", "dock_selected", 1, 0, 7.0),
        ("news_ui.c", "masthead_ink", 1, 0, 12.0),
        ("news_ui.c", "news_footer", 1, 0, 12.0),
        ("ui_controls.c", "control_footer", 1, 0, 12.0),
        ("ui_colors.c", "classic", 5, 3, 7.0),
        ("ui_colors.c", "classic", 5, 4, 7.0),
        ("career_ui.c", "retired", 1, 0, 7.0),
        ("career_ui.c", "victory", 1, 0, 7.0),
        ("career_ui.c", "lost", 1, 0, 7.0),
        ("galaxy_render.c", "console", 1, 0, 12.0),
    ):
        colors = palette(filename, name, count)[index]
        check(f"{filename}:{name}[{index}]", colors[0], colors[3], minimum)
    # Rounded badges use color 1 behind the letters. Color 0 is the page.
    for i, colors in enumerate(palette("port_ui.c", "option_states", 2)):
        check(f"Option badge {i}", colors[1], colors[3], 6.5)
    # st_local_tech_key uses space as background and single-plane digits
    # in inks 1/2. Index 3 is an intentionally dim far-world dot.
    for i, colors in enumerate(palette("local_chart_markers.c", "tech_ink", 4)):
        for ink in (1, 2):
            check(f"Local tech key {i}, ink {ink}", (1, 4, 9), colors[ink], 4.5)
    print("PASS: selected text palette source floors (native review remains separate)")


if __name__ == "__main__":
    main()
