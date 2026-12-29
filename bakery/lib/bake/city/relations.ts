/**
 * Makes buildings and areas from multipolygon relations: courtyard blocks, rivers, parks with holes.
 *
 * Takes: proj, superseded, classify, recordOf, withLevels, buildings, inferredCount, named, areas, areaRels.
 */
import { chooseStyle } from '../../../../src/city/facade.ts'
import { packPoints } from '../../../../src/city/package.ts'
import { HUGE_AREA_SPAN, tooBigForAnArea } from '../../../../src/city/park-planting.ts'
import getBuildingParamsFromOSMTags from '../../../../src/vendor/streets-gl/osm/getBuildingParamsFromOSMTags.ts'
import { type OsmWay, innerRings, outerRings } from '../../../../tools/overpass.ts'
import { areaKind, isGarden, isRiver } from '../area-tags.ts'
import { roofFor, styleFor, worthNaming } from '../building-tags.ts'
import { area, ccw, pointInRing } from '../rings.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec } = given
  // Multipolygon relations: the Seine is one, and so is every courtyard block. Skipping them is why the
  // water shader had no water and why the Loop came back with half the buildings it should have.
  let fromRelations = 0
  let hugeAreas = 0
  for (const rel of s.areaRels) {
    const kind = areaKind({ tags: rel.tags } as OsmWay)
    const isBuilding = rel.tags.building !== undefined
    if (!kind && !isBuilding) continue
    for (const ring of outerRings(rel)) {
      const pts = ring.slice(0, -1).map((g) => s.proj.toLocal(g))
      if (pts.length < 3 || area(pts) < 40) continue
      if (isBuilding && s.superseded.has(rel.id * 2 + 1)) {
        // its `building:part`s cover it (see the loop by `outlines` above): drop the crude box, exactly as
        // a superseded way outline is dropped, and leave the parts (already pushed, with `partOf` set) to
        // stand for it
        continue
      }
      if (isBuilding) {
        const own = s.withLevels(rel.tags, pts)
        if (own.inferred) s.inferredCount++
        const p = getBuildingParamsFromOSMTags(own.tags) as {
          buildingLevels?: number; buildingHeight?: number; buildingMinHeight?: number
          buildingFacadeMaterial?: string; buildingRoofType?: string; buildingRoofHeight?: number
          buildingRoofDirection?: number
        }
        const ccwPts = ccw(pts)
        // through the region's classifier like a way (a multipolygon skipped it and drew a style at random — the Fairmont,
        // schools and 10 000 m2 Wharf blocks came out Victorian, 2026-10-03), the random mix only where it declines
        const relKind = s.classify?.({ record: s.recordOf?.(pts.map((q) => s.proj.toLatLon(q))) ?? undefined, tags: rel.tags, ring: pts,
          height: p.buildingHeight, levels: p.buildingLevels, lat: s.proj.toLatLon(pts[0]).lat, lon: s.proj.toLatLon(pts[0]).lon,
          id: rel.id * 2 + 1, area: area(pts) }) ?? null
        const styleId = relKind ? styleFor(rel.tags, () => relKind.style) : styleFor(rel.tags, () => chooseStyle({ levels: p.buildingLevels, height: p.buildingHeight,
          material: p.buildingFacadeMaterial, building: rel.tags.building }, spec.styles, rel.id))
        // its courtyards: inner rings inside this outer ring, wound clockwise (see PackedBuilding.holes)
        const courts = innerRings(rel)
          .map((h) => h.slice(0, -1).map((g) => s.proj.toLocal(g)))
          .filter((h) => h.length >= 3 && area(h) >= 12 && pointInRing(pts, h[0].x, h[0].z))
          .map((h) => packPoints([...ccw(h)].reverse()))
        s.buildings.push({
          id: rel.id * 2 + 1,   // relation ids and way ids share a space here; keep them apart
          ring: packPoints(ccwPts),
          ...(courts.length > 0 ? { holes: courts } : {}),
          style: styleId,
          levels: p.buildingLevels, height: p.buildingHeight, minHeight: p.buildingMinHeight,
          ...roofFor(rel.tags, p, styleId, ccwPts, rel.id),
          ...(own.inferred ? { levelsInferred: true as const } : {}),
        })
        if (rel.tags.name && worthNaming(rel.tags)) s.named.push({ id: rel.id * 2 + 1, tags: rel.tags, ring: ccwPts })
      } else {
        /*
         * With its holes. Île Saint-Louis is an inner ring of the Seine, and without the inner rings the
         * island was river — the buildings on it stood in the water.
         */
        const holes = innerRings(rel)
          .map((h) => h.slice(0, -1).map((g) => s.proj.toLocal(g)))
          .filter((h) => h.length >= 3 && pointInRing(pts, h[0].x, h[0].z))
          .map((h) => packPoints(h))
        // A "park" tens of kilometres across is a reserve's boundary, not a park: growing SF's box south in
        // 2026-10 brought in nature_reserve relations running 228 km down the coast, which hung the planting
        // (45 million candidate points on a 6 663-point ring) and would have greened the whole city.
        if (kind !== 'water' && tooBigForAnArea(pts)) { hugeAreas++; continue }
        s.areas.push({ kind: kind!, ring: packPoints(ccw(pts)), ...(kind === 'water' && isRiver(rel.tags) ? { river: true as const } : {}), ...(kind === 'park' && isGarden(rel.tags) ? { garden: true as const } : {}), ...(holes.length > 0 ? { holes } : {}), ...(kind === 'lot' && rel.tags.amenity === 'parking' && /^(surface)?$/.test(rel.tags.parking ?? '') ? { parking: true as const } : {}) })
      }
      fromRelations++
    }
  }
  if (fromRelations > 0) console.log(`  ${fromRelations} more from relations (multipolygons)`)
  if (hugeAreas > 0) console.log(`  ${hugeAreas} reserve-sized green relations dropped (over ${HUGE_AREA_SPAN / 1000} km across)`)
}
