# Тесей: программа Malvina OS. make / make check / make scene / make image / make sketches
SDK  ?= ../karabas-go-core-malvina/sdk
PROG := Theseus
NAME := Theseus
VERSION := 0.1
ICON := icon.png
LIBS := gfx wm snd locale
SRCS := main.c mouse.c state.c music.c art.c music_data.c
# -Os из app.mk не менять: GCC 13.3 на -O2 портит суммы int16 для 68000
CFLAGS_EXTRA := -Isrc -Ibuild
VPATH := src build
include $(SDK)/mk/app.mk

build/art.c: tools/mkart.py tools/sketch.py
	@mkdir -p build
	python3 tools/mkart.py build
build/art.h build/Theseus.dat: build/art.c
build/music_data.c: tools/mkmusic.py
	@mkdir -p build docs/music
	python3 tools/mkmusic.py docs/music build/music_data.c
build/main.o build/mouse.o build/state.o build/art.o: Makefile src/mouse.h src/state.h src/music.h build/art.h
build/music.o build/music_data.o: src/music.h

# готовый демо-образ SDK (сам не пересобирается) + игра
G := ::System/Games
image: build/$(PROG).mvx
	cp $(DEMO) build/theseus.img
	MTOOLS_SKIP_CHECK=1 mcopy -o -i build/theseus.img build/$(PROG).mvx ::Programs/Games/$(PROG).mvx
	MTOOLS_SKIP_CHECK=1 mcopy -o -i build/theseus.img build/Theseus.dat $(G)/Theseus.dat
	MTOOLS_SKIP_CHECK=1 mcopy -o -i build/theseus.img ru.cat ::System/Locale/ru/theseus.cat
check:
	tests/rules/run.sh
scene:
	tests/scene/run.sh
sketches:
	python3 tools/sketch.py
.PHONY: image check scene sketches
