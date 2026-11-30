"""OPSEC system pictograms.

Replaces the dolphin illustrations used by system and application status
screens (done, saved, deleted, waiting, warning) and the loading animation
with geometric pictograms. File names and sizes are unchanged, so every
screen that uses them adopts the new style without code changes.

Applications lay out text around the original artwork. Each pictogram is
therefore drawn only inside a "safe square": the largest square inside the
original drawing's silhouette (outline closed with a 4px dilation, then
shrunk back by the same margin). The squares were computed once from the
upstream artwork and are recorded here so regeneration is deterministic.
"""

import math
import os

from PIL import Image, ImageDraw

# name: (x, y, size) safe square inside the original artwork
SAFE = {
    "DolphinDone_80x58": (28, 10, 37),
    "DolphinMafia_119x62": (15, 9, 49),
    "DolphinReadingSuccess_59x63": (12, 4, 28),
    "DolphinSaved_92x58": (42, 7, 33),
    "DolphinSuccess_91x55": (9, 8, 36),
    "DolphinWait_59x54": (14, 10, 36),
    "WarningDolphinFlip_45x42": (4, 4, 21),
    "WarningDolphin_45x42": (12, 4, 21),
}

INK = 0  # black = lit pixel


def _stroke(size):
    return 2 if size >= 24 else 1


def check_circle(d, x, y, s):
    w = _stroke(s)
    d.ellipse([x, y, x + s - 1, y + s - 1], outline=INK, width=w)
    pts = [
        (x + s * 0.28, y + s * 0.52),
        (x + s * 0.44, y + s * 0.67),
        (x + s * 0.73, y + s * 0.36),
    ]
    d.line(pts, fill=INK, width=w + 1, joint="curve")


def saved(d, x, y, s):
    """Tray with an arrow dropping into it"""
    w = _stroke(s)
    cx = x + s // 2
    # Arrow
    d.line([(cx, y + 1), (cx, y + s * 0.58)], fill=INK, width=w + 1)
    head = s * 0.2
    d.line(
        [
            (cx - head, y + s * 0.58 - head),
            (cx, y + s * 0.58),
            (cx + head, y + s * 0.58 - head),
        ],
        fill=INK,
        width=w + 1,
    )
    # Tray
    top = y + s * 0.62
    d.line(
        [(x + 1, top), (x + 1, y + s - 2), (x + s - 2, y + s - 2), (x + s - 2, top)],
        fill=INK,
        width=w,
    )


def deleted(d, x, y, s):
    """Bin, centered horizontally in the safe square"""
    w = _stroke(s)
    bw = int(s * 0.62)
    bx = x + (s - bw) // 2
    lid = y + s * 0.2
    d.line([(bx - 3, lid), (bx + bw + 2, lid)], fill=INK, width=w)
    hw = int(bw * 0.4)
    hx = x + (s - hw) // 2
    d.line(
        [(hx, lid), (hx, y + s * 0.08), (hx + hw, y + s * 0.08), (hx + hw, lid)],
        fill=INK,
        width=w,
    )
    d.line(
        [
            (bx, lid + 3),
            (bx + 2, y + s - 2),
            (bx + bw - 2, y + s - 2),
            (bx + bw, lid + 3),
        ],
        fill=INK,
        width=w,
    )
    for i in (1, 2, 3):
        sx = bx + bw * i / 4
        d.line([(sx, lid + 7), (sx, y + s - 7)], fill=INK, width=1)


def scan(d, x, y, s):
    """Reticle: dotted outer ring, inner ring, center dot"""
    cx, cy, r = x + s / 2 - 0.5, y + s / 2 - 0.5, s / 2 - 1
    for i in range(24):
        a = 2 * math.pi * i / 24
        px, py = cx + r * math.cos(a), cy + r * math.sin(a)
        d.rectangle([round(px), round(py), round(px) + 1, round(py) + 1], fill=INK)
    ri = s * 0.26
    d.ellipse([cx - ri, cy - ri, cx + ri, cy + ri], outline=INK, width=_stroke(s))
    d.rectangle([round(cx) - 1, round(cy) - 1, round(cx) + 1, round(cy) + 1], fill=INK)


def warning(d, x, y, s):
    w = 2  # warnings always carry the heavier stroke
    d.polygon(
        [(x + s / 2, y), (x + s - 1, y + s - 2), (x, y + s - 2)], outline=INK, width=w
    )
    cx = x + s // 2
    d.line([(cx, y + s * 0.32), (cx, y + s * 0.62)], fill=INK, width=2)
    d.rectangle([cx - 1, y + s * 0.72, cx, y + s * 0.72 + 1], fill=INK)


DRAW = {
    "DolphinDone_80x58": check_circle,
    "DolphinReadingSuccess_59x63": check_circle,
    "DolphinSuccess_91x55": check_circle,
    "DolphinSaved_92x58": saved,
    "DolphinMafia_119x62": deleted,
    "DolphinWait_59x54": scan,
    "WarningDolphin_45x42": warning,
    "WarningDolphinFlip_45x42": warning,
}


def to_rows(img):
    return [
        "".join("#" if img.getpixel((x, y)) == INK else "." for x in range(img.width))
        for y in range(img.height)
    ]


def loading_frames():
    """24x24 spinner: 8 dot ring, a 3-step tail rotates around it"""
    frames = []
    n = 8
    for f in range(n):
        img = Image.new("1", (24, 24), 1)
        d = ImageDraw.Draw(img)
        for i in range(n):
            a = 2 * math.pi * i / n - math.pi / 2
            px, py = 11.5 + 8 * math.cos(a), 11.5 + 8 * math.sin(a)
            age = (f - i) % n
            r = {0: 2, 1: 1.5, 2: 1}.get(age, 0)
            if r == 0:
                d.point((round(px), round(py)), fill=INK)
            else:
                d.ellipse([px - r, py - r, px + r, py + r], fill=INK)
        frames.append(to_rows(img))
    return frames


def build(icons_root, grid):
    out = []
    for name, (x, y, s) in SAFE.items():
        w, h = (int(v) for v in name.rsplit("_", 1)[1].split("x"))
        img = Image.new("1", (w, h), 1)
        DRAW[name](ImageDraw.Draw(img), x, y, s)
        out.append((os.path.join(icons_root, "Dolphin", f"{name}.png"), to_rows(img)))

    folder = os.path.join(icons_root, "Common", "Loading_24")
    for i, rows in enumerate(loading_frames()):
        out.append((os.path.join(folder, f"frame_{i + 1:02d}.png"), rows))
    out.append((os.path.join(folder, "frame_rate"), "10"))
    return out
