/**
 * THE LEAF MAP (owner, 2026-11-27: "leaves are actually likely the most common in areas with trees. They tend to be clumpy").
 *
 * One small single-channel texture, shared by every litter material (render/litter-glsl.ts): how many leaves have fallen here,
 * splatted on the CPU from the trees planted round the rider, each by its crown and how much its form drops. It WRAPS: texel i
 * stands for every world square i + k·cells, and only the window round the eye is written, so no material needs a moving
 * uniform. The shader reads it only nearer than LT.near, which the window always covers (size / 2 − move > near).
 *
 * Rebuilt when the eye has moved LM.move metres or the trees change (Vegetation.version): a few hundred small splats, under a
 * millisecond. Nothing per frame.
 */
import { RawTexture } from '@babylonjs/core/Materials/Textures/rawTexture'
import { Texture } from '@babylonjs/core/Materials/Textures/texture'
import { Constants } from '@babylonjs/core/Engines/constants'
import type { Scene } from '@babylonjs/core/scene'
import { crownRadius, formOf, type TreeForm } from '../city/tree-forms.ts'
import type { Planting } from '../city/plantings.ts'

export const LM = {
  /** texels a side, and the metres they cover (so 0.875 m a texel) */
  cells: 128, size: 112,
  /** rebuild once the eye is this far (m) from the last build's centre */
  move: 14,
  /** leaves fall out to reach × the crown's radius, all of it inside core × that */
  reach: 1.35, core: 0.45,
  /** the prevailing wind carries the fall this far downwind, as a share of the radius (x, z) */
  wind: [0.22, 0.12] as [number, number],
  /** the fall stored as white (overlapping crowns add up to it) */
  full: 2,
}

/** how much each form drops, a deciduous street tree 1 (palms almost nothing; evergreens a little all year) */
const FALL: Partial<Record<TreeForm, number>> = {
  plane: 1.1, deciduous: 1, oak: 0.9, flowering: 0.8, plum: 0.7, blossom: 0.7, pear: 0.7, columnar: 0.6, weeping: 0.6,
  eucalyptus: 0.5, '': 0.6, evergreen: 0.35, laurel: 0.3, ficus: 0.25, ficusGiant: 0.35, myrtle: 0.3, olive: 0.25,
  bottlebrush: 0.2, pine: 0.3, cypress: 0.2, canary: 0.06, fan: 0.04, queen: 0.05, spiky: 0.02, windmill: 0.03, treefern: 0.05,
}

interface TreeSource { readonly version: number; readonly trees: readonly Planting[] }

let tex: RawTexture | null = null
const bytes = new Uint8Array(LM.cells * LM.cells)
const acc = new Float32Array(LM.cells * LM.cells)
let at: { x: number; z: number } | null = null
let built = -1

/** the shared texture (all zero until the trees come) */
export function leafTexture(scene: Scene): RawTexture {
  if (tex) return tex
  tex = new RawTexture(bytes, LM.cells, LM.cells, Constants.TEXTUREFORMAT_RED, scene, false, false,
    Texture.BILINEAR_SAMPLINGMODE, Constants.TEXTURETYPE_UNSIGNED_BYTE)
  tex.wrapU = tex.wrapV = Texture.WRAP_ADDRESSMODE
  return tex
}

/** once a frame (game.ts); cheap unless the eye moved or the trees changed */
export function updateLeafMap(eye: { x: number; z: number }, trees: TreeSource): void {
  if (!tex) return
  if (at && built === trees.version && Math.hypot(eye.x - at.x, eye.z - at.z) < LM.move) return
  at = { x: eye.x, z: eye.z }
  built = trees.version
  const s = LM.size / LM.cells, half = LM.size / 2, n = LM.cells
  acc.fill(0)
  for (const t of trees.trees) {
    if (t.y !== undefined) continue   // a deck's trees drop on the deck, not the street under it
    const fall = FALL[formOf(t.form ?? 0)] ?? 0.6
    if (fall <= 0) continue
    const r = crownRadius(t.form, t.height) * LM.reach
    const cx = t.x + LM.wind[0] * r, cz = t.z + LM.wind[1] * r
    if (Math.abs(cx - at.x) > half + r || Math.abs(cz - at.z) > half + r) continue
    for (let gz = Math.floor((cz - r) / s); gz <= Math.floor((cz + r) / s); gz++) {
      const wz = (gz + 0.5) * s
      if (Math.abs(wz - at.z) >= half) continue
      for (let gx = Math.floor((cx - r) / s); gx <= Math.floor((cx + r) / s); gx++) {
        const wx = (gx + 0.5) * s
        if (Math.abs(wx - at.x) >= half) continue
        const d = Math.hypot(wx - cx, wz - cz) / r
        if (d >= 1) continue
        const k = d <= LM.core ? 1 : 1 - (d - LM.core) / (1 - LM.core)
        acc[(((gz % n) + n) % n) * n + (((gx % n) + n) % n)] += fall * k * k * (3 - 2 * k)
      }
    }
  }
  for (let i = 0; i < acc.length; i++) bytes[i] = Math.min(255, Math.round(acc[i] / LM.full * 255))
  tex.update(bytes)
  ;(globalThis as { __leafMap?: unknown }).__leafMap = { at, trees: trees.trees.length, max: Math.max(...bytes) }
}
