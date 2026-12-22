#include <stdlib.h>
#include <string.h>
#include "puzzle.h"
#include "state.h"

int pz_slot_ok(const th_t *t, int s)
{
	int c = s >> 2, d = s & 3;
	return s >= 0 && c < t->n * t->n && (d == TH_E ? c % t->n < t->n - 1 : d == TH_S && c / t->n < t->n - 1);
}
int pz_has(const th_t *t, int s) { return t->wall[s >> 2] >> (s & 3) & 1; }
void pz_move(th_t *t, int from, int to) { th_wall(t, from >> 2, from & 3, 0); th_wall(t, to >> 2, to & 3, 1); }

static const char *line(const char *s, const char *name)
{
	size_t n = strlen(name);
	while (s) {
		if (!strncmp(s, name, n) && !strncmp(s + n, " = ", 3)) return s + n + 3;
		if ((s = strchr(s, '\n'))) s++;
	}
	return 0;
}
static int numbers(const char *s, const char *name, int *to, int max)   /* сколько чисел; -1 - лишние или не числа */
{
	int n = 0;
	const char *v = line(s, name);
	if (!v) return 0;
	for (;;) {
		char *e;
		while (*v == ' ') v++;
		if (!*v || *v == '\n' || *v == '\r') return n;
		long k = strtol(v, &e, 10);
		if (e == v || n == max || k < 0 || k > 9999) return -1;
		to[n++] = (int)k;
		v = e;
	}
}

int pz_load(pz_level *p, const char *s)
{
	st_opt o = { 0, 0, 0, 0, 0 };
	const char *g = line(s, "goal");
	memset(p, 0, sizeof *p);
	if (!g || !st_load(&p->t, &o, s)) return 0;
	p->goal = !strncmp(g, "reach", 5) ? PZ_REACH : !strncmp(g, "delay", 5) ? PZ_DELAY : !strncmp(g, "visit", 5) ? PZ_VISIT : -1;
	p->nfree = numbers(s, "free", p->free, PZ_FREE);
	p->nmarks = numbers(s, "marks", p->marks, PZ_MARKS);
	p->nhint = numbers(s, "hint", p->hint, PZ_FREE * 2);
	if (p->goal < 0 || p->nfree < 1 || p->nmarks < 0 || p->nhint < 0 || p->nhint & 1) return 0;
	if (numbers(s, "turns", &p->turns, 1) != 1 || p->turns < 1 || p->turns > p->nfree) return 0;
	if (p->goal != PZ_VISIT && (numbers(s, "limit", &p->limit, 1) != 1 || p->limit < 1)) return 0;
	if ((p->goal == PZ_VISIT) != (p->nmarks > 0)) return 0;
	for (int i = 0; i < p->nfree; i++) if (!pz_slot_ok(&p->t, p->free[i]) || !pz_has(&p->t, p->free[i])) return 0;
	for (int i = 0; i < p->nhint; i++) if (!pz_slot_ok(&p->t, p->hint[i])) return 0;
	for (int i = 0; i < p->nmarks; i++) if (p->marks[i] >= p->t.n * p->t.n) return 0;
	return 1;
}

int pz_done(const pz_level *p, int moves, uint64_t seen)
{
	if (p->goal == PZ_REACH) return moves <= p->limit;
	if (p->goal == PZ_DELAY) return moves >= p->limit;
	for (int i = 0; i < p->nmarks; i++) if (!(seen >> p->marks[i] & 1)) return 0;
	return 1;
}

pz_result pz_run(const pz_level *p, const th_t *from)
{
	th_t t = *from;
	pz_result r = { 0, -1, 0, (uint64_t)1 << t.at };
	if (th_dist(&t, t.at, t.cheese) < 0) return r;
	while (th_step(&t) != TH_CHEESE) r.seen |= (uint64_t)1 << t.at;
	r.moves = (int)t.moves;
	r.bumps = (int)t.bumps;
	r.ok = pz_done(p, r.moves, r.seen | (uint64_t)1 << t.at);
	return r;
}
