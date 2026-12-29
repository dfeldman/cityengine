/**
 * Lays each funicular as one straight incline from station to station, where the ground under it has a stair of walls.
 *
 * Takes: rails, groundFine.
 */
import type { Given, State } from './state.ts'
import { straightDeck } from '../rails-over-streets.ts'

export function pass(s: State, _given: Given): void {
  for (const r of s.rails) if (r.funicular) straightDeck(r, s.groundFine)
}
