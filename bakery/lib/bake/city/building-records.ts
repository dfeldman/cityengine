/**
 * Looks buildings up in the city's own records (age, use, height), and guesses the storeys of those without any from their
 * neighbours. Gives the functions that style buildings later.
 *
 * Takes: relations, proj, outlines, parts, ownerOf, recordOf.
 * Leaves: reg, classify, ringOfWay, withLevels, tallest, inferredCount, audit.
 */
import { classifierFor } from '../../../../src/city/building-types.ts'
import { region } from '../../../../src/city/region.ts'
import { districtOf } from '../../../../src/city/sf/btype.ts'
import getBuildingParamsFromOSMTags from '../../../../src/vendor/streets-gl/osm/getBuildingParamsFromOSMTags.ts'
import { NeighbourGrid, type TaggedNeighbour, centroid, hasHeightTag, inferLevels, taggedLevels } from '../../../../tools/heights.ts'
import { type OsmWay, outerRings } from '../../../../tools/overpass.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec, params, fixes } = given
  // heights read off pictures, for buildings whose guess is badly wrong
  const heightFixes = new Map((fixes<{ way: number; height: number }[]>('building-heights') ?? []).map((f) => [f.way, f.height]))
  // ---- buildings
  /*
   * Heights nobody tagged. The tag layer would call every one of them a single storey; the region's own
   * method guesses better (tools/heights.ts). The guess goes in as a `building:levels` tag so the tag layer
   * does everything else exactly as it would for a mapper's number.
   */
  s.reg = region(spec.region)

  s.classify = classifierFor(spec.region)
  /** one row per building: what the classifier decided and which rule decided it (written out below) */
  s.audit = []
  const taggedNear: TaggedNeighbour[] = []
  s.ringOfWay = (w: OsmWay): { x: number; z: number }[] | null =>
    w.geometry && w.geometry.length >= 4 ? w.geometry.slice(0, -1).map((g) => s.proj.toLocal(g)) : null
  for (const w of [...s.outlines, ...s.parts]) {
    const lv = taggedLevels(w.tags)
    const r = lv !== undefined ? s.ringOfWay(w) : null
    if (r) taggedNear.push({ ...centroid(r), levels: lv! })
  }
  for (const rel of s.relations) {
    const lv = rel.tags.building !== undefined ? taggedLevels(rel.tags) : undefined
    if (lv === undefined) continue
    for (const ring of outerRings(rel)) {
      const pts = ring.slice(0, -1).map((g) => s.proj.toLocal(g))
      if (pts.length >= 3) taggedNear.push({ ...centroid(pts), levels: lv })
    }
  }
  const grid = new NeighbourGrid(taggedNear)
  /** the tags to hand the tag layer: the mapper's, plus a guessed level count where they gave none */
  s.withLevels = (tags0: Record<string, string>, ring: { x: number; z: number }[] | null, id?: number)
    : { tags: Record<string, string>; inferred: boolean } => {
    const fix = id === undefined ? undefined : heightFixes.get(id)
    const tags = fix === undefined ? tags0 : { ...tags0, height: String(fix) }
    // a part hung in the air by min_level/min_height is left to the tag layer: a guessed total would fight it
    if (!ring || tags['building:min_level'] !== undefined || tags.min_height !== undefined) {
      return { tags, inferred: false }
    }
    /*
     * The city's own count of storeys, where the mapper gave none and the record is a building's own: an office or
     * shop on one or two parcels. 559 Clay Street (nine storeys, 1908) and its neighbours by the Transamerica Pyramid
     * were guessed at three from the houses round about (owner, 2026-10-15: "heights and such are wrong"). Homes are
     * left to the guess — a condominium's storeys are its units' floors — and the record only ever RAISES the guess,
     * and only in the Financial District for now: city-wide it lowered 566 buildings, a shop condominium on the ground
     * floor being recorded as one storey, and raised a few on a stray parcel point.
     */
    /*
     * THE RIVER CITY HAS A HEIGHT LIMIT (owner, 2026-10-31: "We also display some tall buildings that I'm fairly sure don't exist, so check for buildings over
     * the 37 meter height limit"). A mapper's storeys with no height went to the tag layer at 4 m each, so an ordinary ten-storey block of the
     * thirteenth stood at 40 m where APUR's survey measures 30: 1,200 of the 2,100 buildings over the limit were that. A the river city storey is about
     * 3.1 m. APUR's measure where it has one that makes sense of the storeys (it reads a tower on a podium by the podium, and 0.2 m under the BnF's
     * esplanade, so a tower keeps its storeys), else the storeys at their true height.
     */
    if (params['storey-height'] && !tags.height && tags['building:levels'] !== undefined) {
      const stated = Number(tags['building:levels'])
      if (stated > 0) {
        const byStoreys = 1 + stated * params['storey-height']
        const rec = tags['building:part'] === undefined && s.recordOf ? s.recordOf(ring.map((q) => s.proj.toLatLon(q))) as { height?: number } | null : null
        const measured = rec?.height && rec.height >= 3 && rec.height >= byStoreys * 0.65 && rec.height <= byStoreys * 1.35 ? rec.height : undefined
        return { tags: { ...tags, height: (measured ?? byStoreys).toFixed(1) }, inferred: false }
      }
    }
    const c = centroid(ring)
    const lv = inferLevels(tags, ring, grid.near(c.x, c.z, s.reg.levelInference.radius), s.reg.defaultLevels,
      s.reg.levelInference)
    if (lv !== undefined && tags['building:part'] === undefined && s.recordOf) {
      const ll = ring.map((q) => s.proj.toLatLon(q))
      const rec = s.recordOf(ll) as (ReturnType<NonNullable<typeof s.recordOf>> & { height?: number }) | null
      /*
       * the river city: the building's MEASURED height (APUR's survey median, tools/apur.ts) where the mapper gave none — OSM
       * has a height for few of the river city's buildings, and the guess was seven storeys everywhere (owner, 2026-10-30: OSM "is
       * often weird on buildings"). Storeys from it at about 3.1 m, the ground storey taller.
       */
      if (rec?.height) {
        const levels = Math.max(1, Math.round((rec.height - 1) / (params['storey-height'] || 3.1)))
        return { tags: { ...tags, height: rec.height.toFixed(1), 'building:levels': String(levels) }, inferred: true }
      }
      if (rec?.stories && rec.stories > lv && rec.stories <= 60 && rec.parcels <= 2 && rec.use && rec.use !== 'SRES' && rec.use !== 'MRES'
        && params['storeys-from-records-in'].includes(districtOf(ll[0].lat, ll[0].lon) ?? '')) {
        return { tags: { ...tags, 'building:levels': String(rec.stories) }, inferred: true }
      }
    }
    return lv === undefined ? { tags, inferred: false } : { tags: { ...tags, 'building:levels': String(lv) }, inferred: true }
  }
  s.inferredCount = 0

  // the tallest part of each owned building, in levels, which is what its style has to accommodate
  s.tallest = new Map<number, number>()
  for (const [partId, owner] of s.ownerOf) {
    const part = s.parts.find((w) => w.id === partId)
    // only a part someone gave a height counts: the tag layer calls an untagged part one storey, and that
    // would pin its owner at one storey too while the part itself is inferred at six
    if (!part || !hasHeightTag(part.tags)) continue
    const pp = getBuildingParamsFromOSMTags(part.tags) as { buildingLevels?: number; buildingHeight?: number }
    const lv = pp.buildingLevels ?? (pp.buildingHeight ? Math.round(pp.buildingHeight / 3.5) : undefined)
    if (lv !== undefined) s.tallest.set(owner.id, Math.max(s.tallest.get(owner.id) ?? 0, lv))
  }
}
