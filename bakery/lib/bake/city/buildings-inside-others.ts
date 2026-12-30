/**
 * Pulls buildings that stand inside others in by a hand's width, so that their walls do not coincide.
 *
 * Takes: buildings, audit.
 */
import { insetNested } from '../../city-model/buildings/nesting.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  /*
   * The road and pavement polygons used to be unioned here, offline, with a polygon clipper. That produced
   * exactly the right shapes and failed on roughly one tile in six — and a failed tile is a street with no
   * road surface in it. The renderer now paints the same result as ordered layers instead
   * (`render/city.ts`), which cannot fail, so the bake no longer computes them.
   */

  // a building mapped inside another pulled in a hand's width, so their shared walls stop z-fighting — here,
  // over the whole city: per streamed tile the pair were often in different tiles and never met (BUGS.md #24)
  // the audit trail, grouped by rule so a systematically wrong style is one sort away (docs/archive/BUILDINGS.md)
  const byRule = new Map<string | number, number>()
  for (const row of s.audit) { const r = row[7]; byRule.set(r, (byRule.get(r) ?? 0) + 1) }
  console.log(`  ${s.audit.length} buildings classified by ${byRule.size} rules`)

  const nested = insetNested(s.buildings)
  s.buildings.length = 0
  for (const b of nested) s.buildings.push(b)
}
