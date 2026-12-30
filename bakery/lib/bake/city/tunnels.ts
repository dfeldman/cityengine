/**
 * Bores the street tunnels.
 *
 * Takes: proj, bandAt, streetRegion, kept, fx0, fz0, fcols, frows, fineGround, zones, groundAt.
 * Leaves: lidSlabsOut.
 */
import { inRing as inRingTT } from '../../city-model/ground/terrain-tweaks.ts'
import { zonesAt } from '../../city-model/zones.ts'
import { sampleGridF } from '../relief.ts'
import { FINE_STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'
import { deckZoneRings } from '../deck-zone-rings.ts'
import { boreTunnels } from '../tunnels.ts'

export function pass(s: State, _given: Given): void {
  s.lidSlabsOut = []
  const { rings: dzRings } = deckZoneRings(s.streetRegion.deckZones ?? [], s.bandAt, (q) => s.proj.toLocal(q))
  // street tunnels under a hill: their own mouth-to-mouth profile, and `bore` — ridden and drawn (lib/bake/tunnels.ts)
  const bores = boreTunnels(s.kept, s.groundAt,
    (name, why) => console.log(why.startsWith('the street') ? `  ${name}: ${why}` : `  tunnel not ridden: ${name} — ${why}`),
    // (the fine ground, where a trench into a mouth shows — lib/bake/tunnels.ts TRENCH_RUN — and only the LIDAR's: the
    //  zoom-15 ground has blurred hollows by every underpass that are no trench, and lowered Geary's and Stockton's)
    (() => {
      const lidar = s.zones.filter((zn) => zn.props.lidar)
      return (x: number, z: number): number => zonesAt(lidar, x, z).length ? sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, x, z) : NaN
    })(),
    // (and the fine ground everywhere, for the cover a bore keeps under it: the fill over it reads the fine grid too)
    (x, z) => sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, x, z),
    // (…but not where a later pass lays the ground over the fill — the river's band's multi-level pass, a deck zone: no hill shows
    //  there, and a dip only buried the Tunnel des Tuileries under the river's level)
    (x, z) => s.bandAt(x, z) || dzRings.some((r: number[]) => r.length > 0 && inRingTT(r, x, z)))
  if (bores.size > 0) console.log(`  ${bores.size} street-tunnel ways made rideable bores (their pavements included)`)
}
