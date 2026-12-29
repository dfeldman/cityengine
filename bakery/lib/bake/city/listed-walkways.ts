/**
 * Lays the walkways of a list at the heights the lidar gave their decks (fixes/walkways.json).
 *
 * Takes: proj, kept, groundAt, walkDatum.
 */
import { applyWalkways } from '../../../../tools/defense-decks.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { fixes } = given
  // La Défense's listed walkways (data/defense-walkways.json): bridges at the lidar's decks, before the ends are aligned and the ramps sloped
  const { datum, ways } = fixes<{ datum: number; ways: Parameters<typeof applyWalkways>[1] }>('walkways')!
  const ids = applyWalkways(s.kept.filter((e) => !e.authored), ways, (lat, lon) => s.proj.toLocal({ lat, lon }), s.walkDatum ?? datum, s.groundAt)
  console.log(`  ${ids.length} listed walkways laid at the lidar's decks (applyWalkways, NGF − ${(s.walkDatum ?? datum).toFixed(2)})`)
}
