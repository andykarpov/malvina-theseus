/* Все уровни: читаются, в начале не решены, решаются, подсказка верна, меньшим числом перестановок не обойтись. */
#include <stdlib.h>
#include "solve.h"
#define CHECK(c) do { if (!(c)) { printf("FAIL %s: %s\n", argv[a], #c); return 1; } } while (0)

int main(int argc, char **argv)
{
	static const char *const G[] = { "дойти за", "задержать", "побывать" };
	static pz_level p, q;
	static sv_t v;
	char s[2048];
	for (int a = 1; a < argc; a++) {
		FILE *f = fopen(argv[a], "r");
		CHECK(f);
		size_t n = fread(s, 1, sizeof s - 1, f);
		fclose(f);
		s[n] = 0;
		CHECK(pz_load(&p, s));
		pz_result base = pz_run(&p, &p.t);
		CHECK(base.moves >= 0 && !base.ok);
		th_t t = p.t;
		CHECK(p.nhint == 2 * p.turns);
		for (int i = 0; i < p.nhint; i += 2) {
			int mine = 0;
			for (int j = 0; j < p.nfree; j++) mine |= p.free[j] == p.hint[i];
			CHECK(mine && pz_has(&t, p.hint[i]) && !pz_has(&t, p.hint[i + 1]));
			pz_move(&t, p.hint[i], p.hint[i + 1]);
		}
		pz_result r = pz_run(&p, &t);
		CHECK(r.ok);
		sv_solve(&v, &p);
		CHECK(v.won >= 1 && v.won <= 3 && !v.early);
		printf("%s: %dx%d %-9s %3d, стенок %d из %d, память %s; было %d ходов, стало %d; решений %ld из %ld\n", argv[a] + strlen(argv[a]) - 6, p.t.n, p.t.n, G[p.goal],
		       p.goal == PZ_VISIT ? p.nmarks : p.limit, p.turns, p.nfree, p.t.solved ? "есть" : "нет", base.moves, r.moves, v.won, v.tried);
		for (uint32_t k = 0, x = (uint32_t)a; k < 3000; k++) {          /* порченый текст: отказ или годный уровень, без падений */
			char b[2048];
			strcpy(b, s);
			for (int j = 0; j < 2; j++) x = x * 1664525u + 1013904223u, b[(x >> 8) % n] = (char)(x >> 24);
			if (pz_load(&q, b)) pz_run(&q, &q.t);
		}
	}
	printf("levels OK: %d\n", argc - 1);
	return argc - 1 == 24 ? 0 : 1;
}
