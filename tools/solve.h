/* Полный перебор: все способы переставить не больше turns подвижных стенок. Для подбора и проверки уровней, на ПК. */
#include <stdio.h>
#include <string.h>
#include "puzzle.h"
#define SV_BINS 4096
typedef struct {
	long tried, won, early;                         /* расстановок; решений; решений меньшим числом перестановок */
	int hint[PZ_FREE * 2], nhint, hmoves;           /* лучшее решение */
	long bin[SV_BINS];                              /* при полном числе перестановок: сколько расстановок с таким числом ходов */
	int least, most, eleast, emost;                 /* ходы: при полном числе перестановок и при меньшем */
} sv_t;

static void sv_try(sv_t *v, const pz_level *p, const th_t *t, const int *from, const int *to, int k)
{
	pz_result r = pz_run(p, t);
	v->tried++;
	if (r.moves < 0) return;
	if (k == p->turns) {
		if (r.moves < SV_BINS) v->bin[r.moves]++;
		if (r.moves < v->least) v->least = r.moves;
		if (r.moves > v->most) v->most = r.moves;
	} else {
		if (r.moves < v->eleast) v->eleast = r.moves;
		if (r.moves > v->emost) v->emost = r.moves;
	}
	if (!r.ok) return;
	v->won++;
	if (k < p->turns) v->early++;
	if (v->nhint && !(p->goal == PZ_DELAY ? r.moves > v->hmoves : r.moves < v->hmoves)) return;
	v->hmoves = r.moves;
	v->nhint = 2 * k;
	for (int i = 0; i < k; i++) v->hint[2 * i] = from[i], v->hint[2 * i + 1] = to[i];
}
/* from[0..k) уже сняты; им ищутся места по возрастанию, стенки одинаковы */
static void sv_put(sv_t *v, const pz_level *p, th_t *t, const int *from, int *to, int i, int k, int s)
{
	if (i == k) { sv_try(v, p, t, from, to, k); return; }
	for (; s < t->n * t->n * 4; s++) {
		int back = 0;
		if (!pz_slot_ok(t, s) || pz_has(t, s)) continue;
		for (int j = 0; j < k; j++) back |= from[j] == s;       /* на старое место - это меньше перестановок */
		if (back) continue;
		th_wall(t, s >> 2, s & 3, 1);
		to[i] = s;
		sv_put(v, p, t, from, to, i + 1, k, s + 1);
		th_wall(t, s >> 2, s & 3, 0);
	}
}
static void sv_solve(sv_t *v, const pz_level *p)
{
	memset(v, 0, sizeof *v);
	v->least = v->eleast = 1 << 30;
	v->most = v->emost = -1;
	for (int m = 0; m < 1 << p->nfree; m++) {
		int from[PZ_FREE], to[PZ_FREE], k = 0;
		th_t t = p->t;
		for (int i = 0; i < p->nfree; i++) if (m >> i & 1) from[k++] = p->free[i];
		if (k > p->turns) continue;
		for (int i = 0; i < k; i++) th_wall(&t, from[i] >> 2, from[i] & 3, 0);
		sv_put(v, p, &t, from, to, 0, k, 0);
	}
}
