/**
 * Makes the railways, every one that runs: which of those below the street are really under something, the ground says later
 * (rail-levels-by-ground, which takes them over).
 *
 * Takes: railways, proj.
 * Leaves: rails, sunkRails, buriedRails.
 */
import { packPoints } from '../../../../src/city/package.ts'
import { railRecord } from '../old-tools.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  s.rails = []
  s.sunkRails = []
  s.buriedRails = []
  for (const w of s.railways) {
    if (!w.geometry || w.geometry.length < 2) continue
    const got = railRecord(w.tags, w.id, packPoints(w.geometry.map((g) => s.proj.toLocal(g))))
    if (got.rail) (got.fate === 'sunk' ? s.sunkRails : s.rails).push(got.rail)
    else if (got.buried) s.buriedRails.push({ points: packPoints(w.geometry.map((g) => s.proj.toLocal(g))) })
  }
  console.log(`  ${s.rails.length} railways`)
}
