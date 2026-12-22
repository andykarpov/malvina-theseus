#!/usr/bin/env python3
"""Все головоломки мышью: по подсказке из levels/NN.txt. Печатает события, в stderr - последний кадр. Аргумент: typekeys.py."""
import subprocess, sys
pos, out = [0, 0], []
def go(f, x, y, b=0): out.append(f'{f} mouse {x - pos[0]} {y - pos[1]} {b}'); pos[:] = [x, y]
def shot(f, n): out.append(f'{f} shot {n}.png')
def click(f, x, y): go(f, x, y); go(f + 3, x, y, 1); go(f + 7, x, y)
def drag(f, a, b): go(f, *a); go(f + 3, *a, 1); go(f + 9, (a[0] + b[0]) // 2, (a[1] + b[1]) // 2, 1); go(f + 15, *b, 1); go(f + 20, *b)
def steps(d, moves):
    """попыток мыши до сыра: правила src/mouse.c"""
    n = int(d['size']); w = [int(c, 16) for c in d['walls']]; DX = (-n, 1, n, -1)
    for a, b in moves:
        for s, on in ((a, 0), (b, 1)):
            c, k = s >> 2, s & 3
            for cell, bit in ((c, k), (c + DX[k], k ^ 2)): w[cell] = w[cell] | 1 << bit if on else w[cell] & ~(1 << bit)
    mem = ['nesw'.find(c) for c in d['memory']]; known = [m >= 0 for m in mem]; mem = [max(m, 0) for m in mem]
    at, goal, recall, row, k = int(d['start']), int(d['cheese']), d['solved'] == '1', 0, 0
    while at != goal:
        k += 1
        if recall and row >= n * n: recall = False
        if recall and known[at]: row += 1
        else: mem[at] = (mem[at] + 1) % 4; row = 0
        if w[at] >> mem[at] & 1: recall = recall and not known[at]; continue
        known[at] = True; at += DX[mem[at]]
    return k
out += subprocess.run([sys.executable, sys.argv[1], '600', '/disk/Programs/Games/Theseus.mvx --log'], capture_output=True, text=True, check=True).stdout.splitlines()
AWAY, RUN, FAST, BACK, HINT, NEXT = (400, 18), (630, 482), (728, 482), (680, 520), (630, 558), (505, 382)
T = 1500
out.append(f'{T - 60} mouse -2000 -2000 0'); click(T, 199, 304); go(T + 9, *AWAY); shot(T + 25, 'p-levels'); click(T + 30, 104, 116); T += 50
for i in range(1, 25):
    with open(f'levels/{i:02d}.txt') as f: d = dict(l.rstrip().split(' = ') for l in f)
    n = int(d['size']); q = 520 // n; bx, by = 286 - q * n // 2, 318 - q * n // 2
    def at(s): c, k = s >> 2, s & 3; return (bx + c % n * q + (q if k == 1 else q // 2), by + c // n * q + (q if k == 2 else q // 2))
    h = [int(x) for x in d['hint'].split()]; moves = list(zip(h[::2], h[1::2]))
    go(T, *AWAY); shot(T + 10, f'p{i:02d}-new'); T += 12
    if i == 1:
        click(T, *FAST); click(T + 12, *FAST); click(T + 24, *RUN); go(T + 33, *AWAY); T += 40 + 10 * steps(d, []); shot(T, 'p-fail')
        click(T + 5, *HINT); go(T + 14, *AWAY); shot(T + 24, 'p-hint1'); click(T + 30, *HINT); go(T + 39, *AWAY); shot(T + 50, 'p-hint2'); T += 55
    if i == 10:                                             # стенки туда, назад кнопкой, и снова
        drag(T, at(moves[0][0]), at(moves[0][1])); click(T + 25, *BACK); go(T + 34, *AWAY); shot(T + 45, 'p-back'); T += 50
    for a, b in moves: drag(T, at(a), at(b)); T += 26
    go(T, *AWAY); shot(T + 10, f'p{i:02d}-set'); click(T + 12, *RUN); go(T + 21, *AWAY); T += 60 + 10 * steps(d, moves); shot(T, f'p{i:02d}-won'); click(T + 5, *NEXT); T += 25
go(T, *AWAY); shot(T + 15, 'p-all'); T += 20
click(T, 400, 562); click(T + 20, 199, 416); shot(T + 120, 'p-exit'); T += 130
print('\n'.join(out)); print(T, file=sys.stderr)
