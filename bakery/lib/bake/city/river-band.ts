/**
 * Sets the projection from latitude and longitude to metres, and lays the band of authored levels along the river, where the region
 * has a river level.
 *
 * Takes: ways.
 * Leaves: proj, river, bandAt, bandAny, streetRegion.
 */
import { Projection } from '../../../../src/city/geo.ts'
import { region } from '../../../../src/city/region.ts'
import { bridgesQuery, outerRings } from '../../../../tools/overpass.ts'
import { type BandBridgeShape, bandDeckZones } from '../../../../tools/seine-band.ts'
import { bandOn, overpassBox } from '../osm-fetch.ts'
import type { Given, State } from './state.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less } = given
  s.proj = new Projection(spec.centre)
  // BDTOPO_ZONES=1 (tools/bdtopo-zones.ts, pilot): each hand deck zone replaced in memory by its BD TOPO version, hand facts merged
  // BDTOPO_BAND=1 (tools/seine-band.ts, 2026-11-08): ONE Seine band from BD TOPO (water + bridges), the hand zones as overrides on
  //  top; `bandAt` (local x, z) stands the inference passes down inside it (plates, deck clearance, the lower-quay shelf, sunk
  //  tunnel mouths, meetDecks)
  s.river = bandOn(spec) ? await (async () => {
    const r = region(spec.region), t0 = Date.now()
    // (bandExclude by location: the excluded bridges' OSM outlines (bridgesQuery, cached; fetched again for the outlines below)
    //  and their named bridge-tagged deck ways)
    const exN = new Set((r.bandExclude ?? []).map((q) => q.normalize('NFD').replace(/[\u0300-\u036f]/g, '').toLowerCase()))
    const isEx = (n?: string): boolean => !!n && exN.has(n.normalize('NFD').replace(/[\u0300-\u036f]/g, '').toLowerCase())
    const osmB: BandBridgeShape[] = []
    if (exN.size) {
      const got = await overpassBox(bridgesQuery, spec).catch((e) => less('osm', e, null))
      for (const w of got?.ways ?? []) if (isEx(w.tags?.name) && w.geometry) osmB.push({ name: w.tags.name!, pts: w.geometry.map((q) => s.proj.toLocal(q)), ring: true })
      for (const rl of got?.relations ?? []) if (isEx(rl.tags?.name)) for (const g of outerRings(rl)) osmB.push({ name: rl.tags.name!, pts: g.map((q) => s.proj.toLocal(q)), ring: true })
      for (const w of s.ways) if (w.tags.bridge && w.tags.bridge !== 'no' && isEx(w.tags.name) && w.geometry) osmB.push({ name: w.tags.name!, pts: w.geometry.map((q) => s.proj.toLocal(q)) })
    }
    const b = await bandDeckZones(spec.centre, spec.radius ?? 1000, r.deckZones ?? [], r.bandExclude ?? [], (lat, lon) => s.proj.toLocal({ lat, lon }), (t) => console.log(`  ${t}`), r.riverLevel, osmB)
    console.log(`  timing: seine band built in ${((Date.now() - t0) / 1000).toFixed(1)} s`)
    return { region: { ...r, deckZones: b.zones }, band: b.band }
  })() : null
  s.bandAt = (x: number, z: number): boolean => !!s.river && s.river.band.inside(x, z)
  s.bandAny = (e: { points: ArrayLike<number> }): boolean => { if (!s.river) return false; for (let i = 0; i < e.points.length; i += 2) if (s.river.band.inside(e.points[i], e.points[i + 1])) return true; return false }
  s.streetRegion = s.river ? s.river.region : region(spec.region)
}
