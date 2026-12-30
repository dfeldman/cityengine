/**
 * GOLDEN: runtime/geo/dogkit/*.hpp <- assetkit/dogkit (sdf, shape, ears, surfacenets, geometry, color, eyes, mouth).   (dog stage B: the mesh)
 *
 *   npx vite-node runtime/golden/dogkit.ts -- [out=runtime/golden/out/dogkit.jsonl]
 *
 * A ladder, bottom-up, so the first failing rung names the bug: `rig` (buildRig before the ears move anything), `ears` (layoutEars), `prims` (bodyPrims + earRoots through makePrim, every derived field),
 * `field` (fieldAt / primDist samples), `nets` (surfaceNets on a synthetic grid), then `dog` = the whole buildDogGeometry as float32 / uint32 arrays (base64 of the raw bytes: compared bit for bit).
 */
import { writeFileSync, mkdirSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { PRESETS, PARAMS, normalizeSpec, rng, BONES } from 'dogkit'
import { buildDogGeometry } from 'dogkit/geometry'
import { buildRig } from '../../node_modules/dogkit/src/rig.ts'
import { bodyPrims } from '../../node_modules/dogkit/src/shape.ts'
import { layoutEars, earRoots } from '../../node_modules/dogkit/src/ears.ts'
import { makePrim, fieldAt, primDist, PrimIndex, REGION_INDEX } from '../../node_modules/dogkit/src/sdf.ts'
import { surfaceNets } from '../../node_modules/dogkit/src/surfacenets.ts'
import { hash3, noise3, fbm } from '../../node_modules/dogkit/src/math.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/dogkit.jsonl')
const lines: string[] = []
const emit = (o: unknown) => lines.push(JSON.stringify(o))
const b64 = (a: ArrayBufferView) => Buffer.from(a.buffer, a.byteOffset, a.byteLength).toString('base64')
const BI: Record<string, number> = Object.fromEntries((BONES as readonly string[]).map((b, i) => [b, i]))

// (name, spec): the breeds that between them take every branch of the mesh code
const SPECS: [string, any, string][] = []
for (const n of ['newfoundland', 'greyhound', 'husky', 'borderCollie', 'mastiff', 'dalmatian', 'corgi', 'rottweiler', 'jackRussell', 'aussie', 'germanShepherd', 'beagle']) SPECS.push([n, (PRESETS as any)[n], 'low'])
SPECS.push(['labradorSable', { ...(PRESETS as any).labrador, coatPattern: 'sable', whiteAmount: 0.3, mask: 0.7, seed: 77 }, 'low'])
SPECS.push(['goldenMedium', (PRESETS as any).golden, 'medium'])
SPECS.push(['dachshundHigh', { ...(PRESETS as any).dachshund, cells: 0 }, 'low'])

// ---- hash / noise / fbm samples
{
  const r = rng(99), s: number[][] = []
  for (let i = 0; i < 60; i++) { const x = (r() - 0.5) * 40, y = (r() - 0.5) * 40, z = (r() - 0.5) * 40, sd = Math.floor(r() * 500); s.push([x, y, z, sd, hash3(x, y, z, sd), noise3(x, y, z, sd), fbm(x, y, z, sd, 3), fbm(x, y, z, sd, 2)]) }
  emit({ kind: 'noise', s })
}
// ---- surface nets on a synthetic grid
{
  const nx = 13, ny = 11, nz = 12, v: number[] = []
  for (let z = 0; z < nz; z++) for (let y = 0; y < ny; y++) for (let x = 0; x < nx; x++) {
    const dx = x - 5.3, dy = y - 5.1, dz = z - 5.6
    v.push(Math.sqrt(dx * dx + dy * dy * 1.7 + dz * dz) - 3.4 + 0.5 * (((x * 7 + y * 3 + z * 5) % 5) / 5 - 0.4))
  }
  const m = surfaceNets({ nx, ny, nz, ox: -1.5, oy: 0.25, oz: 2, h: 0.37, v: Float64Array.from(v) })
  emit({ kind: 'nets', nx, ny, nz, v, positions: m.positions, indices: m.indices })
}

let first = true
for (const [name, input, quality] of SPECS) {
  if (first) {
    first = false
    const spec = normalizeSpec(input)
    const rig: any = buildRig(spec)
    const v3 = (a: number[]) => [a[0], a[1], a[2]]
    emit({
      kind: 'rig', name, spec: [spec.seed, ...PARAMS.map((q) => (spec as any)[q.key])], coat: [spec.coatPattern, ...(['baseColor', 'markColor', 'whiteColor', 'noseColor', 'eyeColor'] as const).map((k) => (spec as any)[k])], scalars: [rig.H, rig.L, rig.D, rig.hE, rig.s, rig.zFront, rig.zRear, rig.chestHalfW, rig.hipHalfW, rig.skullLen, rig.muzzleLen, rig.pawLen, rig.tailLen],
      joints: Object.fromEntries(Object.entries(rig.joints).map(([k, v]: any) => [k, v3(v)])), tips: Object.fromEntries(Object.entries(rig.tips).map(([k, v]: any) => [k, v3(v)])),
      headFrame: [...v3(rig.headFrame.o), ...v3(rig.headFrame.x), ...v3(rig.headFrame.y), ...v3(rig.headFrame.z)], earBase: [...v3(rig.earBase.L), ...v3(rig.earBase.R)],
      topline: [-0.4, -0.1, 0.05, 0.3, 0.6].map((z) => rig.topline(z * rig.L)),
    })
    const lay: any = layoutEars(rig)
    emit({ kind: 'ears', name, sides: ['L', 'R'].map((s) => ({ pts: lay[s].pts.map(v3), inner: v3(lay[s].inner), innerTop: v3(lay[s].innerTop), E: lay[s].E, W: lay[s].W, folded: lay[s].folded ? 1 : 0, foldAt: lay[s].foldAt })), joints: ['L', 'R'].flatMap((s) => [1, 2, 3].map((i) => v3(rig.joints[`ear${i}_${s}`]))), tips: ['L', 'R'].map((s) => v3(rig.tips[`ear3_${s}`])) })
    const prims = [...bodyPrims(rig), ...earRoots(rig, lay)].map(makePrim)
    emit({
      kind: 'prims', name, n: prims.length,
      p: prims.map((q: any) => [...q.a, ...q.b, q.ra, q.rb, q.k, BI[q.bone], q.bone2 ? BI[q.bone2] : -1, REGION_INDEX[q.region as keyof typeof REGION_INDEX], q.fur ?? 1, q.unit ? 1 : 0, q.sub ? 1 : 0, q.kind === 'box' ? 1 : q.kind === 'lens' ? 2 : 0,
        q.sx ?? 1, q.sy ?? 1, q.sz ?? 1, ...(q.up ?? [0, 1, 0]), q.bx0 ?? 0, q.by0 ?? 0, q.bx1 ?? 0, q.by1 ?? 0, q.round ?? 0, q.lw ?? 1, q.lu ?? 0.5, q.ll ?? 0.4,
        ...q.ox, ...q.oy, ...q.oz, q.isx, q.isy, q.isz, q.minScale, q.l, q.cu ?? 0, q.Ru ?? 0, q.cl ?? 0, q.Rl ?? 0, ...q.box]),
    })
    const subs = prims.filter((q: any) => q.sub), pos = prims.filter((q: any) => !q.sub)
    const idx = new PrimIndex(pos)
    const lo = [Infinity, Infinity, Infinity], hi = [-Infinity, -Infinity, -Infinity]
    for (const q of pos) for (let a = 0; a < 3; a++) { lo[a] = Math.min(lo[a], q.box[a]); hi[a] = Math.max(hi[a], q.box[a + 3]) }
    const r = rng(5), pts: number[][] = []
    for (let i = 0; i < 300; i++) {
      const x = lo[0] + (hi[0] - lo[0]) * r(), y = lo[1] + (hi[1] - lo[1]) * r(), z = lo[2] + (hi[2] - lo[2]) * r()
      const qi = Math.floor(r() * prims.length)
      pts.push([x, y, z, fieldAt(idx, 0.06 * rig.skullLen, x, y, z, subs), fieldAt(idx, 0.032 * rig.D, x, y, z), qi, primDist(prims[qi], x, y, z)])
    }
    emit({ kind: 'field', name, kHead: 0.06 * rig.skullLen, kBody: 0.032 * rig.D, pts })
  }
  const cells = (input as any).cells
  const g = buildDogGeometry(input, { quality, ...(cells === 0 ? { cells: 30 } : {}) })
  const f = (a: ArrayBufferView) => b64(a)
  emit({
    kind: 'dog', name, quality, cells: cells === 0 ? 30 : 0, spec: [normalizeSpec(input).seed, ...PARAMS.map((q) => (normalizeSpec(input) as any)[q.key])], coat: [normalizeSpec(input).coatPattern, ...(['baseColor', 'markColor', 'whiteColor', 'noseColor', 'eyeColor'] as const).map((k) => (normalizeSpec(input) as any)[k])],
    bones: g.bones.map((b: any) => [b.name, b.parent, ...b.position]),
    body: { n: g.body.positions.length / 3, positions: f(g.body.positions), normals: f(g.body.normals), colors: f(g.body.colors), indices: f(g.body.indices), mI: f(g.body.matricesIndices), mW: f(g.body.matricesWeights), fur: f(g.body.furData) },
    eyes: { positions: f(g.eyes.positions), normals: f(g.eyes.normals), colors: f(g.eyes.colors), indices: f(g.eyes.indices), mI: f(g.eyes.matricesIndices), mW: f(g.eyes.matricesWeights) },
    mouth: { positions: f(g.mouth.positions), normals: f(g.mouth.normals), colors: f(g.mouth.colors), indices: f(g.mouth.indices), mI: f(g.mouth.matricesIndices), mW: f(g.mouth.matricesWeights) },
    measures: { height: g.measures.height, length: g.measures.length, nose: g.measures.nose, tail: g.measures.tail, eyes: g.measures.eyes, min: g.measures.bounds.min, max: g.measures.bounds.max, slide: g.measures.tongue.slide, lift: g.measures.tongue.lift },
  })
}
mkdirSync(dirname(resolve(OUT)), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`dogkit golden: ${lines.length} lines -> ${OUT}`)
