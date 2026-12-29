/**
 * Adds the sea, closed from the pieces of coastline, then the squares paved by hand and the aprons of wharves. The order of the areas
 * is the order they are painted in.
 *
 * Takes: wholeBox, ways, proj, streetRegion, edges, areas.
 */
import { packPoints, unpackPoints } from '../../../../src/city/package.ts'
import { coastlineWater } from '../coastline.ts'
import { ccw } from '../rings.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  // the ocean and the bay (BUGS.md #159): natural=coastline, stitched/clipped/closed against the box -- see
  // coastlineWater's own comment for how
  {
    const { areas: coastAreas, islandsSkipped } = coastlineWater(s.ways, s.wholeBox, s.proj)
    for (const a of coastAreas) s.areas.push({ kind: 'water', sea: true, ...a })
    if (coastAreas.length > 0 || islandsSkipped > 0) {
      console.log(`  ${coastAreas.length} coastline water area(s) from natural=coastline`
        + (islandsSkipped > 0 ? `, ${islandsSkipped} island(s) straddling the box left un-subtracted` : ''))
    }
    /*
     * BUGS.md #159/#161: a warning nobody reads is not a safety net. "1 chain skipped, the rest of the water
     * is built" read like a footnote the first time this shipped, and it was actually a total loss -- the
     * ocean and most of the bay, gone, with three tiny areas left standing in for them. If a city's own
     * `natural=coastline` data exists at all, the built sea has to actually reach toward the edges of the box
     * it was clipped to; a sea that covers only a sliver of the box is exactly the failure mode a skipped
     * chain produces, and it must fail loudly, not log a line that looks like routine bookkeeping.
     */
    if (coastAreas.length > 0) {
      const bx0 = s.proj.toLocal({ lat: s.proj.origin.lat, lon: s.wholeBox.west }).x
      const bx1 = s.proj.toLocal({ lat: s.proj.origin.lat, lon: s.wholeBox.east }).x
      const bz0 = s.proj.toLocal({ lat: s.wholeBox.south, lon: s.proj.origin.lon }).z
      const bz1 = s.proj.toLocal({ lat: s.wholeBox.north, lon: s.proj.origin.lon }).z
      let sx0 = Infinity, sx1 = -Infinity, sz0 = Infinity, sz1 = -Infinity
      for (const a of coastAreas) for (let i = 0; i < a.ring.length; i += 2) {
        sx0 = Math.min(sx0, a.ring[i]); sx1 = Math.max(sx1, a.ring[i])
        sz0 = Math.min(sz0, a.ring[i + 1]); sz1 = Math.max(sz1, a.ring[i + 1])
      }
      const tol = 500 // metres: how close the sea must come to the box edge to count as "reaching" it
      const reachesX = sx0 <= bx0 + tol && sx1 >= bx1 - tol
      const reachesZ = sz0 <= bz0 + tol && sz1 >= bz1 - tol
      if (!reachesX && !reachesZ) {
        console.error(`  !! FAILED BAKE: the coastline water does not reach across the box (box x `
          + `${bx0.toFixed(0)}..${bx1.toFixed(0)} z ${bz0.toFixed(0)}..${bz1.toFixed(0)}, sea x `
          + `${sx0.toFixed(0)}..${sx1.toFixed(0)} z ${sz0.toFixed(0)}..${sz1.toFixed(0)}) -- a skipped or `
          + 'mis-stitched coastline chain almost certainly left most of the ocean/bay unbuilt (BUGS.md #159). '
          + 'Do not trust this bake\'s water.')
      }
    }
  }
  // squares OSM draws only as lines, paved by hand from the region (the Trocadéro's parvis)
  for (const sq of s.streetRegion.pavedSquares ?? []) {
    const ring = sq.ring.map(([lat, lon]) => s.proj.toLocal({ lat, lon }))
    // (`lot`: a car park's asphalt, not a square's pale paving — the Wharf's lots, 2026-10-17)
    s.areas.push({ kind: sq.lot || sq.parking ? 'lot' : 'paved', ring: packPoints(ccw(ring)), top: true, ...(sq.parking ? { parking: true as const } : {}), ...(sq.brick ? { brick: true as const } : {}), ...(sq.surface ? { surface: sq.surface } : {}) })
  }
  // a waterfront street's wharf apron (region `wharfAprons`): a strip of paving on its bay side, segment by segment,
  // wherever water lies 40–55 m out on that side — under the parks and the water, which are painted over it
  {
    const waters = s.areas.filter((a) => a.kind === 'water').map((a) => unpackPoints(a.ring))
    const inside = (r: { x: number; z: number }[], x: number, z: number): boolean => {
      let c = false
      for (let i = 0, j = r.length - 1; i < r.length; j = i++) {
        const a = r[i], b = r[j]
        if ((a.z > z) !== (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) c = !c
      }
      return c
    }
    const wet = (x: number, z: number): boolean => waters.some((r) => inside(r, x, z))
    for (const ap of s.streetRegion.wharfAprons ?? []) {
      let n = 0
      for (const e of s.edges) {
        if (e.name !== ap.street || e.foot) continue
        const p = unpackPoints(e.points)
        for (let i = 1; i < p.length; i++) {
          const a = p[i - 1], b = p[i]
          const L = Math.hypot(b.x - a.x, b.z - a.z)
          if (L < 1) continue
          const ux = (b.x - a.x) / L, uz = (b.z - a.z) / L
          const mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2
          const side = [1, -1].find((s) => wet(mx - uz * s * 40, mz + ux * s * 40) || wet(mx - uz * s * 55, mz + ux * s * 55))
          if (!side) continue
          const nx = -uz * side, nz = ux * side
          const k0 = e.width / 2 + e.walk - 0.5, k1 = Math.max(k0 + 5, ap.reach)
          // (each a little longer than its segment, so the strips overlap at the bends)
          const A = { x: a.x - ux * 1.5, z: a.z - uz * 1.5 }, B = { x: b.x + ux * 1.5, z: b.z + uz * 1.5 }
          const ring = [{ x: A.x + nx * k0, z: A.z + nz * k0 }, { x: B.x + nx * k0, z: B.z + nz * k0 },
            { x: B.x + nx * k1, z: B.z + nz * k1 }, { x: A.x + nx * k1, z: A.z + nz * k1 }]
          s.areas.push({ kind: 'paved', ring: packPoints(ccw(ring)) })
          n++
        }
      }
      console.error(`  wharf apron along ${ap.street}: ${n} segments`)
    }
  }
}
