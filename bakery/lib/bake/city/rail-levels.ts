/**
 * Gives the railways their heights: viaducts, cuttings and stations. Lays their beds into the ground, and takes away buildings
 * that are the shell of a station.
 *
 * Takes: rails, sunkRails, groundFine, groundAt, decks.
 */
import { type PackedRail, unpackPoints } from '../../../../src/city/package.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  let railDecks = 0
  /*
   * A track OSM calls sunk lies in its cutting where the ground has one: IGN's lidar does, 5.5 m under the street bridges
   * over a main line (the median; 14 m at the Batignolles), and the track drapes down into it. Where the ground shows
   * none (the RER C under the Quai André-Citroën, roofed over: the lidar reads the roof) it stays undrawn.
   */
  {
    let lying = 0
    for (const r of s.sunkRails) {
      const ps = unpackPoints(r.points)
      const depths: number[] = []
      for (let i = 1; i < ps.length; i++) {
        const dx = ps[i].x - ps[i - 1].x, dz = ps[i].z - ps[i - 1].z, len = Math.hypot(dx, dz)
        for (let d = 15; d < len; d += 30) {
          const x = ps[i - 1].x + (dx / len) * d, z = ps[i - 1].z + (dz / len) * d
          const side = (sh: number): number => Math.max(...[25, 40, 60, 80].map((o) => s.groundFine(x + (sh * dz / len) * o, z - (sh * dx / len) * o)))
          depths.push(Math.min(side(1), side(-1)) - s.groundFine(x, z))
        }
      }
      depths.sort((a, b) => a - b)
      if (depths.length && depths[depths.length >> 1] >= 3) { s.rails.push(r); lying++ }
    }
    if (s.sunkRails.length) console.log(`  ${lying} of ${s.sunkRails.length} sunk railways lie in a cutting the ground has`)
  }
  const levelled = new Set<PackedRail>()
  for (const r of s.rails) {
    if (!r.bridge || levelled.has(r)) continue
    const ps = unpackPoints(r.points)
    const cum = [0]
    for (let i = 1; i < ps.length; i++) cum.push(cum[i - 1] + Math.hypot(ps[i].x - ps[i - 1].x, ps[i].z - ps[i - 1].z))
    const g = ps.map((q) => s.groundAt(q.x, q.z))
    // a metre and a half per layer at most: the river city's métro viaducts are layer 2, and 5.5 m a layer put Line 6
    // twelve metres over the Boulevard de Grenelle, out of every view of it (BUGS.md #34)
    const lift = 6.5 + 1.5 * Math.min(2, Math.max(0, (r.layer ?? 1) - 1))
    const high = ps.map((_, i) => {
      let m = g[i]
      for (let k = 0; k < ps.length; k++) if (Math.abs(cum[k] - cum[i]) <= 40) m = Math.max(m, g[k])
      return m + lift
    })
    r.heights = high.map((_, i) => {
      let sum = 0
      let n = 0
      for (let k = 0; k < ps.length; k++) if (Math.abs(cum[k] - cum[i]) <= 20) { sum += high[k]; n++ }
      return Math.round((sum / n) * 100) / 100
    })
    railDecks++
  }
  /*
   * …and a deck's TRUE END comes down to the ground (owner, 2026-10-30: "the train only bridge at 48.852558, 2.285579 looks
   * great, but has a dropoff at the end"; Bir-Hakeim "is discontinuous on one end"). The lift above runs the whole length of
   * the way, so where the next track is not a bridge — a line going into a hill or a cutting — the deck stopped in the air.
   * An end with no other bridge rail's end within 5 m eases to the ground over up to 80 m.
   */
  {
    const decks2 = s.rails.filter((r) => r.bridge && r.heights)
    const ends = decks2.filter((r) => !levelled.has(r)).map((r) => { const p = unpackPoints(r.points); return { r, a: p[0], b: p[p.length - 1] } })
    const joined = (me: PackedRail, q: { x: number; z: number }): boolean => ends.some((o) => o.r !== me
      && (Math.hypot(o.a.x - q.x, o.a.z - q.z) < 5 || Math.hypot(o.b.x - q.x, o.b.z - q.z) < 5))
    let eased = 0
    for (const { r, a, b } of ends) {
      const ps = unpackPoints(r.points)
      const cum = [0]
      for (let i = 1; i < ps.length; i++) cum.push(cum[i - 1] + Math.hypot(ps[i].x - ps[i - 1].x, ps[i].z - ps[i - 1].z))
      const L = cum[cum.length - 1]
      const EASE = Math.min(80, L * 0.45)
      const atA = !joined(r, a), atB = !joined(r, b)
      if (!atA && !atB) continue
      r.heights = r.heights!.map((h, i) => {
        const d = Math.min(atA ? cum[i] : Infinity, atB ? L - cum[i] : Infinity)
        if (d >= EASE) return h
        const g = s.groundAt(ps[i].x, ps[i].z)
        return Math.round((g + (h - g) * (d / EASE)) * 100) / 100
      })
      eased++
    }
    if (eased) console.log(`  ${eased} rail decks eased down to the ground at their true ends`)
  }
  console.log(`  bridges: ${s.decks.bridges} deck edges, ${s.decks.ramps} ramps; ${railDecks} elevated rail ways`)
}
