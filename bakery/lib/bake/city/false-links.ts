/**
 * Drops the roads that end on a footbridge above or below them. After every pass that moves the mouths of tunnels.
 *
 * Takes: kept.
 */
import type { PackedEdge } from '../../../../src/city/package.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  /*
   * A ROAD that ends at a node only footways use, metres above or below it, is a false link between levels:
   * Geary's main lanes, in their cut, each ran a few metres on to a node of the Fillmore overpass's sidewalks
   * overhead, and the ride graph sent the rider up them into the air (owner, 2026-10-16). Dropped.
   */
  {
    const footY = new Map<number, number[]>(), roadAt = new Map<number, number>()
    const isFootKind = (e: PackedEdge): boolean => !!e.foot || /^(footway|path|cycleway|pedestrian|steps)$/.test(e.kind ?? '')
    for (const e of s.kept) {
      if (!e.heights?.length) continue
      for (const [nd, y] of [[e.a, e.heights[0]], [e.b, e.heights[e.heights.length - 1]]] as const) {
        // (the footway on a BRIDGE at that node: the crossings down to it from the street take the stub's own level)
        if (isFootKind(e) && e.bridge) (footY.get(nd) ?? footY.set(nd, []).get(nd)!).push(y)
        else if (isFootKind(e)) continue
        else roadAt.set(nd, (roadAt.get(nd) ?? 0) + 1)
      }
    }
    const drop = new Set<number>()
    for (const e of s.kept) {
      if (isFootKind(e) || !e.heights?.length) continue
      for (const [nd, y] of [[e.a, e.heights[0]], [e.b, e.heights[e.heights.length - 1]]] as const) {
        const f = footY.get(nd)
        if (f?.length && (roadAt.get(nd) ?? 0) === 1 && Math.min(...f.map((fy) => Math.abs(fy - y))) > 2) drop.add(e.id)
      }
    }
    if (drop.size) {
      for (let i = s.kept.length - 1; i >= 0; i--) if (drop.has(s.kept[i].id)) s.kept.splice(i, 1)
      console.log(`  roads ending on a footway at another level, dropped: ${drop.size}`)
    }
  }
}
