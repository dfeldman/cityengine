/**
 * Makes the ways that meet a deck far above them flights of steps.
 *
 * Takes: kept, layerCaps.
 */
import { stairsAtDeckEnds } from '../../../../tools/defense-decks.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  const st = stairsAtDeckEnds(s.kept.filter((e) => !e.authored), s.layerCaps)
  if (st.length) console.log(`  ${st.length} ways made or re-sloped as flights up to a deck far above them (stairsAtDeckEnds)`)
}
