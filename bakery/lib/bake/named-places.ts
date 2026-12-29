/**
 * The named shops, cafés, sights and services of a city, for the signs over their doors: from the points of OpenStreetMap that have a
 * name (named-nodes.ts), in their order.
 */
import { Projection } from '../../../src/city/geo.ts'
import type { PackedPoi } from '../../../src/city/package.ts'
import type { NamedNode } from './named-nodes.ts'

const FOOD = new Set(['cafe', 'restaurant', 'bar', 'pub', 'bakery'])
const CULTURE = new Set(['theatre', 'cinema', 'library', 'museum', 'gallery', 'attraction'])
/** letters a sign has room for, in Latin and in Chinese script */
const LONGEST = 26, LONGEST_ZH = 12
/** a name counts once in a square of this size, m: a chain's six branches in one quarter are not six signs */
const ONCE_IN = 40

const inRing = (r: number[][], lat: number, lon: number): boolean => {
  let c = false
  for (let i = 0, j = r.length - 1; i < r.length; j = i++) if ((r[i][0] > lat) !== (r[j][0] > lat) && lon < ((r[j][1] - r[i][1]) * (lat - r[i][0])) / (r[j][0] - r[i][0]) + r[i][1]) c = !c
  return c
}

/**
 * `chinese`: the quarters (lat, lon) whose shops sign in Chinese. A place that is mapped with its Chinese name too shows that one half
 * of the time: "many signs in chinese. not all ... maybe half" (owner, 2026-10-16).
 */
export function namedPlaces(nodes: NamedNode[], origin: { lat: number; lon: number }, chinese: number[][][]): PackedPoi[] {
  const proj = new Projection(origin), pois: PackedPoi[] = [], seen = new Set<string>()
  for (const n of nodes) {
    let name = n.tags.name
    const zh = n.tags['name:zh-Hant'] ?? n.tags['name:yue'] ?? n.tags['name:zh']
    if (name && zh && zh.length <= LONGEST_ZH && n.id % 2 === 0 && chinese.some((r) => inRing(r, n.lat, n.lon))) name = zh
    if (!name || name.length > LONGEST) continue
    const amenity = n.tags.amenity ?? n.tags.tourism ?? ''
    if (!n.tags.shop && !amenity) continue
    const p = proj.toLocal(n)
    const key = `${name}|${Math.round(p.x / ONCE_IN)}|${Math.round(p.z / ONCE_IN)}`
    if (seen.has(key)) continue
    seen.add(key)
    pois.push({
      x: Math.round(p.x * 10) / 10, z: Math.round(p.z * 10) / 10, name,
      kind: n.tags.shop ? 'shop' : FOOD.has(amenity) ? 'food' : CULTURE.has(amenity) ? 'culture' : 'service',
      // the trade, for the room behind the window (render/shop-interiors.ts)
      ...((n.tags.shop ?? amenity) ? { tag: n.tags.shop ?? (n.tags.cuisine ? `${amenity}:${n.tags.cuisine}` : amenity) } : {}),
    })
  }
  return pois
}
