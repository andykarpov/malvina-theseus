/* Правила мыши: чистый C, без ОС. Одни и те же на ПК, на 68000 и в проверке уровней. docs/PLAN.md, «Правила мыши». */
#ifndef MOUSE_H
#define MOUSE_H
#include <stdint.h>

#define TH_MIN 5
#define TH_MAX 8
enum { TH_N, TH_E, TH_S, TH_W };                        /* по часовой стрелке */
enum { TH_SEARCH, TH_RECALL };                          /* ищет / помнит */
enum { TH_MOVE, TH_BUMP, TH_CHEESE };                   /* что сделал шаг */

typedef struct {
	uint8_t n;                                      /* сторона поля, TH_MIN..TH_MAX */
	uint8_t wall[TH_MAX * TH_MAX];                  /* биты 1 << TH_N.. вокруг клетки; у соседей согласованы */
	uint8_t mem[TH_MAX * TH_MAX];                   /* реле: последнее направление клетки */
	uint8_t known[TH_MAX * TH_MAX];                 /* из клетки уже уходили */
	uint8_t at, cheese, mode, dir;
	uint8_t solved;                                 /* сыр уже находили */
	uint16_t recall;                                /* ходов подряд по памяти: больше n * n - ходит по кругу */
	uint32_t moves, bumps;                          /* с начала забега */
} th_t;

void th_init(th_t *t, int n);                           /* пустое поле, память чистая */
void th_forget(th_t *t);                                /* память чистая, стенки на месте */
void th_place(th_t *t, int cell);                       /* мышь в клетку, новый забег */
int  th_wall(th_t *t, int cell, int dir, int on);       /* поставить / убрать; 0 - край поля, менять нельзя */
int  th_step(th_t *t);                                  /* одна попытка: TH_MOVE, TH_BUMP, TH_CHEESE */
void th_maze(th_t *t, uint32_t seed);                   /* случайные стенки: дойти можно отовсюду, есть и обходы; память чистая */
void th_resize(th_t *t, int n);                         /* другое поле, стенки общей части остаются; память чистая */
int  th_dist(const th_t *t, int from, int to);          /* кратчайший путь в ходах; -1 - не дойти */
#endif
