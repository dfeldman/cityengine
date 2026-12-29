/** Railways in the zones with authored levels (deck-zones.ts). */
import type { PackedEdge, PackedRail } from '../../../src/city/package.ts'
import { DZ_RAIL_ABOVE, DZ_RAIL_EASE, DeckZone, nearOnRing, r2, usable } from './deck-zones.ts'
import { deckChains } from './rail-viaducts.ts'

/** a track on a bridge is drawn from its few nodes' heights: one node over a quai at the old ground's 8 m is a hump, its ground end
 *  a dive. Each node of a bridge track that comes within DZ_RAIL_NEAR of a zone takes the height of the nearest bridge way's point
 *  (the road deck beside it, within DZ_RAIL_NEAR) — Pont National's tram and the Petite Ceinture. */
const DZ_RAIL_NEAR = 15
/** …only a deck within this of the track's own height (m): Bir-Hakeim's métro viaduct, 5 m over the road deck, was pulled down onto it */
const DZ_RAIL_SNAP_DH = 2.5
export function conformDeckRails(rails: { points: number[]; heights?: number[]; bridge?: boolean }[], edges: PackedEdge[], zones: DeckZone[]): string[] {
  const decks = edges.filter((e) => e.bridge && usable(e))
  let n = 0
  const snapped = new Map<object, boolean[]>()
  for (const r of rails) {
    if (!r.bridge || !r.heights || r.heights.length * 2 !== r.points.length) continue
    const near = (x: number, z: number) => zones.some((zn) => zn.inside(x, z) || nearOnRing(zn.ring, x, z).d < DZ_RAIL_NEAR)
    let touches = false
    for (let i = 0; i < r.points.length; i += 2) if (near(r.points[i], r.points[i + 1])) touches = true
    if (!touches) continue
    for (let i = 0; i < r.heights.length; i++) {
      const x = r.points[2 * i], z = r.points[2 * i + 1]
      let best = DZ_RAIL_NEAR, y: number | null = null
      for (const e of decks) for (let k = 0; k < e.heights!.length; k++) { const d = Math.hypot(e.points[2 * k] - x, e.points[2 * k + 1] - z); if (d < best && Math.abs(e.heights![k] - r.heights[i]) <= DZ_RAIL_SNAP_DH) { best = d; y = e.heights![k] } }
      if (y !== null && Math.abs(y - r.heights[i]) > 0.05) { r.heights[i] = r2(y); n++ }
      if (y !== null) (snapped.get(r) ?? snapped.set(r, []).get(r)!)[i] = true
    }
  }
  /* …and the deck pieces joined to a snapped one hold its level out to the chain's next anchor (a snapped node, or the chain's end): bed-levelled short pieces beside
   * a long viaduct had read the ground under them, the lower quay's trench at 1.8 m, so the train dropped 3.5 m off the deck at the bridgehead (owner: "the train still
   * crashes down the bridge"). Never lowers a node. */
  let held = 0
  if (snapped.size) for (const c of deckChains(rails.filter((r) => r.bridge && r.heights && r.heights.length * 2 === r.points.length) as PackedRail[])) {
    if (!c.ways.some((w) => snapped.has(w.r))) continue
    const h: number[] = [], anchor: boolean[] = []
    for (const w of c.ways) {
      const hs = [...w.r.heights!], an = hs.map((_, i) => !!snapped.get(w.r)?.[i])
      if (w.flip) { hs.reverse(); an.reverse() }
      hs.forEach((v, i) => { if (h.length && i === 0) { anchor[anchor.length - 1] ||= an[0]; return } h.push(v); anchor.push(an[i]) })
    }
    if (h.length !== c.cum.length) continue
    // anchors: the nodes set to the deck, and the chain's two ends (they hold the track's own level there)
    const at = h.map((_, i) => i).filter((i) => anchor[i] || i === 0 || i === h.length - 1)
    for (let j = 1; j < at.length; j++) {
      const a0 = at[j - 1], b0 = at[j]
      if (b0 - a0 < 2 || (!anchor[a0] && !anchor[b0])) continue
      for (let i = a0 + 1; i < b0; i++) {
        const y = h[a0] + ((h[b0] - h[a0]) * (c.cum[i] - c.cum[a0])) / ((c.cum[b0] - c.cum[a0]) || 1)
        if (y > h[i] + 0.05) { h[i] = r2(y); held++ }
      }
    }
    let i0 = 0
    for (const w of c.ways) {
      const m = w.r.heights!.length
      const part = h.slice(i0, i0 + m)
      w.r.heights = w.flip ? part.reverse() : part
      i0 += m - 1
    }
  }
  /* …and past the bridge's own pieces: the track joined on (bridged or not, same kind) climbs from the last deck node to the first node back at that level, within
   * DZ_RAIL_HOLD_REACH, never sagging between — the second T3 track read 2.3–3.5 m over the left-bank quay ramps while its twin, 3 m away, held 5.3 (owner's shot,
   * 2026-11-08: the tram tips off the bridge end). Never lowers a node. */
  let out = 0
  if (snapped.size) for (const c of deckChains(rails.filter((r) => r.heights && r.heights.length * 2 === r.points.length) as PackedRail[])) {
    if (!c.ways.some((w) => snapped.has(w.r))) continue
    const h: number[] = [], anchor: boolean[] = []
    for (const w of c.ways) {
      const hs = [...w.r.heights!], an = hs.map((_, i) => !!snapped.get(w.r)?.[i])
      if (w.flip) { hs.reverse(); an.reverse() }
      hs.forEach((v, i) => { if (h.length && i === 0) { anchor[anchor.length - 1] ||= an[0]; return } h.push(v); anchor.push(an[i]) })
    }
    if (h.length !== c.cum.length) continue
    // (an end anchor well below the next one in is a deck way's foot, not the deck: the left-bank T3 node beside a ramp end read 2.3 between the quay and a 5.8 deck)
    const ats = anchor.map((a, i) => (a ? i : -1)).filter((i) => i >= 0)
    while (ats.length > 1 && h[ats[0]] < h[ats[1]] - DZ_RAIL_FOOT_DROP) ats.shift()
    while (ats.length > 1 && h[ats[ats.length - 1]] < h[ats[ats.length - 2]] - DZ_RAIL_FOOT_DROP) ats.pop()
    const first = ats[0], last = ats[ats.length - 1]
    const climb = (a: number, dir: 1 | -1) => {
      for (let b = a + dir; b >= 0 && b < h.length && Math.abs(c.cum[b] - c.cum[a]) <= DZ_RAIL_HOLD_REACH; b += dir) {
        if (h[b] < h[a] - DZ_RAIL_HOLD_TOL) continue
        for (let i = a + dir; i !== b; i += dir) {
          const y = h[a] + ((h[b] - h[a]) * (c.cum[i] - c.cum[a])) / ((c.cum[b] - c.cum[a]) || 1)
          if (y > h[i] + 0.05) { h[i] = r2(y); out++ }
        }
        return
      }
    }
    climb(first, -1); climb(last, 1)
    let i0 = 0
    for (const w of c.ways) {
      const m = w.r.heights!.length
      const part = h.slice(i0, i0 + m)
      w.r.heights = w.flip ? part.reverse() : part
      i0 += m - 1
    }
  }
  return [`deck zones: ${n} bridge-track nodes set to the deck beside them, ${held} more held up along the chain, ${out} past the bridge's end`]
}
/** BD TOPO mode (round 3): the ground tracks in a zone's band take BD TOPO's rail z (troncon_de_voie_ferree), weighted by the band;
 *  where one meets a deck track's end the difference is eased away along it over DZ_RAIL_EASE m; one that then stands over the
 *  ground by DZ_RAIL_ABOVE somewhere is elevated (bridge + heights: drawn on its own structure, not dropped onto a low ground) */
export function bdTopoRails(rails: { points: number[]; heights?: number[]; bridge?: boolean }[], zones: DeckZone[], ground: (x: number, z: number) => number): string[] {
  let lifted = 0, seen = 0
  for (const zn of zones) {
    if (!zn.rOf) continue
    const ends: number[][] = []
    for (const r of rails) if (r.bridge && r.heights && r.heights.length * 2 === r.points.length) {
      const m = r.points.length; ends.push([r.points[0], r.points[1], r.heights[0]], [r.points[m - 2], r.points[m - 1], r.heights[r.heights.length - 1]])
    }
    for (const r of rails) {
      if (r.bridge || r.heights) continue
      const p = r.points, n = p.length / 2
      if (n < 2 || ![...Array(n).keys()].some((i) => zn.bandW(p[2 * i], p[2 * i + 1]) > 0)) continue
      seen++
      const cum = [0]; for (let i = 1; i < n; i++) cum.push(cum[i - 1] + Math.hypot(p[2 * i] - p[2 * i - 2], p[2 * i + 1] - p[2 * i - 1]))
      const g = [...Array(n).keys()].map((i) => ground(p[2 * i], p[2 * i + 1]))
      const t = [...Array(n).keys()].map((i) => {
        const a = Math.max(0, i - 1), b = Math.min(n - 1, i + 1), dx = p[2 * b] - p[2 * a], dz = p[2 * b + 1] - p[2 * a + 1], L = Math.hypot(dx, dz) || 1
        const v = zn.rOf!(p[2 * i], p[2 * i + 1], dx / L, dz / L); return v === null ? null : v - zn.datum
      })
      // a deck end at either end: the track starts at the deck's height and the difference to BD TOPO eases away along it
      const off = [0, n - 1].map((i) => { const e = ends.find((q) => Math.hypot(q[0] - p[2 * i], q[1] - p[2 * i + 1]) < 0.5); return e ? e[2] - (t[i] ?? g[i]) : 0 })
      const h = g.map((gi, i) => {
        const w = zn.bandW(p[2 * i], p[2 * i + 1])
        const o = off[0] * Math.max(0, 1 - cum[i] / DZ_RAIL_EASE) + off[1] * Math.max(0, 1 - (cum[n - 1] - cum[i]) / DZ_RAIL_EASE)
        return r2(gi + ((t[i] ?? gi) + o - gi) * w)
      })
      if (h.some((v, i) => v - g[i] > DZ_RAIL_ABOVE)) { r.heights = h; r.bridge = true; lifted++ }
    }
  }
  return [`deck zones: ${seen} ground tracks in the band read against BD TOPO's rails, ${lifted} elevated to them`]
}
/** how far past a bridge track's last deck node the joined track is held from sagging (m), and how far below the deck node a node may sit and still end the hold */
const DZ_RAIL_HOLD_REACH = 140, DZ_RAIL_HOLD_TOL = 0.5
/** an end deck node this far below the next one in is a ramp's foot: the hold starts from the next one */
const DZ_RAIL_FOOT_DROP = 1.5
