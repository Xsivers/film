#!/usr/bin/env bash
# One command for any part of the film: bash render.sh <from> <to> <width> <height> <quality> <out folder>
# quality: draft | test | look | final. Finished frames are skipped, so it continues after a stop.
cd "$(dirname "$0")" && exec node src/render.mjs "$@"
