/**
 * GOLDEN: runtime/geo/far_clusters.hpp <- src/render/landmarks/sf/far-clusters.ts (the four skyline clusters, the Port of Oakland's cranes, and the FAR_SKYLINE entries).
 *
 *   npx vite-node runtime/golden/far_clusters.ts -- [out=runtime/golden/out/far_clusters.jsonl]
 *
 * One JSON object per line: { kind: 'model', name, nv, ni, sums, mesh } | { kind: 'entries', entries }.
 */
import { writeFileSync, mkdirSync } from 'node:fs'
import { dirname } from 'node:path'
import { MeshBuilder } from '../../src/render/buildings.ts'
import * as F from '../../src/render/landmarks/sf/far-clusters.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/far_clusters.jsonl')
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const lines: string[] = []
const models: [string, (mb: MeshBuilder) => void][] = [
  ['oaklandDowntown', F.oaklandDowntown], ['emeryvilleTowers', F.emeryvilleTowers], ['berkeleyDowntown', F.berkeleyDowntown], ['burlingameShore', F.burlingameShore],
  ['portOfOaklandCranes', F.portOfOaklandCranes],
]
for (const [name, f] of models) {
  const m = new MeshBuilder(); f(m)
  lines.push(JSON.stringify({ kind: 'model', name, nv: m.positions.length / 3, ni: m.indices.length,
    sums: { P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) },
    mesh: { P: Array.from(m.positions), N: Array.from(m.normals), C: Array.from(m.colors), I: Array.from(m.indices) } }))
}
lines.push(JSON.stringify({ kind: 'entries', entries: F.FAR_SKYLINE }))
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`far_clusters: ${models.length} models, ${F.FAR_SKYLINE.length} entries -> ${OUT}`)
