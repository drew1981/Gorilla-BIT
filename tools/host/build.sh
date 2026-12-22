#!/bin/sh
# Compila BIT per il PC: anteprima e prove, con lo stesso codice del firmware
set -e
cd "$(dirname "$0")"
S=../../GorillaBIT/src
gcc -O2 -c -o qr_host.o $S/core/qrcodegen.c
for t in bit_preview bit_test; do [ -f $t.cpp ] && g++ -O2 -std=gnu++2a -Wall -Wextra -o $t $t.cpp $S/core/canvas.cpp $S/app/*.cpp qr_host.o -lm && echo "compilato: tools/host/$t"; done
rm -f qr_host.o
