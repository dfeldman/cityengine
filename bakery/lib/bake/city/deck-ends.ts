/**
 * Brings the ends of foot bridges to one level where they meet.
 *
 * Takes: kept, layerCaps.
 */
import { alignDeckEnds } from '../../../../tools/bridges.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  // La Défense's foot decks at BD TOPO's heights, replacing the one-storey cap where BD TOPO has them (tools/defense-decks.ts)
  /** NGF − package, measured in La Défense's zone by the BD TOPO pass; DEFENSE_DATUM when it did not run (docs/DEFENSE-WALKWAYS.md) */
  for (const e of s.kept as (typeof s.kept[number] & { _way?: number })[]) delete e._way
  {
    const aligned = alignDeckEnds(s.kept.filter((e) => !e.authored), s.layerCaps)
    if (aligned.length) console.log(`  ${aligned.length} foot-bridge ends brought to one level where they meet (alignDeckEnds)`)
  }
}
