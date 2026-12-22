# Тесей: программа Malvina OS. make / make check / make scene / make image / make sketches
SDK  ?= ../karabas-go-core-malvina/sdk
PROG := Theseus
NAME := Theseus
VERSION := 0.1
ICON := icon.png
LIBS := gfx wm snd locale
SRCS := main.c mouse.c puzzle.c levels.c state.c music.c art.c music_data.c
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
build/levels.c: tools/mklevels.py levels/names $(wildcard levels/*.txt)
	@mkdir -p build
	python3 tools/mklevels.py $@
build/main.o build/mouse.o build/puzzle.o build/levels.o build/state.o build/art.o: Makefile src/mouse.h src/puzzle.h src/levels.h src/state.h src/music.h build/art.h
build/music.o build/music_data.o: src/music.h

# Игра ставится «Каталогом программ» на SD2, в образ системы не входит. Здесь то же руками: build/card - что лежит на карте,
# build/sd2.img - карта с этим; build/system.img - готовый демо-образ SDK как есть (сам не пересобирается).
C := build/card/malvina
card: build/$(PROG).mvx build/Theseus.dat
	mkdir -p $(C)/Programs/Games $(C)/System/Games $(C)/System/Locale/ru
	cp build/$(PROG).mvx $(C)/Programs/Games/
	cp build/Theseus.dat $(C)/System/Games/
	cp ru.cat $(C)/System/Locale/ru/theseus.cat
image: card
	cp $(DEMO) build/system.img
	truncate -s 0 build/sd2.img && truncate -s 64M build/sd2.img && mkfs.fat -F 32 build/sd2.img >/dev/null
	MTOOLS_SKIP_CHECK=1 mcopy -s -i build/sd2.img build/card/malvina ::
check:
	tests/rules/run.sh
	tests/levels/run.sh
# подобрать уровни заново (минуты): перепишет levels/*.txt; make levels N=24 - только один
levels:
	@mkdir -p build/tests levels
	gcc -O2 -Wall -Wextra -Isrc -Itools -o build/tests/genlevels tools/genlevels.c src/puzzle.c src/state.c src/mouse.c
	build/tests/genlevels levels $(N)
scene:
	tests/scene/run.sh
	tests/scene/run.sh ru levels
sketches:
	python3 tools/sketch.py
.PHONY: levels card image check scene sketches
