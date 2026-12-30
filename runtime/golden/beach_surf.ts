/**
 * GOLDEN: runtime/geo/beach_surf.hpp <- src/render/beach-surf.ts (beachRuns, shoreRamp), driven by the real TS functions on the package's own sea rings and
 * beach/waves zones (game.ts:655-661).
 *
 *   npx vite-node runtime/golden/beach_surf.ts -- [city=san-francisco] [out=runtime/golden/out/beach_surf-<city>.jsonl]
 *
 * Lines: { runs: {kind, n, pts:[[npts, sumx, sumz, sumnx, sumnz, u0, rock]]} } per kind; { ramp: [x, z, h, out] } samples of shoreRamp(beachRuns, sea) at points round every
 * 5th coastline point of the beach runs (landward 0..110 m, seaward 0..50 m) with the data's height 3 m over the sea and a lower one.
 * { shore: [x, z, h, out] } samples of seaShore(beachRuns, seaRings, sea) (the terrain's shore, game.ts:662: the beach face then the seabed, seaClamp) at every
 * 7th point of the beach runs, -50..560 m seaward, at the runs' ends and past them, and a few fixed points (land, the bay, Seal Rocks).
 * { surf: {rect, name, nv, ni, sum:[pos,uv,col,idx], head:[first 24 vertices: x,y,z,u,v,r,g,b,a]} } per mesh of beachSurfLayer(...).build(_, rect) on a
 * NullEngine scene, for the 200 m tiles every 25th coastline point of the beach + waves runs falls in (at most 16), with an analytic rawHeightAt
 * (SURF_H below; the C++ test has the same). Babylon keeps positions/uvs/colors as Float32: compare with a float tolerance.
 */
import { readFileSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { NullEngine } from '@babylonjs/core/Engines/nullEngine'
import { Scene } from '@babylonjs/core/scene'
import type { Mesh } from '@babylonjs/core/Meshes/mesh'
import { VertexBuffer } from '@babylonjs/core/Buffers/buffer'
import { beachRuns, beachSurfLayer, seaShore, shoreRamp } from '../../src/render/beach-surf.ts'
import { unpackPoints } from '../../src/city/package.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'san-francisco'), OUT = arg('out', `runtime/golden/out/beach_surf-${CITY}.jsonl`)
const index = JSON.parse(readFileSync(`public/cities/${CITY}/v3/index.json`, 'utf8'))
const seaRings = (index.legacy.water ?? []).filter((w: any) => w.sea).map((a: any) => ({ ring: unpackPoints(a.ring), holes: (a.holes ?? []).map(unpackPoints) }))
const zones = (index.zones ?? []).map((z: any) => {
  const ring = (z.ring as number[]).map((v) => v / 100)
  let x0 = Infinity, z0 = Infinity, x1 = -Infinity, z1 = -Infinity
  for (let i = 0; i + 1 < ring.length; i += 2) { x0 = Math.min(x0, ring[i]); x1 = Math.max(x1, ring[i]); z0 = Math.min(z0, ring[i + 1]); z1 = Math.max(z1, ring[i + 1]) }
  return { ring, bbox: [x0, z0, x1, z1] as [number, number, number, number], props: z.props ?? {} }
})
const sea: number | undefined = typeof index.datumMsl === 'number' ? -index.datumMsl : undefined
const lines: any[] = []
const runsOf = (kind: 'beach' | 'waves') => seaRings.length ? beachRuns(zones, seaRings, index.box ?? undefined, kind) : []
for (const kind of ['beach', 'waves'] as const) {
  const runs = runsOf(kind)
  lines.push({ runs: { kind, n: runs.length, pts: runs.map((r) => [r.pts.length, r.pts.reduce((s, p) => s + p.x, 0), r.pts.reduce((s, p) => s + p.z, 0), r.nx.reduce((s, v) => s + v, 0), r.nz.reduce((s, v) => s + v, 0), r.u0, r.rock ? 1 : 0]) } })
}
const beach = runsOf('beach')
const ramp = sea !== undefined ? shoreRamp(beach, sea) : null
if (ramp && sea !== undefined) {
  for (const r of beach) for (let i = 0; i < r.pts.length; i += 5) for (const s of [-110, -85, -60, -30, -8, 0, 4, 20, 45]) for (const h of [sea + 3, sea + 0.3, sea - 1, sea - 5]) {
    const x = r.pts[i].x + r.nx[i] * s, z = r.pts[i].z + r.nz[i] * s
    lines.push({ ramp: [x, z, h, ramp(x, z, h)] })
  }
}
const shore = sea !== undefined ? seaShore(beach, seaRings, sea) : null
if (shore && sea !== undefined) {
  const hs = [sea + 2.2, sea + 0.3, sea - 1, sea - 3]
  const put = (x: number, z: number): void => { for (const h of hs) lines.push({ shore: [x, z, h, shore(x, z, h)] }) }
  for (const r of beach) {
    for (let i = 0; i < r.pts.length; i += 7) for (const s of [-50, 30, 45, 60, 100, 150, 250, 330, 380, 410, 560]) put(r.pts[i].x + r.nx[i] * s, r.pts[i].z + r.nz[i] * s)
    // the ends, and past them along the coast
    for (const i of [0, r.pts.length - 1]) for (const s of [60, 150, 300]) for (const a of [-120, -40, 0]) {
      const j = i === 0 ? 1 : i - 1, tx = r.pts[i].x - r.pts[j].x, tz = r.pts[i].z - r.pts[j].z, L = Math.hypot(tx, tz) || 1
      put(r.pts[i].x + r.nx[i] * s - (tx / L) * a, r.pts[i].z + r.nz[i] * s - (tz / L) * a)
    }
  }
  for (const [x, z] of [[-8700, -3481], [-9026, -1659], [1610, 278], [-4750, 1391], [-8850, -3481], [0, 0]]) put(x, z)
}
// beachSurfLayer.build per tile (game.ts:992: [...beachShore, ...rockShore])
const SURF_H = (x: number, z: number): number => (sea ?? 0) + 1.5 + 2 * Math.sin(x * 0.013) * Math.cos(z * 0.021) - 0.01 * (x % 37)
if (sea !== undefined) {
  const all = [...runsOf('beach'), ...runsOf('waves')]
  const scene = new Scene(new NullEngine())
  const layer = beachSurfLayer(scene, { rawHeightAt: SURF_H } as any, sea, all)
  const keys: string[] = []
  for (const r of all) for (let i = 0; i < r.pts.length; i += 25) {
    const k = `${Math.floor(r.pts[i].x / 200)},${Math.floor(r.pts[i].z / 200)}`
    if (!keys.includes(k) && keys.length < 16) keys.push(k)
  }
  for (const k of keys) {
    const [tx, tz] = k.split(',').map(Number)
    const rect = { x0: tx * 200, z0: tz * 200, x1: (tx + 1) * 200, z1: (tz + 1) * 200 }
    const meshes = (layer?.build({} as any, rect) ?? []) as Mesh[]
    if (!meshes.length) lines.push({ surf: { rect: [rect.x0, rect.z0], name: '', nv: 0, ni: 0 } })
    for (const m of meshes) {
      const P = m.getVerticesData(VertexBuffer.PositionKind)!, U = m.getVerticesData(VertexBuffer.UVKind)!, C = m.getVerticesData(VertexBuffer.ColorKind)!, I = m.getIndices()!
      const sum = (a: ArrayLike<number>): number => { let t = 0; for (let i = 0; i < a.length; i++) t += a[i]; return t }
      const head: number[] = []
      for (let v = 0; v < Math.min(24, P.length / 3); v++) head.push(P[v * 3], P[v * 3 + 1], P[v * 3 + 2], U[v * 2], U[v * 2 + 1], C[v * 4], C[v * 4 + 1], C[v * 4 + 2], C[v * 4 + 3])
      lines.push({ surf: { rect: [rect.x0, rect.z0], name: m.name.split(':')[0], nv: P.length / 3, ni: I.length, sum: [sum(P), sum(U), sum(C), sum(I)], head } })
    }
  }
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.map((l) => JSON.stringify(l)).join('\n') + '\n')
console.log(`beach_surf golden: ${lines.length} lines (ramp ${ramp ? 'yes' : 'null'}) -> ${OUT}`)
