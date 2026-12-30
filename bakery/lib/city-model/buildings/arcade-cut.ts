/**
 * ARCADE CUT-BACK (owner, 2026-12-09: "let's rebake"): west of the Rue de l'Échelle, round the Place des Pyramides and by the
 * Concorde, OSM maps a Rivoli block as its whole outline from the ground up AND, over the gallery, the raised strip
 * (`building:part`, `building:min_level` 2 ≈ 8 m). The outline is solid to the street, so the strip sits inside it and the
 * gallery is a wall. The bake cuts the strip's footprint out of the outline beneath it — then the strip stands over open
 * ground, as the mapped blocks east of the Rue de l'Échelle do, and render/arcades.ts stands it on its arcade.
 *
 * Only where it is an arcade: a stone-style strip raised 5.5–12 m, shallow, lying along the host's outer wall with a street
 * outside — not a courtyard overhang (the open side is a court), not a bridge between wings (no street, or another building).
 */
import pc from 'polygon-clipping'
import type { PackedBuilding, PackedEdge } from '../package.ts'
import { ARCADE_FIND, straightWalls } from './arcade-fronts.ts'

type P = { x: number; z: number }

/** the cut-back's thresholds (m) — tune here */
export const ARCADE_CUT = {
  /** the strip's share of its area inside the host before it counts as standing in it */
  inside: 0.6,
  /** the host must rise this far over the strip's underside (a low neighbour is not the block it hangs from) */
  hostOver: 3,
  /** a street wall of the strip lies within this of the host's outer wall */
  onWall: 1.0,
  /** the street wall's least length, and the strip's greatest depth (area over street-wall length) */
  minFront: 6, maxDepth: 7.5,
  /** how far out the open side is probed, and how near a road's centreline must be to it (a street, not a court) */
  probe: 1.5, streetReach: 30,
  /** pieces of the host the cut leaves, smaller than this, are slivers and dropped */
  sliver: 4,
}

const unpack = (r: number[]): P[] => { const o: P[] = []; for (let i = 0; i < r.length; i += 2) o.push({ x: r[i], z: r[i + 1] }); return o }
const pack = (r: P[]): number[] => r.flatMap((q) => [q.x, q.z])
const signedArea = (r: P[]): number => { let a = 0; for (let i = 0, j = r.length - 1; i < r.length; j = i++) a += (r[j].x - r[i].x) * (r[j].z + r[i].z); return a / 2 }
function inside(r: P[], x: number, z: number): boolean {
  let o = false
  for (let i = 0, j = r.length - 1; i < r.length; j = i++) {
    if ((r[i].z > z) !== (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o
  }
  return o
}
function segDist(x: number, z: number, a: P, b: P): number {
  const dx = b.x - a.x, dz = b.z - a.z
  const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1)))
  return Math.hypot(a.x + dx * t - x, a.z + dz * t - z)
}
const ringDist = (r: P[], x: number, z: number): number => { let d = Infinity; for (let i = 0; i < r.length; i++) d = Math.min(d, segDist(x, z, r[i], r[(i + 1) % r.length])); return d }
const closed = (r: P[]): [number, number][] => [...r.map((q) => [q.x, q.z] as [number, number]), [r[0].x, r[0].z]]
const open = (r: [number, number][]): P[] => r.slice(0, -1).map(([x, z]) => ({ x, z }))
const polyArea = (m: [number, number][][][]): number => m.reduce((s, p) => s + Math.abs(signedArea(open(p[0]))) - p.slice(1).reduce((h, q) => h + Math.abs(signedArea(open(q))), 0), 0)

/**
 * Cuts the arcade strips out of the solid outlines under them, in place. Returns what it did, for the bake's log.
 */
export function cutArcadeStrips(buildings: PackedBuilding[], edges: PackedEdge[]): { cut: number; hosts: number; skipped: Record<string, number> } {
  const F = ARCADE_FIND, C = ARCADE_CUT
  const skipped: Record<string, number> = {}
  const skip = (why: string): void => { skipped[why] = (skipped[why] ?? 0) + 1 }
  const CELL = 50
  type Item = { b: PackedBuilding; r: P[]; x0: number; x1: number; z0: number; z1: number }
  const grid = new Map<string, Item[]>()
  const items: Item[] = buildings.map((b) => {
    const r = unpack(b.ring)
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const q of r) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    const it = { b, r, x0, x1, z0, z1 }
    for (let gx = Math.floor(x0 / CELL); gx <= Math.floor(x1 / CELL); gx++) for (let gz = Math.floor(z0 / CELL); gz <= Math.floor(z1 / CELL); gz++) {
      const k = `${gx},${gz}`
      ;(grid.get(k) ?? grid.set(k, []).get(k)!).push(it)
    }
    return it
  })
  const near = (x0: number, z0: number, x1: number, z1: number): Set<Item> => {
    const s = new Set<Item>()
    for (let gx = Math.floor(x0 / CELL); gx <= Math.floor(x1 / CELL); gx++) for (let gz = Math.floor(z0 / CELL); gz <= Math.floor(z1 / CELL); gz++) for (const q of grid.get(`${gx},${gz}`) ?? []) s.add(q)
    return s
  }
  const roads: { a: P; b: P }[] = []
  for (const e of edges) {
    if (e.foot) continue
    const p = unpack(e.points)
    for (let i = 1; i < p.length; i++) roads.push({ a: p[i - 1], b: p[i] })
  }
  const rgrid = new Map<string, { a: P; b: P }[]>()
  for (const s of roads) {
    for (let gx = Math.floor(Math.min(s.a.x, s.b.x) / CELL); gx <= Math.floor(Math.max(s.a.x, s.b.x) / CELL); gx++)
      for (let gz = Math.floor(Math.min(s.a.z, s.b.z) / CELL); gz <= Math.floor(Math.max(s.a.z, s.b.z) / CELL); gz++) {
        const k = `${gx},${gz}`
        ;(rgrid.get(k) ?? rgrid.set(k, []).get(k)!).push(s)
      }
  }
  const streetNear = (x: number, z: number): boolean => {
    for (let gx = Math.floor((x - C.streetReach) / CELL); gx <= Math.floor((x + C.streetReach) / CELL); gx++)
      for (let gz = Math.floor((z - C.streetReach) / CELL); gz <= Math.floor((z + C.streetReach) / CELL); gz++)
        for (const s of rgrid.get(`${gx},${gz}`) ?? []) if (segDist(x, z, s.a, s.b) < C.streetReach) return true
    return false
  }
  // every strip's host and the strips to take out of it
  const cuts = new Map<Item, Item[]>()
  for (const st of items) {
    const raise = st.b.minHeight ?? 0
    if (raise < F.minRaise || raise > F.maxRaise || !F.cutStyles.test(st.b.style ?? '') || st.r.length < 3) continue
    const areaS = Math.abs(signedArea(st.r))
    if (areaS < 4) continue
    // the host: a ground building, taller than the strip's underside, holding most of the strip
    let host: Item | null = null
    for (const h of near(st.x0, st.z0, st.x1, st.z1)) {
      if (h === st || (h.b.minHeight ?? 0) >= 1 || (h.b.height ?? 0) < raise + C.hostOver) continue
      if (h.x1 < st.x0 || h.x0 > st.x1 || h.z1 < st.z0 || h.z0 > st.z1) continue
      const inter = polyArea(pc.intersection([closed(h.r)], [closed(st.r)]))
      if (inter >= C.inside * areaS && (!host || h.b.id < host.b.id)) host = h
    }
    if (!host) continue
    const holes = (host.b.holes ?? []).map(unpack)
    // its street walls: on the host's outer wall, a street outside, nothing built there, not a court
    let front = 0
    for (const [a, c] of straightWalls(st.r)) {
      const len = Math.hypot(c.x - a.x, c.z - a.z)
      if (len < 2) continue
      const ux = (c.x - a.x) / len, uz = (c.z - a.z) / len
      let nx = uz, nz = -ux
      const mx = (a.x + c.x) / 2, mz = (a.z + c.z) / 2
      if (inside(st.r, mx + nx * 0.3, mz + nz * 0.3)) { nx = -nx; nz = -nz }
      let ok = 0
      for (const s of [0.25, 0.5, 0.75]) {
        const px = a.x + (c.x - a.x) * s, pz = a.z + (c.z - a.z) * s
        const ox = px + nx * C.probe, oz = pz + nz * C.probe
        if (ringDist(host.r, px, pz) > C.onWall) continue
        if (holes.some((h) => inside(h, ox, oz))) continue
        let built = false
        for (const o of near(ox, oz, ox, oz)) if (o !== st && (o.b.minHeight ?? 0) < 1 && inside(o.r, ox, oz)) { built = true; break }
        if (built || !streetNear(ox, oz)) continue
        ok++
      }
      if (ok >= 2) front += len
    }
    if (front < C.minFront) { skip('no street wall'); continue }
    if (areaS / front > C.maxDepth) { skip('too deep'); continue }
    ;(cuts.get(host) ?? cuts.set(host, []).get(host)!).push(st)
  }
  let cut = 0, hosts = 0
  for (const [host, strips] of cuts) {
    const holes = (host.b.holes ?? []).map(unpack)
    const res = pc.difference([closed(host.r), ...holes.map(closed)], ...strips.map((s) => [closed(s.r)] as [number, number][][]))
    const pieces = res.filter((p) => polyArea([p]) >= C.sliver).sort((p, q) => polyArea([q]) - polyArea([p]))
    if (pieces.length !== 1) { skip(pieces.length === 0 ? 'nothing left' : 'host split'); continue }
    const [outer, ...inner] = pieces[0].map(open)
    // the package's winding: the outline anticlockwise as it was, the courts clockwise (the opposite sign)
    const sign = Math.sign(signedArea(host.r)) || 1
    const fit = (r: P[], s: number): P[] => (Math.sign(signedArea(r)) === s ? r : r.slice().reverse())
    host.b.ring = pack(fit(outer, sign))
    if (inner.length) host.b.holes = inner.map((h) => pack(fit(h, -sign)))
    else delete host.b.holes
    cut += strips.length
    hosts++
  }
  return { cut, hosts, skipped }
}
