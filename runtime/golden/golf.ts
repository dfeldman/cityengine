/**
 * GOLDEN: runtime/geo/golf.hpp <- src/render/sf/golf.ts (inGolfCourse) and the golf part of src/game.ts conformTile (:395-:430, replicated here: it is a closure inside loadGame).
 *
 *   npx vite-node runtime/golden/golf.ts -- [out=runtime/golden/out/golf.jsonl]
 *
 * Lines: { kind: 'grid', n, bits } (inGolfCourse over a lattice of points as a 0/1 string) and { kind: 'tile', areas, plantings, plantingY, outP, outY } (synthetic tiles over the course).
 */
import { writeFileSync, mkdirSync } from 'node:fs'
import { dirname } from 'node:path'
import { Projection } from '../../src/city/geo.ts'
import { inGolfCourse } from '../../src/render/sf/golf.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/golf.jsonl')
const proj = new Projection({ lat: 37.793, lon: -122.412 })
const golfAt = inGolfCourse(proj)
let seed = 12345
const rnd = (): number => { seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0; return seed / 4294967296 }
// the course's own box in local coordinates (lat 37.788..37.795, lon -122.4733..-122.4596)
const a = proj.toLocal({ lat: 37.7882, lon: -122.4735 }), b = proj.toLocal({ lat: 37.7951, lon: -122.4595 })
const X0 = Math.min(a.x, b.x) - 40, X1 = Math.max(a.x, b.x) + 40, Z0 = Math.min(a.z, b.z) - 40, Z1 = Math.max(a.z, b.z) + 40
const lines: string[] = []
let bits = ''
const N = 120
for (let i = 0; i < N; i++) for (let j = 0; j < N; j++) bits += golfAt(X0 + ((X1 - X0) * i) / (N - 1), Z0 + ((Z1 - Z0) * j) / (N - 1)) ? '1' : '0'
lines.push(JSON.stringify({ kind: 'grid', n: N, x0: X0, x1: X1, z0: Z0, z1: Z1, bits }))
let dropped = 0, kept = 0
for (let t = 0; t < 60; t++) {
  const areas: { kind: string; ring: number[] }[] = []
  for (let k = 0; k < 6; k++) {
    const cx = X0 + rnd() * (X1 - X0), cz = Z0 + rnd() * (Z1 - Z0), w = 8 + rnd() * 60, h = 8 + rnd() * 60
    areas.push({ kind: ['grass', 'sand', 'paved', 'wood'][Math.floor(rnd() * 4)], ring: [cx - w, cz - h, cx + w, cz - h, cx + w, cz + h, cx - w, cz + h] })
  }
  const p: number[] = [], py: number[] = []
  const hasY = t % 2 === 0
  for (let k = 0; k < 80; k++) {
    // a third of the trees inside one of the areas
    const ar = areas[Math.floor(rnd() * areas.length)].ring
    const x = rnd() < 0.5 ? ar[0] + rnd() * (ar[2] - ar[0]) : X0 + rnd() * (X1 - X0), z = rnd() < 0.5 ? ar[1] + rnd() * (ar[5] - ar[1]) : Z0 + rnd() * (Z1 - Z0)
    p.push(x, z, 4 + rnd() * 8, rnd() * 6, Math.floor(rnd() * 4))
    py.push(rnd() * 30)
  }
  // game.ts:410 (verbatim, as a function of the tile)
  const open = areas.filter((a) => (a.kind === 'grass' || a.kind === 'sand') && a.ring.length >= 6 && golfAt(a.ring[0], a.ring[1]))
  const onOpen = (x: number, z: number): boolean => open.some((a) => {
    const r = a.ring
    let hit = false
    for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) {
      if ((r[i + 1] > z) !== (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) hit = !hit
    }
    return hit
  })
  const keep: number[] = [], keepY: number[] = []
  for (let i = 0; i + 4 < p.length; i += 5) {
    if (open.length && golfAt(p[i], p[i + 1]) && onOpen(p[i], p[i + 1])) continue
    keep.push(p[i], p[i + 1], p[i + 2], p[i + 3], p[i + 4])
    if (hasY) keepY.push(py[i / 5])
  }
  dropped += (p.length - keep.length) / 5; kept += keep.length / 5
  lines.push(JSON.stringify({ kind: 'tile', areas, plantings: p, plantingY: hasY ? py : null, outP: keep, outY: hasY ? keepY : null }))
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`golf: grid ${N}x${N} (${[...bits].filter((c) => c === '1').length} inside), 60 tiles, ${dropped} dropped / ${kept} kept -> ${OUT}`)
