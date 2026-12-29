/** Mouths of road tunnels that OSM maps only under the ground: the street before them sinks to them. */
import { unpackPoints } from '../../../src/city/package.ts'
import { CLEAR, type TunnelEdge, lengths, nearest, nearestPoint } from './tunnels.ts'

/** a road tunnel no bore takes (tools/city-portals.ts draws its mouth): these classes, as there */
const ROAD_TUNNEL = /^(motorway|trunk|primary|secondary)(_link)?$/
/** a sunk mouth's road climbs back to its own level over this far (≈7% for CLEAR) */
const SINK_RAMP = 90
/** a street counts as over the mouth if it crosses the tunnel within this far of it */
const SINK_OVER = 25
/** a near-miss join (near-misses.ts) at a sunk mouth is dropped when shorter than this: it would be a cliff */
export const SINK_STUB = 20
export const GAP_NODE_BASE = 9e14
/** a road tunnel this near a bridge deck, its whole chain no longer than this, is a road under the bridge: not sunk (0 sinks all) */
const UNDER_DECK_R = 40, UNDER_DECK_LEN = 90
/** …and only a quay road (or an unnamed piece of street): the Périphérique under an overpass, a street under a railway, still sink */
const QUAY_NAME = /^(Quai|Port|Voie|Berges?|Rampe)\b/

/**
 * SUNK MOUTHS (owner, 2026-11-05, the Voie Georges-Pompidou under the Place de l'Alma: "the road doesn't descend…
 * the route goes right through a tunnel entrance, when it is really supposed to be going over a submerged tunnel
 * entrance"). A road tunnel no bore takes is neither drawn nor ridden, but its mouth is — and the
 * road into it ran in at grade, the street over the tunnel crossing the portal at the same level. Where a street
 * crosses the tunnel near a mouth, the mouth is sunk CLEAR below it and the road in ramps down to it in a cut, so the
 * portal's headwall comes up to the street and no higher. Returns the ids of near-miss stubs to drop.
 */
export function sinkRoadMouths(edges: TunnelEdge[], report?: (name: string, why: string) => void, exempt?: (x: number, z: number) => boolean): Set<number> {
  const drop = new Set<number>()
  const byNode = new Map<number, TunnelEdge[]>()
  for (const e of edges) for (const n of [e.a, e.b]) (byNode.get(n) ?? byNode.set(n, []).get(n)!).push(e)
  const isT = (e: TunnelEdge): boolean => !!e.tunnel && !e.bore && !e.foot && ROAD_TUNNEL.test(e.kind ?? '')
  const open = (e: TunnelEdge): boolean => !e.tunnel && !e.foot && (e.layer ?? 0) >= 0 && !!e.heights?.length
  // a short road "tunnel" by a bridge deck is the road under the bridge (a quay under its bridgehead, owner 2026-11-06:
  // "not really a tunnel and don't need a terrain tweak, since the bridge deck is above") — not a mouth to sink. Short
  // is the whole tunnel chain, so the Voie Georges-Pompidou under the Alma still sinks.
  const decks = edges.filter((e) => e.bridge && !e.tunnel).map((e) => unpackPoints(e.points))
  const segD = (p: { x: number; z: number }, a: { x: number; z: number }, b: { x: number; z: number }): number => {
    const dx = b.x - a.x, dz = b.z - a.z, L = dx * dx + dz * dz
    const s = L ? Math.max(0, Math.min(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / L)) : 0
    return Math.hypot(p.x - a.x - s * dx, p.z - a.z - s * dz)
  }
  const nearDeck = (tp: { x: number; z: number }[]): number => {
    let m = Infinity
    for (const d of decks) for (let j = 1; j < d.length; j++) for (const p of tp) m = Math.min(m, segD(p, d[j - 1], d[j]))
    return m
  }
  const chainLen = (t0: TunnelEdge): number => {
    const seen = new Set([t0]), todo = [t0]
    let len = 0
    while (todo.length) {
      const t = todo.pop()!
      const tp = unpackPoints(t.points)
      len += lengths(tp)[tp.length - 1]
      for (const n of [t.a, t.b]) for (const o of byNode.get(n) ?? []) if (isT(o) && !seen.has(o)) { seen.add(o); todo.push(o) }
    }
    return len
  }
  for (const t of edges) {
    if (!isT(t)) continue
    const tp = unpackPoints(t.points)
    if (UNDER_DECK_R > 0 && (t.name ? QUAY_NAME.test(t.name) : !/^(motorway|trunk)/.test(t.kind ?? '')) && nearDeck(tp) < UNDER_DECK_R && chainLen(t) <= UNDER_DECK_LEN) { report?.(t.name ?? `tunnel ${t.id}`, 'under a bridge: left at its own level'); continue }
    for (const n of [t.a, t.b]) {
      const into = (byNode.get(n) ?? []).filter(open)
      if (!into.length) continue
      // the tunnel's first SINK_OVER metres from this mouth
      const fromN = t.a === n ? tp : [...tp].reverse()
      const fc = lengths(fromN)
      const mouth = fromN[0]
      // a mouth in a bridgehead's deck zone (deck-zones.ts): the zone grades its roads; sinking dug a pit (owner 2026-11-07)
      if (exempt?.(mouth.x, mouth.z)) { report?.(t.name ?? `tunnel ${t.id}`, `mouth at ${mouth.x.toFixed(0)},${mouth.z.toFixed(0)} by a deck zone: left at its own level`); continue }
      let top = -Infinity
      for (const o of edges) {
        if (!open(o) || o.a === n || o.b === n || /^(service|footway|cycleway|path|steps)$/.test(o.kind ?? '')) continue
        const op = unpackPoints(o.points)
        if (op.every((q) => Math.hypot(q.x - mouth.x, q.z - mouth.z) > SINK_OVER + 60)) continue
        const oc = lengths(op)
        for (let d = 2; d <= Math.min(SINK_OVER, fc[fc.length - 1]); d += 2) {
          const hit = nearest(op, oc, nearestPoint(fromN, fc, d))
          if (hit.off > (o.width ?? 8) / 2 + 1) continue
          const k = Math.min(o.heights!.length - 1, Math.round((hit.along / (oc[oc.length - 1] || 1)) * (o.heights!.length - 1)))
          top = Math.max(top, o.heights![k])
        }
      }
      if (!Number.isFinite(top)) continue
      const y = top - CLEAR
      const here = Math.min(...into.map((o) => (o.a === n ? o.heights![0] : o.heights![o.heights!.length - 1])))
      if (here <= y + 0.3) continue
      const name = t.name ?? `tunnel ${t.id}`
      // the road straight on out of the mouth ramps down to it, along its chain for SINK_RAMP metres
      const out = { x: fromN[0].x - fromN[Math.min(1, fromN.length - 1)].x, z: fromN[0].z - fromN[Math.min(1, fromN.length - 1)].z }
      const ol = Math.hypot(out.x, out.z) || 1
      let ramped = 0
      for (const o of into) {
        const op = unpackPoints(o.points)
        const len = lengths(op)[op.length - 1]
        const far = o.a === n ? o.b : o.a
        // a near-miss join or a scrap to another road: a cliff once the mouth is sunk
        if (len < SINK_STUB && (far >= GAP_NODE_BASE || n >= GAP_NODE_BASE)) { drop.add(o.id); continue }
        const away = o.a === n ? op : [...op].reverse()
        const k = Math.min(away.length - 1, 1)
        const dir = { x: away[k].x - away[0].x, z: away[k].z - away[0].z }
        if ((dir.x * out.x + dir.z * out.z) / (ol * (Math.hypot(dir.x, dir.z) || 1)) < 0.5) continue
        // walk the chain on from the mouth
        let node = n, cur: TunnelEdge | undefined = o, run = 0
        while (cur && run < SINK_RAMP) {
          const p = unpackPoints(cur.points)
          const c = lengths(p)
          const L = c[c.length - 1]
          const fromA = cur.a === node
          const start = run
          cur.heights = cur.heights!.map((h, i) => {
            const d = start + (fromA ? c[i] : L - c[i])
            if (d >= SINK_RAMP) return h
            const s = d / SINK_RAMP
            return Math.round(Math.min(h, y + (h - y) * s * s * (3 - 2 * s)) * 100) / 100
          })
          cur.cut = true
          ramped++
          run += L
          node = fromA ? cur.b : cur.a
          const prev: TunnelEdge = cur
          const next = (byNode.get(node) ?? []).filter((x) => x !== prev && open(x) && x.name === prev.name && x.kind === prev.kind)
          cur = next.length === 1 ? next[0] : undefined
        }
      }
      if (ramped) report?.(name, `mouth at ${mouth.x.toFixed(0)},${mouth.z.toFixed(0)} sunk ${(here - y).toFixed(1)} m under the street over it, ${ramped} way(s) ramped down to it`)
    }
  }
  return drop
}
