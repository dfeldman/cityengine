/**
 * Gives the public buildings of the old city, by the records, the front of the government: no shops, balconies or shutters.
 *
 * Takes: proj, recordOf, buildings.
 */
import { unpackPoints } from '../../../../src/city/package.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  /*
   * APUR'S PUBLIC BUILDINGS OF THE OLD CITY (its `b_ee`), whatever OSM calls them: most of a government quarter is `building=yes`, and
   * had shops, balconies and shutters. No shops, which is what asks for the government's front (city/facade.ts); and the old hôtels
   * among them in stone, not in the Marais's plaster and shutters.
   */
  if (!s.recordOf) return
  let dressed = 0
  for (const b of s.buildings) {
    if ((b.minHeight ?? 0) > 2 || !/^(haussmann|marais|brick)$/.test(b.style ?? '')) continue
    const rec = s.recordOf(unpackPoints(b.ring).map((q) => s.proj.toLatLon(q))) as { use?: string; construction?: string } | null
    if (rec?.use !== 'facility' || Number(rec.construction) > 5) continue
    b.noShops = true
    if (b.style === 'marais') b.style = 'haussmann'
    dressed++
  }
  console.log(`  ${dressed} public buildings of the old city: no shops, balconies or shutters`)
}
