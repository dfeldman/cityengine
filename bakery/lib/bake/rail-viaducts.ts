/** Railways on decks: chains of pieces, straight between their piers, lifted clear of what is under them. */
import { type PackedRail, unpackPoints } from '../../../src/city/package.ts'
import { type Line, sampleLine } from './rail-beds.ts'
import type { Pt, StreetLine } from './rails-over-streets.ts'

/** a run of decks end to end, each way in its order and which way round */
interface Chain { ways: { r: PackedRail; flip: boolean }[]; pts: Pt[]; cum: number[] }
export const nodeKey = (x: number, z: number): string => `${Math.round(x * 2)},${Math.round(z * 2)}`
const endKeys = (r: PackedRail): [string, string] => [nodeKey(r.points[0], r.points[1]), nodeKey(r.points[r.points.length - 2], r.points[r.points.length - 1])]

/**
 * Decks joined end to end where two ways, and only two, meet. OSM cuts a bridge wherever a track changes, and a way's end is as often as not over the
 * street: a deck's two ends read from the ground there stood at the bottom of the hole it was crossing, and a viaduct lifted way by way stepped
 * wherever two ways' smoothing disagreed (rail-audit.ts: 99 steps of over a metre, up to 6.7 m).
 */
export function deckChains(decks: PackedRail[]): Chain[] {
  const at = new Map<string, PackedRail[]>()
  for (const r of decks) for (const k of endKeys(r)) (at.get(k) ?? at.set(k, []).get(k)!).push(r)
  const used = new Set<PackedRail>()
  const chains: Chain[] = []
  const next = (from: PackedRail, k: string): PackedRail | null => {
    const here = (at.get(k) ?? []).filter((o) => o !== from)
    return here.length === 1 && !used.has(here[0]) && here[0].kind === from.kind && !!here[0].disused === !!from.disused ? here[0] : null
  }
  for (const r of decks) {
    if (used.has(r)) continue
    used.add(r)
    const ways: { r: PackedRail; flip: boolean }[] = [{ r, flip: false }]
    let [k0, k1] = endKeys(r)
    for (let n = next(r, k1); n; ) {
      used.add(n)
      const [a, b] = endKeys(n)
      ways.push({ r: n, flip: b === k1 })
      k1 = a === k1 ? b : a
      n = next(n, k1)
    }
    for (let n = next(r, k0); n; ) {
      used.add(n)
      const [a, b] = endKeys(n)
      ways.unshift({ r: n, flip: a === k0 })
      k0 = b === k0 ? a : b
      n = next(n, k0)
    }
    const pts: Pt[] = []
    for (const w of ways) {
      const q = unpackPoints(w.r.points)
      if (w.flip) q.reverse()
      for (const p of pts.length ? q.slice(1) : q) pts.push(p)
    }
    const cum = [0]
    for (let i = 1; i < pts.length; i++) cum.push(cum[i - 1] + Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z))
    chains.push({ ways, pts, cum })
  }
  return chains
}

/** Write a chain's heights, one per point of its line, back onto its ways. */
function setChain(c: Chain, h: number[]): void {
  let i = 0
  for (const w of c.ways) {
    const n = w.r.points.length / 2
    const part = h.slice(i, i + n).map((v) => Math.round(v * 100) / 100)
    w.r.heights = w.flip ? part.reverse() : part
    i += n - 1
  }
}

/** a chain of decks up to this long runs straight from bank to bank: longer, it is a viaduct at its own height over the ground */
export const STRAIGHT = 150
const LIFT_STEP = 5
/** how near a road bridge's centre line, and for what share of a métro's chain, it is running in that road */
const ROAD_BRIDGE_NEAR = 12
const ON_ROAD_SHARE = 0.3
/** what a viaduct on its banks' level must clear, under it */
const VIADUCT_CLEAR = 4.5
/** how far along a viaduct the ground is looked at for its highest, and how far its level is smoothed */
const HIGH_REACH = 40
const SMOOTH_REACH = 20
/** an end's ramp down to the ground: a métro's, not a cliff (at Bastille a 40 m chain eased 6 m in 18 m) */
const EASE_GRADE = 0.05

/**
 * The long decks: a viaduct's own height over the ground, chain by chain so no way disagrees with the next, and each TRUE end comes down to the ground
 * at a ramp's grade. An end is true unless another chain's end is at the very node (2026-10-31: "within 5 m" was the track beside it, 4 m off: the T2's decks
 * at Puteaux, 48.8802, 2.2305, stood 8 m over their own track, joined to nothing: owner, "train overpasses that are not connected at all to the train tracks").
 */
export function liftViaducts(decks: PackedRail[], ground: (x: number, z: number) => number, streets: StreetLine[] = []): { ways: number; eased: number } {
  const chains = deckChains(decks)
  // the road bridges, for a métro that runs across one in the middle of the roadway
  const CELL = 40
  const roads = new Map<string, { ax: number; az: number; bx: number; bz: number; ha?: number; hb?: number }[]>()
  for (const e of streets) {
    if (!e.bridge || e.foot || e.tunnel) continue
    const p = e.points
    for (let i = 2; i < p.length; i += 2) {
      const sg = { ax: p[i - 2], az: p[i - 1], bx: p[i], bz: p[i + 1], ha: e.heights?.[i / 2 - 1], hb: e.heights?.[i / 2] }
      const n = Math.ceil(Math.hypot(sg.bx - sg.ax, sg.bz - sg.az) / CELL) || 1
      const keys = new Set<string>()
      for (let k = 0; k <= n; k++) keys.add(`${Math.floor((sg.ax + ((sg.bx - sg.ax) * k) / n) / CELL)},${Math.floor((sg.az + ((sg.bz - sg.az) * k) / n) / CELL)}`)
      for (const k of keys) (roads.get(k) ?? roads.set(k, []).get(k)!).push(sg)
    }
  }
  /** the road bridge's own level here: NaN off any; a road with no heights of its own counts, and gives no level */
  const onRoadBridge = (x: number, z: number): { near: boolean; y: number } => {
    const cx = Math.floor(x / CELL), cz = Math.floor(z / CELL)
    let near = false, y = NaN, bd = ROAD_BRIDGE_NEAR
    for (let a = -1; a <= 1; a++) for (let b = -1; b <= 1; b++) for (const s of roads.get(`${cx + a},${cz + b}`) ?? []) {
      const dx = s.bx - s.ax, dz = s.bz - s.az, t = Math.max(0, Math.min(1, ((x - s.ax) * dx + (z - s.az) * dz) / (dx * dx + dz * dz || 1)))
      const d = Math.hypot(s.ax + dx * t - x, s.az + dz * t - z)
      if (d >= ROAD_BRIDGE_NEAR) continue
      near = true
      if (d < bd && s.ha !== undefined && s.hb !== undefined) { bd = d; y = s.ha + (s.hb - s.ha) * t }
    }
    return { near, y }
  }
  const endsAt = new Map<string, number>()
  for (const c of chains) {
    const a = c.pts[0], b = c.pts[c.pts.length - 1]
    for (const q of [a, b]) { const k = nodeKey(q.x, q.z); endsAt.set(k, (endsAt.get(k) ?? 0) + 1) }
  }
  let ways = 0, eased = 0
  for (const c of chains) {
    const layer = c.ways[0].r.layer ?? 1
    // a metre and a half per layer at most: the old city's métro viaducts are layer 2, and 5.5 m a layer put Line 6 twelve metres over the Boulevard de Grenelle (BUGS.md #34)
    const lift = 6.5 + 1.5 * Math.min(2, Math.max(0, layer - 1))
    // (on the line every 5 m, not at OSM's points: 40 m apart on the straight, a window of them saw one post, and the deck stepped)
    const L = c.cum[c.cum.length - 1]
    const n = Math.max(2, Math.round(L / LIFT_STEP) + 1), ds = L / (n - 1)
    const line = { ways: [], pts: c.pts, cum: c.cum } as unknown as Line
    const g: number[] = [], roadAt: number[] = []
    let onRoad = 0
    for (let i = 0; i < n; i++) { const q = sampleLine(line, ds * i); g.push(ground(q.x, q.z)); const on = onRoadBridge(q.x, q.z); roadAt.push(on.y); if (on.near) onRoad++ }
    const hr = Math.round(HIGH_REACH / ds), sr = Math.round(SMOOTH_REACH / ds)
    const high = g.map((_, i) => {
      let m = -Infinity
      for (let k = Math.max(0, i - hr); k <= Math.min(n - 1, i + hr); k++) m = Math.max(m, g[k])
      return m + lift
    })
    /*
     * …a main line or a tram's own way goes from bank to bank at the banks' level, higher only where that would not clear what is under it: the RER C's 550 m at Issy (48.8242, 2.2626) comes off an embankment
     * 11.6 m up, and 6.5 m on top of the bank was a bridge with a ramp up to it, 20 m over the river's bank. The métro's viaducts have no banks: they stand on the boulevard.
     */
    const banked = c.ways[0].r.kind !== 'subway'
    /*
     * …and the Line 1 across the Pont de Neuilly (48.8866, 2.2545) is in the middle of the road, at the road's level: a line that takes its layer from a road bridge it shares, as the Line 6 on the upper deck of the
     * Bir-Hakeim (layer 2) does not, runs from end to end with nothing to clear. Up on a viaduct of its own it stood 10 m over the traffic.
     */
    const inRoad = !banked && layer < 2 && onRoad / n >= ON_ROAD_SHARE
    const line0 = (i: number): number => g[0] + ((g[n - 1] - g[0]) * i) / (n - 1)
    const onDeck = (): number[] => {
      // the road's level where it is on the road; from there straight to the chain's ends
      const out = roadAt.slice()
      if (Number.isNaN(out[0])) out[0] = g[0]
      if (Number.isNaN(out[n - 1])) out[n - 1] = g[n - 1]
      for (let i = 0, last = 0; i < n; i++) {
        if (Number.isNaN(out[i])) continue
        for (let k = last + 1; k < i; k++) out[k] = out[last] + ((out[i] - out[last]) * (k - last)) / (i - last)
        last = i
      }
      return out
    }
    const base = inRoad ? onDeck() : banked ? high.map((_, i) => Math.max(line0(i), high[i] - lift + VIADUCT_CLEAR)) : high
    const smooth = base.map((_, i) => {
      let sum = 0, q = 0
      for (let k = Math.max(0, i - sr); k <= Math.min(n - 1, i + sr); k++) { sum += base[k]; q++ }
      return sum / q
    })
    const atA = endsAt.get(nodeKey(c.pts[0].x, c.pts[0].z))! < 2, atB = endsAt.get(nodeKey(c.pts[c.pts.length - 1].x, c.pts[c.pts.length - 1].z))! < 2
    let hs = smooth
    if (atA || atB) {
      const g0 = g[0], g1 = g[n - 1]
      hs = smooth.map((v, i) => {
        const fromA = atA ? g0 + EASE_GRADE * ds * i : Infinity, fromB = atB ? g1 + EASE_GRADE * ds * (n - 1 - i) : Infinity
        return Math.min(v, Math.max(Math.min(fromA, fromB), g[i] + 0.5))
      })
      if (atA) hs[0] = g0
      if (atB) hs[n - 1] = g1
      eased++
    }
    const h = c.cum.map((d) => {
      const u = d / ds, i = Math.min(n - 2, Math.floor(u))
      return hs[i] + (hs[i + 1] - hs[i]) * (u - i)
    })
    setChain(c, h)
    ways += c.ways.length
  }
  return { ways, eased }
}
