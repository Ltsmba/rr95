#!/usr/bin/env python3
"""Makes the five pictures of the inside of Greasy Pete's Garage, one for each selected bay.

Draws the flat things (signs, posters, bay lines) here, renders the room with garage_room.cpp, mixes the
lamps and finishes the picture like a painting. No game art is used, so the result may be shipped.

    python garage_room.py <output folder> [--samples 3] [--keep <folder for the raw render>]
"""

import argparse
import struct
import subprocess
import tempfile
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = Path(__file__).resolve().parent
MINGW = HERE.parents[1] / ".tools" / "mingw" / "mingw32" / "bin"
FONTS = Path("C:/Windows/Fonts")

# The same numbers as in garage_room.cpp.
LEFT_X, RIGHT_X, ROOF_Y = -4.35, 4.05, 3.35
BAY_X, BAY_STEP, BAY_Z, SLANT = -3.079, 1.068, 4.9, 0.54 / 0.84
WALL, FLOOR = 220, 260          # decal pixels per metre


def font(name, size):
    return ImageFont.truetype(str(FONTS / name), size)


def tilted(page, im, x, y, angle):
    im = im.rotate(angle, Image.BICUBIC, expand=True)
    page.alpha_composite(im, (int(x - im.width / 2), int(y - im.height / 2)))


def sign(w, h, back, ink, lines, face="impact.ttf", border=None):
    im = Image.new("RGBA", (w, h), back)
    d = ImageDraw.Draw(im)
    if border:
        d.rectangle((3, 3, w - 4, h - 4), outline=border, width=4)
    y = 0
    total = sum(size for _, size in lines) * 1.08
    y = (h - total) / 2
    for text, size in lines:
        f = font(face, size)
        d.text((w / 2, y + size * .5), text, ink, f, anchor="mm")
        y += size * 1.08
    return im


def wall(rng):
    im = Image.new("RGBA", (int((RIGHT_X - LEFT_X) * WALL), int(ROOF_Y * WALL)), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    at = lambda x, y: (int((x - LEFT_X) * WALL), int((ROOF_Y - y) * WALL))

    # A pegboard with tool outlines; most of the tools are gone.
    x, y = at(-.10, 2.52)
    d.rectangle((x - 175, y - 10, x + 72, y + 170), (96, 74, 52, 255), outline=(40, 26, 20, 255), width=5)
    for i in range(16):
        for j in range(11):
            d.ellipse((x - 164 + i * 15, y + 2 + j * 15, x - 161 + i * 15, y + 5 + j * 15), (26, 16, 14, 255))
    for i, (long, fat, there) in enumerate([(120, 11, 1), (100, 10, 0), (108, 14, 1), (84, 9, 0), (128, 16, 1), (74, 9, 1)]):
        cx = x - 148 + i * 39
        ink = (150, 142, 140, 255) if there else (190, 170, 130, 255)
        if there:
            d.line((cx, y + 18, cx, y + 18 + long), ink, fat)
            d.ellipse((cx - fat, y + 8, cx + fat, y + 8 + 2 * fat), ink)
            d.rectangle((cx - fat * .35, y + 4, cx + fat * .35, y + 8 + fat), (30, 20, 18, 255))
            d.ellipse((cx - fat * .8, y + 12 + long, cx + fat * .8, y + 12 + long + 1.6 * fat), ink)
        else:
            d.rounded_rectangle((cx - fat * .7, y + 14, cx + fat * .7, y + 18 + long), 6, outline=ink, width=3)

    tilted(im, sign(190, 92, (196, 178, 126, 255), (120, 22, 16, 255), [("NO CREDIT", 40), ("NO REFUNDS", 32)], border=(120, 22, 16, 255)), *at(2.58, 1.98), -5)
    tilted(im, sign(128, 58, (54, 86, 60, 255), (214, 206, 160, 255), [("GR34SY", 42)], border=(190, 184, 140, 255)), *at(3.35, 2.42), 7)
    tilted(im, sign(120, 54, (188, 128, 38, 255), (40, 20, 40, 255), [("RASH 1", 40)], border=(60, 30, 40, 255)), *at(1.54, 1.20), -8)
    tilted(im, sign(150, 60, (176, 164, 142, 255), (150, 30, 20, 255), [("DANGER", 30), ("LIVE PETE", 22)]), *at(3.55, 1.80), 4)

    # A calendar that stopped years ago.
    cal = Image.new("RGBA", (100, 140), (206, 192, 152, 255))
    c = ImageDraw.Draw(cal)
    c.rectangle((6, 6, 93, 66), (150, 64, 34, 255))
    c.polygon([(6, 66), (38, 26), (60, 52), (74, 38), (93, 66)], (64, 34, 54, 255))
    c.ellipse((66, 12, 84, 30), (232, 176, 74, 255))
    c.text((50, 77), "OCT 1995", (60, 30, 30, 255), font("arialbd.ttf", 14), anchor="mm")
    for i in range(7):
        for j in range(4):
            c.rectangle((9 + i * 12, 88 + j * 12, 17 + i * 12, 96 + j * 12), outline=(120, 90, 80, 255))
            if rng.random() < .5:
                c.line((9 + i * 12, 88 + j * 12, 17 + i * 12, 96 + j * 12), (170, 30, 24, 255), 2)
    tilted(im, cal, *at(-2.45, 2.05), 5)

    # Scrawls and drips.
    f = font("Inkfree.ttf", 46)
    note = Image.new("RGBA", (260, 70), (0, 0, 0, 0))
    ImageDraw.Draw(note).text((130, 35), "pete woz ere", (206, 196, 176, 190), f, anchor="mm")
    tilted(im, note, *at(-3.35, 1.62), 6)
    for _ in range(70):
        x, y = rng.integers(0, im.width), rng.integers(0, int(im.height * .8))
        r = int(rng.integers(3, 16))
        layer = Image.new("RGBA", (6 * r, 14 * r), (0, 0, 0, 0))
        q = ImageDraw.Draw(layer)
        q.ellipse((2 * r, r, 4 * r, 3 * r), (24, 14, 14, 110))
        q.line((3 * r, 2 * r, 3 * r, int(rng.integers(4, 13)) * r), (24, 14, 14, 90), max(1, r // 3))
        im.alpha_composite(layer.filter(ImageFilter.GaussianBlur(r / 5)), (int(x), int(y)))
    return im


def floor():
    im = Image.new("RGBA", (10 * FLOOR, 5 * FLOOR), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    at = lambda x, z: ((x + 5) * FLOOR, (8 - z) * FLOOR)
    paint = (212, 176, 74, 255)
    near, far = 4.60, 5.75
    for i in range(6):                          # the lines between the bays
        x = BAY_X + BAY_STEP * (i - .5) + .02
        for a, b in [(near, far)]:
            p, q = at(x + (a - BAY_Z) * SLANT, a), at(x + (b - BAY_Z) * SLANT, b)
            d.line((*p, *q), paint, 20)
    x0 = BAY_X - .5 * BAY_STEP
    d.line((*at(x0 + (far - BAY_Z) * SLANT, far), *at(x0 + 5 * BAY_STEP + (far - BAY_Z) * SLANT, far)), paint, 20)
    for i in range(5):                          # stencilled numbers in front, and a tyre-worn patch in each bay
        x, y = at(BAY_X + BAY_STEP * i + .04, 4.66)
        f = font("STENCIL.TTF" if (FONTS / "STENCIL.TTF").exists() else "impact.ttf", 150)
        glyph = Image.new("RGBA", (170, 190), (0, 0, 0, 0))
        g = ImageDraw.Draw(glyph)
        g.text((85, 95), str(i + 1), (232, 214, 170, 255), f, anchor="mm")
        if i:                                   # the bridges of a stencil
            g.rectangle((82, 0, 87, 62), (0, 0, 0, 0))
            g.rectangle((82, 128, 87, 190), (0, 0, 0, 0))
        glyph = glyph.resize((170, 270))
        im.alpha_composite(glyph, (int(x - 85), int(y - 135)))
    stains = Image.new("RGBA", im.size, (0, 0, 0, 0))
    s = ImageDraw.Draw(stains)
    for i in range(5):
        for k, (r, a) in enumerate([(.17, 150), (.09, 190), (.06, 170)]):
            z = 5.35 + [0, .28, -.35][k]
            x, y = at(BAY_X + BAY_STEP * i + (z - BAY_Z) * SLANT + [0, .16, -.14][(k + i) % 3], z)
            s.ellipse((x - r * FLOOR * 1.2, y - r * FLOOR, x + r * FLOOR * 1.2, y + r * FLOOR), (18, 12, 14, a))
    for x, bend, z0 in [(-1.2, .5, 3.1), (-1.02, .5, 3.1), (1.7, -.9, 3.2)]:      # skid marks
        pts = [at(x + bend * (t / 20) ** 2 + (t / 20) * .5, z0 + t / 20 * 2.6) for t in range(21)]
        s.line(pts, (16, 12, 14, 130), 26)
    im.alpha_composite(stains.filter(ImageFilter.GaussianBlur(5)))
    return im


def raw(im, path):
    path.write_bytes(struct.pack("<ii", *im.size) + im.convert("RGBA").tobytes())


def build(folder):
    exe = folder / "garage_room.exe"
    subprocess.run([str(MINGW / "g++.exe"), "-std=c++17", "-O3", "-march=native", "-ffast-math", "-fopenmp", "-static",
                    str(HERE / "garage_room.cpp"), "-o", str(exe)], check=True, env={"PATH": str(MINGW), "TEMP": str(folder), "TMP": str(folder), "SystemRoot": "C:/Windows"})
    rng = np.random.default_rng(1996)
    raw(wall(rng), folder / "wall.raw")
    raw(floor(), folder / "floor.raw")
    return exe


def render(folder, window=(0, 0, 640, 480), scale=1, samples=3):
    out = folder / "out.raw"
    subprocess.run([str(folder / "garage_room.exe"), *map(str, window), str(scale), str(samples), str(folder / "wall.raw"), str(folder / "floor.raw"), str(out)], check=True)
    w, h = round((window[2] - window[0]) * scale), round((window[3] - window[1]) * scale)
    return np.fromfile(out, np.float32).reshape(h, w, 6, 3)


def paint(layers, bay, rng, scale=1):
    """Mix the lamps for one selected bay (None: all off) and finish the picture."""
    light = np.array([.05] * 5)
    if bay is not None:
        light[bay] = 1.0
    a = layers[:, :, 0] + np.einsum("yxlc,l->yxc", layers[:, :, 1:], light)
    a = np.where(a > .6, .6 + .4 * (1 - np.exp(-(a - .6) / .4)), a)                      # soft highlights
    a = np.clip(a, 0, 1) ** (1 / 2.2)
    a = brush(a, max(1, round(1.4 * scale)))
    h, w = a.shape[:2]
    y, x = np.mgrid[0:h, 0:w]
    tone = a.mean(-1, keepdims=True)
    a = a + (1 - tone) ** 3 * np.array([.030, .004, .034])                               # shadows never go grey
    weave = rng.normal(0, 1, (h + 1, w + 1))
    weave = (weave[1:, 1:] + weave[:-1, 1:] + weave[1:, :-1] + weave[:-1, :-1]) / 2
    a = a + weave[..., None] * .016 * (.4 + tone)
    return Image.fromarray(np.clip(a * 255 + .5, 0, 255).astype(np.uint8), "RGB")


def brush(a, r):
    """A Kuwahara filter: flat dabs with crisp edges, like the brushwork in the game's pictures."""
    def mean(c):
        s = np.pad(c, ((r + 1, r), (r + 1, r)) + ((0, 0),) * (c.ndim - 2), "edge").cumsum(0).cumsum(1)
        n = r + 1
        return (s[n:, n:] - s[:-n, n:] - s[n:, :-n] + s[:-n, :-n]) / (n * n)
    h, w = a.shape[:2]
    m, q = mean(a), mean((a ** 2).sum(-1))
    var = q - (m ** 2).sum(-1)
    total, weight = 0, 0
    for dy in (0, r):
        for dx in (0, r):
            k = 1 / (1e-5 + np.maximum(var[dy:dy + h, dx:dx + w], 0)) ** 2
            total = total + m[dy:dy + h, dx:dx + w] * k[..., None]
            weight = weight + k
    return .35 * a + .65 * total / weight[..., None]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("output", type=Path)
    parser.add_argument("--samples", type=int, default=3)
    parser.add_argument("--keep", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as temporary:
        folder = args.keep or Path(temporary)
        folder.mkdir(parents=True, exist_ok=True)
        build(folder)
        layers = render(folder, samples=args.samples)
        for bay in range(5):
            paint(layers, bay, np.random.default_rng(1996)).save(args.output / f"room-{bay + 1}.png", optimize=True)


if __name__ == "__main__":
    main()
