/**
 * Fits the main roads between the buildings, after the parking lanes. Changes the width and pavement of the streets.
 *
 * Takes: streetRegion, kept, buildings.
 */
import { fitMainRoads, kerbToKerbRegion } from '../street-fit.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  // (after the parking lanes, which widen a secondary without looking at a contre-allée beside it: Avenue Kléber)
  if (!kerbToKerbRegion(s.streetRegion)) fitMainRoads(s.kept, s.buildings)
}
