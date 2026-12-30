/**
 * GOLDEN: city/grade.ts StreetGrade (and the terrain WITH its grade/grass/cut hooks, as render/city.ts:2559-2561 sets them)
 * plus city/carriageways.ts Carriageways queries (docs/archive/NATIVE-PORT-PLAN.md §3).
 *
 * Builder-level: every onSurface edge of every tile is filed (city.ts fileTileGrade, minus `onModelLevel`, which needs the
 * landmarks), in sorted tile order, first-seen edge id wins (each edge is in several tiles; add() is idempotent by id).
 * Then: per sample point {q, grade: at, cut, deck, grass(raw), h (graded terrain), hraw}; then `remove` on every 50th edge
 * and the samples again ({phase: 'removed'}). Carriageways is built from the edges of one tile neighbourhood at a time
 * (3×3 tiles, all edges, as city.ts kerbEdges roughly is) and queried: near, whyNoFurniture, toPavement, toRoadside,
 * onPavement, inside, onPaving.
 *
 *   npx vite-node runtime/golden/grade.ts -- [city=cite-mini] [samples=15000] [out=runtime/golden/out/grade-<city>.jsonl]
 */
import { readFileSync, readdirSync, mkdirSync, openSync, writeSync, closeSync } from 'node:fs'
import { dirname } from 'node:path'
import { adaptIndex, adaptTile } from '../../src/map/adapt.ts'
import { Terrain } from '../../src/city/terrain.ts'
import { WallGround, WG_ON } from '../../src/city/wall-ground.ts'
import { levelPlanTweaks, prepareTweaks } from '../../src/city/terrain-tweaks.ts'
import { Projection } from '../../src/city/geo.ts'
import { region } from '../../src/city/region.ts'
import { StreetGrade } from '../../src/city/grade.ts'
import { Carriageways } from '../../src/city/carriageways.ts'
import { onSurface, type PackedEdge } from '../../src/city/package.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), SAMPLES = +arg('samples', '15000'), OUT = arg('out', `runtime/golden/out/grade-${CITY}.jsonl`)
/** tunables */
const REMOVE_EVERY = 50, CW_HOODS = 40, CW_QUERIES = 150, EDGE_POINTS = 5000

const dir = `public/cities/${CITY}/v3`
const raw = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
const pkg = adaptIndex(raw) as ReturnType<typeof adaptIndex> & { quayWalls?: never[] }
const reg = region(pkg.region)
const terrain = new Terrain(pkg.terrain as never, raw.tile)
const grade = new StreetGrade()
terrain.grade = (x, z) => grade.at(x, z)
terrain.grass = (x, z, r) => grade.grassAt(x, z, r)
terrain.cut = (x, z) => grade.cutAt(x, z)
if (pkg.origin) terrain.tweaks = prepareTweaks([...levelPlanTweaks(reg.levelPlans), ...(reg.terrainTweaks ?? [])], new Projection(pkg.origin), (x, z) => terrain.rawHeightAt(x, z))
if (WG_ON && pkg.quayWalls?.length) terrain.walls = new WallGround(pkg.quayWalls)
const warn = console.warn
console.warn = () => {}
const files = readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).sort()
const tiles = files.map((f) => JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')))
const byTile = new Map<string, PackedEdge[]>()
const filed: PackedEdge[] = []
const seen = new Set<number>()
for (const m of tiles) {
  const t = adaptTile(m, raw)
  terrain.addTile(m.tx, m.ty, t.terrain)
  byTile.set(`${m.tx},${m.ty}`, t.edges)
  for (const e of t.edges) {
    if (!onSurface(e)) continue
    if (grade.add(e)) terrain.invalidateHeights()
    if (!seen.has(e.id)) { seen.add(e.id); filed.push(e) }
  }
}
console.warn = warn

mkdirSync(dirname(OUT), { recursive: true })
const fd = openSync(OUT, 'w')
const put = (o: unknown): void => { writeSync(fd, JSON.stringify(o) + '\n') }
// the filing order, so the C++ files the same edges in the same order (ids per tile, onSurface already applied)
put({ setup: { tiles: files, filedIds: filed.length } })
let s = 777
const rnd = (): number => { s = (Math.imul(s, 1103515245) + 12345) >>> 0; return s / 4294967296 }
const T = raw.tile, xs = tiles.map((m) => m.tx), zs = tiles.map((m) => m.ty)
const x0 = Math.min(...xs) * T, x1 = (Math.max(...xs) + 1) * T, z0 = Math.min(...zs) * T, z1 = (Math.max(...zs) + 1) * T
const pts: [number, number][] = []
for (let i = 0; i < SAMPLES; i++) pts.push([x0 + (x1 - x0) * rnd(), z0 + (z1 - z0) * rnd()])
for (let i = 0; i < EDGE_POINTS && filed.length; i++) {
  const e = filed[Math.floor(rnd() * filed.length)], k = Math.floor(rnd() * (e.points.length / 2 - 1))
  const f = rnd(), j = k + 1 < e.points.length / 2 ? k + 1 : k
  pts.push([e.points[k * 2] + (e.points[j * 2] - e.points[k * 2]) * f + (rnd() - 0.5) * 12, e.points[k * 2 + 1] + (e.points[j * 2 + 1] - e.points[k * 2 + 1]) * f + (rnd() - 0.5) * 12])
}
const sampleAll = (phase: string): void => {
  for (const [x, z] of pts) {
    const hraw = terrain.rawHeightAt(x, z)
    put({ phase, q: [x, z], grade: grade.at(x, z), cut: grade.cutAt(x, z), deck: grade.deckAt(x, z), grass: grade.grassAt(x, z, hraw), h: terrain.heightAt(x, z), hraw, gh: terrain.grassHeightAt(x, z) })
  }
}
sampleAll('filed')
const removed: number[] = []
filed.forEach((e, i) => { if (i % REMOVE_EVERY === 0) { removed.push(e.id); if (grade.remove(e.id)) terrain.invalidateHeights() } })
put({ removed })
sampleAll('removed')
// Carriageways over 3×3-tile neighbourhoods
const keys = [...byTile.keys()]
for (let h = 0; h < CW_HOODS && keys.length; h++) {
  const [cx, cz] = keys[Math.floor(rnd() * keys.length)].split(',').map(Number)
  const edges: PackedEdge[] = [], ids = new Set<number>(), hood: string[] = []
  for (let dx = -1; dx <= 1; dx++) for (let dz = -1; dz <= 1; dz++) {
    const k = `${cx + dx},${cz + dz}`
    if (!byTile.has(k)) continue
    hood.push(k)
    for (const e of byTile.get(k)!) if (!ids.has(e.id)) { ids.add(e.id); edges.push(e) }
  }
  const cw = new Carriageways(edges)
  const qs = []
  for (let i = 0; i < CW_QUERIES; i++) {
    let x: number, z: number
    if (i % 2 && edges.length) {
      const e = edges[Math.floor(rnd() * edges.length)], k = Math.floor(rnd() * (e.points.length / 2))
      x = e.points[k * 2] + (rnd() - 0.5) * 30; z = e.points[k * 2 + 1] + (rnd() - 0.5) * 30
    } else { x = (cx - 1 + rnd() * 3) * T; z = (cz - 1 + rnd() * 3) * T }
    qs.push({ q: [x, z], near: cw.near(x, z), why: cw.whyNoFurniture(x, z), why8: cw.whyNoFurniture(x, z, 8), pav: cw.toPavement(x, z), side: cw.toRoadside(x, z),
      onPav: cw.onPavement(x, z), inside: cw.inside(x, z), inside0: cw.inside(x, z, 0), paving: cw.onPaving(x, z) })
  }
  put({ cw: { hood, ids: edges.map((e) => e.id) }, qs })
}
closeSync(fd)
console.log(`grade golden → ${OUT} (${filed.length} filed edges, ${pts.length} points, ${removed.length} removed)`)
