/** Ways nobody mapped and we drew, in the frame of a landmark's model or between two nodes, as ways of OSM the bake takes in with the rest. */
import { existsSync, readFileSync, readdirSync } from 'node:fs'
import { resolve } from 'node:path'
import { placement, toWorld } from '../city-model/streets/bridge-decks.ts'
import { Projection } from '../city-model/geo.ts'
import type { Entry } from './bridge-models.ts'
import type { OsmWay } from './osm-answers.ts'
import { ROOT } from './root.ts'

/** Ways to draw (`fixes/authored-ways.json` of a city), by the model whose frame they are drawn in, and the motorway ramps the bike may use, by their end nodes. */
export interface AuthoredWays { groups: { model: string | null; ways: AuthoredWay[] }[]; ridden: [number, number][] }
export interface AuthoredWay {
  name: string
  kind: string
  /** a deck's OSM layer */
  layer?: number
  /** laid on the terrain like any path; otherwise it keeps its own height */
  ground?: boolean
  a: AuthoredEnd
  b: AuthoredEnd
  /** metres in the model's frame */
  points: { x: number; z: number; y: number }[]
}
/** a node of OSM; the nearest way of a kind and layer; or shared with the other ends within half a metre */
type AuthoredEnd = { node: number } | { onto: { kind: string; layer: number } } | { free: true }

function placementOf(region: string, procedural: string, origin: { lat: number; lon: number }): ReturnType<typeof placement> | null {
  const dir = resolve(ROOT, 'public', 'landmarks', region)
  if (!existsSync(dir)) return null
  for (const f of readdirSync(dir).filter((n) => n.endsWith('.json')).sort()) {
    const list = JSON.parse(readFileSync(resolve(dir, f), 'utf8')) as Entry[] | { entries?: Entry[] }
    const e = (Array.isArray(list) ? list : list.entries ?? []).find((x) => x.procedural === procedural)
    if (e && e.lat !== undefined && e.lon !== undefined) return placement({ ...e, lat: e.lat, lon: e.lon }, new Projection(origin))
  }
  return null
}

/**
 * The region's AUTHORED ways (lib/city-model/streets/bridges-sf.ts `BAY_BIKEWAY`) as OSM ways the bake takes in with the rest, and
 * the height of each of their nodes (local metres). An end that names an OSM node is that node; one that names a
 * kind of way and a layer is the nearest node of such a way to it; a free end is shared with whichever other
 * authored way ends within half a metre. The geometry is snapped onto the nodes it joins.
 */
export function authoredWays(spec: AuthoredWays | undefined, region: string, origin: { lat: number; lon: number }, osm: OsmWay[],
  box?: { x0: number; x1: number; z0: number; z1: number }): { ways: OsmWay[]; y: Map<number, number> } {
  const y = new Map<number, number>()
  if (!spec) return { ways: [], y }
  const proj = new Projection(origin)
  // every OSM node's place
  const nodeAt = new Map<number, { lat: number; lon: number }>()
  for (const w of osm) w.nodes.forEach((n, i) => { if (w.geometry?.[i]) nodeAt.set(n, w.geometry[i]) })
  /*
   * The area this bake covers, from the OSM it was given. A region's authored ways are drawn for the whole region;
   * a bake of part of it (a test area such as sausalito-mini) leaves out the ones that are not inside it, instead
   * of failing to find the bridge deck they join (the bake crashed on exactly that, 2026-10-14).
   */
  // (the bake's own box where it says — the OSM a test area is given can carry a way that runs far outside it, and the
  //  box of every node then took in the whole city: jtg-mini, 450 m round a garden, reached Salesforce
  //  Park and crashed on its gondola's end, 2026-10-26)
  let { x0, x1, z0, z1 } = box ?? { x0: Infinity, x1: -Infinity, z0: Infinity, z1: -Infinity }
  if (!box) for (const at of nodeAt.values()) {
    const q = proj.toLocal(at)
    x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z)
  }
  const inside = (q: { x: number; z: number }): boolean => q.x >= x0 && q.x <= x1 && q.z >= z0 && q.z <= z1
  /*
   * The nearest point ON a way of this kind and layer — and a node put in the way there. OSM maps the Bay Bridge's
   * three-kilometre spans with three nodes each (the bake densifies them later), so there is no junction to join
   * a way onto in the middle of a span: one is made, in the OSM way itself, before the bake splits ways at junctions.
   */
  let made = -810_000_000
  const nearestOn = (kind: string, layer: number, p: { x: number; z: number }): number | null => {
    let best: { w: OsmWay; i: number; t: number; d: number } | null = null
    for (const w of osm) {
      if (w.tags.highway !== kind || Number(w.tags.layer ?? 0) !== layer || !w.geometry) continue
      for (let i = 1; i < w.geometry.length; i++) {
        const a = proj.toLocal(w.geometry[i - 1]), b = proj.toLocal(w.geometry[i])
        const dx = b.x - a.x, dz = b.z - a.z
        const t = Math.max(0, Math.min(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / (dx * dx + dz * dz || 1e-9)))
        const d = Math.hypot(a.x + dx * t - p.x, a.z + dz * t - p.z)
        if (d < 40 && (!best || d < best.d)) best = { w, i, t, d }
      }
    }
    if (!best) return null
    const { w, i, t } = best
    // an existing node close by will do
    if (t < 0.01) return w.nodes[i - 1]
    if (t > 0.99) return w.nodes[i]
    const a = proj.toLocal(w.geometry[i - 1]), b = proj.toLocal(w.geometry[i])
    const id = made--
    const at = proj.toLatLon({ x: a.x + (b.x - a.x) * t, z: a.z + (b.z - a.z) * t })
    w.nodes.splice(i, 0, id)
    w.geometry.splice(i, 0, at)
    nodeAt.set(id, at)
    return id
  }
  const betweenNodes = (w: AuthoredWay): { x: number; z: number; y: number }[] | null => {
    const at = [w.a, w.b].map((e) => ('node' in e ? nodeAt.get(e.node) : undefined))
    return at[0] && at[1] ? at.map((q) => ({ ...proj.toLocal(q!), y: 0 })) : null
  }
  let next = -800_000_000
  const free = new Map<string, number>()
  const out: OsmWay[] = []
  let k = 0
  for (const group of spec.groups) {
  // (a group with no model joins two OSM nodes straight: its geometry is theirs)
  const pl = group.model ? placementOf(region, group.model, origin) : null
  if (group.model && !pl) continue
  for (const w of group.ways) {
    const world = pl ? w.points.map((q) => ({ ...toWorld(pl, q), y: pl.baseY + q.y * pl.scale })) : betweenNodes(w)
    if (!world) {
      console.log(`  authored way ${w.name}: its nodes are not in this bake, left out`)
      continue
    }
    if (!world.every(inside)) {
      console.log(`  authored way ${w.name}: outside this bake, left out`)
      continue
    }
    const end = (e: AuthoredEnd, q: { x: number; z: number }): number => {
      if ('node' in e) return e.node
      if ('onto' in e) {
        const n = nearestOn(e.onto.kind, e.onto.layer, q)
        if (n === null) throw new Error(`authored way ${w.name} #${k}: no ${e.onto.kind} on layer ${e.onto.layer} within 40 m of its end (${q.x.toFixed(0)}, ${q.z.toFixed(0)})`)
        return n
      }
      const key = `${Math.round(q.x * 2)},${Math.round(q.z * 2)}`
      let n = free.get(key)
      if (n === undefined) { n = next--; free.set(key, n) }
      return n
    }
    const nodes = world.map(() => next--)
    nodes[0] = end(w.a, world[0])
    nodes[nodes.length - 1] = end(w.b, world[world.length - 1])
    const geometry = world.map((q, i) => nodeAt.get(nodes[i]) ?? proj.toLatLon(q))
    if (!w.ground) nodes.forEach((n, i) => y.set(n, Math.round(world[i].y * 100) / 100))
    // (a `ground` way is tagged like any OSM path: the bake grades it over the terrain, and nothing holds its heights)
    const tags: Record<string, string> = w.ground
      ? { highway: w.kind, name: w.name, width: '3', bicycle: 'designated', surface: 'asphalt' }
      : { highway: w.kind, name: w.name, bridge: 'yes', layer: String(w.layer ?? 1), width: '4', bicycle: 'designated', 'sr:authored': 'yes' }
    out.push({ type: 'way', id: -(700_000_000 + k), nodes, geometry, tags } as OsmWay)
    k++
  }
  }
  return { ways: out, y }
}
