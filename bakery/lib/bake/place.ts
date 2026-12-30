/**
 * Where a map lies and what stands there where OpenStreetMap says nothing: runtime/data/cities/<city>/maps/<place>.json, one file for each
 * place. `ground-measured` reads it and hands it on in ground.json, `city` in place.json: no other step looks for it.
 * Its fields are those of tools/cities.ts, where the old bake has the same places (tests/test_places.py compares them).
 */
import { region } from '../city-model/region.ts'
import { STYLES } from '../city-model/buildings/facade.ts'
import type { CitySpec, DetailRegion } from './map-spec.ts'

export type { CitySpec, DetailRegion }

const NEEDED = ['id', 'name', 'region', 'centre', 'radius', 'ground', 'styles', 'note'], OTHERS = ['box', 'detail', 'regions', 'wide', 'live', 'test', 'datum', 'streetTrees', 'skyline', 'ringForms']

/** the place in the file, checked: a word that nothing reads is an error, and so is a region or a style that does not exist */
export function placeOf(text: string, file: string): CitySpec {
  const o = JSON.parse(text) as CitySpec, keys = Object.keys(o), wrong: string[] = []
  for (const k of NEEDED) if (!keys.includes(k)) wrong.push(`no "${k}"`)
  for (const k of keys) if (!NEEDED.includes(k) && !OTHERS.includes(k)) wrong.push(`"${k}" is none of ${[...NEEDED, ...OTHERS].join(', ')}`)
  if (!wrong.length) {
    if (`${o.id}.json` !== file) wrong.push(`the id is ${o.id}`)
    if (o.region !== 'default' && region(o.region).id !== o.region) wrong.push(`there is no region ${o.region} in bakery/lib/city-model/regions.json (runtime/tools/postbake/bake_regions.py writes it from runtime/data/regions)`)
    for (const s of o.styles) if (!STYLES.some((x) => x.id === s.id)) wrong.push(`there is no style ${s.id} in lib/city-model/buildings/facade.ts`)
  }
  if (wrong.length) throw new Error(`${file}: ${wrong.join('; ')}`)
  return o
}

/** the place as the step `city` handed it on */
export const placeIn = (read: (file: string) => Uint8Array): CitySpec => JSON.parse(new TextDecoder().decode(read('place.json')))

/** How far the box reaches from the centre on each side, in metres, plus `pad` all round. */
export function extentOf(c: Pick<CitySpec, 'radius' | 'box'>, pad = 0): { west: number; east: number; south: number; north: number } {
  return {
    west: (c.box?.west ?? c.radius) + pad, east: (c.box?.east ?? c.radius) + pad,
    south: (c.box?.south ?? c.radius) + pad, north: (c.box?.north ?? c.radius) + pad,
  }
}

/** The DETAIL extents: where buildings and facades are modelled (the box's, where there is no detail box). */
export function detailOf(c: Pick<CitySpec, 'radius' | 'box' | 'detail'>, pad = 0): { west: number; east: number; south: number; north: number } {
  const b = extentOf(c, 0)
  const d = c.detail
  return {
    west: (d?.west ?? b.west) + pad, east: (d?.east ?? b.east) + pad,
    south: (d?.south ?? b.south) + pad, north: (d?.north ?? b.north) + pad,
  }
}

/** The detail box as a lat/lon rectangle. */
export function detailBboxOf(c: Pick<CitySpec, 'radius' | 'box' | 'centre' | 'detail'>, pad = 0): { south: number; north: number; west: number; east: number } {
  const e = detailOf(c, pad)
  const mLat = 111_320
  const mLon = 111_320 * Math.cos((c.centre.lat * Math.PI) / 180)
  return {
    south: c.centre.lat - e.south / mLat, north: c.centre.lat + e.north / mLat,
    west: c.centre.lon - e.west / mLon, east: c.centre.lon + e.east / mLon,
  }
}

/** The box as a lat/lon rectangle, `pad` metres bigger all round. */
export function bboxOf(c: Pick<CitySpec, 'radius' | 'box' | 'centre'>, pad = 0): { south: number; north: number; west: number; east: number } {
  const e = extentOf(c, pad)
  const mLat = 111_320
  const mLon = 111_320 * Math.cos((c.centre.lat * Math.PI) / 180)
  return {
    south: c.centre.lat - e.south / mLat, north: c.centre.lat + e.north / mLat,
    west: c.centre.lon - e.west / mLon, east: c.centre.lon + e.east / mLon,
  }
}
