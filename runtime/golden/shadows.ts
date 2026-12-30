/**
 * GOLDEN: shadows.ts shadowOffset + addShadow (hard hull; soft core + penumbra skirt) on real building rings.
 * Builder-level: each building footprint of a bake's v3 tiles, a height cycled from HEIGHTS, a sun cycled from SUNS (the four day looks
 * and the Paris/SF city looks), with and without the skirt. The city.ts call site (shadows_port.h) is not in this golden.
 *
 *   npx vite-node runtime/golden/shadows.ts -- [city=cite-mini] [max=800] [out=runtime/golden/out/shadows.txt]
 *
 * Output (text, strtod-readable):
 *   case <soft 0|1> <n> <height> <sx sy sz> <offx offz> <y>
 *   ring <n> x z x z …
 *   P/N/U/C/I <n> …  the hard builder, then (soft only) P/N/U/C/I of the skirt
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { addShadow, shadowOffset, SHADOW_Y } from '../../src/render/shadows.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini')
const MAX = +arg('max', '800')
const OUT = arg('out', 'runtime/golden/out/shadows.txt')
/** tunables: building heights cycled through, suns (TS frame; facade-material.ts LOOKS day/dawn/dusk/night, city-looks SF 58 deg, Paris 44 deg) */
const HEIGHTS = [3.2, 6, 9.5, 14, 21, 33, 60, 0.8]
const SUNS: [number, number, number][] = [[-0.42, -0.72, 0.55], [-0.80, -0.30, 0.52], [0.84, -0.22, -0.48], [-0.35, -0.80, 0.48], [-0.30, -0.85, 0.40], [0.5, -0.1, 0.2]]

const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
type R = { x: number; z: number }[]
const toRing = (flat: number[]): R => { const r: R = []; for (let i = 0; i + 1 < flat.length; i += 2) r.push({ x: flat[i], z: flat[i + 1] }); return r }
const s = (a: ArrayLike<number>): string => `${a.length} ${Array.from(a).join(' ')}`
const lines: string[] = []
let n = 0
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).sort()) {
  const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index)
  for (const b of t.buildings) {
    const ring = toRing(b.ring)
    if (ring.length < 3) continue
    for (const soft of [0, 1]) {
      if (n >= MAX) break
      const height = HEIGHTS[n % HEIGHTS.length], sun = SUNS[n % SUNS.length]
      const off = shadowOffset({ x: sun[0], y: sun[1], z: sun[2] } as never)
      const out = new MeshBuilder(), sk = new MeshBuilder()
      addShadow(out, ring, height, off, SHADOW_Y, soft ? sk : undefined)
      lines.push(`case ${soft} ${ring.length} ${height} ${sun.join(' ')} ${off.x} ${off.z} ${SHADOW_Y}`)
      lines.push(`ring ${ring.length} ${ring.map((p) => `${p.x} ${p.z}`).join(' ')}`)
      for (const m of soft ? [out, sk] : [out]) lines.push(`P ${s(m.positions)}`, `N ${s(m.normals)}`, `U ${s(m.uvs)}`, `C ${s(m.colors)}`, `I ${s(m.indices)}`)
      n++
    }
  }
  if (n >= MAX) break
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${n} cases → ${OUT}`)
