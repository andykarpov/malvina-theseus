#!/usr/bin/env python3
"""Музыка и звуки сцены. usage: sound.py midi.txt sound.wav table.mid"""
import sys, wave
import numpy as np


def notes(b, smf):
    """[(канал, нота)] включений и то, что осталось звучать"""
    i, st, on, down = 22 if smf else 0, 0, [], set()
    while i < len(b):
        if smf:
            while b[i] > 127: i += 1
            i += 1
            if b[i] == 255: i += 3 + b[i + 2]; continue
        if b[i] >= 0xf0:
            while b[i] != 0xf7: i += 1
            i += 1; continue
        if b[i] > 127: st = b[i]; i += 1
        k, c = st >> 4, st & 15; n = 1 if k in (12, 13) else 2; d = b[i:i + n]; i += n
        if k == 9: on.append((c, d[0])); down.add((c, d[0]))
        if k == 8: down.discard((c, d[0]))
        if k == 11 and d[0] == 123: down = {x for x in down if x[0] != c}
    return on, down


song, _ = notes(open(sys.argv[3], 'rb').read(), True)
got, down = notes(bytes(int(x, 16) for x in open(sys.argv[1]).read().split()), False)
assert len(got) > 100 and got[:100] == song[:100], 'музыка не та'
assert not down, 'после выхода музыка звучит'
w = wave.open(sys.argv[2]); a = np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(int); peak = int(np.abs(a).max())
assert 3000 < peak < 32700, f'звук: пик {peak}'
print(f'музыка: {len(got)} нот из пьесы в {len(song)}; звук: пик {peak}, громкой записи {(np.abs(a) > 500).mean() * 100:.1f} %')
