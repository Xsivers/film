#!/bin/bash
# bash render.sh <from> <to> <width> <height> <quality> <out folder>   writes f0000.png ..., skips what exists
D="$(cd "$(dirname "$0")" && pwd)"; bash "$D/build.sh" || exit 1
"$D/bin/coffee.exe" "$@"
