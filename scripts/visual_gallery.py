#!/usr/bin/env python3
"""Offline, searchable visual review of the actual native PNG captures."""
# SPDX-License-Identifier: GPL-2.0-or-later
from base64 import b64encode
from hashlib import sha256
from html import escape
import json

from verify_visual_evidence import REQUIRED


QUEST_GROUP = "full production quest catalog"


def quest_captures(directory, rom_hash):
    """Use only dedicated native scene captures from the same default ROM."""
    metadata = json.loads((directory / "manifest.json").read_text())
    if metadata.get("rom_sha256") != rom_hash:
        raise ValueError("Quest gallery ROM hash mismatch")
    result = {}
    # Do not import the secondary build/smoke captures or opt-in ROM previews.
    for folder in ("catalog", "experiment", "jarek", "moon"):
        paths = sorted((directory / folder).glob("*.png"))
        if not paths:
            raise ValueError(f"Missing quest gallery captures: {folder}")
        for path in paths:
            raw = path.read_bytes()
            # PNG signature and IHDR (160x144); retain the original file bytes.
            if (raw[:16] != b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR"
                    or raw[16:24] != b"\x00\x00\x00\xa0\x00\x00\x00\x90"):
                raise ValueError(f"Non-native quest gallery capture: {path.name}")
            result[f"quest-{folder}-{path.name}"] = raw
    return result


def write_gallery(manifest, captures, destination, groups=REQUIRED, quest_dir=None):
    """Embed the original PNG bytes; the contact-sheet evidence is unchanged."""
    entries = list(manifest["screens"])
    extra = quest_captures(quest_dir, manifest["rom_sha256"]) if quest_dir else {}
    if extra.keys() & {entry["file"] for entry in entries}:
        raise ValueError("Supplemental quest capture name conflicts with atlas")
    if extra:
        groups = {**groups, QUEST_GROUP: list(extra)}
        entries += [{"file": name, "sha256": sha256(raw).hexdigest()}
                    for name, raw in extra.items()]
    categories = {entry["file"]: [] for entry in entries}
    for group, names in groups.items():
        for name in names:
            if name in categories:
                categories[name].append(group)
    used = [group for group in groups if any(group in tags for tags in categories.values())]
    if any(not tags for tags in categories.values()):
        used.append("other captured states")
    options = "".join(f'<option>{escape(group)}</option>' for group in used)
    cards = []
    for entry in entries:
        name = entry["file"]
        raw = extra[name] if name in extra else (captures / name).read_bytes()
        if sha256(raw).hexdigest() != entry["sha256"]:
            raise ValueError(f"Gallery capture hash mismatch: {name}")
        tags = categories[name] or ["other captured states"]
        src = "data:image/png;base64," + b64encode(raw).decode("ascii")
        label = escape(name)
        location = ("dedicated controller fixture" if name in extra else
                    f'page {entry["page"]}, cell {entry["cell"]}')
        cards.append(
            f'<figure data-name="{escape(name, quote=True)}" '
            f'data-groups="{escape("|".join(tags), quote=True)}">'
            f'<a href="{src}" download="{label}" title="Download original native PNG">'
            f'<img src="{src}" alt="{label}" width="160" height="144" loading="lazy"></a>'
            f'<figcaption><strong>{label}</strong><small>{escape(" / ".join(tags))} · '
            f'{location}</small></figcaption></figure>'
        )
    supplemental_note = (f"<p>Includes {len(extra)} supplemental native quest captures from the same ROM. "
                         "Select the full production quest catalog group to review them; "
                         "these do not add numbered atlas cells.</p>" if extra else "")
    header = f"""<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Starport Trader — actual ROM gallery</title>
<style>
*{{box-sizing:border-box}}
body{{background:#111923;color:#e8eff3;font:15px/1.45 system-ui,sans-serif;margin:0;padding:20px}}
header{{max-width:1300px;margin:0 auto 18px}}
h1{{margin:0 0 6px;font-size:24px}}
p{{margin:8px 0}} .hash{{overflow-wrap:anywhere;color:#b0c6d2;font-family:monospace;font-size:12px}}
.controls{{display:flex;flex-wrap:wrap;gap:12px;align-items:end;margin:18px 0}}
label{{display:flex;flex-direction:column;gap:4px;color:#bcd2df}}
input,select{{font:inherit;background:#1c2b38;color:#eef4f8;border:1px solid #58707d;border-radius:5px;padding:8px;max-width:100%}}
#search{{width:240px}} #count{{color:#bcd2df}}
main{{--zoom:2;display:grid;grid-template-columns:repeat(auto-fill,minmax(min(100%,calc(160px * var(--zoom) + 20px)),1fr));gap:14px;max-width:1300px;margin:auto}}
figure{{margin:0;padding:10px;background:#1a2632;border:1px solid #324756;border-radius:6px;min-width:0}}
figure[hidden]{{display:none}}
img{{width:calc(160px * var(--zoom));height:auto;max-width:100%;image-rendering:pixelated;display:block;margin:0 auto}}
figcaption{{overflow-wrap:anywhere;margin-top:8px;font-size:13px}} small{{display:block;color:#afc5d1;margin-top:3px}}
a:focus-visible,input:focus-visible,select:focus-visible{{outline:2px solid #f6d38b;outline-offset:2px}}
</style>
<header>
<h1>Starport Trader — actual ROM captures</h1>
<p class="hash">Source commit: {escape(manifest["source_commit"])}<br>
ROM SHA-256: {escape(manifest["rom_sha256"])}</p>
<p>Native 160×144 pixels. Choose a screen group or search by filename. Zoom uses pixel-preserving scaling where the display fits; click a capture to download its original PNG. These are emulator captures, including test fixtures and story spoilers, not a visual-quality or physical-cartridge verdict.</p>
{supplemental_note}
<div class="controls">
<label>Search<input id="search" type="search" placeholder="e.g. navigator or moon"></label>
<label>Screen group<select id="group"><option value="">All screens</option>{options}</select></label>
<label>Zoom<select id="zoom"><option value="1">1× native</option><option selected value="2">2× pixels</option><option value="3">3× pixels</option></select></label>
<span id="count" aria-live="polite">{len(entries)} captures</span>
</div>
<noscript>All captures are shown; search, group filtering and zoom controls require JavaScript.</noscript>
</header>
<main id="gallery">
"""
    footer = """</main>
<script>
"use strict";
const search = document.getElementById("search");
const group = document.getElementById("group");
const zoom = document.getElementById("zoom");
const gallery = document.getElementById("gallery");
const cards = Array.from(gallery.querySelectorAll("figure"));
function filter() {
  const terms = search.value.toLowerCase().trim().split(/\\s+/).filter(Boolean);
  let count = 0;
  for (const card of cards) {
    const tags = card.dataset.groups.split("|");
    const words = (card.dataset.name + " " + tags.join(" ")).toLowerCase();
    const visible = (!group.value || tags.includes(group.value)) && terms.every(t => words.includes(t));
    card.hidden = !visible;
    if (visible) count++;
  }
  document.getElementById("count").textContent = count + " / " + cards.length + " captures";
}
search.addEventListener("input", filter);
group.addEventListener("change", filter);
zoom.addEventListener("change", () => gallery.style.setProperty("--zoom", zoom.value));
</script>
</html>
"""
    destination.write_text(header + "\n".join(cards) + footer, encoding="utf-8")
