#!/bin/sh
# Правила мыши на ПК, с проверкой памяти и переполнений (доли секунды)
set -e
cd "$(dirname "$0")"
mkdir -p build
gcc -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=undefined -I../../src -o build/rules rules.c ../../src/mouse.c ../../src/state.c
build/rules
