#!/usr/bin/env python3
"""Paint the bike stat bars (speed, handling, toughness, nitro). Our own work: no game art is used.

    python stat_bars.py <folder for stat-bars.png>

One picture, three panels of 234 x 84 menu units one above the other, at 4 pixels per unit:
the empty channels, the paint of four full bars, and the nitro row of a bike without nitro.
src/features/bike_stats.c lays them over each other and cuts the paint at the bike's value.
"""

import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

# Keep these in step with src/features/bike_stats.c.
UNIT, WIDE, HIGH, ROWS = 4, 234, 84, 4
BAR_X, BAR_W, BAR_H, ROW_Y, PITCH, SLANT = 99, 126, 13, 5, 20, 0.42

PAINT = [((196, 26, 10), (255, 122, 26)),       # speed: hot red to orange
         ((196, 120, 6), (255, 214, 48)),       # handling: hazard yellow
         ((58, 104, 26), (158, 204, 62)),       # toughness: army green
         ((10, 70, 190), (70, 214, 255))]       # nitro: electric blue

rng = np.random.default_rng(1996)
w, h = WIDE * UNIT, HIGH * UNIT
yy, xx = np.mgrid[0:h, 0:w].astype(float) + 0.5


def noise(cell, squeeze=1.0):
    """Smooth noise, 0 to 1. squeeze above 1 draws it out sideways, like brush marks."""
    small = rng.random((max(2, int(h / cell)) + 2, max(2, int(w / (cell * squeeze))) + 2)).astype(np.float32)
    return np.asarray(Image.fromarray(small).resize((w, h), Image.BICUBIC)).clip(0, 1)


def smooth(x):
    return np.clip(x, 0, 1) ** 2 * (3 - 2 * np.clip(x, 0, 1))


def inside(row, grow):
    """How far each pixel is inside a row's slanted channel, in pixels; grow makes the shape bigger."""
    top = (ROW_Y + row * PITCH) * UNIT
    middle = top + BAR_H * UNIT / 2
    lean = -(yy - middle) * SLANT
    left, right = BAR_X * UNIT + lean - grow, (BAR_X + BAR_W) * UNIT + lean + grow
    side = 1 / np.hypot(1, SLANT)
    return np.minimum(np.minimum((xx - left) * side, (right - xx) * side),
                      np.minimum(yy - top + grow, top + BAR_H * UNIT + grow - yy))


def over(canvas, colour, alpha):
    """Straight colour over a premultiplied canvas."""
    alpha = np.clip(alpha, 0, 1)[..., None]
    colour = np.broadcast_to(np.asarray(colour, float), canvas.shape[:2] + (3,))
    canvas[..., :3] = canvas[..., :3] * (1 - alpha) + colour * alpha
    canvas[..., 3:] = canvas[..., 3:] * (1 - alpha) + 255 * alpha


def channel(canvas, row, dead=False):
    top = (ROW_Y + row * PITCH) * UNIT
    down = (yy - top) / (BAR_H * UNIT)
    over(canvas, (0, 0, 0), 0.75 * smooth(np.roll(np.roll(inside(row, 11), 7, 0), 6, 1) / 9))     # shadow
    rim, hole = inside(row, 9), inside(row, 0)
    grain = noise(3, 9)
    steel = (92 + 70 * grain - 62 * np.clip(down, 0, 1))[..., None] * np.array([1.0, 0.95, 0.88])
    rust = smooth((noise(26, 1.5) - (0.38 if dead else 0.52)) * 4)[..., None]
    steel = steel * (1 - rust) + (np.array([122, 60, 26]) * (0.55 + 0.6 * grain[..., None])) * rust
    if dead:
        steel = steel * 0.55
    over(canvas, steel, smooth(rim))
    over(canvas, (226, 214, 190), (0.18 if dead else 0.6) * smooth(rim) * smooth((3.5 - rim) / 2) * (down < 0.4) * (0.4 + grain))
    over(canvas, (12, 9, 8), smooth(hole + 1.5))
    over(canvas, (44, 38, 34), 0.8 * smooth(hole) * smooth((down - 0.45) * 2) * (0.5 + 0.5 * noise(5, 6)))


paint_noise, streak, chips = noise(7, 5), noise(2.2, 26), noise(4.5, 1.3)
empty, full, dead = (np.zeros((h, w, 4)) for _ in range(3))
edge = np.minimum(np.minimum(xx, w - xx), np.minimum(yy, h - yy)) + 26 * (noise(16) - 0.5)
over(empty, (0, 0, 0), 0.40 * smooth(edge / 34))

for row, (low, high) in enumerate(PAINT):
    channel(empty, row)
    top = (ROW_Y + row * PITCH) * UNIT
    down = (yy - top) / (BAR_H * UNIT)
    along = np.clip((xx + (yy - top - BAR_H * UNIT / 2) * SLANT) / UNIT - BAR_X, 0, BAR_W) / BAR_W
    hole = inside(row, -2)
    colour = np.array(low) * (1 - along[..., None]) + np.array(high) * along[..., None]
    colour = colour * (1.18 - 0.62 * np.clip(down, 0, 1) + 0.30 * (streak - 0.5) + 0.16 * (paint_noise - 0.5))[..., None]
    shine = np.exp(-((down - 0.24) / 0.09) ** 2) * (0.30 + 0.5 * streak)
    colour = colour + (np.array([255, 246, 222]) - colour) * shine[..., None]
    notch = np.abs((along * 10 + 0.5) % 1 - 0.5) * BAR_W / 10 * UNIT       # a cut every tenth
    colour = colour * (1 - 0.72 * smooth((2.6 - notch) / 1.6) * (along > 0.03) * (along < 0.97))[..., None]
    worn = smooth((chips - 0.73 - 0.02 * np.clip(hole, 0, 10)) * 9)
    over(full, np.clip(colour, 0, 255), smooth(hole) * (1 - 0.85 * worn))

# No nitro: a dead channel with a strip of old tape across it and NONE in marker.
channel(dead, 3, dead=True)
top, middle = (ROW_Y + 3 * PITCH) * UNIT, (ROW_Y + 3 * PITCH + BAR_H / 2) * UNIT
hatch = ((xx + yy * 1.0) / 26) % 1
over(dead, (74, 70, 66), 0.55 * smooth(inside(3, -3)) * smooth((np.abs(hatch - 0.5) - 0.24) * 14) * (0.5 + 0.5 * paint_noise))
centre = (BAR_X + BAR_W / 2) * UNIT
tape_edge = 92 + 7 * (noise(3) - 0.5) - np.abs(xx - centre + (yy - middle) * 0.1)
tape = np.minimum(tape_edge, 21 - np.abs(yy - middle + (xx - centre) * 0.025))
over(dead, np.array([128, 122, 108]) * (0.72 + 0.34 * streak + 0.14 * paint_noise)[..., None], smooth(tape / 1.5) * 0.96)
mark = Image.new("L", (w * 2, h * 2))
draw = ImageDraw.Draw(mark)
letters = {"N": [[(0, 1), (0.04, 0), (0.96, 1), (1, 0)]], "O": [[(0.5, 0), (0.9, 0.2), (1, 0.55), (0.8, 0.95), (0.4, 1), (0.04, 0.75), (0.06, 0.25), (0.5, 0), (0.75, 0.05)]],
           "E": [[(1, 0.02), (0.03, 0), (0, 1), (1, 0.97)], [(0.02, 0.5), (0.8, 0.46)]]}
for i, letter in enumerate("NONE"):
    x0, y0 = (centre - 62 + i * 33) * 2, (middle - 12 + (1.5 if i % 2 else -1)) * 2
    for stroke in letters[letter]:
        draw.line([(x0 + x * 23 * 2, y0 + y * 25 * 2) for x, y in stroke], fill=255, width=11, joint="curve")
mark = np.asarray(mark.filter(ImageFilter.GaussianBlur(1.2)).resize((w, h), Image.LANCZOS)) / 255
over(dead, (26, 21, 20), mark * (0.72 + 0.28 * streak))

panels = np.concatenate([empty, full, dead])
alpha = panels[..., 3:]
straight = np.where(alpha > 0, panels[..., :3] * 255 / np.maximum(alpha, 1e-6), 0)
out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
Image.fromarray(np.concatenate([straight, alpha], -1).clip(0, 255).round().astype(np.uint8), "RGBA").save(out / "stat-bars.png", optimize=True)
