#!/usr/bin/env python3
"""
KTX2 copies of the facade pages paint.py writes, for the desktop tier (src/render/facade-material.ts `facadeTexUrl`).

    TOKTX=/path/to/toktx python3 tools/facadegen/ktx2.py

Every public/facades/walls/*.png and public/facades/atlas.png gets a .ktx2 sibling; the PNGs stay as the fallback
(phones and ultra, whose texture caps can only shrink an image, and any GPU with no BC7/ASTC/ETC2).

UASTC, not ETC1S: the atlas's 1-px mullions and shopfront lettering are what ETC1S smears, and the alpha is a tint
mask that has to survive. Either way the GPU holds 1 byte a texel (BC7/ASTC 4x4) against 4 for the PNG's RGBA8.

The mips are made here with a 2x2 box, not by toktx: its --wmode wrap is refused by the 4.4.2 build, and a box never
reads across a page edge, so a repeating wall page stays seamless and an atlas cell stays inside its 8 px bleed for
the same levels the GPU's own mips of the PNG did. Linear OETF: the shader reads raw values, as it does the PNG.
"""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'public' / 'facades'
TOKTX = os.environ.get('TOKTX', 'toktx')
# UASTC settings: quality 0-4 (2 = the pack.ts default), RDO lambda (higher = smaller file, softer), zstd level
UASTC_QUALITY = 2
RDO_LAMBDA = 1.0
ZSTD = 18


def mips(img: Image.Image) -> list[Image.Image]:
    out = [img]
    while max(out[-1].size) > 1:
        w, h = out[-1].size
        out.append(out[-1].resize((max(1, w // 2), max(1, h // 2)), Image.BOX))
    return out


def encode(png: Path) -> None:
    img = Image.open(png).convert('RGBA')
    with tempfile.TemporaryDirectory() as tmp:
        levels = []
        for i, m in enumerate(mips(img)):
            p = Path(tmp) / f'{i}.png'
            m.save(p)
            levels.append(str(p))
        out = png.with_suffix('.ktx2')
        args = [TOKTX, '--t2', '--mipmap', '--encode', 'uastc', '--uastc_quality', str(UASTC_QUALITY),
                '--uastc_rdo_l', str(RDO_LAMBDA), '--zcmp', str(ZSTD), '--assign_oetf', 'linear', str(out), *levels]
        r = subprocess.run(args, capture_output=True, text=True)
        if r.returncode != 0:
            sys.exit(f'toktx failed on {png.name}: {r.stderr.strip().splitlines()[:3]}')
    print(f'  {out.relative_to(OUT)}  {png.stat().st_size // 1024} KB png -> {out.stat().st_size // 1024} KB ktx2')


def main() -> int:
    for png in sorted((OUT / 'walls').glob('*.png')) + [OUT / 'atlas.png']:
        encode(png)
    return 0


if __name__ == '__main__':
    sys.exit(main())
