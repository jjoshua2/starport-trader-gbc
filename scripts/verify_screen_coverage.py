#!/usr/bin/env python3
"""Check the screen inventory against controller page IDs and layout rows."""
# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]


def controller_pages():
    """Read the controller's sequential enums and explicit decimal defines."""
    pages = {}
    integrated = set()
    for path in sorted((ROOT / "src").glob("*.[ch]")):
        source = path.read_text()
        if "PAGE_" not in source:
            continue
        source = re.sub(r"/\*.*?\*/|//[^\n]*", "", source, flags=re.S)
        for body in re.findall(r"enum\s*\{(\s*PAGE_[^{}]+)\}", source):
            number = 0
            for entry in body.strip().rstrip(",").split(","):
                name, _, value = entry.strip().partition("=")
                if value:
                    number = int(value)
                pages[name.strip().removeprefix("PAGE_")] = number
                number += 1

        for name, value in re.findall(r"^#define\s+PAGE_(\w+)\s+(\d+)u?\b", source, re.M):
            # MOON_FINALE is declared in several translation units.
            if pages.setdefault(name, int(value)) != int(value):
                raise ValueError(f"Conflicting IDs for PAGE_{name} in {path}")
        if path.name == "frontier_ui.h":
            integrated.update(re.findall(r"^#define PAGE_(\w+)", source, re.M))
        if path.name == "main_screen.h":
            for block in re.findall(r"#ifdef ST_ACHIEVEMENT_REVIEW\b(.*?)#endif", source, re.S):
                integrated.update(re.findall(r"^#define PAGE_(\w+)", block, re.M))

    if len(set(pages.values())) != len(pages):
        raise ValueError(f"Controller page IDs must be unique: {pages}")
    return pages, integrated


def verify(doc):
    pages, integrated = controller_pages()
    crosswalk = doc.split("## Page crosswalk\n")[1].split("Non-page ownership")[0]
    layouts = doc.split("## Ordinary families")[1].split("## Focused states")[0]
    owners = " ".join(row.split("|")[1] for row in layouts.splitlines() if row.startswith("|"))
    seen = set()
    totals = []
    for line in crosswalk.splitlines():
        if not line.startswith("|"):
            continue
        area, entries, count = (cell.strip(" *") for cell in line.strip("|").split("|"))
        if area in ("Area", "---"):
            continue
        if area.endswith(" total"):
            expected = pages.keys() - integrated if area == "Ordinary total" else pages.keys()
            if seen != expected or len(seen) != int(count):
                raise ValueError(f"{area}: expected {len(expected)}, found {count}, check {expected ^ seen}")
            totals.append(area)
            continue
        items = re.findall(r"\b(\d+) ([A-Z][A-Z_0-9]*)\b", entries)
        if len(items) != int(count):
            raise ValueError(f"Wrong page count in {area}")
        for value, name in items:
            if name in seen or pages.get(name) != int(value):
                raise ValueError(f"Duplicate or incorrect controller page: {value} {name}")
            if not re.search(rf"\b{name}\b", owners):
                raise ValueError(f"Missing presentation row for PAGE_{name}")
            seen.add(name)
    if totals != ["Ordinary total", "Integrated total"]:
        raise ValueError("Missing or out-of-order page totals")
    print(f"Screen coverage: {len(pages) - len(integrated)} ordinary, {len(pages)} integrated")


if __name__ == "__main__":
    verify((ROOT / "docs/SCREEN_COVERAGE.md").read_text())
