"""Shared pieces for the Lost & Found mock-ups. Pictures are 1280x960, twice the game's 640x480; colours are 0..255 floats."""
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops

W, H = 1280, 960
ROOT = str(__import__('pathlib').Path(__file__).resolve().parents[3])
G = ROOT + r'\game\IMAGES' + '\\'
rng = np.random.default_rng(7)


def load(name, scale=2.0, box=None):
    im = Image.open(G + name.replace('/', '\\') + '.RRI').convert('RGB')
    if box: im = im.crop(box)
    return im.resize((round(im.width * scale), round(im.height * scale)), Image.LANCZOS)


def A(im): return np.asarray(im, float)
def I(a): return Image.fromarray(np.clip(a, 0, 255).astype('uint8'))
def blur(m, r): return A(I(m * 255).filter(ImageFilter.GaussianBlur(r))) / 255 if m.max() <= 1.01 else A(I(m).filter(ImageFilter.GaussianBlur(r)))


def fbm(w, h, cx, cy, octaves=5):
    out, amp, tot = np.zeros((h, w)), 1.0, 0
    for o in range(octaves):
        nx, ny = max(2, int(w / cx * 2 ** o)), max(2, int(h / cy * 2 ** o))
        n = Image.fromarray(rng.random((min(ny, h) + 1, min(nx, w) + 1)).astype('float32'))
        out += amp * np.asarray(n.resize((w, h), Image.BICUBIC)); tot += amp; amp *= 0.55
    out /= tot
    return (out - out.min()) / (out.max() - out.min())


def curve(p, steps=10):
    """Closed Catmull-Rom through the points."""
    p = np.array(p, float); n = len(p); out = []
    for i in range(n):
        a, b, c, d = p[i - 1], p[i], p[(i + 1) % n], p[(i + 2) % n]
        for t in np.linspace(0, 1, steps, endpoint=False):
            out.append(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return [tuple(q) for q in out]


def cutout(name, outline, box, scale, holes=(), shrink=1, feather=1.2, sharpen=60):
    """An RGBA piece of a game picture, enlarged. The outline is in the picture's own pixels."""
    x0, y0, x1, y1 = box
    art = load(name, scale, box)
    if sharpen: art = art.filter(ImageFilter.UnsharpMask(2.2, sharpen, 2))
    m = Image.new('L', art.size, 0); d = ImageDraw.Draw(m)
    d.polygon([((x - x0) * scale, (y - y0) * scale) for x, y in curve(outline)], fill=255)
    for hole in holes: d.polygon([((x - x0) * scale, (y - y0) * scale) for x, y in curve(hole)], fill=0)
    for _ in range(shrink): m = m.filter(ImageFilter.MinFilter(3))
    m = m.filter(ImageFilter.GaussianBlur(feather))
    art.putalpha(m)
    return art


def grade(piece, light=(1, 1, 1), shade=(0.35, 0.28, 0.55), side=1, amount=0.6, low=0.55, edge=0.35):
    """Falls into purple shade away from the light and towards the bottom, with a dark rim to kill any old background."""
    a = A(piece); rgb, al = a[..., :3], a[..., 3] / 255
    h, w = al.shape; yy, xx = np.mgrid[0:h, 0:w]
    s = (xx / w) if side > 0 else 1 - xx / w
    t = np.clip((1 - s) * amount + np.clip(yy / h - 0.45, 0, 1) * low * 1.6, 0, 1)[..., None]
    rgb = rgb * (np.array(light) * (1 - t) + np.array(shade) * t)
    core = blur(np.where(al > 0.95, 1.0, 0.0), 5)
    rgb *= (1 - edge * np.clip(1.35 - core * 1.5, 0, 1))[..., None]
    return Image.fromarray(np.dstack([np.clip(rgb, 0, 255), al * 255]).astype('uint8'), 'RGBA')


def put(scene, piece, x, y, shadow=(18, 14, 0.6)):
    """Pastes with a soft shadow on whatever is behind."""
    if shadow:
        dx, soft, dark = shadow
        m = Image.new('L', scene.size, 0); m.paste(piece.getchannel('A'), (x + dx, y + dx // 2))
        k = 1 - dark * A(m.filter(ImageFilter.GaussianBlur(soft)))[..., None] / 255
        scene = I(A(scene) * k)
    scene = scene.convert('RGBA'); top = Image.new('RGBA', scene.size); top.paste(piece, (x, y))
    return Image.alpha_composite(scene, top).convert('RGB')


def fill(a, mask, rounds=9):
    """Fills the masked part from its surroundings, coarse to fine."""
    m = (mask < 0.5).astype(float)
    levels = [(a * m[..., None], m)]
    for _ in range(rounds):
        c, w = levels[-1]; h2, w2 = max(1, c.shape[0] // 2), max(1, c.shape[1] // 2)
        if min(c.shape[:2]) < 3: break
        c2 = np.dstack([np.asarray(Image.fromarray(c[..., k].astype('float32')).resize((w2, h2), Image.BOX)) for k in range(3)])
        levels.append((c2, np.asarray(Image.fromarray(w.astype('float32')).resize((w2, h2), Image.BOX)).astype(float)))
    cur = levels[-1][0] / np.maximum(levels[-1][1], 1e-6)[..., None]
    for c, w in reversed(levels[:-1]):
        up = np.dstack([np.asarray(Image.fromarray(cur[..., k].astype('float32')).resize((c.shape[1], c.shape[0]), Image.BICUBIC)) for k in range(3)])
        f = np.clip(w, 0, 1)[..., None]
        cur = np.where(f > 0.02, c / np.maximum(f, 0.02) * f + up * (1 - f), up)
    return cur


def shape(points, soft=0, smooth=False):
    m = Image.new('L', (W, H), 0); ImageDraw.Draw(m).polygon(curve(points) if smooth else points, fill=255)
    if soft: m = m.filter(ImageFilter.GaussianBlur(soft))
    return A(m) / 255


def wood(w, h, plank, base=(104, 62, 44), dark=(20, 12, 24), vertical=False, dirt=1.0):
    """Old filthy boards: uneven grain, gaps, stains, scratches, nails."""
    if vertical: return np.transpose(wood(h, w, plank, base, dark, False, dirt), (1, 0, 2))
    yy, xx = np.mgrid[0:h, 0:w].astype(float)
    k = np.floor(yy / plank).astype(int); n = k.max() + 2; off = rng.random(n) * 997
    long1, long2, warp = fbm(w, h, 380, 9, 4), fbm(w, h, 700, 22, 3), fbm(w, h, 300, 70, 3) * 60
    ring = 0.5 + 0.5 * np.sin((yy + warp) * 0.24 + off[k])
    tone = 0.5 + 0.75 * (long1 - 0.5) + 0.35 * (long2 - 0.5) + 0.12 * (ring - 0.5) + (rng.random(n)[k] - 0.5) * 0.3
    stain = fbm(w, h, 170, 90, 5); tone *= 1 - dirt * 0.75 * np.clip((stain - 0.45) * 3, 0, 1)
    gap = yy % plank + 3 * (fbm(w, h, 120, 40, 3) - 0.5)
    tone *= np.clip(np.abs(gap - 2) / 5, 0.05, 1); tone += 0.10 * np.exp(-((gap - 8) / 2.5) ** 2)
    marks = Image.new('L', (w, h), 128); d = ImageDraw.Draw(marks)
    for _ in range(int(w * h / 16000 * dirt)):
        x, y, l = rng.random() * w, rng.random() * h, 20 + rng.random() * 110; ang = rng.normal(0, 0.35)
        d.line((x, y, x + l * np.cos(ang), y + l * np.sin(ang)), fill=int(rng.choice([60, 80, 190, 205])), width=int(rng.integers(1, 3)))
    for i in range(n):
        for _ in range(2):
            x, y = rng.random() * w, i * plank + plank * rng.choice([0.25, 0.75]); d.ellipse((x - 3, y - 3, x + 3, y + 3), fill=20)
    tone += (A(marks.filter(ImageFilter.GaussianBlur(0.8))) - 128) / 128 * 0.35
    hue = 0.75 + 0.5 * fbm(w, h, 260, 160, 3)[..., None]
    col = np.array(base) * hue + np.array([46, 40, 84]) * (1 - hue) * 0.9
    return np.array(dark) + (col * 1.7 - np.array(dark)) * np.clip(tone, 0, 1)[..., None]

def light(a, x, y, rx, ry, color=(255, 196, 104), gain=1.0, floor=0.34):
    yy, xx = np.mgrid[0:a.shape[0], 0:a.shape[1]]
    g = np.exp(-(((xx - x) / rx) ** 2 + ((yy - y) / ry) ** 2))[..., None]
    c = np.array(color) / 255
    return a * (floor + (1 - floor) * g * (0.55 + 0.75 * gain * c)) + np.array(color) * g * 0.055 * gain


def counter(scene, top, lip, tint=(112, 66, 46), glow=(640, 1.0)):
    """A scarred bar-top across the foot of the picture, lit from above."""
    a = A(scene); n = H - top
    b = wood(W, n, 62, tint)
    b[lip - 5:lip + 5] = b[lip - 5:lip + 5] * 0.55 + np.array([200, 140, 110]) * 0.24 * fbm(W, 10, 60, 10, 3)[..., None]
    b[lip + 5:] *= 0.52; b[lip + 5:lip + 26] *= np.linspace(0.35, 1, 21)[:, None, None]
    xx = np.arange(W); g = np.exp(-((xx - glow[0]) / 520.0) ** 2)[None, :, None] * glow[1]
    b = b * (0.36 + 0.8 * g) * np.array([0.98, 0.9, 1.08])
    rings = Image.new('L', (W, n), 0); d = ImageDraw.Draw(rings)
    for x, y, s in ((300, 26, 58), (880, 34, 66), (930, 20, 60)): d.ellipse((x - s, y - s // 4, x + s, y + s // 4), outline=150, width=4)
    b *= 1 - 0.5 * A(rings.filter(ImageFilter.GaussianBlur(1.5)))[..., None] / 255
    a[top:] = b
    a[top - 26:top] *= np.linspace(1, 0.42, 26)[:, None, None]
    return I(a)


def finish(scene, grain=2.2, vig=0.42):
    a = A(scene); yy, xx = np.mgrid[0:H, 0:W]
    r = np.sqrt(((xx - W / 2) / (W / 2)) ** 2 + ((yy - H / 2) / (H / 2)) ** 2)
    a *= (1 - vig * np.clip(r - 0.62, 0, 1))[..., None]
    n = A(I(rng.normal(128, 40, (H, W))).filter(ImageFilter.GaussianBlur(0.8))) - 128
    return I(a * 1.12 + n[..., None] * grain / 24)


def font(size, name='impact.ttf'): return ImageFont.truetype(r'C:\Windows\Fonts' + '\\' + name, size)


# Outlines in the pictures' own pixels.
DEALER = [(60, 103), (70, 88), (80, 75), (90, 60), (100, 48), (110, 39), (120, 30), (140, 18), (160, 10), (180, 5), (194, 4), (201, 9), (206, 18), (209, 32),
          (210, 48), (208, 62), (205, 67), (200, 69), (202, 80), (198, 85), (196, 97), (200, 109), (204, 119), (205, 127), (202, 133), (194, 137), (196, 142),
          (193, 149), (189, 154), (188, 163), (185, 170), (180, 174), (178, 182), (175, 189), (167, 193), (160, 196), (170, 207), (181, 220), (195, 236),
          (208, 250), (214, 262), (217, 277), (216, 300), (208, 325), (196, 350), (150, 356), (118, 346), (100, 332), (88, 312), (80, 292), (74, 262), (67, 225),
          (64, 208), (67, 196), (62, 188), (54, 180), (50, 166), (52, 152), (58, 142), (62, 135), (58, 122), (59, 112)]
HOTHEAD = [(224, 110), (223, 98), (227, 76), (238, 62), (250, 50), (263, 40), (277, 34), (296, 30), (325, 30), (350, 33), (358, 40), (359, 50), (357, 60),
           (362, 72), (367, 73), (373, 65), (381, 60), (390, 64), (396, 74), (400, 88), (405, 104), (411, 122), (410, 134), (406, 140), (414, 155), (422, 167),
           (434, 170), (455, 180), (480, 194), (498, 210), (508, 222), (518, 245), (525, 268), (525, 290), (520, 310), (512, 328), (270, 328), (240, 314),
           (227, 305), (220, 290), (216, 277), (217, 268), (222, 252), (245, 243), (262, 240), (265, 236), (285, 244), (286, 262), (288, 277), (318, 281),
           (330, 272), (318, 264), (304, 254), (289, 240), (275, 225), (263, 210), (260, 211), (250, 208), (238, 197), (229, 180), (225, 160), (222, 141),
           (232, 137), (234, 130), (229, 119)]
WRENCH = [(203, 13), (222, 16), (240, 24), (254, 40), (263, 58), (269, 72), (280, 84), (283, 90), (280, 100), (283, 116), (281, 138), (296, 157), (284, 160),
          (276, 162), (279, 176), (268, 168), (266, 190), (264, 215), (252, 236), (262, 244), (285, 246), (300, 252), (303, 236), (312, 198), (326, 187),
          (350, 183), (370, 190), (372, 195), (350, 198), (342, 206), (344, 220), (356, 226), (372, 222), (376, 223), (358, 248), (354, 259), (350, 263),
          (326, 268), (304, 278), (306, 290), (300, 300), (270, 312), (255, 308), (236, 325), (75, 328), (64, 300), (59, 270), (60, 236), (68, 212), (80, 188),
          (90, 176), (104, 166), (118, 150), (128, 120), (134, 88), (142, 62), (156, 40), (176, 24), (190, 16)]
GOLDTOOTH = [(-12, -12), (124, -12), (138, 6), (147, 24), (150, 46), (146, 66), (140, 84), (136, 99), (124, 110), (116, 124), (106, 140), (92, 153), (78, 165),
             (60, 172), (44, 175), (28, 170), (14, 160), (2, 148), (-12, 130)]
FIST = [(36, 180), (48, 174), (60, 176), (64, 188), (82, 190), (98, 200), (108, 208), (110, 218), (103, 232), (101, 244), (90, 258), (80, 272), (72, 286),
        (60, 298), (46, 303), (30, 301), (17, 294), (12, 284), (15, 270), (11, 256), (12, 244), (12, 230), (20, 218), (22, 208), (36, 200)]
