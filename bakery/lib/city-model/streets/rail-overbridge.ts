/**
 * A STREET OVER A STATION'S THROAT (owner, 2026-10-31, the Place de l'Europe, 48.8788, 2.3234: "a crater under the roundabout"; PARIS_BUGS.md's first after the rail audit). The Pont de l'Europe, Caillebotte's,
 * is a star of steel beams over the tracks into Saint-Lazare: OSM has it as one `man_made=bridge bridge:structure=beam` outline, and the tracks under it as `tunnel=yes`. So the bake drew no track under it, a stone
 * tunnel mouth stood at every end, the outline's star failed `straightOutline` and drew nothing, and the lidar's ground fell from the street to the tracks' bed in one 4 m cell: the crater. It is not one bridge's
 * trouble: OSM outlines 69 bridges in the box with main-line tracks under them, the Est's under the Rue La Fayette and the Nord's under the Boulevard de la Chapelle among them.
 *
 * So every outline a street stands on with tracks below it is drawn from the outline itself, whatever its shape, here and not as a Seine bridge's arches:
 *
 *        railing  ┬──┬──┬──┬──┬──┬     where the ground beyond its edge falls away, and only there
 *   the deck ─────┴──┴──┴──┴──┴──┴     a slab over whatever of the outline's ground is lower than the street: the crater goes under it
 *    plate girder ████████████████     a riveted plate, flanges and stiffeners
 *                 ▓▓▓▌▐▓▓▓▌▐▓▓▓▌▐▓     where the ground behind it is solid: dark, on steel posts, where a track goes in, and a stone abutment where none does
 *                                      where the ground behind it is cut too: nothing, and the tracks run on under it
 *
 * The ways on it keep drawing their own running surfaces (bridges.ts `deck`, `structured`). Paris only: `styles` (game.ts) is empty elsewhere.
 */
import { unpackPoints, type PackedEdge, type PackedRail } from '../package.ts'

type P = { x: number; z: number }
/** a track this far under the street is under the bridge, not on it */
const CLEAR = 3
/** an outline with a track standing this near the street's level on it is a railway's bridge */
const ON_IT = 1.2

const inRing = (r: P[], x: number, z: number): boolean => {
  let o = false
  for (let i = 0, j = r.length - 1; i < r.length; j = i++) {
    if ((r[i].z > z) !== (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o
  }
  return o
}

const nearRing = (r: P[], x: number, z: number, pad: number): boolean => {
  if (inRing(r, x, z)) return true
  for (let i = 0, j = r.length - 1; i < r.length; j = i++) {
    const a = r[j], dx = r[i].x - a.x, dz = r[i].z - a.z
    const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1)))
    if (Math.hypot(a.x + dx * t - x, a.z + dz * t - z) < pad) return true
  }
  return false
}

export interface DeckPost { x: number; z: number; y: number }

/** Along a rail every 4 m, with its own height if it has one. */
function alongRail(r: Pick<PackedRail, 'points' | 'heights'>, visit: (x: number, z: number, h: number | undefined) => void): void {
  const p = r.points
  for (let i = 2; i < p.length; i += 2) {
    const n = Math.ceil(Math.hypot(p[i] - p[i - 2], p[i + 1] - p[i - 1]) / 4) || 1
    for (let k = i === 2 ? 0 : 1; k <= n; k++) {
      const h0 = r.heights?.[i / 2 - 1], h1 = r.heights?.[i / 2]
      visit(p[i - 2] + ((p[i] - p[i - 2]) * k) / n, p[i - 1] + ((p[i + 1] - p[i - 1]) * k) / n, h0 === undefined || h1 === undefined ? undefined : h0 + ((h1 - h0) * k) / n)
    }
  }
}

/** The heights of the streets on an outline: what its deck's level is read from. Pavements OSM maps as ways of their own lie on the ground under it, and a road under the bridge is under it. */
export function deckPosts(ring: P[], edges: Pick<PackedEdge, 'points' | 'heights' | 'foot' | 'tunnel'>[]): DeckPost[] {
  const out: DeckPost[] = []
  for (const e of edges) {
    if (e.foot || e.tunnel || !e.heights) continue
    const p = unpackPoints(e.points)
    for (let i = 1; i < p.length; i++) {
      // (along it: OSM's straight street over a bridge has its two points off either end)
      const n = Math.ceil(Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z) / 4) || 1
      for (let k = i === 1 ? 0 : 1; k <= n; k++) {
        const x = p[i - 1].x + ((p[i].x - p[i - 1].x) * k) / n, z = p[i - 1].z + ((p[i].z - p[i - 1].z) * k) / n
        if (nearRing(ring, x, z, 2)) out.push({ x, z, y: e.heights[i - 1] + ((e.heights[i] - e.heights[i - 1]) * k) / n })
      }
    }
  }
  if (out.length < 3) return out
  // (a road under the deck is the odd one out: the middle of them is the deck, and what lies well below that is not on it)
  const ys = out.map((q) => q.y).sort((a, b) => a - b), mid = ys[ys.length >> 1]
  return out.filter((q) => q.y > mid - 2.5)
}

/** The deck's level at a point: nearest posts count most, so the arms of a star keep each its own street's slope. */
export function deckLevel(posts: DeckPost[], x: number, z: number): number {
  let w = 0, v = 0
  for (const q of posts) {
    const d = Math.max(0.5, Math.hypot(q.x - x, q.z - z)), k = 1 / (d * d * d)
    w += k
    v += k * q.y
  }
  return v / (w || 1)
}

/**
 * Does this outline carry a street over a railway? A street stands on it, a track at the ground runs in under it (or stops at its edge, going under), and no track rides on it at the street's level: a railway's own
 * bridge over a street has an outline too. `ground` is what a track without heights of its own lies on.
 */
export function overRailway(ring: P[], posts: DeckPost[], rails: Pick<PackedRail, 'points' | 'heights' | 'kind'>[], ground: (x: number, z: number) => number): boolean {
  if (posts.length < 2) return false
  let under = 0
  for (const r of rails) {
    if (r.kind !== 'rail') continue
    let hit = false
    alongRail(r, (x, z, h) => {
      if (hit || !nearRing(ring, x, z, 3)) return
      const y = h ?? ground(x, z)
      const deck = deckLevel(posts, x, z)
      if (h !== undefined && y > deck - ON_IT) hit = true
      else if (deck - y >= CLEAR) under++
    })
    if (hit) return false
  }
  return under > 0
}

/** how far under a deck's street a pavement may lie and be taken for that street's: the walks along the tracks below it, going under, are further down */
const FOOT_ON_DECK = 3.5

/**
 * The pavements on a street's bridge, at its level (the bake, Paris). OSM maps them as foot ways of their own, and they lay on the ground: 2 m under the Place de l'Europe's deck along its faces (245297: 10.8 m beside a street
 * at 13), the rider and the crowd under the slab. A foot way's points on such an outline take the deck's level; each of a node's ways does the same at that node. Returns how many ways moved.
 */
export function levelFootOnDecks(outlines: { ring: number[] }[], edges: Pick<PackedEdge, 'points' | 'heights' | 'foot' | 'tunnel'>[], rails: Pick<PackedRail, 'points' | 'heights' | 'kind'>[], ground: (x: number, z: number) => number): number {
  let moved = 0
  const foot = edges.filter((e) => e.foot && !e.tunnel && e.heights)
  for (const o of outlines) {
    const ring = unpackPoints(o.ring)
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    const nearBox = (p: number[]): boolean => {
      let a = Infinity, b = -Infinity, c = Infinity, d = -Infinity
      for (let i = 0; i < p.length; i += 2) { a = Math.min(a, p[i]); b = Math.max(b, p[i]); c = Math.min(c, p[i + 1]); d = Math.max(d, p[i + 1]) }
      return b >= x0 - 3 && a <= x1 + 3 && d >= z0 - 3 && c <= z1 + 3
    }
    const posts = deckPosts(ring, edges.filter((e) => !e.foot && nearBox(e.points)))
    const near = rails.filter((r) => nearBox(r.points))
    if (!near.length || !overRailway(ring, posts, near, ground)) continue
    for (const e of foot) {
      if (!nearBox(e.points)) continue
      const p = unpackPoints(e.points)
      let any = false
      for (let i = 0; i < p.length; i++) {
        if (!nearRing(ring, p[i].x, p[i].z, 1)) continue
        const y = deckLevel(posts, p[i].x, p[i].z)
        if (e.heights![i] < y - 0.1 && e.heights![i] >= y - FOOT_ON_DECK) { e.heights![i] = Math.round(y * 100) / 100; any = true }
      }
      if (any) moved++
    }
  }
  return moved
}
