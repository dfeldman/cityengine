#!/usr/bin/env bash
# Puts Trellis2 (photo -> 3D mesh) and the cut-out tool on a fresh Ubuntu 22.04 / 24.04 with an NVIDIA driver. Public sources only; needs no key, token, password or account.
#   bash setup.sh [folder]        default folder ~/photo3d; about 20 GB on disk, 10 to 20 minutes; run again to repair (what is there is kept)
#   QUANT=Q8_0 bash setup.sh      finer weights for a card with 16 GB or more (default Q5_K_M: what ml1 uses)
# Sources: github.com/lightningpixel/modly-trellis2-gguf-extension (fixed commit), huggingface.co/Aero-Ex/Trellis2-GGUF (MIT, fixed revision), pytorch.org, pozzettiandrea.github.io/cuda-wheels, astral.sh/uv (Python 3.11)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd); B=${1:-$HOME/photo3d}; QUANT=${QUANT:-Q5_K_M}
EXT_COMMIT=db287c0c37241c354bb4addf2ca5f53ba0d866f3; HF_REV=ae55fb267a84194fa10d6d8558cef04b82fd1987
mkdir -p "$B"/{in,cut,raw,clean,paint,models}
command -v nvidia-smi >/dev/null || { echo "no NVIDIA driver here"; exit 1; }
FREE=$(df -Pk "$B" | awk 'NR==2{print int($4/1048576)}'); [ "$FREE" -ge 30 ] || { echo "only $FREE GB free, 30 needed"; exit 1; }
SUDO=; [ "$(id -u)" = 0 ] || SUDO=sudo
$SUDO apt-get update -qq; $SUDO env DEBIAN_FRONTEND=noninteractive apt-get install -y -qq git curl ca-certificates rsync unzip build-essential libgl1 libglib2.0-0 libgomp1 libxrender1 libopengl0 >/dev/null
export UV_INSTALL_DIR="$B/uv" UV_PYTHON_INSTALL_DIR="$B/python" UV_NO_MODIFY_PATH=1 HF_HUB_DISABLE_TELEMETRY=1
[ -x "$B/uv/uv" ] || curl -LsSf https://astral.sh/uv/install.sh | sh
"$B/uv/uv" python install 3.11; PY=$("$B/uv/uv" python find --managed-python 3.11)
[ -d "$B/ext/.git" ] || git clone -q https://github.com/lightningpixel/modly-trellis2-gguf-extension "$B/ext"
git -C "$B/ext" fetch -q origin "$EXT_COMMIT" || true; git -C "$B/ext" checkout -q "$EXT_COMMIT"
SM=$(nvidia-smi --query-gpu=compute_cap --format=csv,noheader | head -1 | tr -d '. '); echo "card: $(nvidia-smi --query-gpu=name,memory.total --format=csv,noheader | head -1), compute $SM"
"$PY" "$B/ext/setup.py" "$PY" "$B/ext" "$SM"
V="$B/ext/venv/bin"; "$V/pip" install -q 'rembg[cpu]' scipy scikit-image fast-simplification
cp "$HERE"/batch.py "$HERE"/cutg.py "$B"/
QUANT=$QUANT HF_REV=$HF_REV B=$B "$V/python" - <<'P'
import json, os
from huggingface_hub import snapshot_download
B, q = os.environ['B'], os.environ['QUANT']
for n in json.load(open(f'{B}/ext/manifest.json'))['nodes']:
    if not n.get('hf_repo'): continue
    pre = list(n.get('hf_include_prefixes') or [])
    for o in (n.get('weight_variants') or {}).get('options', []):
        if o['id'] in (q, 'Q5_K_M'):   # Q5 always: the generator opens with it pre += o['include_prefixes']
    print('weights for', n['id'], '...', flush=True)
    snapshot_download(n['hf_repo'], revision=os.environ['HF_REV'], local_dir=f"{B}/models/{n['id']}", allow_patterns=[p + '*' for p in pre], token=False)
P
echo "QUANT=$QUANT" > "$B/settings"
"$V/python" "$B/batch.py" --check && echo "SETUPDONE $B"
