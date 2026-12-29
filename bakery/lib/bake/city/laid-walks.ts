/**
 * Lays single walks the region lists: a street that is flat over an island, walks on the levels of a model, elevated walks and the
 * ways up to them. Changes the streets, their list too.
 *
 * Takes: proj, streetRegion, kept, buildings, inRing, groundAt.
 */
import { modelLevelAt, onLevels } from '../../../../src/city/model-walks.ts'
import { unpackPoints } from '../../../../src/city/package.ts'
import { openElevatedWalks } from '../../../../tools/elevated-walks.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec } = given
  /*
   * THE PONT NEUF CROSSES THE CITÉ AT ONE LEVEL (owner, 2026-10-31: "the bridge is really messed up where it goes over the island. there are a bunch of
   * stray staircases imported from osm around the statue"). Over the island it is mapped as streets at grade, with foot bridges and tunnels between the
   * steps round Henri IV, and the ramps up to those stood the road 5 m over both of its own arms. Every way in the ring takes the bridge's level, easing back to
   * its own over `fade` outside; and the terre-plein's steps and walks go, for the model that draws the platform (landmarks/paris/bugs/terre-plein.ts).
   */
  for (const f of s.streetRegion.flatStreets ?? []) {
    const flat = (ring: [number, number][]): number[] => ring.flatMap(([lat, lon]) => { const q = s.proj.toLocal({ lat, lon }); return [q.x, q.z] })
    const ring = flat(f.ring)
    const heads: number[] = []
    for (const e of s.kept) {
      if (!e.bridge || e.name !== f.deck || !e.heights) continue
      unpackPoints(e.points).forEach((q, i) => { if (s.inRing(ring, q.x, q.z)) heads.push(e.heights![i]) })
    }
    if (!heads.length) { console.warn(`  ${f.name}: no deck in the ring`); continue }
    heads.sort((a, b) => a - b)
    const y = heads[heads.length >> 1]
    const FADE = f.fade ?? 18
    const off = (x: number, z: number): number => {
      let d = Infinity
      for (let i = 0; i < ring.length; i += 2) {
        const j = (i + 2) % ring.length, dx = ring[j] - ring[i], dz = ring[j + 1] - ring[i + 1]
        const t = Math.max(0, Math.min(1, ((x - ring[i]) * dx + (z - ring[i + 1]) * dz) / (dx * dx + dz * dz || 1)))
        d = Math.min(d, Math.hypot(ring[i] + dx * t - x, ring[i + 1] + dz * t - z))
      }
      return d
    }
    const platform = f.clearWalks ? flat(f.clearWalks) : null
    let flattened = 0, cleared = 0, w = 0
    for (const e of s.kept) {
      const ps = unpackPoints(e.points)
      const within = ps.filter((q) => s.inRing(ring, q.x, q.z)).length
      const onPlatform = platform ? ps.filter((q) => s.inRing(platform, q.x, q.z)).length : 0
      const walk = e.foot || e.kind === 'steps'
      if (walk && (onPlatform * 2 >= ps.length || (e.kind === 'steps' && within > 0))) { cleared++; continue }
      s.kept[w++] = e
      if (!e.heights || (within === 0 && !ps.some((q) => off(q.x, q.z) < FADE))) continue
      e.heights = e.heights.map((h, i) => {
        const q = ps[i]
        const k = s.inRing(ring, q.x, q.z) ? 1 : Math.max(0, 1 - off(q.x, q.z) / FADE)
        return Math.round((h + (y - h) * k) * 100) / 100
      })
      if (within === ps.length) delete e.ramp
      flattened++
    }
    s.kept.length = w
    console.log(`  ${f.name}: ${flattened} ways at ${y.toFixed(2)} m, ${cleared} walks and steps gone`)
  }
  // walks on a model's own paved levels (region `modelWalks`: the Trocadéro's parvis, whose paths were draped on the ground under its paving)
  for (const m of s.streetRegion.modelWalks ?? []) {
    const levelAt = modelLevelAt([m], s.proj)!
    let lifted = 0, cleared = 0, w = 0
    for (const e of s.kept) {
      const walk = e.foot || e.kind === 'steps'
      const ps = walk ? unpackPoints(e.points) : []
      const on = ps.filter((q) => levelAt(q.x, q.z) !== null).length
      if (walk && e.kind === 'steps' && on * 2 >= ps.length) { cleared++; continue }
      s.kept[w++] = e
      if (!walk || !on || !e.heights) continue
      e.heights = onLevels(levelAt, ps, e.heights)!.heights
      delete e.ramp
      lifted++
    }
    s.kept.length = w
    console.log(`  ${m.name}: ${lifted} walks on its levels, ${cleared} steps gone`)
  }
  /*
   * Walks on a viaduct's roof (BUGS.md #32): the Coulée Verte runs along the top of the Viaduc des Arts, which
   * OSM gives no height; its ways came out at street level, inside the viaduct, with only its street crossings
   * standing up as lone footbridges. Each runs at the region's height over the ground, smoothed along it, and
   * where it is not over a building it is a bridge (render/bridges.ts draws the slab and piers).
   */
  const walks = new Map((s.streetRegion.elevatedWalks ?? []).map((w) => [w.name, w]))
  let lifted = 0
  if (walks.size) {
    const overBuilding = (x: number, z: number): boolean => s.buildings.some((b) => {
      const r = b.ring
      let o = false
      for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) {
        if ((r[i + 1] > z) !== (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o
      }
      return o
    })
    for (const e of s.kept) {
      const w = e.name ? walks.get(e.name) : undefined
      if (w === undefined) continue
      const h = w.height
      const ps = unpackPoints(e.points)
      // (the Coulée verte's name runs on past the Viaduc des Arts to the Bois de Vincennes, on the ground and in its tunnels)
      if (w.eastTo !== undefined && ps[Math.floor(ps.length / 2)].x > s.proj.toLocal({ lat: spec.centre.lat, lon: w.eastTo }).x) continue
      e.heights = ps.map((q) => Math.round((s.groundAt(q.x, q.z) + h) * 100) / 100)
      const mid = ps[Math.floor(ps.length / 2)]
      e.bridge = !overBuilding(mid.x, mid.z) || undefined
      lifted++
    }
  }
  if (lifted) console.log(`  ${lifted} walks lifted onto their viaduct`)
  {
    const o = openElevatedWalks(s.kept, s.streetRegion.elevatedWalks ?? [], (lon) => s.proj.toLocal({ lat: spec.centre.lat, lon }).x)
    if (o.opened) console.log(`  elevated walks ridden: ${o.opened} ways, ${o.flights} flights up, ${o.ramped} ways ramped down`)
  }
}
