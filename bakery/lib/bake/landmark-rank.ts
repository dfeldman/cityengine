/**
 * Which named places matter, shared by `npm run landmarks` (the list for sourcing models) and the bake (the
 * name plates and totems on the buildings themselves, item K).
 */

/** Rough importance: what a person riding past would most want to see done properly — or named. */
export function score(t: Record<string, string>): number {
  let s = 0
  if (t.wikidata) s += 4
  if (t.wikipedia) s += 3
  if (t.heritage) s += 2
  if (/^(monument|castle|palace|cathedral|city_gate|tower)$/.test(t.historic ?? '')) s += 3
  else if (t.historic) s += 1
  if (t.memorial === 'column' || t.memorial === 'obelisk' || t.man_made === 'column' || t.man_made === 'obelisk') s += 3
  if (t.tourism === 'attraction') s += 2
  if (t.tourism === 'museum' || t.amenity === 'museum') s += 3
  if (t.amenity === 'place_of_worship') s += 2
  if (/^(school|college|university|townhall|library|theatre|courthouse|hospital)$/.test(t.amenity ?? '')) s += 2
  if (t.shop === 'department_store') s += 2
  if (/^(cathedral|basilica|palace|church|chapel|synagogue|mosque|temple|school|university|civic|government)$/.test(t.building ?? '')) s += 2
  if (t.height || t['building:levels']) s += 1
  return s
}

type LandmarkKind = 'church' | 'school' | 'museum' | 'civic' | 'shop' | 'historic' | 'other'

/** What sort of place, for the colour of its plate's marker. */
export function landmarkKind(t: Record<string, string>): LandmarkKind {
  if (t.amenity === 'place_of_worship' || /^(cathedral|basilica|church|chapel|synagogue|mosque|temple)$/.test(t.building ?? '')) return 'church'
  if (/^(school|college|university|kindergarten)$/.test(t.amenity ?? '') || /^(school|university)$/.test(t.building ?? '')) return 'school'
  if (t.tourism === 'museum' || t.amenity === 'museum' || t.tourism === 'gallery') return 'museum'
  if (/^(townhall|library|theatre|courthouse|hospital|post_office)$/.test(t.amenity ?? '') || /^(civic|government)$/.test(t.building ?? '')) return 'civic'
  if (t.shop) return 'shop'
  if (t.historic || t.heritage) return 'historic'
  return 'other'
}
