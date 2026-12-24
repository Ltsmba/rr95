"""Solid steel and leather, drawn from real shapes and painted like the metal in the game's menu pictures."""
from kit import *

SS = 2                                             # drawn at twice the picture's size, then reduced


class Solid:
    """A depth picture: how near, which way the surface faces, and what it is made of."""
    def __init__(self, w, h):
        self.w, self.h = w * SS, h * SS
        self.z = np.full((self.h, self.w), -1e9); self.n = np.zeros((self.h, self.w, 3)); self.kind = np.zeros((self.h, self.w), int)
        self.part = np.zeros((self.h, self.w)); self.u = np.zeros((self.h, self.w))

    def ball(self, x, y, z, r, kind, part=0.0, u=0.0):
        x, y, z, r = x * SS, y * SS, z * SS, r * SS
        x0, x1, y0, y1 = max(0, int(x - r)), min(self.w, int(x + r) + 2), max(0, int(y - r)), min(self.h, int(y + r) + 2)
        if x0 >= x1 or y0 >= y1: return
        yy, xx = np.mgrid[y0:y1, x0:x1]; dx, dy = (xx - x) / r, (yy - y) / r; q = 1 - dx * dx - dy * dy
        dz = np.sqrt(np.maximum(q, 0)); near = z + dz * r; s = (slice(y0, y1), slice(x0, x1))
        m = (q > 0) & (near > self.z[s])
        self.z[s][m] = near[m]; self.n[s][m] = np.stack([dx, dy, dz], -1)[m]; self.kind[s][m] = kind; self.part[s][m] = part; self.u[s][m] = u

    def tube(self, pts, r, kind, part=0.0):
        pts = np.asarray(pts, float); seg = np.linalg.norm(np.diff(pts, axis=0), axis=1); at = np.concatenate([[0], np.cumsum(seg)])
        for s in np.arange(0, at[-1], 0.7):
            p = [np.interp(s, at, pts[:, k]) for k in range(3)]; self.ball(*p, r if np.isscalar(r) else np.interp(s / at[-1], np.linspace(0, 1, len(r)), r), kind, part, s)


def link(solid, c, t, twist, L, B, r, part):
    """One long link: two straight sides and two half circles, turned about the chain's direction."""
    t = np.array([t[0], t[1], 0.0]); t /= np.linalg.norm(t); side = np.array([-t[1], t[0], 0.0]); up = np.array([0, 0, 1.0])
    s = side * np.cos(twist) + up * np.sin(twist); b = B / 2 - r; a = L / 2 - B / 2
    ang = np.linspace(-np.pi / 2, np.pi / 2, 16)
    P = [(a + b * np.cos(q), b * np.sin(q)) for q in ang] + [(-a - b * np.cos(q), -b * np.sin(q)) for q in ang]; P.append(P[0])
    solid.tube([np.array(c) + t * u + s * v for u, v in P], r, 1, part)


def chain(solid, path, L, B, r, z=0.0, seed=3):
    path = np.asarray(path, float); seg = np.linalg.norm(np.diff(path, axis=0), axis=1); at = np.concatenate([[0], np.cumsum(seg)])
    g = np.random.default_rng(seed); pitch = L - 4 * r + 1.0; n = int(at[-1] / pitch)
    for i in range(n + 1):
        s = min(i * pitch, at[-1]); q = lambda v: np.array([np.interp(v, at, path[:, k]) for k in range(2)])
        c = q(s); t = q(min(s + pitch * 0.6, at[-1])) - q(max(s - pitch * 0.6, 0))
        tw = (np.radians(24) if i % 2 else np.radians(-63)) + g.normal(0, 0.13)
        link(solid, (c[0] + g.normal(0, 0.7), c[1], z + g.normal(0, 0.8)), t, tw, L, B, r, g.random())
    return n + 1


def paint(solid):
    """The game's metal: plum in the dark, one hard lavender streak, a warm glow from the counter, black where it turns away."""
    n, hit = solid.n, solid.z > -1e8; h, w = hit.shape
    X, Y, Z = n[..., 0], n[..., 1], n[..., 2]
    rough = fbm(w, h, 26, 26, 4) - 0.5; fine = fbm(w, h, 7, 7, 2) - 0.5; big = fbm(w, h, 180, 180, 3)
    key = X * -0.52 + Y * -0.62 + Z * 0.58 + rough * 0.16; ref = 2 * Z * key
    def mix(a, b, t): return a + (np.array(b, float) - a) * np.clip(t, 0, 1)[..., None]
    c = np.zeros((h, w, 3)) + np.array([26, 15, 34.])
    c = mix(c, (62, 44, 80), (key + 0.22) * 1.05); c = mix(c, (112, 104, 160), (key - 0.46) * 2.6)
    c = mix(c, (204, 204, 250), (key - 0.76 + fine * 0.12) * 8); c = mix(c, (255, 252, 255), (key - 0.89 + fine * 0.12) * 16)
    rim = np.clip(X * 0.75 + Y * 0.2 - Z * 0.3 - 0.36, 0, 1); c = mix(c, (92, 86, 178), rim * 3.2)     # cold light from the far side
    c = mix(c, (190, 98, 58), np.clip(Y - 0.42 - np.abs(X) * 0.5, 0, 1) * 1.7)                           # the lamp off the counter
    rust = np.clip((rough + 0.5 - 0.47) * 4.5, 0, 1) * np.clip(1.2 - key * 1.05, 0, 1) * np.clip((big - 0.22) * 2.6, 0, 1)
    steel = mix(c, (122, 50, 32), rust * 0.72); steel *= (0.8 + 0.32 * solid.part)[..., None]
    pits = np.clip((fbm(w, h, 9, 9, 2) - 0.66) * 7, 0, 1); old = steel.copy(); steel *= (1 - 0.5 * pits)[..., None]
    # leather: dark oxblood wrap with grooves
    turn = (solid.u * 0.5 + X * 7.5) % 15.0; groove = np.clip(1 - np.abs(turn - 1.2) / 2.0, 0, 1)
    l = np.zeros((h, w, 3)) + np.array([30, 9, 16.]); l = mix(l, (118, 34, 34), (key + 0.3) * 0.95); l = mix(l, (206, 104, 82), (key - 0.6 + fine * 0.35) * 2.1)
    l *= (1 - 0.82 * groove)[..., None]; l = l + 34 * (np.clip(1 - np.abs(turn - 5) / 2.0, 0, 1) * np.clip(key, 0, 1))[..., None]; l = mix(l, (84, 70, 150), rim * 1.6)
    # brass for the lock's shackle collar and plate
    b = np.zeros((h, w, 3)) + np.array([44, 20, 24.]); b = mix(b, (150, 88, 38), (key + 0.2) * 1.1); b = mix(b, (240, 190, 96), (key - 0.55) * 3); b = mix(b, (255, 246, 214), (key - 0.88) * 10)
    # hard wood: long grain that follows the piece, dents, and old dark stains
    g = fbm(1024, 1024, 60, 300, 5); g2 = fbm(1024, 1024, 14, 420, 4); across = ((np.arcsin(np.clip(X, -1, 1)) + 1.6) * 210).astype(int) % 1024; along = (Y * 60 + np.mgrid[0:h, 0:w][0]).astype(int) % 1024
    grain = g[along, across]; hair = g2[along, across]; stain = np.clip((fbm(w, h, 90, 120, 4) - 0.52) * 5, 0, 1)
    d = np.zeros((h, w, 3)) + np.array([30, 14, 24.]); d = mix(d, (122, 66, 44), (key + 0.28) * 1.05); d = mix(d, (206, 138, 86), (key - 0.42 + (grain - 0.5) * 0.5) * 1.9); d = mix(d, (252, 214, 160), (key - 0.84 + fine * 0.2) * 5)
    d *= (0.62 + 0.62 * grain)[..., None]; d *= (1 - 0.62 * np.clip((hair - 0.6) * 6, 0, 1))[..., None]; d = mix(d, (52, 16, 22), stain * 0.62); d *= (1 - 0.55 * pits)[..., None]; d = mix(d, (92, 80, 170), rim * 2.4)
    # kind 5: steel that was left out in the rain, duller and eaten in patches
    if (solid.kind == 5).any():
        a, f, p = fbm(w, h, 60, 46, 4), fbm(w, h, 15, 13, 3), fbm(w, h, 11, 11, 2); eaten = np.clip((a * 0.7 + f * 0.3 + 0.16 * Y - 0.535) * 9, 0, 1); old = mix(old * 0.86, (70, 60, 72), np.full_like(X, 0.22))
        crust = mix(np.zeros((h, w, 3)) + np.array([58, 22, 20.]), (152, 72, 36), (key + 0.25) * 1.0); crust = mix(crust, (222, 134, 74), (key - 0.62 + (f - 0.5) * 0.7) * 2.4)
        old = old + (crust - old) * (eaten * 0.9)[..., None]; old *= (1 - 0.45 * np.clip((p - 0.62) * 7, 0, 1))[..., None]
    # kind 6: old sheet metal, dark and rusted through its paint, with runs of rust and bright scratches
    plate = old
    if (solid.kind == 6).any():
        a, f, run = fbm(w, h, 110, 80, 5), fbm(w, h, 16, 14, 3), fbm(w, h, 13, 230, 4); g = np.random.default_rng(11)
        plate = mix(np.zeros((h, w, 3)) + np.array([30, 24, 34.]), (92, 84, 100), (key - 0.12) * 1.25); plate = mix(plate, (176, 168, 192), (key - 0.80 + fine * 0.2) * 5)
        eaten = np.clip((a * 0.62 + f * 0.22 + run * 0.3 - 0.52) * 6, 0, 1); crust = mix(np.zeros((h, w, 3)) + np.array([40, 17, 18.]), (124, 58, 34), (key - 0.05 + (f - 0.5) * 0.5) * 1.25); crust = mix(crust, (186, 104, 58), (key - 0.68 + (f - 0.5) * 0.9) * 2.0)
        plate = plate + (crust - plate) * (eaten * 0.92)[..., None]; plate *= (0.78 + 0.36 * solid.part)[..., None]
        cut = Image.new('L', (w, h), 0); draw = ImageDraw.Draw(cut)
        for _ in range(90):
            x, y, t, n = g.uniform(0, w), g.uniform(0, h), g.normal(0.5, 0.7), g.uniform(12, 90); draw.line([(x, y), (x + n * np.cos(t), y + n * np.sin(t))], fill=int(g.uniform(50, 170)), width=int(g.integers(1, 4)))
        plate = mix(plate, (170, 160, 178), A(cut) / 255 * 0.6); plate *= (1 - 0.34 * np.clip((fbm(w, h, 12, 12, 2) - 0.64) * 7, 0, 1))[..., None]
    out = np.where((solid.kind == 6)[..., None], plate, np.where((solid.kind == 5)[..., None], old, np.where((solid.kind == 1)[..., None], steel, np.where((solid.kind == 2)[..., None], l, np.where((solid.kind == 4)[..., None], d, b)))))
    out *= np.clip(0.18 + Z * 2.3, 0, 1)[..., None]
    # links darken each other where they touch
    zf = np.where(hit, solid.z, -60.0); near = np.asarray(Image.fromarray(zf.astype('float32')).filter(ImageFilter.MaxFilter(9))) if False else None
    f = I(np.clip((zf + 80) * 1.2, 0, 255)); hi = A(f.filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.GaussianBlur(5))); occ = np.clip((hi - A(f) - 7) / 46, 0, 0.72)
    out *= (1 - occ)[..., None]
    return out, hit


def strokes(a, r=3):
    """Kuwahara: flattens tone into small dabs and keeps edges, which is how the menu paintings are handled."""
    h, w = a.shape[:2]; p = np.pad(a, ((r, r), (r, r), (0, 0)), 'edge'); lum = p.mean(2)
    def box(q):
        s = np.cumsum(np.cumsum(np.pad(q, ((1, 0), (1, 0)) + ((0, 0),) * (q.ndim - 2)), 0), 1); k = r + 1
        return (s[k:, k:] - s[:-k, k:] - s[k:, :-k] + s[:-k, :-k]) / (k * k)
    m, v = box(p), box(lum ** 2) - box(lum) ** 2; best, val = np.zeros_like(a), np.full((h, w), 1e18)
    for dy in (0, r):
        for dx in (0, r):
            mm, vv = m[dy:dy + h, dx:dx + w], v[dy:dy + h, dx:dx + w]; k = vv < val
            val = np.where(k, vv, val); best = np.where(k[..., None], mm, best)
    return best


def finish_piece(solid, outline=2.0, dab=3):
    c, hit = paint(solid); al = hit.astype(float)
    grown = c.copy(); f = fill(c, 1 - al, 6); c = np.where(hit[..., None], c, f); c = strokes(c, dab)
    line = blur(al, outline * SS * 0.8); line = np.clip(line * 2.6, 0, 1)
    rgb = c * al[..., None] + np.array([10, 5, 16.]) * (1 - al[..., None])
    im = Image.fromarray(np.dstack([np.clip(rgb, 0, 255), line * 255]).astype('uint8'), 'RGBA')
    return im.resize((solid.w // SS, solid.h // SS), Image.LANCZOS)


def padlock(solid, x, y, w, h, tilt=0.0):
    """A laminated steel lock. (x, y) is where its shackle hangs; the plates and rivets are real relief."""
    ct, st = np.cos(tilt), np.sin(tilt); P = lambda u, v: (x + u * ct - v * st, y + u * st + v * ct)
    r = w * 0.085; half = w * 0.30; drop = h * 0.42; arc = [(half * np.sin(q), half - half * np.cos(q)) for q in np.linspace(-np.pi / 2, np.pi / 2, 24)]
    pts = [(-half, drop)] + [(a, b) for a, b in arc] + [(half, drop)]
    solid.tube([(*P(a, b - r), 2) for a, b in pts], r, 1, 0.4)
    top = drop - r; yy, xx = np.mgrid[0:solid.h, 0:solid.w] / float(SS); u = (xx - x) * ct + (yy - y) * st; v = -(xx - x) * st + (yy - y) * ct - top
    R = w * 0.12; qx, qy = np.abs(u) - (w / 2 - R), np.abs(v - h / 2) - (h / 2 - R)
    d = np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - R; inside = d < 0
    bev = 9.0; e = np.clip(-d / bev, 0, 1); slope = np.sqrt(np.maximum(0, 1 - e ** 2)) * 0.9
    gy, gx = np.gradient(d); nx, ny = gx * slope * SS, gy * slope * SS
    plate = h / 7.0; ph = (v % plate) / plate; ny = ny + np.where(e >= 0.35, np.where(ph < 0.26, -0.7, np.where(ph > 0.74, 0.93, 0.16)), 0)
    nx = nx + 0.6 * u / (w / 2) + 0.12 * (fbm(solid.w, solid.h, 30, 12, 3) - 0.5)
    z = 16 + e * 8
    for px in (-0.36, 0.36):
        for py in (0.1, 0.9):
            du, dv = u - px * w, v - py * h; q = np.hypot(du, dv) / (w * 0.065); m = q < 1; nx = np.where(m, du / (w * 0.065), nx); ny = np.where(m, dv / (w * 0.065), ny); z = np.where(m, z + 4 * np.sqrt(np.maximum(0, 1 - q * q)), z)
    ln = np.sqrt(nx ** 2 + ny ** 2); k = np.where(ln > 0.97, 0.97 / np.maximum(ln, 1e-6), 1); nx, ny = nx * k, ny * k; nz = np.sqrt(np.maximum(0.02, 1 - nx ** 2 - ny ** 2))
    n = np.stack([nx * ct - ny * st, nx * st + ny * ct, nz], -1); m = inside & (z * SS > solid.z)
    solid.z[m] = z[m] * SS; solid.n[m] = n[m]; solid.kind[m] = 1; solid.part[m] = 0.5
    hole = np.minimum(np.hypot(u, v - h * 0.50) - w * 0.085, np.maximum(np.abs(u) - w * 0.035, np.abs(v - h * 0.63) - h * 0.12))
    ring = (np.abs(np.hypot(u, v - h * 0.55) - w * 0.21) < w * 0.045)
    q = (np.hypot(u, v - h * 0.55) - w * 0.21) / (w * 0.045); a = np.hypot(u, v - h * 0.55) + 1e-6
    rn = np.stack([u / a * q, (v - h * 0.55) / a * q, np.sqrt(np.maximum(0.02, 1 - q ** 2))], -1); solid.n[ring & m] = rn[ring & m]; solid.kind[ring & m] = 3
    dark = (hole < 0) & m; solid.n[dark] = (0, 0, 0.0)


def grip(solid, x, y, length, r):
    """The handle: a wrapped leather roll, flared a little, with steel collars, a ring and studs. (x, y) is its top."""
    solid.tube([(x, y - 4, 4), (x + 2, y + length, 4)], (r * 0.86, r, r * 0.94, r * 1.0, r * 1.1), 2)
    yy, xx = np.mgrid[0:solid.h, 0:solid.w] / float(SS)
    for v, k, tall in ((-6, 1.16, 9), (4, 1.04, 5), (length - 6, 1.1, 5), (length + 6, 1.26, 10)):       # turned collars
        dx, dy = (xx - x - v / length * 2) / (r * k), (yy - y - v - 0.16 * r * np.sqrt(np.maximum(0, 1 - ((xx - x) / (r * k)) ** 2))) / tall
        m = (np.abs(dx) < 1) & (np.abs(dy) < 1); ny = dy * 0.75; nx = dx * 0.93; nz = np.sqrt(np.maximum(0.03, 1 - nx ** 2 - ny ** 2))
        solid.n[m] = np.stack([nx, ny, nz], -1)[m]; solid.kind[m] = 1; solid.part[m] = 0.5; solid.z[m] = 34 * SS
    for i in range(4):                             # pointed studs down the middle, as on the winner's glove
        cy = y + length * (0.2 + 0.2 * i); yy, xx = np.mgrid[0:solid.h, 0:solid.w] / float(SS); s = 8.5; dx, dy = xx - x - 1, yy - cy
        m = np.abs(dx) + np.abs(dy) < s; nx, ny = np.sign(dx) * 0.56, np.sign(dy) * 0.56
        solid.n[m] = np.stack([nx, ny, np.full_like(nx, 0.61)], -1)[m]; solid.kind[m] = 1; solid.z[m] = 60 * SS
    solid.tube([(x + 2 + 15 * np.sin(q), y + length + 25 - 15 * np.cos(q), 6 + 6 * np.sin(q)) for q in np.linspace(0, 2 * np.pi, 30)], 3.6, 1, 0.7)
