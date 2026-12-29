/**
 * Closes trails through buildings, then puts everything together to the package, with skyline and boats; and finds the quay
 * walls. The lists in the package are the lists of the state, not copies.
 *
 * Takes: copyright, timestamp, proj, ext, kept, roundabouts, start, boatWays, buildings, areas, islands, rails, skylineGround,
 *   terrainCredit, datumRaw, seaLevel, terrain, shipped, quayWallsOf, deckZones, fringe.
 * Leaves: quayWalls, pkg.
 */
import { type QuayWall, packPoints } from '../../../../src/city/package.ts'
import { loadZones } from '../hand-files.ts'
import type { Given, State } from './state.ts'
import { DZ_WALL_PAIR, DZ_WALL_TOP_TOL, DZ_WALL_YIELD, dedupeWalls, wallNear } from '../deck-zone-walls.ts'
import { detailOutlines, regionsOf } from '../detail-regions.ts'
import { clearTrailsOfBuildings } from '../trail-clear.ts'

/** what a bake cannot know about itself: the runner's record holds the real one */
const BAKED = '2000-01-01'

export function pass(s: State, given: Given): void {
  const { spec } = given
  {
    // (trails in a clear-of-buildings zone that run through one stay footways: lib/bake/trail-clear.ts; the buildings exist only now)
    const shut = clearTrailsOfBuildings(s.kept, s.buildings, loadZones(spec, (lat, lon) => s.proj.toLocal({ lat, lon })))
    if (shut.length) console.log(`  ${shut.length} paths kept off the bike graph: through a building or in a tunnel (trailsClearBuildings)`)
  }
  s.quayWalls = s.quayWallsOf ? (() => {
      const city = s.quayWallsOf!((x, z) => s.shipped.heightAt(x, z)).filter((q) => !s.deckZones.some((z) => z.near((q.ax + q.bx) / 2, (q.az + q.bz) / 2, 3)))
      // (deduped ACROSS the zones, 2026-11-08: a hand zone's BD TOPO override and the river's band under it draw the same BD TOPO wall lines; per zone, 116 pairs z-fought at Pont National)
      const zone = dedupeWalls(s.deckZones.flatMap((z) => { const v = z.walls(null, (x, zz) => s.shipped.heightAt(x, zz)), rv = z.riverWalls((x, zz) => s.shipped.heightAt(x, zz)); console.log(`  deck zone ${z.spec.name}: ${v.length} wall pieces between levels, ${rv.length} on the river`); return [...v, ...rv] }), s.deckZones.some((z) => z.shape))
      // (a zone's wall out in its band, on a line the city already walls: the city's stands)
      // (the band, 2026-11-09: a city piece along a zone wall, segment-wise within DZ_WALL_YIELD, yields to it; the old midpoint test
      //  below dropped every other 2 m zone piece beside a 4 m city piece, and both were drawn)
      if (s.deckZones.some((z) => z.shape)) {
        // (DZ_WALL_PAIR, 2026-11-10: and a city piece parallel to a zone wall within DZ_WALL_PAIR whose top stands DZ_WALL_TOP_TOL over the
        //  shipped ground just behind it — a second wall out in the river 5 m off the BD TOPO Quai, the owner's "double wall")
        const nearZone = wallNear(zone, DZ_WALL_YIELD), pairZone = wallNear(zone, DZ_WALL_PAIR)
        const proud = (q: QuayWall): boolean => { const L = Math.hypot(q.bx - q.ax, q.bz - q.az) || 1, sh = 0.6 + 1.5; return q.top - s.shipped.heightAt((q.ax + q.bx) / 2 + (q.bz - q.az) / L * sh, (q.az + q.bz) / 2 - (q.bx - q.ax) / L * sh) > DZ_WALL_TOP_TOL }
        let paired = 0
        const ck = city.filter((q) => { if (nearZone(q)) return false; if (pairZone(q) && proud(q)) { paired++; return false } return true })
        const w = [...ck, ...zone]; console.log(`  quay walls: ${w.length} pieces (${city.length - ck.length - paired} city pieces along a zone wall dropped for it, ${paired} beside one standing over no ground)`); return (w)
      }
      const zk = zone.filter((q) => { const mx = (q.ax + q.bx) / 2, mz = (q.az + q.bz) / 2; return s.deckZones.some((z) => !z.shape && z.inside(mx, mz)) || !city.some((o) => Math.hypot((o.ax + o.bx) / 2 - mx, (o.az + o.bz) / 2 - mz) < 1.5) })
      const w = [...city, ...zk]; console.log(`  quay walls: ${w.length} pieces (${zone.length - zk.length} zone pieces in a band dropped for the city's)`); return (w) })() : undefined
  s.pkg = {
    id: spec.id, name: spec.name, origin: spec.centre, radius: spec.radius, ground: spec.ground, region: spec.region,
    seaLevel: s.seaLevel,
    box: { x0: -s.ext.west, x1: s.ext.east, z0: -s.ext.south, z1: s.ext.north },
    ...(regionsOf(spec).length ? { detail: detailOutlines(spec, (g) => s.proj.toLocal(g)) } : {}),
    start: { edgeId: s.start.e.id, s: 0 },
    edges: s.kept, buildings: s.buildings, areas: s.areas, rails: s.rails, terrain: s.terrain, fringe: s.fringe, roundabouts: s.roundabouts, ...(s.islands.length ? { islands: s.islands } : {}),
    ...(spec.skyline ? {
      skyline: spec.skyline.map((sh, i) => {
        const p = s.proj.toLocal(sh)
        // Sacré-Cœur stands on Montmartre: the ground under a far landmark comes from the same tiles
        const baseY = Math.round((s.skylineGround[i] - s.datumRaw) * 10) / 10
        return { name: sh.name, x: Math.round(p.x), z: Math.round(p.z), procedural: sh.procedural, heightM: sh.heightM, baseY,
          ...(sh.bearing !== undefined ? { bearing: sh.bearing } : {}), ...(sh.boost !== undefined ? { boost: sh.boost } : {}),
          ...(sh.hx !== undefined ? { hx: sh.hx } : {}), ...(sh.hz !== undefined ? { hz: sh.hz } : {}) }
      }),
    } : {}),
    attribution: [s.copyright, `OSM base ${s.timestamp}`, s.terrainCredit],
    baked: BAKED,
  }
  s.pkg.boats = s.boatWays.map((w) => ({ id: w.id, ring: packPoints(w.geometry.slice(0, -1).map((g) => s.proj.toLocal(g))),
    ...(w.tags.name ? { name: w.tags.name } : {}) }))
  console.log(`  ${s.pkg.boats.length} boats moored`)
}
