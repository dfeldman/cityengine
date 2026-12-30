/**
 * Decides which outlines are buildings: not boats, canopies or things below ground, and not an outline that its own parts replace.
 * Notes who owns a part, and which outlines start or end at the height of a part.
 *
 * Takes: ways, relations, proj.
 * Leaves: shipModels, boatWays, isPart, outlines, parts, superseded, ownerOf, relOwnerOf, raiseTo, capTo, buildingWays.
 */
import getBuildingParamsFromOSMTags from '../../city-model/buildings/streets-gl/osm/getBuildingParamsFromOSMTags.ts'
import { landmarkClaims } from '../hand-files.ts'
import { overpassDetail } from '../osm-fetch.ts'
import { area, pointInRing } from '../rings.ts'
import type { Given, State } from './state.ts'
import { type OsmWay, outerRings } from '../osm-answers.ts'
import { partRelationsQuery } from '../osm-queries.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less } = given
  /**
   * Buildings, minus the outlines that have been superseded by their own parts.
   *
   * OSM's Simple 3D Buildings scheme maps a building that is not one simple box — a tower on a podium, a
   * church with a spire, anything stepped — as a plain `building` outline for the footprint PLUS a set of
   * `building:part` ways inside it carrying the real heights. Both are ways with a shape and a height, so
   * taking every one of them builds the detailed parts AND the crude single-height box they are meant to
   * replace, one inside the other with coincident walls. That is what made a glass tower in the bay city
   * appear to have a brick building inside it: the podium's walls and the outline's walls are the same
   * walls, and the depth test picks per pixel.
   *
   * It is not a rare case — a third of the Loop's buildings are parts nested inside an outline.
   *
   * So: if an outline contains a part, the parts win and the outline is dropped. If it contains none, the
   * outline IS the building and is kept, which is the ordinary case for almost every house on a street.
   */
  /*
   * A `building=roof` on a layer above the ground is a canopy over an elevated platform — the Loop has a
   * hundred of them along the L. The facade grammar can only draw a box, and a one-storey brick box standing
   * on the L is worse than the canopy being missing, so they are left out.
   */
  const canopy = (t: Record<string, string>): boolean => t.building === 'roof' && parseInt(t.layer ?? '0', 10) >= 1
  /*
   * Nothing below the ground and nothing indoors: OSM maps the Métro's big stations room by room — corridors,
   * stairways, ticket halls as `building:part` with `indoor=*`, `location=underground` and negative layers —
   * and each came out as a 20 m block on the square above it (the Place de la République was full of them,
   * BUGS.md #29). A building standing at grade with a basement keeps its own non-negative layer.
   */
  const belowGround = (t: Record<string, string>): boolean => t.location === 'underground' || t.indoor !== undefined
    || (parseFloat(t.layer ?? '0') < 0 && t.location !== 'surface') || (t.level !== undefined && t.level.split(';').every((v) => parseFloat(v) < 0))
  // boats moored on the river are drawn as boats (render/boats.ts), not as twenty-metre blocks in the water
  /*
   * …and the historic SHIPS (BUGS.md #229, #251): OSM tags the waterfront's vessels `building=ship`, which went down
   * the building path — the owner: "two permanently placed ships … that render as victorian buildings in the water".
   * A ship is a boat (a hull at the water) unless a landmark entry claims its way for a model of its own (USS
   * Pampanito, manual-1.json): that one stays a building for the model to replace.
   */
  s.shipModels = landmarkClaims(spec.region ?? spec.id)
  const isBoat = (w: { id: number; tags: Record<string, string> }): boolean => ['boat', 'houseboat', 'ship'].includes(w.tags.building) && !s.shipModels.has(w.id)
  s.boatWays = s.ways.filter((w) => isBoat(w) && w.geometry && w.geometry.length >= 4)
  /*
   * BUGS.md #150, #151. Infrastructure wearing a building tag. The Bay Bridge's four western-span suspension
   * towers carry `building=tower` beside `bridge:support=pylon`, so they were extruded as buildings and drawn
   * ON TOP of the `bayBridge` builder's own towers (owner: "bay bridge pier buildings are still showing up as
   * buildings"). They also reached a kit batch, where four consecutive 160 m ids over water looked like a
   * development — the same trap as the three Oracle Park floodlight masts in #127.
   *
   * NAMED masts and towers are kept: Sutro Tower is a landmark and is drawn as one. It is the UNNAMED ones
   * that are never worth a building.
   */
  const isInfrastructure = (t: Record<string, string>): boolean => t['bridge:support'] !== undefined
    || (t.name === undefined && (t.power !== undefined || t['tower:type'] !== undefined
      || /^(tower|mast|chimney|silo|storage_tank|water_tower|communications_tower)$/.test(t.man_made ?? '')))
  /*
   * `building:part=no` says the way is NOT a part (Sutro Tower's outline at its foot carries it, beside `building=tower`)
   * — and it was taken as one by the truthy test, then drawn as a 12 m apartment block round the tower (#236).
   */
  s.isPart = (t: Record<string, string>): boolean => !!t['building:part'] && t['building:part'] !== 'no'
  // (`building=no` is OSM saying it is NOT one — unless a landmark entry claims the way for a model of its own, as the
  //  Yerba Buena Gardens Esplanade stage's is: the bake audit stopped bake 33 when it went missing, 2026-10-05)
  s.outlines = s.ways.filter((w) => w.tags.building && (w.tags.building !== 'no' || s.shipModels.has(w.id)) && !s.isPart(w.tags) && !canopy(w.tags) && !belowGround(w.tags) && !isBoat(w) && !isInfrastructure(w.tags))
  /*
   * The parts mapped as multipolygon RELATIONS, each outer ring standing in as a part way (packed `rel.id * 2 + 1`,
   * the id space every relation building uses), so the coverage, `partOf` and dressing below treat them exactly as
   * part ways. Own query (overpass.ts `partRelationsQuery`); none fetched only costs those buildings.
   */
  const partRels = await overpassDetail(partRelationsQuery, spec).catch((e) => {
    less('osm', e); console.warn(`  part relations: not fetched (${(e as Error).message.split('\n')[0].slice(0, 120)})`)
    return { ways: [] as OsmWay[], relations: [] as typeof s.relations }
  })
  const partRelWays: OsmWay[] = partRels.relations
    .filter((r) => s.isPart(r.tags) && r.tags.building === undefined && !belowGround(r.tags))
    .flatMap((r) => outerRings(r).filter((g) => g.length >= 4).map((g) => ({ type: 'way' as const, id: r.id * 2 + 1, nodes: [], geometry: g, tags: r.tags })))
  if (partRelWays.length) console.log(`  ${partRelWays.length} building parts from multipolygon relations`)
  s.parts = [...s.ways.filter((w) => s.isPart(w.tags) && !belowGround(w.tags)), ...partRelWays]
  const partSeeds = s.parts
    .filter((w) => w.geometry && w.geometry.length >= 3)
    // the part's centre, not its first vertex: parts share the outline's edges, and a vertex exactly ON
    // the boundary lands inside or outside by rounding — which is how a tower's upper floors lost their owner
    .map((w) => {
      const pts = w.geometry!.slice(0, -1).map((g) => s.proj.toLocal(g))
      let x = 0
      let z = 0
      for (const q of pts) { x += q.x; z += q.z }
      return { way: w, at: { x: x / pts.length, z: z / pts.length } }
    })
  s.superseded = new Set<number>()
  // which outline each part belongs to, so the parts of one building can be dressed as one building
  s.ownerOf = new Map<number, OsmWay>()
  // which RELATION outline a part belongs to (a relation has no OsmWay-shaped tags/geometry to dress with,
  // so this only ever feeds `partOf` — the part keeps dressing itself, as it already did)
  s.relOwnerOf = new Map<number, number>()
  // outlines kept alongside parts that float above them, and the height they must reach
  s.raiseTo = new Map<number, number>()
  // outlines kept round GROUNDED parts that cover only a little of them — a podium with buildings on it — and the
  // height they are held to, under those buildings
  s.capTo = new Map<number, number>()
  for (const w of s.outlines) {
    if (!w.geometry || w.geometry.length < 4) continue
    const ring = w.geometry.map((g) => s.proj.toLocal(g))
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const p of ring) {
      if (p.x < x0) x0 = p.x
      if (p.x > x1) x1 = p.x
      if (p.z < z0) z0 = p.z
      if (p.z > z1) z1 = p.z
    }
    /*
     * The parts replace the outline only if they actually stand in for it: at least one of them starts
     * at the ground, and between them they cover most of the footprint. Some towers have only their
     * crown mapped as parts (a Brooklyn tower's stacked rings of balconies), and dropping the outline for
     * those left the crown hanging in the sky with nothing under it.
     */
    let covered = 0
    let grounded = false
    for (const { way, at: sh } of partSeeds) {
      if (sh.x < x0 || sh.x > x1 || sh.z < z0 || sh.z > z1) continue
      if (!pointInRing(ring, sh.x, sh.z)) continue
      s.ownerOf.set(way.id, w)
      covered += area(way.geometry!.slice(0, -1).map((g) => s.proj.toLocal(g)))
      const t = way.tags
      if (!t.min_height && !t['building:min_level']) grounded = true
    }
    if (grounded && covered >= 0.5 * area(ring)) s.superseded.add(w.id)
    else if (covered > 0) {
      // kept, with parts floating above it: the tower's top floors are mapped and the floors between are
      // not, so the outline is raised to meet the highest part rather than leaving a gap of sky
      let top = 0
      let lowest = Infinity
      let floating = false
      for (const { way, at: q } of partSeeds) {
        if (s.ownerOf.get(way.id) !== w) continue
        const pp = getBuildingParamsFromOSMTags(way.tags) as { buildingHeight?: number }
        if (pp.buildingHeight) top = Math.max(top, pp.buildingHeight)
        if (way.tags.min_height || way.tags['building:min_level']) floating = true
        else if (pp.buildingHeight) lowest = Math.min(lowest, pp.buildingHeight)
        void q
      }
      /*
       * Raised only to meet parts that FLOAT (a crown mapped, the floors under it not). Parts standing on the ground
       * that cover a little of the outline are buildings on a podium — Golden Gateway Commons' townhouses on their
       * garage — and raising the podium to the townhouses' 14 m put identical blocks one inside the other (owner,
       * 2026-10-03: "intersections here that can't possibly be right"). There an outline with no height of its own is
       * held UNDER its parts, as the podium it is.
       */
      if (floating && top > 0) s.raiseTo.set(w.id, top)
      else if (lowest < Infinity && !w.tags.height && !w.tags['building:levels']) s.capTo.set(w.id, Math.max(3.5, lowest * 0.45))
    }
  }
  if (s.capTo.size) console.log(`  ${s.capTo.size} podium outlines held under the buildings standing on them`)
  /*
   * The same supersession, for a building outline mapped as a RELATION (a multipolygon) rather than a way —
   * Simple 3D Buildings does not care which one carries the footprint, but this pipeline, until now, only
   * ever looked at ways: `outlines` above is `ways.filter(...)`, so a relation outline's `building:part`
   * ways were never marked superseded or given an owner, and stood inside it unclaimed. The relation itself
   * is emitted separately below (the `areaRels` loop, "Multipolygon relations"), so the result was the
   * relation's own crude box AND every one of its parts, both drawn, coincident walls and all — the "old
   * generic model showing through the new model" the owner reported for the Marriott Marquis, whose
   * `building:part`s (three office-tower-styled 24 m boxes) sit inside `relation/6483285`'s footprint with no
   * way outline to claim them (BUGS.md #171). Packed as `rel.id * 2 + 1`, the same id space `packedIds` and
   * the `areaRels` loop below already use for a relation, so the manifest's `isReplaced`/`claims` (which
   * follow a part's `partOf` to its owner) reach these exactly as they do a superseded way's parts.
   */
  for (const rel of s.relations) {
    if (rel.tags.building === undefined) continue
    const relId = rel.id * 2 + 1
    for (const ring of outerRings(rel)) {
      const pts = ring.slice(0, -1).map((g) => s.proj.toLocal(g))
      if (pts.length < 3) continue
      let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
      for (const p of pts) {
        if (p.x < x0) x0 = p.x
        if (p.x > x1) x1 = p.x
        if (p.z < z0) z0 = p.z
        if (p.z > z1) z1 = p.z
      }
      let covered = 0
      let grounded = false
      for (const { way, at: sh } of partSeeds) {
        if (s.ownerOf.has(way.id)) continue // a way outline already claims it; a relation never overrides that
        if (sh.x < x0 || sh.x > x1 || sh.z < z0 || sh.z > z1) continue
        if (!pointInRing(pts, sh.x, sh.z)) continue
        s.relOwnerOf.set(way.id, relId)
        covered += area(way.geometry!.slice(0, -1).map((g) => s.proj.toLocal(g)))
        const t = way.tags
        if (!t.min_height && !t['building:min_level']) grounded = true
      }
      if (grounded && covered >= 0.5 * area(pts)) s.superseded.add(relId)
    }
  }
  s.buildingWays = [...s.outlines.filter((w) => !s.superseded.has(w.id)), ...s.parts]
  console.log(`  ${s.outlines.length} outlines + ${s.parts.length} parts → ${s.buildingWays.length} `
    + `(${s.superseded.size} outlines replaced by their parts)`)
}
