#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p dist

em++ -O2 \
  -DXBOX_BACKEND_SDL2 \
  -I../src \
  ../src/main.cpp \
  ../src/engine2d.cpp \
  ../src/audio.cpp \
  ../src/sprites.cpp \
  ../src/data.cpp \
  ../src/map2d.cpp \
  ../src/game2d.cpp \
  -s USE_SDL=2 \
  -s ALLOW_MEMORY_GROWTH=1 \
  --shell-file shell.html \
  -o dist/index.html

echo "Build WebAssembly Xbox Edge completata in xbox/web/dist/index.html"
