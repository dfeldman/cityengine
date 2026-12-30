/**
 * GOLDEN: runtime/geo/sim/common.hpp (collide.ts overlap / segmentHits) and game/loop.hpp tumbleRoll <- src/sim/collide.ts, src/render/rider.ts (Rider.tumbleRoll).
 *
 *   npx vite-node runtime/golden/collide.ts -- [out=runtime/golden/out/collide.jsonl]
 *
 * Seeded random rider boxes against walker / dog boxes and dog leads (the rider's pedestrian bump, game.ts:4129), plus Rider's tumble roll
 * stepped at a few frame rates (the real private method, run on a bare object carrying only its state).
 * Lines: { kind:'seg', box, a, b, hit } | { kind:'ov', a, b, hit } | { kind:'roll', side, dt, rolls }.
 */
import { writeFileSync, mkdirSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { SIZE, boxOf, overlap, segmentHits } from '../../src/sim/collide.ts'
import { Rider } from '../../src/render/rider.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/collide.jsonl')
const lines: string[] = []
const emit = (o: unknown) => lines.push(JSON.stringify(o))
let s = 12345
const rnd = () => { s = (s + 0x6d2b79f5) | 0; let t = s; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296 }
const r = (a: number, b: number) => a + (b - a) * rnd()

for (let i = 0; i < 4000; i++) {
  const box = boxOf(r(-2, 2), r(-2, 2), r(-4, 4), SIZE.bike)
  // (every fifth lead axis-aligned in the box's frame or a point: the slab clip's degenerate branch)
  const a: [number, number] = [r(-4, 4), r(-4, 4)]
  const b: [number, number] = i % 5 === 0 ? [a[0], r(-4, 4)] : i % 17 === 0 ? [a[0], a[1]] : [r(-4, 4), r(-4, 4)]
  emit({ kind: 'seg', box, a, b, hit: segmentHits(box, a[0], a[1], b[0], b[1]) })
  const other = boxOf(r(-2.5, 2.5), r(-2.5, 2.5), r(-4, 4), i % 2 ? SIZE.dog : SIZE.runner)
  emit({ kind: 'ov', a: box, b: other, hit: overlap(box, other) })
}
const tumbleRoll = (Rider.prototype as unknown as { tumbleRoll: (dt: number) => number | null }).tumbleRoll
for (const side of [1, -1]) for (const dt of [1 / 60, 1 / 30, 0.05, 0.1]) {
  const st = { tumbleT: 0, tumbleSide: side }
  const rolls: (number | null)[] = []
  for (let k = 0; k < 400; k++) { const v = tumbleRoll.call(st, dt); rolls.push(v); if (v === null) break }
  emit({ kind: 'roll', side, dt, rolls })
}
mkdirSync(dirname(resolve(OUT)), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`collide golden: ${lines.length} lines -> ${OUT}`)
