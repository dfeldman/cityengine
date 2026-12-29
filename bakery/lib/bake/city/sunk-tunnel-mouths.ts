/**
 * Sinks the mouths of road tunnels that no bore takes, where a street runs over them.
 *
 * Takes: proj, bandAt, streetRegion, kept.
 */
import { sinkRoadMouths } from '../../../../tools/tunnels.ts'
import type { Given, State } from './state.ts'
import { deckZoneRings } from '../deck-zone-rings.ts'

export function pass(s: State, _given: Given): void {
  // road tunnels no bore takes, with a street over the mouth: the mouth sunk under it, the road ramped down (tools/tunnels.ts)
  const { near: nearDz } = deckZoneRings(s.streetRegion.deckZones ?? [], s.bandAt, (q) => s.proj.toLocal(q))
  const drop = sinkRoadMouths(s.kept, (name, why) => console.log(`  ${name}: ${why}`), nearDz)
  if (drop.size) { const k = s.kept.filter((e) => !drop.has(e.id)); s.kept.length = 0; for (const e of k) s.kept.push(e); console.log(`  ${drop.size} near-miss joins at sunk mouths dropped`) }
}
