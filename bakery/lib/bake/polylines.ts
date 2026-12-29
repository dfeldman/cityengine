/** Lines of points in metres: length along them, inside a ring, crossings, points put in between. */
import type { BridgeEdge, BridgeWorld } from './bridges.ts'

/**
 * Heights for bridges and the ways that climb onto them (IMPROVEMENTS §2.4).
 *
 * Every street was at ground level: the Loop's L ran down the middle of the street, an overpass was coplanar
 * with the road it crossed, and the trainer was sent 0% on a bridge approach. A bridge edge gets its own
 * `heights[]` here, and the edges leading onto it a ramp, so the deck is somewhere and the grade is real.
 *
 * The rise is what the crossing needs, not a constant. Over water it is the clearance a boat needs above the
 * water, measured from the ends — which on the river's high quays is almost nothing, so the Pont Marie keeps
 * its gentle hump instead of a 17% ramp — clamped to 0.8–5 m. Over another way it is 5.5 m per layer above
 * that way. Otherwise 2 m.
 *
 * The profile: a raised-cosine hump within the span when that stays under 6%; otherwise a level deck at the
 * full rise, and the connected non-bridge edges ramped down to the ground over up to 60 m.
 */
export type Pt = { x: number; z: number }

export const pts = (flat: number[]): Pt[] => {
  const out: Pt[] = []
  for (let i = 0; i < flat.length; i += 2) out.push({ x: flat[i], z: flat[i + 1] })
  return out
}

export function cumulative(p: Pt[]): number[] {
  const c = [0]
  for (let i = 1; i < p.length; i++) c.push(c[i - 1] + Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z))
  return c
}

export function inside(ring: Pt[], x: number, z: number): boolean {
  let hit = false
  for (let i = 0, j = ring.length - 1; i < ring.length; j = i++) {
    const a = ring[i]
    const b = ring[j]
    if ((a.z > z) !== (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) hit = !hit
  }
  return hit
}

/** Where segments p1p2 and q1q2 cross, as a parameter along the first, or null. */
export function cross(p1: Pt, p2: Pt, q1: Pt, q2: Pt): number | null {
  const d = (p2.x - p1.x) * (q2.z - q1.z) - (p2.z - p1.z) * (q2.x - q1.x)
  if (Math.abs(d) < 1e-9) return null
  const t = ((q1.x - p1.x) * (q2.z - q1.z) - (q1.z - p1.z) * (q2.x - q1.x)) / d
  const u = ((q1.x - p1.x) * (p2.z - p1.z) - (q1.z - p1.z) * (p2.x - p1.x)) / d
  return t >= 0 && t <= 1 && u >= 0 && u <= 1 ? t : null
}

/**
 * Points every 10 m or closer, heights alongside. A bridge mapped as two points has no vertex in the middle
 * of its span for a hump to be at — the deck would be a straight line from end to end.
 */
export function densify(e: BridgeEdge, world: BridgeWorld): void {
  const p = pts(e.points)
  const h = e.heights ?? p.map((q) => world.ground(q.x, q.z))
  const np: number[] = [p[0].x, p[0].z]
  const nh: number[] = [h[0]]
  for (let i = 1; i < p.length; i++) {
    const L = Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z)
    const n = Math.max(1, Math.ceil(L / 10))
    for (let k = 1; k <= n; k++) {
      const t = k / n
      np.push(Math.round((p[i - 1].x + (p[i].x - p[i - 1].x) * t) * 100) / 100,
        Math.round((p[i - 1].z + (p[i].z - p[i - 1].z) * t) * 100) / 100)
      nh.push(h[i - 1] + (h[i] - h[i - 1]) * t)
    }
  }
  e.points = np
  e.heights = nh
}
