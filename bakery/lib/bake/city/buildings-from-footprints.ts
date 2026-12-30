/**
 * Adds the buildings that OSM does not have, from the footprints and heights of the city's plan office.
 *
 * Takes: ways, proj, classify, buildings.
 */
import type { StyleId } from '../../city-model/buildings/facade.ts'
import { packPoints, unpackPoints } from '../../city-model/package.ts'
import { roofFor } from '../building-tags.ts'
import { landmarkClaims, landmarkSpots } from '../hand-files.ts'
import { area, ccw, pointInRing } from '../rings.ts'
import type { Given, State } from './state.ts'
import { detailTest } from '../detail-regions.ts'
import { planOfficeFootprints } from '../planning-office.ts'
import { centroid } from '../storeys.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less, params } = given
  /*
   * THE RIVER CITY: THE BUILDINGS OSM DOES NOT HAVE, from APUR's footprints (owner, 2026-10-30: OSM "gets roads but is often weird
   * on buildings" — "try … APUR footprints and heights for the river city"; and earlier, "there is almost never a visible gap
   * between buildings"). Of APUR's 128,206 footprints 13,548 have no OSM building at their centre, 9,780 of them 6 m or
   * more: the holes in the street wall. Each is added where no OSM building overlaps it at all — not at its centre, nor
   * at any of its corners pulled a little inward, nor any OSM building's corner inside it — so a landmark's claimed
   * building (hidden at run time under its model) keeps its ground clear too. Style by its period, as the classifier
   * dresses OSM's; height APUR's measured median.
   */
  const rings = await planOfficeFootprints(params['footprint-register']).catch((e: unknown) => { less('apur', e); console.warn(`  apur rings: not fetched (${String(e).slice(0, 120)})`); return [] })
  const apurIn = detailTest(spec)
  const CELL = 40
  const cellsOf = new Map<string, { x: number; z: number }[][]>()
  const file = (r: { x: number; z: number }[]): void => {
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const q of r) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    for (let gx = Math.floor(x0 / CELL); gx <= Math.floor(x1 / CELL); gx++) for (let gz = Math.floor(z0 / CELL); gz <= Math.floor(z1 / CELL); gz++) {
      const k = `${gx},${gz}`
      const l = cellsOf.get(k)
      if (l) l.push(r)
      else cellsOf.set(k, [r])
    }
  }
  for (const b of s.buildings) file(unpackPoints(b.ring))
  // …and the landmarks' ground: every way a manifest claims, whatever the bake made of it, and every entry placed by
  // point (a Villette folie came back as a generic block under its model, its own OSM way not among the buildings)
  const claimed = landmarkClaims(spec.region ?? spec.id)
  for (const w of s.ways) if (claimed.has(w.id) && w.geometry && w.geometry.length >= 4) file(w.geometry.slice(0, -1).map((g) => s.proj.toLocal(g)))
  const spots = landmarkSpots(spec.region ?? spec.id).map((sh) => ({ ...s.proj.toLocal({ lat: sh.lat, lon: sh.lon }), r: sh.r }))
  const near = (x: number, z: number): { x: number; z: number }[][] => cellsOf.get(`${Math.floor(x / CELL)},${Math.floor(z / CELL)}`) ?? []
  const covered = (x: number, z: number): boolean => near(x, z).some((r) => pointInRing(r, x, z))
  let added = 0
  rings.forEach(([period, h, facility, flat], i) => {
    if (!(h >= 3)) return
    const pts: { x: number; z: number }[] = []
    for (let k = 0; k < flat.length; k += 2) pts.push(s.proj.toLocal({ lon: flat[k], lat: flat[k + 1] }))
    if (pts.length < 3 || area(pts) < 15) return
    const c = centroid(pts)
    // (only where the city is modelled: APUR covers all of the river city, and a city whose detail is elsewhere — the Versailles
    //  test area — took 106,000 of them. the river city's detail box holds the whole survey, so there it drops nothing)
    { const g = s.proj.toLatLon(c); if (!apurIn(g.lat, g.lon)) return }
    if (covered(c.x, c.z)) return
    if (spots.some((s) => Math.hypot(s.x - c.x, s.z - c.z) < s.r + 4)) return
    if (pts.some((q) => covered(q.x + (c.x - q.x) * 0.15, q.z + (c.z - q.z) * 0.15))) return
    const others = new Set<{ x: number; z: number }[]>()
    for (const q of pts) for (const r of near(q.x, q.z)) others.add(r)
    for (const r of near(c.x, c.z)) others.add(r)
    for (const r of others) {
      const rc = centroid(r)
      if (r.some((q) => pointInRing(pts, q.x + (rc.x - q.x) * 0.15, q.z + (rc.z - q.z) * 0.15)) || pointInRing(pts, rc.x, rc.z)) return
    }
    const id = 2e12 + i * 2
    const levels = Math.max(1, Math.round((h - 1) / 3.1))
    // (as the classifier has it: city/btype.ts, by age and arrondissement)
    const at = s.proj.toLatLon(centroid(pts))
    const style: StyleId = s.classify?.({ tags: {}, ring: pts, height: h, levels, lat: at.lat, lon: at.lon, id: id % 2147483647, area: Math.abs(area(pts)),
      record: { construction: String(period), units: 0, parcels: 1, ...(facility ? { use: 'facility' } : {}) } })?.style ?? 'haussmann'
    const ring = ccw(pts)
    s.buildings.push({ id, ring: packPoints(ring), style, levels, height: h, ...roofFor({}, {}, style, ring, id) })
    file(ring)
    added++
  })
  console.log(`  APUR: ${added} buildings OSM does not have, added from their footprints (of ${rings.length})`)
}
