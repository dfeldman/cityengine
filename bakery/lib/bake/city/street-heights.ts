/**
 * Gives the streets their first heights: cut into short pieces, level across their width, smooth along it. Tunnel mouths are held to
 * the ground.
 *
 * Takes: kept, fx0, fz0, fcols, frows, structMask, groundFine.
 * Leaves: underground.
 */
import { type PackedEdge, packPoints, unpackPoints } from '../../../../src/city/package.ts'
import { STRUCT_MOUTH_CLASS } from '../relief.ts'
import { FINE_STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  /*
   * Street heights come from the SAME grid, not from the tiles directly. Two samplings of one noisy
   * source disagree by exactly the amount of noise; one sampling cannot disagree with itself, so the rider
   * and the ground they ride on now agree by construction.
   */
  /*
   * Every street gets a point at least every 8 m first. A street's height is read between its points in a
   * straight line; on Nob Hill a block is one 100 m segment, and the chord across a convex hill runs metres
   * under the ground — the rider rode inside the hill, and the road markings, which follow the ground, were
   * drawn on top of them.
   */
  /*
   * TUNNEL MOUTHS (the Stockton Tunnel, 2026-09-29): nodes where a way goes underground. A street running into one
   * is in a CUT — the one place "a fill, never a cut" below is wrong: levelled to the highest ground across its
   * corridor, lower Stockton climbed the side of its own cutting to 2.6 m under Bush Street, which crosses over the
   * mouth. So a street's last 30 m to a mouth follow the ground along its centre line, easing into the level
   * street beyond; and a tunnel's own heights (the hill above it) never raise the node where it meets the street.
   */
  s.underground = (e: PackedEdge): boolean => !!e.tunnel || (e.layer ?? 0) < 0
  const mouthNodes = new Set<number>()
  {
    const kinds = new Map<number, number>()
    for (const e of s.kept) for (const n of [e.a, e.b]) kinds.set(n, (kinds.get(n) ?? 0) | (s.underground(e) ? 1 : 2))
    for (const [n, k] of kinds) if (k === 3) mouthNodes.add(n)
  }
  const CUT = 30
  for (const e of s.kept) {
    const src = unpackPoints(e.points)
    const dense: { x: number; z: number }[] = [src[0]]
    for (let i = 1; i < src.length; i++) {
      const L = Math.hypot(src[i].x - src[i - 1].x, src[i].z - src[i - 1].z)
      const n = Math.max(1, Math.ceil(L / 8))
      for (let k = 1; k <= n; k++) {
        dense.push({ x: src[i - 1].x + ((src[i].x - src[i - 1].x) * k) / n, z: src[i - 1].z + ((src[i].z - src[i - 1].z) * k) / n })
      }
    }
    e.points = packPoints(dense)
    const pts = unpackPoints(e.points)
    /*
     * LEVEL across its width (BUGS.md #38): a street is flat from kerb to kerb, however the hillside falls
     * across it — the elevation data never has the cut or the fill a real road sits on, and draped, every
     * street along a slope was tipped towards the downhill side (the quais above the Seine, all of San
     * Francisco). Its height at each point is the HIGHEST ground across its corridor, pavements included:
     * a fill, never a cut, so the road stands at or above the ground on both sides and nothing the terrain
     * hides (the ground occluder, just under the raw surface) can hide it. The renderer draws the downhill side's
     * retaining wall (render/city.ts `retainingWalls`).
     */
    const half = e.foot ? e.width / 2 : e.width / 2 + Math.max(e.walk, 0.6)
    /*
     * From the FINE grid where it reaches, because the ground the street is drawn on is now the fine grid:
     * a street levelled from the 20 m grid would sit up to a metre off the ground beside it, and the whole
     * point of the corridor maximum is that the road is a FILL and never a cut.
     */
    const centre = pts.map((p) => s.groundFine(p.x, p.z))
    const inApproach = (x: number, z: number): boolean => {
      if (!s.structMask) return false
      const c = Math.round((x - s.fx0) / FINE_STEP), r = Math.round((z - s.fz0) / FINE_STEP)
      return c >= 0 && r >= 0 && c < s.fcols && r < s.frows && s.structMask[r * s.fcols + c] === STRUCT_MOUTH_CLASS
    }
    const raw = pts.map((p, i) => {
      const a = pts[Math.max(0, i - 1)]
      const b = pts[Math.min(pts.length - 1, i + 1)]
      const l = Math.hypot(b.x - a.x, b.z - a.z) || 1
      const nx = -(b.z - a.z) / l
      const nz = (b.x - a.x) / l
      let h = centre[i]
      // (into a tunnel's mouth: its centre line — the corridor's highest is the trench's side and the ground over the tunnel, 2026-11-06)
      if (inApproach(p.x, p.z)) return h
      for (const o of [-half, -half / 2, half / 2, half]) h = Math.max(h, s.groundFine(p.x + nx * o, p.z + nz * o))
      return h
    })
    /*
     * ---- and then SMOOTHED along its length (BUGS.md #206d).
     *
     * The corridor statistic is a MAXIMUM, and a maximum can only rise as the sampling gets finer — by a
     * different amount at each point, because what it seizes on (a kerb, a tree mound, a berm, the lip of a
     * path) is in a different place at each point. At 20 m that noise was averaged away by the source; at
     * 4 m from lidar-derived 3DEP it is real and it is sharp, and it would put a ripple into a street that
     * is smooth today. California Street downhill at speed is how this game is judged.
     *
     * A [1,2,1] pass over points that are at most 8 m apart is a ~16 m window — shorter than anything a
     * rider reads as a gradient (the ride model's own window is 20 m either side) and long enough to take
     * out point-to-point chatter. Then the maximum against the CENTRELINE is restored, so smoothing can
     * never turn the fill into a cut: the road still stands at or above the real ground under itself, and
     * the downhill side gets its retaining wall as before.
     */
    const smooth = raw.map((v, i) => {
      const a = raw[Math.max(0, i - 1)]
      const b = raw[Math.min(raw.length - 1, i + 1)]
      return Math.max((a + 2 * v + b) / 4, centre[i])
    })
    // into a tunnel mouth: the centre line's ground at the mouth, easing to the levelled street 30 m out
    if (!s.underground(e) && (mouthNodes.has(e.a) || mouthNodes.has(e.b))) {
      const cum = [0]
      for (let i = 1; i < pts.length; i++) cum.push(cum[i - 1] + Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z))
      const L = cum[cum.length - 1]
      for (let i = 0; i < pts.length; i++) {
        const d = Math.min(mouthNodes.has(e.a) ? cum[i] : Infinity, mouthNodes.has(e.b) ? L - cum[i] : Infinity)
        if (d < CUT) smooth[i] = centre[i] + (smooth[i] - centre[i]) * (d / CUT)
      }
    }
    e.heights = smooth
  }
}
