#!/bin/bash
# The web version from this checkout, whole: bash port/tools/web-version.sh [OUT]      (default port/build/web-version). Uploads nothing.
# The program is compiled on builder.internal, where tex-pack.py packs the pictures too; SKIP_PROGRAM=1 takes the one that is there.
# Then: node port/engine/tools/web-start.mjs --dir=OUT (both cities ride?); by hand: node port/web-site/serve.mjs --dir=OUT. The credits page: tools/credits-page.py.
set -eo pipefail; cd "$(dirname "$0")/../.."; OUT=${1:-port/build/web-version}
python3 port/tools/files.py check; python3 port/tools/files.py start --check >/dev/null
python3 port/tools/postbake.py --check $(python3 port/tools/postbake/city_list.py --ids)
[ -n "$SKIP_PROGRAM" ] || bash port/engine/tools/build-web-far.sh
python3 port/engine/tools/bake_shaders.py --slang glsl300es | tail -1; python3 port/engine/tools/lite_shaders.py | tail -1
python3 port/engine/tools/web-index.py; python3 port/engine/tools/tex-pack.py . | tail -1
[ -f port/build/texweb/astc/surf64ccccc.tex ] || bash port/engine/tools/surf-pack.sh
python3 port/tools/web-pack.py "$OUT"
