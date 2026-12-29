/**
 * Takes the levels along the river from the national survey: water, quays and bridges in one band of zones with levels of their
 * own. Only for a region that has a river level.
 *
 * Takes: ways, proj, river, bandAt, bandAny, streetRegion.
 */
import { overpassBox } from '../osm-fetch.ts'
import type { Given, State } from './state.ts'
import { outerRings } from '../osm-answers.ts'
import { bridgesQuery } from '../osm-queries.ts'
import { type BandBridgeShape, bandDeckZones } from '../river-band.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less } = given
  if (s.streetRegion.riverLevel === undefined) throw new Error('river-band: the region has no riverLevel')
  // ONE band from the survey (water and bridges), the hand zones as overrides on top; `bandAt` stands the inference passes down inside
  // it (plates, deck clearance, the lower-quay shelf, sunk tunnel mouths, meetDecks)
  {
    const r = s.streetRegion, t0 = Date.now()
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
    console.log(`  timing: river band built in ${((Date.now() - t0) / 1000).toFixed(1)} s`)
    s.river = { region: { ...r, deckZones: b.zones }, band: b.band }
  }
  s.bandAt = (x: number, z: number): boolean => s.river!.band.inside(x, z)
  s.bandAny = (e: { points: ArrayLike<number> }): boolean => { for (let i = 0; i < e.points.length; i += 2) if (s.river!.band.inside(e.points[i], e.points[i + 1])) return true; return false }
  s.streetRegion = s.river!.region
}
