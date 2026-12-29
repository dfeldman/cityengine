/**
 * Merges the cycle lanes drawn beside a bridge's roadway into it.
 *
 * Takes: kept.
 */
import { mergeBridgeLanes } from '../../../../tools/bridges.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  const merged = mergeBridgeLanes(s.kept)
  if (merged.lanes) {
    s.kept.length = 0
    for (const e of merged.edges) s.kept.push(e)
    console.log(`  bridges: ${merged.lanes} cycle lanes merged into their roadways, ${merged.stubs} stubs of lane gone`)
  }
}
