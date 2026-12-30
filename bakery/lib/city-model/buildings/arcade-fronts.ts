/**
 * ARCADED BLOCKS (owner, 2026-12-09, Rue de Rivoli opposite the Louvre: "the second floor is improbably suspended in the air"):
 * OSM maps the Rivoli blocks east of the Rue de l'Échelle (lon 2.3324–2.3408) as a ground part behind and, over the gallery, a
 * strip of `building:part` raised by `building:min_level` (≈ 8 m), with a `covered=arcade` footway under it. The bake keeps the strip
 * as a part with `minHeight`; the mesher draws its walls from there up and a flat soffit under it, and nothing holds it up.
 *
 * This finds those strips and, on each, the walls that face the street (where the arches go) — pure, so a tool can count
 * them; render/arcades.ts builds the piers, arches, gallery, balcony and lanterns on them.
 */

type P = { x: number; z: number }

/** detection thresholds (m): the raise a gallery can have, how much passage must run under a strip, the probe step off a wall */
export const ARCADE_FIND = {
  /** lowest / highest underside of a strip that can be a gallery's ceiling (a mezzanine arcade reaches 8–9 m; under 7 m render/passages.ts vaults it
   *  too, and a low gallery has no room for a round arch over a walker) */
  minRaise: 5.5, maxRaise: 12,
  /** metres of a foot passage (covered=arcade/colonnade/yes) under the strip that make it an arcade */
  minUnder: 4,
  /** a front deeper than this (to the back wall) is the strip's END, seen down its length: one open arch, no pier row */
  stripDepth: 7.5,
  /** the styles the stone arcade dresses (a modern strip on pilotis is not a Rivoli gallery). `classical` is what the
   *  "Rue de Rivoli — arcades" restyle (public/landmarks/paris.json) makes of the strips at runtime; it is also Jussieu's
   *  slabs on pilotis (6 m), so a classical strip must be raised at least classicalRaise */
  styles: /^(haussmann|marais|vosges|classical)$/, classicalRaise: 7,
  /** the styles the bake's cut-back takes (city/arcade-cut.ts): the bake's own, before any restyle */
  cutStyles: /^(haussmann|marais|vosges)$/,
  /** how far either side of a wall's midpoint the ground is probed */
  probe: 1.2,
  /** consecutive ring edges within this angle (deg) are one wall; shorter edges are folded into their neighbours */
  mergeDeg: 12, minEdge: 1.2,
}

/** a ring's straight walls: near-collinear edges merged, slivers folded in */
export function straightWalls(ring: P[]): [P, P][] {
  const F = ARCADE_FIND
  const n = ring.length
  // start at the corner with the sharpest turn, so no wall is split across the ring's seam
  let start = 0, sharp = -1
  const turn = (i: number): number => {
    const a = ring[(i - 1 + n) % n], b = ring[i], c = ring[(i + 1) % n]
    const a1 = Math.atan2(b.z - a.z, b.x - a.x), a2 = Math.atan2(c.z - b.z, c.x - b.x)
    let d = Math.abs(a2 - a1)
    if (d > Math.PI) d = 2 * Math.PI - d
    return d
  }
  for (let i = 0; i < n; i++) { const t = turn(i); if (t > sharp) { sharp = t; start = i } }
  const walls: [P, P][] = []
  let a = ring[start]
  let dir: number | null = null
  for (let k = 1; k <= n; k++) {
    const p = ring[(start + k) % n]
    const q = ring[(start + k - 1) % n]
    const len = Math.hypot(p.x - q.x, p.z - q.z)
    const ang = Math.atan2(p.z - q.z, p.x - q.x)
    if (dir === null) { dir = ang; continue }
    let d = Math.abs(ang - dir)
    if (d > Math.PI) d = 2 * Math.PI - d
    if (d * 180 / Math.PI > F.mergeDeg && len >= F.minEdge) {
      walls.push([a, q])
      a = q
      dir = ang
    }
  }
  walls.push([a, ring[start]])
  return walls.filter(([p, q]) => Math.hypot(q.x - p.x, q.z - p.z) >= F.minEdge)
}
