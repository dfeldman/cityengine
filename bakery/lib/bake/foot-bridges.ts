/** Foot bridges: which are closed to bikes, how they are joined to the streets, reach their banks and come down to them. */
import type { BridgeEdge } from './bridges.ts'
import { type Pt, pts } from './polylines.ts'

/**
 * A FOOT BRIDGE THAT IS CLOSED (`access=no`/`private`, La Défense's La Jetée, "Toujours fermé"): still drawn, never on the bike
 * ride graph (CLOSED_FOOT_BRIDGES=0 in the env rides it again). Paths, footways, pedestrian ways and steps only.
 */
export function closedFootBridge(t: Record<string, string>): boolean {
  return /^(yes|viaduct|boardwalk|cantilever)$/.test(t.bridge ?? '')
    && /^(footway|pedestrian|path|steps|cycleway)$/.test(t.highway ?? '') && /^(no|private)$/.test(t.access ?? '') && t.bicycle !== 'yes'
}

/** the unnamed foot bridges (footway, path, pedestrian) whose line crosses a motorway's or a trunk road's (the Périphérique, the A13) */
function footBridgesOverFastRoads(edges: { id: number; kind?: string; bridge?: boolean; name?: string; points: number[] }[]): Set<number> {
  const FOOT = /^(footway|path|pedestrian)$/
  const box = (q: Pt[]) => {
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const u of q) { x0 = Math.min(x0, u.x); x1 = Math.max(x1, u.x); z0 = Math.min(z0, u.z); z1 = Math.max(z1, u.z) }
    return { x0, x1, z0, z1 }
  }
  const fast = edges.filter((e) => /^(motorway|trunk)(_link)?$/.test(e.kind ?? '') && !e.bridge).map((e) => { const q = pts(e.points); return { q, ...box(q) } })
  const cross = (a: Pt, b: Pt, c: Pt, d: Pt): boolean => {
    const s = (p: Pt, q: Pt, r: Pt): number => (q.x - p.x) * (r.z - p.z) - (q.z - p.z) * (r.x - p.x)
    return s(a, b, c) * s(a, b, d) < 0 && s(c, d, a) * s(c, d, b) < 0
  }
  // (and not a road bridge's SIDEWALK: OSM leaves those unnamed too, and Porte Maillot's — Av. de Neuilly, Rue du Général Anselin, the
  //  Porte des Ternes — came out ridden beside their roads)
  const roadMids = edges.filter((e) => e.bridge && !/^(footway|path|pedestrian|cycleway|steps)$/.test(e.kind ?? '')).map((e) => {
    const m = Math.floor(e.points.length / 4) * 2
    return { x: e.points[m], z: e.points[m + 1] }
  })
  const out = new Set<number>()
  for (const e of edges) {
    if (!e.bridge || e.name || !FOOT.test(e.kind ?? '')) continue
    const m = Math.floor(e.points.length / 4) * 2
    if (roadMids.some((r) => Math.hypot(r.x - e.points[m], r.z - e.points[m + 1]) < FOOT_DECK_ROAD)) continue
    const q = pts(e.points)
    const b = box(q)
    if (fast.some((f) => f.x0 <= b.x1 && f.x1 >= b.x0 && f.z0 <= b.z1 && f.z1 >= b.z0
      && q.some((u, i) => i > 0 && f.q.some((v, j) => j > 0 && cross(q[i - 1], u, f.q[j - 1], v))))) out.add(e.id)
  }
  return out
}

/**
 * THE NAMED FOOT BRIDGES, OPEN TO BIKES (owner, 2026-10-30: "the river is a natural focal point for cyclists"; 41 of them,
 * the Pont des Arts and the Passerelles Debilly and Senghor among them, were footways and so not in the bike graph). A bridge
 * goes with the footways that join each of its ends to a way a bike rides, within `reach` metres, and only if it can be crossed
 * so: half a bridge is a dead end over the river, and the graph would prune it. Stairs do not count. Returns the ways to open.
 */
export function footBridgeLinks(edges: (Pick<BridgeEdge, 'id' | 'a' | 'b' | 'points' | 'bridge' | 'kind'> & { name?: string; trail?: boolean })[], reach = 300): Set<number> {
  const FOOT = /^(footway|path|pedestrian)$/
  const notBike = /^(footway|path|steps|track|bridleway)$/
  /*
   * A few steps on the way off a foot bridge do not stop a bike that is carried up them (the river audit, 2026-10-30: the Passerelle Debilly, named by the
   * owner, lands five metres of steps short of the Port Debilly's walk; the Passerelle Sud twelve). A flight this short is joined; a stair down a quay is not.
   */
  const SHORT_FLIGHT = 15
  const at = new Map<number, typeof edges>()
  for (const e of edges) for (const n of [e.a, e.b]) (at.get(n) ?? at.set(n, []).get(n)!).push(e)
  const rideable = (e: typeof edges[number]): boolean => !!e.trail || !notBike.test(e.kind ?? 'residential')
  const lengthOf = (e: typeof edges[number]): number => {
    const q = pts(e.points)
    let L = 0
    for (let i = 1; i < q.length; i++) L += Math.hypot(q[i].x - q[i - 1].x, q[i].z - q[i - 1].z)
    return L
  }
  const groups = new Map<string, typeof edges>()
  for (const e of edges) {
    if (e.bridge && e.name && FOOT.test(e.kind ?? '') && /^(Pont|Passerelle)\b/.test(e.name)) (groups.get(e.name) ?? groups.set(e.name, []).get(e.name)!).push(e)
  }
  /*
   * …and an UNNAMED foot bridge over a motorway or trunk: the way across the Périphérique into the Bois de Boulogne at
   * Av. du Maréchal Fayolle (way 85552459, owner 2026-12-11: "a very important route into the bois du boulogne by bike")
   * is a plain `highway=path`, and its east end, a footway beside the avenue, reads as pavement — so it dangled in the air
   * at one end of the bike graph. Each such way is its own group, under the same rule: open only if both ends reach it.
   */
  for (const id of footBridgesOverFastRoads(edges)) { const e = edges.find((x) => x.id === id)!; groups.set(`#${e.id}`, [e]) }
  /*
   * …and a pavement is not a foot bridge (the river audit, 2026-10-30). OSM names a road bridge's sidewalks for the bridge too: the Pont National,
   * Sèvres, Suresnes, Daydé, Renault, Neuilly, Invalides and Courbevoie each came out in the ride graph as a road and a footway side by side, a
   * loop joined at both ends and the rider asked which. Where a road of the same name is on a bridge the group's ways stay footways.
   */
  const roadNames = new Set(edges.filter((e) => e.bridge && e.name && !notBike.test(e.kind ?? 'residential') && e.kind !== 'cycleway' && e.kind !== 'pedestrian').map((e) => e.name))
  const open = new Set<number>()
  for (const [name, group] of groups) {
    if (roadNames.has(name)) continue
    const own = new Set(group.map((e) => e.id))
    const count = new Map<number, number>()
    for (const e of group) for (const n of [e.a, e.b]) count.set(n, (count.get(n) ?? 0) + 1)
    let ends = [...count].filter(([, c]) => c === 1).map(([n]) => n)
    // (the Passerelle Senghor's two walks are a closed lens, no node of it an end: it ends where anything else meets it)
    if (ends.length < 2) ends = [...count.keys()].filter((n) => (at.get(n) ?? []).some((o) => !own.has(o.id) && o.kind !== 'steps' && !o.bridge) || (at.get(n) ?? []).some((o) => !own.has(o.id) && !o.bridge))
    if (ends.length < 2) continue
    // (a big bridge is many ways with many ends, its stairs' landings among them: two that reach the network from opposite
    //  sides are a way across, and a piece that goes nowhere is pruned with the other stubs)
    const links = new Map<number, number[]>()
    for (const end of ends) {
      const best = new Map<number, { d: number; via: number | null; from: number | null }>([[end, { d: 0, via: null, from: null }]])
      const todo = [end]
      while (todo.length) {
        todo.sort((p, q) => best.get(p)!.d - best.get(q)!.d)
        const n = todo.shift()!
        const here = at.get(n) ?? []
        // (not on its own way: the Passerelle Nord is a pedestrian way, rideable, and its far end stopped there, a dead end on the Île Seguin)
        // (an unnamed bridge over a motorway lands in a park as often as on a street: the Bois de Boulogne's paths and tracks are
        //  ridden as off-street paths (city/ridegraph.ts `offStreetPaths`), so reaching one is reaching the network)
        if (here.some((e) => !own.has(e.id) && (rideable(e) || (name.startsWith('#') && !e.bridge && /^(path|track|bridleway)$/.test(e.kind ?? ''))))) {
          const via: number[] = []
          for (let k: number | null = n; k !== null && best.get(k)!.via !== null; k = best.get(k)!.from) via.push(best.get(k)!.via!)
          links.set(end, via)
          break
        }
        for (const e of here) {
          if (own.has(e.id) || !(FOOT.test(e.kind ?? '') || (e.kind === 'steps' && lengthOf(e) <= SHORT_FLIGHT))) continue
          const m = e.a === n ? e.b : e.a
          const d = best.get(n)!.d + lengthOf(e)
          if (d > reach || d >= (best.get(m)?.d ?? Infinity)) continue
          best.set(m, { d, via: e.id, from: n })
          todo.push(m)
        }
      }
    }
    const where = new Map<number, Pt>()
    let span = 0
    for (const e of group) {
      const q = pts(e.points)
      where.set(e.a, q[0])
      where.set(e.b, q[q.length - 1])
      for (const u of q) span = Math.max(span, Math.hypot(u.x - q[0].x, u.z - q[0].z))
    }
    const all = [...where.values()]
    for (const u of all) for (const v of all) span = Math.max(span, Math.hypot(u.x - v.x, u.z - v.z))
    const reached = [...links.keys()]
    const across = reached.some((u) => reached.some((v) => Math.hypot(where.get(u)!.x - where.get(v)!.x, where.get(u)!.z - where.get(v)!.z) >= span * 0.6))
    if (across) {
      for (const e of group) open.add(e.id)
      for (const via of links.values()) for (const id of via) open.add(id)
    }
  }
  return open
}

/** a joining foot way taken into its bridge while it stands this far over the ground (metres) at its worst… */
const FOOT_DECK_CLEAR = 0.8
/** …for at least this share of its points, */
const FOOT_DECK_SHARE = 0.3
/** and only a way this short (metres), and no further than this from the bridge's own end */
const FOOT_DECK_WAY = 60
const FOOT_DECK_REACH = 90
/** a foot bridge with a road bridge's middle this near its own (metres) is that road's sidewalk */
const FOOT_DECK_ROAD = 40

/**
 * A FOOT BRIDGE MAPPED SHORT (owner, 2026-12-11: the path bridge over the Périphérique at Av. du Maréchal Fayolle, way
 * 85552459, "renders very oddly, not actually connecting to the ground - it needs to be a bit longer… The ride graph goes into
 * the air when it connects to the footbridge, causing floating NPCs"). OSM's bridge way stopped 35 m short of the avenue: the
 * two footways that finish the approach were held at the deck's 16-17.6 m over ground falling to 12.4, with no deck drawn under
 * them. Here (only for an unnamed foot bridge over a motorway or trunk, `footBridgesOverFastRoads`, standing alone) a non-bridge foot way that meets it AT the deck's height (within half a metre), is at most
 * `FOOT_DECK_WAY` long and stands `FOOT_DECK_CLEAR` over the ground for `FOOT_DECK_SHARE` of its points becomes part of the
 * bridge, and so on outward up to `FOOT_DECK_REACH` metres, until a way is on the ground. Returns the ids taken in.
 */
export function extendFootBridges(edges: { id: number; a: number; b: number; kind?: string; bridge?: boolean; tunnel?: boolean; points: number[]; heights?: number[] }[],
  groundAt: (x: number, z: number) => number): Set<number> {
  const FOOT = /^(footway|path|cycleway|pedestrian)$/
  const at = new Map<number, typeof edges>()
  for (const e of edges) for (const n of [e.a, e.b]) (at.get(n) ?? at.set(n, []).get(n)!).push(e)
  const len = (e: typeof edges[number]): number => {
    let L = 0
    for (let i = 2; i < e.points.length; i += 2) L += Math.hypot(e.points[i] - e.points[i - 2], e.points[i + 1] - e.points[i - 1])
    return L
  }
  const endH = (e: typeof edges[number], node: number): number => node === e.a ? e.heights![0] : e.heights![e.heights!.length - 1]
  // (a foot way on a road bridge is its SIDEWALK, and the pavements beyond it follow the road's own approach: only a bridge
  //  that stands alone is extended — the same test as `rampFootBridgeEnds`; with it, 2,488 pavements in the whole city were taken)
  const roadMids = edges.filter((e) => e.bridge && !FOOT.test(e.kind ?? '') && e.kind !== 'steps').map((e) => {
    const m = Math.floor(e.points.length / 4) * 2
    return { x: e.points[m], z: e.points[m + 1] }
  })
  const over = footBridgesOverFastRoads(edges)
  const taken = new Set<number>()
  const airborne = (w: typeof edges[number]): { worst: number; air: number } => {
    let air = 0
    let worst = 0
    for (let i = 0; i < w.heights!.length; i++) {
      const over = w.heights![i] - groundAt(w.points[i * 2], w.points[i * 2 + 1])
      worst = Math.max(worst, over)
      if (over > FOOT_DECK_CLEAR) air++
    }
    return { worst, air }
  }
  for (const e of edges) {
    if (!e.bridge || e.tunnel || !e.heights?.length || !FOOT.test(e.kind ?? '') || !over.has(e.id)) continue
    const m = Math.floor(e.points.length / 4) * 2
    if (roadMids.some((r) => Math.hypot(r.x - e.points[m], r.z - e.points[m + 1]) < FOOT_DECK_ROAD)) continue
    for (const start of [e.a, e.b]) {
      // walk out from this end along foot ways held up at the deck's level; a chain is taken only where it COMES DOWN — reaches a
      // way on the ground — within reach: footways on a station's slab or a dalle (Gare du Nord, Bercy, the BnF's rail yards) never do,
      // and with them 1,324 ways in the whole city were taken
      const from = new Map<typeof edges[number], typeof edges[number]>()   // candidate way → the way before it (or e)
      const todo: { node: number; h: number; d: number; via: typeof edges[number] }[] = [{ node: start, h: endH(e, start), d: 0, via: e }]
      const landed: (typeof edges[number])[] = []
      while (todo.length) {
        const { node, h, d, via } = todo.pop()!
        for (const w of at.get(node) ?? []) {
          if (w === via || w.bridge || w.tunnel || taken.has(w.id) || from.has(w) || !w.heights?.length || !FOOT.test(w.kind ?? '')) continue
          if (Math.abs(endH(w, node) - h) > 0.5) continue
          const { worst, air } = airborne(w)
          if (worst <= FOOT_DECK_CLEAR) { if (via !== e) landed.push(via); continue }
          const L = len(w)
          if (L > FOOT_DECK_WAY || d + L > FOOT_DECK_REACH || air < w.heights.length * FOOT_DECK_SHARE) continue
          from.set(w, via)
          const far = node === w.a ? w.b : w.a
          // (a way that ends on the ground at its far end is itself the landing)
          if (Math.abs(w.heights[node === w.a ? w.heights.length - 1 : 0] - groundAt(w.points[node === w.a ? w.points.length - 2 : 0], w.points[node === w.a ? w.points.length - 1 : 1])) <= FOOT_DECK_CLEAR) { landed.push(w); continue }
          todo.push({ node: far, h: endH(w, far), d: d + L, via: w })
        }
      }
      for (let w: typeof edges[number] | undefined = landed[0]; w && w !== e; w = from.get(w)) { w.bridge = true; taken.add(w.id) }
    }
  }
  return taken
}

/**
 * A FOOT BRIDGE'S ENDS, graded down to the paths they join (owner, 2026-10-03: "footbridge at 37.753044, -122.455970
 * does not connect to the ground on either end"). `bridgeHeights` gives a bridge one level; the footbridge over
 * Clarendon Avenue is mapped as one way with its spiral ramps at both ends, so the whole of it — ramps included — stood
 * at 79.1 m, its ends 3–5 m over the paths at 75.7 and 74.0. Where an end of a foot bridge (footway, path, cycleway,
 * pedestrian; never steps) stands more than a metre over the highest non-bridge way meeting it there, the end is graded
 * down to it along the bridge's own line over `drop / 0.1` metres (at most 45 % of its length), smoothly, so the middle
 * — over the road — keeps its clearance. Returns the ids changed.
 */
export function rampFootBridgeEnds(edges: { id: number; a: number; b: number; kind?: string; foot?: boolean; bridge?: boolean; ramp?: boolean; points: number[]; heights?: number[] }[], humped = false): Set<number> {
  const at = new Map<number, number[]>()   // node → heights of the non-bridge ways ending there
  for (const e of edges) {
    if (e.bridge || !e.heights?.length) continue
    for (const [node, h] of [[e.a, e.heights[0]], [e.b, e.heights[e.heights.length - 1]]] as const) {
      const l = at.get(node) ?? []; l.push(h); at.set(node, l)
    }
  }
  // the road bridges' middles: a foot bridge alongside one is its SIDEWALK and keeps the road's level (the Fillmore
  // overpass over Geary: graded on their own, its sidewalks dipped 4 m below the road deck at both ends)
  const roadMids = edges.filter((e) => e.bridge && !e.foot && !/^(footway|path|cycleway|pedestrian|steps)$/.test(e.kind ?? '')).map((e) => {
    const m = Math.floor(e.points.length / 4) * 2
    return { x: e.points[m], z: e.points[m + 1] }
  })
  const changed = new Set<number>()
  for (const e of edges) {
    if (!e.bridge || !e.heights || e.heights.length < 3 || !/^(footway|path|cycleway|pedestrian)$/.test(e.kind ?? '')) continue
    const m = Math.floor(e.points.length / 4) * 2
    if (roadMids.some((r) => Math.hypot(r.x - e.points[m], r.z - e.points[m + 1]) < 18)) {
      // (and one a previous pass graded is put back level, at its top: not a deck that humps, as every River bridge does, whose sidewalks follow
      //  its roadway — filled to the crown they stood flat up to 4 m over it at the ends, the Pont Marie's and the Alma's, a wall each side of the road)
      if (humped) continue
      const top = Math.max(...e.heights)
      if (e.heights.some((h) => top - h > 0.05)) { e.heights.fill(top); changed.add(e.id) }
      continue
    }
    const n = e.heights.length
    const cum = [0]
    for (let i = 1; i < n; i++) cum.push(cum[i - 1] + Math.hypot(e.points[i * 2] - e.points[i * 2 - 2], e.points[i * 2 + 1] - e.points[i * 2 - 1]))
    const total = cum[n - 1]
    for (const end of [0, 1] as const) {
      const node = end === 0 ? e.a : e.b
      const there = at.get(node)
      if (!there?.length) continue
      const ground = Math.max(...there)
      const top = e.heights[end === 0 ? 0 : n - 1]
      const drop = top - ground
      if (drop <= 1) continue
      const D = Math.min(total * 0.45, drop / 0.1)
      for (let i = 0; i < n; i++) {
        const s = end === 0 ? cum[i] : total - cum[i]
        if (s >= D) continue
        const t = s / D
        const f = t * t * (3 - 2 * t)
        e.heights[i] = Math.min(e.heights[i], ground + drop * f)
      }
      changed.add(e.id)
    }
  }
  return changed
}

/**
 * WALKS OFF THE SEA BED (waterfront audit, 2026-10-04): a pier is mapped as an area (`man_made=pier`) with its walks drawn
 * over it as footways — and the footways took the ground under them, which over the bay is the flattened sea bed: 273 ways
 * baked a metre UNDER the water (Pier 7, Pier 14, the Hyde Street and Fisherman's Wharf piers, Sausalito's docks).
 * Every point of a foot way (footway, path, pedestrian, steps, cycleway) inside a fixed pier's outline goes to the pier
 * deck, `deck` m over the sea; inside a floating pier, to a float, 0.5 m over it; and any other foot-way point still
 * below the sea, to a float's height. A street is never moved. Returns the ids changed.
 */
export function liftWalksOffTheSea(edges: { id: number; kind?: string; tunnel?: boolean; bore?: boolean; bridge?: boolean; points: number[]; heights?: number[] }[],
  sea: number, piers: { ring: { x: number; z: number }[]; floating: boolean }[], deck = 3.5,
  wet?: (x: number, z: number) => boolean): Set<number> {
  const boxes = piers.map((p) => {
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const q of p.ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    return { ...p, x0, x1, z0, z1 }
  })
  const inRing = (r: { x: number; z: number }[], x: number, z: number): boolean => {
    let c = false
    for (let i = 0, j = r.length - 1; i < r.length; j = i++) {
      if ((r[i].z > z) !== (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) c = !c
    }
    return c
  }
  const within = (b: (typeof boxes)[number], x: number, z: number): boolean =>
    x >= b.x0 && x <= b.x1 && z >= b.z0 && z <= b.z1 && inRing(b.ring, x, z)
  const foot = (e: { kind?: string; tunnel?: boolean; bore?: boolean; heights?: number[] }): boolean =>
    !!e.heights && !e.tunnel && !e.bore && /^(footway|path|pedestrian|steps|cycleway)$/.test(e.kind ?? '')
  /*
   * WHICH POINTS ARE ON THE DECK. A pier outline also takes in DRY land — the Ferry Building's covers its whole plaza —
   * and lifting that walled every walk on it in. With the water (`wet`, the bake's sea and lakes: the coastline is the
   * shore) a point is on the deck when it is over the water; without it, when it is down at the water (at most 0.3 m
   * over the sea), which misses a deck the elevation tiles read as low land (the Ferry Terminal's South Basin).
   */
  const onWater = (x: number, z: number, h: number): boolean => (wet ? wet(x, z) : h <= sea + 0.3)
  /*
   * A fixed pier that LEAVES FROM LAND is level with it (2026-10-04, the South Basin): where the outline takes in dry
   * walks — the promenade, a building's arcade — its deck is the highest of them, held to 1.5–4.5 m over the sea (0.05 m
   * with the water given, where land that low is still known to be land); the
   * generic `deck` stood it 0.7 m over the promenade it joins.
   */
  const dry = boxes.map((b) => {
    if (b.floating) return null
    let top = -Infinity
    for (const e of edges) {
      if (!foot(e)) continue
      for (let i = 0; i < e.heights!.length; i++) {
        const x = e.points[i * 2], z = e.points[i * 2 + 1], h = e.heights![i]
        // (with the water given, a walk off it is LAND however low: the Wharf's ground reads 0.1 m over the sea, and
        //  Pier 45's walks were stood on the generic 3.5 m deck, a step up and down off the land — 2026-10-17)
        if (onWater(x, z, h) || (!wet && h <= sea + 0.3) || !within(b, x, z)) continue
        top = Math.max(top, h)
      }
    }
    return Number.isFinite(top) ? Math.min(sea + 4.5, Math.max(wet ? sea + 0.05 : sea + 1.5, top)) : null
  })
  const changed = new Set<number>()
  for (const e of edges) {
    if (!foot(e)) continue
    /*
     * A pier with no dry walks inside its outline gets the generic deck — unless this walk itself comes off LAND (the
     * water given): then its run over the water is level with its own dry end. Pier 45's apron by the chapel was stood
     * 3.5 m up between two points on the Wharf's ground (2026-10-17).
     */
    let ownDry = -Infinity
    if (wet) for (let i = 0; i < e.heights!.length; i++) {
      const x = e.points[i * 2], z = e.points[i * 2 + 1]
      if (!onWater(x, z, e.heights![i])) ownDry = Math.max(ownDry, e.heights![i])
    }
    const ownDeck = Number.isFinite(ownDry) ? Math.min(sea + 4.5, Math.max(sea + 0.05, ownDry)) : null
    for (let i = 0; i < e.heights!.length; i++) {
      const x = e.points[i * 2], z = e.points[i * 2 + 1], h = e.heights![i]
      if (!onWater(x, z, h)) continue
      // on a fixed deck the walk takes the deck's level exactly (a deck is flat, whatever the tiles say under it); on a
      // float, or loose on the water, it is only ever lifted
      let deckAt: number | null = null, floatAt: number | null = null
      boxes.forEach((b, k) => {
        if (!within(b, x, z)) return
        if (b.floating) floatAt = sea + 0.5
        else deckAt = Math.max(deckAt ?? -Infinity, dry[k] ?? ownDeck ?? sea + deck)
      })
      const want: number | null = deckAt ?? floatAt ?? (h < sea - 0.2 ? sea + 0.5 : null)
      if (want === null) continue
      // (a foot BRIDGE on a pier — a gangway's head, a raised walk — is only ever lifted onto it, never flattened)
      if (deckAt !== null && !e.bridge ? Math.abs(h - want) > 0.05 : h < want - 0.05) { e.heights![i] = want; changed.add(e.id) }
    }
  }
  return changed
}
