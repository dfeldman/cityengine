/**
 * Gives the streets that are one lane wide by their class the parking lane along the kerb that they have, where the houses leave
 * room.
 *
 * Takes: kept, buildings.
 */
import type { Given, State } from './state.ts'
import { parkingLanes } from '../street-fit.ts'

export function pass(s: State, _given: Given): void {
  parkingLanes(s.kept, s.buildings)
}
