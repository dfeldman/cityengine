/**
 * Tidies the raw ways: no driving aisles inside car parks, no bridge tag where the region says a way is at grade, near misses
 * joined. Then picks the railways that trains run on, and finds the roundabouts. Changes the ways themselves: their tags, nodes
 * and points.
 *
 * Takes: ways, proj, streetRegion.
 * Leaves: streets, railways, roundabouts.
 */
import { joinNearMisses } from '../../../../tools/gaps.ts'
import type { LatLon, OsmWay } from '../../../../tools/overpass.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { params } = given
  /*
   * No driving aisles inside a surface CAR PARK (owner, 2026-10-17: "we should probably not draw roads inside parking lots
   * (since they are guesses from OSM and don't line up with the cars)"): the lot is laid out with its own stall rows and
   * parked cars (city/parking.ts). `service=parking_aisle` goes, and an untagged service way lying mostly inside a surface
   * `amenity=parking` polygon. Neither was ridden (city/ridegraph.ts NOT_A_STREET), only drawn.
   */
  const carParks = s.ways.filter((w) => w.tags.amenity === 'parking' && !/^(multi-storey|underground|rooftop)$/.test(w.tags.parking ?? '') && w.geometry && w.geometry.length >= 4)
    .map((w) => {
      const r = w.geometry!.map((g) => [g.lat, g.lon] as [number, number])
      return { r, a0: Math.min(...r.map((p) => p[0])), a1: Math.max(...r.map((p) => p[0])), o0: Math.min(...r.map((p) => p[1])), o1: Math.max(...r.map((p) => p[1])) }
    })
  const inCarPark = (lat: number, lon: number): boolean => carParks.some(({ r, a0, a1, o0, o1 }) => {
    if (lat < a0 || lat > a1 || lon < o0 || lon > o1) return false
    let c = false
    for (let i = 0, j = r.length - 1; i < r.length; j = i++) if ((r[i][0] > lat) !== (r[j][0] > lat) && lon < ((r[j][1] - r[i][1]) * (lat - r[i][0])) / (r[j][0] - r[i][0]) + r[i][1]) c = !c
    return c
  })
  const aisle = (w: OsmWay): boolean => {
    if (w.tags.highway !== 'service') return false
    if (w.tags.service === 'parking_aisle') return true
    if (w.tags.service || !w.geometry || w.geometry.length < 2) return false
    return w.geometry.filter((g) => inCarPark(g.lat, g.lon)).length / w.geometry.length > 0.6
  }
  /*
   * Ways OSM tags as bridges that a rider meets AT GRADE (region `atGrade`): Cyril Magnin Street over the sunken half of
   * Hallidie Plaza is `bridge=yes layer=1 level=0` — a street at the street's own level spanning a hole — and the bridge
   * rules lifted it and its traffic, a car riding over a bus at Market (BUGS.md #318, 2026-10-17).
   */
  for (const w of s.ways) if ((s.streetRegion.atGrade ?? []).includes(w.id)) { delete w.tags.bridge; delete w.tags.layer }
  const allStreets = s.ways.filter((w) => w.tags.highway && w.geometry && w.geometry.length === w.nodes.length)
  s.streets = allStreets.filter((w) => !aisle(w))
  console.log(`  ${allStreets.length - s.streets.length} car-park aisles left out (drawn as the lot's own stall rows)`)
  // the paths that stop a few metres short of the way they obviously run into, joined to it (tools/gaps.ts)
  const joins = joinNearMisses(s.streets, (g) => s.proj.toLocal(g))
  console.log(`  ${joins} near-miss path ends joined to the way beside them`)
  /*
   * Only the lines trains RUN on. Any `railway=` was taken, and an abandoned or razed line is a railway in OSM to the
   * end of time: the Mill Valley - Sausalito Path and the rest of the Northwestern Pacific's old bed in Marin carry
   * `railway=abandoned|razed` beside `highway=cycleway`, and Sausalito filled with trains running down its bike path
   * (owner, 2026-10-02: "Sausalito also displays with way too many trains").
   */
  const RUNNING = /^(rail|light_rail|tram|subway|narrow_gauge|funicular|monorail)$/
  // (and not industrial yard track: Sausalito's boatyard slipways are `railway=rail, service=yard, usage=industrial`)
  /*
   * …and in the river city the PETITE CEINTURE (2026-10-31, the audit of every line, tools/rail-audit.ts: it is the first line the owner names). Closed to passengers in 1934 and to
   * freight in 1993 and tagged railway=disused, 25 km of it are still rails in the open round the whole city, on their own bridges over the boulevards: drawn, with no train.
   */
  const disusedRun = params['disused-rails']
  s.railways = s.ways.filter((w) => (RUNNING.test(w.tags.railway ?? '') || (disusedRun && w.tags.railway === 'disused')) && !/^(abandoned|disused|razed|construction|proposed)$/.test(w.tags.usage ?? '')
    && !(w.tags.service === 'yard' && w.tags.usage === 'industrial'))
  /*
   * THE ROUNDABOUTS OSM MAPS (owner, 2026-10-29: "we also have to handle all the traffic circles, which is already done for
   * a few cases"): a ring of junction=roundabout road ways, joined end to end, is a place the ride graph draws as a circle
   * and its spokes (ridegraph.ts applyRoundabout) — as the seven placed by hand in city/overrides.ts are. Its centre and
   * radius from its own points; cut out to R, past the junctions round it. Only rings going most of the way round, of
   * 14 to 120 m: a mini-roundabout is an ordinary junction to a rider, and a half-mapped one is not a circle.
   */
  s.roundabouts = []
  {
    // (the river city tags its great places — the Étoile, the Nation, the Place d'Italie — junction=circular: 483 ways in the box to
    //  117 junction=roundabout, 2026-10-30; the first two bakes found 14 rings, nearly all in the suburbs)
    const rings = s.ways.filter((w) => /^(roundabout|circular)$/.test(w.tags.junction ?? '') && w.tags.highway && !/^(footway|path|cycleway|steps|pedestrian)$/.test(w.tags.highway) && w.geometry && w.geometry.length >= 2)
    const key = (g: LatLon): string => `${g.lat.toFixed(6)},${g.lon.toFixed(6)}`
    const parent = rings.map((_, i) => i)
    const find = (i: number): number => (parent[i] === i ? i : (parent[i] = find(parent[i])))
    const byEnd = new Map<string, number>()
    rings.forEach((w, i) => {
      for (const g of [w.geometry![0], w.geometry![w.geometry!.length - 1]]) {
        const k = key(g), j = byEnd.get(k)
        if (j === undefined) byEnd.set(k, i); else parent[find(i)] = find(j)
      }
    })
    const groups = new Map<number, typeof rings>()
    rings.forEach((w, i) => { const r = find(i); groups.set(r, [...(groups.get(r) ?? []), w]) })
    for (const g of groups.values()) {
      const pts = g.flatMap((w) => w.geometry!.map((q) => s.proj.toLocal(q)))
      const cx = pts.reduce((t, q) => t + q.x, 0) / pts.length, cz = pts.reduce((t, q) => t + q.z, 0) / pts.length
      const r = pts.reduce((t, q) => t + Math.hypot(q.x - cx, q.z - cz), 0) / pts.length
      // round, and most of the way round: its points' bearings from the centre cover at least 300°
      const bins = new Set(pts.map((q) => Math.floor(((Math.atan2(q.z - cz, q.x - cx) + Math.PI) / (2 * Math.PI)) * 12) % 12))
      const spread = pts.reduce((t, q) => t + Math.abs(Math.hypot(q.x - cx, q.z - cz) - r), 0) / pts.length
      if (r < 14 || r > 120 || bins.size < 10 || spread > r * 0.35) continue
      const ll = s.proj.toLatLon({ x: cx, z: cz })
      const name = g.find((w) => w.tags.name)?.tags.name
      s.roundabouts.push({ lat: +ll.lat.toFixed(6), lon: +ll.lon.toFixed(6), r: Math.round(r), R: Math.round(r + Math.max(30, r * 0.6)), ...(name ? { name } : {}) })
    }
    console.log(`  ${s.roundabouts.length} roundabouts from OSM's junction=roundabout rings (of ${groups.size} ring groups)`)
  }
}
