/**
 * Brings the junctions at the ends of road bridges to one level, a plate. Changes the heights of the streets there.
 *
 * Takes: proj, bandAt, streetRegion, kept, lowKeys, quayNodeKey.
 * Leaves: layerCaps, plateWays, plateEnds.
 */
import { type PackedEdge, unpackPoints } from '../../../../src/city/package.ts'
import { DEBUG, DECK_LOW_NAME, JUNCTION_R, PLATE_FREEWAY, PLATE_MIN_ROADS } from '../sizes.ts'
import type { Given, State } from './state.ts'

const JUNCTION_MAX_STEP = 6
/** …eased back to each way's own height over this far past JUNCTION_R */
const JUNCTION_EASE = 30
/** bridge ends this close are one bridgehead plate; its level is this quantile of its roads; a way above it comes down at most this far */
const PLATE_MERGE = 30, PLATE_QUANTILE = 0.75, PLATE_MAX_DROP = 3
/** …and a road with a node this near a bridge end is of its junction though OSM does not join them (Pont National's right end
 *  joined only the Boulevard Poniatowski; Quai de Bercy, 14 m off, was left out of the plate and the level was one way's) */
const PLATE_SEED_R = 15
/** …or any POINT of a road (distance to its segments) this near an end, its height there within PLATE_SEED_DH of the end's: Quai de
 *  Bercy passes 8 m from Pont National's right end at its level with no node near (PLATE_SEED_SEG=0 off). Its level: that of the
 *  roads the end's own joins gathered (the end's height is the lidar's, what a plate corrects). A way well under or over passes */
const PLATE_SEED_SEG = PLATE_SEED_R, PLATE_SEED_DH = 1.5
/** an underpass (tunnel / layer < 0) mouth this near a plate's centre: the ways into it are never of the plate (PLATE_MOUTH_R=0 off) */
const PLATE_MOUTH_R = JUNCTION_R
/** a way whose own heights near a plate sit this far under it is a lower path (a quay walk), not of the junction; ways leaving it climb no steeper than PLATE_GRADE */
const PLATE_LOW = 2.5, PLATE_GRADE = 0.1

export function pass(s: State, given: Given): void {
  const { spec } = given
  s.layerCaps = (s.streetRegion.footBridgeLayers ?? []).map((c) => ({ ...s.proj.toLocal({ lat: c.lat, lon: c.lon }), radius: c.radius, layer: c.layer }))
  // (each way's heights before any bridge lifts them: a bridge found later to be at grade over a cut goes back to them)
  /*
   * A bridgehead's junction at ONE level (owner, 2026-11-05, the Pont de Saint-Cloud: "a spaghetti of roads in the air"). The ground
   * model smears the river's bank into a slope, so the street-level roads round a bridge end sat anywhere from the street's level
   * to 5 m under it, and the ramps up to the deck, laid from those heights, left the junction's ways at as many heights as it has
   * ways. Each surface road point near a road bridge's end comes up to the junction's own level: the upper quartile of the road
   * heights there — the streets that are on the street. Only ever up, and only by a step a bank's smear makes.
   */
  /*
   * …made a PLATE (owner, 2026-11-06: "the bridge head is of course flat on both sides, at street level, and all the roads in the
   * intersection are at the same level"). Road bridge ends within PLATE_MERGE of each other are one junction; every way at grade
   * joined to it — roads, footways, crossings, the bridge's own sidewalks where they land — takes ONE level, the upper quartile of
   * its roads, out to JUNCTION_R and eased back over JUNCTION_EASE; the bridges' ends that land on it take it too, so the decks
   * (bridgeHeights) start from the street and not from the bank's lidar. The lower quays and the ways that join them (their
   * ramps) and steps keep their own heights: the rider chooses the ramp up or the quay under.
   */
  // (the plates' ways and their bridge ends, for the deck clearance after bridgeHeights)
  s.plateWays = new Set<PackedEdge>(); s.plateEnds = []
  if (spec.region === 'paris') {
    const isRoad = (e: PackedEdge): boolean => !e.foot && /^(primary|secondary|trunk|tertiary|unclassified|residential|living_street)(_link)?$/.test(e.kind ?? '')
    const levelRoad = (e: PackedEdge): boolean => isRoad(e) && !PLATE_FREEWAY.test(e.kind ?? '')
    const lowNodes = new Set<number>()
    const isLow = (e: PackedEdge): boolean => { const p = unpackPoints(e.points); for (let i = 1; i < p.length; i++) if (s.lowKeys.has(s.quayNodeKey(p[i - 1])) && s.lowKeys.has(s.quayNodeKey(p[i]))) return true; return false }
    // (regions.json lowerQuays names the UPPER quay streets that have a lower quay under them, not the lower quays: excluding them by
    //  name left Quai de Bercy, Quai d'Orsay… out of their bridgeheads' plates. PLATE_LOW_NAMES=1 brings the old exclusion back)
    for (const e of s.kept) if (isLow(e)) { lowNodes.add(e.a); lowNodes.add(e.b) }
    const flat = (e: PackedEdge): boolean => !e.bridge && !e.tunnel && (e.layer ?? 0) === 0 && !!e.heights && e.kind !== 'steps' && e.kind !== 'elevator'
      && !lowNodes.has(e.a) && !lowNodes.has(e.b)
    const plates: { x: number; z: number; n: number; ends: { x: number; z: number; n: number; h?: number }[] }[] = []
    for (const e of s.kept) {
      if (!e.bridge || e.tunnel || !levelRoad(e)) continue
      const p = e.points
      for (const c of [{ x: p[0], z: p[1], n: e.a, h: e.heights?.[0] }, { x: p[p.length - 2], z: p[p.length - 1], n: e.b, h: e.heights?.[e.heights.length - 1] }]) {
        if (s.bandAt(c.x, c.z)) continue // (the Seine band: no bridgehead plates)
        const q = plates.find((t) => Math.hypot(t.x - c.x, t.z - c.z) < PLATE_MERGE)
        if (q) { q.ends.push(c); q.x = q.ends.reduce((s, t) => s + t.x, 0) / q.ends.length; q.z = q.ends.reduce((s, t) => s + t.z, 0) / q.ends.length }
        else plates.push({ ...c, ends: [c] })
      }
    }
    // (a way into an UNDERPASS mouth near a plate runs at the level under the junction, not on it: Quai de Bercy dives under Pont
    //  National's right bridgehead in three 40 m layer -1 tunnels, the IGN ground there 32.0 m against Bd Poniatowski's 38.4 —
    //  plated, its mouths and the "short underpass ridden in the open" stood at the junction's 5.6 and the quay fell 6 m in 30 m)
    const mouthNodes = new Set<number>()
    if (PLATE_MOUTH_R > 0) for (const e of s.kept) if (e.tunnel || (e.layer ?? 0) < 0) for (const n of [e.a, e.b]) {
      const p = e.points, q = n === e.a ? { x: p[0], z: p[1] } : { x: p[p.length - 2], z: p[p.length - 1] }
      if (plates.some((c) => Math.hypot(q.x - c.x, q.z - c.z) < PLATE_MOUTH_R)) mouthNodes.add(n)
    }
    let mouthWays = 0
    const flatP = (e: PackedEdge): boolean => flat(e) && !mouthNodes.has(e.a) && !mouthNodes.has(e.b)
    for (const e of s.kept) if (flat(e) && !flatP(e)) mouthWays++
    if (DEBUG) console.log(`  [plate] ${mouthNodes.size} underpass mouths near plates, ${mouthWays} ways into them kept off the plates`)
    const atNode = new Map<number, PackedEdge[]>()
    for (const e of s.kept) if (flatP(e)) for (const n of [e.a, e.b]) (atNode.get(n) ?? atNode.set(n, []).get(n)!).push(e)
    const nodeXZ = (e: PackedEdge, n: number): { x: number; z: number } => n === e.a ? { x: e.points[0], z: e.points[1] } : { x: e.points[e.points.length - 2], z: e.points[e.points.length - 1] }
    const reach = JUNCTION_R + JUNCTION_EASE
    const flatRoads = s.kept.filter((e) => flatP(e) && isRoad(e))
    let levelled = 0, made = 0, landed = 0, segTotal = 0
    for (const c of plates) {
      // (the ways OF the junction, walked from its ends through joins within reach: a way passing under it, joined nowhere near — the
      //  périphérique under the Grande Armée at Porte Maillot — is not one of them)
      const got = new Set<PackedEdge>(), seen = new Set<number>(c.ends.map((t) => t.n))
      for (const [n, es] of atNode) if (!seen.has(n) && es.some(isRoad)) {
        const q = nodeXZ(es[0], n)
        if (c.ends.some((t) => Math.hypot(q.x - t.x, q.z - t.z) < PLATE_SEED_R)) seen.add(n)
      }
      const walk = (todo: number[]): void => {
        while (todo.length) {
          const n = todo.pop()!
          for (const e of atNode.get(n) ?? []) {
            got.add(e)
            const m = n === e.a ? e.b : e.a, q = nodeXZ(e, m)
            if (!seen.has(m) && Math.hypot(q.x - c.x, q.z - c.z) < reach) { seen.add(m); todo.push(m) }
          }
        }
      }
      walk([...seen])
      // (seeded by a segment: a road passing the end at the level of the ways joined to it is of the junction, its nodes within
      //  reach walked on from. It never FOUNDS a plate — bake 3 let Quai d'Ivry under Pont National's elevated left end found one at
      //  the quay's 1.8 — and a lower-quay road (DECK_LOW_NAME: Voie Georges Pompidou under Pont Mirabeau) is never of one)
      let segSeeded = 0
      const base = [...got].flatMap((e) => e.heights!.filter((_, i) => levelRoad(e) && Math.hypot(e.points[2 * i] - c.x, e.points[2 * i + 1] - c.z) < JUNCTION_R)).sort((x, y) => x - y)
      if (PLATE_SEED_SEG > 0 && base.length >= PLATE_MIN_ROADS) {
        const baseLevel = base[Math.floor(base.length * PLATE_QUANTILE)], more: number[] = []
        for (const e of flatRoads) {
          if (got.has(e) || DECK_LOW_NAME.test(e.name ?? '')) continue
          const p = e.points, h = e.heights!
          let hit = false
          for (let i = 1; i < h.length && !hit; i++) {
            const ax = p[2 * i - 2], az = p[2 * i - 1], rx = p[2 * i] - ax, rz = p[2 * i + 1] - az, L2 = rx * rx + rz * rz
            for (const t of c.ends) {
              const u = L2 > 0 ? Math.max(0, Math.min(1, ((t.x - ax) * rx + (t.z - az) * rz) / L2)) : 0
              if (Math.hypot(ax + rx * u - t.x, az + rz * u - t.z) < PLATE_SEED_SEG && Math.abs(h[i - 1] + (h[i] - h[i - 1]) * u - baseLevel) < PLATE_SEED_DH) { hit = true; break }
            }
          }
          if (!hit) continue
          got.add(e); segSeeded++
          for (const n of [e.a, e.b]) { const q = nodeXZ(e, n); if (!seen.has(n) && Math.hypot(q.x - c.x, q.z - c.z) < reach) { seen.add(n); more.push(n) } }
        }
        walk(more)
      }
      const pts: { e: PackedEdge; i: number; d: number }[] = []
      for (const e of got) for (let i = 0; i < e.heights!.length; i++) {
        const d = Math.hypot(e.points[2 * i] - c.x, e.points[2 * i + 1] - c.z)
        if (d < reach) pts.push({ e, i, d })
      }
      const roads = pts.filter((q) => q.d < JUNCTION_R && levelRoad(q.e)).map((q) => q.e.heights![q.i]).sort((a, b) => a - b)
      if (roads.length < PLATE_MIN_ROADS) {
        if (DEBUG) console.log(`  [plate] ${Math.round(c.x)},${Math.round(c.z)} none: ${roads.length} road points (an elevated approach?), ways ${got.size}`)
        continue
      }
      const level = roads[Math.floor(roads.length * PLATE_QUANTILE)]
      made++; segTotal += segSeeded
      for (const e of got) s.plateWays.add(e)
      for (const t of c.ends) s.plateEnds.push({ x: t.x, z: t.z })
      if (DEBUG) {
        const qn = (f: number): string => roads[Math.floor(roads.length * f)].toFixed(1)
        console.log(`  [plate] ${Math.round(c.x)},${Math.round(c.z)} level ${level.toFixed(2)} (q25 ${qn(0.25)} q50 ${qn(0.5)} q75 ${qn(0.75)} of ${roads.length}) ends ${c.ends.map((t) => `${Math.round(t.x)},${Math.round(t.z)}`).join(' ')} ways ${got.size}${segSeeded ? ` (${segSeeded} seeded by a segment)` : ''}`)
      }
      // (a quay walk joined to the junction, its plate-side end well under it, stays down: the plate pulled their ends up to the
      //  street. The end, not the way's median: a street's carriageway and its sidewalk then agree)
      const low = new Set<PackedEdge>(), seen0 = new Set(c.ends.map((t) => t.n))
      for (const e of got) {
        const h = e.heights!, p = e.points
        const da = Math.hypot(p[0] - c.x, p[1] - c.z), db = Math.hypot(p[p.length - 2] - c.x, p[p.length - 1] - c.z)
        // (…but never a way off the bridge's own end, which the lidar takes at quay level under the abutment)
        if (seen0.has(e.a) || seen0.has(e.b)) continue
        if ((da <= db ? h[0] : h[h.length - 1]) < level - PLATE_LOW) low.add(e)
      }
      const lifted = new Map<PackedEdge, Set<number>>()
      for (const q of pts) {
        if (low.has(q.e)) continue
        const h = q.e.heights![q.i], w = Math.min(1, (reach - q.d) / JUNCTION_EASE)
        if (level - h > JUNCTION_MAX_STEP || h - level > PLATE_MAX_DROP) continue
        q.e.heights![q.i] = Math.round((h + (level - h) * w) * 100) / 100; levelled++
        if (w > 0) (lifted.get(q.e) ?? lifted.set(q.e, new Set()).get(q.e)!).add(q.i)
      }
      // ways leaving the plate fall from it no steeper than PLATE_GRADE (a quay road's 4.7 m in 22 m was a 20% ramp; a point
      //  skipped as too far under the plate stood a cliff below its eased neighbour): lift only, outward from what was levelled
      for (const [e, seeds] of lifted) {
        const h = e.heights!, seg = (i: number): number => Math.hypot(e.points[2 * i] - e.points[2 * i - 2], e.points[2 * i + 1] - e.points[2 * i - 1])
        let go = false
        for (let i = 0; i < h.length; i++) { if (go && i) h[i] = Math.max(h[i], Math.round((h[i - 1] - PLATE_GRADE * seg(i)) * 100) / 100); if (seeds.has(i)) go = true }
        go = false
        for (let i = h.length - 1; i >= 0; i--) { if (go && i < h.length - 1) h[i] = Math.max(h[i], Math.round((h[i + 1] - PLATE_GRADE * seg(i + 1)) * 100) / 100); if (seeds.has(i)) go = true }
      }
      // the bridges' ends that land on the plate (their roadways and their own sidewalks)
      const onPlate = new Set<number>()
      for (const e of got) for (const n of [e.a, e.b]) { const q = nodeXZ(e, n); if (Math.hypot(q.x - c.x, q.z - c.z) < JUNCTION_R) onPlate.add(n) }
      for (const t of c.ends) onPlate.add(t.n)
      for (const e of s.kept) {
        if (!e.bridge || e.tunnel || !e.heights) continue
        if (onPlate.has(e.a)) { e.heights[0] = level; landed++ }
        if (onPlate.has(e.b)) { e.heights[e.heights.length - 1] = level; landed++ }
      }
    }
    if (made) console.log(`  bridgehead plates: ${made} junctions at one level, ${levelled} way points on them, ${landed} bridge ends landed, ${segTotal} ways seeded by a segment`)
  }
}
