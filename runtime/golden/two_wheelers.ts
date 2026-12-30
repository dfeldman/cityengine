/**
 * GOLDEN: runtime/geo/two_wheelers.hpp <- avatarkit src/render/two-wheeler.ts (twoWheelerParts, mountFor(kind, null)) built as src/render/two-wheelers.ts `machine()` does
 * (render/models.ts box / strut / tube / wheel, ROLE colours and tags), run on the real source.
 *
 *   npx vite-node runtime/golden/two_wheelers.ts -- [out=runtime/golden/out/two-wheelers.jsonl]
 *
 * One line per type: { kind, tris, nv, sums:{P,N,U,C,I}, mount:{root,grip,foot} } (position-weighted sums so a reordered vertex or index shows).
 */
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { mountFor, twoWheelerParts, type PartRole } from 'avatarkit'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { BODY, FIXED, box, strut, tube, wheel, type Rgb } from '../../src/render/models.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/two-wheelers.jsonl')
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

// ---- paint (two-wheelers.ts PAINT / hash01 / pick) and the lean (the update() body :233-241), evaluated from the source text so a retuned constant shows ----
const src = readFileSync('src/render/two-wheelers.ts', 'utf8')
const grab = (re: RegExp): string => { const m = src.match(re); if (!m) throw new Error('two-wheelers.ts: no ' + re); return m[0] }
const body = [grab(/const LEAN = [\d.]+/), grab(/const LEAN_MAX = [\d.]+/), grab(/const PAINT: Record<TwoWheel, Rgb\[\]> = \{[\s\S]*?\n\}/).replace(/: Record<TwoWheel, Rgb\[\]>/, ''),
  grab(/const hash01 = [^\n]*/).replace(/\(a: number, b: number\): number/, '(a, b)'), grab(/const pick = [^\n]*/).replace(/<T>\(list: readonly T\[\], h: number\): T/, '(list, h)')].join('\n')
const ev = new Function(body + '\nreturn { LEAN, LEAN_MAX, PAINT, hash01, pick }')() as { LEAN: number; LEAN_MAX: number; PAINT: Record<string, number[][]>; hash01: (a: number, b: number) => number; pick: (l: number[][], h: number) => number[] }
for (const w of ['kick', 'vespa', 'moto', 'cruiser']) {
  const ids = [...Array(200).keys()].concat([1234, 98765])
  lines.push(JSON.stringify({ t: 'paint', kind: w, ids, c: ids.map((id) => ev.pick(ev.PAINT[w], ev.hash01(id, 5))) }))
}
{
  // three vehicles over 150 frames of dt 1/60..1/30: a steady left curve, an S-bend across the heading wrap at pi, and one that vanishes frames 60..80 (forgotten, then starts at roll 0)
  const roll = new Map<number, { heading: number; roll: number; seen: number }>()
  let frame = 0
  const out: number[][] = []
  for (let f = 0; f < 150; f++) {
    frame++
    const dt = f % 3 === 0 ? 1 / 30 : 1 / 60
    const veh = [
      { id: 3, heading: 0.4 + 0.02 * f, speed: 6 },
      { id: 7, heading: 3.0 + 0.5 * Math.sin(f * 0.1) + 0.2 * Math.sin(f * 0.1 + 1) * f / 50, speed: 9 },
      ...(f >= 60 && f < 80 ? [] : [{ id: 11, heading: -3.0 - 0.01 * f * (f > 100 ? 40 : 1), speed: 3.5 }]),
    ]
    const row: number[] = []
    for (const v of veh) {
      let t = roll.get(v.id)
      if (!t) { t = { heading: v.heading, roll: 0, seen: 0 }; roll.set(v.id, t) }
      let dh = v.heading - t.heading
      while (dh > Math.PI) dh -= Math.PI * 2
      while (dh < -Math.PI) dh += Math.PI * 2
      const want = dt > 0 && Math.abs(dh) < 0.5 ? Math.max(-ev.LEAN_MAX, Math.min(ev.LEAN_MAX, -ev.LEAN * v.speed * (dh / dt) / 9.8)) : 0
      t.roll += (want - t.roll) * Math.min(1, dt * 4)
      t.heading = v.heading; t.seen = frame
      row.push(v.id, v.heading, v.speed, t.roll)
    }
    for (const [id, t] of roll) if (t.seen !== frame) roll.delete(id)
    out.push([dt, ...row])
  }
  lines.push(JSON.stringify({ t: 'lean', frames: out }))
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(OUT, lines.slice(0, 4).map((l) => JSON.parse(l).tris).join(','), 'tris')
