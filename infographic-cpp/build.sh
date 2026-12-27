#!/bin/bash
# Сборка: по одному файлу за раз, на самом низком приоритете. bash build.sh [clean]   (PROF=1 — вариант с замером тактов: film_prof.exe)
cd "$(dirname "$0")" || exit 1; export PATH="$PWD/../../tools/w64devkit/bin:$PATH"; B=build; E=film.exe; X=""; [ -n "$PROF" ] && { B=build_prof; E=film_prof.exe; X="-DPROF"; }; [ "$1" = clean ] && rm -f $B/*.o $B/*.d; mkdir -p $B
FL="-std=c++23 -O3 -march=native -ffast-math -fno-finite-math-only -MMD -Wall -Wno-misleading-indentation -Wno-class-memaccess -Wno-maybe-uninitialized -Wno-unused-result -Wno-unused-variable -Wno-unused-but-set-variable $X"
need() { [ ! -f "$1.o" ] && return 0; [ ! -f "$1.d" ] && return 0; for d in $(sed -e 's/^[^ ]*: //' -e 's/\\$//' "$1.d"); do [ "$d" -nt "$1.o" ] && return 0; done; return 1; }
ch=0; for s in src/*.cpp; do b=$B/$(basename "$s" .cpp); if need "$b"; then echo "  $s"; nice -n 19 g++ $FL -c "$s" -o "$b.o" || { rm -f "$b.o"; exit 1; }; ch=1; fi; done
if [ $ch = 1 ] || [ ! -f $E ]; then nice -n 19 g++ -O3 -march=native -static $B/*.o -o $E || exit 1; fi; echo built
