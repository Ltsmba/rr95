#!/usr/bin/env python3
"""Paint the garage for The Street.

Everything here is drawn from scratch. No pixels come from the game, so the output can be shipped.

    python garage_art.py <output folder>
    python garage_art.py <output folder> --preview <game folder> <preview folder>

Output, all 640x480:
  street-off.png, street-lit.png  the garage with alpha, laid over the player's own Street picture after the two
                                  buildings are slid apart (src/features/garage.c)
The game puts the player's own bikes in the doorway (src/features/garage.c); the previews show it empty.
--preview does the rest of the composition here. Preview pictures contain game art: never ship them.
"""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

W, H = 640, 480
S = 4                                    # supersampling
X0, Y0, X1, Y1 = 168, 110, 412, 480      # painted area in screen pixels
PW, PH = (X1 - X0) * S, (Y1 - Y0) * S
FONTS = Path("C:/Windows/Fonts")
rng = np.random.default_rng(1996)

# Keep these in step with src/features/garage.c.
LEFT_SRC, LEFT_DST = (22, 243), (0, 205)
RIGHT_SRC, RIGHT_DST = (318, 612), (375, 640)
SKY_KEEP = (276, 290)                    # star-free columns that take the stretch
PATCH = (146, 230)

L, R = 208, 372                          # garage walls
MID = (L + R) / 2


def px(x, y):
    return ((x - X0) * S, (y - Y0) * S)


def box(x0, y0, x1, y1):
    return [*px(x0, y0), *px(x1, y1)]


def pts(*points):
    return [px(x, y) for x, y in points]


def layer(color=(0, 0, 0, 0)):
    return Image.new("RGBA", (PW, PH), color)


def mask():
    return Image.new("L", (PW, PH), 0)


def noise(cell_x, cell_y=None, octaves=4):
    """Fractal noise, 0..1."""
    cell_y = cell_y or cell_x
    out, weight, total = np.zeros((PH, PW)), 1.0, 0.0
    for _ in range(octaves):
        w, h = max(2, int(PW / (cell_x * S)) + 2), max(2, int(PH / (cell_y * S)) + 2)
        tile = Image.fromarray((rng.random((h, w)) * 255).astype(np.uint8)).resize((PW, PH), Image.BICUBIC)
        out += np.asarray(tile, float) / 255 * weight
        total += weight
        weight *= 0.55
        cell_x, cell_y = max(cell_x / 2, 0.3), max(cell_y / 2, 0.3)
    out /= total
    return np.clip((out - 0.5) * 1.7 + 0.5, 0, 1)


def mix(a, b, t):
    t = np.asarray(t)[..., None]
    return np.asarray(a, float) * (1 - t) + np.asarray(b, float) * t


def textured(shape_mask, rgb):
    out = Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
    out.putalpha(shape_mask)
    return out


def flat(shape_mask, color, amount=1.0):
    out = Image.new("RGBA", (PW, PH), (*color, 0))
    out.putalpha(shape_mask.point(lambda v: int(v * amount)))
    return out


def blur(image, radius):
    return image.filter(ImageFilter.GaussianBlur(radius * S))


def polygon(*points):
    m = mask()
    ImageDraw.Draw(m).polygon(pts(*points), fill=255)
    return m


def rect(x0, y0, x1, y1):
    m = mask()
    ImageDraw.Draw(m).rectangle(box(x0, y0, x1, y1), fill=255)
    return m


def times(a, b):
    return ImageChops.multiply(a, b)


def yy_xx():
    y, x = np.mgrid[0:PH, 0:PW]
    return y / S + Y0, x / S + X0


YY, XX = yy_xx()


def shade_lines(image, items, color, width, alpha=255):
    d = ImageDraw.Draw(image)
    for a, b in items:
        d.line([*px(*a), *px(*b)], fill=(*color, alpha), width=max(1, int(width * S)))


# ---------------------------------------------------------------- building

PARAPET = [(L, 206), (L, 190), (L + 19, 190), (L + 19, 176), (L + 41, 176), (L + 41, 165),
           (R - 41, 165), (R - 41, 176), (R - 19, 176), (R - 19, 190), (R, 190), (R, 206)]
WALL = PARAPET + [(R, 432), (L, 432)]
SIGN = (L + 25, 203, R - 25, 233)        # the neon board
DOOR = (L + 18, 278, R - 18, 432)        # opening, left top right bottom
CURTAIN = 308                            # how far the shutter hangs down


def building():
    out = layer()
    wall = polygon(*WALL)
    out.alpha_composite(textured(wall, bricks()))

    # Old plaster patch, so the brick is not one even field.
    patch = np.clip((noise(24, 18) - 0.60) * 9, 0, 1) * ((YY > 212) & (YY < 400))
    plaster = mix((104, 90, 150), (140, 122, 184), noise(4)) * (1.12 - 0.5 * np.clip((XX - L) / (R - L), 0, 1))[..., None]
    m = times(Image.fromarray((patch * 190).astype(np.uint8)), wall)
    out.alpha_composite(flat(ImageChops.offset(m, 2, 3), (22, 16, 48), 0.6))
    out.alpha_composite(textured(m, plaster))

    # Corner piers and stone coping along the stepped top.
    d = ImageDraw.Draw(out)
    for x0, x1, tint in ((L, L + 6, 1.15), (R - 6, R, 0.7)):
        stone = mix((92, 78, 146), (132, 114, 184), noise(3)) * tint
        out.alpha_composite(textured(rect(x0, 192, x1, 432), stone * (1.05 - 0.4 * np.clip((YY - 230) / 200, 0, 1))[..., None]))
        for y in range(204, 432, 13):
            d.line([*px(x0, y), *px(x1, y)], fill=(34, 26, 68, 190), width=S // 2)
        edge = x1 if x0 == L else x0
        d.line([*px(edge, 192), *px(edge, 432)], fill=(26, 18, 54, 210), width=int(S * 0.8))
    steps = [(L - 3, 187, L + 21, 192), (L + 16, 173, L + 43, 178), (L + 38, 161, R - 38, 166.5),
             (R - 43, 173, R - 16, 178), (R - 21, 187, R + 3, 192)]
    for i, (x0, y0, x1, y1) in enumerate(steps):
        d.rectangle(box(x0, y1, x1, y1 + 2.6), fill=(18, 12, 44, 170))
        tone = 1.12 - 0.09 * i
        stone = mix((126, 112, 186), (176, 160, 226), noise(4)) * tone
        out.alpha_composite(textured(rect(x0, y0, x1, y1), stone))
        d.line([*px(x0, y0 + 0.4), *px(x1, y0 + 0.4)], fill=(208, 200, 250, 210), width=int(S * 0.8))
        d.line([*px(x0, y1), *px(x1, y1)], fill=(40, 30, 78, 255), width=int(S * 0.7))
    for x, y0, y1 in ((L + 19, 176, 188), (L + 41, 165, 174), (R - 41, 165, 174), (R - 19, 176, 188)):
        d.line([*px(x, y0), *px(x, y1)], fill=(36, 26, 72, 230), width=int(S * 1.1))

    # Stove pipe behind the parapet is drawn first in compose(); a drain pipe runs down the right.
    d.rectangle(box(R - 12.5, 196, R - 9.5, 428), fill=(60, 50, 104, 255))
    d.line([*px(R - 12, 196), *px(R - 12, 428)], fill=(150, 140, 206, 220), width=int(S * 0.7))
    d.line([*px(R - 9.3, 196), *px(R - 9.3, 428)], fill=(16, 10, 38, 255), width=int(S * 0.9))
    for y in (232, 300, 372):
        d.rectangle(box(R - 14, y, R - 8, y + 2.4), fill=(118, 72, 84, 255))
        d.line([*px(R - 14, y), *px(R - 8, y)], fill=(184, 140, 160, 220), width=S // 2)
    return out


def stove_pipe():
    out = layer()
    d = ImageDraw.Draw(out)
    d.rectangle(box(R - 30, 146, R - 24, 180), fill=(58, 48, 96, 255))
    d.line([*px(R - 29.4, 147), *px(R - 29.4, 180)], fill=(142, 136, 206, 230), width=S)
    d.polygon(pts((R - 34, 147), (R - 27, 139.5), (R - 20, 147)), fill=(104, 62, 78, 255))
    d.line([*px(R - 34, 147), *px(R - 27, 139.5)], fill=(196, 168, 214, 230), width=int(S * 0.8))
    d.line([*px(R - 34, 147), *px(R - 20, 147)], fill=(22, 14, 40, 255), width=S)
    return out


# ---------------------------------------------------------------- sign

def sign_font(size):
    for name in ("impact.ttf", "bahnschrift.ttf", "arialbd.ttf"):
        if (FONTS / name).exists():
            return ImageFont.truetype(str(FONTS / name), size)
    raise SystemExit("No sign font found")


def tube(letters, thickness):
    grow = lambda m, r: m.filter(ImageFilter.MaxFilter(2 * int(r * S / 2) + 1))
    shrink = lambda m, r: m.filter(ImageFilter.MinFilter(2 * int(r * S / 2) + 1))
    return ImageChops.subtract(grow(letters, thickness), shrink(letters, thickness))


# ---------------------------------------------------------------- windows, lamps

def windows(lit):
    out = layer()
    d = ImageDraw.Draw(out)
    for n, x0 in enumerate((L + 23, R - 53)):
        x1, y0, y1 = x0 + 30, 243, 264
        d.rectangle(box(x0 - 2, y0 - 2, x1 + 2, y1 + 2), fill=(30, 22, 58, 255))
        glass = mix((22, 30, 72), (58, 86, 140), np.clip((262 - YY) / 24, 0, 1) * noise(6))
        if lit:
            glow = np.clip(1.15 - np.hypot((XX - (x0 + 15)) / 27, (YY - 256) / 20), 0, 1)
            glass = mix((166, 86, 30), (255, 214, 120), glow * (0.7 + 0.3 * noise(5)))
        out.alpha_composite(textured(rect(x0, y0, x1, y1), glass))
        bar = (104, 88, 152, 255) if not lit else (74, 40, 48, 255)
        for i in range(1, 5):
            d.line([*px(x0 + 6 * i, y0), *px(x0 + 6 * i, y1)], fill=bar, width=int(S * 1.1))
        d.line([*px(x0, y0 + 11), *px(x1, y0 + 11)], fill=bar, width=int(S * 1.1))
        # A boarded pane and a broken one.
        if n == 0:
            d.rectangle(box(x0 + 12.6, y0 + 0.8, x0 + 17.4, y0 + 10), fill=(120, 80, 74, 255))
            shade_lines(out, [((x0 + 14.2, y0 + 1), (x0 + 14.2, y0 + 10)), ((x0 + 15.9, y0 + 1), (x0 + 15.9, y0 + 10))], (66, 40, 48), 0.4)
        else:
            d.polygon(pts((x0 + 2, y0 + 12.5), (x0 + 5, y0 + 14), (x0 + 4.2, y0 + 18), (x0 + 5.2, y0 + 21), (x0 + 1.6, y0 + 20), (x0 + 3, y0 + 16)),
                      fill=(10, 8, 28, 255) if not lit else (70, 30, 14, 255))
        d.rectangle(box(x0 - 3.4, y1 + 1.6, x1 + 3.4, y1 + 4.6), fill=(134, 118, 188, 255))
        d.line([*px(x0 - 3.4, y1 + 1.8), *px(x1 + 3.4, y1 + 1.8)], fill=(190, 178, 236, 255), width=S // 2)
        d.line([*px(x0 - 3.4, y1 + 5), *px(x1 + 3.4, y1 + 5)], fill=(18, 12, 40, 220), width=S)
    return out


def lamp(lit):
    """Gooseneck lamp over the shutter."""
    out = layer()
    d = ImageDraw.Draw(out)
    d.arc(box(MID - 1, 236, MID + 13, 258), 180, 360, fill=(26, 18, 48, 255), width=int(S * 2.2))
    d.arc(box(MID - 1, 236, MID + 13, 258), 180, 360, fill=(122, 110, 172, 255), width=int(S * 1.1))
    d.line([*px(MID - 0.2, 247), *px(MID - 0.2, 266)], fill=(98, 86, 146, 255), width=int(S * 1.6))
    x, y = MID + 12.4, 246
    d.polygon(pts((x - 2, y), (x + 2, y), (x + 8.4, y + 9), (x - 8.4, y + 9)), fill=(42, 84, 78, 255))
    d.line([*px(x - 2, y), *px(x - 8.4, y + 9)], fill=(150, 196, 190, 255), width=int(S * 0.8))
    d.ellipse(box(x - 8.4, y + 6.8, x + 8.4, y + 11.2), fill=(255, 240, 190, 255) if lit else (22, 26, 44, 255))
    if lit:
        d.ellipse(box(x - 3.4, y + 7.6, x + 3.4, y + 12.6), fill=(255, 255, 240, 255))
    return out


# ---------------------------------------------------------------- the open door

def workshop_shelf(out, lit, x1):
    """Right of the lamp: a sagging shelf with a crash helmet, an oiler, an oil tin and a petrol can. A chain on its
    sprocket and a worn tyre hang below it."""
    def c(r, g, b):
        return (r, g, b, 255) if lit else (int(r * 0.17) + 7, int(g * 0.17) + 6, int(b * 0.17) + 18, 255)

    ink, shine = c(30, 13, 16), c(255, 222, 160)
    board = 338.5
    shadow = mask()                         # everything stands a little off the wall
    d = ImageDraw.Draw(shadow)
    d.rectangle(box(x1 - 43, board, x1 - 1, board + 5), fill=255)
    d.ellipse(box(x1 - 21, 344, x1 + 1, 369), fill=255)
    d.ellipse(box(x1 - 40, 343, x1 - 26, 357), fill=255)
    out.alpha_composite(flat(blur(shadow, 1.6), (34, 12, 14) if lit else (4, 3, 14), 0.6))
    d = ImageDraw.Draw(out)
    line = lambda points, color, width: d.line(pts(*points), fill=color, width=max(1, int(S * width)), joint="curve")

    # The board, its brackets, and oil that has run down from it.
    d.polygon(pts((x1 - 44, board), (x1 - 22, board + 0.9), (x1 - 1, board - 0.3), (x1 - 1, board + 2.6), (x1 - 22, board + 3.8), (x1 - 44, board + 2.9)), fill=c(74, 36, 24))
    line([(x1 - 44, board), (x1 - 22, board + 0.9), (x1 - 1, board - 0.3)], c(214, 150, 92), 0.5)
    for x in (x1 - 41, x1 - 4):
        line([(x, board + 2), (x, board + 8), (x + (3 if x < x1 - 20 else -3), board + 2.6)], ink, 0.9)
    for x, run in ((x1 - 24, 7), (x1 - 22.4, 4), (x1 - 13, 5)):
        line([(x, board + 1), (x, board + 3 + run)], ink, 0.8)

    # Full-face helmet, looking left: scuffed white with a red stripe.
    hx, hy = x1 - 37, board - 6.6
    d.ellipse(box(hx - 7, hy - 7.2, hx + 7, hy + 6.4), fill=ink)
    d.polygon(pts((hx - 7.4, hy + 1), (hx - 7, hy + 6.8), (hx + 4.5, hy + 6.8), (hx + 6, hy)), fill=ink)
    d.ellipse(box(hx - 6.1, hy - 6.4, hx + 6.2, hy + 5.2), fill=c(188, 172, 148))
    d.polygon(pts((hx - 6.4, hy + 1.6), (hx - 6, hy + 5.8), (hx + 3.8, hy + 5.8), (hx + 5.4, hy + 1)), fill=c(158, 140, 118))
    d.chord(box(hx - 6.1, hy - 6.4, hx + 6.2, hy + 5.2), 232, 318, fill=c(158, 34, 32))
    d.polygon(pts((hx - 6.8, hy - 2.4), (hx + 0.6, hy - 2.8), (hx + 1.8, hy - 0.2), (hx + 0.4, hy + 2), (hx - 6.8, hy + 1.8)), fill=c(20, 22, 34))
    line([(hx - 5.8, hy - 1.5), (hx - 1, hy - 1.7)], c(130, 170, 190), 0.6)
    for p, q in (((2.4, 2.8), (4.6, -0.8)), ((3.4, 3.4), (5.2, 0.6)), ((-1.4, 4.8), (2, 3.4))):      # it has met the road
        line([(hx + p[0], hy + p[1]), (hx + q[0], hy + q[1])], c(84, 62, 56), 0.5)
    line([(hx - 5, hy + 4.2), (hx - 2.6, hy + 4.2)], ink, 0.6)

    # Pump oiler with its long spout.
    ox = x1 - 23
    line([(ox + 0.4, board - 6), (ox + 1.6, board - 11), (ox + 5.4, board - 15.6)], ink, 1.5)
    line([(ox + 0.4, board - 6), (ox + 1.6, board - 11), (ox + 5.2, board - 15.3)], c(190, 176, 160), 0.6)
    d.polygon(pts((ox - 4.8, board + 0.8), (ox - 4.4, board - 4.4), (ox - 1, board - 8), (ox + 1.8, board - 8), (ox + 4.4, board - 4.4), (ox + 4.8, board + 0.8)), fill=ink)
    d.polygon(pts((ox - 3.9, board), (ox - 3.5, board - 4), (ox - 0.6, board - 7), (ox + 1.4, board - 7), (ox + 3.5, board - 4), (ox + 3.9, board)), fill=c(58, 92, 72))
    line([(ox - 2.6, board - 0.6), (ox - 2.4, board - 3.6), (ox - 0.4, board - 6)], c(160, 206, 170), 0.6)
    line([(ox - 3.6, board - 3.9), (ox + 3.6, board - 3.9)], c(28, 50, 44), 0.5)

    # Petrol can: pressed cross, handle, cap, rust along the foot.
    jx0, jx1, jy = x1 - 14.6, x1 - 3, board - 13
    line([(jx0 + 3, jy), (jx0 + 3.6, jy - 2.4), (jx0 + 8.6, jy - 2.4), (jx0 + 9.2, jy)], ink, 1.2)
    d.rectangle(box(jx0 - 0.4, jy - 2.6, jx0 + 2.4, jy + 1), fill=ink)
    d.polygon(pts((jx0 - 0.8, jy), (jx1 - 1.6, jy - 0.6), (jx1 + 0.8, jy + 2), (jx1 + 0.8, board + 0.4), (jx0 - 0.8, board + 0.6)), fill=ink)
    d.polygon(pts((jx0 + 0.1, jy + 0.9), (jx1 - 1.8, jy + 0.3), (jx1 - 0.1, jy + 2.3), (jx1 - 0.1, board - 0.4), (jx0 + 0.1, board - 0.2)), fill=c(150, 36, 28))
    for p, q in (((jx0 + 2, jy + 3), (jx1 - 2, board - 2.4)), ((jx1 - 2, jy + 3), (jx0 + 2, board - 2.4))):
        line([p, q], c(92, 16, 20), 1.1)
        line([(p[0], p[1] - 0.6), (q[0], q[1] - 0.6)], c(196, 88, 62), 0.35)
    line([(jx0 + 0.7, board - 1), (jx0 + 0.7, jy + 1.6), (jx1 - 2, jy + 1)], c(240, 124, 92), 0.45)
    d.polygon(pts((jx0 + 0.1, board - 0.2), (jx0 + 0.1, board - 2.4), (jx0 + 3, board - 1.4), (jx0 + 6, board - 2.8), (jx0 + 8, board - 1.2), (jx1 - 0.1, board - 2.2), (jx1 - 0.1, board - 0.4)), fill=c(104, 52, 30))

    # Drive chain hung over a sprocket.
    sx, sy, r = x1 - 33, 350, 6
    line([(sx - r - 0.6, sy), (sx - r + 0.4, sy + 13), (sx - 1.4, sy + 18), (sx + 3, sy + 13), (sx + r + 0.6, sy)], ink, 1.7)
    for i in range(24):
        a = i * np.pi / 12
        d.ellipse(box(sx + r * np.cos(a) - 0.8, sy + r * np.sin(a) - 0.8, sx + r * np.cos(a) + 0.8, sy + r * np.sin(a) + 0.8), fill=ink)
    d.ellipse(box(sx - r, sy - r, sx + r, sy + r), fill=c(120, 104, 96), outline=ink, width=int(S * 0.7))
    for a in np.arange(5) * 2 * np.pi / 5 - np.pi / 2:
        d.ellipse(box(sx + 3.5 * np.cos(a) - 1, sy + 3.5 * np.sin(a) - 1, sx + 3.5 * np.cos(a) + 1, sy + 3.5 * np.sin(a) + 1), fill=ink)
    d.ellipse(box(sx - 1.5, sy - 1.5, sx + 1.5, sy + 1.5), fill=ink)
    d.arc(box(sx - r + 0.7, sy - r + 0.7, sx + r - 0.7, sy + r - 0.7), 190, 300, fill=shine, width=max(1, int(S * 0.45)))

    # Worn tyre on a nail, the wall showing through the middle.
    tx, ty, wide, high = x1 - 11, 356, 10.6, 12
    ring, tread = mask(), ImageDraw.Draw(out)
    dr = ImageDraw.Draw(ring)
    for a in np.linspace(0, 2 * np.pi, 23)[:-1]:
        dr.ellipse(box(tx + wide * np.cos(a) - 1.1, ty + high * np.sin(a) - 1.1, tx + wide * np.cos(a) + 1.1, ty + high * np.sin(a) + 1.1), fill=255)
    dr.ellipse(box(tx - wide, ty - high, tx + wide, ty + high), fill=255)
    dr.ellipse(box(tx - 5.6, ty - 6.6, tx + 5.6, ty + 6.6), fill=0)
    rubber = mix((20, 13, 18), (62, 44, 42), noise(3)) if lit else mix((8, 6, 22), (18, 15, 38), noise(3))
    out.alpha_composite(textured(ring, rubber))
    tread.arc(box(tx - wide + 1.2, ty - high + 1.2, tx + wide - 1.2, ty + high - 1.2), 185, 315, fill=c(150, 112, 88), width=int(S * 0.7))
    tread.arc(box(tx - 6.6, ty - 7.6, tx + 6.6, ty + 7.6), 20, 150, fill=c(116, 82, 66), width=int(S * 0.5))
    # Years of greasy fingers over all of it.
    grime = np.clip(noise(4) * 2.0 - 0.75, 0, 1) * ((XX > x1 - 46) & (XX < x1) & (YY > 320) & (YY < 372))
    out.alpha_composite(flat(arr(grime * 0.72), (42, 20, 18) if lit else (6, 4, 18)))

def interior(lit):
    out = layer()
    x0, y0, x1, y1 = DOOR
    door = rect(x0, y0, x1, y1)
    floor = 377
    if lit:
        reach = np.clip(1.16 - np.hypot((XX - MID) / 98, (YY - 326) / 92), 0, 1)
        back = mix((58, 22, 24), (255, 196, 104), reach ** 1.35)
        ground = mix((62, 28, 26), (226, 146, 74), np.clip(1.15 - np.hypot((XX - MID) / 84, (YY - 396) / 40), 0, 1))
    else:
        back = mix((8, 7, 25), (32, 28, 70), np.clip(1.0 - np.hypot((XX - MID) / 96, (YY - 335) / 90), 0, 1) * 0.8)
        ground = mix((14, 12, 36), (50, 42, 90), np.clip((YY - floor) / 55, 0, 1))
    # Vertical boards on the back wall, a stained floor.
    plank = (XX - x0) / 8.4
    seam = np.clip(1 - np.minimum(plank % 1, 1 - plank % 1) / 0.07, 0, 1) * 0.42
    tone = 0.78 + 0.26 * rng.random(64)[np.clip(plank, 0, 63).astype(int)]
    back = back * (tone * (1 - seam))[..., None]
    ground = ground * (0.62 + 0.62 * noise(16, 4))[..., None]
    rgb = np.where((YY < floor)[..., None], back, ground) * (0.84 + 0.3 * noise(7))[..., None]
    out.alpha_composite(textured(door, rgb))
    d = ImageDraw.Draw(out)
    ink = (44, 18, 20, 255) if lit else (7, 5, 22, 255)
    wood = (118, 60, 34, 255) if lit else (26, 21, 54, 255)
    edge = (255, 206, 128, 255) if lit else (62, 56, 112, 255)
    # Roof beam, pegboard with tools, a bench with a vice and cans.
    d.rectangle(box(x0, 311, x1, 315), fill=ink)
    d.rectangle(box(x0 + 6, 319, x0 + 44, 346), fill=wood, outline=ink, width=S)
    for i, (h, w) in enumerate(((17, 1.6), (12, 2.6), (20, 1.5), (14, 2.2), (10, 3), (18, 1.6))):
        x = x0 + 11 + i * 5.6
        d.line([*px(x, 323), *px(x, 323 + h)], fill=ink, width=int(S * w))
        d.ellipse(box(x - 2, 321, x + 2, 325), fill=ink)
    d.rectangle(box(x0 + 3, 358, x0 + 48, 362), fill=wood)
    d.line([*px(x0 + 3, 358), *px(x0 + 48, 358)], fill=edge, width=S // 2)
    for x in (x0 + 7, x0 + 44):
        d.rectangle(box(x - 1.4, 366, x + 1.4, 383), fill=ink)
    d.rectangle(box(x0 + 24, 352, x0 + 35, 358), fill=ink)
    d.rectangle(box(x0 + 30, 349, x0 + 40, 353), fill=ink)
    workshop_shelf(out, lit, x1)
    d = ImageDraw.Draw(out)
    # Hanging lamp.
    d.line([*px(MID, y0), *px(MID, 319)], fill=ink, width=int(S * 0.7))
    if lit:
        bulb = mask()
        ImageDraw.Draw(bulb).ellipse(box(MID - 15, 312, MID + 15, 342), fill=255)
        out.alpha_composite(flat(times(blur(bulb, 7), door), (255, 236, 170), 0.95))
        d = ImageDraw.Draw(out)
    d.ellipse(box(MID - 4, 322, MID + 4, 329), fill=(255, 255, 238, 255) if lit else (48, 44, 84, 255))
    d.polygon(pts((MID - 2, 317), (MID + 2, 317), (MID + 10, 325), (MID - 10, 325)), fill=ink)
    d.line([*px(MID - 10, 325), *px(MID + 10, 325)], fill=edge, width=S // 2)
    if not lit:
        fall = np.clip(1 - (YY - CURTAIN) / 46, 0, 1) * 0.75 + np.clip(1 - (XX - x0) / 14, 0, 1) * 0.5
        out.alpha_composite(flat(times(Image.fromarray((np.clip(fall, 0, 1) * 235).astype(np.uint8)), door), (5, 3, 20)))
    return out

# ---------------------------------------------------------------- things on the pavement

def clutter(lit):
    out = layer()
    d = ImageDraw.Draw(out)
    glow = (255, 190, 110) if lit else (128, 116, 184)
    # Tyres on the left pier.
    for i, y in enumerate((431, 423.5, 416)):
        x = L + 6.5 + (0.9 if i == 1 else 0)
        d.ellipse(box(x - 10.5, y - 5.4, x + 10.5, y + 4.6), fill=(10, 8, 26, 255))
        d.arc(box(x - 10.5, y - 5.4, x + 10.5, y + 4.6), 190, 300, fill=(108, 98, 160, 255), width=S // 2)
        d.arc(box(x - 10.5, y - 5.4, x + 10.5, y + 4.6), 300, 380, fill=(*glow, 255), width=int(S * (1.0 if lit else 0.5)))
    d.ellipse(box(L + 0.6, 411.6, L + 12.4, 417.6), fill=(26, 21, 52, 255), outline=(84, 74, 134, 255), width=S // 2)
    # Oil drum on the right.
    x0, x1, top, low = R - 15, R + 1, 401, 433
    drum = mix((116, 30, 50), (48, 12, 40), np.clip((XX - x0) / (x1 - x0), 0, 1) ** 0.8) * (0.8 + 0.4 * noise(4))[..., None]
    if lit:
        drum = mix(drum, (255, 150, 74), np.clip(1 - (XX - x0) / 5, 0, 1) * 0.75)
    body = rect(x0, top, x1, low - 2)
    ImageDraw.Draw(body).ellipse(box(x0, low - 5, x1, low + 1.5), fill=255)
    out.alpha_composite(textured(body, drum))
    for y in (411, 421):
        d.arc(box(x0, y - 3, x1, y + 3), 0, 180, fill=(38, 8, 30, 255), width=S)
        d.arc(box(x0, y - 4, x1, y + 2), 20, 160, fill=(206, 96, 104, 160), width=S // 2)
    d.ellipse(box(x0, top - 3.2, x1, top + 3.2), fill=(86, 32, 58, 255), outline=(168, 116, 156, 255), width=S // 2)
    d.ellipse(box(x0 + 9, top - 1.2, x0 + 12.4, top + 0.8), fill=(20, 8, 22, 255))
    return out


def ground_shadow():
    m = mask()
    d = ImageDraw.Draw(m)
    d.polygon(pts((L - 9, 426), (R + 7, 426), (R + 10, 435), (MID, 440), (L - 11, 435)), fill=215)
    return flat(blur(m, 2.0), (14, 9, 40))


def ramp(lit):
    out = layer()
    x0, x1 = DOOR[0], DOOR[2]
    shape = polygon((x0 - 3, 430), (x1 + 3, 430), (x1 + 11, 442), (x0 - 11, 442))
    concrete = mix((74, 62, 122), (112, 98, 164), noise(6)) * (0.86 + 0.2 * np.clip((YY - 430) / 12, 0, 1))[..., None]
    if lit:
        hot = np.clip(1.15 - np.hypot((XX - MID) / 90, (YY - 428) / 22), 0, 1)
        concrete = mix(concrete, (255, 190, 104), hot * 0.82)
    out.alpha_composite(textured(shape, concrete))
    shade_lines(out, [((x0 - 11, 442), (x1 + 11, 442))], (28, 20, 60), 0.9, 210)
    oil = polygon((MID - 24, 434), (MID - 10, 432.6), (MID + 2, 435), (MID - 8, 438.4), (MID - 22, 437))
    out.alpha_composite(flat(blur(oil, 0.7), (16, 10, 34), 0.6))
    return out


def spill():
    """Light on the pavement and the air around the door when the garage is picked."""
    out = layer()
    fan = polygon((DOOR[0], 432), (DOOR[2], 432), (DOOR[2] + 30, 474), (DOOR[0] - 30, 474))
    fade = np.clip(1.08 - (YY - 430) / 42, 0, 1) * np.clip(1.3 - np.abs(XX - MID) / 108, 0, 1)
    out.alpha_composite(flat(times(blur(fan, 4), Image.fromarray((fade * 255).astype(np.uint8))), (255, 176, 88), 0.62))
    return out


def halos():
    out = layer()
    m = mask()
    ImageDraw.Draw(m).rectangle(box(SIGN[0] + 6, SIGN[1] + 6, SIGN[2] - 6, SIGN[3] - 6), fill=255)
    out.alpha_composite(flat(blur(m, 11), (60, 255, 130), 0.40))
    cone = polygon((MID + 4, 256), (MID + 21, 256), (MID + 46, 312), (MID - 22, 312))
    fade = Image.fromarray((np.clip(1.05 - (YY - 254) / 58, 0, 1) * 255).astype(np.uint8))
    out.alpha_composite(flat(times(blur(cone, 3), fade), (255, 222, 140), 0.42))
    door = rect(DOOR[0], CURTAIN, DOOR[2], 430)
    around = times(blur(door, 9), ImageChops.invert(blur(door, 0.6)))
    out.alpha_composite(flat(around, (255, 158, 70), 0.42))
    return out


# ---------------------------------------------------------------- assembly

def bulge(image):
    """The street is painted through a fisheye. Bow the garage's roof and base the same way."""
    a = np.asarray(image).astype(float)
    a[..., :3] *= a[..., 3:] / 255
    out = np.zeros_like(a)
    x = np.arange(PW)
    u = (x / S + X0 - MID) / ((R - L) / 2)
    y = np.arange(PH)
    v = (y / S + Y0 - 300) / 135
    # Rows: the middle of the roof sits higher and the middle of the base lower.
    for col in range(PW):
        lift = (1 - min(u[col] ** 2, 1.7)) * 4.2 * S
        src = np.clip(y - v * lift, 0, PH - 1.001)
        i = src.astype(int)
        f = (src - i)[:, None]
        out[:, col] = a[i, col] * (1 - f) + a[i + 1, col] * f
    a, out = out, np.zeros_like(a)
    for row in range(PH):
        push = (1 - min(v[row] ** 2, 1.0)) * 2.4 * S
        src = np.clip(x - np.clip(u, -1.2, 1.2) * push, 0, PW - 1.001)
        i = src.astype(int)
        f = (src - i)[:, None]
        out[row] = a[row, i] * (1 - f) + a[row, i + 1] * f
    alpha = np.maximum(out[..., 3:], 1e-6)
    out[..., :3] = np.clip(out[..., :3] / alpha * 255, 0, 255)
    return Image.fromarray(out.astype(np.uint8), "RGBA")


# ---------------------------------------------------------------- years of neglect

D0, DT, D1, DB = DOOR


def seed(n):
    """Each part restarts the noise, so stains stay put when the lights change."""
    global rng
    rng = np.random.default_rng(n)


def arr(a):
    return Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8))


RUST, SOOT = (122, 56, 50), (16, 11, 32)


def curve(points, closed=True, steps=8):
    """Catmull-Rom through the points, so painted shapes have no hard corners."""
    p = np.array(points, float)
    p = np.vstack([p[-1], p, p[0], p[1]]) if closed else np.vstack([p[0], p, p[-1]])
    out = []
    for i in range(1, len(p) - 2):
        for t in np.linspace(0, 1, steps, endpoint=False):
            out.append(0.5 * (2 * p[i] + (p[i + 1] - p[i - 1]) * t + (2 * p[i - 1] - 5 * p[i] + 4 * p[i + 1] - p[i + 2]) * t * t
                              + (3 * p[i] - p[i - 1] - 3 * p[i + 1] + p[i + 2]) * t ** 3))
    if not closed:
        out.append(p[-2])
    return [tuple(q) for q in out]


def on(out, art):
    """Lay art over out, but only where out is already painted."""
    art.putalpha(times(art.getchannel("A"), out.getchannel("A")))
    out.alpha_composite(art)


def turn(image, angle, x, y):
    return image.rotate(angle, Image.BICUBIC, center=px(x, y))


def bricks():
    seed(11)
    height, width = 4.6, 10.5
    row = np.floor((YY - 160) / height).astype(int)
    shift = (row % 2) * width / 2
    col = np.floor((XX - L + shift) / width).astype(int)
    r, c = np.clip(row, 0, 79), np.clip(col, 0, 63)
    tone, hue, gone = (rng.random((80, 64))[r, c] for _ in range(3))
    wob = (noise(2.5) - 0.5) * 0.15
    fx, fy = ((XX - L + shift) / width + wob) % 1, ((YY - 160) / height + wob * 2) % 1
    mortar = np.clip(np.maximum(1 - fx / 0.08, 1 - fy / 0.2), 0, 1)
    base = mix((58, 42, 96), (128, 88, 150), tone * 0.7 + noise(3) * 0.4)
    base = mix(base, (128, 54, 66), (hue > 0.72) * 0.6)
    base = mix(base, (64, 60, 84), (hue < 0.14) * 0.6)
    base = mix(base, (30, 24, 58), mortar * 0.85)
    base = mix(base, (150, 126, 184), np.clip(1 - np.abs(fy - 0.28) / 0.1, 0, 1) * 0.16)
    hole = (gone < 0.04) & (mortar < 0.4)
    base = np.where(hole[..., None], mix((8, 5, 18), (40, 28, 52), np.clip(fy - 0.45, 0, 1) * noise(1.5)), base)
    base *= (1.14 - 0.5 * np.clip((XX - L) / (R - L), 0, 1))[..., None]
    return base * (0.86 + 0.3 * noise(1.1, 1.1, 2))[..., None]


def streaks(items, color, strength):
    """Runs of rust or muck: (x, top, length, half width)."""
    total, fibre, wander = np.zeros((PH, PW)), noise(0.9, 45, 3), (noise(8, 30) - 0.5) * 5
    for x, y, length, half in items:
        fall = np.clip((YY - y) / length, 0, 1)
        across = np.exp(-((XX - x - wander * fall) / (half * (1 - 0.45 * fall))) ** 2)
        total = np.maximum(total, across * (1 - fall) ** 0.8 * (YY >= y))
    return flat(arr(total * (0.35 + 1.1 * fibre) * strength), color)


def crack(out, x, y, steps, lean, width):
    path = [(x, y)]
    for _ in range(steps):
        x, y = x + rng.uniform(-3.6, 3.6) + lean, y + rng.uniform(1.6, 5)
        path.append((x, y))
    art = layer()
    d = ImageDraw.Draw(art)
    d.line(pts(*[(a + 0.8, b + 0.3) for a, b in path]), fill=(150, 128, 188, 130), width=int(S * width * 0.6), joint="curve")
    for i in range(len(path) - 1):
        d.line(pts(*path[i:i + 2]), fill=(7, 4, 16, 255), width=max(1, int(S * width * (1 - 0.7 * i / len(path)))))
        if i % 3 == 1:
            a, b = path[i]
            d.line(pts((a, b), (a + rng.uniform(-6, 6), b + rng.uniform(1, 5))), fill=(7, 4, 16, 230), width=max(1, int(S * width * 0.4)))
    on(out, art)


def walls():
    out = building()
    seed(21)
    # Render that has come away in sheets.
    n = noise(20, 26, 5)
    sheet = np.clip((n - 0.545) * 22, 0, 1) * (YY > 200)
    face = mix((86, 78, 120), (140, 126, 166), noise(3)) * (1.05 - 0.45 * np.clip((XX - L) / (R - L), 0, 1))[..., None]
    face = mix(face, (74, 62, 74), np.clip(noise(12) * 2 - 0.9, 0, 1) * 0.7)
    on(out, flat(ImageChops.offset(arr(sheet), 3, 5), (8, 5, 18), 0.75))
    on(out, textured(arr(sheet), face))
    lip = np.clip(sheet * (1 - np.roll(sheet, 4, 0)) * 2, 0, 1)
    on(out, flat(arr(lip), (184, 170, 210), 0.6))
    # Knocked-off corners, then the raw edge.
    alpha = out.getchannel("A")
    cut = ImageDraw.Draw(alpha)
    cut.polygon(pts((R - 24, 140), (R - 24, 185), (R - 17, 189), (R - 15, 195), (R - 9, 196), (R - 7, 203), (R - 2, 205), (R - 1, 211), (R + 9, 212), (R + 9, 140)), fill=0)
    out.putalpha(alpha)
    raw = ImageChops.subtract(alpha, ImageChops.offset(alpha, 0, 6))
    on(out, flat(times(raw, arr((YY < 215) * 1.0)), (62, 40, 62), 0.55))
    seed(31)
    crack(out, L + 14, 200, 15, 0.2, 1.2)
    crack(out, R - 22, 206, 17, 0.5, 1.2)
    return out


def muck(out):
    """Rust, water and soot over whatever is painted so far."""
    seed(41)
    rust = [(L + 28, 232, 40, 1.6), (R - 28, 232, 46, 1.8), (R - 11, 235, 60, 2.2), (R - 11, 303, 56, 2.0), (L + 25, 268, 26, 1.4), (R - 24, 268, 34, 1.5)]
    rust += [(L + 8, 193, 70, 2.4), (R - 37, 178, 40, 2.2), (L + 44, 268, 22, 2.0), (R - 48, 268, 24, 2.2), (MID, 236, 34, 2.0), (L + 52, 232, 26, 1.4), (D0 - 2, 284, 90, 1.8), (D1 + 2, 284, 80, 1.8)]
    on(out, streaks(rust, RUST, 1.05))
    dark = [(L + 20, 192, 80, 5), (R - 45, 178, 60, 6), (MID + 6, 167, 40, 7), (L + 46, 178, 50, 5)] + [(L + 4, 200, 160, 7), (R - 6, 200, 170, 7), (MID - 24, 167, 60, 7)]
    on(out, streaks(dark, SOOT, 0.62))
    rise = np.clip((YY - 315) / 95, 0, 1) * np.clip(noise(9, 16) * 2.2 - 0.45, 0, 1)
    blotch = np.clip(noise(22, 34) * 2.6 - 1.25, 0, 1) * 0.42
    outside = 1 - ((XX > D0) & (XX < D1) & (YY > 300))
    on(out, flat(arr(np.maximum(rise * 0.72, blotch) * outside), SOOT))
    speck = np.clip(noise(1.1, 1.1, 2) * 7 - 5.0, 0, 1) * outside
    on(out, flat(arr(speck * 0.35), (8, 4, 14)))


def font(size, *names):
    for name in (*names, "segoeprb.ttf", "comicbd.ttf", "impact.ttf"):
        if (FONTS / name).exists():
            return ImageFont.truetype(str(FONTS / name), size)


def words(text, f, x0, y0, x1, y1, gap=0.0):
    """One mask per letter, together fitted to the box."""
    wide = [f.getlength(c) for c in text]
    total, x, out = int(sum(wide) + gap * len(text)) + 200, 100.0, []
    for c, w in zip(text, wide):
        m = Image.new("L", (total, f.size * 3), 0)
        ImageDraw.Draw(m).text((x, f.size // 2), c, font=f, fill=255)
        out.append(m)
        x += w + gap
    both = out[0]
    for m in out[1:]:
        both = ImageChops.lighter(both, m)
    b = both.getbbox()
    size, at = (int((x1 - x0) * S), int((y1 - y0) * S)), tuple(int(v) for v in px(x0, y0))
    fitted = []
    for m in out:
        full = mask()
        full.paste(m.crop(b).resize(size, Image.LANCZOS), at)
        fitted.append(full)
    return fitted


def merge(masks):
    out = masks[0]
    for m in masks[1:]:
        out = ImageChops.lighter(out, m)
    return out


def name_board(lit):
    """Greasy Pete's, slapped on by hand."""
    seed(51)
    x0, y0, x1, y1 = L + 15, 173, R - 15, 197
    ragged = [(x0, y0 + 1), (x0 + 40, y0 - 0.5), (x0 + 88, y0 + 0.8), (x1, y0), (x1 + 0.8, y1 - 3), (x1 - 5, y1), (x0 + 70, y1 + 0.6), (x0 + 6, y1), (x0 - 0.6, y1 - 6)]
    shape = polygon(*ragged)
    out = layer()
    out.alpha_composite(flat(blur(ImageChops.offset(shape, 7, 13), 1.0), (5, 3, 14), 0.8))
    wave = np.sin((XX - x0) / 3.1 * 2 * np.pi) * 0.5 + 0.5
    tin = mix((74, 78, 98), (150, 148, 172), wave * 0.55 + noise(6) * 0.5)
    rot = np.clip(noise(9, 7) * 1.7 - 0.62, 0, 1)
    tin = mix(tin, mix((74, 36, 48), (138, 70, 54), noise(2)), rot * 0.9) * (0.78 + 0.45 * noise(1))[..., None]
    out.alpha_composite(textured(shape, tin))
    d = ImageDraw.Draw(out)
    d.line(pts(*ragged[:4]), fill=(200, 190, 214, 190), width=int(S * 0.7))
    d.line(pts(*ragged[-4:]), fill=(20, 12, 28, 230), width=int(S * 0.9))
    text = merge(words("Greasy Pete's", font(60 * S // 2, "segoeprb.ttf", "Inkfree.ttf"), x0 + 6, y0 + 2.5, x1 - 7, y1 - 1.5))
    text = text.filter(ImageFilter.MaxFilter(3))
    drips = mask()
    dd = ImageDraw.Draw(drips)
    a = np.asarray(text)
    for x in rng.uniform(x0 + 8, x1 - 32, 9):
        column = np.nonzero(a[:, int((x - X0) * S)] > 128)[0]
        if len(column):
            top, run = column[-1] / S + Y0 - 1, rng.uniform(2.5, 7)
            dd.line([*px(x, top), *px(x, top + run)], fill=255, width=int(S * 0.8))
            dd.ellipse(box(x - 0.65, top + run - 0.8, x + 0.65, top + run + 0.8), fill=255)
    text = ImageChops.lighter(text, drips)
    worn = np.clip(1.25 - np.clip(noise(2.2) * 3 - 2.05, 0, 1), 0, 1)
    out.alpha_composite(flat(ImageChops.offset(text, 3, 3), (14, 8, 20), 0.85))
    out.alpha_composite(flat(times(text, arr(worn)), (246, 226, 150) if lit else (226, 216, 196)))
    d = ImageDraw.Draw(out)
    for x, y in ((x0 + 3, y0 + 4), (x1 - 4, y1 - 5), (x0 + 4, y1 - 4)):
        d.ellipse(box(x - 1, y - 1, x + 1, y + 1), fill=(40, 24, 34, 255), outline=(168, 150, 176, 255), width=S // 3)
    return turn(out, 2.2, x0 + 10, y0 + 12)


def neon(lit):
    seed(61)
    x0, y0, x1, y1 = SIGN
    out = layer()
    shape = rect(x0, y0, x1, y1)
    out.alpha_composite(flat(blur(ImageChops.offset(shape, 8, 12), 0.9), (5, 3, 14), 0.8))
    board = mix((14, 30, 38), (34, 60, 62), noise(6)) if not lit else mix((14, 44, 34), (32, 88, 60), noise(6))
    rot = np.clip(noise(7, 9) * 1.8 - 0.85 + np.clip((YY - y1 + 8) / 8, 0, 1) * 0.35, 0, 1)
    board = mix(board, mix((66, 32, 42), (130, 62, 48), noise(2)), rot * 0.88) * (0.75 + 0.5 * noise(1))[..., None]
    out.alpha_composite(textured(shape, board))
    d = ImageDraw.Draw(out)
    d.rectangle(box(x0, y0, x1, y1), outline=(36, 20, 32, 255), width=int(S * 1.5))
    d.line([*px(x0, y0), *px(x1, y0)], fill=(148, 118, 136, 255), width=int(S * 0.8))
    each = words("GARAGE", sign_font(40 * S), x0 + 7, y0 + 5, x1 - 7, y1 - 5, 3.2 * S)
    dead = {3: 0.25}
    for i, letter in enumerate(each):
        line, core, power = tube(letter, 1.2), tube(letter, 0.5), dead.get(i, 1.0) if lit else 0.0
        out.alpha_composite(flat(ImageChops.offset(line, 3, 4), (4, 5, 14), 0.75))
        out.alpha_composite(flat(line, (96, 124, 116)))
        out.alpha_composite(flat(core, (150, 176, 160), 0.6))
        if power:
            out.alpha_composite(flat(letter, (30, 150, 84), 0.5 * power))
            out.alpha_composite(flat(blur(line, 1.6), (70, 255, 130), 0.95 * power))
            out.alpha_composite(flat(line, (120, 255, 150), power))
            out.alpha_composite(flat(blur(core, 0.15), (236, 255, 226), power))
    d = ImageDraw.Draw(out)
    sag = [(x1 - 6, y1), (x1 - 3, y1 + 8), (x1 + 4, y1 + 6), (x1 + 8, y1 - 8)]
    d.line(pts(*curve(sag, False)), fill=(10, 6, 16, 255), width=int(S * 0.9), joint="curve")
    d.line(pts(*curve([(x0 + 4, y1), (x0 + 2, y1 + 5), (x0 + 5, y1 + 14)], False)), fill=(10, 6, 16, 255), width=int(S * 0.8), joint="curve")
    return turn(out, -2.0, x0 + 4, y0)


def plank(out, a, b, half, tint):
    (ax, ay), (bx, by) = a, b
    n = np.array([-(by - ay), bx - ax]) / np.hypot(bx - ax, by - ay) * half
    shape = polygon((ax + n[0], ay + n[1]), (bx + n[0], by + n[1]), (bx - n[0] + 0.8, by - n[1]), (ax - n[0] - 0.6, ay - n[1]))
    out.alpha_composite(flat(ImageChops.offset(shape, 3, 6), (5, 3, 12), 0.8))
    wood = mix((58, 38, 46), (138, 98, 94), noise(9, 1.0)) * tint
    out.alpha_composite(textured(shape, wood))
    d = ImageDraw.Draw(out)
    d.line(pts((ax - n[0], ay - n[1]), (bx - n[0], by - n[1])), fill=(178, 142, 142, 170), width=S // 2)
    for t in (0.07, 0.93):
        x, y = ax + (bx - ax) * t, ay + (by - ay) * t
        d.ellipse(box(x - 0.6, y - 0.6, x + 0.6, y + 0.6), fill=(18, 10, 18, 255))


def window_damage(lit):
    seed(71)
    out = windows(lit)
    seed(72)
    a, b, y0, y1 = L + 23, R - 53, 243, 264
    panes = ImageChops.lighter(rect(a, y0, a + 30, y1), rect(b, y0, b + 30, y1))
    filth = np.clip(noise(5) * 1.7 - 0.45 + np.clip((YY - 254) / 14, 0, 0.5), 0, 1)
    out.alpha_composite(flat(times(arr(filth), panes), (52, 30, 18) if lit else (30, 24, 34), 0.75))
    d = ImageDraw.Draw(out)
    d.polygon(pts((b + 11, y0 + 1), (b + 25, y0 + 2), (b + 24, y0 + 15), (b + 10, y0 + 14)), fill=(126, 88, 70, 255))
    for p, q in (((b + 9, y0 + 3), (b + 14, y0 + 0.4)), ((b + 22, y0 + 0.6), (b + 27, y0 + 4)), ((b + 8.6, y0 + 12), (b + 13, y0 + 16))):
        d.line(pts(p, q), fill=(176, 166, 178, 255), width=int(S * 1.5))
    plank(out, (a - 4, y0 + 6), (a + 34, y0 + 3), 2.7, 1.0)
    plank(out, (a - 3, y0 + 13), (a + 33, y0 + 17), 2.7, 0.86)
    return out


def shutter(lit):
    seed(81)
    out = layer()
    drop, base = 8.0, 305
    t = np.clip((XX - D0) / (D1 - D0), 0, 1)
    low = lambda x: base + drop * (x - D0) / (D1 - D0) + 1.4 * np.sin((x - D0) / (D1 - D0) * np.pi * 2.3)
    dents, light = np.zeros((PH, PW)), np.zeros((PH, PW))
    for x, y, r, k in ((D0 + 88, 293, 11, 1.0), (D0 + 30, 298, 9, 0.8), (D0 + 60, 288, 7, 0.7), (D0 + 112, 300, 9, 1.0))[:3]:
        bump = np.exp(-(((XX - x) / r) ** 2 + ((YY - y) / (r * 0.7)) ** 2)) * k
        dents += bump * 2.6
        light += bump * ((XX - x) + (YY - y)) / r * 0.55
    phase = ((YY - DT - drop * t * np.clip((YY - DT) / 30, 0, 1) + dents) / 4.6) % 1
    metal = mix((34, 28, 62), (136, 124, 172), np.sin(phase * np.pi) ** 0.7 * (0.6 + 0.5 * noise(7)))
    metal *= ((1.08 - 0.4 * t) * (1 + light) * (0.75 + 0.5 * noise(0.9)))[..., None]
    rot = np.clip(noise(7, 14) * 1.7 - 0.72 + np.clip((YY - 290) / 20, 0, 1) * 0.4, 0, 1)
    metal = mix(metal, metal * 0.35 + mix((62, 28, 38), (112, 52, 44), noise(2)), rot * 0.85)
    if lit:
        warm = np.clip(1 - np.hypot((XX - (MID + 12)) / 50, (YY - 270) / 40), 0, 1) * (0.55 + 0.6 * noise(8))
        metal = mix(metal, metal * (1.45, 1.25, 0.8) + (58, 38, 4), warm)
    edge = [(x, low(x)) for x in np.linspace(D0, D1, 24)]
    curtain = polygon((D0, DT), (D1, DT), *reversed(edge))
    out.alpha_composite(textured(curtain, metal))
    # Graffiti: a dark halo under bright paint, so it reads at game size.
    tag = layer()
    scrawl = merge(words("PETE OWES ME", font(60, "segoeprb.ttf"), D0 + 8, 282.5, D1 - 9, 299, 5))
    runs = ImageDraw.Draw(scrawl)
    for x in (D0 + 21, D0 + 47, D0 + 72, D0 + 103):
        runs.line([*px(x, 297), *px(x, 297 + rng.uniform(3, 7))], fill=230, width=int(S * 0.8))
    tag.alpha_composite(flat(blur(scrawl.filter(ImageFilter.MaxFilter(7)), 0.5), (14, 8, 28), 0.7))
    tag.alpha_composite(flat(scrawl.filter(ImageFilter.MaxFilter(3)), (255, 84, 140)))
    tag.putalpha(times(times(tag.getchannel("A"), curtain), arr(1.15 - np.clip(noise(2) * 2.6 - 1.6, 0, 0.5))))
    out.alpha_composite(blur(tag, 0.15))
    d = ImageDraw.Draw(out)
    d.line(pts(*[(x, y - 0.8) for x, y in edge]), fill=(70, 50, 74, 255), width=int(S * 3.2), joint="curve")
    d.line(pts(*[(x, y - 2.2) for x, y in edge]), fill=(156, 138, 172, 220), width=int(S * 0.6), joint="curve")
    d.line(pts(*[(x, y + 0.9) for x, y in edge]), fill=(226, 158, 88, 255) if lit else (5, 3, 14, 255), width=int(S * 0.9), joint="curve")
    for a, b, tone in ((D0 - 4.5, D0, 1.0), (D1, D1 + 4.5, 0.68)):
        out.alpha_composite(textured(rect(a, DT - 5, b, 432), mix((78, 66, 112), (138, 122, 172), noise(3, 7)) * tone))
    out.alpha_composite(textured(rect(D0 - 4.5, DT - 5, D1 + 4.5, DT), mix((82, 68, 112), (150, 134, 180), noise(4))))
    chips = np.clip(noise(2.4, 5) * 5 - 2.9, 0, 1) * ((XX < D0) | (XX > D1) | (YY < DT))
    on(out, flat(arr(chips), (92, 44, 48), 0.85))
    d = ImageDraw.Draw(out)
    d.line([*px(D0, DT + 0.6), *px(D1, DT + 0.6)], fill=(10, 6, 24, 240), width=int(S * 1.6))
    for x, tint in ((D0 - 4.6, 24), (D1 + 4.6, 16)):
        d.line([*px(x, DT - 5), *px(x, 432)], fill=(tint, tint // 2, tint + 14, 255), width=S // 2)
    return out


def poster(out, x, y, w, h, angle, paper, lines, torn):
    art = layer()
    d = ImageDraw.Draw(art)
    shape = [(x, y), (x + w, y), (x + w, y + h), (x, y + h)]
    if torn:
        shape = [(x, y), (x + w * 0.6, y), (x + w * 0.72, y + h * 0.16), (x + w, y + h * 0.22), (x + w, y + h), (x + w * 0.4, y + h * 0.9), (x, y + h)]
    d.polygon(pts(*shape), fill=(*paper, 255))
    size = h / (len(lines) + 0.6)
    for i, (text, ink) in enumerate(lines):
        m = merge(words(text, sign_font(60), x + w * 0.1, y + size * (i + 0.25), x + w * 0.9, y + size * (i + 1.0)))
        art.alpha_composite(flat(m, ink))
    dirt = arr(np.clip(noise(3) * 1.6 - 0.65, 0, 1))
    art.alpha_composite(flat(times(dirt, art.getchannel("A")), (44, 30, 40), 0.75))
    shadow = art.getchannel("A")
    out.alpha_composite(turn(flat(ImageChops.offset(shadow, 3, 4), (4, 2, 10), 0.7), angle, x, y))
    out.alpha_composite(turn(art, angle, x, y))


def hubcap(out, x, y, r):
    d = ImageDraw.Draw(out)
    d.ellipse(box(x - r + 1, y - r + 1.6, x + r + 1, y + r + 1.6), fill=(5, 3, 12, 220))
    d.ellipse(box(x - r, y - r, x + r, y + r), fill=(96, 88, 118, 255), outline=(26, 18, 34, 255), width=int(S * 0.8))
    for a in np.linspace(0, 2 * np.pi, 8)[:-1]:
        d.line(pts((x, y), (x + r * 0.78 * np.cos(a), y + r * 0.78 * np.sin(a))), fill=(34, 26, 48, 255), width=int(S * 0.9))
    d.arc(box(x - r * 0.9, y - r * 0.9, x + r * 0.9, y + r * 0.9), 180, 300, fill=(206, 196, 222, 255), width=int(S * 0.7))
    d.ellipse(box(x - r * 0.3, y - r * 0.3, x + r * 0.3, y + r * 0.3), fill=(142, 74, 56, 255))


def junk(lit):
    seed(91)
    out = layer()
    out.alpha_composite(turn(lamp(lit), 7, MID, 247))
    poster(out, L - 1, 322, 13, 19, 2, (178, 160, 150), (("BIKE", (150, 30, 40)), ("RASH", (24, 16, 34)), ("SAT", (24, 16, 34))), False)
    poster(out, L + 0.5, 343, 14, 18, -5, (150, 142, 96), (("LOST", (30, 18, 24)), ("TEETH", (150, 30, 40))), True)
    poster(out, MID - 27, 246, 21, 13, 5, (192, 180, 160), (("NO", (150, 26, 34)), ("REFUNDS", (28, 18, 30))), False)
    hubcap(out, L + 13, 218, 6)
    out.alpha_composite(clutter(lit))
    d = ImageDraw.Draw(out)
    run = curve([(R - 16, 198), (R - 21, 212), (R - 15, 226), (R - 12, 252)], False)
    d.line(pts(*run), fill=(9, 5, 15, 255), width=int(S * 0.9), joint="curve")
    return out


def warp(image):
    """Nothing in this building is straight any more: slow wobble, a sagging roof and a lean."""
    seed(101)
    a = np.asarray(image).astype(float)
    a[..., :3] *= a[..., 3:] / 255
    size = 2.6 * S
    dx, dy = (noise(26, 30, 2) - 0.5) * size, (noise(30, 24, 2) - 0.5) * size
    high = np.clip((300 - YY) / 120, 0, 1)
    dy = dy - 3.2 * S * high * np.exp(-((XX - (MID + 16)) / 38) ** 2)
    dx = dx + 1.0 * S * high
    keep = np.clip((np.abs(XX - MID) - 62) / 20, 0, 1) * 0.6     # the side walls must still meet the neighbours
    dx = dx * (1 - keep)
    y, x = np.mgrid[0:PH, 0:PW]
    sy, sx = np.clip(y + dy, 0, PH - 1.001), np.clip(x + dx, 0, PW - 1.001)
    iy, ix = sy.astype(int), sx.astype(int)
    fy, fx = (sy - iy)[..., None], (sx - ix)[..., None]
    out = (a[iy, ix] * (1 - fx) + a[iy, ix + 1] * fx) * (1 - fy) + (a[iy + 1, ix] * (1 - fx) + a[iy + 1, ix + 1] * fx) * fy
    out[..., :3] = np.clip(out[..., :3] / np.maximum(out[..., 3:], 1e-6) * 255, 0, 255)
    return Image.fromarray(out.astype(np.uint8), "RGBA")


def pavement(lit):
    seed(111)
    out = layer()
    out.alpha_composite(ground_shadow())
    if lit:
        out.alpha_composite(spill())
    out.alpha_composite(ramp(lit))
    # Oil that has run out of the door, thin at the edges, with splashes round it.
    n = noise(18, 5, 3)
    reach = np.hypot((XX - (MID - 12)) / 56, (YY - 439) / 7.5) + (n - 0.5) * 1.5
    for x, y, r in ((MID - 74, 440, 5), (MID + 48, 444, 7), (MID + 62, 437, 3), (MID - 50, 449, 4)):
        reach = np.minimum(reach, np.hypot((XX - x) / r, (YY - y) / (r * 0.3)) + (n - 0.5) * 0.6)
    slick = blur(arr(np.clip((1 - reach) * 3.5, 0, 1) * np.clip((YY - 429) / 2, 0, 1)), 0.35)
    out.alpha_composite(flat(slick, (12, 9, 28), 0.82))
    sheen = np.clip(noise(20, 2.6, 2) * 2.2 - 1.05, 0, 1)
    glow = mix((78, 150, 116), (226, 146, 78), np.clip((XX - MID + 44) / 60, 0, 1)) if lit else mix((70, 78, 158), (112, 78, 144), noise(12))
    out.alpha_composite(textured(times(slick, arr(sheen * 0.55)), glow))
    return out


def paint(lit):
    seed(1)
    solid = walls()
    muck(solid)
    solid.alpha_composite(window_damage(lit))
    solid.alpha_composite(neon(lit))
    solid.alpha_composite(name_board(lit))
    seed(2)
    solid.alpha_composite(interior(lit))
    if lit:      # smoke in the doorway
        seed(3)
        fog = np.clip(noise(22, 12) * 1.8 - 0.55, 0, 1) * np.clip((390 - YY) / 70, 0, 1) * ((XX > D0) & (XX < D1) & (YY > 295))
        solid.alpha_composite(flat(arr(fog * 0.4), (214, 160, 92)))
    solid.alpha_composite(shutter(lit))
    solid.alpha_composite(junk(lit))
    seed(4)
    late = streaks([(L + 30, 236, 26, 1.2), (R - 30, 236, 30, 1.4), (D0 + 40, 283, 26, 1.8), (D0 + 96, 283, 30, 2.0)], RUST, 0.75)
    on(solid, late)
    rgb = Image.blend(solid.convert("RGB"), solid.convert("RGB").filter(ImageFilter.ModeFilter(5)), 0.4)
    alpha = solid.getchannel("A")
    grain = np.random.default_rng(7).normal(0, 6, (PH // S, PW // S)).astype(np.float32)
    grain = np.asarray(Image.fromarray(grain).resize((PW, PH), Image.BICUBIC))
    solid = warp(textured(alpha, np.asarray(rgb, float) + grain[..., None]))
    alpha = solid.getchannel("A")
    back = turn(stove_pipe(), -5, R - 27, 180)
    edge = ImageChops.lighter(alpha, back.getchannel("A")).filter(ImageFilter.MaxFilter(2 * S + 1))
    whole = pavement(lit)
    whole.alpha_composite(flat(times(blur(edge, 1.0), arr((YY < 425) * 1.0)), (20, 15, 56), 0.85))
    whole.alpha_composite(back)
    whole.alpha_composite(solid)
    if lit:
        whole.alpha_composite(halos())
    a = np.asarray(bulge(whole)).astype(np.float32)
    a[..., :3] *= a[..., 3:] / 255
    small = np.stack([np.asarray(Image.fromarray(a[..., c]).resize((PW // S, PH // S), Image.LANCZOS)) for c in range(4)], -1)
    small[..., :3] /= np.maximum(small[..., 3:], 1e-3) / 255
    full = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    full.paste(Image.fromarray(np.clip(small, 0, 255).astype(np.uint8), "RGBA"), (X0, Y0))
    return full


def column_map(upper):
    """Destination column to source column. The upper rows stretch star-free sky; the ground stretches evenly."""
    dst = [LEFT_DST[0], LEFT_DST[1], RIGHT_DST[0], RIGHT_DST[1]]
    src = [LEFT_SRC[0], LEFT_SRC[1], RIGHT_SRC[0], RIGHT_SRC[1]]
    if upper:
        a, b = LEFT_DST[1] + SKY_KEEP[0] - LEFT_SRC[1], RIGHT_DST[0] - (RIGHT_SRC[0] - SKY_KEEP[1])
        dst, src = dst[:2] + [a, b] + dst[2:], src[:2] + list(SKY_KEEP) + src[2:]
    return np.interp(np.arange(W) + 0.5, dst, src) - 0.5


def spread(picture):
    a = np.asarray(picture, float)
    out = np.empty_like(a)
    for rows, upper in ((slice(0, 415), True), (slice(415, H), False)):
        s = np.clip(column_map(upper), 0, W - 1.001)
        i = s.astype(int)
        f = (s - i)[None, :, None]
        out[rows] = a[rows][:, i] * (1 - f) + a[rows][:, i + 1] * f
    # The stretched sky would show as streaks: average it down the column and put the paint grain back.
    a, b = LEFT_DST[1] + SKY_KEEP[0] - LEFT_SRC[1], RIGHT_DST[0] - (RIGHT_SRC[0] - SKY_KEEP[1])
    sky, reach = out[:190, a:b].copy(), 7
    total = np.zeros_like(sky)
    for dy in range(-reach, reach + 1):
        total += sky[np.clip(np.arange(190) + dy, 0, 189)]
    grain = np.random.default_rng(3).integers(-3, 4, (190, b - a, 1))
    out[:190, a:b] = total / (2 * reach + 1) + grain
    return Image.fromarray(np.clip(out + 0.5, 0, 255).astype(np.uint8), "RGB")


def preview(game, folder, off, lit):
    folder.mkdir(parents=True, exist_ok=True)
    images = game / "IMAGES"
    street = Image.open(images / "STREET.RRI").convert("RGB")
    for name, patch, art in (("klub", "KLUB", off), ("garage", None, lit), ("olley", "OLLEY", off), ("home", "HOME", off)):
        scene = street.copy()
        if patch:
            scene.paste(Image.open(images / "STREET" / f"{patch}.RRI").convert("RGB"), PATCH)
        scene = spread(scene).convert("RGBA")
        scene.alpha_composite(art)
        scene = scene.convert("RGB")
        scene.save(folder / f"{name}.png")
        scene.resize((W * 2, H * 2), Image.LANCZOS).save(folder / f"{name}_x2.png")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("output", type=Path)
    parser.add_argument("--preview", nargs=2, type=Path, metavar=("GAME", "FOLDER"))
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    off, lit = paint(False), paint(True)
    off.save(args.output / "street-off.png", optimize=True)
    lit.save(args.output / "street-lit.png", optimize=True)
    if args.preview:
        preview(args.preview[0], args.preview[1], off, lit)


if __name__ == "__main__":
    main()
