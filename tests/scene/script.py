#!/usr/bin/env python3
"""Сценарий мыши для эмулятора: печатает события, в stderr - последний кадр. Аргумент: typekeys.py."""
import subprocess, sys
pos, out = [0, 0], []
def go(f, x, y, b=0): out.append(f'{f} mouse {x - pos[0]} {y - pos[1]} {b}'); pos[:] = [x, y]
def shot(f, n): out.append(f'{f} shot {n}.png')
def click(f, x, y): go(f, x, y); go(f + 3, x, y, 1); go(f + 7, x, y)
def drag(f, a, b): go(f, *a); go(f + 3, *a, 1); go(f + 9, (a[0] + b[0]) // 2, (a[1] + b[1]) // 2, 1); go(f + 15, *b, 1); go(f + 20, *b)
def key(f, k): out.extend((f'{f} key down {k}', f'{f + 3} key up {k}'))
def start(f):
    r = subprocess.run([sys.executable, sys.argv[1], str(f), '/disk/Programs/Games/Theseus.mvx --log'], capture_output=True, text=True, check=True)
    out.extend(r.stdout.splitlines())
start(600)
RUN, STEP, FAST, START, FORGET, FIELD, MENU = (680, 406), (630, 444), (728, 444), (680, 482), (680, 520), (630, 558), (728, 558)
AWAY = (400, 18)
DESK, QUIT = (199, 248), (199, 416)
T = 1500
out.append(f'{T - 60} mouse -2000 -2000 0'); go(T - 50, *AWAY); shot(T, '00-title'); click(T + 5, *DESK); go(T + 14, *AWAY); shot(T + 30, '01-new'); T += 35
click(T, *STEP); go(T + 9, *AWAY)
for k in range(4): shot(T + 10 + k * 6, f'02-step{k}')
T += 60; click(T, *FAST); click(T + 12, *FAST); click(T + 24, *RUN); go(T + 34, *AWAY); shot(T + 150, '03-search'); T += 1500
shot(T, '04-found'); click(T, *RUN); go(T + 9, *AWAY); shot(T + 32, '05-recall'); T += 200; shot(T, '06-second')
go(T + 5, 234, 214); shot(T + 15, '07-hover'); click(T + 20, 234, 214); go(T + 30, *AWAY); shot(T + 40, '08-wall'); click(T + 45, 234, 214); T += 60    # стенка туда и обратно
click(T, *START); T += 15
drag(T, (78, 526), (286, 318)); drag(T + 30, (494, 110), (78, 110)); go(T + 55, *AWAY); shot(T + 65, '09-dragged'); T += 70
click(T, *RUN); go(T + 9, *AWAY); T += 1200; shot(T, '10-dragged-found')
click(T + 5, *FIELD); go(T + 14, *AWAY); shot(T + 25, '11-dialog'); click(T + 30, 571, 250); click(T + 42, 250, 344); click(T + 54, 320, 418); go(T + 64, *AWAY); shot(T + 80, '12-empty8'); T += 90
click(T, *RUN); go(T + 9, *AWAY); shot(T + 200, '13-run8'); key(T + 210, 44); shot(T + 230, '14-stop1'); shot(T + 260, '14-stop2'); T += 270
click(T, 770, 18); go(T + 9, *AWAY); shot(T + 20, '19-sound'); drag(T + 25, (450, 252), (410, 252)); drag(T + 50, (490, 300), (430, 300)); go(T + 75, *AWAY); shot(T + 85, '20-quieter'); click(T + 90, 400, 376); T += 110
click(T, *START); go(T + 9, *AWAY); shot(T + 25, '15-left'); click(T + 30, *MENU); click(T + 50, *QUIT); shot(T + 150, '16-exit'); T += 160
start(T); T += 500; T += 90; click(T, *DESK); go(T + 9, *AWAY); T += 25; shot(T, '17-again')                       # второй запуск: тот же стол с той же памятью
click(T + 5, *FORGET); go(T + 14, *AWAY); shot(T + 30, '18-forgot'); click(T + 35, *MENU); click(T + 55, *QUIT); T += 160
print('\n'.join(out)); print(T, file=sys.stderr)
