#!/bin/sh
set -eu
cd "$(dirname "$0")"
: "${ZIG:=zig}"
: "${BUILD:=../work}"
: "${DEPS:=node_modules}"
mkdir -p "$BUILD"
export ZIG_GLOBAL_CACHE_DIR="$BUILD/zig-cache"
"$ZIG" c++ bridge.cpp -std=c++17 -target wasm32-freestanding -O3 -s -fno-exceptions -fno-rtti -nostdlib -Wl,--no-entry -Wl,--export-dynamic -rdynamic -o "$BUILD/round.wasm"
NODE_PATH="$DEPS" "$DEPS/.bin/esbuild" game.js --bundle --minify --outfile="$BUILD/game.js"
python3 - "$BUILD" "$DEPS" <<'PY'
from pathlib import Path
import base64,sys
build,deps=map(Path,sys.argv[1:])
script=(build/'game.js').read_text().replace('__ROUND__',base64.b64encode((build/'round.wasm').read_bytes()).decode())
script='\n'.join(line.rstrip(' \t') for line in script.split('\n'))
license=(deps/'three/LICENSE').read_text()
Path('../Basa.html').write_text(Path('index.html').read_text().replace('<!--GAME-->','<!--'+license+'-->\n<script>'+script.replace('</script','<\\/script')+'</script>'))
PY
