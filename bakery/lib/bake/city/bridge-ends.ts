/**
 * Lays the ground round the ends of road bridges by the river: street level, then a bank. Changes the fine ground and the tiles that
 * ship it.
 *
 * Takes: streetRegion, kept, areas, fx0, fz0, fcols, frows, wetIndex, fineGround, datumRaw, blockTiles, fineTiles.
 */
import { unpackPoints } from '../../../../src/city/package.ts'
import { TILE } from '../../../../src/city/tiles.ts'
import { waterLookup } from '../../../../src/render/watermask.ts'
import { sampleGridF } from '../relief.ts'
import { area } from '../rings.ts'
import { FINE_STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec } = given
  /*
   * THE BRIDGE ENDS ARE LAID, NOT MEASURED (owner, 2026-11-06: "maybe we totally ignore the measured terrain near bridges and just
   * make a fake gentle slope to the water. then the bridge renderer can build on top of that"). Round every road bridge's end on land
   * near the water, out to BE_R and blended into the survey over BE_FADE more, the ground is the end's street level — the upper
   * quartile of the survey in a ring just outside — falling at BE_SLOPE to BE_ABOVE over the river at its edge. The streets round the
   * end level from it, the deck lands on it, and the lower quays (above, the quay detail) still cut their shelf through it.
   */
  if (spec.region === 'paris' && s.streetRegion.riverLevel !== undefined) {
    const riverY = s.streetRegion.riverLevel - s.datumRaw
    const BE_R = 50, BE_FADE = 25, BE_SLOPE = 1, BE_ABOVE = 0.6, BE_NEAR_WATER = 80, BE_SEEK = 60
    const gAt = (x: number, z: number): number => sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, x, z)
    const wetAt = (x: number, z: number): boolean => s.wetIndex(x, z) !== null
    /*
     * …the RIVER, not any water (PARIS_BUGS.md #326, 2026-11-22): `riverY` is the Seine's level, so an end beside a lake or a canal
     * was laid down to it — Lac Daumesnil's island bridge sat in a dry gorge 19 m under the lidar and its own lake, the Canal de
     * l'Ourcq's bridges 23 m (water at 52 m NGF, the Seine at 27). "Near" and the distance to the water count only the rings that
     * take the Seine's level (`a.river`, 8000 m² and more: the same test as the water levels below); every other water stays
     * out of the laying, and its bridges keep the survey's ground.
     */
    const riverIndex = waterLookup(s.areas.filter((a) => a.kind === 'water' && a.river && Math.abs(area(unpackPoints(a.ring))) >= 8000).map((a) => {
      const ring = unpackPoints(a.ring)
      let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
      for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
      return { ring, holes: (a.holes ?? []).map(unpackPoints), x0, x1, z0, z1, level: 0 }
    }))
    const riverAt = (x: number, z: number): boolean => riverIndex(x, z) !== null
    const roadAt = new Set<number>()
    for (const e of s.kept) if (!e.bridge && !e.foot && !e.tunnel) { roadAt.add(e.a); roadAt.add(e.b) }
    const ends: { x: number; z: number }[] = []
    for (const e of s.kept) {
      if (!e.bridge || e.foot || e.tunnel) continue
      const p = e.points
      for (const [n, x, z] of [[e.a, p[0], p[1]], [e.b, p[p.length - 2], p[p.length - 1]]] as const) {
        if (!roadAt.has(n) || wetAt(x, z) || ends.some((q) => Math.hypot(q.x - x, q.z - z) < 20)) continue
        let near = false
        for (let k = 0; k < 16 && !near; k++) for (let r = 10; r <= BE_NEAR_WATER && !near; r += 10) near = riverAt(x + Math.cos(k * Math.PI / 8) * r, z + Math.sin(k * Math.PI / 8) * r)
        if (near) ends.push({ x, z })
      }
    }
    let posts = 0
    for (const c of ends) {
      const ring: number[] = []
      for (let k = 0; k < 24; k++) for (const r of [BE_R, BE_R + 10, BE_R + 20, BE_R + 30]) {
        const x = c.x + Math.cos(k * Math.PI / 12) * r, z = c.z + Math.sin(k * Math.PI / 12) * r
        if (!wetAt(x, z)) ring.push(gAt(x, z))
      }
      if (ring.length < 12) continue
      ring.sort((a, b) => a - b)
      const level = ring[Math.floor(ring.length * 0.75)]
      const R = BE_R + BE_FADE
      const c0 = Math.max(0, Math.floor((c.x - R - s.fx0) / FINE_STEP)), c1 = Math.min(s.fcols - 1, Math.ceil((c.x + R - s.fx0) / FINE_STEP))
      const r0 = Math.max(0, Math.floor((c.z - R - s.fz0) / FINE_STEP)), r1 = Math.min(s.frows - 1, Math.ceil((c.z + R - s.fz0) / FINE_STEP))
      for (let rr = r0; rr <= r1; rr++) for (let cc = c0; cc <= c1; cc++) {
        const x = s.fx0 + cc * FINE_STEP, z = s.fz0 + rr * FINE_STEP, d = Math.hypot(x - c.x, z - c.z)
        if (d > R || wetAt(x, z)) continue
        let dw = BE_SEEK
        for (let k = 0; k < 16; k++) for (let r = 2; r < dw; r += 2) if (riverAt(x + Math.cos(k * Math.PI / 8) * r, z + Math.sin(k * Math.PI / 8) * r)) { dw = r; break }
        const laid = Math.min(level, riverY + BE_ABOVE + dw * BE_SLOPE)
        const w = Math.min(1, (R - d) / BE_FADE), i = rr * s.fcols + cc
        s.fineGround[i] = s.fineGround[i] + (laid - s.fineGround[i]) * w
        posts++
      }
      for (const [dx, dz] of [[0, 0], [R, 0], [-R, 0], [0, R], [0, -R]]) {
        const k = `${Math.floor((c.x + dx) / TILE)},${Math.floor((c.z + dz) / TILE)}`
        if (s.blockTiles.some(([tx, tz]) => `${tx},${tz}` === k)) s.fineTiles.add(k)
      }
    }
    console.log(`  bridge ends laid: ${ends.length} road bridge ends by the water, ${posts} fine posts set to their street level and a ${BE_SLOPE * 100}% bank`)
  }
}
