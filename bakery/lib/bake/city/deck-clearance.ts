/**
 * Makes room under bridge decks: the deck goes up, or the way under it down. Changes the heights of the streets.
 *
 * Takes: bandAt, bandAny, kept, lowKeys, quayNodeKey, plateWays, plateEnds.
 */
import { type PackedEdge, unpackPoints } from '../../../../src/city/package.ts'
import { meetDecks } from '../../../../tools/bridges.ts'
import { DEBUG, DECK_LOW_NAME, JUNCTION_R, PLATE_FREEWAY } from '../sizes.ts'
import type { Given, State } from './state.ts'

/** a deck clears an at-grade way passing under it (not joined to it, not of a plate) by this much, road / foot or service; short,
 *  the deck is lifted, eased back at DECK_LIFT_GRADE, at most DECK_LIFT_MAX — or, within JUNCTION_R of a plated end (the street's
 *  level), the way under is lowered, at most UNDER_MAX_DROP, eased at UNDER_GRADE (bake: deck clearance) */
const DECK_CLEAR_ROAD = 4.2, DECK_CLEAR_FOOT = 3, DECK_LIFT_GRADE = 0.03, DECK_LIFT_MAX = 4
const UNDER_MAX_DROP = 3, UNDER_GRADE = 0.06
/** …a way less than this under the deck meets it there (an unjoined level crossing), it does not pass under; freeway decks are left be */
const DECK_MIN_GAP = 1
/** …except a lower-quay way (on the quay shelf found from the ground, or named Port / Voie / Berge) under a road deck: it never meets
 *  the deck at level, whatever the gap (Pont Mirabeau's ends sag to the lidar's quay: Voie Georges Pompidou 1.0, Port de Javel 0.1
 *  under them); cleared from DECK_LOW_MIN_GAP up, and lifted where a plated end could not lower it far enough. DECK_LOW=0 off */
const DECK_LOW_MIN_GAP = -0.5

export function pass(s: State, given: Given): void {
  const { spec } = given
  /*
   * DECK CLEARANCE (2026-11-07, Pont National: its left end, at the lidar's 4.0, stood 2.3 m over the Quai d'Ivry passing under it,
   * drawn as a wall across the quay — the approach there is an elevated boulevard, so no plate levels that end). An at-grade way
   * crossing under a deck, joined to no bridge and not one of a plate's own ways, is cleared by DECK_CLEAR_ROAD (DECK_CLEAR_FOOT
   * for a footway, cycleway or service way). The deck comes up — lift only, eased along the decks and elevated ways it joins at
   * DECK_LIFT_GRADE; but near a plated end (that end is the street) the way under goes down instead, eased at UNDER_GRADE.
   * DECK_CLEAR=0 skips it; DECK_CLEAR_DEBUG=1 lists what moved.
   */
  if (spec.region === 'paris') {
    const aligned = (e: PackedEdge): boolean => !!e.heights && e.heights.length * 2 === e.points.length && !e.authored && !e.tunnel && e.kind !== 'steps' && e.kind !== 'elevator'
    const decksC = s.kept.filter((e) => e.bridge && aligned(e) && !PLATE_FREEWAY.test(e.kind ?? ''))
    const bridgeNode = new Set<number>(); for (const e of decksC) { bridgeNode.add(e.a); bridgeNode.add(e.b) }
    const underC = s.kept.filter((e) => !e.bridge && (e.layer ?? 0) <= 0 && aligned(e) && !s.plateWays.has(e) && !bridgeNode.has(e.a) && !bridgeNode.has(e.b))
    const C = 40, B = new Map<string, { e: PackedEdge; i: number }[]>()
    for (const e of underC) for (let i = 1; i < e.heights!.length; i++) {
      const p = e.points
      for (let cx = Math.floor(Math.min(p[2 * i - 2], p[2 * i]) / C); cx <= Math.floor(Math.max(p[2 * i - 2], p[2 * i]) / C); cx++)
        for (let cz = Math.floor(Math.min(p[2 * i - 1], p[2 * i + 1]) / C); cz <= Math.floor(Math.max(p[2 * i - 1], p[2 * i + 1]) / C); cz++) { const k = `${cx},${cz}`; (B.get(k) ?? B.set(k, []).get(k)!).push({ e, i }) }
    }
    const nearPlate = (x: number, z: number): boolean => s.plateEnds.some((t) => Math.hypot(t.x - x, t.z - z) < JUNCTION_R)
    const lowMemo = new Map<PackedEdge, boolean>()
    const lowUnder = (e: PackedEdge): boolean => {
      let v = lowMemo.get(e)
      if (v === undefined) {
        v = DECK_LOW_NAME.test(e.name ?? '')
        if (!v) { const q = unpackPoints(e.points); for (let i = 1; i < q.length && !v; i++) v = s.lowKeys.has(s.quayNodeKey(q[i - 1])) && s.lowKeys.has(s.quayNodeKey(q[i])) }
        lowMemo.set(e, v)
      }
      return v
    }
    // the raise each point needs (deck) / the drop (way under), spread later
    const up = new Map<PackedEdge, number[]>(), down = new Map<PackedEdge, number[]>()
    const need = (m: Map<PackedEdge, number[]>, e: PackedEdge, i: number, v: number): void => { if (s.bandAt(e.points[2 * i], e.points[2 * i + 1])) return; const a = m.get(e) ?? m.set(e, e.heights!.map(() => 0)).get(e)!; a[i] = Math.max(a[i], v) }
    const dbg: string[] = []
    for (const d of decksC) {
      const p = d.points, h = d.heights!
      for (let i = 1; i < h.length; i++) {
        const ax = p[2 * i - 2], az = p[2 * i - 1], rx = p[2 * i] - ax, rz = p[2 * i + 1] - az
        const seen = new Set<{ e: PackedEdge; i: number }>()
        for (let cx = Math.floor(Math.min(ax, ax + rx) / C); cx <= Math.floor(Math.max(ax, ax + rx) / C); cx++)
          for (let cz = Math.floor(Math.min(az, az + rz) / C); cz <= Math.floor(Math.max(az, az + rz) / C); cz++) for (const g of B.get(`${cx},${cz}`) ?? []) {
            if (seen.has(g)) continue
            seen.add(g)
            const l = g.e.points, lh = g.e.heights!, bx = l[2 * g.i - 2], bz = l[2 * g.i - 1], sx = l[2 * g.i] - bx, sz = l[2 * g.i + 1] - bz
            const den = rx * sz - rz * sx
            if (Math.abs(den) < 1e-9) continue
            const t = ((bx - ax) * sz - (bz - az) * sx) / den, w = ((bx - ax) * rz - (bz - az) * rx) / den
            if (t < 0 || t > 1 || w < 0 || w > 1) continue
            const hu = h[i - 1] + (h[i] - h[i - 1]) * t, hl = lh[g.i - 1] + (lh[g.i] - lh[g.i - 1]) * w
            const clear = !g.e.foot && g.e.kind !== 'service' && g.e.kind !== 'cycleway' && g.e.kind !== 'track' ? DECK_CLEAR_ROAD : DECK_CLEAR_FOOT
            const gap = hu - hl
            const low = lowUnder(g.e) && !d.foot && d.kind !== 'footway' && d.kind !== 'cycleway' && d.kind !== 'path'
            if (gap < (low ? DECK_LOW_MIN_GAP : DECK_MIN_GAP) || gap >= clear) continue
            const short = clear - gap
            if (nearPlate(ax + rx * t, az + rz * t) && (!low || short <= UNDER_MAX_DROP)) {
              if (short > UNDER_MAX_DROP) continue
              need(down, g.e, g.i - 1, short); need(down, g.e, g.i, short)
              if (DEBUG) dbg.push(`${g.e.name ?? g.e.kind} down ${short.toFixed(1)} under ${d.name ?? d.kind} at ${Math.round(ax + rx * t)},${Math.round(az + rz * t)}`)
            } else {
              if (short > DECK_LIFT_MAX) continue
              need(up, d, i - 1, short); need(up, d, i, short)
              if (DEBUG) dbg.push(`${d.name ?? d.kind} up ${short.toFixed(1)} over ${g.e.name ?? g.e.kind}${low && gap < DECK_MIN_GAP ? ' (lower quay)' : ''} at ${Math.round(ax + rx * t)},${Math.round(az + rz * t)}`)
            }
          }
      }
    }
    // spread each need along its way and on through the ways joined to it (of the same kind: decks and elevated ways / ways at
    //  grade), falling off by grade × distance; then applied, up or down
    const spread = (m: Map<PackedEdge, number[]>, pool: PackedEdge[], grade: number): number => {
      const at = new Map<number, PackedEdge[]>()
      for (const e of pool) for (const n of [e.a, e.b]) (at.get(n) ?? at.set(n, []).get(n)!).push(e)
      const seg = (e: PackedEdge, i: number): number => Math.hypot(e.points[2 * i] - e.points[2 * i - 2], e.points[2 * i + 1] - e.points[2 * i - 1])
      for (let pass = 0; pass < 6; pass++) {
        let moved = false
        for (const [e, a] of [...m]) {
          for (let i = 1; i < a.length; i++) a[i] = Math.max(a[i], a[i - 1] - grade * seg(e, i))
          for (let i = a.length - 2; i >= 0; i--) a[i] = Math.max(a[i], a[i + 1] - grade * seg(e, i + 1))
          for (const [n, v] of [[e.a, a[0]], [e.b, a[a.length - 1]]] as const) {
            if (v <= 0.05) continue
            for (const o of at.get(n) ?? []) {
              if (o === e) continue
              const b = m.get(o) ?? m.set(o, o.heights!.map(() => 0)).get(o)!, k = o.a === n ? 0 : b.length - 1
              if (b[k] < v - 0.01) { b[k] = v; moved = true }
            }
          }
        }
        if (!moved) break
      }
      let n = 0
      for (const a of m.values()) for (const v of a) if (v > 0.05) n++
      return n
    }
    const lifted = spread(up, s.kept.filter((e) => (e.bridge || (e.layer ?? 0) > 0) && aligned(e)), DECK_LIFT_GRADE)
    const lowered = spread(down, s.kept.filter((e) => !e.bridge && (e.layer ?? 0) <= 0 && aligned(e) && !s.plateWays.has(e)), UNDER_GRADE)
    for (const [e, a] of up) e.heights = e.heights!.map((v, i) => Math.round((v + a[i]) * 100) / 100)
    for (const [e, a] of down) e.heights = e.heights!.map((v, i) => Math.round((v - a[i]) * 100) / 100)
    if (lifted || lowered) {
      const met = meetDecks(s.kept.filter((e) => !e.authored && !s.bandAny(e)), true, true)
      console.log(`  deck clearance: ${lifted} deck points lifted over the ways under them, ${lowered} points of ways under a plated end lowered; ${met.length} ways met the lifted decks`)
    }
    if (DEBUG) console.log(dbg.map((t) => `    ${t}`).join('\n'))
  }
}
