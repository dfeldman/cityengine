/**
 * Finishes the buildings: one inside another set back, public ones in their dress, floating slabs and raised outlines brought to the
 * ground. Changes the list of buildings.
 *
 * Takes: proj, kept, recordOf, buildings, audit, raisedOutlines.
 */
import { cutArcadeStrips } from '../../../../src/city/arcade-cut.ts'
import { insetNested } from '../../../../src/city/nesting.ts'
import { type PackedBuilding, unpackPoints } from '../../../../src/city/package.ts'
import { pointInRing } from '../rings.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec } = given
  /*
   * The road and pavement polygons used to be unioned here, offline, with a polygon clipper. That produced
   * exactly the right shapes and failed on roughly one tile in six — and a failed tile is a street with no
   * road surface in it. The renderer now paints the same result as ordered layers instead
   * (`src/render/city.ts`), which cannot fail, so the bake no longer computes them.
   */

  // a building mapped inside another pulled in a hand's width, so their shared walls stop z-fighting — here,
  // over the whole city: per streamed tile the pair were often in different tiles and never met (BUGS.md #24)
  // the audit trail, grouped by rule so a systematically wrong style is one sort away (docs/BUILDINGS.md)
  const byRule = new Map<string, number>()
  for (const row of s.audit) { const r = row.split(',')[7]; byRule.set(r, (byRule.get(r) ?? 0) + 1) }
  console.log(`  ${s.audit.length} buildings classified by ${byRule.size} rules`)

  const nested = insetNested(s.buildings)
  s.buildings.length = 0
  for (const b of nested) s.buildings.push(b)
  /*
   * APUR'S PUBLIC BUILDINGS OF THE OLD CITY (its `b_ee`), whatever OSM calls them: most of a government quarter is `building=yes`, and
   * had shops, balconies and shutters. No shops, which is what asks for the government's front (city/facade.ts); and the old hôtels
   * among them in stone, not in the Marais's plaster and shutters.
   */
  if (s.recordOf && spec.region === 'paris') {
    let dressed = 0
    for (const b of s.buildings) {
      if ((b.minHeight ?? 0) > 2 || !/^(haussmann|marais|brick)$/.test(b.style ?? '')) continue
      const rec = s.recordOf(unpackPoints(b.ring).map((q) => s.proj.toLatLon(q))) as { use?: string; construction?: string } | null
      if (rec?.use !== 'facility' || Number(rec.construction) > 5) continue
      b.noShops = true
      if (b.style === 'marais') b.style = 'haussmann'
      dressed++
    }
    console.log(`  ${dressed} public buildings of the old city: no shops, balconies or shutters`)
  }
  /*
   * A SLAB IN THE AIR inside an outline that has parts is one of them, whatever OSM's relation says: four of the Panthéon's parapets
   * (1459134825…) are in no relation, so when its model took the outline away they stayed, hanging over the roof (owner, 2026-10-30:
   * "some random floating stuff near the roof").
   */
  {
    // (the outline itself is gone by now: what stands for it is its parts on the ground, within a metre or two of the slab)
    const CELL = 50
    const grounded = new Map<string, PackedBuilding[]>()
    for (const b of s.buildings) {
      if (b.partOf === undefined || (b.minHeight ?? 0) > 2) continue
      const keys = new Set<string>()
      for (let i = 0; i < b.ring.length; i += 2) keys.add(`${Math.floor(b.ring[i] / CELL)},${Math.floor(b.ring[i + 1] / CELL)}`)
      for (const k of keys) (grounded.get(k) ?? grounded.set(k, []).get(k)!).push(b)
    }
    let adopted = 0
    for (const b of s.buildings) {
      if (b.partOf !== undefined || (b.minHeight ?? 0) <= 2) continue
      let cx = 0, cz = 0
      for (let i = 0; i < b.ring.length; i += 2) { cx += b.ring[i]; cz += b.ring[i + 1] }
      cx /= b.ring.length / 2; cz /= b.ring.length / 2
      const inside = (r: number[], x: number, z: number): boolean => {
        let o = false
        for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) {
          if ((r[i + 1] > z) !== (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o
        }
        return o
      }
      const near = new Set<PackedBuilding>()
      const gx = Math.floor(cx / CELL), gz = Math.floor(cz / CELL)
      for (let dx = -2; dx <= 2; dx++) for (let dz = -2; dz <= 2; dz++) for (const o of grounded.get(`${gx + dx},${gz + dz}`) ?? []) near.add(o)
      // a slab is thin and may ring a court: inside a part at its middle, or at any of its own corners
      const host = [...near].find((o) => inside(o.ring, cx, cz) || (() => { for (let i = 0; i < b.ring.length; i += 2) if (inside(o.ring, b.ring[i], b.ring[i + 1])) return true; return false })())
      if (host) { b.partOf = host.partOf; adopted++ }
    }
    if (adopted) console.log(`  ${adopted} floating slabs adopted by the outline they hang inside`)
  }
  /*
   * A BUILDING IN THE AIR with nothing under it (BUGS.md #279, 2026-10-16): OSM raises a whole building by
   * `building:min_level` where its shop floor is a separate way — or is not mapped at all, and then the apartments over
   * Mission & 18th hung 4 m over the sidewalk. A raised OUTLINE (not a part: a part is raised on purpose, over its own
   * podium) with no building under its centre that reaches its base comes down to the ground.
   */
  {
    const rings = s.buildings.map((b) => {
      const r = unpackPoints(b.ring)
      let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
      for (const q of r) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
      return { b, r, x0, x1, z0, z1 }
    })
    let grounded = 0
    for (const R of rings) {
      const mh = R.b.minHeight ?? 0
      if (mh < 2 || !s.raisedOutlines.has(R.b.id)) continue
      let cx = 0, cz = 0
      for (const q of R.r) { cx += q.x; cz += q.z }
      cx /= R.r.length; cz /= R.r.length
      const held = rings.some((o) => o.b.id !== R.b.id && cx >= o.x0 && cx <= o.x1 && cz >= o.z0 && cz <= o.z1
        && (o.b.minHeight ?? 0) < mh && o.b.height !== undefined && o.b.height >= mh - 1.5 && pointInRing(o.r, cx, cz))
      if (!held) { delete R.b.minHeight; grounded++ }
    }
    if (grounded) console.log(`  raised buildings with nothing under them, grounded: ${grounded}`)
  }
  /*
   * ARCADE CUT-BACK (owner, 2026-12-09, Rue de Rivoli): a block mapped whole from the ground AND with its raised gallery strip
   * over the street face has the strip's footprint cut out of the outline, so the gallery is open ground under the strip and
   * render/arcades.ts stands the strip on its arcade (city/arcade-cut.ts: the rule and its thresholds). ARCADE_CUT=0 off.
   */
  if (spec.region === 'paris') {
    const ac = cutArcadeStrips(s.buildings, s.kept)
    console.log(`  arcade cut-back: ${ac.cut} gallery strips cut out of ${ac.hosts} outlines (skipped ${JSON.stringify(ac.skipped)})`)
  }
}
