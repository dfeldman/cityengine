/**
 * GOLDEN: three ported geometry headers, each run against its TS source with a deterministic spread of inputs.
 *   runtime/geo/cliffs.hpp        <- src/render/cliffs.ts    (cliffsLayer.build per tile; hash, patch)
 *   runtime/geo/fountain_pieces.hpp <- src/render/fountains.ts buildPieces (every piece kind)
 *   runtime/geo/water_features.hpp  <- src/render/water.ts     (the Geo class, addJet/addSheet/addPool/addSplash, landing, raise)
 *
 *   npx vite-node runtime/golden/extras.ts -- [out=runtime/golden/out/extras.jsonl] [rand=10]
 *
 * Non-exported functions are read OUT OF THE SOURCE TEXT and evaluated (esbuild strips the types), so the golden runs the real
 * code without touching src/. The one edit made in memory: cliffsLayer's tail (`new Mesh` + rockMaterial) is replaced by
 * `return [out]` so the MeshBuilder comes back instead of a Babylon mesh. Water.raise is a MIRROR (it needs a Scene).
 *
 * One JSON object per line:
 *   { k:'data', name, args, result }                       hash / patch / flight / along
 *   { k:'cliff', name, in, mesh }                          in: {zones, terrain, sea, rect, water, ways}; mesh {P,N,U,C,I}
 *   { k:'fountain', name, in, mesh }                       in: a manifest [{pieces}]; mesh {P,N,U,C,I}
 *   { k:'water', name, in, flow, pool, splash }            in: WaterFeature[]; each mesh {P,U,C,I} or null when empty
 */
import { readFileSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { transformSync } from 'esbuild'
import earcut from 'earcut'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { Terrain } from '../../src/city/terrain.ts'
import { surfaceTag } from '../../src/render/cartoon-material.ts'
import { inRing } from '../../src/map/zones.ts'
import { unpackPoints } from '../../src/city/package.ts'
import { inside as parkInside } from '../../src/city/park-planting.ts'
import { buildPieces } from '../../src/render/fountains.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/extras.jsonl')
const RAND = +arg('rand', '10')

let seed = 12345
const rnd = (): number => { seed = (Math.imul(seed, 1103515245) + 12345) >>> 0; return seed / 4294967296 }
const R = (a: number, b: number): number => a + (b - a) * rnd()
const pick = <T,>(xs: T[]): T => xs[Math.floor(rnd() * xs.length)]
const flat = (pts: { x: number; z: number }[]): number[] => pts.flatMap((p) => [p.x, p.z])

const lines: string[] = []
const emit = (o: unknown): void => { lines.push(JSON.stringify(o)) }
const mesh = (m: MeshBuilder) => ({ P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices })

// ---- source-text extraction -------------------------------------------------------------------------------------------
/** the file's text from `startMarker` to `endMarker`, exports stripped, types stripped by esbuild, evaluated with `params` in scope */
function evalSlice(file: string, startMarker: string, endMarker: string, prefix: string, params: string[], args: unknown[], ret: string, patch?: (s: string) => string): any {
  let body = readFileSync(file, 'utf8')
  const a = body.indexOf(startMarker), b = endMarker ? body.indexOf(endMarker, a) : body.length
  if (a < 0 || b < 0) throw new Error(`marker not found in ${file}`)
  body = prefix + body.slice(a, b).replace(/^export /gm, '')
  if (patch) body = patch(body)
  const js = transformSync(body, { loader: 'ts', format: 'esm', target: 'es2022' }).code
  // eslint-disable-next-line @typescript-eslint/no-implied-eval
  return new Function(...params, `${js}\nreturn ${ret}`)(...args)
}

// cliffs.ts: the helpers and cliffsLayer. Its Babylon Mesh is swapped for the MeshBuilder (see header).
const cliffs = evalSlice('src/render/cliffs.ts', 'const STEP = 2', '', '', ['MeshBuilder', 'surfaceTag', 'inRing', 'unpackPoints', 'inside'],
  [MeshBuilder, surfaceTag, inRing, unpackPoints, parkInside],
  '{ cliffsLayer, block, hash, patch, waterMask, wayIndex }',
  (s) => s.replace(/if \(out\.triangles === 0\) return \[\][\s\S]*?return \[m\]/, 'return [out]'))

// water.ts: the Geo class and the geometry helpers (not Water.raise, which takes a Scene: mirrored below)
const water = evalSlice('src/render/water.ts', 'class Geo {', "/** A landmark's water", 'const G = 9.81\n', ['earcut'], [earcut],
  '{ Geo, along, flight, addJet, addSheet, addPool, addSplash, inside, landing }')

// ---- data: hash, patch, flight, along --------------------------------------------------------------------------------
for (let i = 0; i < 200; i++) {
  const a = R(-300, 300), b = R(-300, 300)
  emit({ k: 'data', name: 'hash', args: [a, b], result: cliffs.hash(a, b) })
  const x = R(-50, 50), z = R(-50, 50), s = pick([2, 3, 9, 14, 25])
  emit({ k: 'data', name: 'patch', args: [x, z, s], result: cliffs.patch(x, z, s) })
}
for (let i = 0; i < 20; i++) {
  const at = [R(-5, 5), R(0, 4), R(-5, 5)], v = [R(-3, 3), R(-1, 9), R(-3, 3)], floor = R(-2, 6)
  emit({ k: 'data', name: 'flight', args: [at, v, floor], result: water.flight({ at, v }, floor) })
  const t = R(0, 2)
  emit({ k: 'data', name: 'along', args: [at, v, t], result: water.along({ at, v }, t) })
}

// ---- cliffs: cliffsLayer.build per tile --------------------------------------------------------------------------------
const GX0 = -160, GZ0 = -160, GSTEP = 4, GN = 80
function terrainCase() {
  const A = R(0, 18), fx = R(0.01, 0.07), px = R(0, 6), pz = R(0, 6), B = R(-0.25, 0.25), fz = R(0.02, 0.09), C = R(0, 6)
  const heights = new Float32Array(GN * GN)
  for (let r = 0; r < GN; r++) for (let c = 0; c < GN; c++) {
    const x = GX0 + c * GSTEP, z = GZ0 + r * GSTEP
    heights[r * GN + c] = A * Math.sin(x * fx + px) * Math.cos(z * fz + pz) + B * x + C * Math.sin(z * 0.05)
  }
  return { x0: GX0, z0: GZ0, step: GSTEP, cols: GN, rows: GN, heights, src: 'golden' }
}
for (let i = 0; i < RAND; i++) {
  const packed = terrainCase()
  const terrain = new Terrain(packed as any, 200)
  const zones: { ring: number[]; bbox: number[]; props: { cliffs: boolean } }[] = []
  for (let k = 0, n = 1 + Math.floor(rnd() * 2); k < n; k++) {
    const cx = R(-60, 60), cz = R(-60, 60)
    const pts = Array.from({ length: 10 }, (_, j) => {
      const an = (j / 10) * Math.PI * 2, rad = R(30, 90) * (0.7 + 0.3 * rnd())
      return { x: cx + Math.cos(an) * rad, z: cz + Math.sin(an) * rad }
    })
    const xs = pts.map((p) => p.x), zs = pts.map((p) => p.z)
    zones.push({ ring: flat(pts), bbox: [Math.min(...xs), Math.min(...zs), Math.max(...xs), Math.max(...zs)], props: { cliffs: true } })
  }
  const water: { ring: number[]; holes: number[][] }[] = []
  for (let k = 0, n = Math.floor(rnd() * 3); k < n; k++) {
    const wx = R(-60, 60), wz = R(-60, 60), rr = R(15, 50), dir = pick([1, -1])
    const ring = Array.from({ length: 9 + Math.floor(rnd() * 4) }, (_, j) => {
      const an = (dir * j / 10) * Math.PI * 2, q = rr * (0.75 + 0.25 * rnd())
      return { x: wx + Math.cos(an) * q, z: wz + Math.sin(an) * q }
    })
    const holes = rnd() < 0.5 ? [flat(Array.from({ length: 6 }, (_, j) => ({ x: wx + Math.cos((j / 6) * Math.PI * 2) * 4, z: wz + Math.sin((j / 6) * Math.PI * 2) * 4 })))] : []
    water.push({ ring: flat(ring), holes })
  }
  const ways: { points: number[]; width: number; walk: number }[] = []
  for (let k = 0, n = Math.floor(rnd() * 4); k < n; k++) {
    let x = R(-70, 70), z = R(-70, 70)
    const pts = [{ x, z }]
    for (let s = 0, m = 2 + Math.floor(rnd() * 3); s < m; s++) { x += R(-25, 25); z += R(-25, 25); pts.push({ x, z }) }
    ways.push({ points: flat(pts), width: R(1, 6), walk: pick([0, 0, 1]) })
  }
  const sea = pick([null, null, R(-3, 8)])
  const x0 = Math.round(R(-80, 40)), z0 = Math.round(R(-80, 40))
  const rect = { x0, z0, x1: x0 + Math.round(R(40, 64)), z1: z0 + Math.round(R(40, 64)) }
  const inp = { zones, terrain: { ...packed, heights: Array.from(packed.heights) }, sea, rect: { x0: rect.x0, z0: rect.z0, x1: rect.x1, z1: rect.z1 }, water, ways }
  // the TS near-tile: water areas (plus a park that cliffs must ignore), ways as edges (width, walk)
  const areas = [...water.map((w) => ({ kind: 'water', ring: w.ring, holes: w.holes })), { kind: 'park', ring: [0, 0, 1, 0, 0, 1], holes: [] }]
  const near = { tile: { areas, edges: ways.map((w) => ({ points: w.points, width: w.width, walk: w.walk })) }, around: { areas: [], edges: [] } }
  const layer = cliffs.cliffsLayer(null, zones.map((z) => ({ ring: z.ring, bbox: z.bbox, props: z.props })), terrain, sea)
  const out = (layer.build(near, rect)[0] as MeshBuilder | undefined) ?? new MeshBuilder()
  // terrain probes: the raw height the cliffs read, at points across the rect (isolates the Terrain from the cliff logic)
  const probes = Array.from({ length: 12 }, () => { const x = R(rect.x0 - 10, rect.x1 + 10), z = R(rect.z0 - 10, rect.z1 + 10); return { x, z, h: terrain.rawHeightAt(x, z) } })
  emit({ k: 'cliff', name: `tile${i}`, in: inp, probes, probeH: probes.map((p) => p.h), mesh: mesh(out) })
}

// ---- fountains: buildPieces, every piece kind ----------------------------------------------------------------------------
const TO = (p: [number, number, number]): [number, number, number] => [p[0] * 0.9 + 3, p[1] + 2, p[2] * 1.1 - 1]
const v3 = (): [number, number, number] => [R(-20, 20), R(-1, 8), R(-20, 20)]
const piece = (kind: string): Record<string, unknown> => {
  switch (kind) {
    case 'jet': return { kind, at: v3(), height: R(1, 12), r: R(0.1, 1.2) }
    case 'arc': return { kind, from: v3(), to: v3(), rise: R(0, 4), r: R(0.05, 0.5) }
    case 'sheet': return { kind, at: v3(), radius: R(0.5, 6), drop: R(0.1, 3), ...(rnd() < 0.5 ? { sides: pick([3, 8, 10, 24]) } : {}) }
    case 'lip': return { kind, a: v3(), b: v3(), drop: R(0.05, 1.5), out: R(0.1, 1.2) }
    default: return { kind: 'foam', at: v3(), r: R(0.3, 4) }
  }
}
const KINDS = ['jet', 'arc', 'sheet', 'lip', 'foam']
const fountainCases: Record<string, unknown>[][] = []
for (let i = 0; i < RAND; i++) fountainCases.push([{ pieces: Array.from({ length: 1 + Math.floor(rnd() * 4) }, () => piece(pick(KINDS))) }])
fountainCases.push([{ pieces: KINDS.map((k) => piece(k)) }])
fountainCases.push([{ pieces: [piece('jet'), piece('sheet')] }, { pieces: [piece('arc'), piece('lip')] }])
for (const [i, manifest] of fountainCases.entries()) {
  const out = new MeshBuilder()
  buildPieces(out, (manifest as any).flatMap((f: any) => f.pieces), TO as any)
  emit({ k: 'fountain', name: `spec${i}`, in: manifest, mesh: mesh(out) })
}

// ---- water: Geo class geometry and Water.raise (MIRROR of water.ts Water.raise, minus the Babylon meshes) -----------------
const pool = (): Record<string, unknown> => {
  const cx = R(-10, 10), cz = R(-10, 10), rr = R(3, 9)
  const n = 6 + Math.floor(rnd() * 4)
  const ring = Array.from({ length: n }, (_, j) => {
    const an = (j / n) * Math.PI * 2
    return { x: cx + Math.cos(an) * rr * (0.6 + 0.4 * rnd()), z: cz + Math.sin(an) * rr * (0.6 + 0.4 * rnd()) }
  })
  return { kind: 'pool', ring, y: R(-2, 2), ...(rnd() < 0.5 ? { colour: [R(0, 0.5), R(0, 0.6), R(0.2, 0.8)] } : {}) }
}
function featureCase(): Record<string, unknown>[] {
  const out: Record<string, unknown>[] = []
  const n = 2 + Math.floor(rnd() * 4)
  for (let k = 0; k < n; k++) {
    const kind = pick(['jet', 'jet', 'sheet', 'pool', 'splash'])
    if (kind === 'jet') {
      const vertical = rnd() < 0.2
      const v = [vertical ? 0.01 : R(-3, 3), R(0, 9), vertical ? -0.01 : R(-3, 3)]
      out.push({ kind, at: [R(-5, 5), R(0, 4), R(-5, 5)], v, ...(rnd() < 0.5 ? { width: R(0.04, 0.3) } : {}), ...(rnd() < 0.5 ? { spread: R(0, 0.8) } : {}), ...(rnd() < 0.4 ? { land: R(-1, 3) } : {}) })
    } else if (kind === 'sheet') {
      out.push({ kind, a: [R(-8, 8), R(0, 4), R(-8, 8)], b: [R(-8, 8), R(0, 4), R(-8, 8)], drop: R(0.2, 3), ...(rnd() < 0.5 ? { out: R(0.2, 1.2) } : {}) })
    } else if (kind === 'pool') out.push(pool())
    else out.push({ kind, at: [R(-8, 8), R(-1, 2), R(-8, 8)], r: R(0.3, 3) })
  }
  return out
}
function raise(features: any[]) {
  const flow = new water.Geo(), pl = new water.Geo(), splash = new water.Geo()
  const pools = features.filter((f) => f.kind === 'pool')
  features.forEach((f, k) => {
    const seed = ((k * 0.618) % 1)
    if (f.kind === 'jet') water.addJet(flow, f, seed, water.landing(f, pools))
    else if (f.kind === 'sheet') water.addSheet(flow, f, seed)
    else if (f.kind === 'pool') water.addPool(pl, f)
    else water.addSplash(splash, f, seed)
  })
  return { flow, pool: pl, splash }
}
const wm = (g: any) => (g.i.length ? { P: g.p, U: g.uv, C: g.c, I: g.i } : null)
for (let i = 0; i < RAND; i++) {
  const feats = featureCase()
  const r = raise(feats)
  emit({ k: 'water', name: `case${i}`, in: feats, flow: wm(r.flow), pool: wm(r.pool), splash: wm(r.splash) })
}

mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} lines -> ${OUT}`)
