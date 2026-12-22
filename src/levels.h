#ifndef LEVELS_H
#define LEVELS_H
#define PZ_N 24
struct pz_text { const char *ru, *en, *text; };         /* название и уровень (puzzle.h); из levels/ делает tools/mklevels.py */
extern const struct pz_text pz_levels[PZ_N];
#endif
