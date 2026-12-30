/**
 * GOLDEN: render/roofs.ts — buildRoof / buildRoofAroundCourts (return value + mesh) and addRoofscape, plus insetRing /
 * insetValid / safeInset / ringSize / longestEdgeDirection / roofKindOf as data (docs/archive/NATIVE-PORT-PLAN.md §3).
 *
 * Builder-level inputs: each bake building's ring and courts, its baked roof shape/height/direction/colour, eaves at
 * baseY+height; every building is ALSO drawn with a rotating shape (all seven) so every roof path is covered; every 2nd case
 * gets a roofscape (chimneys+dormers, pots varied, water tanks on some).
 *
 *   npx vite-node runtime/golden/roofs.ts -- [city=cite-mini] [max=1500] [out=runtime/golden/out/roofs.jsonl]
 *
 * One JSON object a line:
 *   { ring, holes, spec, rs|null, ctx|null, reached, mesh: {P,N,U,C,I},
 *     data: { inset: [[by, ring]], valid: [bool], safe: [ring|null], size, dir, kind } }
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { addRoofscape, buildRoof, buildRoofAroundCourts, insetRing, insetValid, longestEdgeDirection, ringSize, roofKindOf,
  safeInset, type RoofSpec, type Roofscape, type RoofscapeContext } from '../../src/render/roofs.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), MAX = +arg('max', '1500'), OUT = arg('out', 'runtime/golden/out/roofs.jsonl')
/** tunables */
const SHAPES = ['flat', 'gabled', 'hipped', 'pyramidal', 'skillion', 'mansard', 'dome'] as const
const INSETS = [0.4, 1.2, 3]
const POTS = [undefined, 'terracotta', 'metal']
const UV = { u0: 0.125, v0: 0.5, u1: 0.25, v1: 0.625 }

const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
type P = { x: number; z: number }
const toRing = (f: number[]): P[] => { const r: P[] = []; for (let i = 0; i + 1 < f.length; i += 2) r.push({ x: f[i], z: f[i + 1] }); return r }
const lines: string[] = []
let n = 0
const emit = (ring: P[], holes: P[][], spec: RoofSpec, rs: Roofscape | null, ctx: RoofscapeContext | null): void => {
  const out = new MeshBuilder()
  const reached = holes.length ? buildRoofAroundCourts(out, ring, holes, spec) : buildRoof(out, ring, spec)
  if (rs && ctx) addRoofscape(out, ring, reached <= spec.y + 0.01 ? { ...spec, shape: 'flat', height: 0 } : spec, rs, ctx)
  const data = {
    inset: INSETS.map((by) => [by, insetRing(ring, by)]),
    valid: INSETS.map((by) => insetValid(ring, insetRing(ring, by))),
    safe: INSETS.map((by) => safeInset(ring, by)),
    size: ringSize(ring), dir: longestEdgeDirection(ring), kind: roofKindOf(ring, spec),
  }
  lines.push(JSON.stringify({ ring, holes, spec, rs, ctx, reached,
    mesh: { P: out.positions, N: out.normals, U: out.uvs, C: out.colors, I: out.indices }, data }))
}
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).sort()) {
  const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index)
  for (const b of t.buildings) {
    if (n >= MAX) break
    const k = n++
    const ring = toRing(b.ring), holes = (b.holes ?? []).map(toRing)
    if (ring.length < 3) continue
    const y = (b.baseY ?? 0) + (b.height ?? 12)
    const rs: Roofscape | null = k % 2 === 0 ? { chimneys: true, dormers: k % 4 === 0, pots: POTS[k % 3], waterTanks: k % 6 === 0 } : null
    const ctx: RoofscapeContext | null = rs ? { wall: [0.85, 0.8, 0.7], bayWidth: 2.6 + (k % 5) * 0.3, dormerUV: k % 8 === 0 ? null : UV, seed: b.id, levels: b.levels ?? 5 } : null
    emit(ring, holes, { shape: b.roof, y, height: b.roofHeight, direction: b.roofDirection, colour: b.roofColour, walled: false }, rs, ctx)
    const shape = SHAPES[k % SHAPES.length]
    emit(ring, holes, { shape, y, height: 2 + (k % 7), direction: k % 3 === 0 ? undefined : (k % 628) / 100, colour: k % 2 ? [0.55, 0.3, 0.22] : [0.42, 0.45, 0.5], walled: k % 5 === 0 }, rs, ctx)
  }
  if (n >= MAX) break
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} roofs → ${OUT}`)
