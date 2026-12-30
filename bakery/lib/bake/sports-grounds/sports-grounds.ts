/**
 * Fits courts into the sports pitches, and a playground into every ground for playing.
 *
 * Takes: proj, streetRegion, areaWays.
 * Leaves: sportsCourts.
 */
import { COURT_MAX_M2, courtEligible, courtSport, fitCourt, ringArea, tileCourts } from '../../city-model/places/sports.ts'
import { pointInRing } from '../rings.ts'
import type { Given, State } from '../city/state.ts'

export function pass(s: State, given: Given): void {
  const { fixes } = given
  // red clay, though OSM gives no surface or another
  const clayPitches = new Set((fixes<{ ways: number[] }[]>('clay-courts') ?? []).flatMap((c) => c.ways))
  /*
   * ---- THE SPORTS-PITCH KIT (BUGS.md #214, lib/city-model/places/sports.ts, render/sports.ts)
   *
   * 779 of the box's 1,421 sports areas are the same object — a flat rectangle with painted lines — so the
   * bake fits a correctly-proportioned court inside each eligible pitch and files it as a POINT. It has to
   * happen here, on the whole ring: `splitPackage` clips areas at every tile border, and a court straddling
   * one would be fitted twice to two half-polygons.
   *
   * The exclusion is #214a's measured threshold — unnamed, under 5,000 m², not a stadium — plus the name of
   * any `leisure=sports_centre`/`stadium` polygon that CONTAINS the pitch (Beach Chalet Soccer Fields is a
   * sports_centre with `courts=4` whose inner pitches are unnamed).
   *
   * **A known gap, deliberately not closed today:** `cityQuery` in lib/bake/osm-queries.ts fetches
   * `leisure~^(park|garden|pitch|nature_reserve)$` and does NOT fetch `sports_centre` or `stadium`, so
   * `venues` below is empty in practice and the enclosure test cannot fire. Widening the query invalidates
   * every cached Overpass response and every osmium cut, which is not a thing to do while a four-hour bake
   * is running. The size threshold still catches the big venues on its own: no basketball, tennis,
   * pickleball or four-square polygon in the bay city cut exceeds 5,000 m², and the 21 soccer and 8
   * baseball areas that do are not drawn by the `court` part at all.
   */
  const venues = s.areaWays.filter((w) => (w.tags.leisure === 'sports_centre' || w.tags.leisure === 'stadium')
    && (w.tags.name ?? '') !== '' && w.geometry && w.geometry.length >= 4)
    .map((w) => ({ name: w.tags.name!, ring: w.geometry!.slice(0, -1).map((g) => s.proj.toLocal(g)) }))
  s.sportsCourts = []
  const courtsBySport = new Map<string, number>()
  let courtsExcluded = 0
  for (const w of s.areaWays) {
    if (w.tags.leisure !== 'pitch' || !w.geometry || w.geometry.length < 4) continue
    // (a region's own word on a pitch, by id, overrides OSM's sport AND the landmark exclusion: it was looked at)
    const told = s.streetRegion.courtSports?.[String(w.id)]
    const sport = courtSport(told ?? w.tags.sport, told !== undefined)
    if (!sport) continue
    const ring = w.geometry.slice(0, -1).map((g) => s.proj.toLocal(g))
    const m2 = ringArea(ring)
    const c = { x: ring.reduce((s, p) => s + p.x, 0) / ring.length, z: ring.reduce((s, p) => s + p.z, 0) / ring.length }
    const venue = venues.find((v) => pointInRing(v.ring, c.x, c.z))
    if (!told && !courtEligible(w.tags, m2, venue?.name)) { courtsExcluded++; continue }
    const bank = tileCourts(ring, sport)
    const one = bank ? null : fitCourt(ring, sport)
    if (!bank && !one) { courtsExcluded++; continue }
    const clay = w.tags.surface === 'clay' || clayPitches.has(w.id)
    for (const fit of bank ?? [one!]) s.sportsCourts.push({
      sport: fit.sport, x: Math.round(fit.x * 100) / 100, z: Math.round(fit.z * 100) / 100,
      heading: Math.round(fit.heading * 10000) / 10000,
      len: Math.round(fit.len * 100) / 100, wid: Math.round(fit.wid * 100) / 100,
      ...(fit.half ? { half: true as const } : {}),
      ...(clay ? { clay: true as const } : {}),
    })
    courtsBySport.set(sport, (courtsBySport.get(sport) ?? 0) + (bank?.length ?? 1))
  }
  // …and the PLAYGROUNDS (owner, 2026-10-03): every leisure=playground, fitted as its own box and furnished at run time
  // from the playground kit (render/playground.ts) — it travels with the courts as sport `playground`
  let playgrounds = 0
  for (const w of s.areaWays) {
    if (w.tags.leisure !== 'playground' || !w.geometry || w.geometry.length < 4) continue
    const ring = w.geometry.slice(0, -1).map((g) => s.proj.toLocal(g))
    if (ringArea(ring) > 6000) continue
    const fit = fitCourt(ring, 'playground')
    if (!fit) continue
    s.sportsCourts.push({ sport: 'playground', x: Math.round(fit.x * 100) / 100, z: Math.round(fit.z * 100) / 100,
      heading: Math.round(fit.heading * 10000) / 10000, len: Math.round(fit.len * 100) / 100, wid: Math.round(fit.wid * 100) / 100 })
    playgrounds++
  }
  if (playgrounds) console.log(`  ${playgrounds} playgrounds furnished`)
  if (s.sportsCourts.length || courtsExcluded) {
    console.log(`  ${s.sportsCourts.length} sports courts (${[...courtsBySport].map(([s, n]) => `${s} ${n}`).join(', ')}), `
      + `${courtsExcluded} pitches excluded (named, over ${COURT_MAX_M2} m², a venue, or too small to fit a court)`)
  }
}
