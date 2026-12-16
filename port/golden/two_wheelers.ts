/**
 * GOLDEN: port/geo/two_wheelers.hpp <- avatarkit src/render/two-wheeler.ts (twoWheelerParts, mountFor(kind, null)) built as src/render/two-wheelers.ts `machine()` does
 * (render/models.ts box / strut / tube / wheel, ROLE colours and tags), run on the real source.
 *
 *   npx vite-node port/golden/two_wheelers.ts -- [out=port/golden/out/two-wheelers.jsonl]
 *
 * One line per type: { kind, tris, nv, sums:{P,N,U,C,I}, mount:{root,grip,foot} } (position-weighted sums so a reordered vertex or index shows).
 */
import { mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { mountFor, twoWheelerParts, type PartRole } from 'avatarkit'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { BODY, FIXED, box, strut, tube, wheel, type Rgb } from '../../src/render/models.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'port/golden/out/two-wheelers.jsonl')
const ROLE: Record<PartRole, { c: Rgb; tag: number }> = {
  paint: { c: [1, 1, 1], tag: BODY }, dark: { c: [0.16, 0.16, 0.17], tag: FIXED },
  tyre: { c: [0.07, 0.07, 0.08], tag: FIXED }, alloy: { c: [0.62, 0.63, 0.65], tag: FIXED },
  lamp: { c: [1, 0.96, 0.82], tag: FIXED }, glass: { c: [0.32, 0.38, 0.42], tag: FIXED },
}
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const lines: string[] = []
for (const w of ['kick', 'vespa', 'moto', 'cruiser'] as const) {
  const mount = mountFor(w, null)
  const o = new MeshBuilder()
  for (const p of twoWheelerParts(w, mount)) {
    const { c, tag } = ROLE[p.role]
    if (p.shape === 'box') box(o, ...p.centre, ...p.half, c, tag)
    else if (p.shape === 'strut') strut(o, p.a, p.b, p.w, p.h, c, tag)
    else if (p.shape === 'tube') tube(o, p.path, p.r, p.sides, c, tag)
    else wheel(o, ...p.centre, p.r, p.halfWidth, c, p.segments)
  }
  const m = o as any
  lines.push(JSON.stringify({ kind: w, tris: m.indices.length / 3, nv: m.positions.length / 3,
    sums: { P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) },
    mount: { root: mount.root.asArray(), grip: mount.grip.asArray(), foot: mount.foot.asArray() } }))
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(OUT, lines.map((l) => JSON.parse(l).tris).join(','), 'tris')
