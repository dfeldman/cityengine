/**
 * Lifts ways at grade out of the ground, and drops footways that are drawn twice: on the centre of a street, or on tracks. Changes the
 * streets, their list too.
 *
 * Takes: bandAny, kept, underground, rails, shipped.
 */
import { packPoints, unpackPoints } from '../../../../src/city/package.ts'
import { meetDecks } from '../../../../tools/bridges.ts'
import { footWaysOnTracks } from '../../../../tools/rail-levels.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec } = given
  /*
   * NEVER UNDER THE GROUND (owner, 2026-10-16, BUGS.md #298: "more underground path here"; "we should do some checks
   * for underground paths on steep hills"). The renderer draws the ground at the higher of the hillside and a street's
   * level (city/terrain.ts `heightAt`) — it lifts the ground to a street, never cuts it down to one — so a street the
   * smoothing above and the junction easing sag below a crest is drawn buried, the rider riding inside the hill (Mason
   * between Pine and Bush, 2.1 m down; tools/underground.ts found 13 km of such stretches, most on grades over 10 %).
   * Last of all the passes that set heights (the bridges and the decks regrade against the COARSE grid, and parks are
   * drawn on the fine one, so a lift any earlier was undone there), against the ground as shipped: every surface way is
   * lifted back onto the ground where it lies more than 0.3 m under it: the same ground at a shared
   * node for every way that ends there, so junctions still agree. Tunnels, bores, cuts and underground layers keep their
   * depth.
   */
  {
    let lifted = 0, inserted = 0
    for (const e of s.kept) {
      if (s.underground(e) || e.tunnel || e.bore || e.cut || (e.layer ?? 0) < 0 || !e.heights) continue
      const pts = unpackPoints(e.points)
      const hs = e.heights
      const G = (x: number, z: number): number => s.shipped.heightAt(x, z)
      let moved = false
      // (and between the vertices: where the ground humps over the straight chord between two of them, a vertex on the
      // ground at the hump's top — a 7 m chord across a crest was still 2 m into the hill)
      const outP: { x: number; z: number }[] = [], outH: number[] = []
      for (let i = 0; i < pts.length; i++) {
        if (i > 0) {
          const a = pts[i - 1], b = pts[i], L = Math.hypot(b.x - a.x, b.z - a.z)
          let worst = 0, at = -1
          for (let k = 1; k * 2 < L; k++) {
            const t = (k * 2) / L
            const d = G(a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t) - (hs[i - 1] + (hs[i] - hs[i - 1]) * t)
            if (d > worst) { worst = d; at = t }
          }
          if (worst > 0.3 && at > 0) {
            const q = { x: a.x + (b.x - a.x) * at, z: a.z + (b.z - a.z) * at }
            outP.push(q); outH.push(Math.round(G(q.x, q.z) * 100) / 100); inserted++; moved = true
          }
        }
        const g = G(pts[i].x, pts[i].z)
        outP.push(pts[i])
        if (hs[i] < g - 0.3) { outH.push(Math.round(g * 100) / 100); moved = true } else outH.push(hs[i])
      }
      if (moved) { e.points = packPoints(outP); e.heights = outH; lifted++ }
    }
    console.log(`  ${lifted} ways lifted out of the ground (more than 0.3 m under it), ${inserted} vertices added on humps`)
    // (the lift can take a deck's end up from the way that met it, so they meet once more: the Alma's and the Carrousel's cycleways)
    const met = meetDecks(s.kept.filter((e) => !e.authored && !s.bandAny(e)), true, spec.region === 'paris')
    if (met.length) console.log(`  ${met.length} ways met their decks again after the lift`)
  }
  /*
   * A FOOTWAY ON A STREET'S CENTRELINE is the same alley mapped twice (owner, 2026-10-17, BUGS.md #307: "a street that has
   * a fire extinguisher and people walking right down the center"): OSM draws Spofford, Lynch, Water, Genoa Place… as a
   * street AND as a footway along its middle, and the crowd walked that footway — down the middle of the traffic — with
   * the furniture on it. A foot way 80 % of whose length lies within 2 m of a street's centreline (a street under 14 m
   * wide, at grade) is dropped; the street stays, its sidewalks carry the walkers. tools/footways-in-road.ts lists them.
   */
  {
    const CELL = 50
    const grid = new Map<string, [number, number, number, number][]>()
    for (const e of s.kept) {
      if (e.foot || e.bridge || e.tunnel || (e.layer ?? 0) !== 0 || e.width >= 14 || e.width < 3) continue
      const p = unpackPoints(e.points)
      for (let i = 1; i < p.length; i++) {
        const sgm: [number, number, number, number] = [p[i - 1].x, p[i - 1].z, p[i].x, p[i].z]
        for (let x = Math.floor(Math.min(sgm[0], sgm[2]) / CELL); x <= Math.floor(Math.max(sgm[0], sgm[2]) / CELL); x++)
          for (let z = Math.floor(Math.min(sgm[1], sgm[3]) / CELL); z <= Math.floor(Math.max(sgm[1], sgm[3]) / CELL); z++)
            (grid.get(`${x},${z}`) ?? grid.set(`${x},${z}`, []).get(`${x},${z}`)!).push(sgm)
      }
    }
    const onCentre = (x: number, z: number): boolean => (grid.get(`${Math.floor(x / CELL)},${Math.floor(z / CELL)}`) ?? []).some(([ax, az, bx, bz]) => {
      const dx = bx - ax, dz = bz - az, t = Math.max(0, Math.min(1, ((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz || 1)))
      return Math.hypot(ax + dx * t - x, az + dz * t - z) < 2
    })
    const before = s.kept.length
    const dropped = new Set<number>()
    for (const e of s.kept) {
      if (!e.foot || e.bridge || e.tunnel || (e.layer ?? 0) !== 0 || e.kind === 'steps') continue
      const p = unpackPoints(e.points)
      let on = 0, all = 0
      for (let i = 1; i < p.length; i++) {
        const L = Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z), n = Math.max(1, Math.ceil(L))
        for (let k = 0; k < n; k++) { const t = (k + 0.5) / n; all += L / n; if (onCentre(p[i - 1].x + (p[i].x - p[i - 1].x) * t, p[i - 1].z + (p[i].z - p[i - 1].z) * t)) on += L / n }
      }
      if (all >= 10 && on >= 0.8 * all) dropped.add(e.id)
    }
    if (dropped.size) {
      const keepE = s.kept.filter((e) => !dropped.has(e.id))
      s.kept.length = 0
      // (not `push(...keepE)`: Paris's edges as arguments overflowed the stack)
      for (const e of keepE) s.kept.push(e)
    }
    console.log(`  ${before - s.kept.length} foot ways dropped that ran down a street's own centreline (the same alley mapped twice)`)
  }
  // (Paris: nor on the tracks, with nothing under them: tools/rail-levels.ts `footWaysOnTracks`)
  if (spec.region === 'paris') {
    const onTracks = footWaysOnTracks(s.kept, s.rails)
    if (onTracks.size) {
      const keepE = s.kept.filter((e) => !onTracks.has(e.id))
      s.kept.length = 0
      for (const e of keepE) s.kept.push(e)
    }
    console.log(`  ${onTracks.size} foot ways dropped that ran along a railway track`)
  }
}
