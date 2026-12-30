/**
 * GOLDEN: city/terrain.ts Terrain (+ terrain-tweaks.ts prepareTweaks/applyTweaks, wall-ground.ts WallGround as terrain.walls,
 * geo.ts Projection) built as render/city.ts:2559 builds it — WITHOUT the grade/grass/cut hooks (city/grade.ts, ported later):
 *   new Terrain(index.terrain, tile); tweaks from region levelPlans+terrainTweaks; walls from index.quayWalls; addTile per tile.
 *
 *   npx vite-node runtime/golden/terrain.ts -- [city=cite-mini] [samples=20000] [out=runtime/golden/out/terrain-<city>.jsonl]
 *
 * Lines: {setup: {tile, tweaks: TerrainTweak[] (as prepared), nTiles}}, then {q: [x,z], h, raw, step, grass} per sample point
 * (a jittered grid over the bake box plus points on every edge), then {drape: positions-before, after, raw: after drapeRaw}
 * per 200 edges, then {profile: {points, heights, s}, out} for edges with heights.
 */
import { readFileSync, readdirSync, mkdirSync, openSync, writeSync, closeSync } from 'node:fs'
import { dirname } from 'node:path'
import { adaptIndex, adaptTile } from '../../src/map/adapt.ts'
import { Terrain, profileAt } from '../../src/city/terrain.ts'
import { WallGround, WG_ON } from '../../src/city/wall-ground.ts'
import { levelPlanTweaks, prepareTweaks } from '../../src/city/terrain-tweaks.ts'
import { Projection } from '../../src/city/geo.ts'
import { region } from '../../src/city/region.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), SAMPLES = +arg('samples', '20000'), OUT = arg('out', `runtime/golden/out/terrain-${CITY}.jsonl`)
/** tunables: how many edge points, drape cases and profile cases */
const EDGE_POINTS = 4000, DRAPE_CASES = 200, PROFILE_CASES = 2000

const dir = `public/cities/${CITY}/v3`
const raw = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
const pkg = adaptIndex(raw) as ReturnType<typeof adaptIndex> & { quayWalls?: never[] }
const reg = region(pkg.region)
const terrain = new Terrain(pkg.terrain as never, raw.tile)
if (pkg.origin) terrain.tweaks = prepareTweaks([...levelPlanTweaks(reg.levelPlans), ...(reg.terrainTweaks ?? [])], new Projection(pkg.origin), (x, z) => terrain.rawHeightAt(x, z))
if (WG_ON && pkg.quayWalls?.length) terrain.walls = new WallGround(pkg.quayWalls)
const warn = console.warn
console.warn = () => {}
const tiles = readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).sort().map((f) => JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')))
const edges: { points: number[]; heights?: number[] }[] = []
for (const m of tiles) {
  const t = adaptTile(m, raw)
  terrain.addTile(m.tx, m.ty, t.terrain)
  edges.push(...t.edges)
}
console.warn = warn

mkdirSync(dirname(OUT), { recursive: true })
const fd = openSync(OUT, 'w')
const put = (o: unknown): void => { writeSync(fd, JSON.stringify(o) + '\n') }
put({ setup: { tile: raw.tile, tweaks: terrain.tweaks ?? null, nTiles: tiles.length, quayWalls: pkg.quayWalls?.length ?? 0 } })
// deterministic jitter (a fixed LCG, so the C++ test reads the points, never regenerates them)
let s = 12345
const rnd = (): number => { s = (Math.imul(s, 1103515245) + 12345) >>> 0; return s / 4294967296 }
const xs = tiles.map((m) => m.tx), zs = tiles.map((m) => m.ty), T = raw.tile
const x0 = Math.min(...xs) * T, x1 = (Math.max(...xs) + 1) * T, z0 = Math.min(...zs) * T, z1 = (Math.max(...zs) + 1) * T
const sample = (x: number, z: number): void => put({ q: [x, z], h: terrain.heightAt(x, z), raw: terrain.rawHeightAt(x, z), step: terrain.stepAt(x, z), grass: terrain.grassHeightAt(x, z) })
for (let i = 0; i < SAMPLES; i++) sample(x0 + (x1 - x0) * rnd(), z0 + (z1 - z0) * rnd())
for (let i = 0; i < EDGE_POINTS && edges.length; i++) {
  const e = edges[Math.floor(rnd() * edges.length)], k = Math.floor(rnd() * (e.points.length / 2))
  sample(e.points[k * 2], e.points[k * 2 + 1])
}
for (let i = 0; i < DRAPE_CASES && edges.length; i++) {
  const e = edges[Math.floor(rnd() * edges.length)], pos: number[] = []
  for (let k = 0; k < e.points.length; k += 2) pos.push(e.points[k], rnd() * 2 - 1, e.points[k + 1])
  const a = pos.slice(), b = pos.slice()
  terrain.drape(a)
  terrain.drapeRaw(b)
  put({ drape: pos, after: a, raw: b })
}
const withH = edges.filter((e) => e.heights)
for (let i = 0; i < PROFILE_CASES && withH.length; i++) {
  const e = withH[Math.floor(rnd() * withH.length)]
  const pts: { x: number; z: number }[] = []
  for (let k = 0; k < e.points.length; k += 2) pts.push({ x: e.points[k], z: e.points[k + 1] })
  let len = 0
  for (let k = 1; k < pts.length; k++) len += Math.hypot(pts[k].x - pts[k - 1].x, pts[k].z - pts[k - 1].z)
  const at = rnd() * len * 1.1 - len * 0.05
  put({ profile: { points: pts, heights: e.heights, s: at }, out: profileAt(pts, e.heights, at) })
}
closeSync(fd)
console.log(`terrain golden → ${OUT} (${tiles.length} tiles, ${edges.length} edges, ${withH.length} with heights, walls ${pkg.quayWalls?.length ?? 0})`)
