/* Музыка: MIDI на синтезатор платы (SAM2695) из своей задачи, чтобы рисование её не сбивало. Пьесы - tools/mkmusic.py. */
#ifndef MUSIC_H
#define MUSIC_H
#include <stdint.h>

enum { MUS_TABLE, MUS_N, MUS_NONE = -1 };
typedef struct {
	const uint8_t *p;               /* группы: через сколько тиков, сколько байт, байты; 0 байт - с начала */
	uint16_t us;                    /* тик, мкс */
	uint8_t n;
	struct { uint8_t ch, prog, vol, pan, rev; } part[6];
} mus_song;
extern const mus_song mus_songs[MUS_N];

void mus_open(int vol);                 /* громкость 0..100; не завелась - играем без музыки */
void mus_play(int song);                /* та же пьеса продолжается, другая начинается */
void mus_volume(int vol);
void mus_hold(int on);                  /* замолчать и потом продолжить с того же места */
void mus_close(void);                   /* дождаться тишины; настройки каналов - как были */
extern uint32_t mus_late;               /* худшее опоздание ноты, мкс */
#endif
