/**
 * GOLDEN for the helpers the recorder log barely exercises (cite-mini has no decks, no grand gates, no Boulogne): runs the TS on
 * the hand-look data and on synthetic inputs, writes one JSON line {fn, args, ret} each. Read by tests/callsite_extra_test.cpp.
 *   npx vite-node runtime/tests/callsite_extra.ts -- [out=runtime/golden/out/callsite-extra.jsonl]
 */
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs'
import { dirname } from 'node:path'
import { handLook, areaPalettes, setHandOrigin } from '../../src/city/hand-looks.ts'
import { archSize, passageArches } from '../../src/render/passages.ts'
import { capUnderDecks } from '../../src/render/deck-cap.ts'
import { sliverTamed, minRect } from '../../src/render/sliver.ts'
import { buildingFooting, buildingFoot, simplifyRing } from '../../src/map/footing.ts'
import { gradePalette, gradeRoof, gradeWall } from '../../src/render/paris-grade.ts'
import { streetIndex, facesStreet, centreDistance, pavementDepth } from '../../src/city/frontage.ts'

const OUT = process.argv.find((a) => a.startsWith('out='))?.slice(4) ?? 'runtime/golden/out/callsite-extra.jsonl'
const lines: string[] = []
const put = (fn: string, args: unknown[], ret: unknown): void => { lines.push(JSON.stringify({ fn, args, ret: ret === undefined ? { __u: 1 } : ret })) }
// a seeded stream (tunable): the cases are the same on every run
let s = 12345
const rnd = (): number => ((s = (Math.imul(s, 1664525) + 1013904223) >>> 0) / 4294967296)
const between = (a: number, b: number): number => a + (b - a) * rnd()

// --- hand-looks: every id the module knows, with no other look and with one
const src = readFileSync('src/city/hand-looks.ts', 'utf8')
const block = src.slice(src.indexOf('const ENTRIES'), src.indexOf('\n]\n', src.indexOf('const ENTRIES')))
const labelled = JSON.parse(readFileSync('bakery/lib/city-model/buildings/paris-looks.json', 'utf8')) as Record<string, unknown>
const ids = new Set<number>([...Object.keys(labelled).map(Number), ...(block.match(/\b\d{7,}\b/g) ?? []).map(Number)])
const OTHER = { style: 'bauhaus', levels: 3, palette: { wall: '#111111', ground: '#222222' }, dress: { belts: false, cap: 'panel' } }
let n = 0
for (const id of [...ids, 1, 2, 3]) {
  put('handLook', [id, null], handLook(id, null))
  if (n++ % 7 === 0) put('handLook', [id, OTHER], handLook(id, OTHER as never))
}
setHandOrigin({ lat: 48.855, lon: 2.3468 })
for (let x = -10000; x <= -3000; x += 100) for (let z = -5000; z <= 6000; z += 100) for (const st of ['skyscraper', 'haussmann']) {
  const r = areaPalettes(x, z, st)
  if (r || (x / 100 + z / 100) % 9 === 0) put('areaPalettes', [x, z, st], r)
}
// --- passages
for (let i = 0; i < 300; i++) {
  const e = { width: between(1, 12), foot: rnd() < 0.5, ...(rnd() < 0.3 ? { name: 'Place du Carrousel' } : rnd() < 0.2 ? { name: 'Rue X' } : {}) }
  const top = between(2, 40)
  put('archSize', [e, top], archSize(e, top))
}
for (let i = 0; i < 200; i++) {
  const w = between(8, 40), h = between(8, 40), ox = between(-50, 50), oz = between(-50, 50)
  const ring = [{ x: ox, z: oz }, { x: ox + w, z: oz }, { x: ox + w, z: oz + h }, { x: ox, z: oz + h }]
  const passages = Array.from({ length: Math.floor(between(1, 5)) }, () => {
    const a = { x: ox + between(-5, w + 5), z: oz + between(-5, h + 5) }, b = { x: ox + between(-5, w + 5), z: oz + between(-5, h + 5) }
    return { points: [a.x, a.z, b.x, b.z], width: between(1, 9), foot: rnd() < 0.5, ...(rnd() < 0.2 ? { name: 'Place du Carrousel' } : {}) }
  })
  const height = between(5, 30)
  const r = passageArches(ring, height, passages)
  put('passageArches', [ring, height, passages], { __map: [...r.entries()] })
}
// --- deck-cap
for (let i = 0; i < 300; i++) {
  const ox = between(-30, 30), oz = between(-30, 30), w = between(6, 30), h = between(6, 30)
  const ring = [ox, oz, ox + w, oz, ox + w, oz + h, ox, oz + h]
  const edges = Array.from({ length: 3 }, () => {
    const k = 2 + Math.floor(between(0, 5))
    const ang = between(0, 6.28), len = between(20, 90), cx = ox + w / 2 + between(-8, 8), cz = oz + h / 2 + between(-8, 8)
    const points: number[] = [], heights: number[] = []
    for (let j = 0; j < k; j++) { const t = (j / (k - 1) - 0.5) * len; points.push(cx + Math.cos(ang) * t, cz + Math.sin(ang) * t); heights.push(between(4, 14)) }
    return { points, heights: rnd() < 0.9 ? heights : undefined, bridge: rnd() < 0.85, tunnel: rnd() < 0.05, width: 6, walk: 0, foot: false, kind: 'x', id: 1 }
  })
  const height = between(5, 45), minHeight = rnd() < 0.7 ? 0 : between(0, 6), foot = between(0, 3)
  put('capUnderDecks', [ring, height, minHeight, foot, edges], capUnderDecks(ring, height, minHeight, foot, edges as never))
}
// --- sliver
for (let i = 0; i < 300; i++) {
  const cx = between(-50, 50), cz = between(-50, 50), w = between(1.5, 20), l = between(1.5, 50), a = between(0, 3.14)
  const c = Math.cos(a), sn = Math.sin(a)
  const ring = [[-l / 2, -w / 2], [l / 2, -w / 2], [l / 2, w / 2], [-l / 2, w / 2]].map(([u, v]) => ({ x: cx + u * c - v * sn, z: cz + u * sn + v * c }))
  const flat = ring.flatMap((p) => [p.x, p.z])
  const b = { id: i, ring: flat, style: 'haussmann', roof: 'gabled', roofHeight: 3, roofColour: [0.4, 0.4, 0.4], levels: 5, height: between(2, 30),
    ...(rnd() < 0.8 ? { levelsInferred: true } : {}), ...(rnd() < 0.2 ? { minHeight: between(0, 3) } : {}), ...(rnd() < 0.1 ? { holes: [[0, 0, 1, 0, 1, 1]] } : {}) }
  put('sliverTamed', [b, ring], sliverTamed(b as never, ring))
  put('minRect', [ring], minRect(ring))
}
// --- footing (heights from plain arithmetic: no libm in the way)
const heightAt = (x: number, z: number): number => 2 + 0.03 * x - 0.02 * z + 0.0004 * x * z
for (let i = 0; i < 200; i++) {
  const m = 3 + Math.floor(between(0, 12)), cx = between(-80, 80), cz = between(-80, 80), r0 = between(3, 60)
  const ring = Array.from({ length: m }, (_, j) => ({ x: cx + Math.cos((j / m) * 6.28) * r0 * between(0.8, 1), z: cz + Math.sin((j / m) * 6.28) * r0 * between(0.8, 1) }))
  put('buildingFooting', [ring], buildingFooting(ring, heightAt))
  put('buildingFoot', [ring], buildingFoot(ring, heightAt))
  put('simplifyRing', [ring, 0.35], simplifyRing(ring))
}
// --- paris-grade
for (let i = 0; i < 2000; i++) {
  const c: [number, number, number] = [rnd(), rnd(), rnd()]
  put('gradeRoof', [c], gradeRoof(c)); put('gradeWall', [c], gradeWall(c))
}
const hx = (): string => '#' + [0, 0, 0].map(() => Math.floor(rnd() * 256).toString(16).padStart(2, '0')).join('')
for (let i = 0; i < 300; i++) {
  const p = { wall: hx(), roof: hx(), trim: hx(), ...(rnd() < 0.6 ? { ground: hx() } : {}), ...(rnd() < 0.1 ? { wall: 'red' } : {}) }
  put('gradePalette', [p], gradePalette(p))
}
// --- frontage: a few streets and walls
for (let i = 0; i < 5; i++) {
  const edges = Array.from({ length: 12 }, (_, k) => ({ id: k, points: [between(-100, 100), between(-100, 100), between(-100, 100), between(-100, 100), between(-100, 100), between(-100, 100)], width: between(3, 14), walk: between(0, 5), foot: rnd() < 0.2 }))
  const slack = rnd() < 0.5 ? 3 : 8
  const idx = streetIndex(edges as never, slack)
  put('streetIndex', [edges, slack], { __map: [...idx.entries()] })
  for (let q = 0; q < 200; q++) {
    const mx = between(-100, 100), mz = between(-100, 100), a = between(0, 6.28), nx = Math.cos(a), nz = Math.sin(a)
    put('facesStreet', [slack, edges, mx, mz, nx, nz], facesStreet(idx, mx, mz, nx, nz))
    put('centreDistance', [slack, edges, mx, mz, nx, nz], centreDistance(idx, mx, mz, nx, nz))
    put('pavementDepth', [slack, edges, mx, mz, nx, nz], pavementDepth(idx, mx, mz, nx, nz))
  }
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} cases → ${OUT}`)
