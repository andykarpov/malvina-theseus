#!/bin/sh
# Уровни levels/*.txt: полный перебор на ПК, с проверкой памяти
set -e
cd "$(dirname "$0")/../.."
mkdir -p build/tests
gcc -O2 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=undefined -Isrc -Itools -o build/tests/levels tests/levels/levels.c src/puzzle.c src/state.c src/mouse.c
build/tests/levels levels/*.txt
