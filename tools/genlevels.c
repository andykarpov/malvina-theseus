/* Подбор уровней: случайные столы, полный перебор, остаются те, где решений мало и нужны все перестановки. usage: genlevels КАТАЛОГ [НОМЕР]: один уровень */
#include <stdlib.h>
#include "solve.h"
static uint32_t seed = 1950;
static int rnd(int n) { seed = seed * 1664525u + 1013904223u; return (int)((seed >> 8) % (uint32_t)n); }

/* номер, поле, цель, перестановок, подвижных стенок, старая память, меток */
static const struct { int n, goal, turns, nfree, mem, marks; } PLAN[24] = {
	{ 5, PZ_REACH, 1, 1, 0, 0 }, { 5, PZ_REACH, 1, 2, 0, 0 }, { 5, PZ_VISIT, 1, 1, 0, 1 }, { 5, PZ_REACH, 1, 2, 1, 0 },
	{ 5, PZ_VISIT, 1, 2, 0, 1 }, { 5, PZ_DELAY, 1, 1, 0, 0 }, { 5, PZ_REACH, 1, 3, 1, 0 }, { 5, PZ_VISIT, 1, 2, 1, 2 },
	{ 5, PZ_DELAY, 1, 2, 1, 0 }, { 5, PZ_REACH, 2, 2, 0, 0 }, { 6, PZ_REACH, 1, 2, 1, 0 }, { 6, PZ_VISIT, 1, 2, 1, 2 },
	{ 6, PZ_DELAY, 1, 2, 1, 0 }, { 6, PZ_REACH, 2, 2, 1, 0 }, { 6, PZ_VISIT, 2, 2, 1, 2 }, { 6, PZ_DELAY, 2, 2, 1, 0 },
	{ 7, PZ_REACH, 1, 3, 1, 0 }, { 7, PZ_VISIT, 2, 2, 1, 3 }, { 7, PZ_DELAY, 1, 3, 1, 0 }, { 7, PZ_REACH, 2, 3, 1, 0 },
	{ 8, PZ_VISIT, 1, 3, 1, 3 }, { 8, PZ_REACH, 2, 2, 1, 0 }, { 8, PZ_DELAY, 2, 2, 1, 0 }, { 8, PZ_VISIT, 2, 2, 1, 3 },
};
static int inner(const th_t *t, int *s, int has)        /* места стенок: занятые или свободные */
{
	int k = 0;
	for (int i = 0; i < t->n * t->n * 4; i++) if (pz_slot_ok(t, i) && pz_has(t, i) == has) s[k++] = i;
	return k;
}
static int make(pz_level *p, sv_t *v, int i)
{
	int s[256], n = PLAN[i].n, k;
	memset(p, 0, sizeof *p);
	th_init(&p->t, n);
	th_maze(&p->t, (uint32_t)rnd(1 << 20));
	for (k = rnd(n + 3); k; k--) { int m = inner(&p->t, s, 1), w = s[rnd(m)]; th_wall(&p->t, w >> 2, w & 3, 0); }
	int start = rnd(n * n), cheese = rnd(n * n);
	if (start == cheese || th_dist(&p->t, start, cheese) < n - 1) return 0;
	p->t.cheese = (uint8_t)cheese;
	if (PLAN[i].mem) {                                      /* мышь выучила похожий стол: две стенки стояли иначе */
		for (int r = 0; r < 2; r++) {
			th_place(&p->t, start);
			if (th_dist(&p->t, start, cheese) < 0) return 0;
			while (th_step(&p->t) != TH_CHEESE) ;
			if (r) break;
			for (int j = 0; j < 2; j++) { int a = s[rnd(inner(&p->t, s, 1))], b = s[rnd(inner(&p->t, s, 0))]; pz_move(&p->t, a, b); }
			if (th_dist(&p->t, start, cheese) < 0) return 0;
			break;
		}
	}
	th_place(&p->t, start);
	p->goal = PLAN[i].goal; p->turns = PLAN[i].turns; p->nfree = PLAN[i].nfree; p->nmarks = PLAN[i].marks;
	int m = inner(&p->t, s, 1);
	if (m < p->nfree + 2) return 0;
	for (int j = 0; j < p->nfree; j++) { int r = j + rnd(m - j), w = s[r]; s[r] = s[j]; p->free[j] = s[j] = w; }
	for (int j = 0; j < p->nmarks; j++) {
		int c = rnd(n * n), same = c == start || c == cheese;
		for (int q = 0; q < j; q++) same |= p->marks[q] == c;
		if (same) return 0;
		p->marks[j] = c;
	}
	p->limit = p->goal == PZ_DELAY ? 9999 : 0;
	pz_result base = pz_run(p, &p->t);
	if (base.moves < 0 || base.ok) return 0;
	sv_solve(v, p);
	if (p->goal != PZ_VISIT) {
		int cap = 14 * n;                               /* длинный забег скучно смотреть */
		if (p->goal == PZ_REACH) {
			p->limit = v->least;
			if (v->least > cap / 2 || v->eleast <= v->least + 1 || base.moves < v->least * 3 / 2 + 2) return 0;
			if (v->bin[v->least + 1]) return 0;     /* лучшее решение отделено от почти лучших */
		} else {
			p->limit = v->most;
			if (v->most > cap || v->most < 2 * n || v->emost >= v->most - 1 || base.moves > v->most * 2 / 3) return 0;
			if (v->bin[v->most - 1]) return 0;
		}
		sv_solve(v, p);
	}
	pz_result best = { 0, 0, 0, 0 };
	if (!v->won || v->won > 3 || v->early || v->hmoves > 14 * n) return 0;
	if (PLAN[i].mem) {                                      /* без старой памяти то же решение не годится: она и есть загадка */
		th_t t = p->t;
		for (int j = 0; j < v->nhint; j += 2) pz_move(&t, v->hint[j], v->hint[j + 1]);
		th_forget(&t);
		th_place(&t, start);
		best = pz_run(p, &t);
		if (best.ok) return 0;
	}
	return 1;
}
static void list(FILE *f, const char *name, const int *v, int n) { if (!n) return; fprintf(f, "%s =", name); for (int i = 0; i < n; i++) fprintf(f, " %d", v[i]); fputc('\n', f); }

int main(int argc, char **argv)
{
	static pz_level p;
	static sv_t v;
	if (argc < 2) return 2;
	int one = argc > 2 ? atoi(argv[2]) : 0;
	for (int i = 0; i < 24; i++) {
		if (one && one != i + 1) continue;
		if (one) seed = 1950u + (uint32_t)one;
		long tries = 1;
		char path[300], w[65], m[65];
		while (!make(&p, &v, i)) if (++tries > 3000000) { printf("%d: не нашёлся\n", i + 1); return 1; }
		int n = p.t.n * p.t.n;
		for (int c = 0; c < n; c++) w[c] = "0123456789abcdef"[p.t.wall[c]], m[c] = p.t.known[c] ? "nesw"[p.t.mem[c]] : '.';
		w[n] = m[n] = 0;
		snprintf(path, sizeof path, "%s/%02d.txt", argv[1], i + 1);
		FILE *f = fopen(path, "w");
		if (!f) return 1;
		fprintf(f, "size = %d\nstart = %d\ncheese = %d\nsolved = %d\nwalls = %s\nmemory = %s\ngoal = %s\n", p.t.n, p.t.at, p.t.cheese, p.t.solved, w, m,
		        p.goal == PZ_REACH ? "reach" : p.goal == PZ_DELAY ? "delay" : "visit");
		if (p.goal != PZ_VISIT) fprintf(f, "limit = %d\n", p.limit);
		fprintf(f, "turns = %d\n", p.turns);
		list(f, "free", p.free, p.nfree); list(f, "marks", p.marks, p.nmarks); list(f, "hint", v.hint, v.nhint);
		fclose(f);
		printf("%02d: проб %ld\n", i + 1, tries);
	}
	return 0;
}
