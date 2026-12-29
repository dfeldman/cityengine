/** Bridges over a wide river: all ways of a bridge on one deck, which leaves and meets its quays at their own level. */
import { type BridgeEdge, type BridgeWorld, FREEWAY, deckY } from './bridges.ts'
import { type Pt, cumulative, inside, pts } from './polylines.ts'

/** the crowns the river bridges have to them, where it is not `ONE_DECK_CROWN`: the Pont Marie's hump and the Alexandre III's famously flat deck */
const CROWNS: Record<string, number> = { 'Pont Marie': 2.6, 'Pont Royal': 2.2, 'Pont Louis-Philippe': 2.2, 'Pont de la Tournelle': 2, 'Pont Neuf': 1.6, 'Pont Alexandre III': 0.7, "Pont d'Iéna": 0.6, 'Pont de la Concorde': 1 }
const ONE_DECK_CROWN = 1.2
/** the deck's middle over the river, at least: a River bridge carries its roadway about 6 m over the normal level, and every boat under it */
const ONE_DECK_CLEARANCE = 6
const ONE_DECK_GRADE = 0.045
/** the river and not a lake or a canal: the river's pieces are all of this size or much more */
const RIVER_AREA = 300_000
/** two levels on purpose, drawn from their own ways: the lens of the Passerelle Simone-de-Beauvoir (`ownLevelDeck`) */
const OWN_LEVELS = /^Passerelle Simone/
/** a bridge drawn with its own levels (ownLevelDecks): the river band holds it as the bridge pass left it (deck-zones.ts) */
export const ownLevels = (name?: string): boolean => !!name && OWN_LEVELS.test(name)

/**
 * ONE BRIDGE, ONE DECK (the owner, 2026-10-30: "We should audit every river bridge too"; tools/, the audit of the 54 crossings). A River bridge is
 * mapped as up to six ways side by side, and split at every node a stair touches, and `bridgeHeights` above made each of those a chain of its own
 * on the bare earth under its own ends: the Pont au Change's roadway dipped to −5.6 m in mid-bridge at the head of a stair, between +2 either side;
 * the Pont Neuf's to −4.2 at the Cité, the Pont d'Iéna's two carriageways 2.4 m apart, the Pont de Saint-Cloud's 13 m. So every way of a river
 * bridge, once it is known what they all are, takes one profile: the line from bank to bank over its whole length, the street at each end as the
 * ground has it a little way off the abutment, and a gentle crown. Its ends are the streets', so there is nothing left to ramp.
 *
 * The ways of a bridge: each bridge way with ten metres or more over the river; the ways joined to those, of the same name or a scrap of pavement,
 * and any cycle or foot way running alongside; not a freeway, nor anything off to the side of the bridge's line (a slip road). Returns what it did.
 */
export function oneDeck(edges: BridgeEdge[], world: BridgeWorld): { decks: number; ids: Set<number>; nodes: Set<number> } {
  const out = { decks: 0, ids: new Set<number>(), nodes: new Set<number>() }
  const ringArea = (r: Pt[]): number => { let a = 0; for (let i = 0, j = r.length - 1; i < r.length; j = i++) a += r[j].x * r[i].z - r[i].x * r[j].z; return Math.abs(a) / 2 }
  const rivers = world.water.filter((w) => ringArea(w.ring) >= RIVER_AREA).map((w) => {
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const q of w.ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    return { ring: w.ring, level: w.level, x0, x1, z0, z1 }
  })
  if (!rivers.length) return out
  ownLevelDecks(edges, out)
  const wetAt = (x: number, z: number): number | null => { for (const w of rivers) if (x >= w.x0 && x <= w.x1 && z >= w.z0 && z <= w.z1 && inside(w.ring, x, z)) return w.level; return null }
  const lengthOf = (e: BridgeEdge): number => { const c = cumulative(pts(e.points)); return c[c.length - 1] }
  const deck = edges.filter((e) => e.bridge && !e.tunnel && e.heights && e.kind !== 'steps' && e.kind !== 'elevator' && !OWN_LEVELS.test(e.name ?? ''))
  const freeway = (e: BridgeEdge): boolean => FREEWAY.has(e.kind ?? '') && !/^(Pont|Viaduc)\b/.test(e.name ?? '')
  const light = (e: BridgeEdge): boolean => !!e.foot || e.kind === 'cycleway' || e.kind === 'path' || e.kind === 'footway' || e.kind === 'pedestrian' || e.kind === 'service'
  // the seeds, with the points they have over the river
  const wetOf = new Map<number, { x: number; z: number }[]>()
  for (const e of deck) {
    if (freeway(e)) continue
    const p = pts(e.points)
    const wet: Pt[] = []
    let L = 0
    for (let i = 1; i < p.length; i++) {
      const mx = (p[i].x + p[i - 1].x) / 2, mz = (p[i].z + p[i - 1].z) / 2
      if (wetAt(mx, mz) === null) continue
      L += Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z)
      wet.push({ x: mx, z: mz })
    }
    if (L >= 10) wetOf.set(e.id, wet)
  }
  const atNode = new Map<number, BridgeEdge[]>()
  for (const e of deck) for (const n of [e.a, e.b]) (atNode.get(n) ?? atNode.set(n, []).get(n)!).push(e)
  const byId = new Map(deck.map((e) => [e.id, e]))
  // a bridge at a time: the seeds that touch or run with one another
  const used = new Set<number>()
  const midOf = (e: BridgeEdge): Pt => { const p = pts(e.points); return p[Math.floor(p.length / 2)] }
  const near = (a: Pt, e: BridgeEdge): number => {
    const q = pts(e.points)
    let best = Infinity
    for (let i = 1; i < q.length; i++) {
      const dx = q[i].x - q[i - 1].x, dz = q[i].z - q[i - 1].z
      const t = Math.max(0, Math.min(1, ((a.x - q[i - 1].x) * dx + (a.z - q[i - 1].z) * dz) / (dx * dx + dz * dz || 1)))
      best = Math.min(best, Math.hypot(q[i - 1].x + dx * t - a.x, q[i - 1].z + dz * t - a.z))
    }
    return best
  }
  // (against all the ways so far, together: a pavement the length of the bridge runs beside a roadway split in two at the island)
  const along = (e: BridgeEdge, ms: BridgeEdge[]): boolean => {
    const p = pts(e.points)
    let hit = 0
    for (const q of p) if (ms.some((m) => near(q, m) < 30)) hit++
    if (hit < p.length * 0.6) return false
    const m0 = midOf(e)
    let best: BridgeEdge | null = null, d = Infinity
    for (const m of ms) { const v = near(m0, m); if (v < d) { d = v; best = m } }
    if (!best) return false
    const q = pts(best.points), u0 = p[0], u1 = p[p.length - 1], v0 = q[0], v1 = q[q.length - 1]
    const ax = u1.x - u0.x, az = u1.z - u0.z, bx = v1.x - v0.x, bz = v1.z - v0.z
    return Math.abs(ax * bx + az * bz) >= 0.8 * Math.hypot(ax, az) * Math.hypot(bx, bz)
  }
  // (its roadway first, and the pavements come to it: taken the other way round a pavement is a bridge of its own)
  const rank = (id: number): number => { const e = byId.get(id)!; return !light(e) ? 0 : e.name ? 1 : 2 }
  for (const seed of [...wetOf.keys()].sort((p, q) => rank(p) - rank(q))) {
    if (used.has(seed)) continue
    const members = new Map<number, BridgeEdge>([[seed, byId.get(seed)!]])
    used.add(seed)
    for (let changed = true; changed;) {
      changed = false
      const ms = [...members.values()]
      const names = new Set(ms.map((m) => m.name).filter(Boolean))
      for (const e of deck) {
        if (members.has(e.id) || used.has(e.id) || freeway(e)) continue
        const touches = (atNode.get(e.a) ?? []).concat(atNode.get(e.b) ?? []).some((o) => members.has(o.id))
        const sameName = !!e.name && names.has(e.name)
        const short = lengthOf(e) < 25
        const m0 = midOf(e)
        const closeBy = ms.some((m) => near(m0, m) < 40)
        const ok = (touches && (sameName || (!e.name && light(e)) || (short && light(e))))
          || (closeBy && (sameName || light(e)) && along(e, ms))
        if (!ok) continue
        members.set(e.id, e)
        used.add(e.id)
        changed = true
      }
    }
    // the bridge's line, from its points over the water
    const wet = [...members.keys()].flatMap((id) => wetOf.get(id) ?? [])
    if (wet.length < 2) continue
    const cx = wet.reduce((a, q) => a + q.x, 0) / wet.length, cz = wet.reduce((a, q) => a + q.z, 0) / wet.length
    let xx = 0, xz = 0, zz = 0
    for (const q of wet) { xx += (q.x - cx) ** 2; xz += (q.x - cx) * (q.z - cz); zz += (q.z - cz) ** 2 }
    const th = 0.5 * Math.atan2(2 * xz, xx - zz)
    const ux = Math.cos(th), uz = Math.sin(th)
    const station = (q: Pt): number => (q.x - cx) * ux + (q.z - cz) * uz
    const off = (q: Pt): number => Math.abs(-(q.x - cx) * uz + (q.z - cz) * ux)
    // (not a slip road that left the line: those keep their own heights and meet the deck at the node they share)
    const footOnly = [...members.values()].every(light)
    // (…nor, on a foot bridge, a long way on inland: the Passerelle de l'Avre's climbs the hill at Saint-Cloud, 19 m up, and the whole span climbed with it)
    let w0 = Infinity, w1 = -Infinity
    for (const q of wet) { const v = station(q); w0 = Math.min(w0, v); w1 = Math.max(w1, v) }
    const ways = [...members.values()].filter((e) => {
      const m = midOf(e)
      return wetOf.has(e.id) || (off(m) <= 35 && !(footOnly && (station(m) < w0 - 40 || station(m) > w1 + 40)))
    })
    if (!ways.length) continue
    let s0 = Infinity, s1 = -Infinity
    for (const e of ways) for (const q of pts(e.points)) { const s = station(q); s0 = Math.min(s0, s); s1 = Math.max(s1, s) }
    const L = s1 - s0
    if (L < 15) continue
    const own = new Set(ways.map((e) => e.id))
    // the streets at its two ends
    const degree = new Map<number, number>()
    for (const e of ways) for (const n of [e.a, e.b]) degree.set(n, (degree.get(n) ?? 0) + 1)
    const nodeAt = new Map<number, Pt>()
    for (const e of ways) { const p = pts(e.points); nodeAt.set(e.a, p[0]); nodeAt.set(e.b, p[p.length - 1]) }
    const others = new Map<number, BridgeEdge[]>()
    for (const n of nodeAt.keys()) others.set(n, [])
    for (const e of edges) for (const n of [e.a, e.b]) if (others.has(n) && !own.has(e.id) && !e.tunnel) others.get(n)!.push(e)
    const bank = (lo: boolean): number => {
      const mid = (s0 + s1) / 2
      const line: number[] = [], road: number[] = [], foot: number[] = [], raised: number[] = [], here: number[] = []
      for (const [n, q] of nodeAt) {
        const s = station(q)
        if (lo ? s > mid : s < mid) continue
        // the ways of the deck's end that reach out to its end only
        if (Math.abs(s - (lo ? s0 : s1)) > Math.max(30, L * 0.2)) continue
        for (const o of others.get(n) ?? []) {
          if (o.kind === 'steps' || o.kind === 'elevator') continue
          const p = pts(o.points)
          const c = cumulative(p)
          const run = c[c.length - 1]
          const from = o.a === n
          const d = Math.min(run, 25)
          let i = 0
          while (i < p.length - 1 && (from ? c[i] : run - c[p.length - 1 - i]) < d) i++
          const k = from ? i : p.length - 1 - i
          const atNode = (from ? o.heights?.[0] : o.heights?.[o.heights.length - 1]) ?? world.ground(q.x, q.z)
          // a raised way going on in the bridge's line is the bridge going on: the N118 off the Pont de Sèvres, 10 m up, is where that end is
          const raisedWay = !!o.bridge || FREEWAY.has(o.kind ?? '')
          // (in line over its first 20 m, whatever it does later: the N118 bends away uphill)
          let n20 = 0
          while (n20 < p.length - 1 && (from ? c[n20] : run - c[p.length - 1 - n20]) < 20) n20++
          const far = p[from ? n20 : p.length - 1 - n20]
          const dx = far.x - q.x, dz = far.z - q.z
          const inLine = raisedWay && !o.foot && !light(o) && !/_link$/.test(o.kind ?? '') && Math.abs(dx * ux + dz * uz) >= 0.96 * Math.hypot(dx, dz) && off(far) <= 25
          if (inLine) line.push(atNode)
          else if (FREEWAY.has(o.kind ?? '')) continue
          // (a slip road on a bridge of its own has a height at the node, and it may be anything: only if nothing at grade says)
          else if (o.bridge) raised.push(atNode)
          // (at grade, the way's own level a little way off the abutment's hole, which is what is drawn: the ground grid is blurred with the river there)
          else (o.foot || light(o) ? foot : road).push(o.heights?.[k] ?? world.ground(p[k].x, p[k].z))
        }
        here.push(world.ground(q.x, q.z))
      }
      const v = line.length ? line : road.length ? road : foot.length ? foot : raised.length ? raised : here
      // the street's level is the highest of them: a way lower down is on the quay under the bridge, or in its hole
      return v.length ? Math.max(...v) : 0
    }
    const level = rivers.reduce((m, w) => Math.min(m, w.level), Infinity)
    const low = level + 2.5
    const rawA = bank(true), rawB = bank(false)
    // (a way along the lower quay, over an inlet or under a bridge's arch, is at the water's level and stays there)
    if ((rawA + rawB) / 2 < low) continue
    // (an end on a stair down to the port is not where the deck is: it stands clear at the bank, and the stair comes up to it)
    const a = Math.max(rawA, level + 4.5), b = Math.max(rawB, level + 4.5)
    const name = ways.find((e) => e.name && !light(e))?.name ?? ways.find((e) => e.name)?.name ?? ''
    const crownWant = Math.max(CROWNS[name] ?? ONE_DECK_CROWN, level + ONE_DECK_CLEARANCE - (a + b) / 2)
    // (what grade the line from bank to bank leaves it: the Pont Marie climbs 4 m to the Île Saint-Louis in 92)
    const crown = Math.min(crownWant, Math.max(0.3, ((ONE_DECK_GRADE - Math.abs(b - a) / L) * L) / Math.PI))
    const at = (q: Pt): number => {
      const t = Math.max(0, Math.min(1, (station(q) - s0) / L))
      return a + (b - a) * t + crown * Math.sin(Math.PI * t) ** 2
    }
    for (const e of ways) {
      e.heights = pts(e.points).map((q) => Math.round(at(q) * 100) / 100)
      out.ids.add(e.id)
      out.nodes.add(e.a)
      out.nodes.add(e.b)
    }
    /*
     * …and the slip roads that left the bridge's line, on decks of their own, come to it at the node they share. Each had been lifted on its own
     * reckoning: the N118's start at the Pont de Sèvres stood 10 m over the bridge it leaves. Eased from the deck's height back to their own, at a grade
     * a road can have; a way of the deck's own stays as it is. (A motorway's main line stays, and a step down off a stair core is not a slip.)
     */
    for (const n of nodeAt.keys()) {
      const y = deckY(n, ways)
      for (const o of others.get(n) ?? []) {
        // (a flight of steps on the deck's structure too, whatever height it stood: the stair at the Pont de Bir-Hakeim's middle, down to the Allée des Cygnes)
        if (!o.bridge || o.kind === 'elevator' || !o.heights || o.kind === 'motorway') continue
        const from = o.a === n
        const end = from ? o.heights[0] : o.heights[o.heights.length - 1]
        const step = y - end
        if (Math.abs(step) < 0.3) continue
        const c = cumulative(pts(o.points))
        const run = c[c.length - 1]
        const reach = Math.min(run, Math.max(30, Math.abs(step) / 0.06))
        o.heights = o.heights.map((h, i) => {
          const d = from ? c[i] : run - c[i]
          return d >= reach ? h : Math.round((h + step * (1 - d / reach)) * 100) / 100
        })
        out.ids.add(o.id)
      }
    }
    out.decks++
  }
  return out
}

/**
 * The Passerelle Simone-de-Beauvoir (owner's list, 2026-10-30; its Wikipedia page: "meets the high banks directly … double supports on the low quays"): four
 * arms that meet in pairs on one central span, the BnF's esplanade high on the left bank, the Parc de Bercy's terrace on the right, a quay low on each. OSM's
 * layers stood two arms up to 8 m in the air with nothing at their ends, and the central span at −2.5 m, 3.5 m over the water. Each arm now runs straight from
 * the central span to whatever way meets its far end; the span stands level half way between the two high banks, clear of the barges.
 */
function ownLevelDecks(edges: BridgeEdge[], out: { ids: Set<number>; nodes: Set<number>; decks: number }): void {
  const groups = new Map<string, BridgeEdge[]>()
  for (const e of edges) if (e.bridge && e.name && e.heights && OWN_LEVELS.test(e.name)) (groups.get(e.name) ?? groups.set(e.name, []).get(e.name)!).push(e)
  for (const ways of groups.values()) {
    const lengths = new Map(ways.map((e) => { const c = cumulative(pts(e.points)); return [e, c[c.length - 1]] as const }))
    const own = new Set(ways.map((e) => e.id))
    const at = new Map<number, BridgeEdge[]>()
    for (const e of edges) for (const n of [e.a, e.b]) if (!own.has(e.id) && !e.tunnel && e.heights?.length) (at.get(n) ?? at.set(n, []).get(n)!).push(e)
    // the central span joins two nodes each with two more of the group's ways: that is, both its ends are shared
    const degree = new Map<number, number>()
    for (const e of ways) for (const n of [e.a, e.b]) degree.set(n, (degree.get(n) ?? 0) + 1)
    const span = ways.filter((e) => (degree.get(e.a) ?? 0) >= 3 && (degree.get(e.b) ?? 0) >= 3).sort((p, q) => lengths.get(q)! - lengths.get(p)!)[0]
    if (!span) continue
    const farLevel = (e: BridgeEdge, hub: number): number => {
      const far = e.a === hub ? e.b : e.a
      const v = (at.get(far) ?? []).filter((o) => o.kind !== 'steps').map((o) => {
        // (the far end of the short way that meets it: its own end at the node may have been lifted to the old arm)
        const h = o.heights!
        return o.a === far ? h[h.length - 1] : h[0]
      })
      const end = e.a === hub ? e.heights![e.heights!.length - 1] : e.heights![0]
      return v.length ? Math.max(...v) : end
    }
    const arms = ways.filter((e) => e !== span && (e.a === span.a || e.b === span.a || e.a === span.b || e.b === span.b))
    const levels = arms.map((e) => farLevel(e, e.a === span.a || e.b === span.a ? span.a : span.b))
    if (!levels.length) continue
    const sideA = arms.map((e, i) => (e.a === span.a || e.b === span.a ? levels[i] : -Infinity))
    const sideB = arms.map((e, i) => (e.a === span.b || e.b === span.b ? levels[i] : -Infinity))
    const hub = (Math.max(...sideA) + Math.max(...sideB)) / 2
    span.heights = span.heights!.map(() => Math.round(hub * 100) / 100)
    out.ids.add(span.id)
    arms.forEach((e, i) => {
      const fromA = e.a === span.a || e.a === span.b
      const c = cumulative(pts(e.points))
      const L = c[c.length - 1]
      e.heights = c.map((d) => { const t = (fromA ? d : L - d) / Math.max(L, 1); return Math.round((hub + (levels[i] - hub) * t) * 100) / 100 })
      out.ids.add(e.id)
      out.nodes.add(e.a)
      out.nodes.add(e.b)
    })
    out.decks++
  }
}
