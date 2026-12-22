#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "state.h"

int st_save(const th_t *t, const st_opt *o, char *s)
{
	char w[TH_MAX * TH_MAX + 1], m[TH_MAX * TH_MAX + 1];
	int n = t->n * t->n;
	for (int c = 0; c < n; c++) w[c] = "0123456789abcdef"[t->wall[c] & 15], m[c] = t->known[c] ? "nesw"[t->mem[c] & 3] : '.';
	w[n] = m[n] = 0;
	return snprintf(s, ST_MAX, "puzzles = %ld\nsounds = %d\nmusic = %d\nspeed = %d\nsize = %d\nstart = %d\ncheese = %d\nsolved = %d\nwalls = %s\nmemory = %s\n",
	                (long)o->won, o->loud, o->tune, o->speed + 1, t->n, o->start, t->cheese, t->solved, w, m);
}

static const char *value(const char *s, const char *name)               /* после «имя = » в начале строки */
{
	size_t n = strlen(name);
	for (; s; s = strchr(s, '\n')) {
		if (*s == '\n') s++;
		if (!strncmp(s, name, n) && !strncmp(s + n, " = ", 3)) return s + n + 3;
	}
	return 0;
}
static int number(const char *s, const char *name, long lo, long hi, int no)
{
	const char *v = value(s, name);
	char *e;
	long k = v ? strtol(v, &e, 10) : 0;
	return !v || e == v || k < lo || k > hi ? no : (int)k;
}

int st_load(th_t *t, st_opt *o, const char *s)
{
	th_t a;
	o->won = (uint32_t)number(s, "puzzles", 0, 0xFFFFFFL, (int)o->won);
	o->loud = number(s, "sounds", 0, 100, o->loud);
	o->tune = number(s, "music", 0, 100, o->tune);
	o->speed = number(s, "speed", 1, 3, o->speed + 1) - 1;
	int n = number(s, "size", TH_MIN, TH_MAX, 0), m = n * n;
	const char *w = value(s, "walls"), *k = value(s, "memory");
	if (!n || !w || !k) return 0;
	int start = number(s, "start", 0, m - 1, -1), cheese = number(s, "cheese", 0, m - 1, -1);
	if (start < 0 || cheese < 0 || start == cheese) return 0;
	th_init(&a, n);
	for (int c = 0; c < m; c++) {                           /* th_wall держит соседей согласованными, что бы ни было в файле */
		const char *h = w[c] ? strchr("0123456789abcdef", w[c]) : 0;
		if (!h) return 0;
		for (int d = 0; d < 4; d++) if ((*h <= '9' ? *h - '0' : *h - 'a' + 10) >> d & 1) th_wall(&a, c, d, 1);
	}
	for (int c = 0; c < m; c++) {
		const char *h = k[c] ? strchr("nesw.", k[c]) : 0;
		if (!h) return 0;
		if (*h != '.') a.known[c] = 1, a.mem[c] = (uint8_t)(*h == 'n' ? TH_N : *h == 'e' ? TH_E : *h == 's' ? TH_S : TH_W);
	}
	a.cheese = (uint8_t)cheese;
	a.solved = (uint8_t)number(s, "solved", 0, 1, 0);
	th_place(&a, start);
	*t = a;
	o->start = start;
	return 1;
}
