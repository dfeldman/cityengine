/**
 * GOLDEN: city/facade.ts planFacade + planWall on real buildings (docs/archive/NATIVE-PORT-PLAN.md §3). Output is DATA, not a mesh.
 *
 * Builder-level inputs, not city-exact: each bake building's style/id/levels/height/minHeight/stretch/noShops, with the region's
 * palettes (regions.json default ⊕ region, as city/region.ts merges them) or the building's own; every 4th building also as a
 * mansard-attic plan, every 5th with a synthetic street-photo look. Each wall is planned with a rotating street/role variant.
 *
 *   npx vite-node runtime/golden/facade.ts -- [city=cite-mini] [max=1500] [out=runtime/golden/out/facade.jsonl]
 *
 * One JSON object a line: { style, seed, osm, palettes, look, plan, balcony: [hasBalconyAt(0..levels+1)], walls: [{len, seed, street, role, out}] }
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { planFacade, planWall, type StyleId } from '../../src/city/facade.ts'
import regions from '../../bakery/lib/city-model/regions.json' with { type: 'json' }

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), MAX = +arg('max', '1500'), OUT = arg('out', 'runtime/golden/out/facade.jsonl')
/** tunables: how often the attic and look variants are taken */
const ATTIC_EVERY = 4, LOOK_EVERY = 5

const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
const R = regions as unknown as Record<string, { palettes?: Record<string, unknown[]> }>
const palettes: Record<string, unknown[]> = { ...(R.default.palettes ?? {}), ...(R[index.region]?.palettes ?? {}) }
const STREETS = [null, { pavement: 4.5, main: true }, { pavement: null, main: false }, { alley: true },
  { pavement: 3, main: true, corner: { atStart: true, atEnd: false, paint: '#1f2a44', variant: 0.3 } },
  { pavement: 6, main: false, corner: { atStart: false, atEnd: true, paint: '#5a1f22', variant: 0.8 } }]
const ROLES = [{ front: true, face: true }, { front: false, face: true }, { front: false, face: false }, { front: true, face: false }]
const LOOKS = [{ palette: { wall: '#d9cbb0' } }, { dress: { parapet: 0.95 } }, { palette: { ground: '#24382d', trim: '#ffffff' } }]

const lines: string[] = []
let n = 0
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).sort()) {
  const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index)
  for (const b of t.buildings) {
    if (n >= MAX) break
    const k = n++
    const attic = k % ATTIC_EVERY === 1 && (b.levels ?? 0) >= 3
    const osm = attic
      ? { levels: Math.max(2, (b.levels ?? 4) - 1), stretch: false, height: (b.height ?? 15) - (b.roofHeight || 3), minHeight: b.minHeight, noShops: b.noShops, attic: true }
      : { levels: b.levels, height: b.height, minHeight: b.minHeight, stretch: b.stretch, noShops: b.noShops }
    const pal = b.palette ? [b.palette] : palettes[b.style]
    const look = k % LOOK_EVERY === 2 ? LOOKS[(k / LOOK_EVERY | 0) % LOOKS.length] : undefined
    const plan = planFacade(b.style as StyleId, b.id, osm, pal as never, look as never)
    const balcony: boolean[] = []
    for (let l = 0; l <= plan.levels + 1; l++) balcony.push(plan.hasBalconyAt(l))
    const ring = b.ring, m = ring.length / 2, walls = []
    for (let i = 0; i < m; i++) {
      const j = (i + 1) % m, len = Math.hypot(ring[j * 2] - ring[i * 2], ring[j * 2 + 1] - ring[i * 2 + 1])
      if (len < 0.4) continue
      const seed = b.id ^ (i * 0x9e3779b1), street = STREETS[(k + i) % STREETS.length], role = ROLES[(k + 2 * i) % ROLES.length]
      walls.push({ len, seed, street, role, out: planWall(plan, len, seed, street as never, role) })
    }
    lines.push(JSON.stringify({ style: b.style, seed: b.id, osm, palettes: pal ?? null, look: look ?? null, plan, balcony, walls }))
  }
  if (n >= MAX) break
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} buildings → ${OUT}`)
