#!/bin/bash
# builds bin/coffee.exe; only changed files, four jobs at most
export PATH="$(cd "$(dirname "$0")" && pwd)/../../tools/w64devkit/bin:$PATH"; cd "$(dirname "$0")" || exit 1
FL="-std=c++23 -O3 -march=native -ffast-math -fno-finite-math-only -fopenmp -Wall -Wno-unused-function -Wno-misleading-indentation"
mkdir -p bin; n=0; ch=0; newest=$(ls -t src/*.h | head -1)
for f in src/*.cpp; do o=bin/$(basename "$f" .cpp).o; if [ ! -f "$o" ] || [ "$f" -nt "$o" ] || [ "$newest" -nt "$o" ]; then ch=1; (g++ $FL -c "$f" -o "$o.tmp" && mv "$o.tmp" "$o" || rm -f "$o") & n=$((n+1)); [ $((n%4)) = 0 ] && wait; fi; done; wait
for f in src/*.cpp; do [ -f bin/$(basename "$f" .cpp).o ] || { echo "build failed"; exit 1; }; done
if [ $ch = 1 ] || [ ! -f bin/coffee.exe ]; then g++ $FL -static bin/*.o -o bin/coffee_new.exe -lpsapi && mv -f bin/coffee_new.exe bin/coffee.exe || exit 1; fi
