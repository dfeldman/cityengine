/**
 * GOLDEN: runtime/geo/cemeteries.hpp <- src/render/cemeteries.ts (STYLES, proto meshes, plot(), One.layout()), run on every cemetery of
 * public/landmarks/<region>-cemeteries.json that has a tile file under the city.
 *
 *   npx vite-node runtime/golden/cemeteries.ts -- [city=montmartre-mini] [out=runtime/golden/out/cemeteries-<city>.jsonl] [full=1]
 *
 * cemeteries.ts is a MIRROR run from a patched copy (written next to the output, src/ untouched): the module's private `One` and `proto` are exported, and the
 * layout generator is drained directly (raise()/place() build Babylon meshes and are the caller's). The world is what game.ts hands the class, rebuilt from the tiles by
 * ONE rule that the C++ side (cemeteries::worldFor) shares: the edges of the tiles within the outline's box +/- 20 m, ascending tx then tz, each edge id once (first wins),
 * in tile order. `paved` is [] (game.ts reads pkg.areas, which a tile (v3) city leaves empty). Edge half-width and `row` as game.ts:1561.
 * Line 1: { protos:[{nv,ni,sums, mesh}] } (the 9 part meshes). Then per cemetery: { idx, name, osm, style, nways, nsegs, segSum, n, counts[9], sums:{x,z,h,sx,sy,sz,c}, first:[[p,x,z,h,sx,sy,sz,r,g,b]] , all? }.
 */
import { readFileSync, existsSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { Projection } from '../../src/city/geo.ts'
import { unpackPoints } from '../../src/city/package.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'montmartre-mini'), OUT = arg('out', `runtime/golden/out/cemeteries-${CITY}.jsonl`), FULL = arg('full', '0') === '1'
const root = resolve('.')
const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
const TILE = index.tile

let src = readFileSync('src/render/cemeteries.ts', 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
src += '\nexport { One, proto, PROTOS }\n'
const patched = resolve(dirname(OUT), 'cemeteries-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
const A: any = await import(patched)

const proj = new Projection(index.origin)
const cache = new Map<string, any>()
const warn = console.warn; console.warn = () => {}
const tileAt = (tx: number, tz: number): any => {
  const k = `${tx},${tz}`
  if (cache.has(k)) return cache.get(k)
  const f = `${dir}/${tx}_${tz}.json`
  const t = existsSync(f) ? adaptTile(JSON.parse(readFileSync(f, 'utf8')), index) : null
  cache.set(k, t)
  return t
}
const specs: any[] = JSON.parse(readFileSync(`public/landmarks/${index.region}-cemeteries.json`, 'utf8'))
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const lines: string[] = []

// the 9 part meshes
const pr: any[] = []
for (let p = 0; p < A.PROTOS.length; p++) {
  const m = A.proto(A.PROTOS[p]) as any
  pr.push({ nv: m.positions.length / 3, ni: m.indices.length, sums: { P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) },
    mesh: { P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices } })
}
lines.push(JSON.stringify({ protos: pr }))

let nDone = 0
for (let idx = 0; idx < specs.length; idx++) {
  const s = specs[idx]
  if (s.ring.length < 4) continue
  const pts = s.ring.map(([la, lo]: number[]) => proj.toLocal({ lat: la, lon: lo }))
  let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
  for (const p of pts) { x0 = Math.min(x0, p.x); x1 = Math.max(x1, p.x); z0 = Math.min(z0, p.z); z1 = Math.max(z1, p.z) }
  const ways: any[] = []
  const seen = new Set<number>()
  let have = 0
  for (let tx = Math.floor((x0 - 20) / TILE); tx <= Math.floor((x1 + 20) / TILE); tx++) {
    for (let tz = Math.floor((z0 - 20) / TILE); tz <= Math.floor((z1 + 20) / TILE); tz++) {
      const t = tileAt(tx, tz)
      if (!t) continue
      have++
      for (const e of t.edges) {
        if (seen.has(e.id)) continue
        seen.add(e.id)
        ways.push({ points: unpackPoints(e.points), half: e.width / 2 + (e.foot ? 0 : Math.max(0, e.walk ?? 0)), row: e.kind === 'footway' && !e.name && !e.crossing })
      }
    }
  }
  if (!have) continue
  const world = { toLocal: (la: number, lo: number) => proj.toLocal({ lat: la, lon: lo }), ground: () => 0, ways: () => ways, paved: () => [], version: () => 0 }
  const one: any = new A.One(s, world, null)
  const g = one.layout()
  let r = g.next()
  while (!r.done) r = g.next()
  const placed: any[] = r.value
  const counts = new Array(9).fill(0)
  const sums: any = { x: 0, z: 0, h: 0, sx: 0, sy: 0, sz: 0, c: 0 }
  placed.forEach((p, i) => {
    counts[p.p]++
    const w = (i % 97) + 1
    sums.x += p.x * w; sums.z += p.z * w; sums.h += p.h * w; sums.sx += p.sx * w; sums.sy += p.sy * w; sums.sz += p.sz * w
    sums.c += (p.c[0] + 2 * p.c[1] + 3 * p.c[2]) * w
  })
  const row = (p: any): number[] => [p.p, p.x, p.z, p.h, p.sx, p.sy, p.sz, p.c[0], p.c[1], p.c[2]]
  let segSum = 0
  for (const sg of one.segs as number[][]) segSum += sg[0] + sg[1] * 2 + sg[2] * 3 + sg[3] * 4 + sg[4] * 5 + sg[5] * 6
  const o: any = { idx, name: s.name, osm: s.osm, style: s.style, nways: ways.length, nsegs: one.segs.length, segSum, n: placed.length, counts, sums, first: placed.slice(0, 40).map(row) }
  if (FULL || placed.length <= 300) o.all = placed.map(row)
  lines.push(JSON.stringify(o))
  nDone++
}
console.warn = warn
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${nDone} cemeteries -> ${OUT}`)
