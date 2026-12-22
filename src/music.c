/* Из «Мастерской Мальвины» (malvina-workshop, src/music.c). Проигрыватель: задача спит до следующей группы нот или до сигнала от игры. */
#include "exec.h"
#include "snd.h"
#include "music.h"

uint32_t mus_late;
static volatile int want = MUS_NONE, loud, hold, over;
static volatile uint32_t bit;                                           /* сигнал «что-то поменялось» */
static mv_tid_t tid;

static void hush(int s)
{
	uint8_t b[18];
	int n = 0;
	for (int i = 0; s >= 0 && i < mus_songs[s].n; i++) { b[n++] = (uint8_t)(0xB0 | mus_songs[s].part[i].ch); b[n++] = 123; b[n++] = 0; }
	mv_midi_write(b, (uint32_t)n);
}
static void volumes(const mus_song *s, int v)
{
	uint8_t b[18];
	int n = 0;
	for (int i = 0; i < s->n; i++) { b[n++] = (uint8_t)(0xB0 | s->part[i].ch); b[n++] = 7; b[n++] = (uint8_t)(s->part[i].vol * v / 100); }
	mv_midi_write(b, (uint32_t)n);
}
static void setup(const mus_song *s)
{
	for (int i = 0; i < s->n; i++) {
		uint8_t c = s->part[i].ch, b[8] = { (uint8_t)(0xC0 | c), s->part[i].prog, (uint8_t)(0xB0 | c), 10, s->part[i].pan, 91, s->part[i].rev, 0 };
		mv_midi_write(c == 9 ? b + 2 : b, c == 9 ? 5 : 7);      /* второе сообщение B - без повтора статуса */
	}
}

static int32_t player(void *arg)
{
	int cur = MUS_NONE, vol = -1, quiet = 1;
	const uint8_t *p = 0;
	uint64_t at = 0;
	int32_t b = mv_signal_alloc();
	(void)arg;
	if (b < 0) return 1;
	bit = 1u << b;
	while (!over) {
		int w = want;
		if (w != cur) {
			if (!quiet) hush(cur);
			cur = w; quiet = 1;
			if (cur >= 0) { setup(&mus_songs[cur]); vol = -1; p = mus_songs[cur].p; at = mv_time_us() + 60000; }     /* at - время группы p */
		}
		int v = loud;
		if (cur >= 0 && v != vol) volumes(&mus_songs[cur], vol = v);
		if (cur < 0 || hold) {
			if (!quiet) { hush(cur); quiet = 1; }
			mv_wait(bit, MV_FOREVER);
			at = mv_time_us() + 60000;
			continue;
		}
		uint64_t now = mv_time_us();
		if (now < at) { mv_wait(bit, (uint32_t)(at - now)); continue; }
		uint32_t late = (uint32_t)(now - at);
		if (late > mus_late) mus_late = late;
		if (late > 200000) at = now;                            /* машина была занята: не догонять */
		if (p[1]) { mv_midi_write(p + 2, p[1]); quiet = 0; p += 2 + p[1]; }
		else p = mus_songs[cur].p;
		at += (uint32_t)p[0] * mus_songs[cur].us;
	}
	hush(cur);
	for (uint8_t ch = 0; ch < 10; ch++) {                           /* другим программам - как после включения */
		uint8_t used = 0;
		for (int s = 0; s < MUS_N; s++) for (int i = 0; i < mus_songs[s].n; i++) used |= mus_songs[s].part[i].ch == ch;
		if (!used) continue;
		uint8_t r[] = { (uint8_t)(0xB0 | ch), 7, 100, 10, 64, 91, 40, (uint8_t)(0xC0 | ch), 0 };
		mv_midi_write(r, sizeof r);
	}
	return 0;
}

static void poke(void) { if (tid > 0 && bit) mv_signal(tid, bit); }     /* bit = 0: задача ещё не начала и всё прочтёт сама */
void mus_open(int vol)
{
	struct mv_spawn sp = { sizeof sp, player, 0, 4096, MV_PRI_UI + 5, { 0, 0, 0 }, "theseus music" };
	loud = vol;
	tid = mv_task_spawn(&sp);
}
void mus_play(int song) { if (want != song) { want = song; poke(); } }
void mus_volume(int vol) { if (loud != vol) { loud = vol; poke(); } }
void mus_hold(int on) { if (hold != on) { hold = on; poke(); } }
void mus_close(void) { over = 1; poke(); if (tid > 0) mv_task_wait(tid, 0, 500000); tid = 0; }
