/**
 * Paints streets and brick squares, covers the ground of zones (scrub, moss, meadow, lawns), and sets the widths of bare viaducts and
 * of bridges with cycle lanes.
 *
 * Takes: proj, streetRegion, kept, areas, inRing, zones.
 */
import { packPoints, unpackPoints } from '../../../../src/city/package.ts'
import { mergeBridgeLanes } from '../../../../tools/bridges.ts'
import { centroid } from '../../../../tools/heights.ts'
import { applyStreetPaint, markBrickSquares } from '../../../../tools/street-paint.ts'
import { ccw } from '../rings.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec } = given
  // (not the region's authored ways: their heights are their own, and nothing is ramped up to them)
  // the region's street paint and brick squares (tools/street-paint.ts: Market Street, owner 2026-10-04)
  const painted = applyStreetPaint(s.kept, (s.streetRegion.streetPaint ?? []).map((r) => ({ street: r.street, paint: r.paint,
    from: s.proj.toLocal({ lat: r.from[0], lon: r.from[1] }), to: s.proj.toLocal({ lat: r.to[0], lon: r.to[1] }) })))
  const bricked = markBrickSquares(s.areas, s.kept, s.streetRegion.brickStreets?.names ?? [])
  if (painted.length || bricked) console.log(`  street paint: ${painted.join(' / ')} edges; ${bricked} squares laid in brick`)
  // the parks a zone says are planted BEDS (`ground: 'beds'`: the Presidio Tunnel Tops) — mulch and low shrubs, the
  // lawns mapped inside them the only grass (PackedArea `beds`)
  {
    /*
     * A mapped lawn a zone says is not one (`ground: 'scrub'`): Francisco Park's steep upper slope is grass in OSM and
     * native scrub on the ground (owner's Street View photographs, 2026-10-21) — it becomes park, and so the beds round it.
     */
    const scrubZones = s.zones.filter((zn) => zn.props.ground === 'scrub' || zn.props.ground === 'garden')
    for (const a of s.areas) {
      if (a.kind !== 'grass' || !scrubZones.length) continue
      const c = centroid(unpackPoints(a.ring))
      if (scrubZones.some((zn) => c.x >= zn.bbox[0] && c.x <= zn.bbox[2] && c.z >= zn.bbox[1] && c.z <= zn.bbox[3] && s.inRing(zn.ring, c.x, c.z))) a.kind = 'park'
    }
    const bedZones = s.zones.filter((zn) => zn.props.ground === 'beds' || zn.props.ground === 'garden')
    let n = 0
    if (bedZones.length) for (const a of s.areas) {
      if (a.kind !== 'park') continue
      const r = unpackPoints(a.ring)
      const c = centroid(r)
      const zn = bedZones.find((q) => c.x >= q.bbox[0] && c.x <= q.bbox[2] && c.z >= q.bbox[1] && c.z <= q.bbox[3] && s.inRing(q.ring, c.x, c.z))
      if (zn) { a.beds = true; if (zn.props.ground === 'garden') a.moss = true; n++ }
    }
    if (bedZones.length) console.log(`  ${n} parks laid out as planted beds`)
    /*
     * BIG PARKS ARE MEADOW (owner, 2026-11-26: "always auto tag big parks as meadows"): a park over MEADOW_PARK_M2 (100 ha —
     * the Bois de Boulogne and Vincennes, Golden Gate Park, McLaren, the Presidio; not the Champ de Mars, Luxembourg or
     * Buttes-Chaumont at about 25 ha) has long grass on its open ground. Only the whole polygon can say so: the tiles get
     * clipped pieces, which is why this is decided here and not at run time.
     */
    {
      const MEADOW_PARK_M2 = 1_000_000
      let nm = 0
      for (const a of s.areas) {
        if (a.kind !== 'park' || a.beds) continue
        const r = unpackPoints(a.ring)
        let s2 = 0
        for (let i = 0, j = r.length - 1; i < r.length; j = i++) s2 += (r[j].x + r[i].x) * (r[j].z - r[i].z)
        if (Math.abs(s2) / 2 > MEADOW_PARK_M2) { a.meadow = true; nm++ }
      }
      console.log(`  ${nm} big parks tagged meadow`)
    }
    /*
     * …and a LAWN a zone lays down where OSM maps none (`ground: 'grass'`): the one grass in a park of beds is what OSM
     * says is grass, and at Francisco Park that is the steep upper slope while the mown lawn — the dog run along Bay
     * Street — is not mapped at all (owner, 2026-10-21: "the front is a grass dog park").
     */
    const lawnZones = s.zones.filter((zn) => zn.props.ground === 'grass')
    for (const zn of lawnZones) {
      const pts: { x: number; z: number }[] = []
      for (let i = 0; i < zn.ring.length; i += 2) pts.push({ x: zn.ring[i], z: zn.ring[i + 1] })
      s.areas.push({ kind: 'grass', ring: packPoints(ccw(pts)) })
    }
    if (lawnZones.length) console.log(`  ${lawnZones.length} lawn(s) laid by zone`)
  }
  // (the Boulevard Circulaire: a narrow lane between two wide pavements, on a viaduct with no pedestrians, read as a promenade)
  for (const v of s.streetRegion.bareViaducts ?? []) {
    const c = s.proj.toLocal({ lat: v.lat, lon: v.lon })
    for (const e of s.kept) {
      if (!e.bridge || e.foot || !/^(primary|secondary|trunk|tertiary)(_link)?$/.test(e.kind ?? '') || Math.hypot(e.points[0] - c.x, e.points[1] - c.z) > v.radius) continue
      e.walk = 0.6
      e.width = Math.max(e.width, 7)
    }
  }
  if (spec.region === 'paris') {
    const merged = mergeBridgeLanes(s.kept)
    if (merged.lanes) {
      s.kept.length = 0
      for (const e of merged.edges) s.kept.push(e)
      console.log(`  bridges: ${merged.lanes} cycle lanes merged into their roadways, ${merged.stubs} stubs of lane gone`)
    }
  }
}
