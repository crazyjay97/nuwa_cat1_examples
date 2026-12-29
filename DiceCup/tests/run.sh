#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
board=gccout/.nuwa/badge1698
if [ ! -f "$board/paint.c" ]; then
    echo 'Run nuwa cat1 build first to generate the board files.' >&2
    exit 1
fi
cc -std=c99 -O1 -Wall -Wextra -Werror -I"$board" -Isrc \
    tests/main.c tests/game_test.c tests/shake_test.c tests/flight_test.c \
    src/game.c src/shake.c src/display.c src/flight.c "$board/paint.c" -o gccout/play
if [ "$#" = 0 ]; then
    gccout/play
    exit
fi
[ "$1" = --preview ] || exit 2
mkdir -p preview
(cd gccout && ./play --save)
for n in 01 05 12; do
    ffmpeg -v error -y -i "gccout/dice-$n.ppm" -frames:v 1 "preview/dice-$n.png"
done
gccout/play --movie | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 360x360 -r 40 -i pipe:0 \
    -an -c:v libx264 -pix_fmt yuv420p -crf 16 gccout/demo.mp4
ffmpeg -v error -y -i gccout/demo.mp4 -f s16le -ar 16000 -ac 1 -i gccout/demo.pcm \
    -c:v copy -c:a aac \
    -movflags +faststart preview/dicecup.mp4
