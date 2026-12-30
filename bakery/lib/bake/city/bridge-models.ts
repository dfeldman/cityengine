/**
 * Takes the ways over a modelled bridge to the height of the model's deck. Changes the heights of the streets.
 *
 * Takes: bandAny, kept, groundAt.
 */
import type { Given, State } from './state.ts'
import { type ModelDecks, conformWithUndo, describe } from '../bridge-models.ts'
import { meetDecks } from '../deck-meetings.ts'
import { resolve } from 'node:path'
import type { AuthoredWays } from '../authored-ways.ts'
import { ROOT } from '../root.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, params, fixes } = given
  /*
   * The ways over a MODELLED bridge take the model's deck heights, and the chain off each end of it is regraded to
   * meet them (lib/city-model/streets/bridge-decks.ts, lib/bake/bridge-models.ts): the Golden Gate's roadway and sidewalks, both
   * decks of the Bay Bridge and the ramps on Rincon Hill. Before the cuts are carved: a deck that comes out of a
   * hill below the ground (the Bay Bridge's lower roadway, east of the Yerba Buena tunnel) is a `cut`, and the
   * ground is brought down to it. What it changed is kept (`decks-undo.json`), for `--decks`.
   */
  // (a table of decks has formulas in it and belongs to the models the game draws: the recipe names the module)
  const [file, table] = params['bridge-decks'].split('#')
  const decls = file ? (await import(resolve(ROOT, file)))[table] as ModelDecks : undefined
  const deckWork = conformWithUndo(decls, fixes<AuthoredWays>('authored-ways')?.ridden ?? [], spec.region ?? spec.id, spec.centre, s.kept, s.groundAt)
  if (deckWork) console.log(`  bridge decks: ${describe(deckWork.report)}`)
  // …and the ways meeting a deck the model moved meet it again (lib/bake/bridges.ts `meetDecks`: Pont au Change, the Alma)
  if (deckWork) {
    const met = meetDecks(s.kept.filter((e) => !e.authored && !s.bandAny(e)), false, params['raised-approaches'])
    if (met.length) console.log(`  ${met.length} ways met their modelled bridge's conformed deck`)
  }
}
