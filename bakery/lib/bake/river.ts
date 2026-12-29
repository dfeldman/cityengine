/**
 * The middle line of a river, for the boats that move on it: local metres, west to east. After tools/river.ts.
 *
 * Made from what the city knows: the middle of every bridge over the water, in order along the river and joined, continued at both ends
 * while there is water, then each sample moved to the middle of the channel there, and smoothed. Where the river splits round an
 * island, the bridges of the side arm must be left out (`skip`).
 */
import { unpackPoints, type CityPackage } from '../../../src/city/package.ts'
import { axisOf } from '../../../src/city/bridge-axis.ts'

/** between two samples; the shortest bridge that counts; how far banks are looked for; a narrower channel ends the line, all m */
const STEP = 15, SHORT = 50, REACH = 250, NARROW = 40

export function riverLine(pkg: Pick<CityPackage, 'areas' | 'bridges'>, skip?: RegExp): { points: number[]; bridges: string[] } {
  const water = pkg.areas.filter((a) => a.kind === 'water').map((a) => ({ ring: unpackPoints(a.ring), holes: (a.holes ?? []).map(unpackPoints) }))
  const inside = (r: { x: number; z: number }[], x: number, z: number): boolean => {
    let o = false
    for (let i = 0, j = r.length - 1; i < r.length; j = i++) if ((r[i].z > z) !== (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o
    return o
  }
  const wet = (x: number, z: number): boolean => water.some((w) => inside(w.ring, x, z) && !w.holes.some((h) => inside(h, x, z)))
  // the bridges' midpoints over water (the river's are the long ones with water under their middle)
  const mids: { x: number; z: number; name: string }[] = []
  for (const b of pkg.bridges ?? []) {
    const ax = axisOf(unpackPoints(b.ring))
    if (!ax || ax.L < SHORT) continue
    const m = { x: ax.o.x + ax.ux * ax.L / 2, z: ax.o.z + ax.uz * ax.L / 2 }
    if (!wet(m.x, m.z)) continue
    // (a bridge over a side arm or a basin: the boats follow the main channel)
    if (skip?.test(b.name ?? '')) continue
    // a bridge in two halves across an island's tip: the northern half (so far every main arm is the northern one)
    const twin = mids.findIndex((q) => q.name && q.name === b.name)
    if (twin >= 0) { if (m.z > mids[twin].z) mids[twin] = { ...m, name: b.name ?? '' }; continue }
    mids.push({ ...m, name: b.name ?? '' })
  }
  // in order along the river: by the longest-axis projection, roughly west → east; then fix by nearest neighbour
  mids.sort((a, b) => a.x - b.x)
  if (mids.length < 2) throw new Error(`${mids.length} bridges over the river: two are needed for a line`)
  const line: { x: number; z: number }[] = []
  for (let i = 1; i < mids.length; i++) {
    const a = mids[i - 1]
    const b = mids[i]
    const l = Math.hypot(b.x - a.x, b.z - a.z)
    for (let s = 0; s < l; s += STEP) line.push({ x: a.x + ((b.x - a.x) * s) / l, z: a.z + ((b.z - a.z) * s) / l })
  }
  line.push(mids[mids.length - 1])
  // beyond the last bridge at each end, on down the channel while there is water (the boats turn at the ends)
  const across = (p: { x: number; z: number }, dx: number, dz: number): { x: number; z: number } | null => {
    const nx = -dz
    const nz = dx
    if (!wet(p.x, p.z)) return null
    let lo = 0, hi = 0
    while (lo > -REACH && wet(p.x + nx * (lo - 2), p.z + nz * (lo - 2))) lo -= 2
    while (hi < REACH && wet(p.x + nx * (hi + 2), p.z + nz * (hi + 2))) hi += 2
    return hi - lo < NARROW ? null : { x: p.x + nx * (lo + hi) / 2, z: p.z + nz * (lo + hi) / 2 }
  }
  for (const end of [0, 1]) {
    const pts = end ? line : [...line].reverse()
    for (let k = 0; k < 200; k++) {
      const a = pts[pts.length - 4]
      const b = pts[pts.length - 1]
      const l = Math.hypot(b.x - a.x, b.z - a.z) || 1
      const q = across({ x: b.x + ((b.x - a.x) / l) * STEP, z: b.z + ((b.z - a.z) / l) * STEP }, (b.x - a.x) / l, (b.z - a.z) / l)
      if (!q) break
      pts.push(q)
    }
    if (!end) { line.length = 0; line.push(...pts.reverse()) }
  }
  // each sample to the middle of the channel across the local direction
  const mid = line.map((p, i) => {
    const a = line[Math.max(0, i - 2)]
    const b = line[Math.min(line.length - 1, i + 2)]
    const l = Math.hypot(b.x - a.x, b.z - a.z) || 1
    const nx = -(b.z - a.z) / l
    const nz = (b.x - a.x) / l
    if (!wet(p.x, p.z)) {
      // off the water between two bridges: find the nearest water across
      for (let o = 5; o < 200; o += 5) for (const sgn of [1, -1]) if (wet(p.x + nx * o * sgn, p.z + nz * o * sgn)) return { x: p.x + nx * o * sgn, z: p.z + nz * o * sgn }
      return p
    }
    let lo = 0, hi = 0
    while (lo > -REACH && wet(p.x + nx * (lo - 2), p.z + nz * (lo - 2))) lo -= 2
    while (hi < REACH && wet(p.x + nx * (hi + 2), p.z + nz * (hi + 2))) hi += 2
    const c = (lo + hi) / 2
    return { x: p.x + nx * c, z: p.z + nz * c, w: hi - lo }
  })
  const smooth = mid.map((p, i) => {
    let x = 0, z = 0, n = 0
    for (let k = -3; k <= 3; k++) { const q = mid[Math.max(0, Math.min(mid.length - 1, i + k))]; x += q.x; z += q.z; n++ }
    return { x: Math.round((x / n) * 10) / 10, z: Math.round((z / n) * 10) / 10 }
  })
  return { points: smooth.flatMap((p) => [p.x, p.z]), bridges: mids.map((m) => m.name) }
}
