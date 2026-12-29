/**
 * Takes small buildings off the bridges they are part of, and takes the foot ways on streets' bridges over tracks to the deck's
 * level.
 *
 * Takes: groundFine, pkg.
 */
import { unpackPoints } from '../../../../src/city/package.ts'
import { levelFootOnDecks } from '../../../../src/render/rail-overbridge.ts'
import { area, pointInRing } from '../rings.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { fixes } = given
  /*
   * What stands ON a river bridge is part of it (the river audit, 2026-10-30). OSM maps the Pont Alexandre III's four pylons as `building=yes` with a height of
   * 17 m, and they came out as four little Haussmann blocks with windows, each beside the pylon the structure draws (render/bridge-structures.ts). A small building
   * whose middle is inside a river bridge's own outline goes. the river city only; and not a boat or a houseboat, which an outline has never taken in.
   */
  const { names, pylons: withPylons } = fixes<{ names: string; pylons: string[] }>('river-bridges')!, railDecks = fixes<{ id: number; ring: number[] }[]>('rail-decks') ?? []
  const named = new RegExp(names), pylonsOf = new Set(withPylons)
  const rings = s.pkg.bridges!.filter((b) => named.test(b.name ?? '')).map((b) => unpackPoints(b.ring))
  const pylons = s.pkg.bridges!.filter((b) => pylonsOf.has(b.name ?? '')).map((b) => unpackPoints(b.ring))
  const before = s.pkg.buildings.length
  s.pkg.buildings = s.pkg.buildings.filter((q) => {
    const r = unpackPoints(q.ring)
    if (r.length < 3 || Math.abs(area(r)) > 250) return true
    const cx = r.reduce((v, u) => v + u.x, 0) / r.length, cz = r.reduce((v, u) => v + u.z, 0) / r.length
    if (rings.some((g) => pointInRing(g, cx, cz))) return false
    // (the Alexandre III's four stand just off the ends of its outline, on their own plinths at the bank)
    return !pylons.some((g) => g.some((u, i) => {
      const v = g[(i + 1) % g.length], dx = v.x - u.x, dz = v.z - u.z
      const t = Math.max(0, Math.min(1, ((cx - u.x) * dx + (cz - u.z) * dz) / (dx * dx + dz * dz || 1)))
      return Math.hypot(u.x + dx * t - cx, u.z + dz * t - cz) < 16
    }))
  })
  if (s.pkg.buildings.length < before) console.log(`  ${before - s.pkg.buildings.length} buildings on the bridges' outlines gone`)
  // the pavements on a street's bridge over tracks, at its level (render/rail-overbridge.ts)
  const onDecks = levelFootOnDecks([...s.pkg.bridges!, ...railDecks], s.pkg.edges, s.pkg.rails ?? [], s.groundFine)
  if (onDecks) console.log(`  ${onDecks} foot ways on streets' bridges over tracks taken to the deck's level`)
}
