/**
 * Takes the buildings off the survey (an opening of the ground), but not over water. Its two grids are the ground that all later
 * passes change.
 *
 * Takes: areas, tx0, tz0, cols, rows, fx0, fz0, fcols, frows, heights, fine.
 * Leaves: inRing, wetMask, wetIndex, fineWet, ground, fineGround.
 */
import { unpackPoints } from '../../../../src/city/package.ts'
import { waterLookup } from '../../../../src/render/watermask.ts'
import { bareEarth, bareEarthF } from '../relief.ts'
import { FINE_STEP, STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  // everything is relative to where the rider starts, so the numbers stay small and the HUD reads sensibly
  /**
   * Bare earth, not rooftops.
   *
   * The terrain tiles are a SURFACE model: in a dense city a 30 m pixel over a block of six-storey
   * buildings reads several metres higher than the pixel over the street beside it. The Marais, which is
   * flat, came out with ±12 m of jitter at block scale. The rider follows the streets (the low pixels) and
   * the ground between them followed the grid (the high ones), so in places the grass in a courtyard stood
   * five metres above the rider's eye — and the camera, looking up at the underside of it, saw a green
   * ceiling where the sky should be. No sun, no clouds, the whole scene dark.
   *
   * An OPENING removes it: the minimum over ~60 m takes every block down to the level of the streets around
   * it, the maximum over the same distance puts real slopes back where it had eroded them, and a blur takes
   * off the steps. Anything the size of a building goes; anything the size of a hill — Nob Hill is half a
   * kilometre across — survives.
   */
  /*
   * …over LAND. Water samples are left out of the minimum: the river, a basin or a lock is metres below its
   * quays, and the 60 m minimum dragged every street along the water down to it — so the bake ramped the
   * streets round the Pont Morland up 3–4 m to their own bridge, over a place painted at the foot of the ramps
   * (BUGS.md #31). The water keeps its own level (its lowest bank less the region's drop).
   */
  const wetRings = s.areas.filter((a) => a.kind === 'water').map((a) => ({ ring: a.ring, holes: a.holes ?? [] }))
  s.inRing = (r: number[], x: number, z: number): boolean => {
    let o = false
    for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) {
      if ((r[i + 1] > z) !== (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o
    }
    return o
  }
  s.wetMask = []
  for (let r = 0; r < s.rows; r++) {
    for (let c = 0; c < s.cols; c++) {
      const x = s.tx0 + c * STEP
      const z = s.tz0 + r * STEP
      s.wetMask.push(wetRings.some((w) => s.inRing(w.ring, x, z) && !w.holes.some((h) => s.inRing(h, x, z))))
    }
  }
  /*
   * The same mask on the fine grid, through the INDEX rather than a linear scan. The loop above is 2.6 M
   * samples against 49 rings; the fine grid is 14 M, and San Francisco's bay ring is ~2 600 points whose
   * bounding box covers the whole city, so nothing rejects it — that is BUGS.md #179's ten-billion-edge-test
   * disaster, relocated from the browser into the bake. `waterLookup` is the exact index that fixed it
   * there (verified: 4 005 327 probes, zero differing answers, 81x faster), so it is reused here rather
   * than written again.
   */
  s.wetIndex = waterLookup(wetRings.map((w) => {
    const ring = unpackPoints(w.ring)
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    return { ring, holes: w.holes.map(unpackPoints), x0, x1, z0, z1, level: 0 }
  }))
  s.fineWet = new Uint8Array(s.fine.length)
  for (let r = 0; r < s.frows; r++) {
    for (let c = 0; c < s.fcols; c++) {
      s.fineWet[r * s.fcols + c] = s.wetIndex(s.fx0 + c * FINE_STEP, s.fz0 + r * FINE_STEP) === null ? 0 : 1
    }
  }
  s.ground = bareEarth(s.heights, s.cols, s.rows, 3, s.wetMask)
  /*
   * The opening is a PHYSICAL 60 m, not three cells: it exists to take a block of buildings down to the
   * level of the streets round it (a surface model reads rooftops), and a building is the size it is
   * whatever the grid step. At `FINE_STEP` 4 that is a radius of 15, not 3 — and getting this wrong would
   * have been silent, since a 12 m opening still looks like an opening.
   *
   * MEASURED cost of keeping it (Golden Gate Park transect, high-pass relief below 120 m, all at 4 m
   * spacing): raw zoom-15 detail is 1.182 m; the 60 m opening leaves 0.808 m; a 24 m opening would leave
   * 0.974 m and none at all 1.116 m. Today's pipeline leaves 0.572 m, so this is still a 1.41x gain, but
   * the opening is eating about a third of what zoom 15 buys. Shrinking it is NOT free — a 24 m kernel
   * cannot take the top off a 40 m city block, which is the green-ceiling bug this was written for — so it
   * stays at 60 m until it can be made conditional on there being buildings there at all.
   */
  s.fineGround = bareEarthF(s.fine, s.fcols, s.frows, Math.round(60 / FINE_STEP), s.fineWet)
}
