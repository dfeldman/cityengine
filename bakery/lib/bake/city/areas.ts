/**
 * Makes the areas from ways: green, water, squares, sand, traffic islands. Notes the water that runs under the ground.
 *
 * Takes: wholeBox, ways, relations, proj, streetRegion.
 * Leaves: areas, areaWays, areaRels, islands, buried.
 */
import { readFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { packPoints } from '../../../../src/city/package.ts'
import { areaKind, isGarden, isRiver } from '../area-tags.ts'
import { overpassDetail } from '../osm-fetch.ts'
import { area, ccw } from '../rings.ts'
import { ROOT } from '../root.ts'
import type { Given, State } from './state.ts'
import type { OsmWay } from '../osm-answers.ts'
import { islandsQuery, sandQuery, squaresQuery } from '../osm-queries.ts'

/** traffic islands outside this area (m²) are left out: a painted dot, or a whole mis-tagged square */
const ISLAND_MIN_AREA = 2, ISLAND_MAX_AREA = 2000

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less, params, fixes } = given
  // water that a landmark's model draws itself
  const landmarkWater = new Set((fixes<{ way: number }[]>('landmark-water') ?? []).map((w) => w.way))
  // ---- the green and the wet, and the paved squares (their own query: only as areas, never as streets)
  const squares = await overpassDetail(squaresQuery, spec).catch((e) => {
    less('osm', e); console.warn(`  squares: not fetched (${(e as Error).message.split('\n')[0].slice(0, 120)})`)
    return { ways: [] as OsmWay[], relations: [] as typeof s.relations }
  })
  // the traffic islands, on their own query (lib/bake/osm-queries.ts islandsQuery): closed rings, 2–2000 m², in local metres to 0.1 m
  const islandWays = await overpassDetail(islandsQuery, spec).catch((e) => {
    less('osm', e); console.warn(`  islands: not fetched (${(e as Error).message.split('\n')[0].slice(0, 120)})`)
    return { ways: [] as OsmWay[], relations: [] as typeof s.relations }
  })
  s.islands = []
  for (const w of islandWays.ways) {
    const g = w.geometry
    if (!g || g.length < 4 || g[0].lat !== g.at(-1)!.lat || g[0].lon !== g.at(-1)!.lon) continue
    if ((w.tags.layer && Number(w.tags.layer) !== 0) || (w.tags.bridge && w.tags.bridge !== 'no')) continue
    const pts = g.slice(0, -1).map((p) => s.proj.toLocal(p))
    let a = 0
    for (let i = 0; i < pts.length; i++) { const p = pts[i], q = pts[(i + 1) % pts.length]; a += p.x * q.z - q.x * p.z }
    if (Math.abs(a / 2) < ISLAND_MIN_AREA || Math.abs(a / 2) > ISLAND_MAX_AREA) continue
    s.islands.push(pts.flatMap((p) => [Math.round(p.x * 10) / 10, Math.round(p.z * 10) / 10]))
  }
  // …and the ones OSM leaves out, traced by hand (data/islands/<region>.json, [lat, lon] rings): kept when wholly in the box
  const handIslandsFile = params.islands && resolve(ROOT, params.islands)
  let handIslands = 0
  if (handIslandsFile) {
    for (const { ring } of (JSON.parse(readFileSync(handIslandsFile, 'utf8')) as { islands: { ring: [number, number][] }[] }).islands) {
      if (!ring.every(([lat, lon]) => lat > s.wholeBox.south && lat < s.wholeBox.north && lon > s.wholeBox.west && lon < s.wholeBox.east)) continue
      s.islands.push(ring.flatMap(([lat, lon]) => { const p = s.proj.toLocal({ lat, lon }); return [Math.round(p.x * 10) / 10, Math.round(p.z * 10) / 10] }))
      handIslands++
    }
  }
  if (s.islands.length) console.log(`  ${s.islands.length} traffic islands${handIslands ? ` (${handIslands} drawn by hand)` : ''}`)
  // the bare ground — sand and dirt — on its own query, so the street query's cache is untouched (#200)
  const bare = await overpassDetail(sandQuery, spec).catch((e) => {
    less('osm', e); console.warn(`  sand: not fetched (${(e as Error).message.split('\n')[0].slice(0, 120)})`)
    return { ways: [] as OsmWay[], relations: [] as typeof s.relations }
  })
  // …and the water OSM does not map, drawn by hand (data/water/<city>.json: a tea garden's ponds, traced from
  // the garden's own map and checked against the lidar ground — owner, 2026-10-25)
  const handWaterFile = params.ponds && resolve(ROOT, params.ponds)
  const handWater: OsmWay[] = !handWaterFile ? [] : (JSON.parse(readFileSync(handWaterFile, 'utf8')) as { ponds: { name: string; ring: [number, number][] }[] }).ponds
    .map((p, k) => ({ type: 'way' as const, id: -1 - k, nodes: [], tags: { natural: 'water', water: 'pond', name: p.name },
      geometry: [...p.ring, p.ring[0]].map(([lat, lon]) => ({ lat, lon })) }))
  if (handWater.length) console.log(`  ${handWater.length} ponds drawn by hand (${handWaterFile})`)
  s.areaWays = [...s.ways, ...squares.ways, ...bare.ways, ...handWater]
  s.areaRels = [...s.relations, ...squares.relations.filter((r) => r.tags.building === undefined),
    ...bare.relations.filter((r) => r.tags.building === undefined)]
  s.areas = []
  // and the water that runs underground: never drawn, but a "bridge" over it is at grade (lib/bake/bridges.ts)
  s.buried = []
  for (const w of s.ways) {
    const t = w.tags
    if (!(t.natural === 'water' || t.waterway === 'riverbank') || !w.geometry || w.geometry.length < 4) continue
    if ((t.tunnel && t.tunnel !== 'no') || t.location === 'underground' || t.covered === 'yes' || Number(t.layer ?? 0) < 0) {
      s.buried.push(w.geometry.slice(0, -1).map((g) => s.proj.toLocal(g)))
    }
  }
  for (const w of s.areaWays) {
    // (a pitch the region says is gone — `courtSports` 'none' — leaves no patch of turf either)
    // water a landmark lays on the ground itself: OSM's flat sheet would flood across the slope it sits on
    if (landmarkWater.has(w.id)) continue
    const kind = s.streetRegion.courtSports?.[String(w.id)] === 'none' ? null : areaKind(w)
    if (!kind || !w.geometry || w.geometry.length < 4) continue
    const ring = w.geometry.slice(0, -1).map((g) => s.proj.toLocal(g))
    if (area(ring) < 40) continue
    s.areas.push({ kind, ring: packPoints(ccw(ring)), ...(kind === 'lot' && w.tags.amenity === 'parking' && /^(surface)?$/.test(w.tags.parking ?? '') ? { parking: true as const } : {}), ...(kind === 'water' && isRiver(w.tags) ? { river: true as const } : {}), ...(kind === 'park' && isGarden(w.tags) ? { garden: true as const } : {}) })
  }
}
