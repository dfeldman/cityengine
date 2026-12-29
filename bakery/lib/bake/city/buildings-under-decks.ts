/**
 * Caps plain buildings that reach through a deck above them.
 *
 * Takes: kept, buildings, groundAt, layerCaps.
 */
import { capUnderDecks } from '../../../../tools/defense-decks.ts'
import { landmarkClaims } from '../hand-files.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec } = given
  // generic buildings a raised deck runs through, capped under it, in the footBridgeLayers zones (tools/defense-decks.ts)
  const capped = capUnderDecks(s.buildings, s.kept, s.groundAt, landmarkClaims(spec.region ?? spec.id), (x, z) => s.layerCaps.some((c) => Math.hypot(x - c.x, z - c.z) < c.radius))
  if (capped.length) console.log(`  ${capped.length} generic buildings capped under a deck (${capped.slice(0, 8).join(', ')})`)
}
