/**
 * Drops the foot ways that run along a railway track.
 *
 * Takes: kept, rails.
 */
import { footWaysOnTracks } from '../old-tools.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  // (the river city: nor on the tracks, with nothing under them: tools/rail-levels.ts `footWaysOnTracks`)
  const onTracks = footWaysOnTracks(s.kept, s.rails)
  if (onTracks.size) {
    const keepE = s.kept.filter((e) => !onTracks.has(e.id))
    s.kept.length = 0
    for (const e of keepE) s.kept.push(e)
  }
  console.log(`  ${onTracks.size} foot ways dropped that ran along a railway track`)
}
