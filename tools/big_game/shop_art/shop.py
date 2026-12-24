"""Lost & Found, pulled back: the seller on the left, the sign, and a wall with room for the goods."""
import sys
from steel import *

out = sys.argv[1]; Z = 0.76


def bit(name, box, flip=False, turn=False):
    """A piece of the painted wall at this scene's scale; the box is in the picture's own pixels."""
    a = A(load(name, 2 * Z, box))
    if flip: a = a[:, ::-1]
    return a[::-1] if turn else a


def lay(scene, a, x, y, soft=34, tone=1.0):
    h, w = a.shape[:2]; yy, xx = np.mgrid[0:h, 0:w]
    m = np.ones((h, w))
    if x > 0: m = np.minimum(m, xx / soft)
    if x + w < W: m = np.minimum(m, (w - 1 - xx) / soft)
    if y > 0: m = np.minimum(m, yy / soft)
    if y + h < 760: m = np.minimum(m, (h - 1 - yy) / soft)
    m = np.clip(m, 0, 1); m = (m * m * (3 - 2 * m))[..., None]
    X0, Y0, X1, Y1 = max(0, x), max(0, y), min(W, x + w), min(H, y + h); s = (slice(Y0, Y1), slice(X0, X1)); q = (slice(Y0 - y, Y1 - y), slice(X0 - x, X1 - x))
    scene[s] = scene[s] * (1 - m[q]) + a[q] * tone * m[q]


def big_plate():
    """The cleaned wall from mock-up B, whole."""
    text = open(__file__.replace('shop.py', 'scenes.py'), encoding='utf-8').read(); ns = {}
    text = text[:text.index("scene_cabinet('wrench').save")]; exec(compile(text, 'scenes', 'exec'), ns)
    return A(I(ns['sign_wall']()).resize((round(W * Z), round(H * Z)), Image.LANCZOS))


def wall():
    s = np.zeros((H, W, 3)) + np.array([62, 56, 86.])
    s *= (0.75 + 0.5 * fbm(W, H, 240, 180, 5))[..., None]
    p = big_plate()[:, 26:]
    lay(s, bit('CHARS/AXLE-N', (330, 0, 640, 262)), 846, -6, 70)                   # the same room, further right
    lay(s, bit('CHARS/PEARL-N', (0, 200, 160, 480)), 1050, 372, 70)
    lay(s, bit('CHARS/PEARL-F', (470, 250, 640, 480)), 880, 372, 70)
    m = np.clip((990 - np.mgrid[0:p.shape[0], 0:p.shape[1]][1] - 60 * fbm(p.shape[1], p.shape[0], 90, 90, 3)) / 90, 0, 1); m = (m * m * (3 - 2 * m))[..., None]
    h, w = p.shape[:2]; s[:h, :w] = s[:h, :w] * (1 - m) + p * m
    s[h:h + 40] = s[h - 40:h][::-1]
    return s

def catenary(a, b, dip, n=160):
    t = np.linspace(-1, 1, n); k = 2.9; c = (np.cosh(k) - np.cosh(k * t)) / (np.cosh(k) - 1)
    return [(a[0] + (b[0] - a[0]) * (q + 1) / 2, a[1] + (b[1] - a[1]) * (q + 1) / 2 + dip * v) for q, v in zip(t, c)]


def over(c, r, a0, a1, n=24): return [(c[0] + r * np.cos(q), c[1] + r * np.sin(q)) for q in np.linspace(np.radians(a0), np.radians(a1), n)]


L_, R_ = (916, 112), (1186, 92)                    # the two spikes


def hung_chain():
    """Lock, up over the left spike, a deep swag, over the right spike, down to the grip."""
    r = 13
    p = [(L_[0] - r - 6, y) for y in np.linspace(560, L_[1], 80)] + over(L_, r, 180, 330) + catenary((L_[0] + r, L_[1] + 8), (R_[0] - r, R_[1] + 8), 440) + over(R_, r, 210, 360) + [(R_[0] + r + 4, y) for y in np.linspace(R_[1], 428, 70)]
    s = Solid(W, 780); n = chain(s, p, 64, 40, 7.6)
    padlock(s, L_[0] - r - 5, 560, 90, 92, 0.06); grip(s, R_[0] + r + 4, 462, 200, 20)
    x = R_[0] + r + 4                                                              # the eye that joins the grip to the last link
    s.tube([(x + 13 * np.sin(q), 441 - 17 * np.cos(q), 9 * np.cos(q * 0.5 + 0.6) + 4) for q in np.linspace(0, 2 * np.pi, 40)], 5.4, 1, 0.8)
    return finish_piece(s), n


def spike(scene, c):
    s = Solid(W, 780)
    for q in np.linspace(0, 1, 26): s.ball(c[0] - 6 * q, c[1] + 5 * q, 14 + 44 * q, 9.5, 1, 0.2)
    for q in np.linspace(0, 2 * np.pi, 40): s.ball(c[0] - 7 + 9 * np.cos(q), c[1] + 6 + 9 * np.sin(q), 62, 7, 1, 0.2)
    s.ball(c[0] - 7, c[1] + 6, 60, 13, 1, 0.2)
    return put(scene, finish_piece(s, 1.6, 2), 0, 0, (9, 7, 0.7))


def scene():
    a = wall() * 1.28
    a = light(a, 760, 330, 720, 500, gain=1.0, floor=0.42)
    yy, xx = np.mgrid[0:H, 0:W]; g = np.exp(-(((xx - 1050) / 235.0) ** 2 + ((yy - 330) / 330.0) ** 2))[..., None]
    a = a * (1 + g * np.array([0.62, 0.44, 0.22])) + g * np.array([20, 11, 2.]); s = I(a)
    c, n = hung_chain(); print('links', n)
    q = A(c); t = q[..., :3] / 255; q[..., :3] = 255 * np.clip(t * 1.12 + 0.30 * t ** 2.2, 0, 1); c = Image.fromarray(q.astype('uint8'), 'RGBA')
    # a sharp shadow close to the wall and a wide soft one
    for dx, soft, dark in ((26, 13, 0.62), (12, 4, 0.5)):
        m = Image.new('L', (W, H), 0); m.paste(c.getchannel('A'), (dx, int(dx * 0.8))); s = I(A(s) * (1 - dark * A(m.filter(ImageFilter.GaussianBlur(soft)))[..., None] / 255))
    base = Image.new('RGBA', (W, H)); base.paste(c, (0, 0)); s = Image.alpha_composite(s.convert('RGBA'), base).convert('RGB')
    s = spike(spike(s, L_), R_)
    p = grade(hothead(1.74), (1.0, 0.94, 0.9), (0.34, 0.24, 0.5), 1, 0.35, 0.55)
    s = put(s, p, 2, 236); s = counter(s, 752, 56, glow=(700, 1.0)); s = put(s, p.crop((0, 360, 140, 500)), 2, 596, None)
    c.save(out + '/chain.png')
    return finish(s)


def hothead(s): return cutout('RESTROOM/REST5', HOTHEAD, (210, 24, 530, 330), s)


if __name__ == '__main__':
    im = scene(); im.save(out + '/shop.png'); im.crop((860, 30, 1270, 750)).resize((1025, 1800), Image.LANCZOS).save(out + '/zoom.png')
