/**
 * Adds plain buildings beyond the edge of the map, so that the city does not end in a field.
 *
 * Takes: proj, reg, ext, withLevels, buildings.
 * Leaves: fringe.
 */
import { chooseStyle } from '../../city-model/buildings/facade.ts'
import { packPoints } from '../../city-model/package.ts'
import getBuildingParamsFromOSMTags from '../../city-model/buildings/streets-gl/osm/getBuildingParamsFromOSMTags.ts'
import { detailBboxOf, detailOf } from '../place.ts'
import { roofFor, styleFor } from '../building-tags.ts'
import { area, ccw, centroidOf } from '../rings.ts'
import type { Given, State } from './state.ts'
import { detailTest, regionBbox, regionsOf } from '../detail-regions.ts'
import { type Bbox, type OsmWay, overpassTiled } from '../osm-answers.ts'
import { fringeQuery } from '../osm-queries.ts'

/** how far beyond the box the fringe of plain massing reaches, metres */
const FRINGE = 700
/** …and beyond each detail region (docs/archive/VERSAILLES.md: 300 m is ~10k buildings round the ride to Versailles) */
const REGION_FRINGE = 300

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less } = given
  // ---- the fringe: the buildings beyond the box, as massing, so the city does not end in a field
  s.fringe = []
  {
    const cityIds = new Set(s.buildings.map((b) => b.id))
    /*
     * In four strips round the box — north and south the full width, east and west between them — because
     * the whole 2.8 km square in one query timed out on every Overpass server. Each strip is cached on its own.
     */
    const inner = detailBboxOf(spec)
    const outer = detailBboxOf(spec, FRINGE)
    const strips: Bbox[] = [
      { south: inner.north, north: outer.north, west: outer.west, east: outer.east },
      { south: outer.south, north: inner.south, west: outer.west, east: outer.east },
      { south: inner.south, north: inner.north, west: outer.west, east: inner.west },
      { south: inner.south, north: inner.north, west: inner.east, east: outer.east },
    ]
    const fringeWays: OsmWay[] = []
    const seen = new Set<number>()
    for (const strip of strips) {
      const f = await overpassTiled(fringeQuery, strip, 1500, 4000).catch((e) => {
        less('osm', e); console.warn(`  fringe strip: not fetched (${(e as Error).message.split('\n')[0].slice(0, 120)})`)
        return { ways: [] as OsmWay[] }
      })
      for (const w of f.ways) if (!seen.has(w.id)) { seen.add(w.id); fringeWays.push(w) }
    }
    /*
     * …and round each DETAIL REGION, `REGION_FRINGE` deep (owner, 2026-11-04: "we'll need low-detail or fringe massing
     * around the new sections"): the towns beside the parks as massing, so the forest does not end in a field. Only
     * outside every region and the detail box — inside them the city's own buildings stand.
     */
    const inDetail = detailTest(spec)
    const regionFringe = new Set<number>()
    for (const r of regionsOf(spec)) {
      const f = await overpassTiled(fringeQuery, regionBbox(r, REGION_FRINGE), 1500, 4000).catch((e) => {
        less('osm', e); console.warn(`  fringe round ${r.name}: not fetched (${(e as Error).message.split('\n')[0].slice(0, 120)})`)
        return { ways: [] as OsmWay[] }
      })
      for (const w of f.ways) {
        if (seen.has(w.id) || !w.geometry || w.geometry.length < 4) continue
        const g = w.geometry.slice(0, -1)
        const lat = g.reduce((a, q) => a + q.lat, 0) / g.length, lon = g.reduce((a, q) => a + q.lon, 0) / g.length
        if (inDetail(lat, lon) || !inDetail(lat, lon, REGION_FRINGE)) continue
        seen.add(w.id); fringeWays.push(w); regionFringe.add(w.id)
      }
    }
    // the box the strips' buildings must lie outside: the DETAIL box where the box was grown for regions (the river city's grew
    // over its own west strip), the box itself elsewhere (the bay city's east strip is inside its box, and stays out)
    const shut = regionsOf(spec).length ? detailOf(spec) : s.ext
    for (const w of fringeWays) {
      if (!w.geometry || w.geometry.length < 4 || w.tags['building:part']) continue
      // not one the city already has: a building straddling the box's edge came back from both queries
      if (cityIds.has(w.id)) continue
      const ring = w.geometry.slice(0, -1).map((g) => s.proj.toLocal(g))
      if (ring.length < 3 || area(ring) < 20) continue
      const c = centroidOf(ring)
      // only outside the box: inside it the city's own buildings stand
      if (!regionFringe.has(w.id) && c.x >= -shut.west && c.x <= shut.east && c.z >= -shut.south && c.z <= shut.north) continue
      const ccwRing = ccw(ring)
      const own = s.withLevels(w.tags, ring, w.id)
      const p = getBuildingParamsFromOSMTags(own.tags) as {
        buildingLevels?: number; buildingHeight?: number; buildingFacadeMaterial?: string
        buildingRoofType?: string; buildingRoofHeight?: number; buildingRoofDirection?: number
      }
      const styleId = styleFor(w.tags, () => chooseStyle({ levels: p.buildingLevels, height: p.buildingHeight,
        material: p.buildingFacadeMaterial, building: w.tags.building }, spec.styles, w.id))
      const height = p.buildingHeight ?? (p.buildingLevels ?? s.reg.defaultLevels.residential) * 3.2
      const roof = roofFor(w.tags, p, styleId, ccwRing, w.id)
      s.fringe.push({ id: w.id, ring: packPoints(ccwRing), height: Math.round(height * 10) / 10, style: styleId,
        roof: roof.roof, roofHeight: roof.roofHeight, roofColour: roof.roofColour })
    }
    console.log(`  fringe: ${s.fringe.length} buildings in the ${FRINGE} m round the box`
      + (regionFringe.size ? `, ${regionFringe.size} fetched round the detail regions` : ''))
  }
}
