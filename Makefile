# Тесей: программа Malvina OS. make / make check / make sketches
SDK  ?= ../karabas-go-core-malvina/sdk
PROG := Theseus
NAME := Theseus
VERSION := 0.1
LIBS := gfx wm ui
SRCS := main.c mouse.c
# -Os из app.mk не менять: GCC 13.3 на -O2 портит суммы int16 для 68000
CFLAGS_EXTRA := -Isrc
VPATH := src
include $(SDK)/mk/app.mk

build/main.o build/mouse.o: Makefile src/mouse.h

check:
	tests/rules/run.sh
sketches:
	python3 tools/sketch.py
.PHONY: check sketches
