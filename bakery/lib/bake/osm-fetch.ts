/** Asks for OpenStreetMap by box: the detail box and regions, or the whole box. The answers are pinned downloads. */
import { bboxOf, detailBboxOf } from './place.ts'
import { filterToRegion, mergeResults, regionBbox, regionsOf } from './detail-regions.ts'
import type { CitySpec } from './map-spec.ts'
import { type Bbox, type OverpassResult, overpassTiled } from './osm-answers.ts'

export const bbox = (c: CitySpec, pad = 0): Bbox => bboxOf(c, pad)

/**
 * A DETAIL-ONLY query: over the detail box exactly as before (the same query text, so its cache answers), and over
 * each detail region's bbox, cut down to the region (lib/bake/detail-regions.ts `filterToRegion`; docs/archive/VERSAILLES.md).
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
