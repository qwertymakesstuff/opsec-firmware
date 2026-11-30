#!/usr/bin/env python3
"""Convert renderer PGM frames into themed, upscaled PNG previews.

  python3 render.py [filter]          -> out/<scene>_dark.png, out/<scene>_light.png
                                         and out/sheet_dark.png (contact sheet)

Colors approximate the Flipper Zero LCD: in OPSEC dark mode the display is
inverted in hardware, so lit pixels show the backlight color on a dark field.
"""
import glob
import os
import subprocess
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "out")
SCALE = 4
THEMES = {
    "dark": ((14, 14, 13), (255, 150, 60)),  # field, lit pixel
    "light": ((255, 150, 60), (20, 16, 12)),
}


def themed(pgm, theme):
    src = Image.open(pgm).convert("L")
    field, lit = THEMES[theme]
    img = Image.new("RGB", (128 * SCALE, 64 * SCALE), field)
    d = ImageDraw.Draw(img)
    for y in range(64):
        for x in range(128):
            if src.getpixel((x, y)) == 0:
                d.rectangle(
                    [
                        x * SCALE,
                        y * SCALE,
                        x * SCALE + SCALE - 2,
                        y * SCALE + SCALE - 2,
                    ],
                    fill=lit,
                )
    return img


DOC_SCENES = [
    ("splash_3", "Boot splash"),
    ("home", "Home: Dock layout (D-pad launcher)"),
    ("home_focus", "Home: Focus layout"),
    ("home_alert", "Home: radio on, SD error, low battery"),
    ("home_locked", "Idle / locked"),
    ("lock_hint", "Unlock instructions"),
    ("launcher_top", "Launcher"),
    ("lock_menu", "Lock menu"),
    ("varlist", "Settings list"),
    ("device_info", "Device info"),
    ("archive", "File browser"),
    ("submenu", "Submenu"),
    ("pop_saved", "Saved"),
    ("pop_error", "Error dialog"),
    ("pop_reading", "Waiting"),
    ("dialog", "Confirmation"),
]


def doc_sheet(path):
    """Curated sheet for documentation/OPSEC.md"""
    w, h, pad, label = 128 * SCALE, 64 * SCALE, 24, 22
    cols = 2
    rows = (len(DOC_SCENES) + 1) // 2
    sheet = Image.new(
        "RGB", (cols * (w + pad) + pad, rows * (h + pad + label) + pad), (24, 24, 24)
    )
    d = ImageDraw.Draw(sheet)
    for i, (name, title) in enumerate(DOC_SCENES):
        x = pad + (i % cols) * (w + pad)
        y = pad + (i // cols) * (h + pad + label)
        d.text((x, y), title, fill=(190, 190, 190))
        sheet.paste(themed(os.path.join(OUT, f"{name}.pgm"), "dark"), (x, y + label))
    sheet.save(path, optimize=True)
    print(path)


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    flt = args[0] if args else ""
    subprocess.run(
        [os.path.join(OUT, "render")] + ([flt] if flt else []),
        check=True,
        cwd=HERE,
        env={**os.environ, "OUT": OUT},
        stdout=subprocess.DEVNULL,
    )
    frames = sorted(
        p for p in glob.glob(os.path.join(OUT, "*.pgm")) if flt in os.path.basename(p)
    )
    for theme in THEMES:
        tiles = []
        for p in frames:
            img = themed(p, theme)
            name = os.path.splitext(os.path.basename(p))[0]
            img.save(os.path.join(OUT, f"{name}_{theme}.png"))
            tiles.append((name, img))
        if tiles:
            cols = 2
            pad = 16
            w = 128 * SCALE
            h = 64 * SCALE
            rows = (len(tiles) + cols - 1) // cols
            sheet = Image.new(
                "RGB",
                (cols * (w + pad) + pad, rows * (h + pad + 14) + pad),
                (40, 40, 40),
            )
            d = ImageDraw.Draw(sheet)
            for i, (name, img) in enumerate(tiles):
                x = pad + (i % cols) * (w + pad)
                y = pad + (i // cols) * (h + pad + 14)
                d.text((x, y), name, fill=(200, 200, 200))
                sheet.paste(img, (x, y + 14))
            sheet.save(os.path.join(OUT, f"sheet_{theme}.png"))
    print(f"{len(frames)} frames -> {OUT}")
    if "--doc" in sys.argv:
        doc_sheet(
            os.path.join(
                HERE, "..", "..", "..", "documentation", "opsec", "screens.png"
            )
        )


if __name__ == "__main__":
    main()
