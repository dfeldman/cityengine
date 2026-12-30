/**
 * Reads OpenStreetMap for the map: the city in detail inside its detail box, roads, rails, water and coast over the whole box. Adds
 * the public stairways, the grounds of schools and hospitals, and the ways we drew ourselves.
 *
 * Leaves: wholeBox, ways, nodes, relations, copyright, timestamp, campusWays, authored.
 */
import { Projection } from '../../city-model/geo.ts'
import { region } from '../../city-model/region.ts'
import { detailBboxOf } from '../place.ts'
import { bbox, overpassBox, overpassDetail, sameBox } from '../osm-fetch.ts'
import type { Given, State } from './state.ts'
import { type AuthoredWays, authoredWays } from '../authored-ways.ts'
import { type OsmWay, outerRings, overpassTiled } from '../osm-answers.ts'
import { campusQuery, cityQuery, stepsQuery, wideQuery } from '../osm-queries.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less, fixes } = given
  console.log(`\n${spec.name}`)
  /*
   * Two fetches, two boxes (tools/cities.ts `detail`): the city in detail over the blocks that are modelled, and
   * the wide box — roads, rails, water, the coast and the motorway BRIDGES — over everything the box reaches.
   * the bay city's box runs out to both bridges so they can be ridden; its detail box stops at the city, so
   * Oakland's buildings are never baked.
   */
  const detailBox = detailBboxOf(spec)
  s.wholeBox = bbox(spec)
  const near = await overpassDetail(cityQuery, spec)
  // (none where the box was grown only to hold detail regions: it would bake every suburban street between them)
  const wider = spec.wide === false || sameBox(detailBox, s.wholeBox) ? { ways: [], nodes: [], relations: [] } : await overpassTiled(wideQuery, s.wholeBox)
  const seenWay = new Set(near.ways.map((w) => w.id))
  const seenNode = new Set(near.nodes.map((n) => n.id))
  const seenRel = new Set(near.relations.map((r) => r.id))
  s.ways = [...near.ways, ...wider.ways.filter((w) => !seenWay.has(w.id))]
  s.nodes = [...near.nodes, ...wider.nodes.filter((n) => !seenNode.has(n.id))]
  s.relations = [...near.relations, ...wider.relations.filter((r) => !seenRel.has(r.id))]
  s.copyright = near.copyright; s.timestamp = near.timestamp
  console.log(`  ${s.ways.length} ways, ${s.nodes.length} nodes, ${s.relations.length} relations`
    + (wider.ways.length ? ` (${wider.ways.length} from the wide box)` : ''))
  // the public stairways, from their own query (lib/bake/osm-queries.ts stepsQuery), and the region's own where OSM
  // has not mapped them — each a polyline, its ends joined to the paths beside them (joinNearMisses below)
  {
    // (a light query: big chunks, so a busy Overpass is asked four times rather than twenty)
    const got = await overpassBox(stepsQuery, spec, 3200).catch((e) => {
      less('osm', e); console.warn(`  steps: not fetched (${String(e).slice(0, 120)})`)
      return { ways: [] as OsmWay[] }
    })
    const have = new Set(s.ways.map((w) => w.id))
    let n = 0
    for (const w of got.ways) if (!have.has(w.id) && w.tags.highway === 'steps') { s.ways.push(w); n++ }
    let own = 0
    for (const [k, st] of (region(spec.region).stairways ?? []).entries()) {
      const id = -(900000 + k)
      s.ways.push({ type: 'way', id, tags: { highway: 'steps', name: st.name, ...(st.width ? { width: String(st.width) } : {}) },
        nodes: st.points.map((_, i) => -(900000 + k) * 1000 - i), geometry: st.points.map(([lat, lon]) => ({ lat, lon })) } as unknown as OsmWay)
      own++
    }
    console.log(`  ${n} stairways from OSM, ${own} of the region's own`)
  }
  // the hospital, university and college grounds (lib/bake/osm-queries.ts campusQuery), for dressing the buildings on them
  // (a multipolygon's grounds too — Galileo High's are a relation — as one way per outer ring)
  s.campusWays = await overpassBox(campusQuery, spec, 3200).then((g) => [...g.ways,
    ...(g.relations ?? []).flatMap((r) => outerRings(r).filter((q) => q.length >= 4).map((q) => ({ type: 'way' as const, id: r.id, nodes: [], geometry: q, tags: r.tags }) as unknown as OsmWay))]).catch((e) => {
    less('osm', e); console.warn(`  campuses: not fetched (${String(e).slice(0, 120)})`)
    return [] as OsmWay[]
  })
  console.log(`  ${s.campusWays.length} hospital / university / college / school grounds`)
  // the region's own AUTHORED ways (lib/city-model/streets/bridges-sf.ts: the Bay Bridge Bikeway), joined to the real junctions
  // they name, their heights their own (kept aside here, put back by lib/bake/bridge-models.ts)
  s.authored = authoredWays(fixes<AuthoredWays>('authored-ways'), spec.region ?? spec.id, spec.centre, s.ways, (() => {
    // (padded a little: the OSM fetched over `wholeBox` can carry a way's end just past it, and those were always kept)
    const b = bbox(spec, 150), p = new Projection(spec.centre)
    const a = p.toLocal({ lat: b.south, lon: b.west }), c = p.toLocal({ lat: b.north, lon: b.east })
    return { x0: Math.min(a.x, c.x), x1: Math.max(a.x, c.x), z0: Math.min(a.z, c.z), z1: Math.max(a.z, c.z) }
  })())
  s.ways.push(...s.authored.ways)
  if (s.authored.ways.length) console.log(`  ${s.authored.ways.length} authored ways of the region's own`)
}
