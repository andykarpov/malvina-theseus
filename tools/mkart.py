#!/usr/bin/env python3
"""Рисунки игры из кода эскизов: Theseus.dat (фон RGB565 и лист ARGB4444 с дизерингом, полосами, сжато), art.c, art.h.
PNG системой не читаем: на 68000 это 26 секунд.
usage: mkart.py КАТАЛОГ | mkart.py icon ФАЙЛ.png"""
import io, os, struct, subprocess, sys, zlib
import numpy as np
from PIL import Image
import sketch as S
from sketch import Pen, T

Q = [520 // n for n in (5, 6, 7, 8)]                            # сторона клетки поля
R = [184 // n for n in (5, 6, 7, 8)]                            # и клетки панели реле
L = T['lab']
L.update(cell='#eeddbb', slot='#bbaa77', off='#443322')          # ровные цвета - точно на сетке ARGB4444, без узора дизеринга


BAND = 32                                                       # строк в полосе
BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]])


def pixels(p, w, h):
    s = subprocess.run(['rsvg-convert'], input=p.svg(w, h).encode(), capture_output=True, check=True).stdout
    return np.asarray(Image.open(io.BytesIO(s)).convert('RGBA')).astype(int)


def quant(v, bits):
    d = BAYER[np.ix_(np.arange(v.shape[0]) & 3, np.arange(v.shape[1]) & 3)]
    return (v * ((1 << bits) - 1) * 16 + d * 255) // (255 * 16)          # точный цвет остаётся точным


def to565(a): return quant(a[..., 0], 5) << 11 | quant(a[..., 1], 6) << 5 | quant(a[..., 2], 5)
def to4444(a):
    al = (a[..., 3] * 15 + 127) // 255
    return np.where(al == 0, 0, al << 12 | quant(a[..., 0], 4) << 8 | quant(a[..., 1], 4) << 4 | quant(a[..., 2], 4))


def pack(w):
    """слово n < 8000h: n слов как есть; 8000h | n, отступ: повтор n слов"""
    out, lit, seen, i, n = [], [], {}, 0, len(w)
    while i < n:
        best = off = 0; k = tuple(w[i:i + 3])
        for j in seen.get(k, ())[-8:] if len(k) == 3 else ():
            if i - j > 0xffff: continue
            m = 3
            while i + m < n and m < 0x7fff and w[j + m] == w[i + m]: m += 1
            if m > best: best, off = m, i - j
        if best:
            if lit: out += [len(lit)] + lit; lit = []
            out += [0x8000 | best, off]
        else: lit.append(w[i])
        for q in range(i, min(i + max(best, 1), n - 2)): seen.setdefault(tuple(w[q:q + 3]), []).append(q)
        i += max(best, 1)
    return out + ([len(lit)] + lit if lit else [])


def unpack(p):
    o, i = [], 0
    while i < len(p):
        c = p[i]; i += 1
        if c & 0x8000:
            for _ in range(c & 0x7fff): o.append(o[-p[i]])
            i += 1
        else: o += p[i:i + c]; i += c
    return o


def bands(px):
    """полосы: слово длины, сжатые слова"""
    out, most = [], 0
    for y in range(0, len(px), BAND):
        w = px[y:y + BAND].ravel().tolist(); z = pack(w); assert unpack(z) == w and len(z) < 0x10000
        out += [len(z)] + z; most = max(most, len(z))
    return out, most


def png(p, w, h, path): subprocess.run(['rsvg-convert', '-o', path], input=p.svg(w, h).encode(), check=True)


def icon(path):
    p = Pen('lab'); p.g(0, 0, .5); p.rect(3, 3, 90, 90, L['bg2'], 20, 4); p.path('M14 22H60V50', sw=8, ink='#e0a63a')
    S.mouse(p, 42, 66, .82); S.cheese(p, 74, 30, .55); p.end(); png(p, 48, 48, path)


def pics():
    """имя, рисунок, x, y, w, h: начало координат - точка, за которую картинку ставят"""
    for i, q in enumerate(Q):
        k, t = q / 104, max(8, 11 * q / 104); h = q // 2
        yield f'cell{i}', (lambda p, q=q, k=k: p.rect(3, 3, q - 6, q - 6, L['cell'], 8 * k, 1, L['slot'])), 0, 0, q, q
        for nm, f in (('wall', lambda p, r, t: p.rect(*r, 'url(#wall)', t / 3, 1.4)), ('ghost', lambda p, r, t: p.raw(
                f'<rect x="{r[0]}" y="{r[1]}" width="{r[2]}" height="{r[3]}" rx="3" fill="{L["lamp"]}" fill-opacity=".4" stroke="{L["ink"]}" stroke-width="2" stroke-dasharray="5 4"/>'))):
            yield f'{nm}h{i}', (lambda p, f=f, q=q, t=t: f(p, (2, -t / 2, q - 4, t), t)), 0, -8, q, 16
            yield f'{nm}v{i}', (lambda p, f=f, q=q, t=t: f(p, (-t / 2, 2, t, q - 4), t)), -8, 0, 16, q
        yield f'freeh{i}', (lambda p, q=q, t=t: p.rect(2, -t / 2 - 2, q - 4, t + 4, L['lamp'], 4, 2)), 0, -10, q, 20
        yield f'freev{i}', (lambda p, q=q, t=t: p.rect(-t / 2 - 2, 2, t + 4, q - 4, L['lamp'], 4, 2)), -10, 0, 20, q
        yield f'crumbs{i}', (lambda p, k=k: S.crumbs(p, 0, 0, k * 1.5)), -h, -h, 2 * h, 2 * h
        yield f'eaten{i}', (lambda p, k=k: S.crumbs(p, 0, 0, k * 1.5, True)), -h, -h, 2 * h, 2 * h
        yield f'dome{i}', (lambda p, k=k: S.dome(p, 0, 0, k * 1.05)), -h, -h, 2 * h, 2 * h
        yield f'cheese{i}', (lambda p, k=k: S.cheese(p, 0, 0, k * 1.1)), -h, -h, 2 * h, 2 * h
        for d in range(4): yield f'arrow{i}{d}', (lambda p, d=d, q=q: S.arrow(p, 0, 0, d, q * .27, L['arrow'], .55)), -h, -h, 2 * h, 2 * h
        m = int(70 * k) + 2
        for a in range(8): yield f'mouse{i}{a}', (lambda p, a=a, k=k: S.mouse(p, 0, 0, k * .95, (a - 2) * 45)), -m, -m, 2 * m, 2 * m
    for i, r in enumerate(R):
        for nm, c in (('off', L['off']), ('on', L['lamp'])): yield f'relay{nm}{i}', (lambda p, r=r, c=c: p.rect(1.5, 1.5, r - 3, r - 3, c, 3, 1)), 0, 0, r, r
        for d in range(4):
            for nm, c in (('lit', L['lamp']), ('ink', L['ink'])): yield f'{nm}{i}{d}', (lambda p, d=d, r=r, c=c: S.arrow(p, r / 2, r / 2, d, r * .27, c)), 0, 0, r, r
    yield 'dot', lambda p: p.circ(0, 0, 3, L['lamp'], 0), -4, -4, 8, 8
    yield 'lampoff', lambda p: p.circ(0, 0, 8, L['off']), -14, -14, 28, 28
    yield 'lampon', lambda p: (p.circ(0, 0, 13, L['lamp'], 0, op=.3), p.circ(0, 0, 8, L['lamp'])), -14, -14, 28, 28
    for nm, w, h in (('wide', 188, 32), ('half', 91, 32), ('opt', 140, 36), ('big', 140, 40), ('win', 190, 40), ('menu', 270, 44)):
        for st, c in (('', 'url(#btn)'), ('d', '#4a0c0a'), ('o', L['off'])): yield f'b{nm}{st}', (lambda p, w=w, h=h, c=c: p.rect(1, 1, w - 2, h - 2, c, 8)), 0, 0, w, h
    def speaker(p, c):
        if c: p.rect(1, 1, 42, 30, c, 8, 0)
        p.g(20, 16); p.path('M-9 -4H-4L3 -10V10L-4 4H-9Z', L['text'], 1); p.path('M7 -5Q11 0 7 5M11 -9Q18 0 11 9', sw=2, ink=L['text']); p.end()
    yield 'speaker', lambda p: speaker(p, None), 0, 0, 44, 32
    yield 'speakerd', lambda p: speaker(p, L['off']), 0, 0, 44, 32
    yield 'sounddlg', lambda p: p.rect(1, 1, 398, 248, 'url(#panel)', 12), 0, 0, 400, 250
    yield 'track', lambda p: p.rect(1, 1, 200, 10, L['off'], 5), 0, 0, 202, 12
    yield 'level', lambda p: p.rect(1, 1, 200, 10, 'url(#wall)', 5), 0, 0, 202, 12
    yield 'knob', lambda p: p.circ(0, 0, 11, 'url(#wall)'), -13, -13, 26, 26
    yield 'tag', lambda p: p.rect(1, 1, 32, 19, 'url(#btn)', 6, 1.6), 0, 0, 34, 21
    for nm, s in (('ru', 'Тесей'), ('en', 'Theseus')): yield f'title{nm}', (lambda p, s=s: p.text(0, 58, s, 68 if s[0] == 'Т' else 62)), 0, 0, 340, 78
    yield 'windlg', lambda p: (p.rect(1, 1, 458, 248, 'url(#panel)', 12), S.mouse(p, 170, 98, 1.7), S.cheese(p, 300, 96, 1.7)), 0, 0, 460, 250
    yield 'lcard', lambda p: p.rect(1, 1, 102, 98, '#332222', 8), 0, 0, 104, 100
    yield 'lcardo', lambda p: p.rect(1, 1, 102, 98, L['off'], 8), 0, 0, 104, 100
    yield 'dialog', lambda p: p.rect(1, 1, 498, 328, 'url(#panel)', 12), 0, 0, 500, 330
    for i, n in enumerate((5, 6, 7, 8)):
        for st, c in (('', L['off']), ('on', L['btn'][0])):
            def card(p, n=n, c=c):
                p.rect(1, 1, 96, 116, c, 8); q = 70 / n
                for j in range(n + 1): p.path(f'M{14+j*q:.1f} 12V82M14 {12+j*q:.1f}H84', sw=1.2, ink=L['lamp'])
            yield f'card{i}{st}', card, 0, 0, 98, 118


RATE = 16000


def sounds():
    """Звуки считаются формулами: S16, моно, 16 кГц."""
    rng = np.random.default_rng(1950); t = lambda s: np.arange(int(RATE * s)) / RATE
    ring = lambda t, f, d: np.sin(2 * np.pi * f * t) * np.exp(-t / d)
    noise = lambda t, d, k=1: np.convolve(rng.standard_normal(len(t)), np.ones(k) / k, 'same') * np.exp(-t / d)
    out = {}
    a = t(.045); b = np.maximum(a - .012, 0); out['relay'] = noise(a, .002) + .7 * ring(a, 2900, .004) + (a > .012) * (.6 * noise(b, .002) + .5 * ring(b, 2100, .005))   # якорь: удар и отскок
    a = t(.11); out['bump'] = ring(a, 190, .03) + .6 * ring(a, 1450, .012) + .5 * noise(a, .006, 3)
    a = t(.09); out['wall'] = ring(a, 520, .02) + .6 * ring(a, 1240, .012) + .4 * noise(a, .004, 2)
    a = t(.2); out['motor'] = (np.sign(np.sin(2 * np.pi * 96 * a)) * .4 + np.sin(2 * np.pi * 192 * a + np.sin(2 * np.pi * 24 * a)) + .15 * noise(a, 9, 4)) * np.sin(np.pi * a / .2)
    a = t(.75); out['cheese'] = sum((a >= s) * ring(np.maximum(a - s, 0), f, .22) * (1 + .3 * np.sin(2 * np.pi * f * 2.76 * np.maximum(a - s, 0))) for s, f in ((0, 880), (.11, 1174.7), (.22, 1480), (.33, 1760)))
    for k, v in out.items():
        n = len(v); v = v * np.minimum(1, np.minimum(np.arange(n) / 8, (n - 1 - np.arange(n)) / 160)); out[k] = (v / np.abs(v).max() * 26000).round().astype(int)
    return out


def main(out):
    p = Pen('lab'); S.bench(p); p.rect(-4, -4, 808, 40, 'url(#panel)')
    p.rect(S.BX - 13, S.BY - 13, S.BS + 26, S.BS + 26, L['table'], 12); p.rect(S.PX, 46, S.PW, 544, 'url(#panel)', 10)
    back, m1 = bands(to565(pixels(p, 800, 600)))
    p = Pen('lab'); S.bench(p); m = S.Maze(5, 4, 3); S.board(p, m, False, box=(430, 130, 330), who=False); S.mouse(p, 300, 520, 1.5, -8)
    more, m3 = bands(to565(pixels(p, 800, 600))); back += more; m1 = max(m1, m3)
    every, at, x, y, row, W = list(pics()), {}, 0, 0, 0, 1024
    for n, _, _, _, w, h in sorted(every, key=lambda e: -e[5]):
        if x + w > W: x, y, row = 0, y + row, 0
        at[n] = x, y; x += w; row = max(row, h)
    H = y + row; p = Pen('lab')
    for n, f, ox, oy, w, h in every:
        p.raw(f'<svg x="{at[n][0]}" y="{at[n][1]}" width="{w}" height="{h}" viewBox="{ox} {oy} {w} {h}">'); f(p); p.raw('</svg>')
    pics2, m2 = bands(to4444(pixels(p, W, H))); snd = sounds()
    wave = np.concatenate(list(snd.values())); body = wave.astype('>i2').tobytes() + np.array(back + pics2, dtype='>u2').tobytes()
    with open(os.path.join(out, 'Theseus.dat'), 'wb') as f: f.write(struct.pack('>I', zlib.crc32(body)) + body)
    with open(os.path.join(out, 'art.h'), 'w') as f:
        f.write('#include <stdint.h>\nstruct art { int16_t x, y, w, h, ox, oy; };\nenum {\n' + ''.join(f'\tA_{e[0].upper()},\n' for e in every)
                + f'\tA_N }};\nextern const struct art art[A_N];\n#define SHEET_W {W}\n#define SHEET_H {H}\nenum {{ ' + ', '.join('S_' + k.upper() for k in snd) + f', S_N }};\nextern const struct sound {{ int32_t at, n; }} snds[S_N];\n#define SND_RATE {RATE}\n#define SND_ALL {len(wave)}\n#define BAND {BAND}\n#define PACK_MAX {max(m1, m2)}\n#define ART_ID 0x{zlib.crc32(body):08x}u\n#define A_KIND (A_CELL1 - A_CELL0)      /* картинок на один размер поля */\n#define A_RKIND (A_RELAYOFF1 - A_RELAYOFF0)\n')
    with open(os.path.join(out, 'art.c'), 'w') as f:
        f.write('#include "art.h"\nconst struct art art[A_N] = {\n' + ''.join(f'\t{{ {at[n][0]}, {at[n][1]}, {w}, {h}, {ox}, {oy} }},\n' for n, _, ox, oy, w, h in every) + '};\n')
        at2 = np.cumsum([0] + [len(v) for v in snd.values()]); f.write('const struct sound snds[S_N] = { ' + ', '.join(f'{{ {a}, {len(v)} }}' for a, v in zip(at2, snd.values())) + ' };\n')
    print(f'art: {len(every)} картинок, лист {W} x {H}, Theseus.dat {len(body) // 1024} КБ')


if __name__ == '__main__': icon(sys.argv[2]) if sys.argv[1] == 'icon' else main(sys.argv[1])
