/* Правила мыши: см. mouse.h */
#include "mouse.h"

static int next(const th_t *t, int c, int d)            /* соседняя клетка, -1 - край */
{
	int n = t->n, x = c % n, y = c / n;
	if (d == TH_N) return y ? c - n : -1;
	if (d == TH_S) return y < n - 1 ? c + n : -1;
	if (d == TH_W) return x ? c - 1 : -1;
	return x < n - 1 ? c + 1 : -1;
}

void th_forget(th_t *t)
{
	for (int i = 0; i < TH_MAX * TH_MAX; i++) t->mem[i] = TH_N, t->known[i] = 0;
	t->solved = 0;
	t->mode = TH_SEARCH;
	t->recall = 0;
}

void th_init(th_t *t, int n)
{
	t->n = (uint8_t)(n < TH_MIN ? TH_MIN : n > TH_MAX ? TH_MAX : n);
	for (int c = 0; c < TH_MAX * TH_MAX; c++) t->wall[c] = 0;
	for (int c = 0; c < t->n * t->n; c++)
		for (int d = 0; d < 4; d++) if (next(t, c, d) < 0) t->wall[c] |= (uint8_t)(1 << d);
	th_forget(t);
	t->cheese = (uint8_t)(t->n * t->n - 1);
	th_place(t, 0);
}

void th_place(th_t *t, int cell)
{
	t->at = (uint8_t)cell;
	t->dir = TH_E;
	t->mode = t->solved ? TH_RECALL : TH_SEARCH;
	t->recall = 0;
	t->moves = t->bumps = 0;
}

int th_wall(th_t *t, int cell, int dir, int on)
{
	int o = next(t, cell, dir);
	if (o < 0) return 0;
	uint8_t a = (uint8_t)(1 << dir), b = (uint8_t)(1 << ((dir + 2) & 3));
	if (on) t->wall[cell] |= a, t->wall[o] |= b;
	else t->wall[cell] &= (uint8_t)~a, t->wall[o] &= (uint8_t)~b;
	return 1;
}

void th_maze(th_t *t, uint32_t seed)
{
	uint8_t st[TH_MAX * TH_MAX], seen[TH_MAX * TH_MAX] = { 0 };
	int n = t->n * t->n, k = 0;
#define RND(m) ((int)(((seed = seed * 1664525u + 1013904223u) >> 16) % (uint32_t)(m)))
	for (int c = 0; c < n; c++) for (int d = 0; d < 4; d++) th_wall(t, c, d, 1);
	seen[0] = 1;
	st[k++] = 0;
	while (k) {
		int c = st[k - 1], go[4], m = 0;
		for (int d = 0; d < 4; d++) { int o = next(t, c, d); if (o >= 0 && !seen[o]) go[m++] = d; }
		if (!m) { k--; continue; }
		int d = go[RND(m)], o = next(t, c, d);
		th_wall(t, c, d, 0);
		seen[o] = 1;
		st[k++] = (uint8_t)o;
	}
	for (int i = 0; i < t->n; i++) { int c = RND(n); th_wall(t, c, RND(4), 0); }
#undef RND
	th_forget(t);
}

void th_resize(th_t *t, int n)
{
	th_t was = *t;
	th_init(t, n);
	for (int c = 0; c < was.n * was.n; c++) {
		int x = c % was.n, y = c / was.n;
		for (int d = 0; d < 4; d++)
			if (was.wall[c] >> d & 1 && next(&was, c, d) >= 0 && x < t->n && y < t->n) th_wall(t, y * t->n + x, d, 1);
	}
}

int th_step(th_t *t)
{
	int c = t->at, d;
	if (c == t->cheese) return TH_CHEESE;
	if (t->mode == TH_RECALL && t->recall >= t->n * t->n) t->mode = TH_SEARCH;      /* кружит: память не годится */
	if (t->mode == TH_RECALL && t->known[c]) {
		d = t->mem[c];
		t->recall++;
	} else {
		d = (t->mem[c] + 1) & 3;                        /* поиск: следующий поворот по часовой */
		t->mem[c] = (uint8_t)d;
		t->recall = 0;
	}
	t->dir = (uint8_t)d;
	if (t->wall[c] >> d & 1) {
		t->bumps++;
		if (t->known[c]) t->mode = TH_SEARCH;           /* по памяти - в стену: переучиваться */
		return TH_BUMP;
	}
	t->known[c] = 1;
	t->at = (uint8_t)next(t, c, d);
	t->moves++;
	if (t->at != t->cheese) return TH_MOVE;
	t->solved = 1;
	return TH_CHEESE;
}

int th_dist(const th_t *t, int from, int to)
{
	int8_t far[TH_MAX * TH_MAX];
	uint8_t q[TH_MAX * TH_MAX];
	int h = 0, e = 0;
	for (int i = 0; i < TH_MAX * TH_MAX; i++) far[i] = -1;
	far[from] = 0;
	q[e++] = (uint8_t)from;
	while (h < e) {
		int c = q[h++];
		for (int d = 0; d < 4; d++) {
			int o = t->wall[c] >> d & 1 ? -1 : next(t, c, d);
			if (o >= 0 && far[o] < 0) far[o] = (int8_t)(far[c] + 1), q[e++] = (uint8_t)o;
		}
	}
	return far[to];
}
