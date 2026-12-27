#!/bin/bash
# bash render.sh <from> <to> <width> <height> <quality: pre | test | draft | final> <out folder>
# Готовые кадры пропускаются: рендер можно остановить и запустить снова той же командой.
[ $# -eq 6 ] || { sed -n 2,3p "$0"; exit 1; }
mkdir -p "$6" && out=$(cd "$6" && { pwd -W 2>/dev/null || pwd; }) && [ -n "$out" ] || exit 1
cd "$(dirname "$0")" || exit 1; mkdir -p cache
[ -f film.exe ] || bash build.sh || exit 1
exec ./film.exe "$1" "$2" "$3" "$4" "$5" "$out"
