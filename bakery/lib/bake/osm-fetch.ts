/** Asks for OpenStreetMap by box: the detail box and regions, or the whole box. The answers are pinned downloads. */
import { region } from '../../../src/city/region.ts'
import { type CitySpec, bboxOf, detailBboxOf } from '../../../tools/cities.ts'
import { filterToRegion, mergeResults, regionBbox, regionsOf } from '../../../tools/detail.ts'
import { type Bbox, type OverpassResult, overpassTiled } from '../../../tools/overpass.ts'

export const bbox = (c: CitySpec, pad = 0): Bbox => bboxOf(c, pad)

/**
 * A DETAIL-ONLY query: over the detail box exactly as before (the same query text, so its cache answers), and over
 * each detail region's bbox, cut down to the region (tools/detail.ts `filterToRegion`; docs/VERSAILLES.md).
 */
export async function overpassDetail(query: (b: Bbox) => string, spec: CitySpec, step?: number, single?: number): Promise<OverpassResult> {
  const main = await overpassTiled(query, detailBboxOf(spec), step, single)
  const regs = regionsOf(spec)
  if (regs.length === 0) return main
  const parts = [main]
  for (const r of regs) parts.push(filterToRegion(await overpassTiled(query, regionBbox(r), step, single), r))
  return mergeResults(parts)
}

/** a query over the WHOLE box — or the detail only, where the box has no wide layer (`wide: false`: grown for regions) */
export const overpassBox = (query: (b: Bbox) => string, spec: CitySpec, step?: number, single?: number): Promise<OverpassResult> =>
  spec.wide === false ? overpassDetail(query, spec, step, single) : overpassTiled(query, bbox(spec), step, single)

/** two boxes the same, to the metre: then the wide fetch would only repeat the near one */
export const sameBox = (a: { south: number; north: number; west: number; east: number }, b: typeof a): boolean =>
  Math.abs(a.south - b.south) < 1e-6 && Math.abs(a.north - b.north) < 1e-6 && Math.abs(a.west - b.west) < 1e-6 && Math.abs(a.east - b.east) < 1e-6

/**
 * THE SEINE BAND IS THE DEFAULT (2026-11-16, owner: "make the proper bake settings the default"): a city whose region has a river
 * level (Paris) bakes with the band and the multi-level pass unless BDTOPO_BAND=0. A paris-centre bake run without the flag lost
 * the multi-level pass and lifted the Pont d'Iéna's crossings 4 m over the lidar (docs/SEINE-MULTILEVEL.md, Round 9).
 */
export function bandOn(spec: CitySpec): boolean {
  return region(spec.region).riverLevel !== undefined
}
