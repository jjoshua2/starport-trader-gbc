#!/usr/bin/env python3
"""Make a review atlas from actual native GBC emulator PNGs, not mockups."""
import argparse
import hashlib
import json
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont
from visual_gallery import write_gallery

NATIVE = (160, 144)
COLS, ROWS = 4, 3
PER_PAGE = COLS * ROWS

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def split_label(draw, label, width, font):
    lines, line = [], ""
    for char in label:
        if line and draw.textlength(line + char, font=font) > width:
            lines.append(line)
            line = char
        else:
            line += char
    if line:
        lines.append(line)
    return lines

def make_atlas(args):
    args.output_dir.mkdir(parents=True, exist_ok=True)
    native, excluded = [], []
    for path in sorted(args.capture_dir.glob("*.png")):
        with Image.open(path) as capture:
            size = capture.size
            if size != NATIVE:
                excluded.append({"file": path.name, "size": list(size), "reason": "not a native 160x144 capture"})
                continue
            native.append((path, capture.convert("RGB")))
    if not native:
        raise SystemExit("No native emulator screenshots; refusing to generate an empty visual atlas")
    for path in args.output_dir.glob("atlas-*.png"):
        path.unlink()
    manifest = {
        "source_commit": args.commit,
        "rom_sha256": digest(args.rom),
        "native_size": list(NATIVE),
        "scales": [1, 3],
        "screens": [],
        "excluded": excluded,
    }
    for index, (path, _) in enumerate(native):
        manifest["screens"].append({
            "file": path.name, "sha256": digest(path),
            "page": index // PER_PAGE + 1, "cell": index % PER_PAGE + 1,
        })
    font = ImageFont.load_default()
    for scale in (1, 3):
        sw, sh = (v * scale for v in NATIVE)
        gap, title_height, label_height = 12, 48, 52
        cw, ch = sw + 2 * gap, sh + label_height + 2 * gap
        for first in range(0, len(native), PER_PAGE):
            page = first // PER_PAGE + 1
            sheet = Image.new("RGB", (COLS * cw, title_height + ROWS * ch), "#111923")
            draw = ImageDraw.Draw(sheet)
            draw.text((gap, 8), f"STARPORT TRADER | actual ROM captures | {scale}x | page {page}", fill="#ecf3f4", font=font)
            draw.text((gap, 24), f"Source {args.commit[:12]} | ROM SHA256 {manifest['rom_sha256'][:12]}", fill="#a9c5d4", font=font)
            for cell, (path, image) in enumerate(native[first:first + PER_PAGE]):
                x = (cell % COLS) * cw + gap
                y = title_height + (cell // COLS) * ch + gap
                enlarged = image.resize((sw, sh), Image.Resampling.NEAREST)
                sheet.paste(enlarged, (x, y))
                # Atlas cells are a pixel-preserving copy, including at 1x.
                assert sheet.crop((x, y, x + sw, y + sh)).tobytes() == enlarged.tobytes()
                label = f"{first + cell + 1:02d} {path.stem}"
                lines = split_label(draw, label, sw, font)
                for n, line in enumerate(lines[:3]):
                    draw.text((x, y + sh + 6 + n * 14), line, fill="#ecf3f4", font=font)
                if len(lines) > 3:
                    draw.text((x + sw - 20, y + sh + 34), "...", fill="#a9c5d4", font=font)
            sheet.save(args.output_dir / f"atlas-{scale}x-{page:02d}.png")
    (args.output_dir / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    write_gallery(manifest, args.capture_dir, args.output_dir / "review.html", quest_dir=args.quest_dir)
    print(f"PASS: visual atlas from {len(native)} native emulator captures, {len(excluded)} non-native flagged, scales 1x/3x")

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--capture-dir", type=Path, required=True)
    p.add_argument("--output-dir", type=Path, required=True)
    p.add_argument("--rom", type=Path, required=True)
    p.add_argument("--commit", required=True)
    p.add_argument("--quest-dir", type=Path, help="Optional same-ROM production quest captures for HTML only")
    make_atlas(p.parse_args())

if __name__ == "__main__":
    main()
