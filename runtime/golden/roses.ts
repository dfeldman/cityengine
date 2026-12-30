/**
 * GOLDEN: runtime/geo/roses.hpp <- src/render/roses.ts and runtime/geo/flower_gardens.hpp <- src/render/flower-gardens.ts, run on the real source
 * with a deterministic spread of inputs (random convex/concave beds, the five FLOWER_GARDENS rings projected at their own centres).
 *
 *   npx vite-node runtime/golden/roses.ts -- [out=runtime/golden/out/roses.jsonl]
 *
 * One JSON object per line: { k, name, in, mesh } with mesh {P,N,U,C,I}; k 'shape' has { in:{ring}, shape } instead.
 */
import { writeFileSync } from 'node:fs'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { ROSE, roseBush, standardRose, climber, swag, pergola, roseBedShape, roseBed, roseBorder, varietyOf, roseNoise } from '../../src/render/roses.ts'
import { topiaryStandard } from '../../src/render/topiary.ts'
import { FLOWER_GARDENS, flowerBed, flowerBorder, layoutGarden, type Flower } from '../../src/render/flower-gardens.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/roses.jsonl')
let seed = 987654
const rnd = (): number => { seed = (Math.imul(seed, 1103515245) + 12345) >>> 0; return seed / 4294967296 }
const R = (a: number, b: number): number => a + (b - a) * rnd()
const lines: string[] = []
const emit = (o: unknown): void => { lines.push(JSON.stringify(o)) }
const mesh = (m: MeshBuilder) => ({ P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices })
const yf = (x: number, z: number): number => 0.01 * x - 0.02 * z + 1
type Pt = { x: number; z: number }

// a rounded blob / strip / L: ring around (cx, cz), `n` vertices
function blob(cx: number, cz: number, rx: number, rz: number, n: number, jit: number, rot: number): Pt[] {
  const c = Math.cos(rot), s = Math.sin(rot)
  return Array.from({ length: n }, (_, i) => {
    const a = (i / n) * Math.PI * 2, k = 1 + (rnd() - 0.5) * jit
    const x = Math.cos(a) * rx * k, z = Math.sin(a) * rz * k
    return { x: cx + x * c - z * s, z: cz + x * s + z * c }
  })
}
const boxOf = (r: Pt[]): number[] => [Math.min(...r.map((p) => p.x)), Math.min(...r.map((p) => p.z)), Math.max(...r.map((p) => p.x)), Math.max(...r.map((p) => p.z))]

// ---- single plants
for (let i = 0; i < 6; i++) {
  const m = new MeshBuilder(), x = R(-30, 30), z = R(-30, 30), s = Math.floor(R(0, 500)), b = varietyOf(s), y = R(0, 2), h = R(0.5, 0.9)
  roseBush(m, x, y, z, h, b, s)
  emit({ k: 'bush', name: `bush${i}`, in: [x, z, s, y, h], mesh: mesh(m) })
}
for (const [w, i] of [[false, 0], [true, 1], [false, 2], [true, 3]] as [boolean, number][]) {
  const m = new MeshBuilder(), x = R(-30, 30), z = R(-30, 30), s = Math.floor(R(0, 500)), b = varietyOf(s)
  if (i === 2) standardRose(m, x, 0.3, z, b, s, w, 1.9); else standardRose(m, x, 0.3, z, b, s, w)
  emit({ k: 'standard', name: `std${i}`, in: [x, z, s, w, i === 2 ? 1.9 : null], mesh: mesh(m) })
}
for (let i = 0; i < 4; i++) {
  const m = new MeshBuilder(), x = R(-30, 30), z = R(-30, 30), s = Math.floor(R(0, 500)), b = varietyOf(s)
  if (i === 3) climber(m, x, 0.2, z, b, s, 1.8, false); else climber(m, x, 0.2, z, b, s)
  emit({ k: 'climber', name: `climber${i}`, in: [x, z, s, i === 3 ? 1.8 : null, i !== 3], mesh: mesh(m) })
}
for (let i = 0; i < 4; i++) {
  const m = new MeshBuilder(), a: [number, number, number] = [R(-9, 9), R(2, 3), R(-9, 9)], c: [number, number, number] = [R(-9, 9), R(2, 3), R(-9, 9)]
  if (i === 3) swag(m, a, c, varietyOf(i), 0.8); else swag(m, a, c, varietyOf(i))
  emit({ k: 'swag', name: `swag${i}`, in: [a, c, i, i === 3 ? 0.8 : null], mesh: mesh(m) })
}
for (let i = 0; i < 5; i++) {
  const m = new MeshBuilder(), a = { x: R(-10, 10), z: R(-10, 10) }, b = i === 4 ? { x: a.x + 0.3, z: a.z } : { x: a.x + R(-25, 25), z: a.z + R(-25, 25) }
  const s = Math.floor(R(0, 99))
  if (i === 3) pergola(m, a, b, (x, z) => yf(x, z), s, 3.1, 2.8); else pergola(m, a, b, (x, z) => yf(x, z), s)
  emit({ k: 'pergola', name: `pergola${i}`, in: [a, b, s, i === 3 ? [3.1, 2.8] : null], mesh: mesh(m) })
}

for (let i = 0; i < 3; i++) {
  const m = new MeshBuilder(), x = R(-9, 9), z = R(-9, 9), stem = R(0.6, 1.6), r = R(0.3, 0.9), seed = i * 3
  topiaryStandard(m, x, 0.2, z, stem, r, [0.05, 0.11, 0.055], [0.17, 0.13, 0.1], i === 0 ? {} : { seed })
  emit({ k: 'tstd', name: `tstd${i}`, in: [x, z, stem, r, i === 0 ? null : seed], mesh: mesh(m) })
}

// ---- beds: shapes and the planted beds, every flower
const rings: { name: string; ring: Pt[]; own?: Flower }[] = []
for (let i = 0; i < 14; i++) {
  const n = 4 + Math.floor(R(0, 9)), rx = R(1.2, i % 3 === 0 ? 9 : 6), rz = R(0.8, i % 4 === 0 ? 7 : 3)
  rings.push({ name: `blob${i}`, ring: blob(R(-60, 60), R(-60, 60), rx, rz, n, i % 2 ? 0.4 : 0, R(0, 6.2)) })
}
rings.push({ name: 'tiny', ring: blob(5, 5, 0.3, 0.3, 4, 0, 0) })
// the real FLOWER_GARDENS rings, projected near their own centre
for (const g of FLOWER_GARDENS) {
  const la = g.ring.reduce((s, p) => s + p[0], 0) / g.ring.length, lo = g.ring.reduce((s, p) => s + p[1], 0) / g.ring.length
  const k = 111320 * Math.cos((la * Math.PI) / 180)
  rings.push({ name: g.name, own: g.flower, ring: g.ring.map(([a, b]) => ({ x: (b - lo) * k, z: (a - la) * 111320 })) })
}
const FL: Flower[] = ['rose', 'dahlia', 'tulip', 'iris']
rings.forEach(({ name, ring, own }, ri) => {
  const shape = roseBedShape(ring)
  emit({ k: 'shape', name, in: { ring }, shape: { role: shape.role, width: shape.width, spine: shape.spine, area: shape.area } })
  const [bx0, bz0, bx1, bz1] = boxOf(ring)
  const mx = (bx0 + bx1) / 2, mz = (bz0 + bz1) / 2
  // (the whole bed, then a tile-style quarter of it, with and without a height function)
  const rects = own ? [[0, 0, 0, 0], [mx - 7, mz - 7, mx + 7, mz + 7], [0, 0, 0, 0]] : [[bx0, bz0, bx1 + 0.01, bz1 + 0.01], [bx0, bz0, mx, mz], [mx, mz, bx1 + 0.01, bz1 + 0.01]]
  rects.forEach((rc, qi) => {
    if (qi === 2 || (own && qi !== 1)) return  // (real gardens: one quarter only)
    const withY = (ri + qi) % 2 === 1
    for (const f of FL) {
      if (own && f !== own) continue
      const bed = new MeshBuilder(), border = new MeshBuilder(), s = ri * 5 + qi
      const [a, b, c, d] = rc
      if (withY) { flowerBed(bed, f, ring, shape, s, a, b, c, d, yf); flowerBorder(border, f, ring, s + 100, a, b, c, d, yf) }
      else { flowerBed(bed, f, ring, shape, s, a, b, c, d); flowerBorder(border, f, ring, s + 100, a, b, c, d) }
      emit({ k: 'bed', name: `${name} ${f} q${qi}`, in: { ring, flower: f, seed: s, rect: rc, y: withY }, mesh: mesh(bed), border: mesh(border) })
    }
    if (own && own !== 'rose') return
    const rb = new MeshBuilder(), rd = new MeshBuilder()
    if (withY) { roseBed(rb, ring, shape, ri + qi, rc[0], rc[1], rc[2], rc[3], yf); roseBorder(rd, ring, ri + qi, rc[0], rc[1], rc[2], rc[3], yf) }
    else { roseBed(rb, ring, shape, ri + qi, rc[0], rc[1], rc[2], rc[3]); roseBorder(rd, ring, ri + qi, rc[0], rc[1], rc[2], rc[3]) }
    emit({ k: 'rosebed', name: `${name} q${qi}`, in: { ring, seed: ri + qi, rect: rc, y: withY }, mesh: mesh(rb), border: mesh(rd) })
  })
})

// ---- layoutGarden on a few outlines
const lay = [
  { f: 'rose', o: {} }, { f: 'dahlia', o: { across: true, seed: 3 } }, { f: 'tulip', o: { turn: 20, ground: 'gravel', bed: 2.2, walk: 1, margin: 1, cross: 9, crossW: 1.5, seed: 7 } },
  { f: 'iris', o: { seed: 4 } },
]
lay.forEach((l, i) => {
  const ring = blob(0, 0, R(9, 14), R(5, 8), 9, 0.15, R(0, 3))
  const m = new MeshBuilder()
  layoutGarden(m, ring, { flower: l.f as Flower, ...(l.o as object) })
  emit({ k: 'layout', name: `layout${i}`, in: { ring, flower: l.f, o: l.o }, mesh: mesh(m) })
})
void ROSE; void roseNoise
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} cases -> ${OUT}`)
