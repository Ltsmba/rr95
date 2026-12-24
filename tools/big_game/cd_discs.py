# Four home-made discs for the race CD player, in place of the disc label scans that came with rr95.
#   python cd_discs.py <output folder>
import math, os, random, sys
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont
N, K = 512, 3
S = N * K
FONTS = os.path.join(os.environ['WINDIR'], 'Fonts')
DISCS = {
    'PC':   dict(label=(226, 178, 40),  ink=(28, 24, 20),    big='PC',   small='MIDI mix'),
    '3DO':  dict(label=(196, 72, 34),   ink=(24, 16, 14),    big='3DO',  small='race tape'),
    'PS1':  dict(label=(92, 84, 150),   ink=(238, 234, 226), big='PS1',  small='road mix'),
    'BAND': dict(label=(120, 30, 28),   ink=(240, 226, 200), big='BAND', small='play it LOUD'),
}

def ring(outer, inner):
    m = Image.new('L', (S, S), 0); d = ImageDraw.Draw(m); c = S / 2
    d.ellipse((c - outer, c - outer, c + outer, c + outer), fill=255)
    if inner: d.ellipse((c - inner, c - inner, c + inner, c + inner), fill=0)
    return m

def sheen(seed):
    """Light and dark rays from the middle, like a real disc."""
    n = 256; im = Image.new('L', (n, n)); px = im.load(); r = random.Random(seed); a0 = r.uniform(0.5, 1.0)
    for y in range(n):
        for x in range(n):
            a = math.atan2(y - n / 2, x - n / 2)
            px[x, y] = int(128 + 58 * math.cos(2 * (a - a0)) ** 9 + 30 * math.cos(2 * (a - a0 - 1.1)) ** 15)
    return im.resize((S, S), Image.BICUBIC)

def scribble(text, size, ink, tilt, seed):
    f = ImageFont.truetype(os.path.join(FONTS, 'Inkfree.ttf'), size); r = random.Random(seed)
    w = int(f.getlength(text)) + size; im = Image.new('L', (w, size * 2), 0); d = ImageDraw.Draw(im)
    for _ in range(9):
        o = size // 34 + 1; d.text((size // 2 + r.randint(-o, o), size // 3 + r.randint(-o, o)), text, font=f, fill=235)
    im = im.rotate(tilt, Image.BICUBIC, expand=True); im = im.crop(im.getbbox())
    return im, Image.new('RGBA', im.size, ink + (255,))

def disc(name, label, ink, big, small):
    r = random.Random(name); c = S // 2
    out = Image.new('RGBA', (S, S), (0, 0, 0, 0))
    out.paste((206, 208, 212, 255), mask=ring(S * .498, S * .072))
    face = Image.new('RGB', (S, S), label); d = ImageDraw.Draw(face, 'RGBA')
    for _ in range(26):                                   # broad marker strokes
        y = r.randint(0, S); k = r.choice((0, 255)); w = r.randint(20, 90)
        d.line((-50, y, S + 50, y + r.randint(-190, 60)), fill=(k, k, k, r.randint(8, 30)), width=w)
    for _ in range(420):                                  # scuffs
        a, q = r.uniform(0, 6.283), r.uniform(.16, .48) * S; x, y = c + q * math.cos(a), c + q * math.sin(a); l = r.randint(6, 80); b = r.uniform(0, 6.283)
        d.line((x, y, x + l * math.cos(b), y + l * math.sin(b)), fill=(255, 255, 255, r.randint(14, 60)), width=r.randint(1, 4))
    out.paste(face, mask=ring(S * .486, S * .150))
    d = ImageDraw.Draw(out)
    for q, k, w in ((.498, 120, 5), (.486, 60, 5), (.150, 70, 5), (.118, 150, 4), (.072, 90, 6)):
        d.ellipse((c - q * S, c - q * S, c + q * S, c + q * S), outline=(k, k, k + 6, 255), width=w)
    for text, size, tilt, y in ((big, 330 if len(big) < 4 else 290, 7, .262), (small, 150, -4, .755)):
        m, col = scribble(text, size, ink, tilt, name + text)
        out.paste(col, (c - m.width // 2, int(S * y) - m.height // 2), m)
    s = sheen(name); rgb = out.convert('RGB')
    lit = ImageChops.overlay(rgb, Image.merge('RGB', (s, s, s)))
    lit = Image.blend(rgb, lit, .85); lit.putalpha(out.getchannel('A'))
    return lit.resize((N, N), Image.LANCZOS)

if __name__ == '__main__':
    os.makedirs(sys.argv[1], exist_ok=True)
    for n, k in DISCS.items(): disc(n, **k).save(os.path.join(sys.argv[1], n + '.png'), optimize=True)
