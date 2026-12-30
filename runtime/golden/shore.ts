/**
 * GOLDEN: runtime/geo/shore.hpp <- src/render/shore.ts (buildShore, shoreDistance, beachTint, riprapTint, revetmentBand), driven by the real TS functions,
 * plus the revetment filing of city.ts:3354 (`revetments(k)`: a wall within REVETMENT_OF_SHORE of the coast, cut by tile) on the package's own sea and walls.
 *
 *   npx vite-node runtime/golden/shore.ts -- [city=san-francisco] [out=runtime/golden/out/shore-<city>.jsonl]
 *
 * Input = index.json: the sea rings (legacy.water, sea only, outer + holes), legacy.walls, box. Lines: { head: {has, nx, nz, x0, z0, nseg, sums} } (the index, or has:false);
 * { q: [x, z, d, [r,g,b], [r,g,b], t] } samples (shoreDistance, beachTint of the sand page, riprapTint t=0.3); { band: {n, nv, ni, P, C, I sums} } revetmentBand of the first walls;
 * { rev: {tile, runs:[[npts, sumx, sumz]]} } the revetment filing per tile (with the first tile's band).
 */
import { readFileSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { beachTint, buildShore, revetmentBand, riprapTint, shoreDistance } from '../../src/render/shore.ts'
import { unpackPoints } from '../../src/city/package.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'san-francisco'), OUT = arg('out', `runtime/golden/out/shore-${CITY}.jsonl`)
const index = JSON.parse(readFileSync(`public/cities/${CITY}/v3/index.json`, 'utf8'))
const TILE = index.tile
const SAND_ON_PAGE: [number, number, number] = [0.64, 0.65, 0.72]
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }

const rings: { x: number; z: number }[][] = []
for (const a of (index.legacy.water ?? []).filter((w: any) => w.sea)) {
  rings.push(unpackPoints(a.ring))
  for (const h of a.holes ?? []) rings.push(unpackPoints(h))
}
const shore = rings.length > 0 ? buildShore(rings, index.box) : null
const lines: any[] = []
if (!shore) lines.push({ head: { has: false } })
else {
  let nseg = 0, s = 0
  shore.cells.forEach((c, i) => { nseg += c.length / 4; s += wsum(c) * ((i % 13) + 1) })
  lines.push({ head: { has: true, nx: shore.nx, nz: shore.nz, x0: shore.x0, z0: shore.z0, nseg, sums: s } })
  // samples: around every 7th ring vertex at three offsets, so the wet band, the dry flat, the dune strip and the capped sand are all met
  let n = 0
  const OFF = [[0.5, 0.3], [-4, 6], [9, -11], [30, 20], [75, -60], [118, 90], [137, 0], [200, 5]]
  for (const ring of rings) for (let i = 0; i < ring.length; i += 7) {
    const o = OFF[n++ % OFF.length], x = ring[i].x + o[0], z = ring[i].z + o[1]
    const d = shoreDistance(shore, x, z)
    lines.push({ q: [x, z, d, beachTint(SAND_ON_PAGE, d, x, z), riprapTint(x, z, (n % 10) / 10), (n % 10) / 10] })
  }
  // the box edge is not a shore: points along the box
  const b = index.box
  for (let t = 0; t <= 10; t++) {
    const x = b.x0 + 3, z = b.z0 + (b.z1 - b.z0) * (t / 10)
    const d = shoreDistance(shore, x, z)
    lines.push({ q: [x, z, d, beachTint(SAND_ON_PAGE, d, x, z), riprapTint(x, z, 0.8), 0.8] })
  }
}
// the revetment filing (city.ts:3354), copied: tile key `tx,tz`
const tileOf = (x: number, z: number): [number, number] => [Math.floor(x / TILE), Math.floor(z / TILE)]
const keyOf = (x: number, z: number): string => tileOf(x, z).join(',')
const filed = new Map<string, { x: number; z: number }[][]>()
for (const w of index.legacy.walls ?? []) {
  if (w.railing) continue
  const pts = unpackPoints(w.points)
  if (pts.length < 2) continue
  if (!w.sea) {
    if (!shore) continue
    const m = pts[Math.floor(pts.length / 2)]
    if (shoreDistance(shore, m.x, m.z) >= 250) continue
  }
  let run = [pts[0]], at = keyOf(pts[0].x, pts[0].z)
  const flush = (): void => { if (run.length > 1) { const l = filed.get(at) ?? []; l.push(run); filed.set(at, l) } }
  for (let i = 1; i < pts.length; i++) {
    const t = keyOf(pts[i].x, pts[i].z)
    run.push(pts[i])
    if (t !== at) { flush(); at = t; run = [pts[i]] }
  }
  flush()
}
for (const [tile, runs] of filed) {
  const P: number[] = [], C: number[] = [], I: number[] = []
  for (const r of runs) revetmentBand(r, 0.025, (x, y, z, c) => { const i = P.length / 3; P.push(x, y, z); C.push(c[0], c[1], c[2]); return i }, (a, b, c) => { I.push(a, b, c) })
  lines.push({ rev: { tile, runs: runs.map((r) => [r.length, r.reduce((s, p) => s + p.x, 0), r.reduce((s, p) => s + p.z, 0)]), nv: P.length / 3, ni: I.length, P: wsum(P), C: wsum(C), I: wsum(I) } })
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.map((l) => JSON.stringify(l)).join('\n') + '\n')
console.log(`shore golden: ${lines.length} lines, ${filed.size} revetment tiles -> ${OUT}`)
