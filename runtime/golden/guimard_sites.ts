/**
 * GOLDEN: runtime/geo/guimard_sites.hpp <- src/render/paris/guimard-sites.ts (GUIMARD_SITES, GUIMARD_EDICULES, guimardTest), run on the real source.
 *
 *   npx vite-node runtime/golden/guimard_sites.ts -- [city=paris-centre] [out=runtime/golden/out/guimard-sites-<city>.jsonl]
 *
 * One JSON object: { origin, nSites, nEdicules, sites:[[x,z]...] (every site projected), entrances:[[x,z,guimard,edicule]...] }: the city's own metro furniture points (every
 * tile) put through guimardTest at r=20 and the edicule test at r=8, plus a ring of probes round each site at 19.9 / 20.1 m (the square-then-circle edge).
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { Projection } from '../../src/city/geo.ts'
import { GUIMARD_EDICULES, GUIMARD_SITES, guimardTest } from '../../src/render/paris/guimard-sites.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'paris-centre'), OUT = arg('out', `runtime/golden/out/guimard-sites-${CITY}.jsonl`)
const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
const gp = new Projection(index.origin)
const toLocal = (lat: number, lon: number): { x: number; z: number } => gp.toLocal({ lat, lon })
const g = guimardTest(toLocal), e = guimardTest(toLocal, 8, GUIMARD_EDICULES)
const sites = GUIMARD_SITES.map(([la, lo]) => { const p = toLocal(la, lo); return [p.x, p.z] })
const entrances: number[][] = []
const warn = console.warn; console.warn = () => {}
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).sort()) {
  const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index)
  for (const m of t.furniture) if (m.kind === 'metro') entrances.push([m.x, m.z, g(m.x, m.z) ? 1 : 0, e(m.x, m.z) ? 1 : 0])
}
console.warn = warn
for (const [x, z] of sites) for (const r of [19.9, 20.1, 7.9, 8.1]) for (let k = 0; k < 8; k++) { const a = (k / 8) * Math.PI * 2 + 0.1, px = x + Math.sin(a) * r, pz = z + Math.cos(a) * r; entrances.push([px, pz, g(px, pz) ? 1 : 0, e(px, pz) ? 1 : 0]) }
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, JSON.stringify({ origin: index.origin, nSites: GUIMARD_SITES.length, nEdicules: GUIMARD_EDICULES.length, sites, entrances }) + '\n')
console.log(OUT, sites.length, 'sites', entrances.length, 'points', entrances.filter((q) => q[2]).length, 'guimard')
