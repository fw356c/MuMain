#!/usr/bin/env python3
"""Build the touch HUD's own art into themes/legacy: touch_icons.OZT and touch_buttons.OZT.

- touch_icons: the line icons of icons/*.svg, drawn white so `image-color` gives each state its
  colour, in 96px cells in alphabetical order.
- touch_buttons: the buttons' stone plates (rim, bevel and shadow included), drawn here from
  distance fields and noise, so a button costs one textured quad and no blurred box-shadow.

Everything is drawn by this script or by the SVG files beside it. It prints the @spritesheet lines for base.rcss.
Needs numpy, Pillow and cairosvg: python3 tools/TouchArt/build.py
"""
import io
import pathlib
import sys

import cairosvg
import numpy as np
from PIL import Image

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "MapNameFont"))
from ozt import write_ozt  # noqa: E402

THEME = HERE.parent.parent / "src/bin/Data/Interface/RmlUi/themes/legacy"
SHEET = (1024, 512)
ICON_CELL = 96
ICON_MARGIN = 2
SUPERSAMPLING = 3


def build_icons():
    sheet = Image.new("RGBA", SHEET)
    columns = SHEET[0] // ICON_CELL
    sprites = []
    for index, path in enumerate(sorted((HERE / "icons").glob("*.svg"))):
        svg = path.read_text().replace("#e3c27a", "#ffffff").replace("#ecd9ab", "#ffffff")
        size = ICON_CELL - 2 * ICON_MARGIN
        icon = Image.open(io.BytesIO(cairosvg.svg2png(svg.encode(), output_width=size, output_height=size)))
        x, y = index % columns * ICON_CELL, index // columns * ICON_CELL
        sheet.paste(icon.convert("RGBA"), (x + ICON_MARGIN, y + ICON_MARGIN))
        sprites.append((f"ti-{path.stem}", x, y, ICON_CELL))
    pixels = np.array(sheet)
    pixels[..., :3] = 255  # no dark fringe where a clear texel is filtered into an edge
    write_ozt(THEME / "touch_icons.OZT", pixels)
    return sprites


def noise(size, seed):
    """Stone: a few octaves of smooth noise, about -1 to 1."""
    random = np.random.default_rng(seed)
    total = np.zeros((size, size), np.float32)
    for cells, weight in ((5, 0.35), (13, 0.35), (34, 0.5), (80, 0.45)):
        grid = Image.fromarray(random.normal(0, 1, (cells, cells)).astype(np.float32))
        total += weight * np.array(grid.resize((size, size), Image.BICUBIC))
    return np.clip(total, -1.6, 1.6)


def plate(size, unit, radius, top, bottom, rim, rim_width=1.5, glow=None, radial=False, lip=0.0, alpha=0.93,
          grain=0.16, seed=7):
    """A button `size` px wide whose dp is `unit` px: shadow, dark edge, rim, bevelled face.

    radius: the corner in dp (None: round). lip: the key's thick lower edge in dp. glow: a colour lit inside the rim.
    """
    n = size * SUPERSAMPLING
    u = unit * SUPERSAMPLING
    axis = np.arange(n) + 0.5 - n / 2
    x, y = np.meshgrid(axis, axis)
    edge = 1.0 * u
    half = n / 2 - 1.5 * u

    def distance(half_width, half_height, offset=0.0):
        r = min(half_width, half_height) if radius is None else radius * u - (half - half_width)
        r = max(r, 0.5 * u)
        qx, qy = np.abs(x) - half_width + r, np.abs(y - offset) - half_height + r
        return np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - r

    def cover(d):
        return np.clip(0.5 - d, 0, 1)[..., None]

    rgb = np.zeros((n, n, 3), np.float32)
    a = np.zeros((n, n, 1), np.float32)

    def paint(colour, amount):
        nonlocal rgb, a
        out = amount + a * (1 - amount)
        rgb = np.where(out > 0, (np.asarray(colour, np.float32) * amount + rgb * a * (1 - amount)) / np.maximum(out, 1e-6), rgb)
        a = out

    outer = distance(half, half)
    paint((0, 0, 0), np.clip(1 - np.maximum(outer, 0) / (1.5 * u), 0, 1)[..., None] ** 2 * 0.55)
    paint((10, 8, 6), cover(outer))
    if lip:
        paint((77, 58, 22), cover(distance(half - edge, half - edge)))
    body = half - edge - lip * u / 2
    face_d = distance(half - edge, body, -lip * u / 2)
    metal = np.asarray(rim, np.float32) * (1.12 - 0.34 * (y / half + 1) / 2)[..., None]
    paint(metal, cover(face_d))
    inner = face_d + rim_width * u
    t = np.clip((np.hypot(x, y + half * 0.35) / (half * 1.35)) if radial else (y / half + 1) / 2, 0, 1)[..., None]
    face = np.asarray(top, np.float32) * (1 - t) + np.asarray(bottom, np.float32) * t
    face = face * (1 + grain * noise(n, seed)[..., None])
    depth = np.clip(-inner, 0, None)
    shade = np.exp(-depth / (2.4 * u))
    face = face * (1 - 0.55 * shade * np.clip(y / half + 0.35, 0, 1))[..., None]
    shine = np.exp(-((depth - 0.7 * u) / (0.6 * u)) ** 2) * np.clip(-y / half - 0.1, 0, 1)
    face = face + (np.asarray((255, 236, 190), np.float32) - face) * (0.34 * shine)[..., None]
    if glow is not None:
        face = face + (np.asarray(glow, np.float32) - face) * (0.5 * np.exp(-depth / (4 * u)))[..., None]
    mask = cover(inner)
    paint(face, mask)
    a = a * (1 - mask * (1 - alpha))
    out = np.concatenate([np.clip(rgb, 0, 255) * a, a * 255], -1)
    out = out.reshape(size, SUPERSAMPLING, size, SUPERSAMPLING, 4).mean((1, 3))
    out[..., :3] = np.where(out[..., 3:] > 0, out[..., :3] * 255 / np.maximum(out[..., 3:], 1e-6), 0)
    return np.clip(out + 0.5, 0, 255).astype(np.uint8)


STONE = dict(top=(62, 58, 56), bottom=(15, 15, 18), rim=(125, 106, 66))
LIT = dict(top=(70, 62, 50), bottom=(20, 18, 16), rim=(255, 217, 122), glow=(214, 166, 72))
COMBO_RIM = (201, 162, 84)
ATTACK = dict(top=(222, 58, 52), bottom=(70, 8, 14), rim=(214, 172, 90), rim_width=3, radial=True, grain=0.09, alpha=1)
TALK = dict(top=(56, 112, 126), bottom=(9, 24, 29), rim=(214, 172, 90), rim_width=3, radial=True, grain=0.09, alpha=1)


def build_buttons():
    pixels = np.zeros((SHEET[1], SHEET[0], 4), np.uint8)
    sprites = []
    # The 88dp attack button, up and pressed, and the talk button that takes its place.
    large = [
        ("tb-attack", dict(ATTACK, lip=4)),
        ("tb-attack-down", dict(ATTACK, lip=1.5, top=(176, 38, 36))),
        ("tb-talk", dict(TALK, lip=4)),
        ("tb-talk-down", dict(TALK, lip=1.5, top=(40, 84, 96))),
    ]
    small = [
        ("tb-square", dict(STONE, radius=7)),
        ("tb-square-on", dict(LIT, radius=7)),
        ("tb-square-green", dict(STONE, radius=7, rim=(140, 255, 106), glow=(70, 150, 50))),
        ("tb-round", dict(STONE, radius=None)),
        ("tb-round-on", dict(LIT, radius=None)),
        ("tb-round-free", dict(STONE, radius=None, alpha=0.5, rim=(104, 88, 56))),
        ("tb-auto", dict(radius=None, top=(62, 58, 56), bottom=(15, 15, 18), rim=(125, 106, 66), rim_width=1.5)),
        ("tb-auto-on", dict(radius=None, top=(64, 128, 44), bottom=(14, 40, 10), rim=(150, 255, 116), rim_width=2,
                            glow=(110, 220, 70))),
        ("tb-pvp-on", dict(radius=None, top=(178, 40, 26), bottom=(70, 8, 6), rim=(255, 122, 92), glow=(230, 70, 44))),
        ("tb-combo", dict(radius=None, top=(112, 44, 26), bottom=(34, 11, 7), rim=COMBO_RIM, rim_width=2)),
    ]
    for index, (name, style) in enumerate(large):
        x = index * 226
        pixels[:224, x:x + 224] = plate(224, 224 / 88, None, **style)
        sprites.append((name, x, 0, 224))
    for index, (name, style) in enumerate(small):
        x, y = index % 7 * 143, 226 + index // 7 * 143
        pixels[y:y + 142, x:x + 142] = plate(142, 142 / 48, **style)
        sprites.append((name, x, y, 142))
    write_ozt(THEME / "touch_buttons.OZT", pixels)
    return sprites


if __name__ == "__main__":
    for sheet_name, sprites in (("touch_icons", build_icons()), ("touch_buttons", build_buttons())):
        print(f"@spritesheet {sheet_name.replace('_', '-')}\n{{\n\tsrc: \"{sheet_name}.tga\";")
        for sprite, left, top, side in sprites:
            print(f"\t{sprite}: {left}px {top}px {side}px {side}px;")
        print("}")
