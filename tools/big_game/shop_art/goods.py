"""The goods at Lost & Found as pictures of their own: each piece with its shadow on the wall, dim and lit, and the counter.
Drawn at 1280x960 and saved at the game's 640x480 as straight-alpha PNGs. Nothing in them comes from the game's art."""
import sys
from steel import *

WOOD = 4
TOP = 292                                          # everything hangs from one line; a little up or down for what rises over its spike
C_, L_, R_, I_ = (718, TOP - 8), (816, TOP), (1010, TOP), (1130, TOP + 10)     # the spikes: one for the club, two for the chain, one for the tire iron
BOARD = (616, 236, 1264, 735)


def catenary(a, b, dip, n=160):
    t = np.linspace(-1, 1, n); k = 2.9; c = (np.cosh(k) - np.cosh(k * t)) / (np.cosh(k) - 1)
    return [(a[0] + (b[0] - a[0]) * (q + 1) / 2, a[1] + (b[1] - a[1]) * (q + 1) / 2 + dip * v) for q, v in zip(t, c)]


def over(c, r, a0, a1, n=24): return [(c[0] + r * np.cos(q), c[1] + r * np.sin(q)) for q in np.linspace(np.radians(a0), np.radians(a1), n)]


def hung_chain():
    """A loose end, up over the left spike, a deep swag, over the right spike, down to the grip."""
    r = 11; loose, hold = 668, 488
    p = [(L_[0] - r - 5, y) for y in np.linspace(loose, L_[1], 80)] + over(L_, r, 180, 330) + catenary((L_[0] + r, L_[1] + 7), (R_[0] - r, R_[1] + 7), 318) + over(R_, r, 210, 360) + [(R_[0] + r + 3, y) for y in np.linspace(R_[1], hold - 29, 70)]
    s = Solid(W, 780); chain(s, p, 55, 34.5, 6.6)
    x = R_[0] + r + 3; grip(s, x, hold, 172, 17.5)
    s.tube([(x + 11 * np.sin(q), hold - 18 - 15 * np.cos(q), 8 * np.cos(q * 0.5 + 0.6) + 4) for q in np.linspace(0, 2 * np.pi, 40)], 4.7, 1, 0.8)
    return finish_piece(s)


def ring(solid, x, y, r, tall, flat=0.93):
    """A steel band round something standing at x."""
    yy, xx = np.mgrid[0:solid.h, 0:solid.w] / float(SS); dx = (xx - x) / r; dy = (yy - y - 0.16 * r * np.sqrt(np.maximum(0, 1 - dx ** 2))) / tall
    m = (np.abs(dx) < 1) & (np.abs(dy) < 1); edge = np.clip((np.abs(dy) - 0.62) / 0.38, 0, 1) * np.sign(dy) * 0.85; nx = dx * flat; nz = np.sqrt(np.maximum(0.03, 1 - nx ** 2 - edge ** 2))
    solid.n[m] = np.stack([nx, edge, nz], -1)[m]; solid.kind[m] = 1; solid.part[m] = 0.45; solid.z[m] = 40 * SS


def bolt(solid, x, y, r, z=48):
    for q in np.linspace(0, 1, 5): solid.ball(x, y, z + 3 * q, r * (1 - 0.12 * q), 1, 0.6)


def club():
    """A hardwood club: knob, wrapped handle, a heavy head with two bands and bolts, on a leather loop."""
    x, y = C_; s = Solid(W, 780); top = y + 62; end = y + 454
    loop = [(x - 5, top + 12, 6), (x - 15, y + 40, 8), (x - 12, y + 4, 10), (x, y - 9, 12), (x + 12, y + 4, 10), (x + 14, y + 40, 8), (x + 5, top + 12, 6)]
    t = np.linspace(0, 1, 60); k = np.linspace(0, 1, len(loop)); s.tube([[np.interp(q, k, [p[i] for p in loop]) for i in range(3)] for q in t], 3.6, 2, 0.5)
    s.tube([(x, top + 6, 0), (x, top + 17, 0)], (16, 17.5), WOOD, 0.5)              # the knob
    s.tube([(x, top + 24, 0), (x, top + 158, 0)], (12.5, 13, 13.2, 14), 2, 0.5)     # the wrapped handle
    s.tube([(x, top + 150, 0), (x, end - 34, 0)], (13, 17, 23, 29.5, 34, 36, 35), WOOD, 0.5)
    s.ball(x, end - 34, 0, 35, WOOD, 0.5, end)
    ring(s, x, top + 22, 14.5, 4); ring(s, x, top + 160, 15.5, 6)
    for yy, r in ((end - 140, 34.4), (end - 48, 37.2)):
        ring(s, x, yy, r, 10)
        for dx in (-0.58, 0.02, 0.6): bolt(s, x + dx * r, yy + 0.16 * r * np.sqrt(1 - dx * dx), 5)
    for dx, dy, r in ((-14, -110, 7.5), (13, -92, 8), (-10, -75, 7.5)): bolt(s, x + dx, end + dy, r)
    return sized(finish_piece(s).rotate(-4.5, Image.BICUBIC, center=C_), C_, 0.92)


def sized(im, c, k): return im.transform(im.size, Image.AFFINE, (1 / k, 0, c[0] * (1 - 1 / k), 0, 1 / k, c[1] * (1 - 1 / k)), Image.BICUBIC)


def tire_iron():
    """A lug wrench hung by its bend: a long rusty shaft with a flat pry tip, and a fat hollow socket on the short arm."""
    x, y = I_; s = Solid(W, 780); r = 11.5; turn = 25; top = y - 13 - turn + r; left = x - 13 - r + 2
    bend = [(left + turn - turn * np.cos(q), top + turn - turn * np.sin(q)) for q in np.linspace(0, np.radians(102), 24)]; ex, ey = bend[-1]; d = np.array([np.cos(np.radians(12)), np.sin(np.radians(12))])
    s.tube([(left - 8, y + 226, 0), (left, top + turn, 0)] + [(a, b, 0) for a, b in bend] + [(ex + d[0] * 30, ey + d[1] * 30, 0)], r, 5, 0.6)
    a, b = np.array([ex, ey]) + d * 24, np.array([ex, ey]) + d * 82
    s.tube([(*a, 2), (*(a + d * 9), 2), (*b, 2)], (13, 18.5, 20, 20, 20), 5, 0.75)
    yy, xx = np.mgrid[0:s.h, 0:s.w] / float(SS); u, v = (xx - b[0]) * d[0] + (yy - b[1]) * d[1], -(xx - b[0]) * d[1] + (yy - b[1]) * d[0]
    face = (u / 9.5) ** 2 + (v / 20) ** 2; s.z[(u > 0) & (face >= 1)] = -1e9                                  # the round end cut off square, turned a little to us
    rim, hole = face < 1, (u / 5.8) ** 2 + (v / 13.2) ** 2 < 1
    s.z[rim] = 30 * SS; s.kind[rim] = 5; s.part[rim] = 1; s.n[rim] = (0.25, -0.42, 0.87)
    s.n[hole] = (0.0, 0.0, 0.0)
    cx, y0, y1 = left - 8, y + 218, y + 284; q = np.clip((yy - y0) / (y1 - y0), 0, 1); half = 10.5 + 8.5 * q ** 0.8; dx = (xx - cx + 1.8 * q) / half   # the pry tip, hammered flat
    m = (np.abs(dx) < 1) & (yy > y0) & (yy < y1 - 5 * dx ** 2); edge = np.clip((np.abs(dx) - 0.7) / 0.3, 0, 1) * np.sign(dx); nx = dx * 0.85 * (1 - q) + edge * 0.7 * q; ny = np.where(yy > y1 - 15 - 5 * dx ** 2, 0.62, -0.12 * q)
    s.z[m] = 12 * SS; s.kind[m] = 5; s.part[m] = 0.5; s.n[m] = np.stack([nx, ny, np.sqrt(np.maximum(0.05, 1 - nx ** 2 - ny ** 2))], -1)[m]
    return sized(finish_piece(s), I_, 1.15)


def board():
    """Three strips of old sheet metal riveted over each other like planks, dented, bent at the corners."""
    s = Solid(W, 780); g = np.random.default_rng(4); yy, xx = np.mgrid[0:s.h, 0:s.w] / float(SS); x0, y0, x1, y1 = BOARD
    dent = (fbm(s.w, s.h, 150, 130, 4) * 26 + fbm(s.w, s.h, 40, 40, 3) * 5) * SS; gy, gx = np.gradient(dent); cuts = [y0, y0 + 168, y0 + 336, y1]
    for k in (2, 1, 0):                            # the upper ones lie over the lower ones
        a, b = cuts[k], cuts[k + 1] + (10 if k < 2 else 0); lean = (-0.006, 0.004, -0.003)[k]; l, r = x0 + (0, 7, 2)[k], x1 - (3, 0, 8)[k]
        ragged = np.interp(xx[0], np.linspace(0, W, 60), g.normal(0, 1.3, 60)); side = np.interp(yy[:, 0], np.linspace(0, 780, 70), g.normal(0, 1.2, 70))[:, None]
        v = yy - lean * (xx - (l + r) / 2) - ragged; d = np.minimum(np.minimum(v - a, b - v), np.minimum(xx - l - side, r - xx + side))
        for px, py, cut in ((l, a, 20 if k == 0 else 0), (r, b, 26 if k == 2 else 0), (r, a, 12 if k == 1 else 0)): d = np.minimum(d, (np.abs(xx - px) + np.abs(v - py) - cut) * 0.7)
        m = d > 0; e = np.clip(1 - d / 5.0, 0, 1); near_y = np.minimum(v - a, b - v) < np.minimum(xx - l, r - xx)
        nx = -gx * 0.55 + np.where(near_y, 0, e * 0.8 * np.where(xx - l < r - xx, -1, 1)); ny = -gy * 0.55 + np.where(near_y, e * 0.8 * np.where(v - a < b - v, -1, 1), 0)
        q = np.sqrt(nx ** 2 + ny ** 2); t = np.where(q > 0.95, 0.95 / np.maximum(q, 1e-6), 1); nx, ny = nx * t, ny * t
        s.n[m] = np.stack([nx, ny, np.sqrt(np.maximum(0.05, 1 - nx ** 2 - ny ** 2))], -1)[m]; s.kind[m] = 6; s.part[m] = (0.62, 0.35, 0.5)[k]; s.z[m] = (18 - 8 * k) * SS
    for y in (cuts[0] + 15, cuts[1] - 6, cuts[2] - 6, cuts[3] - 15):
        for x in np.linspace(x0 + 22, x1 - 24, 6):
            for q in np.linspace(0, 1, 5): s.ball(x + g.normal(0, 1.5), y + g.normal(0, 0.6), 20 + 3 * q, 6.6 * (1 - 0.12 * q), 5, 0.6)
    return finish_piece(s, 2.4)


def cage(x0, y0, x1, y1, bars):
    """A barred door bolted over a weapon, and the brass lock that keeps it shut."""
    s = Solid(W, 780); mid = (y0 + y1) / 2 - 20
    for x in np.linspace(x0, x1, bars + 2)[1:-1]: s.tube([(x, y0, 60), (x, y1, 60)], 4.4, 5, 0.45)
    for y in (mid, y0 + (y1 - y0) * 0.80): s.tube([(x0, y, 66), (x1, y, 66)], 5.4, 5, 0.6)
    for a, b in (((x0, y0), (x1, y0)), ((x1, y0), (x1, y1)), ((x1, y1), (x0, y1)), ((x0, y1), (x0, y0))): s.tube([(*a, 70), (*b, 70)], 8.2, 5, 0.7)
    for x in (x0, x1):
        for y in (y0, y1): bolt(s, x, y, 10, 84)
    lock = Solid(W, 780); cx = (x0 + x1) / 2; padlock(lock, cx, mid - 1, 96, 100, -0.05); lock.kind[lock.kind == 1] = 3; bar = finish_piece(s)
    shade = Image.new('RGBA', (W, H)); ImageDraw.Draw(shade).rectangle((x0, y0, x1, y1), fill=(8, 3, 14, 44))
    return shade, bar, finish_piece(lock)


def spike(c):
    s = Solid(W, 780)
    for q in np.linspace(0, 1, 26): s.ball(c[0] - 5 * q, c[1] + 4.5 * q, 14 + 38 * q, 8, 1, 0.2)
    for q in np.linspace(0, 2 * np.pi, 40): s.ball(c[0] - 6 + 7.6 * np.cos(q), c[1] + 5 + 7.6 * np.sin(q), 54, 6, 1, 0.2)
    s.ball(c[0] - 6, c[1] + 5, 52, 11, 1, 0.2)
    return finish_piece(s, 1.6, 2)


def lamp(piece, lit):
    a = A(piece); t = a[..., :3] / 255
    a[..., :3] = 255 * (np.clip(t * 1.24 + 0.34 * t ** 2.2, 0, 1) * np.array([1.05, 1.0, 0.93]) if lit else t * np.array([0.56, 0.5, 0.62]))
    return Image.fromarray(np.clip(a, 0, 255).astype('uint8'), 'RGBA')


def layer(piece, spikes, lit, shadow=1.0):
    """The piece over its own shadow: black that darkens whatever wall the game puts behind it."""
    full = Image.new('RGBA', (W, H)); full.paste(piece, (0, 0)); keep = np.ones((H, W))
    whole = full.getchannel('A')
    for dx, soft, dark in ((24, 12, 0.60 if lit else 0.42), (11, 4, 0.5 if lit else 0.36)):
        m = Image.new('L', (W, H), 0); m.paste(whole, (dx, int(dx * 0.8))); keep *= 1 - dark * shadow * A(m.filter(ImageFilter.GaussianBlur(soft))) / 255
    out = Image.fromarray(np.dstack([np.zeros((H, W, 3)), 255 * (1 - keep)]).astype('uint8'), 'RGBA')
    for c in (full, *spikes):
        if c is not full: t = Image.new('RGBA', (W, H)); t.paste(c, (0, 0)); c = t
        out = Image.alpha_composite(out, lamp(c, lit))
    return shrink(out)


def shrink(im):
    a = A(im); al = a[..., 3:] / 255; p = np.dstack([a[..., :3] * al, a[..., 3:]])
    p = p.reshape(H // 2, 2, W // 2, 2, 4).mean((1, 3)); al = np.maximum(p[..., 3:] / 255, 1e-6)
    return Image.fromarray(np.clip(np.dstack([p[..., :3] / al, p[..., 3:]]) + 0.5, 0, 255).astype('uint8'), 'RGBA')


def bar(top=752, lip=56):
    """The counter; the wall's shade above it is black alpha."""
    b = A(counter(Image.new('RGB', (W, H)), top, lip, glow=(700, 1.0))) * 1.12; yy, xx = np.mgrid[0:H, 0:W]
    r = np.sqrt(((xx - W / 2) / (W / 2)) ** 2 + ((yy - H / 2) / (H / 2)) ** 2); b *= (1 - 0.42 * np.clip(r - 0.62, 0, 1))[..., None]
    al = np.clip((yy - (top - 26)) / 26.0, 0, 1) * 0.58; al[top:] = 1; b[:top] = 0
    return shrink(Image.fromarray(np.dstack([np.clip(b, 0, 255), al * 255]).astype('uint8'), 'RGBA'))


CAGES = {'chain': (752, 262, 1052, 720, 6), 'iron': (1064, 262, 1252, 720, 3)}


def door(parts, lit):
    shade, bar, lock = parts; a = layer(bar, [], lit, 0.45); b = layer(lock, [], lit, 0.8); return Image.alpha_composite(Image.alpha_composite(shrink(shade), a), b)


if __name__ == '__main__':
    out = sys.argv[1]; pieces = {'club': (club(), [spike(C_)]), 'chain': (hung_chain(), [spike(L_), spike(R_)]), 'iron': (tire_iron(), [spike(I_)])}
    doors = {n: cage(*c) for n, c in CAGES.items()}
    for lit, tail in ((0, 'dim'), (1, 'lit')):
        for n, (p, spikes) in pieces.items(): layer(p, spikes, lit).save(f'{out}/{n}-{tail}.png')
        for n, d in doors.items(): door(d, lit).save(f'{out}/{n}-cage-{tail}.png')
    a = A(board()); a[..., :3] *= np.array([0.60, 0.66, 0.86]); b = Image.new('RGBA', (W, H)); b.paste(Image.fromarray(np.clip(a, 0, 255).astype('uint8'), 'RGBA'), (0, 0))      # the lamp in the shop is warm
    soft = Image.new('L', (W, H), 0); soft.paste(b.getchannel('A'), (10, 12)); soft = soft.filter(ImageFilter.GaussianBlur(9)).point(lambda v: int(v * 0.62))
    under = Image.new('RGBA', (W, H)); under.putalpha(soft); shrink(Image.alpha_composite(under, b)).save(out + '/board.png')
    bar().save(out + '/counter.png')
