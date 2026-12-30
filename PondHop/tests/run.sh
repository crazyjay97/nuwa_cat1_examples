#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
board=gccout/.nuwa/badge1698
test -f "$board/paint.c" || { echo 'Run nuwa cat1 build first.' >&2; exit 1; }
cc -std=c99 -O2 -Wall -Wextra -Werror -I"$board" -Isrc tests/play.c \
    src/pond.c src/effects.c src/scene.c "$board/paint.c" -o gccout/test
gccout/test
if [ "${1:-}" = --preview ]; then
    mkdir -p preview
    for f in intro title charge air hit water end; do
        ffmpeg -v error -y -i "gccout/$f.ppm" -frames:v 1 "preview/$f.png"
    done
    gccout/test --movie | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 360x360 -r 40 -i pipe:0 \
        -an -c:v libx264 -pix_fmt yuv420p -crf 15 gccout/demo.mp4
    ffmpeg -v error -y -i gccout/demo.mp4 -f s16le -ar 16000 -ac 1 -i gccout/demo.pcm \
        -c:v copy -c:a aac -movflags +faststart preview/PondHop.mp4
fi
cc -std=c99 -O2 -Wall -Wextra -Werror -Itests/fakes -I"$board" -Isrc tests/board.c \
    src/pond.c src/scene.c "$board/paint.c" -o gccout/board-test
gccout/board-test
gccout/board-test --timeout
gccout/board-test --volume
echo 'PASS: volume, startup, timeout, input, timer wrap, speaker events, idle display and saved record.'
