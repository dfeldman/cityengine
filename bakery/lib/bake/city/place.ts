/**
 * Lays the map's own metres, and takes the settings of its region.
 *
 * Leaves: proj, streetRegion, layerCaps.
 */
import { Projection } from '../../../../src/city/geo.ts'
import { region } from '../../../../src/city/region.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec } = given
  s.proj = new Projection(spec.centre)
  s.streetRegion = region(spec.region)
  s.layerCaps = (s.streetRegion.footBridgeLayers ?? []).map((c) => ({ ...s.proj.toLocal({ lat: c.lat, lon: c.lon }), radius: c.radius, layer: c.layer }))
}
