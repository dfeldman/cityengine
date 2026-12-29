/**
 * Places the street furniture and the mapped trees, clears it out of parks with rules of their own, narrows the park ways, and moves
 * what stands in the road onto the pavement. Replaces some streets by changed copies.
 *
 * Takes: ways, nodes, proj, streetRegion, reg, kept, roundabouts, areas, waterBodies.
 * Leaves: furniture, trees.
 */
import { Carriageways } from '../../../../src/city/carriageways.ts'
import type { PackedFurniture } from '../../../../src/city/package.ts'
import { PARIS_STANDS } from '../../../../src/city/paris/stands.ts'
import { cityParkMask, parkEdge, roadFix } from '../../../../src/city/park-area.ts'
import { furnitureQuery } from '../../../../tools/overpass.ts'
import { landmarkClaims, landmarkSpots } from '../hand-files.ts'
import { overpassDetail } from '../osm-fetch.ts'
import { area, pointInRing } from '../rings.ts'
import type { Given, State } from './state.ts'

/*
 * How big a `park`/`wood` polygon has to be before the bake treats it as open country: four hectares, a
 * 200 m square. Deliberately far above the per-TILE threshold the renderer uses (10 000 m², `default.park.
 * minPieceM2`), and for a different reason — a tile holds a clipped fragment and asks "how much of me is
 * park", while the bake holds whole polygons and asks "is this thing a park at all". Golden Gate Park is
 * 4.1 km², the Presidio 6 km², and a residential square is a few hundred square metres, so nothing lives
 * anywhere near this line.
 */
const PARK_RING_M2 = 40000
/** The kinds only Paris's street draws (Region pointFurniture.parisStreet). */
function parisStreetKind(t: Record<string, string>): PackedFurniture['kind'] | null {
  if (t.indoor === 'yes') return null
  if (t.amenity === 'waste_basket') return 'litter'
  if (t.amenity === 'recycling') return 'recycling'
  // (the Sanisette: JCDecaux's, or a public one standing free; a café's or a park building's are not one)
  if (t.amenity === 'toilets') return t.building === undefined && (t.operator === 'JCDecaux' || t.access === 'yes') ? 'sanisette' : null
  if (t.amenity === 'marketplace') return t.covered !== 'yes' && t.building === undefined ? 'market' : null
  if (t.tourism !== 'artwork' && t.historic !== 'memorial') return null
  // (a figure on a wall, or on some floor of a building, is not a figure on a plinth)
  if (t.level !== undefined || /wall|building|facade/.test(`${t.support ?? ''} ${t.location ?? ''}`)) return null
  const what = t.artwork_type ?? t.memorial ?? ''
  return what === 'bust' ? 'bust' : what === 'statue' ? 'statue' : what === 'sculpture' ? 'sculpture' : null
}

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less } = given
  // ---- street furniture, from its own small query
  s.furniture = []
  {
    // optional: a busy Overpass must not stop a bake, it only leaves the street furniture out
    const f = await overpassDetail(furnitureQuery, spec).catch((e) => {
      less('osm', e); console.warn(`  furniture: not fetched (${(e as Error).message.split('\n')[0].slice(0, 120)})`)
      return { nodes: [] as { lat: number; lon: number; tags: Record<string, string> }[] }
    })
    const parisStreet = s.streetRegion.pointFurniture.parisStreet === true
    for (const n of f.nodes) {
      const t = n.tags
      const kind: PackedFurniture['kind'] | null = t.railway === 'subway_entrance' ? 'metro'
        : t.amenity === 'drinking_water' ? 'fountain'
        : t.advertising === 'column' ? 'column'
        : t.shop === 'kiosk' || t.amenity === 'kiosk' ? 'kiosk'
        : t.amenity === 'bicycle_rental' ? 'bikeshare'
        : t.highway === 'traffic_signals' ? 'signals'
        : t.railway === 'tram_stop' ? 'tramstop'
        /*
         * BUGS.md #152. OSM's `advertising=billboard` covers everything from a highway bulletin to a poster
         * frame screwed to a wall, and us-furniture.ts draws ONE thing: a 14.6 x 4.3 m freestanding bulletin
         * on a steel post. San Francisco's cut has 103 of these nodes and only 19 are tagged as standing on
         * their own (`support=ground|pole|pedestal`); 15 say outright they are on a wall or roof, and 69 say
         * nothing. Drawing all of them put big roadside hoardings all over a city where, as the owner puts
         * it, "freestanding billboards are rare".
         *
         * So the freestanding form is drawn only where OSM says it stands freely. The rest are dropped
         * rather than guessed at — a wall-mounted ad wants to be painted on the wall it is on, which is the
         * mural path (SignSource {kind:'image'}), and that is still dead code.
         */
        : t.advertising === 'billboard' && /^(ground|pole|pedestal)$/.test(t.support ?? '') ? 'billboard'
        : t.highway === 'stop' ? 'stop'
        : t.highway === 'bus_stop' ? 'busstop'
        // (bike parking at the kerb, Paris's, almost always full — owner, 2026-10-29: drawn where the region asks)
        : t.amenity === 'bicycle_parking' && t.covered !== 'yes' && t.indoor !== 'yes' && (t.bicycle_parking ?? 'stands') !== 'building' ? 'bikeparking'
        : t.amenity === 'motorcycle_parking' && t.covered !== 'yes' && t.indoor !== 'yes' && t.parking !== 'underground' ? 'motoparking'
        : t.amenity === 'post_box' ? 'postbox'
        : t.emergency === 'fire_hydrant' ? 'hydrant'
        // the street fire alarm box (render/us-furniture.ts); one inside a building is a pull station on a wall
        : t.emergency === 'fire_alarm_box' && t.indoor !== 'yes' ? 'callbox'
        // a street clock on a post (owner, 2026-10-04: the sidewalk clock by Union Square); a wall clock needs its wall
        : t.amenity === 'clock' && /^(pole|ground|pedestal)$/.test(t.support ?? '') ? 'clock'
        : parisStreet ? parisStreetKind(t) : null
      if (!kind) continue
      const p = s.proj.toLocal(n)
      const wallace = kind === 'fountain' && /wallace/i.test(`${t.name ?? ''} ${t.brand ?? ''} ${t.model ?? ''} ${t['fountain'] ?? ''} ${t.description ?? ''}`)
      // (a bus stop with its shelter: OSM's shelter=yes, two in three of Paris's — the rest are the post alone)
      const shelter = kind === 'busstop' && t.shelter === 'yes'
      s.furniture.push({ x: Math.round(p.x * 10) / 10, z: Math.round(p.z * 10) / 10, kind, ...(wallace ? { wallace: true as const } : {}),
        ...(shelter ? { shelter: true as const } : {}) })
    }
    /*
     * …and what stands where the visitors are, which OSM does not map; no statue on a modelled landmark's ground, which draws
     * its own (a palace's court and a park's model carry theirs), and none in a claimed way's ring.
     */
    if (parisStreet) {
      for (const sh of PARIS_STANDS) {
        const p = s.proj.toLocal(sh)
        s.furniture.push({ x: Math.round(p.x * 10) / 10, z: Math.round(p.z * 10) / 10, kind: sh.kind })
      }
      const spots = landmarkSpots(spec.region ?? spec.id).map((sh) => ({ ...s.proj.toLocal({ lat: sh.lat, lon: sh.lon }), r: sh.r }))
      const claimed = landmarkClaims(spec.region ?? spec.id)
      const rings = s.ways.filter((w) => claimed.has(w.id) && w.geometry && w.geometry.length >= 4).map((w) => w.geometry!.slice(0, -1).map((g) => s.proj.toLocal(g)))
      const figures = new Set(['statue', 'bust', 'sculpture'])
      // (and a roundabout's island has its monument: render/paris/roundabout-monuments.ts)
      const isles = s.roundabouts.map((q) => ({ ...s.proj.toLocal({ lat: q.lat, lon: q.lon }), r: q.r }))
      // (…and none out in the river: a bridge's own reliefs are nodes on its face, the Alexandre III's nymphs and the Alma's Zouave, and each stood on a white plinth
      //  on the water, mid-stream. The structure has them: render/bridge-structures.ts. The Seine audit, 2026-10-30)
      const inRiver = (x: number, z: number): boolean => s.waterBodies.some((w) => Math.abs(area(w.ring)) >= 300_000 && pointInRing(w.ring, x, z))
      const clear = s.furniture.filter((x) => !figures.has(x.kind) || !(spots.some((s) => Math.hypot(s.x - x.x, s.z - x.z) < s.r + 2)
        || isles.some((s) => Math.hypot(s.x - x.x, s.z - x.z) < s.r) || rings.some((r) => pointInRing(r, x.x, x.z)) || inRiver(x.x, x.z)))
      console.log(`  ${s.furniture.length - clear.length} statues on modelled ground left to the models`)
      s.furniture.length = 0
      for (const x of clear) s.furniture.push(x)
    }
    const count = (k: string): number => s.furniture.filter((x) => x.kind === k).length
    if (parisStreet) console.log(`  paris street: ${count('litter')} litter hoops, ${count('recycling')} glass bells, ${count('sanisette')} sanisettes, ${count('statue')} statues, ${count('bust')} busts, ${count('sculpture')} sculptures, ${count('market')} markets`)
    console.log(`  furniture: ${count('metro')} métro entrances, ${count('fountain')} fountains `
      + `(${s.furniture.filter((x) => x.wallace).length} Wallace), ${count('column')} columns, ${count('kiosk')} kiosks, `
      + `${count('bikeshare')} bike docks, ${count('signals')} signal nodes, ${count('tramstop')} tram stops, `
      + `${count('billboard')} billboards, ${count('stop')} stop signs, ${count('busstop')} bus stops, ${count('postbox')} post boxes, ${count('hydrant')} hydrants, ${count('callbox')} fire alarm boxes, `
      + `${count('bikeparking')} bike parkings, ${count('motoparking')} two-wheeler parkings`)
  }

  s.trees = s.nodes.filter((n) => n.tags.natural === 'tree')
    .flatMap((n) => { const p = s.proj.toLocal(n); return [Math.round(p.x * 10) / 10, Math.round(p.z * 10) / 10] })
  console.log(`  ${s.areas.length} areas, ${s.trees.length / 2} mapped trees`)

  /*
   * ---- OPEN COUNTRY, AT SOURCE (docs/PARKS.md; BUGS.md #201, #202).
   *
   * The park already has its own rendering path (`src/city/park-area.ts`), applied per tile as it streams
   * in, and it will stay: it is what makes the rule true of a package baked before the rule existed. But a
   * package that ships a sixteen-metre carriageway with 3.8 m of pavement either side through the middle of
   * Golden Gate Park is shipping a wrong answer and asking the renderer to correct it every time, and every
   * other consumer of the package — the ride graph built four lines below, the audits, anything written
   * later — reads the wrong number. So the SAME functions run here, over the whole city, and the bake emits
   * what the place actually is.
   *
   * Why the same functions and not a second implementation of the rule: two copies of "how wide is a park
   * road" drift, and the drift is invisible until somebody stands in a square and cannot say which layer is
   * lying. `parkEdge` is imported, not reimplemented; the photographed corrections in `park-roads.json` are
   * read by it, so a row added to that table corrects the bake and the renderer together.
   *
   * The mask is per RING here rather than per tile (`cityParkMask`), because a bake holds whole parks.
   */
  {
    const style = s.reg.park
    const mask = cityParkMask(s.areas, PARK_RING_M2)
    if (mask) {
      const midIn = (points: number[]): boolean => {
        const i = ((points.length / 2) >> 1) * 2
        return mask(points[i], points[i + 1])
      }
      let touched = 0
      let fixed = 0
      for (let i = 0; i < s.kept.length; i++) {
        if (!midIn(s.kept[i].points)) continue
        if (roadFix(s.kept[i])) fixed++
        // `park` is a per-tile render-time flag by contract (city/package.ts) and is not baked into the file
        const { park: _park, ...e } = parkEdge(s.kept[i], style)
        s.kept[i] = e
        touched++
      }
      /*
       * And the furniture. The owner counted *"thousands of parking meters"* in the park — those are
       * procedural and are already gone with the pavements — but what IS baked here is stop signs, bus
       * stops, hydrants and signal nodes, and a national park has none of them. `keepFurniture` is the
       * "unless something says otherwise" half of the inverted default, and it is the region's list, not
       * this file's.
       */
      const keep = new Set(style.keepFurniture)
      const before = s.furniture.length
      /*
       * SIGNALS ARE LEFT IN, and that is not an oversight. A `highway=traffic_signals` node is not drawn
       * where it stands; `render/city.ts` uses it to decide whether a JUNCTION is lit, and the park's rule
       * keeps the lights where a classified through-route crosses — Crossover Drive really does have
       * signals. Dropping the nodes here would empty `signalGrid` inside the park and take those lights
       * with them, which is precisely the bake/render drift this whole block exists to avoid. The bake does
       * not have the junction context to make that call, so it does not make it.
       */
      const outside = s.furniture.filter((f) => keep.has(f.kind) || f.kind === 'signals' || !mask(f.x, f.z))
      s.furniture.length = 0
      for (const f of outside) s.furniture.push(f)
      console.log(`  open country: ${touched} ways restyled at source (${fixed} from a photographed row in `
        + `city/park-roads.json), ${before - outside.length} pieces of street furniture dropped inside it`)
    }
  }

  /*
   * KERB-SIDE FURNITURE ON THE PAVEMENT (2026-10-15, owner at 37.788538 −122.406212: "posters hanging in free spaces in
   * the middle of the road"). OSM's node for a poster column, a post box, a hydrant is often in the carriageway. The
   * renderer dropped such a column — and the posters layer, which reads the same nodes, still hung its posters round
   * the column that was not there. Settled once, here, so every layer agrees: moved onto the nearest pavement
   * (city/carriageways.ts `toPavement`), and dropped when there is none to move to.
   */
  {
    const KERB_ONLY = new Set(['column', 'kiosk', 'postbox', 'hydrant', 'callbox', 'bikeshare', 'bikeparking', 'motoparking', 'fountain', 'billboard',
      'litter', 'recycling', 'sanisette', 'crepes', 'glaces', 'souvenirs'])
    const lanes = new Carriageways(s.kept.filter((e) => !e.bridge && !e.tunnel && !e.bore))
    let moved = 0, dropped = 0
    const keepF = s.furniture.filter((f) => {
      if (!KERB_ONLY.has(f.kind) || lanes.whyNoFurniture(f.x, f.z) === null) return true
      const q = lanes.toPavement(f.x, f.z)
      if (lanes.whyNoFurniture(q.x, q.z) !== null) { dropped++; return false }
      f.x = Math.round(q.x * 10) / 10
      f.z = Math.round(q.z * 10) / 10
      moved++
      return true
    })
    s.furniture.length = 0
    for (const f of keepF) s.furniture.push(f)
    console.log(`  kerb-side furniture: ${moved} moved out of the road onto the pavement, ${dropped} with none near dropped`)
  }
}
