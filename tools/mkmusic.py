#!/usr/bin/env python3
"""Музыка игры, своя (класс Song - из «Мастерской Мальвины») -> файлы MIDI (формат 0, General MIDI, 96 долей на четверть), каждая зациклена целыми тактами.
usage: mkmusic.py КАТАЛОГ [music_data.c]; второй файл - те же пьесы для src/music.c"""
import os, struct, sys

TPQ, EI = 96, 48                                                # тиков в четверти, в восьмой
STEP = dict(C=0, D=2, E=4, F=5, G=7, A=9, B=11)
CHORD = {'': (0, 4, 7), 'm': (0, 3, 7), '7': (0, 4, 7, 10)}


def pitch(s): return STEP[s[0]] + s.count('#') - s[1:].count('b') + 12 * (int(s[-1]) + 1)


def chord(s):
    n = 2 if s[1:2] in ('#', 'b') else 1
    return (STEP[s[0]] + s[1:n].count('#') - s[1:n].count('b')) % 12, CHORD[s[n:]]


class Song:
    def __init__(self, name, bpm, beats):
        self.name, self.bpm, self.bar, self.ev, self.notes = name, bpm, beats * 2, [], []       # bar: восьмых в такте
        self.ev.append((0, 0, b'\xff\x51\x03' + (60000000 // bpm).to_bytes(3, 'big')))
        self.ev.append((0, 0, bytes((0xff, 0x58, 4, beats, 2, 24, 8)))); self.parts = []

    def part(self, ch, prog, vol, pan=64, rev=50):
        self.parts.append((ch, prog, vol, pan, rev))
        for m in ((0xc0 | ch, prog),) * (ch != 9) + ((0xb0 | ch, 7, vol), (0xb0 | ch, 10, pan), (0xb0 | ch, 91, rev)): self.ev.append((0, 1, bytes(m)))

    def note(self, ch, t, n, d, v):
        """t, d - в восьмых от начала"""
        self.notes.append((t, n, d, ch)); a = round(t * EI); b = max(a + 4, round((t + d) * EI) - 3)
        self.ev += [(a, 3, bytes((0x90 | ch, n, v))), (b, 2, bytes((0x80 | ch, n, 0)))]

    def line(self, ch, bar, bars, v, up=0, legato=.95):
        """мелодия: строка на такт, «нота:восьмых», R - пауза"""
        for i, s in enumerate(bars):
            t = 0
            for w in s.split():
                n, d = w.split(':'); d = int(d)
                if n != 'R': self.note(ch, (bar + i) * self.bar + t, pitch(n) + up, d * legato, v + (6 if t == 0 else 0) - (4 if t % 2 else 0))
                t += d
            assert t == self.bar, (self.name, bar + i, s)

    def save(self, d, bars):
        end, out, at = bars * self.bar * EI, b'', 0
        assert max(t for t, *_ in self.notes) < bars * self.bar
        for t, _, m in sorted(((min(t, end), k, m) for t, k, m in self.ev), key=lambda e: e[:2]):       # хвосты - до конца круга
            x, at = t - at, t; q = bytes((x & 127,))
            while x > 127: x >>= 7; q = bytes((x & 127 | 128,)) + q
            out += q + m
        x = end - at; assert x < 128; out += bytes((x,)) + b'\xff\x2f\x00'
        open(os.path.join(d, self.name + '.mid'), 'wb').write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, TPQ) + b'MTrk' + struct.pack('>I', len(out)) + out)
        sec = bars * self.bar / 2 * 60 / self.bpm
        self.end = end
        print(f'{self.name}: {bars} тактов, {sec:.0f} с, {len(self.notes)} нот, {len(out)} байт')


    def c(self):
        """по группам: через сколько тиков, сколько байт, байты сообщений; 0 байт - сначала"""
        at, out, ev = 0, [], sorted(((min(t, self.end), k, m) for t, k, m in self.ev if k > 1), key=lambda e: e[:2])
        for t in sorted({e[0] for e in ev} | {self.end}):
            m = b''.join(e[2] for e in ev if e[0] == t); last = t == self.end
            assert t - at < 256 and len(m) < 256
            out += [t - at, len(m), *m] if m else []
            if last: out += [0 if m else t - at, 0]
            at = t
        rows = '\n'.join(','.join(map(str, out[i:i + 32])) + ',' for i in range(0, len(out), 32))
        part = ', '.join('{ %d, %d, %d, %d, %d }' % p for p in self.parts)
        return (f'static const uint8_t d_{self.name}[{len(out)}] = {{\n{rows}\n}};\n',
                f'\t{{ d_{self.name}, {round(60e6 / self.bpm / TPQ)}, {len(self.parts)}, {{ {part} }} }},\n')


def near(pc, low): return low + (pc - low) % 12                  # нота pc не ниже low


def table():
    """Стол: любопытная мышь; челеста, кларнет, пиццикато и пощёлкивание реле"""
    s = Song('table', 104, 4)
    s.part(0, 8, 104, 56, 60); s.part(1, 71, 82, 74, 60); s.part(2, 45, 108, 64, 30); s.part(3, 46, 70, 44, 65); s.part(9, 0, 62)    # челеста, кларнет, пиццикато, арфа
    h = ['D5:2 F5:1 E5:1 D5:2 A4:2', 'E5:2 G5:1 F5:1 E5:4', 'F5:2 A5:1 G5:1 F5:2 D5:2', 'E5:3 C5:1 A4:4', 'D5:2 F5:2 Bb5:3 A5:1', 'G5:2 E5:2 C5:2 E5:2']
    a1, a2 = h + ['F5:1 E5:1 D5:2 A4:2 D5:2', 'C#5:2 E5:2 A4:4'], h + ['F5:1 E5:1 D5:2 C#5:2 E5:2', 'D5:6 R:2']
    b = ['A5:3 G5:1 F5:2 C5:2', 'G5:3 F5:1 E5:4', 'Bb5:2 A5:1 G5:1 D5:4', 'F5:2 A5:2 D5:4', 'F5:3 D5:1 Bb4:2 D5:2', 'C5:2 F5:2 A5:4', 'G5:2 Bb5:2 D5:2 G5:2', 'A5:2 G5:2 E5:2 C#5:2']
    c1, c2, cb = 'Dm C Dm Am Bb C Dm A7'.split(), 'Dm C Dm Am Bb C Dm/A7 Dm'.split(), 'F C Gm Dm Bb F Gm A7'.split()
    s.line(0, 0, a1, 82, 12); s.line(1, 8, a2, 74); s.line(1, 16, b, 76); s.line(0, 20, b[4:], 58, 12); s.line(0, 24, a2, 86, 12); s.line(1, 28, a2[4:], 60)
    prog = c1 + c2 + cb + c2
    for i, c in enumerate(prog):
        for k, x in enumerate(c.split('/') * (1 if '/' in c else 2)):
            pc, iv = chord(x); t = i * 8 + k * 4
            s.note(2, t, near(pc, 38) + (7 if k and '/' not in c else 0), 1.2, 84)
            up = sorted(near((pc + n) % 12, 55) for n in iv[:3])
            for q, n in enumerate((up[1], up[2])): s.note(3, t + 2 + q, n, .9, 54 - 6 * q)
        for q in range(8):
            if (q * 5 + i) % 8 in (0, 3, 5): s.note(9, i * 8 + q, 76 if q % 4 == 0 else 77, .4, 40 if q % 4 == 0 else 28)       # реле
    return s, 32, prog


def check(s, prog):
    """сильные доли мелодии - из аккорда; выводит, что не так"""
    for t, n, d, ch in s.notes:
        if ch > 1 or t % (4 if s.bar == 8 else 6) or d < 1.5: continue
        c = prog[int(t // s.bar)].split('/'); pc, iv = chord(c[1 if len(c) > 1 and t % s.bar >= 4 else 0])
        if (n - pc) % 12 not in iv: print(f'  {s.name}: такт {int(t // s.bar) + 1}, доля {t % s.bar / 2 + 1:g}: {n} не из {c}')


if __name__ == '__main__':
    os.makedirs(sys.argv[1], exist_ok=True)
    code = []
    for f in (table,): s, n, prog = f(); s.save(sys.argv[1], n); check(s, prog); code.append(s.c())       # порядок MUS_* из music.h
    if len(sys.argv) > 2:
        open(sys.argv[2], 'w').write('#include "music.h"\n' + ''.join(a for a, _ in code) + 'const mus_song mus_songs[MUS_N] = {\n' + ''.join(b for _, b in code) + '};\n')
