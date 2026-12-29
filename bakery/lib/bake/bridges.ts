import { meetDecks } from './deck-meetings.ts'
import { type Pt, cross, cumulative, densify, inside, pts } from './polylines.ts'
import { oneDeck } from './river-bridges.ts'

export interface BridgeEdge {
  id: number
  a: number
  b: number
  points: number[]
  heights?: number[]
  bridge?: boolean
  tunnel?: boolean
  layer?: number
  foot?: boolean
  /** OSM `highway`, so a freeway chain can be told from an ordinary bridge (BUGS.md #157) */
  kind?: string
  name?: string
  /** lifted to meet a deck: said outright, for the renderer (city/package.ts isRaised) */
  ramp?: boolean
}

export interface BridgeWorld {
  /** water polygons, each with its surface level */
  water: { ring: Pt[]; level: number }[]
  /** the ground under a point */
  ground: (x: number, z: number) => number
  /** water that runs UNDERGROUND (a canal in a tunnel): a "bridge" over it is a street over the vault, at grade */
  buried?: Pt[][]
  /** foot bridges near these points take at most this layer (Region.footBridgeLayers, in local metres) */
  layerCaps?: { x: number; z: number; radius: number; layer: number }[]
  /** the railways drawn at the surface (not on a viaduct): a bridge over one clears a train (`RAIL_CLEARANCE`) */
  rails?: { points: number[]; layer?: number }[]
  /** the ground is lidar (an MNT, bare earth): it has no bridge in it, so it dips to the quay road under an abutment */
  liftAbutments?: boolean
  /** decks a model draws (Region.straightDecks): a straight line from bank to bank, no crown and no clearance over what is under */
  straight?: Set<number>
}

/** above the water's surface: with the old city's 2.5 m drop to the river, a gentle 1 m hump over its quays */
const CLEARANCE_WATER = 3.5
const PER_LAYER = 5.5
/** over a railway at the surface: a train and its contact wire under the deck */
const RAIL_CLEARANCE = 5.8
export const RAMP = 60
const MAX_HUMP_GRADE = 0.06
/** A freeway through a city runs elevated or in a cut, not at grade (BUGS.md #157). */
export const FREEWAY = new Set(['motorway', 'trunk', 'motorway_link', 'trunk_link'])
/** An urban freeway's minimum clearance where nothing under it says otherwise: a plain overcrossing, not a
 *  culvert's 2 m default (the `over: 'nothing'` case in `bridgeRise`, tuned for a footbridge). */
const FREEWAY_MIN_RISE = 6
/** A freeway chain longer than this is a viaduct, not a hump: ease up near a real at-grade end and hold a
 *  level deck between, rather than crest once in the middle (see `bridgeHeights`). */
const VIADUCT_LENGTH = 200
const VIADUCT_EASE = 80
/** A viaduct whose ends stand further apart in height than this follows the slope between them, not the higher end's level
 *  (the Périphérique from Porte de Vanves down to Issy, 2026-11-05: held at the Vanves end's 24.9 m for 1.5 km, then 21 m down in 100 m) */
const VIADUCT_SLOPE_FROM = 4

/**
 * Consecutive bridge edges as one bridge. OSM splits a long bridge at every node another way touches (the
 * Brooklyn Bridge promenade is six edges); humped edge by edge it would be a washboard. A chain runs through
 * nodes where exactly two bridge edges meet, each edge marked with whether it runs backwards in the chain.
 */
/** chains() follows a named foot deck through a 3-way junction (CHAIN_THROUGH_NAMED=0 in the env turns it off) */
const CHAIN_THROUGH_NAMED = true

function chains(deck: BridgeEdge[]): { e: BridgeEdge; reversed: boolean }[][] {
  const at = new Map<number, BridgeEdge[]>()
  for (const e of deck) for (const n of [e.a, e.b]) at.set(n, [...(at.get(n) ?? []), e])
  const used = new Set<number>()
  const out: { e: BridgeEdge; reversed: boolean }[][] = []
  const through = (n: number): boolean => (at.get(n)?.length ?? 0) === 2
  /*
   * …and a NAMED foot deck goes on through a junction of three or more onto the one way of its own name and layer (La Défense,
   * DEFENSE-WALKWAYS.md: La Jetée's ways met at a node where a side footway joined, each profiled from its own ends, and stood 27.1,
   * 30.1 and 33.1 m there — the owner's "massive drop in path" at 48.893146, 2.233859). Only when exactly one such way is left.
   */
  const namedOnward = (n: number, from: BridgeEdge): BridgeEdge | undefined => {
    if (!CHAIN_THROUGH_NAMED || !from.foot || !from.name) return undefined
    const same = (at.get(n) ?? []).filter((x) => x.id !== from.id && x.foot && x.name === from.name && (x.layer ?? 1) === (from.layer ?? 1))
    return same.length === 1 && !used.has(same[0].id) ? same[0] : undefined
  }
  for (const seed of deck) {
    if (used.has(seed.id)) continue
    used.add(seed.id)
    const chain: { e: BridgeEdge; reversed: boolean }[] = [{ e: seed, reversed: false }]
    // forward from seed.b, then backward from seed.a
    for (const dir of [1, -1] as const) {
      let node = dir === 1 ? seed.b : seed.a
      let cur = seed
      for (let guard = 0; guard < 1000; guard++) {
        const next = through(node) ? at.get(node)!.find((x) => !used.has(x.id)) : namedOnward(node, cur)
        if (!next) break
        cur = next
        used.add(next.id)
        if (dir === 1) {
          const rev = next.b === node
          chain.push({ e: next, reversed: rev })
          node = rev ? next.a : next.b
        } else {
          const rev = next.a === node
          chain.unshift({ e: next, reversed: rev })
          node = rev ? next.b : next.a
        }
      }
    }
    out.push(chain)
  }
  return out
}

/** How high a bridge edge has to rise above its higher end, and why. */
function bridgeRise(e: BridgeEdge, all: BridgeEdge[], world: BridgeWorld, ends: [number, number])
  : { rise: number; over: 'water' | 'way' | 'nothing' } {
  const p = pts(e.points)
  const cum = cumulative(p)
  const total = cum[cum.length - 1]
  // the midpoint, along the polyline
  let mid = p[0]
  for (let i = 1; i < p.length; i++) {
    if (cum[i] >= total / 2) {
      const t = (total / 2 - cum[i - 1]) / Math.max(1e-9, cum[i] - cum[i - 1])
      mid = { x: p[i - 1].x + (p[i].x - p[i - 1].x) * t, z: p[i - 1].z + (p[i].z - p[i - 1].z) * t }
      break
    }
  }
  const top = Math.max(ends[0], ends[1])
  /*
   * Over water that runs underground, a bridge is the street over the vault: at grade. OSM maps Rue
   * Saint-Sabin across the Canal Saint-Martin's tunnel under Boulevard Richard-Lenoir as bridge=yes, layer 1,
   * and counting the median's footpath as a way passing under it lifted a 5.6 m deck on a pier over the lawn.
   */
  if (world.buried?.some((r) => inside(r, mid.x, mid.z))) return { rise: 0, over: 'nothing' }
  const water = world.water.find((w) => inside(w.ring, mid.x, mid.z))
  if (water) return { rise: Math.max(0.8, Math.min(5, water.level + CLEARANCE_WATER - top)), over: 'water' }

  // a way on a lower layer passing under it
  const cap = e.foot ? world.layerCaps?.find((c) => p.some((q) => Math.hypot(q.x - c.x, q.z - c.z) < c.radius)) : undefined
  const layer = Math.min(e.layer ?? 1, cap?.layer ?? Infinity)
  let need = -Infinity
  let footOnlyUnder = false
  for (const o of all) {
    // a way below grade (a tunnel, the Pedway, Lower Wacker) is not drawn and needs no clearing: counting
    // it lifted the Loop's footbridges 11–16 m over corridors that are underground
    if (o.id === e.id || o.bridge || o.tunnel || (o.layer ?? 0) < 0 || (o.layer ?? 0) >= layer) continue
    // a way that JOINS the bridge (its own continuation, a cycle track meeting its end) touches it and does not
    // pass under it: counted, it lifted the Pont Morland 3.3 m over its own next piece (BUGS.md #31)
    if (o.a === e.a || o.a === e.b || o.b === e.a || o.b === e.b) continue
    const q = pts(o.points)
    if (o.foot && !e.foot) {
      for (let i = 1; i < p.length && !footOnlyUnder; i++) {
        for (let j = 1; j < q.length; j++) if (cross(p[i - 1], p[i], q[j - 1], q[j]) !== null) { footOnlyUnder = true; break }
      }
      continue
    }
    for (let i = 1; i < p.length; i++) {
      for (let j = 1; j < q.length; j++) {
        if (cross(p[i - 1], p[i], q[j - 1], q[j]) === null) continue
        const under = o.heights ? (o.heights[j - 1] + o.heights[j]) / 2 : world.ground(q[j].x, q[j].z)
        /*
         * A footpath under a FOOT bridge is cleared by one storey, whatever the layers say. A spiral ramp overlaps
         * itself in plan, so OSM numbers its turns layer 3, 4, 5 — and over the ground path beneath it each turn
         * was lifted 5.5 m per layer: the Market Street overpass's helix (37.752148, −122.442793) stood 36 m up on
         * a pier, when Mapillary shows one concrete deck ~5 m over the road (BUGFIX #323). Roads keep the per-layer
         * rule: the Transit Center's park is a foot bridge four layers over the streets and 18 m up. (The helix's
         * span over Market is itself tagged layer 5: that is the region's `layerCaps`, below — no rule tells
         * it from the park, whose four layers are real.)
         */
        /*
         * …and a freeway over a street in a city of lidar is one storey too, whatever layer it is mapped at (the river audit, 2026-10-30): the Boulevard Périphérique's
         * Pont Amont, mapped at layer 2, stood its outer carriageway at 20.7 m and its inner at 12.7, one deck 8 m apart.
         */
        const per = (o.foot && e.foot) || (world.liftAbutments && FREEWAY.has(e.kind ?? '')) ? 1 : Math.max(1, layer - (o.layer ?? 0))
        need = Math.max(need, under + PER_LAYER * per - top)
      }
    }
  }
  /*
   * A RAILWAY passing under it (owner, 2026-10-30: "several overpasses over the train tracks … displayed as tiny hops
   * that wouldn't actually clear a train"). The rails were not counted at all, so a road bridge over the tracks fell
   * through to the 2 m of a culvert. Measured from the ground under the rail where it crosses: a line in a trench the
   * terrain shows needs little or nothing; one the terrain has at grade lifts the deck clear of the wire.
   */
  for (const r of world.rails ?? []) {
    if ((r.layer ?? 0) >= layer) continue
    const q = pts(r.points)
    for (let i = 1; i < p.length; i++) {
      for (let j = 1; j < q.length; j++) {
        if (cross(p[i - 1], p[i], q[j - 1], q[j]) === null) continue
        need = Math.max(need, world.ground((q[j - 1].x + q[j].x) / 2, (q[j - 1].z + q[j].z) / 2) + RAIL_CLEARANCE - top)
      }
    }
  }
  if (need > -Infinity) return { rise: Math.max(0, need), over: 'way' }
  /*
   * Over nothing but footpaths — the Pont Morland over the Port de l'Arsenal promenade, which runs beneath in a
   * vault the terrain cannot show: at grade. Lifted 5.5 m over the path, it stood on ramps 60 m long with the
   * place round it painted at the foot of them (BUGS.md #31).
   */
  if (footOnlyUnder) return { rise: 0, over: 'nothing' }
  /*
   * …and a FOOT bridge over nothing inside a `footBridgeLayers` zone stands on the dalle the lidar already has (La Défense,
   * DEFENSE-WALKWAYS.md: La Jetée's west way floated 2 m over its own ends, 5 m over the garden it ends above). CAP_FLAT_RISE, 0.
   */
  return { rise: 2, over: 'nothing' }
}

/**
 * OSM tags `bridge=yes`/`layer` on some ways of a viaduct and not others — the same physical structure comes
 * through as bridge / gap / bridge (BUGS.md #157: I-280 through Mission Bay and Potrero is one continuous
 * elevated run in reality — confirmed against Caltrans' own road log and Street View, not assumed — but a
 * couple of its OSM ways carry no `bridge` or `layer` at all). Treated independently, the untagged way falls
 * back to bare ground height and the deck appears to touch down and take off again mid-run: jagged, and the
 * freeway "never changes level" because every such gap resets it to the one level it never left.
 *
 * Closed only when the gap is SANDWICHED between two bridge-tagged edges of the same freeway chain — an edge
 * at the OUTSIDE end of a chain is left alone, because that is the one place (I-280 lowering onto King
 * Street) the road genuinely does return to grade.
 */
function closeFreewayGaps(edges: BridgeEdge[]): void {
  const freeway = edges.filter((e) => FREEWAY.has(e.kind ?? ''))
  if (freeway.length === 0) return
  for (const chain of chains(freeway)) {
    for (let i = 1; i < chain.length - 1; i++) {
      const e = chain[i].e
      if (e.bridge) continue
      if (chain[i - 1].e.bridge && chain[i + 1].e.bridge) {
        e.bridge = true
        e.layer = e.layer ?? Math.max(chain[i - 1].e.layer ?? 1, chain[i + 1].e.layer ?? 1)
      }
    }
  }
}

export function bridgeHeights(edges: BridgeEdge[], world: BridgeWorld): { bridges: number; ramps: number; raised: Set<number> } {
  closeFreewayGaps(edges)
  const raised = new Set<number>()
  /** chains too short to profile on their own — revisited after the loop, in case they are inside a bridge */
  const shortChain = new Set<number>()
  // the deck height at each bridge end node, for the ramps
  const deckAt = new Map<number, number>()
  let bridges = 0
  /*
   * A SCRAP of way between two bridge pieces is bridge (owner, 2026-10-30, Pont Mirabeau: "notice the discontinuous path
   * and car in the air" — "essentially every river bridge is messed up. they all have an underpass on each side"). OSM
   * maps a River bridge as its span over the river, a short deck over the riverside road below, and between them a few
   * metres of way with no bridge tag. That scrap cut the chain, so the river span started on the ground under its end —
   * the lower quay, 5.8 m below the street — and climbed 15 m to its crest while the street met it in the air.
   */
  {
    const bridgeAt = new Map<number, number>()
    for (const e of edges) if (e.bridge) for (const n of [e.a, e.b]) bridgeAt.set(n, (bridgeAt.get(n) ?? 0) + 1)
    let joined = 0
    for (const e of edges) {
      if (e.bridge || e.tunnel || !bridgeAt.has(e.a) || !bridgeAt.has(e.b)) continue
      const q = pts(e.points)
      let L = 0
      for (let i = 1; i < q.length; i++) L += Math.hypot(q[i].x - q[i - 1].x, q[i].z - q[i - 1].z)
      if (L >= 8) continue
      e.bridge = true
      joined++
    }
    if (joined) console.log(`  bridges: ${joined} scraps of way between bridge pieces joined to their bridges`)
  }
  /*
   * THE HOLE UNDER AN ABUTMENT (owner, 2026-10-30, the Pont de Puteaux, 48.878156, 2.243674). Bare earth has no bridge in it: where
   * the deck comes ashore it reads the quay road passing beneath, so the bridge's end stood at -7 m and the street it meets at
   * -1.6, the road diving into the hole and climbing out in 16 m, with spikes of parapet along it. A short way of the bridge's own
   * name that climbs away from its end like that is still the bridge: the chain then ends on the street.
   */
  if (world.liftAbutments) {
    let lifted = 0
    for (let pass = 0; pass < 3; pass++) {
      const decksAt = new Map<number, Set<string>>()
      for (const e of edges) if (e.bridge && e.name) for (const n of [e.a, e.b]) (decksAt.get(n) ?? decksAt.set(n, new Set()).get(n)!).add(e.name)
      for (const e of edges) {
        if (e.bridge || e.tunnel || e.foot || !e.name || !e.heights || e.heights.length < 2) continue
        const q = pts(e.points)
        let L = 0
        for (let i = 1; i < q.length; i++) L += Math.hypot(q[i].x - q[i - 1].x, q[i].z - q[i - 1].z)
        if (L >= 45) continue
        const first = e.heights[0], last = e.heights[e.heights.length - 1]
        const away = decksAt.get(e.a)?.has(e.name) ? last - first : decksAt.get(e.b)?.has(e.name) ? first - last : -1
        if (away < 1.5 || away / Math.max(L, 1) < 0.08) continue
        e.bridge = true
        e.layer ??= 1
        lifted++
      }
    }
    if (lifted) console.log(`  bridges: ${lifted} ways out of the hole under an abutment joined to their bridges`)
  }
  const deckEdges = edges.filter((e) => e.bridge)
  for (const e of deckEdges) densify(e, world)
  /*
   * ---- FREEWAY JUNCTIONS IN THE AIR (2026-10-05, the Central Freeway at Bryant and Division)
   *
   * A chain ends wherever three deck edges meet, and each chain eased down to the GROUND height at its ends — right for
   * a viaduct's touchdown, wrong where three freeway decks meet 7 m up: the Central Freeway's westbound deck and two
   * ramps all came down to the street at their shared node, in the middle of the Bryant/Division junction, and the
   * deck's fascia stood across Bryant Street as a wall. So a node where only freeway decks meet, three or more, is a
   * junction in the air: its height is the highest top of the chains that meet there, and those chains end AT it.
   */
  const ends = (chain: { e: BridgeEdge; reversed: boolean }[]): [number, number] => {
    const first = chain[0]
    const end = chain[chain.length - 1]
    return [first.reversed ? first.e.b : first.e.a, end.reversed ? end.e.a : end.e.b]
  }
  const deckAtNode = new Map<number, BridgeEdge[]>()
  for (const e of deckEdges) for (const n of [e.a, e.b]) deckAtNode.set(n, [...(deckAtNode.get(n) ?? []), e])
  /*
   * …and not only a freeway's (owner, 2026-10-30, the Pont de Sully: "sunk into the bridge"). Where a River bridge's own
   * sidewalks, mapped as foot bridges, meet its roadway in mid-river, three deck edges meet, the chains end there, and each
   * was eased down to the GROUND under that node — the river: the Pont de Sully's deck dipped to −3.7 m between banks at
   * +0.7 and the boulevard. A node where three or more deck edges meet and no way at grade touches it is in the air,
   * whatever the class of road.
   */
  const atGrade = new Set<number>()
  for (const e of edges) if (!e.bridge && !e.tunnel) { atGrade.add(e.a); atGrade.add(e.b) }
  const airJunction = (n: number): boolean => {
    const es = deckAtNode.get(n) ?? []
    return es.length >= 3 && (es.every((x) => FREEWAY.has(x.kind ?? '')) || !atGrade.has(n))
  }
  const allChains = chains(deckEdges)
  const junctionY = new Map<number, number>()
  for (const chain of allChains) {
    if (!chain.every(({ e }) => FREEWAY.has(e.kind ?? ''))) continue
    const [na, nb] = ends(chain)
    if (!airJunction(na) && !airJunction(nb)) continue
    const fe = chain[0].e, le = chain[chain.length - 1].e
    const fp = pts(fe.points), lp = pts(le.points)
    const fh = fe.heights ?? fp.map((q) => world.ground(q.x, q.z))
    const lh = le.heights ?? lp.map((q) => world.ground(q.x, q.z))
    const g0 = chain[0].reversed ? fh[fh.length - 1] : fh[0]
    const g1 = chain[chain.length - 1].reversed ? lh[0] : lh[lh.length - 1]
    let rise = FREEWAY_MIN_RISE
    for (const { e } of chain) rise = Math.max(rise, bridgeRise(e, edges, world, [g0, g1]).rise)
    const top = Math.max(g0, g1) + rise
    for (const n of [na, nb]) if (airJunction(n)) junctionY.set(n, Math.max(junctionY.get(n) ?? -Infinity, top))
  }
  for (const chain of allChains) {
    // the chain as one polyline: each edge's points in travel order, with its distance from the chain start
    const segs = chain.map(({ e, reversed }) => {
      const p = pts(e.points)
      const h = e.heights ?? p.map((q) => world.ground(q.x, q.z))
      return { e, reversed, p: reversed ? [...p].reverse() : p, h: reversed ? [...h].reverse() : h }
    })
    let acc = 0
    const starts: number[] = []
    for (const sg of segs) {
      starts.push(acc)
      acc += cumulative(sg.p)[sg.p.length - 1]
    }
    const L = acc
    const last = segs[segs.length - 1]
    const g0 = segs[0].h[0]
    const g1 = last.h[last.h.length - 1]
    if (chain.some(({ e }) => world.straight?.has(e.id))) {
      segs.forEach((sg, k) => {
        const hs = cumulative(sg.p).map((c) => Math.round((g0 + (g1 - g0) * (L > 0 ? (starts[k] + c) / L : 0)) * 100) / 100)
        sg.e.heights = sg.reversed ? hs.reverse() : hs
        raised.add(sg.e.id)
      })
      bridges++
      continue
    }
    const isFreeway = chain.every(({ e }) => FREEWAY.has(e.kind ?? ''))
    // (an end at a junction in the air is that junction's height, not the ground's: see above)
    const [na, nb] = ends(chain)
    const j0 = junctionY.get(na)
    const j1 = junctionY.get(nb)
    const h0 = j0 ?? g0
    const h1 = j1 ?? g1
    let rise = 0
    // a bridge chain of a few metres is a culvert or a scrap of a bridge's pavement: it follows the ground
    if (L >= 12) for (const sg of segs) rise = Math.max(rise, bridgeRise(sg.e, edges, world, [g0, g1]).rise)
    // …unless it turns out to sit inside a structure the rest of this loop raises: see the second pass below
    else for (const sg of segs) shortChain.add(sg.e.id)
    if (isFreeway) rise = Math.max(rise, FREEWAY_MIN_RISE)
    const top = Math.max(Math.max(g0, g1) + rise, j0 ?? -Infinity, j1 ?? -Infinity)
    const hump = Math.PI * rise / Math.max(1, L) <= MAX_HUMP_GRADE
    // a viaduct holds a level deck and eases only near a genuine at-grade end — a single mid-span crest
    // (right, for a River bridge a few hundred metres long) would put a several-hundred-metre-tall hill under
    // a kilometres-long freeway run instead of the flat elevated run it actually is
    const viaduct = isFreeway && L > VIADUCT_LENGTH
    // (…and at a grade a road has: the Périphérique came off the Pont Aval at 30%, 15 m down in the 80 m allowed here, to the ground at the Quai d'Issy)
    const sloped = viaduct && Math.abs(h0 - h1) > VIADUCT_SLOPE_FROM
    const ease = world.liftAbutments ? Math.min(L / 2.2, Math.max(VIADUCT_EASE, ((sloped ? top - Math.max(h0, h1) : top - Math.min(h0, h1))) / 0.05)) : Math.min(VIADUCT_EASE, L / 3)
    segs.forEach((sg, k) => {
      const cum = cumulative(sg.p)
      const hs = cum.map((c) => {
        const t = L > 0 ? (starts[k] + c) / L : 0
        if (viaduct) {
          const d = starts[k] + c
          // the higher end's clearance carried down the line between the ends
          const deck = sloped ? top - Math.max(h0, h1) + h0 + (h1 - h0) * t : top
          let v = deck
          if (d < ease) v = h0 + (deck - h0) * (1 - Math.cos(Math.PI * (d / ease))) / 2
          else if (L - d < ease) v = h1 + (deck - h1) * (1 - Math.cos(Math.PI * ((L - d) / ease))) / 2
          return Math.round(v * 100) / 100
        }
        const base = h0 + (h1 - h0) * t
        const v = hump ? base + (top - base) * (1 - Math.cos(2 * Math.PI * t)) / 2 : top
        return Math.round(v * 100) / 100
      })
      sg.e.heights = sg.reversed ? hs.reverse() : hs
      raised.add(sg.e.id)
      bridges++
    })
    // a footbridge's ends are in buildings or on stairs, not ramps down to the pavement: a skyway 16 m up
    // ramped 60 m to the ground came out as an embankment down the middle of the street
    if (!hump && !segs.every((sg) => sg.e.foot)) {
      const first = chain[0]
      const end = chain[chain.length - 1]
      const a = first.reversed ? first.e.b : first.e.a
      const b = end.reversed ? end.e.a : end.e.b
      // (a sloped viaduct has eased to its ends' own heights there: a ramp up to `top` stood 21 m over its end)
      for (const [node, y] of [[a, sloped ? h0 : top], [b, sloped ? h1 : top]] as const) deckAt.set(node, Math.max(deckAt.get(node) ?? -Infinity, y))
    }
  }

  /*
   * ---- A BRIDGE'S FOOTWAYS BELONG TO ITS ROADWAY (BUGS.md #217, second pass)
   *
   * The Golden Gate's two sidewalks came out at -30 to -35 while its deck sits near -17: THIRTEEN TO
   * EIGHTEEN METRES BELOW the structure they are bolted to, and 12 m apart from each other. The owner rode
   * it — *"on the west side you're actually biking meters underneath the bridge"*.
   *
   * The cause is that every chain is profiled in its own right above: its own end heights from the ground,
   * its own rise from `bridgeRise`, its own hump-or-level decision. A suspension bridge's carriageway gets
   * a rise worth hundreds of metres of span; a footway bolted to its side, split by OSM into its own ways,
   * gets whatever its own ends happen to say. Two footways and a carriageway that are physically ONE
   * STRUCTURE end up with three unrelated profiles.
   *
   * So: a raised FOOT chain takes its height from the nearest raised CARRIAGEWAY point, where one runs
   * alongside it. Proximity and nothing else — a footway that merely crosses a bridge is metres away at one
   * point and far away at the rest, so it never qualifies; a sidewalk runs within a deck's half-width for
   * its whole length. This is the "they are one structure" idea that `coversRaised` expresses for drawing,
   * applied to heights.
   */
  const ALONGSIDE = 25
  // (each point with its way's direction there: a footway only joins a roadway it runs ALONG — Mariposa Street's 43 m
  //  sidewalk passes under I-280, every point of it within 25 m of the freeway, and was lifted 15 m onto its deck)
  /*
   * …and a bridge's cycle tracks are the same deck, and all of it meets at its ends (owner, 2026-10-30, the Pont du Carrousel, 48.860091,
   * 2.333402: "bridge appears to have a gap with the quay"). OSM's five ways over it came out as five decks: the roadway from −2.8 m (its
   * south end on the lower quay in the lidar, while the four other decks at that node stood at +0.5 to +2.5) to −0.1, a footway and a cycle
   * track at a flat 3.1, another pair at 1.1, a white sheet of parapets across the end of the Rue du Louvre. Where the ground is lidar,
   * a roadway's end sunk under the others at a node comes up to them, eased along its length, and the cycle tracks follow the roadway
   * as the footways do.
   */
  const onDeck = (e: BridgeEdge): boolean => !!e.foot || (!!world.liftAbutments && e.kind === 'cycleway')
  if (world.liftAbutments) {
    const atNode = new Map<number, number>()
    for (const e of deckEdges) {
      if (onDeck(e) || !raised.has(e.id) || !e.heights) continue
      atNode.set(e.a, Math.max(atNode.get(e.a) ?? -Infinity, e.heights[0]))
      atNode.set(e.b, Math.max(atNode.get(e.b) ?? -Infinity, e.heights[e.heights.length - 1]))
    }
    let met = 0
    for (const chain of allChains) {
      if (chain.some(({ e }) => onDeck(e) || !e.heights)) continue
      const line = chain.map(({ e, reversed }) => ({ e, reversed, c: cumulative(pts(e.points)) }))
      const L = line.reduce((a, q) => a + q.c[q.c.length - 1], 0)
      if (L < 40) continue
      const [na, nb] = ends(chain)
      const first = line[0], last = line[line.length - 1]
      const y0 = first.reversed ? first.e.heights![first.e.heights!.length - 1] : first.e.heights![0]
      const y1 = last.reversed ? last.e.heights![0] : last.e.heights![last.e.heights!.length - 1]
      const up0 = (atNode.get(na) ?? y0) - y0 > 1.5 ? atNode.get(na)! - y0 : 0
      const up1 = (atNode.get(nb) ?? y1) - y1 > 1.5 ? atNode.get(nb)! - y1 : 0
      if (!up0 && !up1) continue
      let run = 0
      for (const { e, reversed, c } of line) {
        const len = c[c.length - 1]
        e.heights = e.heights!.map((h, i) => {
          const d = run + (reversed ? len - c[i] : c[i])
          return Math.round((h + up0 * (1 - d / L) + up1 * (d / L)) * 100) / 100
        })
        run += len
      }
      met++
    }
    if (met) console.log(`  bridges: ${met} roadways' sunk ends met the decks at their nodes`)
  }
  const carriage: { x: number; z: number; y: number; ux: number; uz: number }[] = []
  for (const e of deckEdges) {
    if (onDeck(e) || !raised.has(e.id) || !e.heights) continue
    const p = pts(e.points)
    for (let i = 0; i < p.length; i++) {
      const a = p[Math.max(0, i - 1)], b = p[Math.min(p.length - 1, i + 1)]
      const l = Math.hypot(b.x - a.x, b.z - a.z) || 1
      carriage.push({ x: p[i].x, z: p[i].z, y: e.heights[i], ux: (b.x - a.x) / l, uz: (b.z - a.z) / l })
    }
  }
  let adopted = 0
  if (carriage.length > 0) {
    for (const e of deckEdges) {
      if (!onDeck(e) || !raised.has(e.id) || !e.heights) continue
      const p = pts(e.points)
      const next: number[] = []
      let hits = 0
      for (let i = 0; i < p.length; i++) {
        let best = Infinity
        let y = e.heights[i]
        const a = p[Math.max(0, i - 1)], b = p[Math.min(p.length - 1, i + 1)]
        const l = Math.hypot(b.x - a.x, b.z - a.z) || 1
        const fx = (b.x - a.x) / l, fz = (b.z - a.z) / l
        for (const c of carriage) {
          // alongside: within 30° of parallel either way
          if (Math.abs(c.ux * fx + c.uz * fz) < 0.866) continue
          const d = Math.hypot(c.x - p[i].x, c.z - p[i].z)
          if (d < best) { best = d; y = c.y }
        }
        if (best <= ALONGSIDE) { hits++; next.push(Math.round(y * 100) / 100) } else next.push(e.heights[i])
      }
      // most of it has to run alongside, or it is a footway crossing the bridge rather than part of it
      if (hits >= p.length * 0.6) {
        const before = e.heights[Math.floor(e.heights.length / 2)]
        e.heights = next
        if (Math.abs(next[Math.floor(next.length / 2)] - before) > 0.5) adopted++
      }
    }
  }
  if (adopted > 0) console.log(`  ${adopted} bridge footways lifted onto their own roadway (BUGS #217)`)

  /*
   * ---- SHORT FRAGMENTS INSIDE A RAISED STRUCTURE ARE NOT CULVERTS (BUGS.md #217)
   *
   * The `L >= 12` test above is right in general — a two-metre bridge way really is a culvert or a scrap of
   * pavement, and it should follow the ground. It is wrong for a SHORT FRAGMENT OF A LONG BRIDGE. OSM splits
   * a deck at every node another way touches, so the Golden Gate's east sidewalk comes through as chains of
   * wildly different lengths, and the short ones were draped on the sea bed: that is where its -46.7 m
   * sample came from, 12 m below its own neighbours, while the west sidewalk stayed flat. The rider floated
   * over one and not the other.
   *
   * So: a short chain whose ends meet edges that the loop above RAISED is part of that structure. Take its
   * height from those neighbours rather than from the ground. This has to be a second pass, because the
   * neighbours' heights are not known until the first one has finished.
   */
  const heightAtNode = new Map<number, number[]>()
  for (const e of deckEdges) {
    if (!raised.has(e.id) || !e.heights || e.heights.length === 0) continue
    if (shortChain.has(e.id)) continue
    const push = (n: number, v: number): void => { heightAtNode.set(n, [...(heightAtNode.get(n) ?? []), v]) }
    push(e.a, e.heights[0])
    push(e.b, e.heights[e.heights.length - 1])
  }
  let lifted = 0
  for (const e of deckEdges) {
    if (!shortChain.has(e.id) || !e.heights) continue
    const mean = (n: number): number | null => {
      const v = heightAtNode.get(n)
      return v && v.length > 0 ? v.reduce((a, b) => a + b, 0) / v.length : null
    }
    const ha = mean(e.a)
    const hb = mean(e.b)
    if (ha === null && hb === null) continue
    const y0 = ha ?? hb!
    const y1 = hb ?? ha!
    const cum = cumulative(pts(e.points))
    const L = cum[cum.length - 1]
    const before = e.heights[Math.floor(e.heights.length / 2)]
    e.heights = cum.map((c) => Math.round((y0 + (y1 - y0) * (L > 0 ? c / L : 0)) * 100) / 100)
    if (Math.abs(e.heights[Math.floor(e.heights.length / 2)] - before) > 0.5) lifted++
  }
  if (lifted > 0) console.log(`  ${lifted} short bridge fragments lifted onto their neighbours' deck (BUGS #217)`)

  const riverDecks = world.liftAbutments ? oneDeck(edges, world) : null
  if (riverDecks) {
    for (const n of riverDecks.nodes) deckAt.delete(n)
    for (const id of riverDecks.ids) raised.add(id)
    console.log(`  bridges: ${riverDecks.decks} river bridges drawn as one deck each, ${riverDecks.ids.size} ways on them`)
  }
  // ---- the ramps: outward from every raised bridge end, along ways that are not bridges, over RAMP metres
  const byNode = new Map<number, BridgeEdge[]>()
  for (const e of edges) {
    for (const n of [e.a, e.b]) {
      const list = byNode.get(n)
      if (list) list.push(e)
      else byNode.set(n, [e])
    }
  }
  let ramps = 0
  /*
   * Where a ramp must stop (the hills, Stockton at Bush, 2026-09-29): a node where a way goes UNDERGROUND — a
   * tunnel mouth. A garage's service bridge beside the Stockton Tunnel's south portal ramped the carriageway going
   * into the tunnel up to its deck, 6 m above the cut the street runs in, and everything drawn along it with it.
   */
  const mouth = (n: number): boolean => (byNode.get(n) ?? []).some((o) => o.tunnel || (o.layer ?? 0) < 0)
  for (const [start, deck] of deckAt) {
    // breadth-first by distance; each visited point gets max(current, the ramp's height there)
    const queue: { node: number; dist: number }[] = [{ node: start, dist: 0 }]
    const seen = new Map<number, number>([[start, 0]])
    while (queue.length > 0) {
      const { node, dist } = queue.shift()!
      for (const e of byNode.get(node) ?? []) {
        // only along ROADS: a road bridge's deck is reached by road. Through the footways round it the same ramp
        // reached a street the bridge never touches (only road bridges ramp at all — see `deckAt`)
        if (e.bridge || e.foot || e.tunnel) continue
        const p = pts(e.points)
        const cum = cumulative(p)
        const L = cum[cum.length - 1]
        const fromA = e.a === node
        const hs = e.heights ?? p.map((q) => world.ground(q.x, q.z))
        let changed = false
        const next = hs.map((h, i) => {
          const d = dist + (fromA ? cum[i] : L - cum[i])
          if (d >= RAMP) return h
          const g = world.ground(p[i].x, p[i].z)
          const ramp = g + (deck - g) * (1 - d / RAMP)
          if (ramp > h + 0.01) { changed = true; return Math.round(ramp * 100) / 100 }
          return h
        })
        if (changed) {
          e.heights = next
          if (!raised.has(e.id)) ramps++
          raised.add(e.id)
        }
        const other = fromA ? e.b : e.a
        const d = dist + L
        if (d < RAMP && !mouth(other) && (seen.get(other) ?? Infinity) > d) {
          seen.set(other, d)
          queue.push({ node: other, dist: d })
        }
      }
    }
  }
  /*
   * ---- THE FOOT WAYS OFF A DECK meet it (owner, 2026-10-30, the river bridges: "they all have an underpass on each side";
   * the scan of the lidar bake, 2026-10-30: 995 bridge ends more than 1.5 m off a way that meets them, most of them foot
   * ways). The stairs down to a lower quay and the pavement stubs at a bridge's end were levelled with the streets before
   * the deck was lifted, and the ramps above follow roads only, so the foot way stood 2–6 m under the deck at the node
   * they share: a step down into nothing (the Pont de Sully, +2.7 against −1.4). Each one's end at a deck node now takes
   * the deck's height there, eased back into its own over up to 15 m — a flight of steps steeply, as steps are
   * (`meetDecks`, below; run again by the bake after a modelled bridge's deck is conformed to its model).
   */
  for (const id of meetDecks(edges, false, world.liftAbutments)) raised.add(id)
  return { bridges, ramps, raised }
}

export function deckY(n: number, ways: BridgeEdge[]): number {
  for (const e of ways) {
    if (e.a === n) return e.heights![0]
    if (e.b === n) return e.heights![e.heights!.length - 1]
  }
  return 0
}
