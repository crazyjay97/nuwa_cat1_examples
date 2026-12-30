#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
board=gccout/.nuwa/badge1698
test -f "$board/paint.c" || { echo 'Run nuwa cat1 build first.' >&2; exit 1; }
python3 - <<'PY'
from pathlib import Path
import struct
pixels = struct.unpack('<129600H', Path('assets/sky.rgb565').read_bytes())
with open('gccout/sky.h','w') as f:
    print('static const uint16_t sky[] = {',file=f)
    for i in range(0,len(pixels),32):
        print(','.join(map(str,pixels[i:i+32]))+',',file=f)
    print('};',file=f)
PY
"${NUWA_ZIG:-zig}" cc -target wasm32-freestanding -Oz -nostdlib -Wl,--no-entry \
    -I"$board" -Igccout -Isrc tools/preview.c src/stack.c src/scene.c "$board/paint.c" -o gccout/halo.wasm
mkdir -p preview
python3 - <<'PY'
from pathlib import Path
from base64 import b64encode
data = b64encode(Path('gccout/halo.wasm').read_bytes()).decode()
Path('preview/HaloStack.html').write_text(Path('tools/preview.html').read_text().replace('WASM_DATA',data))
PY
