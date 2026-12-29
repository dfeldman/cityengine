/**
 * Reads what the property tax roll says of each parcel: year, storeys, use and construction. Gives the buildings their records.
 *
 * Takes: recordOf.
 */
import { detailBboxOf } from '../../../../tools/cities.ts'
import type { Given, State } from './state.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less } = given
  // and the city's own records, where the region has them: SF's Assessor rolls (tools/sf-parcels.ts)
  // (over a box half a kilometre wider than the detail box: Overpass returns whole buildings, so those on its edge reach
  // past it, and with the rolls cut at the same line the ~5 900 south of 37.7526 had no record and fell to the default —
  // 24th Street's houses and shops drawn as SoMa's brick lofts, 2026-10-21)
  const PAD = 0.005
  const rollBox = (b: ReturnType<typeof detailBboxOf>) => ({ south: b.south - PAD, west: b.west - PAD, north: b.north + PAD, east: b.east + PAD })
  s.recordOf = await import('../../../../tools/sf-parcels.ts').then(async (m) => m.parcelIndex(await m.fetchRolls(rollBox(detailBboxOf(spec)))))
    .catch((e: unknown) => { less('sf-property-roll', e); console.warn(`  sf-parcels: not fetched (${String(e).slice(0, 120)})`); return null })
    // the river city: every building's age and whether it is a public facility, from APUR (tools/apur.ts)
}
