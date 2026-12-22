/* Тесей: стол. Экран 800x600 собирается в back только там, где что-то изменилось, и копируется в окно. Правила - mouse.c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "exec.h"
#include "gfx.h"
#include "wm.h"
#include "locale.h"
#include "dos.h"
#include "snd.h"
#include "mouse.h"
#include "state.h"
#include "music.h"
#include "art.h"

#define W 800
#define H 600
#define PX 574                                          /* панель справа */
#define RX (PX + 14)                                    /* реле на ней */
#define RY 76
#define DAT "/disk/System/Games/Theseus.dat"
#define TEXT 0xFFF3E3BDu
#define DIM  0xFFA08C6Au
#define LAMP 0xFFFFB52Eu

static mv_win_t *win;
static mv_surface_t *scr, *back, *bg, *sheet;
static mv_font_t *f13, *f14, *f16, *f20;
static int eng;                                         /* система не на русском */
#define T(ru, en) (eng ? (en) : (ru))

static th_t t;
static int q, rq, bx, by, kind;                         /* клетка поля, клетка реле, угол поля, номер размера */
static int run, last, quit;                             /* идёт; ходов в прошлом забеге */
static st_opt opt = { 0, 0, 80, 60 };                   /* то, что хранится: старт, скорость, громкость */
#define start opt.start
#define speed opt.speed
static int face = 2, face0;                             /* куда смотрит: 0..7 по 45 градусов, 0 - на север */
static int anim, bump, from, thud;                      /* идёт шаг из from; удар о стену ещё не прозвучал */
static uint32_t t0, now;                                /* мкс */
static uint8_t trail[TH_MAX * TH_MAX + 1];
static int ntrail;
static const char *note;
enum { H_NONE, H_MOUSE, H_CHEESE };
static int held, mx, my, px, py;                        /* что тянут; указатель; где нарисована мышь */
static int ghost = -1;                                  /* клетка * 4 + сторона под указателем */
static int down = -1;                                   /* нажатая кнопка */
enum { W_NONE, W_FIELD, W_SOUND };
static int dlg, dsize, dfill, slide;                    /* окно; выбор в «Новом поле»; какой ползунок тянут: 1 музыка, 2 звуки */
static uint32_t frames, worst, late;                    /* для --log */

/* ---------- звук: два потока, реле и всё остальное ---------- */
static int16_t *wave;
static mv_stream_t *voice[2];                           /* нет голоса - играем молча */
static void sound_open(void)
{
	static const uint32_t LEN[2] = { 1600, 13000 };
	for (int i = 0; i < 2; i++) { struct mv_stream_new n = { sizeof n, SND_RATE, 1, MV_SND_S16, LEN[i], 0 }; voice[i] = mv_snd_open(&n); }
}
static void sound(int k, int vol)                       /* vol: 0..256 */
{
	mv_stream_t *v = voice[k != S_RELAY];
	if (!v || !opt.loud) return;
	mv_snd_drop(v);
	vol = vol * opt.loud / 100;
	mv_snd_volume(v, (uint32_t)vol, (uint32_t)vol);
	mv_snd_write(v, wave + snds[k].at, (uint32_t)snds[k].n, 0);
}

/* ---------- стол и настройки ---------- */
#define CFG "/disk/System/Settings/theseus.cfg"
static int cfg_read(void)
{
	char s[ST_MAX];
	int f = open(CFG, O_RDONLY), n = f < 0 ? 0 : (int)read(f, s, sizeof s - 1);
	if (f >= 0) close(f);
	if (n <= 0) return 0;
	s[n] = 0;
	return st_load(&t, &opt, s);
}
static void cfg_write(void)
{
	char s[ST_MAX];
	int n = st_save(&t, &opt, s), f = open(CFG, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (f < 0) return;                              /* диск только для чтения: играть это не мешает */
	(void)!write(f, s, (size_t)n);
	close(f);
}

/* ---------- рисунки: Theseus.dat (tools/mkart.py), полоса за полосой в видеопамять ---------- */
static int get(int f, void *p, int32_t n)
{
	for (char *o = p; n > 0;) { int32_t k = read(f, o, (size_t)n); if (k <= 0) return 0; o += k; n -= k; }
	return 1;
}
static int load(int f, mv_surface_t *s, int w, int h, uint32_t fmt, uint16_t *zip, uint16_t *raw)
{
	for (int y = 0; y < h; y += BAND) {
		uint16_t n;
		int rows = h - y < BAND ? h - y : BAND;
		if (!get(f, &n, 2) || n > PACK_MAX || !get(f, zip, n * 2L)) return 0;
		uint16_t *o = raw, *e = raw + (int32_t)w * rows;
		for (const uint16_t *p = zip; o < e;) {
			uint16_t c = *p++;
			if (c & 0x8000) { const uint16_t *q2 = o - *p++; c &= 0x7fff; do *o++ = *q2++; while (--c); }
			else do *o++ = *p++; while (--c);
		}
		mv_put(s, 0, y, raw, (uint32_t)w, (uint32_t)rows, (uint32_t)w * 2, fmt);
	}
	return 1;
}
static int load_all(void)
{
	uint32_t id;
	uint16_t *zip = malloc(PACK_MAX * 2), *raw = malloc((size_t)SHEET_W * BAND * 2);
	wave = malloc(SND_ALL * 2L);
	int f = open(DAT, O_RDONLY), ok = f >= 0 && zip && raw && wave && bg && sheet && back && get(f, &id, 4) && id == ART_ID && get(f, wave, SND_ALL * 2L) &&
	        load(f, bg, W, H, MV_FMT_RGB565, zip, raw) && load(f, sheet, SHEET_W, SHEET_H, MV_FMT_ARGB4444, zip, raw);
	if (f >= 0) close(f);
	free(zip); free(raw);
	return ok;
}

/* ---------- кнопки ---------- */
enum { B_RUN, B_STEP, B_FAST, B_START, B_FORGET, B_FIELD, B_EXIT, B_SOUND, B_TABLE,
       D_SIZE = B_TABLE, D_FILL = D_SIZE + 4, D_OK = D_FILL + 3, D_NO, D_DONE, B_N };
static const struct { int16_t x, y, a; } BTN[B_N] = {
	{ 586, 390, A_BWIDE }, { 586, 428, A_BHALF }, { 683, 428, A_BHALF }, { 586, 466, A_BWIDE }, { 586, 504, A_BWIDE },
	{ 586, 542, A_BHALF }, { 683, 542, A_BHALF }, { 750, 2, A_SPEAKER },
	{ 180, 190, A_CARD0 }, { 294, 190, A_CARD1 }, { 408, 190, A_CARD2 }, { 522, 190, A_CARD3 },
	{ 180, 326, A_BOPT }, { 330, 326, A_BOPT }, { 480, 326, A_BOPT }, { 250, 398, A_BBIG }, { 410, 398, A_BBIG }, { 330, 356, A_BBIG },
};
static const char *label(int b)
{
	switch (b) {
	case B_RUN: return run ? T("Стоп", "Stop") : T("Пуск", "Start");
	case B_STEP: return T("Шаг", "Step");
	case B_FAST: return speed == 0 ? T("Скорость 1", "Speed 1") : speed == 1 ? T("Скорость 2", "Speed 2") : T("Скорость 3", "Speed 3");
	case B_START: return T("Мышь на старт", "Mouse to start");
	case B_FORGET: return T("Забыть всё", "Forget all");
	case B_FIELD: return T("Поле", "Field");
	case B_EXIT: return T("Выход", "Exit");
	case D_SIZE: return "5 × 5";
	case D_SIZE + 1: return "6 × 6";
	case D_SIZE + 2: return "7 × 7";
	case D_SIZE + 3: return "8 × 8";
	case D_FILL: return T("Пустое", "Empty");
	case D_FILL + 1: return T("Случайное", "Random");
	case D_FILL + 2: return T("Как было", "As it was");
	case B_SOUND: return "";
	case D_OK: case D_DONE: return T("Готово", "OK");
	default: return T("Отмена", "Cancel");
	}
}
static mv_rect_t brect(int b) { mv_rect_t r = { BTN[b].x, BTN[b].y, art[BTN[b].a].w, art[BTN[b].a].h }; return r; }
static int inside(const mv_rect_t *r, int x, int y) { return x >= r->x && y >= r->y && x < r->x + r->w && y < r->y + r->h; }
static int button_at(int x, int y)
{
	static const uint8_t FROM[4] = { 0, B_TABLE, D_DONE, B_N };             /* кнопки стола и окон */
	for (int b = FROM[dlg]; b < (dlg ? FROM[dlg + 1] : B_TABLE); b++) { mv_rect_t r = brect(b); if (inside(&r, x, y)) return b; }
	return -1;
}

/* ---------- кадр ---------- */
static mv_rect_t box;                                   /* что перерисовывается */
static int meets(int x, int y, int w, int h) { return x < box.x + box.w && box.x < x + w && y < box.y + box.h && box.y < y + h; }
static void pic(int a, int x, int y)
{
	const struct art *p = &art[a];
	mv_rect_t r = { p->x, p->y, p->w, p->h };
	if (meets(x + p->ox, y + p->oy, p->w, p->h)) mv_blend(back, x + p->ox, y + p->oy, sheet, &r);
}
static void say(mv_font_t *f, int x, int y, const char *s, mv_color_t c, int how)      /* how: 0 слева, 1 по середине, 2 справа */
{
	int w = (int)mv_text_width(f, s, -1);
	x -= how * w / 2;
	if (meets(x, y - 22, w, 30)) mv_text(back, f, x, y, s, -1, c);
}
static void button(int b)
{
	mv_rect_t r = brect(b);
	if (!meets(r.x, r.y, r.w, r.h)) return;
	int a = BTN[b].a, card = b >= D_SIZE && b < D_SIZE + 4;
	if (card) a += dsize == b - D_SIZE;
	else if (b >= D_FILL && b < D_FILL + 3) a += dfill == b - D_FILL ? 0 : 2;
	else if (b == down) a++;
	pic(a, r.x, r.y);
	say(r.w < 100 && !card ? f13 : f14, r.x + r.w / 2, card ? r.y + 107 : r.y + r.h / 2 + 5, label(b), TEXT, 1);
}
static int16_t cxs[TH_MAX * TH_MAX], cys[TH_MAX * TH_MAX];              /* середины клеток: делить на каждый кадр дорого */
static int cx(int c) { return cxs[c]; }
static int cy(int c) { return cys[c]; }
static void slot(int a, int c, int d)                   /* a: A_WALLH0 или A_GHOSTH0 */
{
	int x = cx(c) - q / 2, y = cy(c) - q / 2;
	a += kind * A_KIND;
	if (d == TH_N || d == TH_S) pic(a, x, y + (d == TH_S ? q : 0));
	else pic(a + 1, x + (d == TH_E ? q : 0), y);
}
static void line(int i, const char *name, int v, int of)
{
	char s[24];
	snprintf(s, sizeof s, of ? T("%d из %d", "%d of %d") : "%d", v, of);
	say(f13, PX + 16, 319 + i * 20, name, DIM, 0);
	say(f14, PX + 196, 319 + i * 20, s, TEXT, 2);
}
static void table(void)
{
	int n = t.n, m = n * n, k = kind * A_KIND, know = 0;
	for (int c = 0; c < m; c++) {
		int x = cx(c), y = cy(c);
		know += t.known[c];
		if (!meets(x - q / 2, y - q / 2, q, q)) continue;
		pic(A_CELL0 + k, x - q / 2, y - q / 2);
		if (t.known[c]) pic(A_ARROW00 + k + t.mem[c], x, y);
	}
	for (int i = 1; i < ntrail; i++) {
		int x = cx(trail[i - 1]), y = cy(trail[i - 1]), dx = cx(trail[i]) - x, dy = cy(trail[i]) - y;
		if (meets((dx < 0 ? x + dx : x) - 4, (dy < 0 ? y + dy : y) - 4, abs(dx) + 8, abs(dy) + 8))
			for (int j = 0; j < 4; j++) pic(A_DOT, x + dx * j / 4, y + dy * j / 4);
	}
	for (int c = 0; c < m; c++) {
		if (!meets(cx(c) - q / 2 - 8, cy(c) - q / 2 - 8, q + 16, q + 16)) continue;
		for (int d = 0; d < 4; d++)
			if (t.wall[c] >> d & 1 && (d == TH_E || d == TH_S || (d == TH_N ? c < n : c % n == 0))) slot(A_WALLH0, c, d);
	}
	if (ghost >= 0) slot(A_GHOSTH0, ghost / 4, ghost & 3);
	pic(A_CHEESE0 + k, held == H_CHEESE ? mx : cx(t.cheese), held == H_CHEESE ? my : cy(t.cheese));
	pic(A_MOUSE00 + k + face, px, py);
	if (!meets(PX, 46, 212, 544)) return;
	say(f13, PX + 106, 68, T("Память: реле", "Memory: relays"), DIM, 1);
	for (int c = 0; c < m; c++) {
		int x = RX + c % n * rq, y = RY + c / n * rq, here = c == (anim ? from : t.at), r = kind * A_RKIND;
		pic((here ? A_RELAYON0 : A_RELAYOFF0) + r, x, y);
		if (t.known[c] || (here && anim)) pic((here ? A_INK00 : A_LIT00) + r + t.mem[c] * 2, x, y);
	}
	pic(t.mode == TH_SEARCH ? A_LAMPON : A_LAMPOFF, PX + 26, 286);
	pic(t.mode == TH_RECALL ? A_LAMPON : A_LAMPOFF, PX + 116, 286);
	say(f13, PX + 42, 291, T("ищет", "searches"), t.mode == TH_SEARCH ? TEXT : DIM, 0);
	say(f13, PX + 132, 291, T("помнит", "recalls"), t.mode == TH_RECALL ? TEXT : DIM, 0);
	line(0, T("Ходов", "Moves"), (int)t.moves, 0);
	line(1, T("Знает клеток", "Cells known"), know, m);
	if (last) line(2, T("Прошлый забег", "Last run"), last, 0);
	if (note) say(f14, PX + 106, 382, note, LAMP, 1);
	for (int b = 0; b < B_SOUND; b++) button(b);
}
static void paint(int x, int y, int w, int h)
{
	if (x < 0) w += x, x = 0;
	if (y < 0) h += y, y = 0;
	if (x + w > W) w = W - x;
	if (y + h > H) h = H - y;
	if (w <= 0 || h <= 0) return;
	mv_rect_t r = { x, y, w, h };
	box = r;
	mv_clip(back, &r);
	mv_copy(back, x, y, bg, &r);
	if (meets(0, 0, W, 38)) {
		char s[32];
		snprintf(s, sizeof s, T("Стол %d × %d", "Table %d × %d"), t.n, t.n);
		say(f16, 16, 24, T("Тесей", "Theseus"), TEXT, 0);
		say(f14, 740, 24, s, DIM, 2);
		button(B_SOUND);
	}
	table();
	if (dlg) mv_fill(back, &r, 0x73000000u);
	if (dlg == W_SOUND) {
		pic(A_SOUNDDLG, 200, 170);
		say(f20, 400, 206, T("Звук", "Sound"), TEXT, 1);
		for (int i = 0; i < 2; i++) {
			int sy = 252 + i * 48, v = i ? opt.loud : opt.tune;
			char s[8];
			snprintf(s, sizeof s, "%d", v);
			say(f14, 230, sy + 5, i ? T("Звуки", "Sounds") : T("Музыка", "Music"), TEXT, 0);
			say(f14, 582, sy + 5, s, DIM, 2);
			pic(A_TRACK, 329, sy - 6);
			mv_rect_t l = { art[A_LEVEL].x, art[A_LEVEL].y, 2 * v + 1, 12 };
			if (v && meets(329, sy - 6, l.w, 12)) mv_blend(back, 329, sy - 6, sheet, &l);
			pic(A_KNOB, 330 + 2 * v, sy);
		}
		button(D_DONE);
	}
	if (dlg == W_FIELD) {
		pic(A_DIALOG, 150, 130);
		say(f20, 400, 168, T("Новое поле", "New field"), TEXT, 1);
		for (int b = B_TABLE; b < D_DONE; b++) button(b);
	}
	mv_clip(back, 0);
	mv_copy(scr, x, y, back, &r);
	mv_win_update(win, &r);
}
static void paint_all(void) { paint(0, 0, W, H); }
static void paint_button(int b) { if (b >= 0) { mv_rect_t r = brect(b); paint(r.x, r.y, r.w, r.h); } }
static void paint_slot(int s)
{
	if (s < 0) return;
	int c = s / 4, d = s & 3, x = cx(c) - q / 2, y = cy(c) - q / 2;
	if (d == TH_N || d == TH_S) paint(x, y + (d == TH_S ? q : 0) - 8, q, 16);
	else paint(x + (d == TH_E ? q : 0) - 8, y, 16, q);
}
static void paint_state(void) { paint(PX, 270, 212, 118); }
static void paint_relays(void) { paint(RX, RY, 184, 184); }

/* ---------- мышь ---------- */
static const uint32_t STEP_US[3] = { 440000, 200000, 80000 };
static void pose(void)                                  /* px, py, face по времени; конец шага - anim = 0 */
{
	int c = anim ? from : t.at, x = cx(c), y = cy(c);
	if (held == H_MOUSE) { px = mx; py = my; return; }
	if (anim) {
		static const int8_t DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };
		uint32_t all = STEP_US[speed], turn = all * 3 / 10, p = now - t0;
		int to = t.dir * 2, by8 = (to - face0) & 7, side = by8 > 4 ? -1 : 1;
		if (by8 > 4) by8 = 8 - by8;
		if (!by8) turn = 0;
		if (p >= all) {
			anim = 0;
			face = to;
			x = cx(t.at); y = cy(t.at);
		} else if (p < turn) face = (face0 + side * (int)((uint32_t)by8 * p / turn)) & 7;
		else {
			int s = (int)((uint32_t)q * ((p - turn) >> 8) / ((all - turn) >> 8));
			if (bump) {                                     /* до стены и назад */
				if (thud && s >= q / 2) { thud = 0; sound(S_BUMP, 200); }
				s = (s < q / 2 ? s : q - s) / 3;
			}
			face = to;
			x += DX[t.dir] * s; y += DY[t.dir] * s;
		}
	}
	px = x; py = y;
}
static void paint_mouse(int ox, int oy)                 /* где была и где стала */
{
	int m = -art[A_MOUSE00 + kind * A_KIND].ox, x = ox < px ? ox : px, y = oy < py ? oy : py;
	paint(x - m, y - m, abs(ox - px) + 2 * m, abs(oy - py) + 2 * m);
}
static void step(void)
{
	from = t.at;
	face0 = face;
	if (!ntrail) trail[ntrail++] = t.at;
	int r = th_step(&t);
	if (r == TH_CHEESE && from == t.at) { run = 0; return; }
	bump = thud = r == TH_BUMP;
	anim = 1;
	sound(S_RELAY, 150);
	if (!bump) sound(S_MOTOR, 60);
	t0 = now;
	if (!bump && t.mode == TH_RECALL && ntrail <= TH_MAX * TH_MAX) trail[ntrail++] = t.at;
	if (t.mode == TH_SEARCH) ntrail = 0;                    /* пунктир - только путь по памяти */
}
static void landed(void)                                /* шаг кончился */
{
	int was = run;
	if (t.at == t.cheese) {
		run = 0;
		last = (int)t.moves;
		note = T("Сыр найден!", "Cheese found!");
		sound(S_CHEESE, 200);
	}
	paint(cx(from) - q / 2 - 8, cy(from) - q / 2 - 8, q + 16, q + 16);
	if (t.mode == TH_RECALL) paint(cx(t.at) - q / 2 - 8, cy(t.at) - q / 2 - 8, q + 16, q + 16);
	paint_relays();
	paint_state();
	if (was != run) paint_button(B_RUN);
}
static void place(int c)
{
	run = anim = 0;
	th_place(&t, c);
	face = 2;
	ntrail = 0;
	note = 0;
	pose();
}
static int ready(void)                                  /* можно идти? с сыра - снова со старта */
{
	if (t.at == t.cheese) place(start);
	note = 0;
	if (t.at == t.cheese || th_dist(&t, t.at, t.cheese) < 0) { note = T("К сыру нет пути", "No way to the cheese"); return 0; }
	return 1;
}
static void measure(void)
{
	kind = t.n - TH_MIN;
	q = 520 / t.n; rq = 184 / t.n;
	bx = 286 - q * t.n / 2; by = 318 - q * t.n / 2;
	for (int c = 0; c < t.n * t.n; c++) cxs[c] = (int16_t)(bx + c % t.n * q + q / 2), cys[c] = (int16_t)(by + c / t.n * q + q / 2);
}
static void field(int n, int fill)
{
	if (fill == 2) th_resize(&t, n);
	else th_init(&t, n);
	if (fill == 1) th_maze(&t, (uint32_t)mv_time_us());
	t.cheese = (uint8_t)(n - 1);                            /* мышь внизу слева, сыр вверху справа */
	start = n * (n - 1);
	last = 0;
	measure();
	place(start);
}

/* ---------- ввод ---------- */
static void act(int b)
{
	switch (b) {
	case B_RUN:
		if (run) run = 0;
		else run = anim || ready();
		paint_all();
		break;
	case B_STEP:
		run = 0;
		if (!anim && ready()) step();
		paint_all();
		break;
	case B_FAST: speed = (speed + 1) % 3; paint_button(b); break;
	case B_START: place(start); paint_all(); break;
	case B_FORGET: th_forget(&t); last = 0; place(start); paint_all(); break;
	case B_FIELD: run = 0; dlg = W_FIELD; dsize = kind; dfill = 1; ghost = -1; paint_all(); break;
	case B_EXIT: quit = 1; break;
	case D_OK: dlg = 0; field(TH_MIN + dsize, dfill); paint_all(); cfg_write(); break;
	case B_SOUND: run = 0; dlg = W_SOUND; ghost = -1; paint_all(); break;
	case D_DONE: dlg = 0; paint_all(); cfg_write(); break;
	case D_NO: dlg = 0; paint_all(); break;
	default:
		if (b < D_FILL) dsize = b - D_SIZE;
		else dfill = b - D_FILL;
		paint(150, 130, 500, 330);
	}
}
static int cell_at(int x, int y) { return x < bx || y < by || x >= bx + q * t.n || y >= by + q * t.n ? -1 : (y - by) / q * t.n + (x - bx) / q; }
static int slot_at(int x, int y)                        /* место стенки у указателя; край поля не трогаем */
{
	int c = cell_at(x, y);
	if (c < 0 || dlg || held) return -1;
	int u = (x - bx) % q, v = (y - by) % q, far[4] = { v, q - u, q - v, u }, d = 0;
	for (int i = 1; i < 4; i++) if (far[i] < far[d]) d = i;
	if (far[d] > q / 6) return -1;
	if (d == TH_N ? c < t.n : d == TH_S ? c >= t.n * (t.n - 1) : d == TH_W ? c % t.n == 0 : c % t.n == t.n - 1) return -1;
	if (d == TH_N) return (c - t.n) * 4 + TH_S;
	if (d == TH_W) return (c - 1) * 4 + TH_E;
	return c * 4 + d;
}
static void slider(int x)
{
	int v = (x - 330) / 2, *to = slide == 1 ? &opt.tune : &opt.loud;
	v = v < 0 ? 0 : v > 100 ? 100 : v;
	if (*to == v) return;
	*to = v;
	if (slide == 1) mus_volume(v);
	paint(316, 238 + (slide - 1) * 48, 272, 28);
}
static int close_to(int x, int y, int ax, int ay) { return abs(x - ax) < q * 3 / 8 && abs(y - ay) < q * 3 / 8; }
static void press(int x, int y)
{
	int s;
	if ((down = button_at(x, y)) >= 0) { paint_button(down); return; }
	if (dlg == W_SOUND && x >= 316 && x <= 544) for (int i = 0; i < 2; i++) if (abs(y - 252 - i * 48) <= 14) { slide = i + 1; slider(x); }
	if (dlg) return;
	if ((s = slot_at(x, y)) >= 0) {
		int c = s / 4, d = s & 3;
		th_wall(&t, c, d, !(t.wall[c] >> d & 1));
		sound(S_WALL, 200);
		note = 0;
		if (run && th_dist(&t, t.at, t.cheese) < 0) { run = 0; note = T("К сыру нет пути", "No way to the cheese"); paint_button(B_RUN); }
		paint_slot(s);
		paint_state();
		return;
	}
	if (close_to(x, y, px, py)) { place(t.at); held = H_MOUSE; }
	else if (close_to(x, y, cx(t.cheese), cy(t.cheese))) { run = anim = 0; pose(); held = H_CHEESE; }
	else return;
	s = ghost; ghost = -1; paint_slot(s);
	pose();
	paint_all();
}
static void release(int x, int y)
{
	int b = down, c = cell_at(x, y);
	down = -1;
	if (slide) { if (slide == 2) sound(S_WALL, 200); slide = 0; return; }
	if (b >= 0) { paint_button(b); if (button_at(x, y) == b) act(b); return; }
	if (!held) return;
	if (held == H_MOUSE) { if (c >= 0 && c != t.cheese) start = c; held = H_NONE; place(c >= 0 && c != t.cheese ? c : t.at); }
	else { held = H_NONE; if (c >= 0 && c != t.at) t.cheese = (uint8_t)c; note = 0; pose(); }
	paint_all();
}
static void moved(int x, int y)
{
	int ox = mx, oy = my, s;
	mx = x; my = y;
	if (slide) { slider(x); return; }
	if (held == H_MOUSE) { ox = px; oy = py; pose(); paint_mouse(ox, oy); return; }
	if (held == H_CHEESE) {
		int l = ox < x ? ox : x, u = oy < y ? oy : y;
		paint(l - q / 2, u - q / 2, abs(ox - x) + q, abs(oy - y) + q);
		return;
	}
	if ((s = slot_at(x, y)) == ghost) return;
	ox = ghost; ghost = s;
	paint_slot(ox);
	paint_slot(s);
}
static void key(uint32_t k)
{
	if (held || slide) return;
	if (dlg == W_SOUND) { if (k == 0x28 || k == 0x29) act(D_DONE); return; }
	if (dlg) { if (k == 0x28) act(D_OK); else if (k == 0x29) act(D_NO); return; }
	if (k == 0x2C) act(B_RUN);                              /* пробел */
	else if (k == 0x4F) act(B_STEP);                        /* вправо */
	else if (k == 0x4A) act(B_START);                       /* Home */
	else if (k == 0x29) act(B_EXIT);
}

int main(int argc, char **argv)
{
	int log_on = argc > 1 && !strcmp(argv[1], "--log");
	eng = strcmp(mv_lang(), "ru") != 0;
	struct mv_win_new n = { .size = sizeof n, .title = T("Тесей", "Theseus"), .x = 0, .y = 0, .w = W, .h = H,
	                        .flags = MV_WIN_FULLSCREEN, .format = MV_FMT_RGB565, .alpha = 255 };
	now = (uint32_t)mv_time_us();
	if (!(win = mv_win_open(&n))) return 1;
	scr = mv_win_surface(win);
	mv_fill(scr, 0, 0xFF4B2F1Cu);
	f13 = mv_font_open(0, 13, 0); f14 = mv_font_open(0, 14, MV_FONT_BOLD); f16 = mv_font_open(0, 16, MV_FONT_BOLD); f20 = mv_font_open(0, 20, MV_FONT_BOLD);
	mv_text(scr, f20, 400 - mv_text_width(f20, n.title, -1) / 2, 300, n.title, -1, TEXT);
	mv_win_update(win, 0);
	bg = mv_surface_new(W, H, MV_FMT_RGB565, 0);
	sheet = mv_surface_new(SHEET_W, SHEET_H, MV_FMT_ARGB4444, 0);
	back = mv_surface_new(W, H, MV_FMT_RGB565, 0);
	if (!load_all()) {
		mv_win_close(win);
		puts(T("Тесей: нет памяти или рисунков этой версии: " DAT, "Theseus: no memory, or no pictures of this version: " DAT));
		return 1;
	}
	if (log_on) printf("load %lu ms\n", (unsigned long)(((uint32_t)mv_time_us() - now) / 1000));
	sound_open();
	if (cfg_read()) { measure(); place(start); }
	else { field(TH_MIN, 1); if (log_on) field(TH_MIN, 0), th_maze(&t, 4); }        /* тесту - всегда одно и то же поле */
	mus_open(opt.tune);
	mus_play(MUS_TABLE);
	paint_all();

	static struct mv_event e;
	e.size = sizeof e;
	while (!quit) {
		int got = mv_event(&e, anim || run ? 4000 : MV_FOREVER), move = 0;
		if (got < 0) break;
		while (got == 1 && !quit) {
			if (e.type == MV_EV_MOUSE_MOVE) move = 1;
			else if (move) moved(e.type == MV_EV_BUTTON_DOWN || e.type == MV_EV_BUTTON_UP ? e.x : mx, e.type == MV_EV_BUTTON_DOWN || e.type == MV_EV_BUTTON_UP ? e.y : my), move = 0;
			if (e.type == MV_EV_CLOSE) quit = 1;
			else if (e.type == MV_EV_RESIZE) { scr = mv_win_surface(win); paint_all(); }
			else if (e.type == MV_EV_FOCUS_OUT) { mus_hold(1); if (run) act(B_RUN); }
			else if (e.type == MV_EV_FOCUS_IN) { mus_hold(0); mv_win_fullscreen(win, 1); scr = mv_win_surface(win); }
			else if (e.type == MV_EV_BUTTON_DOWN && e.button == 1) press(e.x, e.y);
			else if (e.type == MV_EV_BUTTON_UP && e.button == 1) release(e.x, e.y);
			else if (e.type == MV_EV_KEY_DOWN) key(e.key);
			if (!mv_event_peek(&e)) break;
			got = mv_event(&e, 0);
		}
		if (move) moved(e.x, e.y);
		now = (uint32_t)mv_time_us();
		if (run && !anim) { step(); if (anim) paint_relays(); }
		if (!anim) continue;
		int ox = px, oy = py, of = face;
		pose();
		if (ox != px || oy != py || of != face) {
			paint_mouse(ox, oy);
			mv_sync();
			uint32_t us = (uint32_t)mv_time_us() - now;
			frames++;
			if (us > worst) worst = us;
			if (us > 16000) late++;
		}
		if (!anim) landed();
	}
	cfg_write();
	mus_close();
	if (log_on) printf("music late %lu us\n", (unsigned long)mus_late);
	if (log_on) printf("frames %lu worst %lu us late %lu last %d\n", (unsigned long)frames, (unsigned long)worst, (unsigned long)late, last);
	mv_win_close(win);
	return 0;
}
