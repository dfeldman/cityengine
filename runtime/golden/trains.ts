/**
 * GOLDEN: the rolling-stock models of render/sf/trains.ts (SF_STOCK) and render/paris/trains.ts (PARIS_STOCK), each
 * kind's model list built as render/life.ts:202 builds it (the base kind, then its variants, the variant index being
 * the position). The real TS builders run; nothing is mirrored.
 *
 * One JSON object per line:
 *   { k:'model', region, kind, variant, hasHead, hasTail, mid, head, tail }
 *     kind: TrainKind index (0 rail, 1 metro, 2 tram, 3 cable, 4 light, 5 gondola); hasHead/hasTail: the entry defines head/tail;
 *     mid/head/tail: {P,N,U,C,I} or null when the entry has no such builder.
 *
 *   npx vite-node runtime/golden/trains.ts -- [out=runtime/golden/out/trains.jsonl]
 */
import { mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { SF_STOCK } from '../../src/render/sf/trains.ts'
import { PARIS_STOCK } from '../../src/render/paris/trains.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/trains.jsonl')

const lines: string[] = []
const mesh = (f?: (out: MeshBuilder) => void) => {
  if (!f) return null
  const m = new MeshBuilder()
  f(m)
  return { P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices }
}

const KIND_INDEX: Record<string, number> = { rail: 0, metro: 1, tram: 2, cable: 3, light: 4, gondola: 5 }
const regions: [string, Record<string, any>][] = [['sf', SF_STOCK], ['paris', PARIS_STOCK]]
let models = 0
for (const [region, stock] of regions) {
  for (const [name, idx] of Object.entries(KIND_INDEX)) {
    const kind = stock[name]
    if (!kind) continue
    const list = [{ mid: kind.mid, head: kind.head, tail: kind.tail }, ...(kind.variants ?? [])]
    list.forEach((v: any, variant: number) => {
      models++
      lines.push(JSON.stringify({
        k: 'model', region, kind: idx, variant, hasHead: !!v.head, hasTail: !!v.tail,
        mid: mesh(v.mid), head: mesh(v.head), tail: mesh(v.tail),
      }))
    })
  }
}

mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${models} models -> ${OUT}`)
