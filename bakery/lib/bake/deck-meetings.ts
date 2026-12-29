/** Where a deck ends: the ends of ways that meet there get one height, and the street behind climbs to it. */
import { type BridgeEdge, RAMP } from './bridges.ts'
import { cumulative, pts } from './polylines.ts'

/** foot-bridge ends meeting at one node inside a footBridgeLayers zone come to one level (ALIGN_DECK_ENDS=0 turns it off) */
const ALIGN_DECK_ENDS = true
/** …when they stand at most this far apart, eased back over at most ALIGN_EASE m of each way (and half its length) */
const ALIGN_MAX_STEP = 8
const ALIGN_EASE = 20

/**
 * ONE LEVEL WHERE FOOT DECKS MEET (La Défense, DEFENSE-WALKWAYS.md). `bridgeHeights` profiles each chain from its own ends, and nothing
 * reconciles two bridge ends at one node: at La Jetée's junction (-7178,3628) the deck and its side footway stood 27.1, 30.1 and 33.1.
 * Inside a `layerCaps` zone, the foot-bridge ends at a node within ALIGN_MAX_STEP of each other all take the highest, eased back into
 * each way's own profile. Mutates `edges`; returns the ids changed.
 */
export function alignDeckEnds(edges: BridgeEdge[], caps: { x: number; z: number; radius: number }[]): number[] {
  if (!ALIGN_DECK_ENDS || !caps.length) return []
  const at = new Map<number, { e: BridgeEdge; fromA: boolean; x: number; z: number }[]>()
  for (const e of edges) {
    if (!e.bridge || !e.foot || !e.heights || e.heights.length < 2) continue
    const p = e.points
    for (const [n, fromA, x, z] of [[e.a, true, p[0], p[1]], [e.b, false, p[p.length - 2], p[p.length - 1]]] as const) {
      if (!caps.some((c) => Math.hypot(x - c.x, z - c.z) < c.radius)) continue
      ;(at.get(n) ?? at.set(n, []).get(n)!).push({ e, fromA, x, z })
    }
  }
  const changed = new Set<number>()
  for (const ends of at.values()) {
    if (ends.length < 2) continue
    const hs = ends.map(({ e, fromA }) => fromA ? e.heights![0] : e.heights![e.heights!.length - 1])
    const top = Math.max(...hs), low = Math.min(...hs)
    if (top - low < 0.05 || top - low > ALIGN_MAX_STEP) continue
    ends.forEach(({ e, fromA }, k) => {
      const step = top - hs[k]
      if (step < 0.05) return
      const cum = cumulative(pts(e.points)), L = cum[cum.length - 1], ease = Math.max(0.5, Math.min(ALIGN_EASE, L / 2))
      e.heights = e.heights!.map((h, i) => {
        const d = fromA ? cum[i] : L - cum[i]
        return d >= ease ? h : Math.round((h + step * (1 - d / ease)) * 100) / 100
      })
      changed.add(e.id)
    })
  }
  return [...changed]
}

/**
 * Every way that meets a bridge deck at a node, and stands off it by a step a stair or a short ramp takes (0.3–6 m), meets
 * it: its end at the node takes the deck's height, eased back into its own — over up to 15 m for a foot way, up to 30 m for
 * a road (owner, 2026-10-30: the river bridges "all have an underpass on each side"; the Port de Javel's ramp roads stood
 * 2.9 m under Pont Mirabeau's deck). Mutates `edges`; returns the ids it changed. Run after `bridgeHeights` and again after
 * a modelled bridge's deck is conformed to its model (bridge-models.ts), which moves the deck after the first pass.
 */
export function meetDecks(edges: BridgeEdge[], upOnly = false, rampOn = false): number[] {
  const changedIds: number[] = []
  const deckEnd = new Map<number, number>()
  for (const e of edges) {
    if (!e.bridge || !e.heights) continue
    const h = e.heights
    deckEnd.set(e.a, Math.max(deckEnd.get(e.a) ?? -Infinity, h[0]))
    deckEnd.set(e.b, Math.max(deckEnd.get(e.b) ?? -Infinity, h[h.length - 1]))
  }
  const onward = new Map<number, { deck: number; own: number }>()
  const onwardFoot = new Map<number, { deck: number; own: number }>()
  for (const e of edges) {
    if (e.bridge || e.tunnel || !e.heights) continue
    const p = pts(e.points)
    const cum = cumulative(p)
    const L = cum[cum.length - 1]
    if (L < 1) continue
    const EASE = Math.min(e.foot ? 15 : 30, L * 0.6)
    let hs = e.heights
    let changed = false
    for (const [node, fromA] of [[e.a, true], [e.b, false]] as const) {
      const deck = deckEnd.get(node)
      if (deck === undefined) continue
      const own = fromA ? hs[0] : hs[hs.length - 1]
      // (a step a flight of stairs takes — not a skyway's 16 m, whose ends are in buildings: see the footbridge rule above)
      // (…and on a river bridge a way walked up from a low island or quay: the Allée des Cygnes's foot to the Pont de Bir-Hakeim, 6.6 m, over the distance a path takes it)
      if (Math.abs(deck - own) < 0.3 || Math.abs(deck - own) > (rampOn ? 8 : 6)) continue
      // (once the ground is final: a way under its deck climbs to it, but none is taken down into the ground)
      if (upOnly && deck < own) continue
      // (a road too short to take the step at a grade you could ride: see `rampOnward`, below; and in the old city a path the bridge opens to bikes: the
      //  Allée des Cygnes's 2 m to the Pont de Grenelle's deck climbed 3 m, rose more than it ran, and the ride graph dropped it, the island's path cut off)
      if (rampOn && !e.foot && Math.abs(deck - own) / Math.max(EASE, 0.5) > STEEPEST) {
        if (Math.abs(deck - own) > Math.abs(deck - (onward.get(node)?.own ?? deck))) onward.set(node, { deck, own })
        continue
      }
      // (…and a path too short to take its step at a grade you could ride, by the ease it would get (owner, 2026-11-06, the Île Seguin's
      //  bridge ends: a 10 m footway took 4.9 m off the Pont de Sèvres's deck at 85%) — ramped on along the paths past it, as a road is)
      if (rampOn && e.foot && e.kind !== 'steps' && (Math.abs(deck - own) > Math.max(1.5, L)
        || Math.abs(deck - own) / Math.max(0.5, Math.min(Math.max(EASE, Math.abs(deck - own) / 0.1), L * 0.6)) > FOOT_STEEPEST)) {
        if (Math.abs(deck - own) > Math.abs(deck - (onwardFoot.get(node)?.own ?? deck))) onwardFoot.set(node, { deck, own })
        continue
      }
      const ease = rampOn && e.foot && e.kind !== 'steps' ? Math.min(Math.max(EASE, Math.abs(deck - own) / 0.1), L * 0.6) : EASE
      hs = hs.map((h, i) => {
        const d = fromA ? cum[i] : L - cum[i]
        return d >= ease ? h : Math.round((deck + (h - deck) * (d / ease)) * 100) / 100
      })
      changed = true
    }
    if (changed) { e.heights = hs; changedIds.push(e.id) }
  }
  if (onward.size || onwardFoot.size) {
    const byNode = new Map<number, BridgeEdge[]>()
    for (const e of edges) for (const n of [e.a, e.b]) (byNode.get(n) ?? byNode.set(n, []).get(n)!).push(e)
    for (const [node, o] of onward) changedIds.push(...rampOnward(byNode, node, o.deck, o.own))
    for (const [node, o] of onwardFoot) changedIds.push(...rampOnward(byNode, node, o.deck, o.own, true))
  }
  return changedIds
}

/** the steepest a road off a deck may take its step (…`rampOnward` lays it at `RAMP_GRADE`) */
const STEEPEST = 0.12
/** the steepest a path off a deck may take its step before it is ramped on past its far end */
const FOOT_STEEPEST = 0.15
const RAMP_GRADE = 0.07

/**
 * A ROAD TOO SHORT FOR THE STEP (owner, 2026-10-30, the Rue du Département, 48.886241, 2.363147: "bizarrely steep tiny hill here which
 * can't exist in real life - the bridge must extend further to even it out"). The deck stood at 20.6 and the 3 m of way OSM has before
 * the next node took the whole of the step down to the street at 17.3: 100%. So the ramp goes on past the node, along every road, at a
 * grade you could ride, each way's own profile lifted by what is left of the step there. Not past a tunnel mouth, as the ramps above.
 */
function rampOnward(byNode: Map<number, BridgeEdge[]>, start: number, deck: number, own: number, foot = false): number[] {
  const step = deck - own
  const reach = Math.min(RAMP, Math.abs(step) / RAMP_GRADE)
  const under = (n: number): boolean => (byNode.get(n) ?? []).some((o) => o.tunnel || (o.layer ?? 0) < 0)
  const done = new Set<BridgeEdge>()
  const changed: number[] = []
  const queue: { node: number; dist: number }[] = [{ node: start, dist: 0 }]
  while (queue.length) {
    queue.sort((a, b) => a.dist - b.dist)
    const { node, dist } = queue.shift()!
    for (const e of byNode.get(node) ?? []) {
      if (e.bridge || (foot ? !e.foot || e.kind === 'steps' : e.foot) || e.tunnel || !e.heights || done.has(e)) continue
      done.add(e)
      const c = cumulative(pts(e.points))
      const L = c[c.length - 1]
      const fromA = e.a === node
      // (the way that meets the deck, whose own end may stand a little off the others': it comes to the deck exactly)
      const base = dist === 0 ? deck - (fromA ? e.heights[0] : e.heights[e.heights.length - 1]) : step
      e.heights = e.heights.map((h, i) => {
        const d = dist + (fromA ? c[i] : L - c[i])
        return d >= reach ? h : Math.round((h + base * (1 - d / reach)) * 100) / 100
      })
      e.ramp = true
      changed.push(e.id)
      const other = fromA ? e.b : e.a
      if (dist + L < reach && !under(other)) queue.push({ node: other, dist: dist + L })
    }
  }
  return changed
}
