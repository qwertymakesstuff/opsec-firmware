#!/usr/bin/env python3
"""OPSEC identity asset generator.

All OPSEC pixel art lives here as ASCII grids ('#' = lit pixel, '.' = off),
which keeps the design source reviewable in diffs. Running this script
(re)generates the PNG files consumed by the firmware asset compiler:

    python3 scripts/opsec/opsec_assets.py

PNGs are written as 1-bit images where black = lit pixel, matching the
convention of scripts/flipper/assets/icon.py.
"""

import os
import sys

from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ICONS = os.path.join(ROOT, "assets", "icons")


def grid(text):
    rows = [r.strip() for r in text.strip().splitlines()]
    width = len(rows[0])
    for r in rows:
        if len(r) != width:
            raise ValueError(f"Ragged row: {r!r}")
    return rows


def hjoin(glyphs, spacing):
    height = len(glyphs[0])
    out = []
    for y in range(height):
        out.append(("." * spacing).join(g[y] for g in glyphs))
    return out


def save(rows, path):
    h = len(rows)
    w = len(rows[0])
    img = Image.new("1", (w, h), 1)
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            if ch == "#":
                img.putpixel((x, y), 0)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    img.save(path)


def icon_path(folder, name, rows):
    return os.path.join(ICONS, folder, f"{name}_{len(rows[0])}x{len(rows)}.png")


# --- Wordmark, large (splash, About) -------------------------------------
# 11x11 geometric letters, 2px stroke. The O carries a centered "aperture"
# dot, which doubles as the standalone OPSEC mark.

BIG = {
    "O": grid(
        """
        .#########.
        ###########
        ##.......##
        ##.......##
        ##..###..##
        ##..###..##
        ##..###..##
        ##.......##
        ##.......##
        ###########
        .#########.
        """
    ),
    "P": grid(
        """
        ##########.
        ###########
        ##.......##
        ##.......##
        ##.......##
        ###########
        ##########.
        ##.........
        ##.........
        ##.........
        ##.........
        """
    ),
    "S": grid(
        """
        .##########
        ###########
        ##.........
        ##.........
        ##########.
        .##########
        .........##
        .........##
        .........##
        ###########
        ##########.
        """
    ),
    "E": grid(
        """
        ###########
        ###########
        ##.........
        ##.........
        ########...
        ########...
        ##.........
        ##.........
        ##.........
        ###########
        ###########
        """
    ),
    "C": grid(
        """
        .##########
        ###########
        ##.........
        ##.........
        ##.........
        ##.........
        ##.........
        ##.........
        ##.........
        ###########
        .##########
        """
    ),
}

# --- Wordmark, small (headers, home screen) ------------------------------

SMALL = {
    "O": grid(
        """
        .###.
        #...#
        #...#
        #.#.#
        #...#
        #...#
        .###.
        """
    ),
    "P": grid(
        """
        ####.
        #...#
        #...#
        ####.
        #....
        #....
        #....
        """
    ),
    "S": grid(
        """
        .####
        #....
        #....
        .###.
        ....#
        ....#
        ####.
        """
    ),
    "E": grid(
        """
        #####
        #....
        #....
        ####.
        #....
        #....
        #####
        """
    ),
    "C": grid(
        """
        .####
        #....
        #....
        #....
        #....
        #....
        .####
        """
    ),
}

# --- Mark ----------------------------------------------------------------

MARK_SMALL = grid(
    """
    .#####.
    #.....#
    #.....#
    #..#..#
    #.....#
    #.....#
    .#####.
    """
)


def word(font, text, spacing):
    return hjoin([font[c] for c in text], spacing)


def build_identity():
    out = []
    big = word(BIG, "OPSEC", 3)
    out.append((icon_path("Opsec", "OpsecWordmark", big), big))
    small = word(SMALL, "OPSEC", 1)
    out.append((icon_path("Opsec", "OpsecLogo", small), small))
    out.append((icon_path("Opsec", "OpsecMark", BIG["O"]), BIG["O"]))
    out.append((icon_path("Opsec", "OpsecMarkSmall", MARK_SMALL), MARK_SMALL))
    return out


def main():
    generated = []
    generated += build_identity()
    import opsec_icons  # noqa: E402  (sibling modules, see __main__)
    import opsec_pictograms  # noqa: E402

    generated += opsec_icons.build(ICONS, grid)
    generated += opsec_icons.build_status(ICONS, grid)
    generated += opsec_pictograms.build(ICONS, grid)

    # Animated icon folders are regenerated from scratch so stale frames
    # from a previous design never leak into an animation.
    folders = {
        os.path.dirname(p) for p, _ in generated if os.path.basename(p) == "frame_rate"
    }
    for folder in folders:
        if os.path.isdir(folder):
            for f in os.listdir(folder):
                if f.startswith("frame_"):
                    os.remove(os.path.join(folder, f))

    for path, rows in generated:
        if isinstance(rows, str):
            with open(path, "w") as f:
                f.write(rows)
        else:
            save(rows, path)
        print(os.path.relpath(path, ROOT))
    return 0


if __name__ == "__main__":
    sys.path.insert(0, os.path.dirname(__file__))
    sys.exit(main())
