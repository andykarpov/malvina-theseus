/* Тесей. Заготовка: окно, в котором ядро правил проходит пустое поле дважды. Экраны - после согласования эскизов. */
#include <stdio.h>
#include "exec.h"
#include "gfx.h"
#include "wm.h"
#include "ui.h"
#include "mouse.h"

#define W 340
#define H 110

static unsigned long run(th_t *t)
{
	th_place(t, 0);
	while (th_step(t) != TH_CHEESE) ;
	return (unsigned long)t->moves;
}

int main(void)
{
	static th_t t;
	char s[80];
	th_init(&t, TH_MIN);
	unsigned long a = run(&t), b = run(&t);
	snprintf(s, sizeof s, "First run: %lu moves, second run: %lu", a, b);

	struct mv_win_new n = { .size = sizeof n, .title = "Theseus", .x = MV_WIN_CENTER, .y = MV_WIN_CENTER, .w = W, .h = H,
	                        .flags = MV_WIN_DECOR, .format = MV_FMT_RGB565, .alpha = 255 };
	mv_win_t *w = mv_win_open(&n);
	if (!w) return 1;
	mv_fill(mv_win_surface(w), 0, 0xFFF7F7F7u);
	mv_ui_t *u = mv_ui_new(w);
	if (!u) return 1;
	struct mv_ui_item label = { .size = sizeof label, .kind = MV_UI_LABEL, .x = 16, .y = 20, .w = W - 32, .text = s };
	struct mv_ui_item close = { .size = sizeof close, .kind = MV_UI_BUTTON, .flags = MV_UI_DEFAULT | MV_UI_CANCEL,
	                            .x = W - 100, .y = H - 44, .w = 84, .text = "Close" };
	mv_ui_add(u, &label);
	int32_t id = mv_ui_add(u, &close);
	mv_ui_draw(u);
	mv_win_update(w, 0);
	struct mv_event e = { .size = sizeof e };
	struct mv_ui_act act = { .size = sizeof act };
	for (;;) {
		int got = mv_event(&e, mv_ui_timeout(u));
		if (got < 0) break;
		if (mv_ui_event(u, got ? &e : 0, &act) == 1 && act.what == MV_UI_PRESS && act.id == id) break;
		if (got && e.type == MV_EV_CLOSE) break;
	}
	mv_ui_free(u);
	mv_win_close(w);
	return 0;
}
