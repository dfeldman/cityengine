/**
 * Makes both grids relative to the ground at the start point; from here on 0 is that height.
 *
 * Takes: fx0, fz0, fcols, frows, ground, fineGround.
 * Leaves: datumRaw.
 */
import { sampleGridF } from '../relief.ts'
import { FINE_STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec } = given
  /*
   * ONE datum for both grids, taken from the FINE one (BUGS.md #161: local 0 is the origin's ground, about
   * 82 m above sea level here, not sea level). If the coarse grid and the tiles were normalised against
   * different datums the city would STEP at the edge of every loaded tile — and by the height of a house,
   * because the two grids disagree about the ground at the origin by whatever the fine detail there is.
   */
  // a test area may borrow its parent city's datum (CitySpec `datum`), so its heights read the same as the parent's
  const datum = spec.datum ?? sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, 0, 0)
  s.datumRaw = datum
  for (let i = 0; i < s.ground.length; i++) s.ground[i] = Math.round((s.ground[i] - datum) * 100) / 100
  for (let i = 0; i < s.fineGround.length; i++) s.fineGround[i] = Math.round((s.fineGround[i] - datum) * 100) / 100
}
