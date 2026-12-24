"""The tire iron in the rider's hand: takes the bat out of the twelve swing frames and draws the iron in its place,
in the sprites' own 8 shades x 32 colours, so every rider's paint and both detail levels keep working."""
from zoom import *

# frame: glove end of the shaft, far end of the bat to take out, direction and length of the iron, side its bent end is on
SPEC = {141: ((9.6, 20.2), (38, -1), (.82, -.57), 28, 1), 142: ((16.8, 12.2), (56, -6), (.91, -.42), 25, 1), 143: ((33, 46.2), (0, 37.5), None, 27, 1),
        144: ((55.8, 27), (69, 0), (.1, -.99), 24, 1), 156: ((13.4, 18.2), (46, -2), (.85, -.53), 28, 1), 157: ((21.6, 11.8), (60, 1), (.95, -.3), 26, 1),
        158: ((29, 31), (0, 19), (-.93, -.36), 27, 1), 159: ((62, 26.5), (82, -1), (.36, -.93), 26, 1), 160: ((45.6, 18.4), (14, -2), (-.83, -.56), 28, -1),
        161: ((34, 9.6), (0, 2), (-.96, -.26), 26, -1), 162: ((96, 45.2), (128, 38), (.97, -.22), 27, -1), 163: ((15, 26.5), (0, -3), (-.12, -.99), 24, -1)}
GREY = {1, 25, 26, 27, 28, 29, 31, 0, 10, 11, 12, 13, 14, 9, 21, 22, 23, 24}
ARM, SOCKET_R, SOCKET = 7.5, 2.5, 4.6
RUST = np.zeros(80, bool); RUST[6:10] = RUST[17:19] = RUST[25:31] = True      # patches along the shaft, the same in every frame


def seg(px, py, a, b):
    d = np.subtract(b, a); L = np.hypot(*d); t = np.clip(((px - a[0]) * d[0] + (py - a[1]) * d[1]) / L ** 2, 0, 1)
    return np.hypot(px - a[0] - t * d[0], py - a[1] - t * d[1]), t * L, ((px - a[0]) * -d[1] + (py - a[1]) * d[0]) / L


def bat_pixels(a, h, tip, scale):
    """The bat: grey pixels joined to each other, close to its line and beyond the glove."""
    H, W = a.shape; yy, xx = np.mgrid[0:H, 0:W] + .5; h, tip = np.array(h) * scale, np.array(tip) * scale
    d, s, _ = seg(xx, yy, h, tip); near = (d < np.where(s < 9 * scale, 2.3, 3.6) * max(scale, .62)) & (s > .4) & (a > 0) & np.isin(a % 32, list(GREY))
    keep = np.zeros_like(near); todo = [tuple(p) for p in np.argwhere(near & (s > 14 * scale))]
    while todo:
        y, x = todo.pop()
        if keep[y, x]: continue
        keep[y, x] = True; todo += [(v, u) for v in range(max(0, y - 1), min(H, y + 2)) for u in range(max(0, x - 1), min(W, x + 2)) if near[v, u] and not keep[v, u]]
    return keep


def iron(a, k, scale):
    SHAFT_R = 1.65 if scale == 1 else 2.0      # a little thicker in the small set, or it breaks into dots
    h, tip, u, length, side = SPEC[k]; a = a.copy(); gone = bat_pixels(a, h, tip, scale); a[gone] = 0
    u = np.array(u if u else np.subtract(tip, h), float); u /= np.hypot(*u); v = np.array([-u[1], u[0]]) * side
    p0 = np.array(h) - u * 1.5; p1 = np.array(h) + u * length; p2 = p1 + v * ARM
    H, W = a.shape; N = 6; g = (np.arange(N) + .5) / N; yy, xx = np.mgrid[0:H, 0:W].astype(float)
    cover, light, along, part = np.zeros((H, W)), np.zeros((H, W)), np.zeros((H, W)), np.zeros((H, W)); lamp = np.array([-.55, -.83])
    for oy in g:
        for ox in g:
            px, py = (xx + ox) / scale, (yy + oy) / scale
            d1, s1, _ = seg(px, py, p0, p1); d2, s2, _ = seg(px, py, p1 + v * .2, p2)
            r2 = np.where(s2 > ARM - SOCKET, SOCKET_R, SHAFT_R); i1, i2 = d1 / SHAFT_R, d2 / r2; second = i2 < i1; q = np.minimum(i1, i2); hit = q < 1
            axis = np.where(second[..., None], v, u); base = np.where(second[..., None], p1, p0); rel = np.dstack([px, py]) - base; t = (rel * axis).sum(2, keepdims=True); n = rel - axis * t
            n = n / np.maximum(np.where(second, r2, SHAFT_R), 1e-6)[..., None]
            lit = np.clip((n * lamp).sum(2), -1, 1) + .35 * np.sqrt(np.maximum(0, 1 - q * q))
            cover += hit; light += hit * lit; along += hit * np.where(second, length + 2 + s2, s1); part += hit * (second & (s2 > ARM - SOCKET))
    on = cover > N * N * (.42 if scale == 1 else .34); c = np.maximum(cover, 1); light /= c; along /= c; socket = part / c > .5
    front = np.array([(xx + .5) / scale - h[0], (yy + .5) / scale - h[1]]); beyond = front[0] * u[0] + front[1] * u[1] > 0; on &= beyond | (a == 0)
    rust = RUST[np.clip(along, 0, 79).astype(int)] & ~socket & (light < np.where(along > 24, .6, .3))
    level = np.clip(np.round(3.1 + light * 3.0 + socket * .6), 0, 6).astype(int); steel = level * 32 + 27
    brown = np.clip(np.round(.62 + light * .9), 0, 1).astype(int) * 32 + 6
    a[on] = np.where(rust, brown, steel)[on]
    mouth = np.array(p2) + v * .4; hole = (np.hypot((xx + .5) / scale - mouth[0], (yy + .5) / scale - mouth[1]) < (1.25 if scale == 1 else 1.0)) & on; a[hole] = 29
    return a.astype(np.uint8)


def build():
    """The two sprite files with the iron in place of the bat."""
    res = {}
    for name, scale in (('HIBOB.DAT', 1.0), ('LOBOB.DAT', .5)):
        G = [f.copy() for f in frames(name)]
        for k in SPEC: G[k - 1] = iron(G[k - 1], k, scale)
        res[name] = G
    return res


if __name__ == '__main__':
    G = build(); BOX[143] = (0, 26, 40, 56); BOX[142] = (10, 0, 56, 36); BOX[156] = (0, 0, 46, 36); BOX[157] = (10, 0, 56, 30); BOX[160] = (12, 0, 58, 36); BOX[161] = (0, 0, 46, 36)
    for part, ks in enumerate(((141, 142, 143, 144, 156, 157), (158, 159, 160, 161, 162, 163))):
        S = Image.new('RGB', (3 * 660, 4 * 480)); d = ImageDraw.Draw(S)
        for i, k in enumerate(ks):
            for j, src in enumerate((F, G['HIBOB.DAT'])): im = view(src, k, BOX[k], 13); S.paste(im.crop((0, 0, 655, 468)), (i % 3 * 660, (i // 3 * 2 + j) * 480 + 12)); d.text((i % 3 * 660 + 300, (i // 3 * 2 + j) * 480), str(k), fill='white')
        S.save(out + f'/iron{part}.png')
