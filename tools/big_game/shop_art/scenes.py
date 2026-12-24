import sys
from kit import *

out = sys.argv[1]


def pieces():
    S = Image.new('RGB', (2000, 760), (90, 90, 90)); x = 0
    for p in (dealer(1.9), hothead(1.9), wrench(1.9), goldtooth(1.9)):
        S.paste(p, (x, 20), p); x += p.width + 10
    S.save(out + '/pieces.png')


def dealer(s): return cutout('RESTROOM/REST3', DEALER, (46, 0, 226, 360), s)
def hothead(s): return cutout('RESTROOM/REST5', HOTHEAD, (210, 24, 530, 330), s)
def wrench(s): return cutout('RESULTS/WRECK4', WRENCH, (50, 6, 380, 330), s, shrink=3, feather=1.4)
def goldtooth(s): return cutout('RESULTS/WIN4', GOLDTOOTH, (0, 0, 156, 180), s, shrink=4, feather=1.4)
def fist(s): return cutout('RESULTS/WIN4', FIST, (4, 168, 116, 308), s, shrink=3, feather=1.3)


def cabinet_room():
    """Mike's corner without Mike, and the dartboard gone from its cabinet."""
    a = A(load('CHARS/MIKE-F'))
    a[:, :80] *= 0.8
    mike = shape([(20, 960), (20, 760), (120, 720), (150, 540), (130, 380), (190, 180), (330, 60), (600, 60), (600, 200), (520, 300), (560, 500), (580, 800), (640, 960)])
    f = fill(a, mike) * (0.85 + 0.3 * fbm(W, H, 90, 60, 4))[..., None]
    m = blur(mike, 6)[..., None]; a = a * (1 - m) + f * m
    # the hole behind the board: old boards, a shelf, light falling from the top
    x0, y0, x1, y1 = 812, 106, 1206, 524
    b = wood(x1 - x0, y1 - y0, 66, (84, 54, 66), (12, 8, 22), vertical=True, dirt=1.3)
    yy, xx = np.mgrid[0:y1 - y0, 0:x1 - x0]
    g = np.exp(-(((xx - 200) / 190.0) ** 2 + ((yy - 60) / 300.0) ** 2))[..., None]
    b = b * (0.2 + 0.95 * g * np.array([1.0, 0.82, 0.72])) + np.array([60, 34, 10]) * g * 0.22
    e = np.minimum.reduce([xx, x1 - x0 - 1 - xx, yy + 0.0, y1 - y0 - 1 - yy]); b *= np.clip(0.2 + e / 34.0, 0, 1)[..., None]
    q = shape([(816, 112), (1202, 110), (1200, 516), (818, 518)], 3)[..., None]
    full = a.copy(); full[y0:y1, x0:x1] = b
    return a * (1 - q) + full * q


def scene_cabinet(who):
    a = light(cabinet_room() * 1.25, 980, 330, 620, 520, gain=0.9, floor=0.5)
    s = I(a)
    if who == 'wrench':
        p = grade(wrench(2.5), (0.98, 0.84, 0.8), (0.3, 0.2, 0.5), 1, 0.55, 0.6); s = put(s, p, -78, 92)
        s = counter(s, 836, 74, glow=(820, 1.0))
    else:
        p = grade(goldtooth(3.5), (1.12, 0.98, 0.95), (0.42, 0.3, 0.62), 1, 0.5, 0.35); s = put(s, p, 0, 60)
        k = grade(fist(3.0), (1.0, 0.86, 0.82), (0.45, 0.3, 0.6), 1, 0.35, 0.4)
        s = counter(s, 836, 74, glow=(820, 1.0)); s = put(s, k, 96, 474, (12, 16, 0.75))
    return finish(s)


def clean_wall():
    """The bullet-holed Klub wall with nobody in front: Pearl's right half, and a turned copy of it for the left."""
    a = A(load('CHARS/PEARL-F')); n = A(load('CHARS/PEARL-N'))
    left = np.zeros_like(a); left[:, :] = a
    turned = a[::-1, ::-1]                          # upside down and back to front, so the repeat does not show
    low = np.clip((np.mgrid[0:H, 0:W][0] - 300) / 160.0, 0, 1)[..., None]
    donor = A(load('CHARS/AXLE-N'))[:, ::-1]
    base = fill(a, shape([(0, 0), (720, 0), (720, 960), (0, 960)]) * 1.0)
    tex = np.roll(a, -560, 1); tex[:, 560:] = tex[:, 560:561]
    patch = a[400:960, 760:1280]                    # plain boards
    tile = np.concatenate([patch[:, ::-1], patch], 1)[:, :760]; tile = np.concatenate([tile[::-1], tile], 0)[-H:]
    return a, tile


def sign_wall():
    a, tile = clean_wall()
    pearl = shape([(-60, 1000), (-60, -60), (560, -60), (590, 120), (622, 330), (750, 540), (770, 760), (700, 1020)], 14)[..., None]
    full = np.zeros_like(a); full[:, :760] = tile[:, ::-1]; full[:, 760:] = tile[:, :520]
    a = a * (1 - pearl) + full * pearl
    # Axle's own bullet holes give the filled part something to look at
    ax = A(load('CHARS/AXLE-H'))
    for (sx, sy, r, x, y) in ((736, 338, 66, 660, 420), (658, 602, 56, 92, 150), (590, 100, 62, 330, 96), (770, 452, 40, 560, 640)):
        yy, xx = np.mgrid[-r:r, -r:r]; m = np.clip((r - np.hypot(xx, yy)) / 18, 0, 1)[..., None]
        s = ax[sy - r:sy + r, sx - r:sx + r]; ty, tx = slice(max(0, y - r), y + r), slice(max(0, x - r), x + r)
        s, m = s[r - min(r, y):, r - min(r, x):], m[r - min(r, y):, r - min(r, x):]
        a[ty, tx] = a[ty, tx] * (1 - m) + s * m
    return a


def scene_wall():
    s = I(light(sign_wall() * 1.3, 620, 330, 700, 560, gain=1.0, floor=0.4))
    p = grade(hothead(2.42), (1.0, 0.94, 0.9), (0.34, 0.24, 0.5), 1, 0.35, 0.55)
    s = put(s, p, 10, 128); s = counter(s, 846, 70, glow=(600, 1.0))
    return finish(put(s, p.crop((0, 500, 200, 720)), 10, 628, None))


def scene_hatch():
    """A hole knocked through the same wall, a plank for a counter, and a board for a sign."""
    a, tile = clean_wall()
    wall = np.zeros_like(a); wall[:, :640] = tile[:, 60:700]; wall[:, 640:] = tile[::-1, 100:740][:, ::-1] * 0.92; wall[:270] = fill(wall, shape([(0, 0), (W, 0), (W, 250), (0, 250)]))[:270]
    wall = wall * (1.0 + 0.5 * fbm(W, H, 200, 140, 5))[..., None]
    hx = A(load('CHARS/AXLE-H'))
    for (sx, sy, r, x, y) in ((736, 338, 66, 1176, 420), (658, 602, 56, 110, 640), (770, 452, 40, 1130, 700), (590, 100, 62, 76, 210)):
        qy, qx = np.mgrid[-r:r, -r:r]; m = np.clip((r - np.hypot(qx, qy)) / 18, 0, 1)[..., None]
        wall[y - r:y + r, x - r:x + r] = wall[y - r:y + r, x - r:x + r] * (1 - m) + hx[sy - r:sy + r, sx - r:sx + r] * m
    yy, xx = np.mgrid[0:H, 0:W]
    jag = (fbm(W, H, 60, 60, 4) - 0.5) * 70
    d = np.minimum.reduce([xx - 236 + jag, 1052 - xx + jag, yy - 262 + jag * 0.7]); hole = np.clip(d / 3 + 0.5, 0, 1)[..., None]
    rim = np.clip(1 - np.abs(d + 17) / 21, 0, 1)[..., None]
    brick = np.where(((yy // 34) % 2 * 45 + xx) % 90 < 5, 0.35, 1) * np.where(yy % 34 < 5, 0.35, 1)
    row = yy // 34; one = ((row * 31 + (row % 2 * 45 + xx) // 90 * 17) % 13) / 13.0
    face = blur(brick, 1.6) * (0.42 + 0.35 * one + 0.75 * fbm(W, H, 26, 16, 4)) + 0.16 * ((yy % 34 > 4) & (yy % 34 < 9))
    bricks = np.array([132, 50, 68.]) * face[..., None]
    a = wall * (1 - 0.92 * rim) + bricks * 0.92 * rim
    back = wood(W, H, 84, (66, 46, 70), (8, 6, 16), vertical=True, dirt=1.4)
    g = np.exp(-(((xx - 760) / 330.0) ** 2 + ((yy - 380) / 260.0) ** 2))[..., None]
    back = back * (0.2 + 0.9 * g * np.array([1, .8, .66])) + np.array([60, 34, 10]) * g * 0.25
    for y in (560, 764):                            # two bare shelves inside, for the goods
        m = ((yy > y) & (yy < y + 20))[..., None]; back = np.where(m, np.array([96, 62, 66]) * (0.35 + 0.9 * g), back)
        back *= 1 - 0.55 * (np.clip(1 - (yy - y - 20) / 46.0, 0, 1) * (yy >= y + 20))[..., None]
    inside = np.clip(d / 60, 0, 1)[..., None]; back *= 0.25 + 0.75 * inside
    a = a * (1 - hole) + back * hole
    a = light(a, 700, 420, 640, 520, gain=1.1, floor=0.36)
    s = I(a); p = grade(dealer(2.5), (0.98, 0.84, 0.78), (0.24, 0.17, 0.42), 1, 0.5, 0.95)
    q = put(s, p, 288, 286, (22, 22, 0.6)); keep = np.clip(hole + ((yy > 262) & (xx > 300) & (xx < 1000))[..., None], 0, 1)
    s = I(A(q) * keep + A(s) * (1 - keep))
    # the sign: one crooked board over the hole
    bw, bh = 900, 150; b = wood(bw, bh, 150, (170, 126, 66), (44, 26, 22), dirt=0.8)
    t = Image.new('L', (bw, bh), 0); ImageDraw.Draw(t).text((bw // 2, bh // 2 + 4), 'LOST & FOUND', font=font(118), fill=255, anchor='mm')
    wear = fbm(bw, bh, 22, 22, 4); tm = (A(t.filter(ImageFilter.GaussianBlur(1.2))) / 255 * np.clip((wear - 0.2) * 5, 0.2, 1))[..., None]
    b = b * (1 - 0.88 * tm) + np.array([92, 20, 26]) * 0.88 * tm
    rag = Image.new('L', (bw, bh), 0); ImageDraw.Draw(rag).polygon([(6, 12), (240, 6), (520, 10), (894, 4), (884, 60), (896, 140), (600, 146), (300, 140), (14, 147), (22, 80)], fill=255)
    board = Image.fromarray(np.dstack([np.clip(b * 0.86, 0, 255), A(rag.filter(ImageFilter.GaussianBlur(1)))]).astype('uint8'), 'RGBA').rotate(1.6, Image.BICUBIC, expand=True)
    s = put(s, board, 190, 40, (12, 14, 0.8))
    return finish(counter(s, 838, 72, glow=(680, 1.0)))


def scene_pool():
    """Bose's smoky corner: the cue rack would hold the goods."""
    a = A(load('CHARS/BOSE-N')); f = A(load('CHARS/BOSE-F'))
    bose = shape([(-60, 1000), (-60, 560), (100, 300), (170, 60), (330, 40), (520, 120), (600, 420), (640, 640), (720, 760), (720, 1000)], 16)[..., None]
    strip = a[260:620, 650:750]; strip = np.concatenate([strip, strip[::-1], strip], 0)[:H]
    wall = np.concatenate([strip[:, ::-1], strip], 1); wall = np.concatenate([wall] * 7, 1)[:, :W]
    a[600:, 640:850] = np.where((shape([(600, 600), (850, 600), (832, 830), (832, 960), (600, 960)])[600:, 640:850] > 0.5)[..., None], np.concatenate([a[400:580, 640:850][::-1], a[400:580, 640:850]], 0), a[600:, 640:850])
    smooth = fill(a, (bose[..., 0] > 0.02).astype(float))
    grain = wall * 1.0 - np.dstack([blur(wall[..., k], 26) for k in range(3)])
    a = a * (1 - bose) + (smooth + grain) * bose
    a = light(a * 1.25, 900, 380, 620, 560, gain=0.9, floor=0.45); s = I(a)
    p = grade(dealer(2.62), (0.98, 0.86, 0.8), (0.3, 0.2, 0.5), 1, 0.5, 0.8)
    return finish(put(s, p, 20, 74))


scene_cabinet('wrench').save(out + '/A.png')
scene_wall().save(out + '/B.png')
scene_hatch().save(out + '/C.png')
scene_pool().save(out + '/D.png')
names = {'A': 'shop-A-hidden-cabinet', 'B': 'shop-B-thanks-for-looking', 'C': 'shop-C-hole-in-the-wall', 'D': 'shop-D-pool-corner'}
for k, n in names.items(): Image.open(f'{out}/{k}.png').save(ROOT + '/test-build/pictures/' + n + '.png')
S = Image.new('RGB', (1920, 1440))
for k, n in enumerate('ABCD'): S.paste(Image.open(f'{out}/{n}.png').resize((960, 720), Image.LANCZOS), (k % 2 * 960, k // 2 * 720))
S.save(out + '/four.png')