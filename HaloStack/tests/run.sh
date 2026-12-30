#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
board=gccout/.nuwa/badge1698
test -f "$board/paint.c" || { echo 'Run nuwa cat1 build first.' >&2; exit 1; }
cc -std=c99 -O2 -Wall -Wextra -Werror -I"$board" -Isrc tests/play.c \
    src/stack.c src/scene.c "$board/paint.c" -o gccout/test
gccout/test
if [ "${1:-}" = --preview ]; then
    mkdir -p preview
    for frame in title start cut play repair end; do
        ffmpeg -v error -y -i "gccout/$frame.ppm" -frames:v 1 "preview/$frame.png"
    done
    gccout/test --movie | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 360x360 -r 40 -i pipe:0 \
        -an -c:v libx264 -pix_fmt yuv420p -crf 15 -movflags +faststart preview/HaloStack.mp4
fi
cc -std=c99 -O2 -Wall -Wextra -Werror -Itests/fakes -I"$board" -Isrc tests/board.c \
    src/stack.c src/scene.c "$board/paint.c" -o gccout/board-test
gccout/board-test
echo 'PASS: touch, hold, quick tap, timer wrap, idle display and record storage.'
