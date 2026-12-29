/**
 * Takes the ways over a modelled bridge to the height of the model's deck. Changes the heights of the streets.
 *
 * Takes: bandAny, kept, groundAt.
 */
import { meetDecks } from '../../../../tools/bridges.ts'
import { conformWithUndo, describe } from '../../../../tools/deck-conform.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec, params } = given
  /*
   * The ways over a MODELLED bridge take the model's deck heights, and the chain off each end of it is regraded to
   * meet them (src/city/bridge-decks.ts, tools/deck-conform.ts): the Golden Gate's roadway and sidewalks, both
   * decks of the Bay Bridge and the ramps on Rincon Hill. Before the cuts are carved: a deck that comes out of a
   * hill below the ground (the Bay Bridge's lower roadway, east of the Yerba Buena tunnel) is a `cut`, and the
   * ground is brought down to it. What it changed is kept (`decks-undo.json`), for `--decks`.
   */
  const deckWork = conformWithUndo(spec.region ?? spec.id, spec.centre, s.kept, s.groundAt)
  if (deckWork) console.log(`  bridge decks: ${describe(deckWork.report)}`)
  // …and the ways meeting a deck the model moved meet it again (tools/bridges.ts `meetDecks`: Pont au Change, the Alma)
  if (deckWork) {
    const met = meetDecks(s.kept.filter((e) => !e.authored && !s.bandAny(e)), false, params['raised-approaches'])
    if (met.length) console.log(`  ${met.length} ways met their modelled bridge's conformed deck`)
  }
}
