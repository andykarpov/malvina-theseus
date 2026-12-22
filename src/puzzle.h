/* Головоломка: стол, стенки, которые можно переставить, и цель. Чистый C, без ОС: игра, решатель и подбор уровней - одно и то же.
 * Уровень - текст levels/NN.txt: строки стола как в state.h и
 *   goal = reach | delay | visit    limit = N    turns = K (сколько стенок можно переставить)
 *   free = места подвижных стенок    marks = клетки, где надо побывать    hint = откуда куда … (решение) */
#ifndef PUZZLE_H
#define PUZZLE_H
#include "mouse.h"

enum { PZ_REACH, PZ_DELAY, PZ_VISIT };                  /* сыр не больше чем за limit ходов; не раньше чем за limit; через все marks */
#define PZ_FREE 4
#define PZ_MARKS 4
typedef struct {
	th_t t;                                         /* мышь на старте, стенки и память - как в начале */
	int goal, limit, turns, nfree, nmarks, nhint;
	int free[PZ_FREE], marks[PZ_MARKS], hint[PZ_FREE * 2];  /* место стенки: клетка * 4 + TH_E или TH_S */
} pz_level;
typedef struct { int ok, moves, bumps; uint64_t seen; } pz_result;     /* moves -1: до сыра не дойти */

int  pz_load(pz_level *p, const char *text);            /* 0 - негодный */
int  pz_slot_ok(const th_t *t, int slot);               /* место внутри поля */
int  pz_has(const th_t *t, int slot);                   /* там стоит стенка */
void pz_move(th_t *t, int from, int to);
int  pz_done(const pz_level *p, int moves, uint64_t seen);      /* мышь у сыра: цель достигнута? */
pz_result pz_run(const pz_level *p, const th_t *t);     /* забег целиком от начального состояния стола t */
#endif
