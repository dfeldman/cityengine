/**
 * GOLDEN: runtime/geo/cafe_diners.hpp <- src/render/cafe-diners.ts (the per-seat choices in CafeDiners.update).
 *   npx vite-node runtime/golden/cafe-diners.ts   -> runtime/golden/out/cafe-diners.jsonl
 * The constants, hash and pick are cut verbatim from cafe-diners.ts (lines from `SEAT_BACK` to `pick`), run as a mirror next to the output; the per-seat expressions
 * (update's lines 186 and 199-206) are copied into `look` below. 600 synthetic seats (LCG), nv = 3 and 5 variants.
 */
import { readFileSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'

const OUT = 'runtime/golden/out/cafe-diners.jsonl'
const lines = readFileSync('src/render/cafe-diners.ts', 'utf8').split('\n')
const a = lines.findIndex((l) => l.startsWith('export const SEAT_BACK')), b = lines.findIndex((l) => l.startsWith('const pick '))
const FRAMES = lines.find((l) => l.startsWith('const FRAMES'))!
if (a < 0 || b < 0 || !FRAMES) throw new Error('cafe-diners.ts changed')
const body = [FRAMES, "type Rgb = [number, number, number]", ...lines.slice(a, b + 1), `
export function look(sx: number, sz: number, yaw: number, nv: number) {
  const s = { x: sx, z: sz, yaw }
  const variant = Math.floor(hash(s.x, s.z, 1) * nv) % nv
  const bx = s.x - Math.sin(s.yaw) * SEAT_BACK, bz = s.z - Math.cos(s.yaw) * SEAT_BACK
  const phase = hash(s.x, s.z, 2) * FRAMES
  const skin = pick(SKINS, hash(s.x, s.z, 3)), top = pick(TOPS, hash(s.x, s.z, 4)), bottom = pick(BOTTOMS, hash(s.x, s.z, 5)), hair = pick(HAIRS, hash(s.x, s.z, 6))
  return { variant, bx, bz, phase, skin, top, bottom, hair }
}`].join('\n')
const patched = resolve(dirname(OUT), 'cafe-diners-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, body)
const M: any = await import(patched)
let st = 12345
const rnd = () => { st = (Math.imul(st, 1664525) + 1013904223) >>> 0; return st / 4294967296 }
const out: string[] = []
for (let i = 0; i < 600; i++) {
  const x = (rnd() - 0.5) * 12000, z = (rnd() - 0.5) * 12000, yaw = (rnd() - 0.5) * 2 * Math.PI
  for (const nv of [3, 5]) out.push(JSON.stringify({ x, z, yaw, nv, ...M.look(x, z, yaw, nv) }))
}
writeFileSync(OUT, out.join('\n') + '\n')
console.log(`cafe-diners golden: ${out.length} rows`)
