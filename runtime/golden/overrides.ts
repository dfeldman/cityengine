/**
 * GOLDEN for runtime/geo/ride/overrides.hpp: city/overrides.ts (RIDE_OVERRIDES) and what city/ridefile.ts `rideFor` hands `rideGraph` — closedTest, keepOut,
 * handWalks, the roundabouts/corridors in local metres, oneDeck, keep — captured from the real rideFor (its rideGraph call is swapped for a capture by
 * runtime/golden/overrides.vite.config.ts), on the map edges of a bake.
 *   npx vite-node -c runtime/golden/overrides.vite.config.ts runtime/golden/overrides.ts -- [cities=louvre-mini,...]
 * writes runtime/golden/out/overrides-<city>.jsonl. The ground is a fixed plane (the C++ test uses the same one): the hand walks' heights are Math.round(h*100)/100 of it.
 */
import { readFileSync, readdirSync, writeFileSync, statSync, mkdirSync } from 'node:fs'
import { adaptTile } from '../../src/map/adapt.ts'
import { mapEdges, rideFor } from '../../src/city/ridefile.ts'
import { RIDE_OVERRIDES } from '../../src/city/overrides.ts'
import type { Edge } from '../../src/city/graph.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITIES = arg('cities', 'louvre-mini,tuileries-mini,concorde-mini,fontenoy-mini,alma-mini,seine-centre-mini,sf-mini,sausalito-mini,paris-centre').split(',')
const SRC = ['src/city/overrides.ts', 'src/city/ridefile.ts', 'src/map/adapt.ts', 'bakery/lib/city-model/regions.json']
const mtimes = Object.fromEntries(SRC.map((f) => [f, new Date(statSync(f).mtimeMs).toISOString()]))
const ground = (x: number, z: number): number => 30 + x * 0.013 - z * 0.007
mkdirSync('runtime/golden/out', { recursive: true })
const g = globalThis as unknown as { __rideGraphCapture: (edges: Edge[], mode: string, opts: Record<string, unknown>) => unknown }
let cap: { edges: Edge[]; mode: string; opts: Record<string, unknown> } | null = null
g.__rideGraphCapture = (edges, mode, opts) => { cap = { edges, mode, opts }; return { edges: new Map(), nodes: new Map() } }
const flat = (e: Edge): number[] => e.points.flatMap((p) => [p.x, p.z])

for (const city of CITIES) {
  const dir = `public/cities/${city}/v3`
  const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
  const warn = console.warn
  console.warn = () => {}
  const seen = new Map<number, Edge>()
  for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).sort()) {
    const d = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index)
    for (const e of mapEdges(d.edges, { heightAt: ground })) if (!seen.has(e.id)) seen.set(e.id, e)
  }
  console.warn = warn
  const input = [...seen.values()]
  const warns: string[] = []
  console.warn = (...a: unknown[]) => { warns.push(String(a[0])) }
  cap = null
  rideFor(city, index.origin, input, 'bike', ground, index.region, undefined, index.roundabouts ?? [])
  console.warn = warn
  if (!cap) throw new Error('no capture')
  const { edges, opts } = cap as { edges: Edge[]; opts: Record<string, unknown> }
  const out: string[] = []
  const put = (o: unknown): void => { out.push(JSON.stringify(o)) }
  const outIds = new Set(edges.map((e) => e.id))
  const removed = input.filter((e) => !outIds.has(e.id)).map((e) => e.id)
  const changed: unknown[] = [], added: unknown[] = []
  for (const e of edges) {
    if (seen.get(e.id) === e) continue
    const rec = { id: e.id, a: e.a, b: e.b, points: flat(e), length: e.length, heights: e.heights ?? null, surface: e.surface ?? null, width: e.width ?? null, walk: e.walk ?? null,
      name: e.name ?? null, foot: !!e.foot, kind: e.kind ?? null, trail: !!(e as { trail?: boolean }).trail }
    ;(seen.has(e.id) ? changed : added).push(rec)
  }
  put({ k: 'meta', city, region: index.region ?? null, origin: index.origin, mtimes, input: input.length, found: index.roundabouts ?? [], table: RIDE_OVERRIDES })
  put({ k: 'removed', ids: removed })
  put({ k: 'changed', edges: changed })
  put({ k: 'added', edges: added, warns })
  put({ k: 'order', ids: edges.map((e) => e.id) })
  put({ k: 'opts', corridors: opts.corridors, roundabouts: opts.roundabouts, oneDeck: opts.oneDeck ?? false, keep: opts.keep, ground: typeof opts.ground, mode: cap!.mode })
  writeFileSync(`runtime/golden/out/overrides-${city}.jsonl`, out.join('\n') + '\n')
  console.log(`${city}: input ${input.length}, removed ${removed.length}, changed ${changed.length}, added ${added.length}, warns ${warns.length}, roundabouts ${(opts.roundabouts as unknown[]).length}, corridors ${(opts.corridors as unknown[]).length}, keep ${(opts.keep as unknown[]).length}`)
}
