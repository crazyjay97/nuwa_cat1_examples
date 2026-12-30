#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
board=gccout/.nuwa/badge1698
test -f "$board/paint.c" || { echo 'Run nuwa cat1 build first.' >&2; exit 1; }
"${NUWA_ZIG:-zig}" cc -target wasm32-freestanding -Oz -nostdlib -Wl,--no-entry \
    -I"$board" -Isrc tools/browser.c src/pond.c src/effects.c src/scene.c "$board/paint.c" \
    -o gccout/pond.wasm
mkdir -p preview
python3 - <<'PY'
from pathlib import Path
from base64 import b64encode
data = b64encode(Path('gccout/pond.wasm').read_bytes()).decode()
Path('preview/PondHop.html').write_text(Path('tools/preview.html').read_text().replace('WASM_DATA',data))
PY
