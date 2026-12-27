#!/bin/bash
# bash render.sh <from> <to> <width> <height> <test | draft | final> <out folder>
# Готовые кадры пропускаются. Один раз перед первым рендером: bash render.sh prepare (лепит людей и снимает толпу, около 11 минут)
D="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$D/cache"
if [ "$1" = prepare ]; then
  python "$D/src/blend.py" -P "$D/src/people.py" && python "$D/src/blend.py" -P "$D/src/hero.py" && python "$D/src/blend.py" -P "$D/src/bake.py" -- 96; exit
fi
[ $# -eq 6 ] || { sed -n 2,3p "$0"; exit 1; }
mkdir -p "$6" && out=$(cd "$6" && { pwd -W 2>/dev/null || pwd; }) && [ -n "$out" ] || exit 1
ANYWHERE=1 exec python "$D/src/drive.py" "$1" "$2" "$3" "$4" "$5" "$out"
