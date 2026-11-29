/**
 * Which file a facade page loads: the KTX2 copy (tools/facadegen/ktx2.py) or the PNG it was made from.
 *
 * KTX2 stays block-compressed on the GPU — 1 byte a texel as BC7 or ASTC against the PNG's 4 as RGBA8 — so the 2048×5376
 * atlas is ~15 MB instead of ~59 with mips, and each wall page 0.35 MB instead of 1.4. It is also a smaller download.
 *
 * But a compressed texture cannot be shrunk as it uploads, and that shrinking is how render/texture-cap.ts holds the
 * phone and ultra tiers to their facade caps (src/tier.ts `textureCaps`). So a KTX2 file is used only when its largest
 * side already fits the tier's facade cap; otherwise the PNG loads and the cap shrinks it as before. And only when the
 * GPU reads BC7 or ASTC: without them Babylon transcodes UASTC to plain RGBA8, which is no saving at all.
 *
 * `?facadektx=0` forces the PNGs, `?facadektx=1` the KTX2 files regardless of cap (for A/B shots).
 */
import type { Engine } from '@babylonjs/core/Engines/engine'
import './ktx2.ts'
import { TIERS, type Tier } from '../tier.ts'

/** the largest side of each KTX2 file as ktx2.py writes it (walls/<style>.ktx2 and -far; atlas.ktx2) */
export const KTX2_SIDE = { wall: 512, atlas: 5376 }

/**
 * OFF until the .ktx2 files are imported into the assetmgr bucket and published (assetmgr-import.ts only takes .png
 * today): the facades come from the bucket, so turning this on before then 404s every desktop facade. Flip to true
 * once they are live. `?facadektx=1` still forces them for local A/B.
 */
export const FACADE_KTX2_DEFAULT = false
const FORCE = typeof location !== 'undefined' ? new URLSearchParams(location.search).get('facadektx') ?? (FACADE_KTX2_DEFAULT ? null : '0') : null
let cap = 0 // the tier's facade cap; 0 = none

/** game.ts, before any facade material is made */
export function setFacadeTier(tier: Tier): void {
  cap = TIERS[tier].textureCaps.find((r) => r.match.test('/facades/walls/x.png'))?.max ?? 0
}

/** `name` without extension, under the facades base: 'walls/brick', 'atlas' */
export function facadeTexUrl(engine: Engine, base: string, name: string): string {
  const caps = engine.getCaps() as { bptc?: unknown; astc?: unknown; maxTextureSize: number }
  const side = name === 'atlas' ? KTX2_SIDE.atlas : KTX2_SIDE.wall
  const ktx = FORCE === '1' || (FORCE !== '0' && !!(caps.bptc || caps.astc) && side <= caps.maxTextureSize && (cap <= 0 || side <= cap))
  return `${base}${name}.${ktx ? 'ktx2' : 'png'}`
}
