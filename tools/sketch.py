#!/usr/bin/env python3
"""Эскизы экранов 800x600 (SVG -> rsvg-convert). Вывод: docs/sketches/NN-*.png. Память реле на них настоящая: её считает
та же мышь, что в src/mouse.c."""
import math, os, random, subprocess
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'docs', 'sketches')
T = {
    'lab': dict(ink='#2a1a10', sw=2, bg='#4b2f1c', bg2='#6b4528', table='#d8c79c', cell='#e6d8b2', slot='#b7a374', wall=('#ffe29a', '#b87a1e'),
                panel=('#3a302a', '#1c1613'), text='#f3e3bd', dim='#a08c6a', lamp='#ffb52e', off='#4d3a26', btn=('#8a1f1a', '#5a100e'),
                body=('#c9ced6', '#7f8794'), ear='#d99a86', copper='#c8682c', arrow='#8a6a30', r=8),
    'cartoon': dict(ink='#2b2140', sw=3.5, bg='#7fd3ff', bg2='#a9e4ff', table='#ffcf6b', cell='#fff4d2', slot='#f0c98a', wall=('#ff7a6b', '#dc2f3f'),
                    panel=('#9b7bea', '#6a49c4'), text='#ffffff', dim='#d9ccff', lamp='#ffe36b', off='#4c319c', btn=('#ffb04d', '#f5761a'),
                    body=('#dfe6f2', '#9aa9c2'), ear='#ff9db0', copper='#e07a30', arrow='#d59a45', r=14),
    'blueprint': dict(ink='#eaf4ff', sw=1.6, bg='#123f70', bg2='#17497f', table='#123f70', cell='#17497f', slot='#2f639d', wall=('#eaf4ff', '#eaf4ff'),
                      panel=('#17497f', '#17497f'), text='#eaf4ff', dim='#8fb8e0', lamp='#ffe36b', off='#123f70', btn=('#1d5593', '#1d5593'),
                      body=('#17497f', '#17497f'), ear='#17497f', copper='#eaf4ff', arrow='#8fb8e0', r=4),
}
D = ((0, -1), (1, 0), (0, 1), (-1, 0))


class Maze:
    """Лабиринт и мышь (правила src/mouse.c)."""
    def __init__(s, n, seed, extra):
        r = random.Random(seed); s.n = n; s.w = {(x, y, d) for x in range(n) for y in range(n) for d in range(4)}
        seen, st = {(0, 0)}, [(0, 0)]
        while st:
            x, y = st[-1]
            o = [d for d in range(4) if 0 <= x + D[d][0] < n and 0 <= y + D[d][1] < n and (x + D[d][0], y + D[d][1]) not in seen]
            if not o: st.pop(); continue
            d = r.choice(o); s.open(x, y, d); c = (x + D[d][0], y + D[d][1]); seen.add(c); st.append(c)
        for _ in range(extra):
            x, y, d = r.randrange(n - 1), r.randrange(n - 1), r.choice((1, 2)); s.open(x, y, d)
        s.mem, s.known, s.at, s.goal, s.moves, s.trail = {}, set(), (0, n - 1), (n - 1, 0), 0, [(0, n - 1)]
    def open(s, x, y, d): s.w.discard((x, y, d)); s.w.discard((x + D[d][0], y + D[d][1], d ^ 2))
    def step(s):
        while True:
            d = s.mem[s.at] = (s.mem.get(s.at, 0) + 1) % 4
            if (*s.at, d) not in s.w: break
        s.known.add(s.at); s.dir = d; s.at = (s.at[0] + D[d][0], s.at[1] + D[d][1]); s.moves += 1; s.trail.append(s.at)
    def search(s, k=9999):
        while s.at != s.goal and k: s.step(); k -= 1
        return s
    def path(s, c):
        p = [c]
        while c != s.goal: d = s.mem[c]; c = (c[0] + D[d][0], c[1] + D[d][1]); p.append(c)
        return p


class Level:
    """Головоломка levels/NN.txt для рисунка: то же, что Maze после поиска."""
    def __init__(s, i):
        with open(os.path.join(OUT, '..', '..', 'levels', f'{i:02d}.txt')) as f: d = dict(l.rstrip().split(' = ') for l in f)
        n = s.n = int(d['size']); xy = lambda c: (int(c) % n, int(c) // n)
        s.w = {(*xy(c), k) for c, h in enumerate(d['walls']) for k in range(4) if int(h, 16) >> k & 1}
        s.mem = {xy(c): 'nesw'.index(h) for c, h in enumerate(d['memory']) if h != '.'}; s.known = set(s.mem)
        s.at, s.goal, s.dir = xy(d['start']), xy(d['cheese']), 1
        s.free = [(*xy(int(v) // 4), int(v) % 4) for v in d['free'].split()]; s.marks = [xy(c) for c in d.get('marks', '').split()]
        s.kind, s.limit, s.turns, s.solved = d['goal'], d.get('limit'), int(d['turns']), int(d['solved'])


class Pen:
    def __init__(s, th): s.t, s.o, s.name = T[th], [], th
    def raw(s, x): s.o.append(x)
    def a(s, fill, sw, ink, op): return f'fill="{fill}" stroke="{ink or s.t["ink"]}" stroke-width="{s.t["sw"] if sw is None else sw}" stroke-linejoin="round" stroke-linecap="round" opacity="{op}"'
    def rect(s, x, y, w, h, f, r=0, sw=None, ink=None, op=1): s.raw(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" {s.a(f, sw, ink, op)}/>')
    def circ(s, x, y, r, f, sw=None, ink=None, op=1): s.raw(f'<circle cx="{x}" cy="{y}" r="{r}" {s.a(f, sw, ink, op)}/>')
    def path(s, d, f='none', sw=None, ink=None, op=1, dash=''): s.raw(f'<path d="{d}" {s.a(f, sw, ink, op)}' + (f' stroke-dasharray="{dash}"' if dash else '') + '/>')
    def text(s, x, y, t, size=15, f=None, anchor='start', bold=True):
        fam = 'DejaVu Sans Mono' if s.name == 'blueprint' else 'DejaVu Serif' if s.name == 'lab' else 'DejaVu Sans'
        s.raw(f'<text x="{x}" y="{y}" font-family="{fam}" font-size="{size}" font-weight="{"bold" if bold else "normal"}" fill="{f or s.t["text"]}" text-anchor="{anchor}">{t}</text>')
    def g(s, x, y, k=1, a=0): s.raw(f'<g transform="translate({x} {y}) rotate({a}) scale({k})">')
    def end(s): s.raw('</g>')
    def svg(s, w=800, h=600):
        g = ''.join(f'<linearGradient id="{k}" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{s.t[k][0]}"/><stop offset="1" stop-color="{s.t[k][1]}"/></linearGradient>' for k in ('wall', 'panel', 'btn', 'body'))
        g += '<linearGradient id="cheese" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ffe36b"/><stop offset="1" stop-color="#f5a81c"/></linearGradient>'
        return f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}"><defs>{g}</defs>{"".join(s.o)}</svg>'
    def save(s, name, w=800, h=600):
        subprocess.run(['rsvg-convert', '-o', os.path.join(OUT, name + '.png')], input=s.svg(w, h).encode(), check=True); print(name)


def mouse(p, x, y, k=1, a=0):
    """Вид сверху, нос вправо: кузов на колёсах, медные усы, хвост-провод."""
    c = p.t; p.g(x, y, k, a)
    p.path('M-30 0C-44 -2 -40 14 -52 10S-58 -8 -66 -2', sw=3, ink=c['copper'])
    for sx in (-17, 11):
        for sy in (-19, 13): p.rect(sx - 6, sy, 12, 6, c['ink'] if p.name != 'blueprint' else c['cell'], 2, 1)
    p.path('M-31 0C-31 -19 -8 -20 8 -15C22 -11 34 -4 36 0C34 4 22 11 8 15C-8 20 -31 19 -31 0Z', 'url(#body)')
    p.path('M-20 0H2', sw=1.5, op=.5)
    for sy in (-12, 12): p.circ(5, sy, 7.5, c['ear'])
    for sy in (-5, 5): p.circ(20, sy, 2.2, c['ink'], 0)
    p.circ(36, 0, 3.4, c['copper'], 1)
    for e in (-15, -7, 7, 15): p.path(f'M31 {e/5}L46 {e}', sw=1.8, ink=c['copper'])
    p.end()


def cheese(p, x, y, k=1):
    p.g(x, y, k); f = 'none' if p.name == 'blueprint' else 'url(#cheese)'
    p.path('M-24 4L16 -16Q26 -8 25 4Z', f); p.path('M-24 4H25V18H-24Z', f)
    for a, b, r in ((-10, 11, 3.6), (6, 10, 4.6), (18, 13, 2.6), (12, -5, 3)): p.circ(a, b, r, 'none' if p.name == 'blueprint' else '#d98a12', 1)
    p.end()


def crumbs(p, x, y, k=1, got=False):
    """крошки, которые надо собрать; собранные - только след"""
    p.g(x, y, k); f = 'none' if got else 'url(#cheese)'; o = .45 if got else 1
    for d in ('M-13 5L-6 -6L3 4Z', 'M3 -4L12 -9L14 1Z', 'M3 13L9 6L15 13Z'): p.path(d, f, 1.6, op=o)
    p.end()


def dome(p, x, y, k=1, left=None):
    """сыр под колпаком; на бирке - сколько ходов ему ещё закрытым стоять"""
    p.g(x, y, k)
    p.raw(f'<path d="M-36 24V-4C-36 -44 36 -44 36 -4V24Z" fill="#dff1f5" fill-opacity=".42" stroke="{p.t["ink"]}" stroke-width="2"/>')
    p.path('M-27 -2C-26 -20 -16 -27 -6 -28', sw=3, ink='#ffffff', op=.8); p.circ(0, -39, 5, 'url(#wall)', 1.6); p.rect(-42, 23, 84, 8, 'url(#wall)', 4, 1.6); p.end()
    if left is not None: p.rect(x + 14 * k, y + 14 * k, 34, 21, 'url(#btn)', 6, 1.6); p.text(x + 14 * k + 17, y + 14 * k + 15.5, left, 13, anchor='middle')


def bench(p):
    c = p.t; p.rect(0, 0, 800, 600, c['bg'], sw=0)
    if p.name == 'lab':
        for y in range(0, 600, 75): p.rect(0, y, 800, 72, c['bg2'], sw=0, op=.45 + .1 * (y // 75 % 3)); p.path(f'M0 {y+30}Q300 {y+18} 520 {y+36}T800 {y+28}', sw=1, op=.25)
    elif p.name == 'blueprint':
        for k in range(0, 800, 20): p.path(f'M{k} 0V600M0 {k}H800', sw=.5, ink='#2f639d')
    else:
        for x, y, r in ((60, 80, 90), (520, 30, 120), (300, 590, 130), (760, 560, 90)): p.circ(x, y, r, c['bg2'], 0)


BX, BY, BS = 26, 58, 520
def board(p, m, arrows=True, trail=None, ghost=None, free=(), box=(BX, BY, BS), who=True, a=None):
    c, n = p.t, m.n; x0, y0, S = box; q = S / n; k = q / 104
    p.rect(x0 - 13, y0 - 13, S + 26, S + 26, c['table'], c['r'] + 4)
    for y in range(n):
        for x in range(n): p.rect(x0 + x * q + 3, y0 + y * q + 3, q - 6, q - 6, c['cell'], c['r'] * k, 1, c['slot'])
    if arrows:
        for (x, y) in m.known: arrow(p, x0 + (x + .5) * q, y0 + (y + .5) * q, m.mem[(x, y)], q * .27, c['arrow'], .55)
    if trail: p.path('M' + 'L'.join(f'{x0+(x+.5)*q:.1f} {y0+(y+.5)*q:.1f}' for x, y in trail), sw=4 * max(k, .7), ink=c['lamp'], op=.85, dash='2 10')
    t = max(8, 11 * k)
    for x, y, d in sorted(m.w):
        if (d in (0, 3)) and not (d == 0 and y == 0) and not (d == 3 and x == 0): continue
        a0, b0 = x0 + (x + (d == 1)) * q, y0 + (y + (d == 2)) * q
        if d in (0, 2): p.rect(a0 + 2, b0 - t / 2, q - 4, t, 'url(#wall)', t / 3, 1.4 if p.name != 'cartoon' else 2.2)
        else: p.rect(a0 - t / 2, b0 + 2, t, q - 4, 'url(#wall)', t / 3, 1.4 if p.name != 'cartoon' else 2.2)
    for x, y, d in free:
        a0, b0 = x0 + (x + (d == 1)) * q, y0 + (y + (d == 2)) * q
        r = (a0 + 2, b0 - t / 2 - 2, q - 4, t + 4) if d == 2 else (a0 - t / 2 - 2, b0 + 2, t + 4, q - 4)
        p.rect(*r, c['lamp'], 4, 2, op=.9)
    if ghost:
        x, y, d = ghost; a0, b0 = x0 + (x + (d == 1)) * q, y0 + (y + (d == 2)) * q
        r = (a0 + 2, b0 - t / 2, q - 4, t) if d == 2 else (a0 - t / 2, b0 + 2, t, q - 4)
        p.raw(f'<rect x="{r[0]}" y="{r[1]}" width="{r[2]}" height="{r[3]}" rx="3" fill="{c["lamp"]}" fill-opacity=".35" stroke="{c["ink"]}" stroke-width="2" stroke-dasharray="5 4"/>')
    cheese(p, x0 + (m.goal[0] + .5) * q, y0 + (m.goal[1] + .5) * q, k * 1.1)
    if who: mouse(p, x0 + (m.at[0] + .5) * q, y0 + (m.at[1] + .5) * q, k * .95, (m.dir - 1) * 90 if a is None else a)


def arrow(p, x, y, d, r, col, op=1):
    p.g(x, y, r / 10, (d - 1) * 90); p.path('M-9 0H7M1 -6L8 0L1 6', sw=2.6, ink=col, op=op); p.end()


def btn(p, x, y, w, h, s, size=15, on=True):
    p.rect(x, y, w, h, 'url(#btn)' if on else p.t['off'], min(p.t['r'], 12)); p.text(x + w / 2, y + h / 2 + size * .36, s, size, anchor='middle')


def head(p, l, r=''):
    p.rect(-4, -4, 808, 40, 'url(#panel)'); p.text(16, 24, l, 17); p.text(784, 24, r, 14, p.t['dim'], 'end', False)


PX, PW = 574, 212
def relays(p, m, y):
    """Панель реле: лампа на клетку, стрелка - что клетка помнит."""
    c = p.t; q = 184 / m.n; p.text(PX + PW / 2, y - 8, 'Память: реле', 13, c['dim'], 'middle', False)
    for i in range(m.n):
        for j in range(m.n):
            k = (i, j) in m.known; cx, cy = PX + 14 + (i + .5) * q, y + (j + .5) * q
            p.rect(cx - q / 2 + 1.5, cy - q / 2 + 1.5, q - 3, q - 3, c['lamp'] if k and (i, j) == m.at else c['off'], 3, 1)
            if k: arrow(p, cx, cy, m.mem[(i, j)], q * .27, c['ink'] if (i, j) == m.at and p.name != 'blueprint' else c['lamp'])


def panel(p, m, mode, stats, buttons):
    c = p.t; p.rect(PX, 46, PW, 544, 'url(#panel)', c['r'] + 2); relays(p, m, 76)
    for i, s in enumerate(('ищет', 'помнит')):
        x = PX + 26 + i * 92; on = i == mode
        if on: p.circ(x, 286, 13, c['lamp'], 0, op=.3)
        p.circ(x, 286, 8, c['lamp'] if on else c['off']); p.text(x + 15, 291, s, 13, None if on else c['dim'], bold=on)
    for i, (a, b) in enumerate(stats): p.text(PX + 16, 324 + i * 22, a, 13, c['dim'], bold=False); p.text(PX + PW - 16, 324 + i * 22, b, 14, anchor='end')
    y = 590 - 10 - 38 * len(buttons)
    for s in buttons:
        if isinstance(s, tuple): btn(p, PX + 12, y, 91, 32, s[0], 13); btn(p, PX + 109, y, 91, 32, s[1], 13)
        else: btn(p, PX + 12, y, PW - 24, 32, s, 14)
        y += 38


BTN = ['Пуск', ('Шаг', 'Быстрее'), 'Мышь на старт', 'Забыть всё', ('Поле', 'Меню')]
def exhibit(th, name, n, seed, extra, k):
    p, m = Pen(th), Maze(n, seed, extra).search(k); bench(p); head(p, 'Тесей', f'Стол {n} × {n}'); board(p, m)
    panel(p, m, 0, (('Ходов', str(m.moves)), ('Знает клеток', f'{len(m.known)} из {n*n}')), BTN); p.save(name)


def dialog(p, x, y, w, h, s):
    p.rect(0, 0, 800, 600, '#000', sw=0, op=.45); p.rect(x, y, w, h, 'url(#panel)', p.t['r'] + 4); p.text(x + w / 2, y + 36, s, 21, anchor='middle')


def main(th='lab'):
    os.makedirs(OUT, exist_ok=True)
    for i, s in enumerate(('lab', 'cartoon', 'blueprint')): exhibit(s, f'0{i+1}-style-{s}', 5, 4, 3, 17)
    exhibit(th, '04-table-8x8', 8, 11, 9, 70)

    m = Maze(5, 4, 3).search(); a = m.moves; m.trail = m.path((0, 4)); second = len(m.trail) - 1            # второй забег
    m.at = m.trail[len(m.trail) // 2]; m.dir = m.mem[m.at]
    p = Pen(th); bench(p); head(p, 'Тесей', 'Стол 5 × 5'); board(p, m, trail=m.trail, ghost=(1, 2, 2))
    panel(p, m, 1, (('Ходов', str(len(m.trail) // 2)), ('Первый забег', str(a)), ('Второй забег', str(second))), BTN); p.save('05-second-run')

    p = Pen(th); bench(p); board(p, m, False, box=(430, 130, 330), who=False)
    p.text(60, 150, 'Тесей', 68); p.text(64, 184, 'мышь, лабиринт и реле', 18, p.t['dim'], bold=False)
    for i, s in enumerate(('Стол', 'Головоломки', 'Настройки', 'Как это было: 1950', 'Выход')): btn(p, 64, 226 + i * 56, 270, 44, s, 17)
    mouse(p, 300, 548, 1.5, -8); p.save('06-title')

    p = Pen(th); bench(p); head(p, 'Тесей', 'Стол 5 × 5'); board(p, m); panel(p, m, 1, (), BTN); dialog(p, 150, 130, 500, 330, 'Новое поле')
    for i, n in enumerate((5, 6, 7, 8)):
        x = 180 + i * 114; p.rect(x, 190, 98, 118, p.t['btn'][0] if n == 5 else p.t['off'], 8); q = 70 / n
        for j in range(n + 1): p.path(f'M{x+14+j*q:.1f} 202V272M{x+14} {202+j*q:.1f}H{x+84}', sw=1.2, ink=p.t['lamp'])
        p.text(x + 49, 297, f'{n} × {n}', 15, anchor='middle')
    for i, (s, on) in enumerate((('Пустое', False), ('Случайное', True), ('Как было', False))): btn(p, 180 + i * 150, 326, 140, 36, s, 14, on)
    btn(p, 250, 398, 140, 40, 'Готово', 16); btn(p, 410, 398, 140, 40, 'Отмена', 16); p.save('07-new-table')

    m2 = Maze(5, 21, 4).search(); m2.at = (0, 4); m2.dir = 1; hold = next((x, y, 1) for y in range(5) for x in range(4) if (x, y, 1) in m2.w)
    p = Pen(th); bench(p); head(p, 'Головоломка 7: Старая память', 'поле 5 × 5'); board(p, m2, free=(hold,), ghost=(2, 3, 1))
    panel(p, m2, 1, (('Сыр за', 'N ходов'), ('Перестановок', '1 из 2')), ['Пуск', 'Вернуть стенки', ('Подсказка', 'Меню')])
    p.text(PX + 16, 392, 'Жёлтую стенку можно', 12.5, p.t['dim'], bold=False); p.text(PX + 16, 410, 'переставить. Мышь помнит', 12.5, p.t['dim'], bold=False); p.text(PX + 16, 428, 'прежний лабиринт.', 12.5, p.t['dim'], bold=False); p.save('08-puzzle')

    def puzzle(name, i, title, rows, notes, first=None, got=(), at=None, note=None, left=None, moved=0, open_=False):
        v = Level(i); p = Pen(th); bench(p); head(p, f'Головоломка {i}: {title}', f'поле {v.n} × {v.n}'); q = BS / v.n; c = lambda a: (BX + (a[0] + .5) * q, BY + (a[1] + .5) * q)
        if at: v.at = at
        board(p, v, free=v.free, who=False)
        for m in v.marks: crumbs(p, *c(m), q / 104 * 1.5, m in got)
        if left is not None: dome(p, *c(v.goal), q / 104 * 1.05, left)
        mouse(p, *c(v.at), q / 104 * .95)
        panel(p, v, v.solved, rows, ['Пуск', 'Вернуть стенки', ('Подсказка', 'Меню')])
        if note: p.text(PX + PW / 2, 392, note, 14, p.t['lamp'], 'middle')
        for k, s in enumerate(notes): p.text(PX + 16, 414 + k * 17, s, 12, p.t['dim'], bold=False)
        p.save(name)
    puzzle('13-puzzle-crumbs', 8, 'Две крошки', (('Крошки', '1 из 2'), ('Перестановок', '0 из 1'), ('Ходов', '4')), ('Соберите крошки', 'по дороге к сыру.'), got=(Level(8).marks[0],))
    puzzle('14-puzzle-dome', 9, 'Рано!', (('Колпак', '58 ходов'), ('Перестановок', '0 из 1'), ('Ходов', '0')), ('Колпак откроется через', '58 ходов: задержите', 'мышь.'), left='58')
    puzzle('15-puzzle-fail', 9, 'Рано!', (('Колпак', '58 ходов'), ('Перестановок', '0 из 1'), ('Ходов', '16')), ('Переставьте стенку и', 'пустите мышь снова.'), left='42', note='Сыр ещё закрыт', at=Level(9).goal)
    puzzle('16-puzzle-crumbs8', 21, 'Большой стол', (('Крошки', '0 из 3'), ('Перестановок', '0 из 1'), ('Ходов', '0')), ('Соберите крошки', 'по дороге к сыру.'))

    p = Pen(th); bench(p); head(p, 'Головоломки', 'решено 6 из 24')
    for i in range(24):
        x, y = 52 + i % 6 * 118, 66 + i // 6 * 116; p.rect(x, y, 104, 100, 'url(#panel)' if i < 7 else p.t['off'], p.t['r'], op=1 if i < 7 else .8)
        p.text(x + 52, y + 46, str(i + 1), 28, None if i < 7 else p.t['dim'], 'middle')
        if i < 6: cheese(p, x + 52, y + 74, .7)
        else: p.text(x + 52, y + 80, 'открыт' if i == 6 else 'закрыт', 12, p.t['dim'], 'middle', False)
    btn(p, 330, 542, 140, 40, 'Меню', 16); p.save('09-levels')

    p = Pen(th); bench(p); head(p, 'Головоломка 7: Старая память', 'поле 5 × 5'); m2.at = m2.goal; board(p, m2, who=False); panel(p, m2, 1, (), ['Пуск']); dialog(p, 170, 170, 460, 250, 'Сыр найден!')
    mouse(p, 340, 268, 1.7); cheese(p, 470, 266, 1.7); p.text(400, 338, 'Мышь дошла по старой памяти', 15, p.t['dim'], 'middle', False)
    btn(p, 200, 362, 190, 40, 'Ещё раз', 16); btn(p, 410, 362, 190, 40, 'Дальше', 16); p.save('10-win')

    def speaker(p, x, y, k=1):
        p.g(x, y, k); p.path('M-9 -4H-4L3 -10V10L-4 4H-9Z', p.t['text'], 1); p.path('M7 -5Q11 0 7 5M11 -9Q18 0 11 9', sw=2, ink=p.t['text']); p.end()
    p = Pen(th); bench(p); head(p, 'Тесей'); p.text(740, 24, 'Стол 5 × 5', 14, p.t['dim'], 'end', False); speaker(p, 770, 18)
    board(p, m); panel(p, m, 1, (), BTN); dialog(p, 200, 170, 400, 250, 'Звук'); speaker(p, 770, 18)
    for i, (s, v) in enumerate((('Музыка', 60), ('Звуки', 80))):
        y = 252 + i * 48; p.text(230, y + 5, s, 15); p.rect(330, y - 5, 200, 10, p.t['off'], 5); p.rect(330, y - 5, 2 * v, 10, 'url(#wall)', 5); p.circ(330 + 2 * v, y, 11, 'url(#wall)'); p.text(576, y + 5, f'{v}', 14, p.t['dim'], 'end', False)
    btn(p, 330, 356, 140, 40, 'Готово', 16); p.save('12-sound')

    big = Pen('lab'); big.rect(0, 0, 760, 230, '#30343c', sw=0)
    for i, s in enumerate(('lab', 'cartoon', 'blueprint')):
        p = Pen(s); c = p.t; p.rect(3, 3, 90, 90, c['cell'] if i else c['bg2'], 20, 4)
        if i == 1: p.path('M14 22H60V50', sw=9, ink='#dc2f3f')
        if i == 0: p.path('M14 22H60V50', sw=8, ink='#e0a63a')
        if i == 2: p.path('M14 22H60V50', sw=3)
        mouse(p, 42, 66, .82); cheese(p, 74, 30, .55)
        inner = p.svg(96, 96)
        for k in ('wall', 'panel', 'btn', 'body', 'cheese'): inner = inner.replace(f'id="{k}"', f'id="{k}{i}"').replace(f'#{k})', f'#{k}{i})')
        for x, z in ((40 + i * 240, 144), (196 + i * 240, 48)): big.raw(f'<svg x="{x}" y="36" width="{z}" height="{z}" viewBox="0 0 96 96">{inner}</svg>')
        big.text(40 + i * 240, 210, f'{i + 1}', 18, '#fff')
    big.save('11-icons', 760, 230)


if __name__ == '__main__': main()
