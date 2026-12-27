#!/bin/bash
# render.sh <from> <to> <width> <height> <quality> <out folder>
# quality: blocks (simple shapes) | look | draft | key | final ; frames that already exist are skipped.
# Threads come from THREADS.txt before every frame; the line in runs.csv and <out folder>/frames.csv are written by the program.
[ $# -eq 6 ] || { sed -n '2,4p' "$0"; exit 1; }
mkdir -p "$6" && out=$(cd "$6" && { pwd -W 2>/dev/null || pwd; }) && [ -n "$out" ] || exit 1
cd "$(dirname "$0")" || exit 1
[ -x bin/ship.exe ] || bash build.sh || exit 1
mkdir -p "$out"
exec ./bin/ship.exe "$1" "$2" "$3" "$4" "$5" "$out"
