/**
 * GOLDEN: npm polygon-clipping (union / intersection / difference / xor) for runtime/geo/polygon_clipping.hpp.
 *
 *   npx vite-node runtime/golden/polygon-clipping.ts -- [out=runtime/golden/out/polygon_clipping.txt] [n=160 random cases]
 *
 * Cases: every call the real builders make (sf/civic/van-ness.ts keys, versaillesOrangerie, fountains/terraced.ts via
 * canyoneaustrate if it runs) on a few fits, recorded by wrapping the library's methods, plus seeded random convex,
 * concave, grid-snapped (touching edges, shared vertices), holed and multi-polygon inputs.
 *
 * One case per line, whitespace tokens:  <op> <nGeoms> <geom>... = <result | ERR>
 *   geom = <nPolys> ( <nRings> ( <nPts> x y ... )... )...   numbers in JS shortest round-trip form.
 * Every geom is written as a MultiPolygon (a bare Polygon argument is wrapped, as the library itself does).
 */
import { writeFileSync, mkdirSync } from 'node:fs'
import { dirname } from 'node:path'
import polygonClipping from 'polygon-clipping'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { VAN_NESS_CIVIC } from '../../src/render/landmarks/sf/civic/van-ness.ts'
import { versaillesOrangerie } from '../../src/render/landmarks/paris/versailles/communs.ts'
import { ORANGERIE_FITS, VAN_NESS_FITS } from './lmpc.ts'

const outPath = process.argv.slice(2).find((a) => a.startsWith('out='))?.slice(4) ?? 'runtime/golden/out/polygon_clipping.txt'
type G = any
const isPoly = (g: G): boolean => { try { return typeof g[0][0][0] === 'number' } catch { return false } }
const asMulti = (g: G): number[][][][] => (isPoly(g) ? [g] : g)
const enc = (g: G): string => {
  const m = asMulti(g)
  const t: (string | number)[] = [m.length]
  for (const p of m) { t.push(p.length); for (const r of p) { t.push(r.length); for (const q of r) t.push(String(q[0]), String(q[1])) } }
  return t.join(' ')
}
const lines: string[] = []
const OPS = ['union', 'intersection', 'difference', 'xor'] as const
type Op = (typeof OPS)[number]
const orig: Record<Op, (...a: G[]) => G> = {} as any
for (const op of OPS) orig[op] = (polygonClipping as any)[op]
const record = (op: Op, args: G[]): G => {
  const head = `${op} ${args.length} ${args.map(enc).join(' ')} =`
  try {
    const res = orig[op](...args)
    lines.push(`${head} ${enc(res)}`)
    return res
  } catch (e) {
    lines.push(`${head} ERR`)
    throw e
  }
}
// builders' calls
for (const op of OPS) (polygonClipping as any)[op] = (...a: G[]) => record(op, a)
let nb = 0
const run = (fn: (m: MeshBuilder, f: any) => void, fit: any): void => { const n0 = lines.length; try { fn(new MeshBuilder(), fit) } catch { /* recorded as ERR */ } nb += lines.length - n0 }
for (const fn of Object.values(VAN_NESS_CIVIC)) for (const fit of VAN_NESS_FITS) run(fn, fit)
for (const fit of ORANGERIE_FITS) run(versaillesOrangerie, fit)
for (const op of OPS) (polygonClipping as any)[op] = orig[op]
const nBuilder = lines.length

// ---- seeded random cases (mulberry32) ----
let seed = 0x5eed1234
const rnd = (): number => { seed = (seed + 0x6d2b79f5) | 0; let t = Math.imul(seed ^ (seed >>> 15), 1 | seed); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296 }
const R = (a: number, b: number): number => a + (b - a) * rnd()
const I = (a: number, b: number): number => Math.floor(R(a, b + 1))
const close = (r: number[][]): number[][] => [...r, [r[0][0], r[0][1]]]
const convex = (cx: number, cy: number, rx: number, ry: number, n: number): number[][] => {
  const as = Array.from({ length: n }, () => R(0, Math.PI * 2)).sort((a, b) => a - b)
  return close(as.map((a) => [cx + rx * Math.cos(a), cy + ry * Math.sin(a)]))
}
const star = (cx: number, cy: number, r: number, n: number): number[][] =>
  close(Array.from({ length: n }, (_, i) => { const a = (i / n) * Math.PI * 2, q = r * R(0.35, 1); return [cx + q * Math.cos(a), cy + q * Math.sin(a)] }))
const rect = (x0: number, y0: number, x1: number, y1: number, cw = true): number[][] =>
  cw ? [[x0, y0], [x0, y1], [x1, y1], [x1, y0], [x0, y0]] : [[x0, y0], [x1, y0], [x1, y1], [x0, y1], [x0, y0]]
const gridRect = (): number[][] => { const x0 = I(0, 6), y0 = I(0, 6); return rect(x0, y0, x0 + I(1, 4), y0 + I(1, 4), rnd() < 0.5) }
const gridPoly = (): number[][][] => {
  if (rnd() < 0.3) { const x0 = I(0, 3), y0 = I(0, 3), w = I(4, 7), h = I(4, 7); return [rect(x0, y0, x0 + w, y0 + h, false), rect(x0 + 1, y0 + 1, x0 + w - 1, y0 + h - 1, true)] }
  return [gridRect()]
}
const randomGeom = (kind: number): G => {
  switch (kind) {
    case 0: return [convex(R(-5, 5), R(-5, 5), R(2, 8), R(2, 8), I(3, 9))]
    case 1: return [star(R(-5, 5), R(-5, 5), R(3, 9), I(5, 14))]
    case 2: return gridPoly()
    case 3: return [gridPoly(), gridPoly()]
    case 4: { const cx = R(-3, 3), cy = R(-3, 3); return [convex(cx, cy, 9, 7, 7), star(cx + R(-1, 1), cy + R(-1, 1), 3, 8).reverse()] }
    default: { const s = R(1, 1000); return [convex(R(-1, 1) * s, R(-1, 1) * s, s, s * R(0.3, 1), I(4, 12))] }
  }
}
const NRAND = Number(process.argv.slice(2).find((a) => a.startsWith("n="))?.slice(2) ?? 160)
for (let i = 0; i < NRAND; i++) {
  const op = OPS[i % 4]
  const kind = Math.floor(i / 4) % 6
  const n = rnd() < 0.25 ? 3 : 2
  const args = Array.from({ length: n }, (_, j) => randomGeom(j === 0 ? kind : (kind + I(0, 5)) % 6))
  try { record(op, args) } catch { /* ERR line written */ }
}
// fixed edge cases: identical, touching at an edge, touching at a vertex, nested, collinear overlaps, empty operand
const fixed: [Op, G[]][] = [
  ['union', [[rect(0, 0, 2, 2)], [rect(0, 0, 2, 2)]]],
  ['union', [[rect(0, 0, 2, 2)], [rect(2, 0, 4, 2)]]],
  ['union', [[rect(0, 0, 2, 2)], [rect(2, 2, 4, 4)]]],
  ['intersection', [[rect(0, 0, 2, 2)], [rect(2, 0, 4, 2)]]],
  ['difference', [[rect(0, 0, 10, 10)], [rect(3, 3, 6, 6)]]],
  ['difference', [[rect(0, 0, 10, 10)], [rect(-1, 3, 11, 6)]]],
  ['xor', [[rect(0, 0, 4, 4)], [rect(2, 2, 6, 6)], [rect(1, 1, 5, 5)]]],
  ['union', [[rect(0, 0, 4, 1)], [rect(1, 0, 3, 1)], [rect(2, 0, 6, 1)]]],
  ['difference', [[rect(0, 0, 4, 4)], []]],
  ['intersection', [[rect(0, 0, 4, 4)], [rect(5, 5, 6, 6)]]],
  ['difference', [[[[0, 0], [10, 0], [10, 10], [6, 10], [6, 4], [4, 4], [4, 10], [0, 10], [0, 0]]], [rect(-1, 6, 11, 8)]]],
  ['union', [[[[0, 0], [1e-17, 5], [0, 10], [5, 10.000000000000002], [5, 0], [0, 0]]], [rect(5, 0, 8, 10)]]],
]
for (const [op, args] of fixed) { try { record(op, args) } catch { /* ERR line */ } }

mkdirSync(dirname(outPath), { recursive: true })
writeFileSync(outPath, lines.join('\n') + '\n')
console.log(`polygon-clipping golden: ${lines.length} cases (${nBuilder} from builders, ${lines.filter((l) => l.endsWith('ERR')).length} ERR) -> ${outPath}`)
