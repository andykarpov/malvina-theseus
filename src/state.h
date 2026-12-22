/* Стол текстом: theseus.cfg. Чистый C, без ОС: проверяется на ПК. */
#ifndef STATE_H
#define STATE_H
#include "mouse.h"
typedef struct { int start, speed, loud, tune; uint32_t won; } st_opt; /* клетка старта, скорость 0..2, звуки и музыка 0..100, решённые головоломки */
#define ST_MAX 512
int st_save(const th_t *t, const st_opt *o, char *s);                   /* в s, не больше ST_MAX; длина */
int st_load(th_t *t, st_opt *o, const char *s);                         /* 1: стол годный; 0: t не тронут (годные настройки взяты) */
#endif
