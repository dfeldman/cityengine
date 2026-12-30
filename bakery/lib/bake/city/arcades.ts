/**
 * Cuts the galleries over the pavement out of the buildings' ground floors.
 *
 * Takes: kept, buildings.
 */
import { cutArcadeStrips } from '../../city-model/buildings/arcade-cut.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  /*
   * ARCADE CUT-BACK (owner, 2026-12-09, Rue de Rivoli): a block mapped whole from the ground AND with its raised gallery strip
   * over the street face has the strip's footprint cut out of the outline, so the gallery is open ground under the strip and
   * render/arcades.ts stands the strip on its arcade (city/arcade-cut.ts: the rule and its thresholds). ARCADE_CUT=0 off.
   */
  const ac = cutArcadeStrips(s.buildings, s.kept)
  console.log(`  arcade cut-back: ${ac.cut} gallery strips cut out of ${ac.hosts} outlines (skipped ${JSON.stringify(ac.skipped)})`)
}
