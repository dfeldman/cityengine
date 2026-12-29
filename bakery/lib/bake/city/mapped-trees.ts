/**
 * The trees that OSM maps one by one.
 *
 * Takes: nodes, proj, areas.
 * Leaves: trees.
 */
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  s.trees = s.nodes.filter((n) => n.tags.natural === 'tree')
    .flatMap((n) => { const p = s.proj.toLocal(n); return [Math.round(p.x * 10) / 10, Math.round(p.z * 10) / 10] })
  console.log(`  ${s.areas.length} areas, ${s.trees.length / 2} mapped trees`)
}
