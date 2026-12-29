/**
 * Lifts the walks over the bay onto their piers or floats, and ramps the ends of foot bridges down. Changes the heights of the
 * streets.
 *
 * Takes: ways, relations, proj, kept, wetAreas, seaLevel, groundAt.
 */
import { unpackPoints } from '../../../../src/city/package.ts'
import { waterLookup } from '../../../../src/render/watermask.ts'
import { extendFootBridges, liftWalksOffTheSea, rampFootBridgeEnds } from '../../../../tools/bridges.ts'
import { outerRings } from '../../../../tools/overpass.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { params } = given
  // the walks over the bay off the sea bed: onto their piers' decks, or a float (tools/bridges.ts `liftWalksOffTheSea`)
  if (s.seaLevel !== null) {
    const piers: { ring: { x: number; z: number }[]; floating: boolean }[] = []
    for (const w of s.ways) {
      if (w.tags.man_made !== 'pier' || !w.geometry || w.geometry.length < 4) continue
      const a = w.geometry[0], b = w.geometry[w.geometry.length - 1]
      if (Math.abs(a.lat - b.lat) > 1e-9 || Math.abs(a.lon - b.lon) > 1e-9) continue   // (a pier drawn as a line has no outline)
      piers.push({ ring: w.geometry.slice(0, -1).map((g) => s.proj.toLocal(g)), floating: w.tags.floating === 'yes' })
    }
    for (const r of s.relations) {
      if (r.tags.man_made !== 'pier') continue
      for (const ring of outerRings(r)) piers.push({ ring: ring.slice(0, -1).map((g) => s.proj.toLocal(g)), floating: r.tags.floating === 'yes' })
    }
    // (over the water by the bake's own sea and lakes, the coastline being the shore — not by the elevation tiles)
    const waterAt = waterLookup(s.wetAreas.map((a) => {
      const ring = unpackPoints(a.ring)
      let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
      for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
      return { ring, holes: (a.holes ?? []).map(unpackPoints), x0, x1, z0, z1, level: 0 }
    }))
    const lifted = liftWalksOffTheSea(s.kept, s.seaLevel, piers, 3.5, (x, z) => waterAt(x, z) !== null)
    if (lifted.size) console.log(`  ${lifted.size} walks lifted off the sea bed onto ${piers.length} piers' decks and floats`)
  }
  // a foot bridge's ends down to the paths they meet (tools/bridges.ts `rampFootBridgeEnds`), after the foot ways held up at a
  // short-mapped bridge's deck are taken into it (`extendFootBridges`)
  {
    const x = extendFootBridges(s.kept, s.groundAt)
    if (x.size) console.log(`  ${x.size} foot ways held over the ground at a foot bridge's deck taken into the bridge (${[...x].slice(0, 8).join(', ')})`)
    const r = rampFootBridgeEnds(s.kept, params['raised-approaches'])
    if (r.size) console.log(`  ${r.size} foot-bridge ends graded down to the paths they join`)
  }
}
