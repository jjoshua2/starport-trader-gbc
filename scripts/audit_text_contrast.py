#!/usr/bin/env python3
"""Audit CGB palette ramps, preserving the distinction between text and art.

5-bit sRGB is a reproducible approximation, not a measurement of a
physical Chromatic display. The ordinary console font uses indices 0/3;
the local technology key intentionally uses indices 1/2 instead.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
import json
from pathlib import Path
import re

RGB = r"RGB\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\)"
DECL = r"palette_color_t\s+(\w+)\s*(?:\[[^\]]*\])+\s*=\s*\{(.*?)\};"
FOCUS = {
    ("service_tip_ui.c", "tip_colors", 2): 7.0,
    ("service_ui.c", "dock_selected", 0): 7.0,
    ("port_ui.c", "option_states", 0): 6.5,
    ("news_ui.c", "masthead_ink", 0): 12.0,
    ("news_ui.c", "news_footer", 0): 12.0,
    ("ui_colors.c", "control_footer", 0): 12.0,
}
# Deliberately dim light pixels, never labels.
ART_ONLY = {("title_art.c", "title_lamp_dim", 0)}

def luminance(rgb, maximum=31):
    channels = [v / maximum for v in rgb]
    linear = [s / 12.92 if s <= 0.04045 else ((s + 0.055) / 1.055)**2.4
              for s in channels]
    return sum(v * w for v, w in zip(linear, (0.2126, 0.7152, 0.0722)))

def contrast(a, b, maximum=31):
    low, high = sorted((luminance(a, maximum), luminance(b, maximum)))
    return (high + 0.05) / (low + 0.05)

def audit(root):
    records = []
    for path in sorted((root / "src").iterdir()):
        if path.suffix not in (".c", ".h") or path.name.endswith("_tiles.h"):
            continue
        source = re.sub(r"/\*.*?\*/|//[^\n]*", "", path.read_text(), flags=re.S)
        aliases = dict(re.findall(r"#define[ \t]+(\w+)[ \t]+(RGB\([^\n]*?\))", source))
        for name, body in re.findall(DECL, source, re.S):
            for key, value in aliases.items():
                body = re.sub(r"\b" + key + r"\b", value, body)
            colors = [tuple(map(int, c)) for c in re.findall(RGB, body)]
            assert colors and len(colors) % 4 == 0, (path, name, colors)
            assert not re.sub(r"[\s,{}]", "", re.sub(RGB, "", body)), (path, name, body)
            for offset in range(0, len(colors), 4):
                key = path.name, name, offset // 4
                bg, mid1, mid2, fg = colors[offset:offset+4]
                pairs = [(bg, fg, "0/3", 4.5)]
                if key in ART_ONLY:
                    pairs = [(bg, fg, "decorative light (not text)", None)]
                elif path.name == "local_chart_markers.c" and name == "tech_ink":
                    # st_local_tech_key installs space as the BG and uses
                    # single-plane digits: entries 1 and 2, not dim far dots.
                    pairs = [((1, 4, 9), mid1, "legend 0/1", 4.5),
                             ((1, 4, 9), mid2, "legend 0/2", 4.5)]
                elif key in FOCUS:
                    pairs = [(bg, fg, "0/3 focus/state", FOCUS[key])]
                for background, foreground, role, minimum in pairs:
                    records.append(dict(file=key[0], palette=name, index=key[2],
                        role=role, background=background, foreground=foreground,
                        ratio=contrast(background, foreground), minimum=minimum))
    required={key for key in FOCUS if key[0] not in ("news_ui.c","ui_colors.c")}
    assert required <= {(r["file"], r["palette"], r["index"]) for r in records}
    return records

# A focused, permanent typography contract for the audited screens.
# Dense legends use compact colons but do not silently change control semantics.
# Exact native row strings; ordinary paired prompts use both edges of
# the 20-column screen. This tests the authored labels rather than OCR.
CONTROL_LABELS = {
    "service_tip_ui.c": (20, ("A: Confirm     B: No", "D-pad: Select")),
    "service_ui.c": (20, ("A: Select    B: Back", "A: Dismiss   B: Back", "             B: Back")),
    "port_ui.c": (20, ("L: Crew  Up: Options", "SEL: News    B: Back",
                         "A: Toggle    B: Back", "A: Special R: Quests")),
    "mercenary_ui.c": (20, ("A: Yes     B: Cancel", "A: Hire      B: Back")),
    "commander_setup.c": (20, ("A/START: OK  B: Back", "Spend pts    B: Back")),
    "encounter_ui.c": (20, ("A: Attack  B: Cancel", "A: Flee    B: Cancel",
                             "A: Bribe   B: Cancel", "A:OK B:Pass ST:Save",
                             "A:OK B:Flee ST:Save")),
    "bank_ui.c": (18, ("Up: Loan Dn: Repay", "A: +500 SEL: -500", "START: Save B:Back")),
    "trade_dialog_ui.c": (20, ("A: OK      B: Cancel", "SEL: Max / 1")),
    "trade_render.c": (20, ("A: Quantity",)),
    "main.c": (20, ("             B: Back", "L/R: Tabs SEL: Dump")),
    "local_chart.c": (20, ("A: Track     B: Back",)),
    "news_ui.c": (20, ("A: Buy     B: Cancel", "A: Next      B: Back",
                        "A: Close     B: Back", "Up/Down: Browse")),
}

def audit_footer_packets(root):
    header=(root/"src"/"ui_footer.h").read_text()
    packets={}
    for name,encoded,label in re.findall(
            r'#define (ST_FOOTER_\w+) "([^"]+)" /\* "([^"]+)" \*/',header):
        assert name not in packets.values() and label not in packets,(name,label)
        assert len(label)==20 and all(32<=ord(c)<=126 for c in label),(name,label)
        expected="".join("\\x%02x"%(ord(c)-32) for c in label)
        assert encoded==expected,(name,label,encoded,expected)
        packets[label]=name
    declarations=re.findall(r'^#define (ST_FOOTER_\w+)\s',header,re.M)
    assert len(declarations)==len(packets) and len(packets)>=20,(declarations,packets)
    # Audit every packet's use, and reject a regression to the fixed-bank
    # string helper which overflowed ROM0. Includes the tracking screen.
    sources=list((root/"src").glob("*.c"))
    used=set()
    for path in sources:
        source=path.read_text()
        assert "st_ui_footer_text(" not in source,path
        for match in re.finditer(r'\bST_FOOTER_\w+\b',source):
            used.add(match.group())
    assert used==set(packets.values()),(used,packets)
    return packets

def audit_controls(root):
    packets=audit_footer_packets(root)
    for filename,(width,labels) in CONTROL_LABELS.items():
        source=(root/"src"/filename).read_text()
        for label in labels:
            assert len(label)<=width,(filename,label,width)
            assert ('"' + label + '"' in source or
                    (label in packets and re.search(r'\b'+packets[label]+r'\b',source))),(
                        filename,"control text drift",label)
            if re.match(r"A(?:/START)?: .+ B: (Back|Cancel|No)$",label):
                assert len(label)==20 and label.rsplit("B: ",1)[0].endswith(" "),(filename,label)
            assert not label.rstrip().endswith((".", "?", "!")),(filename,label)
    return sum(len(labels) for _,labels in CONTROL_LABELS.values())

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--output", type=Path)
    parser.add_argument("--baseline", action="store_true", help="Report, do not enforce old limits")
    args = parser.parse_args()
    records = audit(args.root)
    failures = [r for r in records if r["minimum"] is not None and r["ratio"] < r["minimum"]]
    for r in sorted(records, key=lambda r:r["ratio"]):
        if r["ratio"] < 7 or "focus" in r["role"]:
            print(f'{r["file"]}:{r["palette"]}[{r["index"]}] {r["role"]}: {r["ratio"]:.2f}:1')
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps({"records": records, "below_target": failures}, indent=2)+"\n")
    print(f"{len(records)} palette-pair checks, {len(failures)} below target")
    if not args.baseline:
        assert set(FOCUS) <= {(r["file"],r["palette"],r["index"]) for r in records}
        assert not failures, failures
        print(f"PASS: {audit_controls(args.root)} audited control labels fit their native rows")

if __name__ == "__main__":
    main()
