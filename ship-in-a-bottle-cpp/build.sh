#!/bin/bash
# build.sh - compiles the renderer (at most 4 jobs)
export PATH="$(cd "$(dirname "$0")" && pwd)/../../tools/w64devkit/bin:$PATH"
cd "$(dirname "$0")" || exit 1; mkdir -p obj bin
FL="-std=c++23 -O3 -march=native -fopenmp -fno-math-errno -fno-trapping-math -Wall -Wno-misleading-indentation -Wno-unused-function -Wno-parentheses"
pids=(); fail=0
for f in main render model_cabin model_ship sea_setup; do
  if [ ! -f obj/$f.o ] || [ -n "$(find src -name $f.cpp -newer obj/$f.o)" ] || [ -n "$(find src -name '*.h' -newer obj/$f.o)" ]; then
    g++ $FL -c src/$f.cpp -o obj/$f.o 2> obj/$f.log & pids+=($!)
    while [ $(jobs -r | wc -l) -ge 4 ]; do sleep 0.2; done
  fi
done
for p in "${pids[@]}"; do wait $p || fail=1; done
grep -h -E "error|warning" obj/*.log | head -${1:-30}
[ $fail = 0 ] || exit 1
OUT=bin/ship.exe; [ -n "$EXE" ] && OUT=bin/$EXE
g++ -static -fopenmp obj/main.o obj/render.o obj/model_cabin.o obj/model_ship.o obj/sea_setup.o -o $OUT -lpsapi && echo built $OUT
