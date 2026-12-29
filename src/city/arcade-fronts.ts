/**
 * ARCADED BLOCKS (owner, 2026-12-09, Rue de Rivoli opposite the Louvre: "the second floor is improbably suspended in the air"):
 * OSM maps the Rivoli blocks east of the Rue de l'Échelle (lon 2.3324–2.3408) as a ground part behind and, over the gallery, a
 * strip of `building:part` raised by `building:min_level` (≈ 8 m), with a `covered=arcade` footway under it. The bake keeps the strip
 * as a part with `minHeight`; the mesher draws its walls from there up and a flat soffit under it, and nothing holds it up.
 *
 * This finds those strips and, on each, the walls that face the street (where the arches go) — pure, so a tool can count
 * them; render/arcades.ts builds the piers, arches, gallery, balcony and lanterns on them.
 */
import { unpackPoints, type PackedBuilding, type PackedEdge } from './package.ts'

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

export interface ArcadeFront {
  /** the wall's ends, along the street; `n` is its outward normal (towards the street) */
  a: P; b: P; n: P
  /** the strip's underside (the gallery's ceiling height above the ground) */
  raise: number
  /** how deep the gallery runs behind this wall, to the back wall (m) */
  depth: number
  /** the clear distance from the wall to the nearest foot passage's centreline under it (m), or Infinity */
  footAt: number
  /** the strip's end, seen down its length (depth > stripDepth): one open arch across it, no pier row */
  end: boolean
}

export interface Arcade {
  id: number; style: PackedBuilding['style']; fronts: ArcadeFront[]; ring: P[]
  /** metres of mapped foot passage under the strip (0: found by its shape alone) */
  under: number
}

function inside(r: P[], x: number, z: number): boolean {
  let o = false
  for (let i = 0, j = r.length - 1; i < r.length; j = i++) {
    if ((r[i].z > z) !== (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o
  }
  return o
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

/**
 * The arcaded strips among a tile's buildings, with their street fronts. `buildings` should include the neighbours, so the
 * ground behind a strip at a tile's edge is seen.
 */
export function findArcades(buildings: PackedBuilding[], edges: PackedEdge[], only?: (b: PackedBuilding) => boolean, why?: Map<number, string>): Arcade[] {
  const F = ARCADE_FIND
  // (most tiles have no candidate at all: nothing more to look at)
  if (!buildings.some((b) => (b.minHeight ?? 0) >= F.minRaise && (b.minHeight ?? 0) <= F.maxRaise && F.styles.test(b.style ?? ''))) return []
  const CELL = 40
  type Item = { b: PackedBuilding; r: P[]; x0: number; x1: number; z0: number; z1: number }
  const grid = new Map<string, Item[]>()
  const items: Item[] = []
  for (const b of buildings) {
    const r = unpackPoints(b.ring)
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const q of r) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    const it = { b, r, x0, x1, z0, z1 }
    items.push(it)
    for (let gx = Math.floor(x0 / CELL); gx <= Math.floor(x1 / CELL); gx++) for (let gz = Math.floor(z0 / CELL); gz <= Math.floor(z1 / CELL); gz++) {
      const k = `${gx},${gz}`
      ;(grid.get(k) ?? grid.set(k, []).get(k)!).push(it)
    }
  }
  const at = (x: number, z: number, test: (b: PackedBuilding) => boolean, not?: PackedBuilding): boolean => {
    for (const q of grid.get(`${Math.floor(x / CELL)},${Math.floor(z / CELL)}`) ?? []) {
      if (q.b !== not && x >= q.x0 && x <= q.x1 && z >= q.z0 && z <= q.z1 && test(q.b) && inside(q.r, x, z)) return true
    }
    return false
  }
  const grounded = (b: PackedBuilding): boolean => (b.minHeight ?? 0) < 1
  const raisedPart = (b: PackedBuilding): boolean => (b.minHeight ?? 0) >= F.minRaise
  const feet = edges.filter((e) => e.passage && e.foot).map((e) => unpackPoints(e.points))
  const out: Arcade[] = []
  for (const it of items) {
    const { b, r } = it
    const raise = b.minHeight ?? 0
    if (raise < F.minRaise || raise > F.maxRaise || r.length < 3) continue
    if (only && !only(b)) continue
    if (!F.styles.test(b.style ?? '') || (b.style === 'classical' && raise < F.classicalRaise)) continue
    // how much foot passage runs under it, sampled every half metre
    let under = 0
    const mine: P[][] = []
    for (const f of feet) {
      let here = 0
      for (let i = 1; i < f.length; i++) {
        const l = Math.hypot(f[i].x - f[i - 1].x, f[i].z - f[i - 1].z)
        if (f[i].x < it.x0 - 3 && f[i - 1].x < it.x0 - 3) continue
        if (f[i].x > it.x1 + 3 && f[i - 1].x > it.x1 + 3) continue
        for (let t = 0.25; t < l; t += 0.5) {
          const x = f[i - 1].x + (f[i].x - f[i - 1].x) * t / l, z = f[i - 1].z + (f[i].z - f[i - 1].z) * t / l
          if (x >= it.x0 && x <= it.x1 && z >= it.z0 && z <= it.z1 && inside(r, x, z)) here += 0.5
        }
      }
      if (here > 0) mine.push(f)
      under += here
    }
    const walls = straightWalls(r)
    const fronts: ArcadeFront[] = []
    let backed = false
    for (const [a, c] of walls) {
      const len = Math.hypot(c.x - a.x, c.z - a.z)
      const ux = (c.x - a.x) / len, uz = (c.z - a.z) / len
      // the outward normal: whichever side of the wall's middle is outside the strip
      let nx = uz, nz = -ux
      const mx = (a.x + c.x) / 2, mz = (a.z + c.z) / 2
      if (inside(r, mx + nx * 0.3, mz + nz * 0.3)) { nx = -nx; nz = -nz }
      // the ground just outside and just inside, at three points along the wall
      let open = 0, behind = 0, beneath = 0, cont = 0
      for (const s of [0.2, 0.5, 0.8]) {
        const px = a.x + (c.x - a.x) * s, pz = a.z + (c.z - a.z) * s
        if (at(px + nx * F.probe, pz + nz * F.probe, grounded)) behind++
        else if (at(px + nx * F.probe, pz + nz * F.probe, raisedPart, b)) cont++
        else open++
        if (!at(px - nx * F.probe, pz - nz * F.probe, grounded)) beneath++
      }
      if (behind >= 2) backed = true
      if (open < 2 || beneath < 2) continue
      // the gallery's depth: walk in from the wall's middle until the ground building behind (or the strip's far side)
      let depth = 0
      for (let d = 0.5; d < 20; d += 0.25) {
        const x = mx - nx * d, z = mz - nz * d
        if (at(x, z, grounded) || !inside(r, x, z)) break
        depth = d
      }
      // the nearest passage centreline under the strip, measured in from this wall at its middle
      let footAt = Infinity
      for (const f of mine) for (let i = 1; i < f.length; i++) {
        const dx = f[i].x - f[i - 1].x, dz = f[i].z - f[i - 1].z
        const t = Math.max(0, Math.min(1, ((mx - f[i - 1].x) * dx + (mz - f[i - 1].z) * dz) / (dx * dx + dz * dz || 1)))
        const qx = f[i - 1].x + dx * t, qz = f[i - 1].z + dz * t
        const along = (qx - a.x) * ux + (qz - a.z) * uz
        if (along < -1 || along > len + 1) continue
        const off = -((qx - mx) * nx + (qz - mz) * nz)
        if (off > -0.5) footAt = Math.min(footAt, Math.max(0, off))
      }
      if (depth < 1) continue
      fronts.push({ a, b: c, n: { x: nx, z: nz }, raise, depth, footAt, end: depth > F.stripDepth })
    }
    if (fronts.length === 0) { why?.set(b.id, `no fronts of ${walls.length} walls`); continue }
    // a mapped arcade passage under it (covered=arcade/colonnade footways) — or, where none is mapped (the blocks the bake cut
    // back, city/arcade-cut.ts), a shallow strip with its building behind it
    const shallow = backed && fronts.some((f) => !f.end)
    if (under < F.minUnder && !shallow) { why?.set(b.id, `under ${under} backed ${backed}`); continue }
    out.push({ id: b.id, style: b.style, fronts, ring: r, under })
  }
  return out
}
