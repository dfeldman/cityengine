/**
 * Sets the widths the region measured by hand, then fits the streets between the buildings. Changes the width and pavement of the
 * streets.
 *
 * Takes: proj, streetRegion, kept, buildings.
 */
import { applyStreetWidths } from '../../../../tools/street-paint.ts'
import { fitMainRoads, fitStreetsBetweenBuildings, kerbToKerbRegion, parisParkingLanes } from '../street-fit.ts'
import { pavementForNA } from '../street-tags.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  // (a region's own measure of a street, where OSM's lanes are wrong: before the fit, which only ever shrinks)
  if (s.streetRegion.streetWidths?.length) {
    const n = applyStreetWidths(s.kept, s.streetRegion.streetWidths.map((r) => ({ street: r.street, width: r.width,
      walk: r.walk ?? pavementForNA(r.width), from: s.proj.toLocal({ lat: r.from[0], lon: r.from[1] }), to: s.proj.toLocal({ lat: r.to[0], lon: r.to[1] }) })))
    console.log(`  street widths by hand: ${n.join(' / ')} edges`)
  }
  if (s.streetRegion.streetWidth === 'carriageway') fitStreetsBetweenBuildings(s.kept, s.buildings)
  if (s.streetRegion.roadPaint === 'paris') parisParkingLanes(s.kept, s.buildings)
  // (after the parking lanes, which widen a secondary without looking at a contre-allée beside it: Avenue Kléber)
  if (!kerbToKerbRegion(s.streetRegion)) fitMainRoads(s.kept, s.buildings)
}
