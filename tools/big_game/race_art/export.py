"""Writes the tire iron as changes to the twelve club drawings: rows of pixels to put in, 0 where the bat goes away.
Only our own pixels and holes are written; the rider stays in the player's copy of the game."""
import sys
dst = sys.argv[2]; sys.argv = sys.argv[:2]
from iron import *
new = build(); lines = []; index = []; at = 0; data = []
for level, name in enumerate(('HIBOB.DAT', 'LOBOB.DAT')):
    old = frames(name)
    for k in SPEC:
        a, b = old[k - 1], new[name][k - 1]; start = len(data)
        for y in range(a.shape[0]):
            xs = np.nonzero(a[y] != b[y])[0]
            for run in np.split(xs, np.nonzero(np.diff(xs) > 1)[0] + 1) if len(xs) else []:
                data += [y, int(run[0]), len(run)] + [int(v) for v in b[y, run]]
        index.append((k - 1, a.shape[1], a.shape[0], start, len(data) - start))
        c = a.copy(); i = start                    # read back what was written
        while i < len(data): y, x, n = data[i:i + 3]; c[y, x:x + n] = data[i + 3:i + 3 + n]; i += 3 + n
        assert (c == b).all()
with open(dst, 'w', newline='\n') as f:
    f.write('/* Made by tools/race_art/export.py; our own drawing. Runs of row, column, count, pixels; pixel 0 takes the bat away. */\n')
    f.write('static const struct { uint16_t frame; uint8_t width, height; uint16_t start, length; } iron_frames[] = {\n')
    f.writelines('    {%d, %d, %d, %d, %d},\n' % r for r in index); f.write('};\nstatic const uint8_t iron_pixels[] = {\n')
    f.writelines('    ' + ','.join(map(str, data[i:i + 40])) + ',\n' for i in range(0, len(data), 40)); f.write('};\n')
print(len(index), 'frames', len(data), 'bytes')
