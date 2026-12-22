/* Случайные лабиринты 5x5..8x8: мышь всегда находит сыр; второй забег без стен, без кругов и не длиннее первого;
 * после перестановки стенок находит снова. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mouse.h"
#include "state.h"

static uint32_t seed = 1;
static uint32_t rnd(uint32_t n) { seed = seed * 1664525u + 1013904223u; return (seed >> 8) % n; }
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s, seed %u\n", __FILE__, __LINE__, #c, seed); exit(1); } } while (0)

/* предел с запасом: ротор обходит любое связное поле не дольше порядка (рёбра x диаметр) */
static uint32_t run(th_t *t, int from)
{
	uint32_t k = 0, lim = 64u * t->n * t->n * t->n * t->n;
	th_place(t, from);
	while (th_step(t) != TH_CHEESE) CHECK(++k < lim);
	return t->moves;
}

int main(void)
{
	static th_t t;
	for (int n = TH_MIN; n <= TH_MAX; n++) {
		uint32_t worst = 0, sum1 = 0, sum2 = 0, best = 0, done = 0, relearn = 0;
		while (done < 3000) {
			int cells = n * n, from = (int)rnd((uint32_t)cells);
			th_init(&t, n);
			t.cheese = (uint8_t)rnd((uint32_t)cells);
			for (uint32_t k = rnd((uint32_t)cells * 2); k; k--) th_wall(&t, (int)rnd((uint32_t)cells), (int)rnd(4), 1);
			int d = th_dist(&t, from, t.cheese);
			if (d <= 0) continue;
			uint32_t a = run(&t, from), b = run(&t, from);
			CHECK(t.bumps == 0 && t.mode == TH_RECALL);
			CHECK(b >= (uint32_t)d && b <= a && b < (uint32_t)cells);
			for (int k = 0; k < 6; k++) th_wall(&t, (int)rnd((uint32_t)cells), (int)rnd(4), (int)rnd(2));
			if (th_dist(&t, from, t.cheese) > 0) {
				run(&t, from);
				relearn += t.bumps != 0;
				run(&t, from);
			}
			if (a > worst) worst = a;
			sum1 += a; sum2 += b; best += (uint32_t)d; done++;
		}
		printf("%dx%d: first %u (max %u), second %u, shortest %u; relearned %u of %u\n", n, n,
		       sum1 / done, worst, sum2 / done, best / done, relearn, done);
	}
	for (int n = TH_MIN; n <= TH_MAX; n++) for (uint32_t s = 0; s < 300; s++) {     /* случайное поле связно; размер меняется туда и обратно */
		th_init(&t, n);
		th_maze(&t, s);
		for (int c = 1; c < n * n; c++) CHECK(th_dist(&t, 0, c) > 0);
		th_t a = t;
		th_resize(&t, TH_MAX);
		th_resize(&t, n);
		for (int c = 0; c < n * n; c++) CHECK(t.wall[c] == a.wall[c]);
	}
	for (uint32_t s = 0; s < 400; s++) {                                    /* сохранение: туда и обратно; испорченное не роняет */
		char a[ST_MAX], b[ST_MAX];
		th_t u;
		st_opt o = { 1, (int)(s % 3), 30, 40, s * 40503u & 0xFFFFFF }, p = { 0, 0, 80, 70, 0 };
		th_init(&t, TH_MIN + (int)(s % 4));
		th_maze(&t, s);
		t.cheese = (uint8_t)(t.n * t.n - 1);
		run(&t, 1);
		int len = st_save(&t, &o, a);
		CHECK(len < ST_MAX && st_load(&u, &p, a) && st_save(&u, &p, b) == len && !strcmp(a, b) && u.at == 1 && u.mode == TH_RECALL);
		for (int k = 0; k < 40; k++) {
			strcpy(b, a);
			b[rnd((uint32_t)len)] = (char)rnd(256);
			if (k % 4 == 0) b[rnd((uint32_t)len)] = 0;
			if (st_load(&u, &p, b)) CHECK(u.n >= TH_MIN && u.n <= TH_MAX && u.cheese < u.n * u.n && u.at < u.n * u.n);
			CHECK(p.speed >= 0 && p.speed < 3 && p.loud >= 0 && p.loud <= 100);
		}
	}
	th_init(&t, 5);
	CHECK(!th_wall(&t, 0, TH_N, 0) && th_wall(&t, 0, TH_E, 1) && (t.wall[1] >> TH_W & 1));
	puts("rules OK");
	return 0;
}
