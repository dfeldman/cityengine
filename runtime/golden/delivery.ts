/**
 * GOLDEN for runtime/geo/game/delivery.hpp + deliveries.hpp: the TS delivery game (src/game/delivery.ts, with game.ts's glue MIRRORed below: namedJunctions, streetPoint,
 * buildingsNear, builtAt, nameAt, kitchens, crossings, routeTo -> planRoute) driven through a sequence of jobs on a mini city: accept (autoAccept 12 s, the trainer mode of the platform),
 * "ride" to the pickup then the drop-off (the rider is teleported to the destination), a fragile spill every third pickup, the level rising every three deliveries.
 *   npx vite-node runtime/golden/delivery.ts -- [cities=cite-mini,sf-mini] [seed=7] [jobs=12]
 * writes runtime/golden/out/delivery-<city>-<k|b>.jsonl (k: with the city's kitchens, b: building-to-building jobs). The driver (MIRROR) is replicated in tests/delivery_test.cpp.
 * Math.random: unused (the Delivery takes its seed); heightAt is 0 on both sides (a building's baseY only when the map has none).
 */
import { readFileSync, writeFileSync, readdirSync, statSync, mkdirSync } from 'node:fs'
import { adaptTile } from '../../src/map/adapt.ts'
import { decodeRide, rideColumns, type RideSide } from '../../src/city/ridebin.ts'
import { addEdges, type CityGraph } from '../../src/city/graph.ts'
import { mapEdges } from '../../src/city/ridefile.ts'
import { Projection } from '../../src/city/geo.ts'
import { nearestOnGraph, planRoute } from '../../src/sim/route.ts'
import { Delivery, DEFAULTS, type Source, type Stop, type Job, type DeliveryEvent } from '../../src/game/delivery.ts'
import { BAY_CROSSINGS } from '../../src/city/sf/bridges.ts'
import SF_KITCHENS from '../data/cities/san-francisco/restaurants.json'
import PARIS_KITCHENS from '../data/cities/paris-centre/restaurants.json'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITIES = arg('cities', 'cite-mini,sf-mini').split(','), SEED = +arg('seed', '7'), JOBS = +arg('jobs', '12'), DT = 0.05
const SRC = ['src/game/delivery.ts', 'src/city/ridefile.ts', 'src/sim/route.ts', 'runtime/data/cities/san-francisco/restaurants.json', 'runtime/data/cities/paris-centre/restaurants.json']
const mtimes = Object.fromEntries(SRC.map((f) => [f, new Date(statSync(f).mtimeMs).toISOString()]))
const nz = (v: unknown): unknown => (v === undefined ? null : v)
mkdirSync('runtime/golden/out', { recursive: true })
const warn = console.warn; console.warn = () => {}

for (const city of CITIES) for (const kitchensOn of [true, false]) {
  const dir = `public/cities/${city}/v3`
  const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
  const TILE: number = index.tile
  // the tiles, in CityData::load's order (z outer, x inner)
  const files = readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).map((f) => { const [x, z] = f.slice(0, -5).split('_').map(Number); return { f, x, z } })
  files.sort((a, b) => a.z - b.z || a.x - b.x)
  const tiles = files.map(({ f }) => adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index))
  const graph: CityGraph = { nodes: new Map(), edges: new Map() }
  for (const t of tiles) addEdges(graph, mapEdges(t.edges.filter((e) => !graph.edges.has(e.id)), { heightAt: () => 0 }))
  const b = readFileSync(`${dir}/ride-bike.bin`)
  const rides = decodeRide(b.buffer.slice(b.byteOffset, b.byteOffset + b.byteLength) as ArrayBuffer, JSON.parse(readFileSync(`${dir}/ride-bike.side.json`, 'utf8')) as RideSide)
  const pr = new Projection(index.origin)

  // ---- game.ts glue (MIRROR of 2010-2145) ----
  const shorten = (n: string): string => n.replace(/\bStreet\b/, 'St').replace(/\bAvenue\b/, 'Ave').replace(/\bBoulevard\b/, 'Blvd').replace(/\bDrive\b/, 'Dr').replace(/\bPlace\b/, 'Pl').replace(/\bTerrace\b/, 'Ter')
  const junctionGrid = new Map<string, { x: number; z: number; name: string }[]>()
  for (const n of graph.nodes.values()) {
    const named: { name: string; w: number }[] = []
    for (const id of n.edges) {
      const e = graph.edges.get(id)
      if (!e || e.foot || !e.name) continue
      const nm = shorten(e.name)
      if (!named.some((q) => q.name === nm)) named.push({ name: nm, w: e.width })
    }
    if (named.length < 2) continue
    named.sort((a, b) => b.w - a.w)
    const k = `${Math.floor(n.at.x / 100)},${Math.floor(n.at.z / 100)}`
    const l = junctionGrid.get(k) ?? junctionGrid.set(k, []).get(k)!
    l.push({ x: n.at.x, z: n.at.z, name: `${named[0].name} & ${named[1].name}` })
  }
  const STREET_CELL = 50, STREET_REACH = 40
  type Seg = { ax: number; az: number; bx: number; bz: number }
  const segGrid = new Map<number, Seg[]>()
  const segCell = (cx: number, cz: number): number => (cx + 32768) * 65536 + (cz + 32768)
  for (const e of graph.edges.values()) {
    if (e.raised || e.tunnel) continue
    const p = e.points
    for (let k = 1; k < p.length; k++) {
      const g: Seg = { ax: p[k - 1].x, az: p[k - 1].z, bx: p[k].x, bz: p[k].z }
      for (let cx = Math.floor((Math.min(g.ax, g.bx) - STREET_REACH) / STREET_CELL); cx <= Math.floor((Math.max(g.ax, g.bx) + STREET_REACH) / STREET_CELL); cx++)
        for (let cz = Math.floor((Math.min(g.az, g.bz) - STREET_REACH) / STREET_CELL); cz <= Math.floor((Math.max(g.az, g.bz) + STREET_REACH) / STREET_CELL); cz++) {
          const c = segCell(cx, cz), l = segGrid.get(c)
          if (l) l.push(g); else segGrid.set(c, [g])
        }
    }
  }
  const segsNear = (x0: number, x1: number, z0: number, z1: number): Seg[][] => {
    const out: Seg[][] = []
    for (let cx = Math.floor(x0 / STREET_CELL); cx <= Math.floor(x1 / STREET_CELL); cx++)
      for (let cz = Math.floor(z0 / STREET_CELL); cz <= Math.floor(z1 / STREET_CELL); cz++) { const l = segGrid.get(segCell(cx, cz)); if (l) out.push(l) }
    return out
  }
  const streetPoint = (ring: number[]): { d: number; x: number; z: number } => {
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (let i = 0; i < ring.length; i += 2) { x0 = Math.min(x0, ring[i]); x1 = Math.max(x1, ring[i]); z0 = Math.min(z0, ring[i + 1]); z1 = Math.max(z1, ring[i + 1]) }
    const best = { d: Infinity, x: ring[0], z: ring[1] }
    const seen = new Set<Seg>()
    for (const l of segsNear(x0, x1, z0, z1)) for (const g of l) {
      if (seen.has(g)) continue
      seen.add(g)
      if (Math.min(g.ax, g.bx) > x1 + STREET_REACH || Math.max(g.ax, g.bx) < x0 - STREET_REACH || Math.min(g.az, g.bz) > z1 + STREET_REACH || Math.max(g.az, g.bz) < z0 - STREET_REACH) continue
      const dx = g.bx - g.ax, dz = g.bz - g.az, l2 = dx * dx + dz * dz || 1e-9
      for (let i = 0; i < ring.length; i += 2) {
        const t = Math.max(0, Math.min(1, ((ring[i] - g.ax) * dx + (ring[i + 1] - g.az) * dz) / l2))
        const d = Math.hypot(g.ax + dx * t - ring[i], g.az + dz * t - ring[i + 1])
        if (d < best.d) { best.d = d; best.x = g.ax + dx * t; best.z = g.az + dz * t }
      }
    }
    return best
  }
  const builtTiles = new Set<string>((index.tiles ?? []).filter((t: { buildings: number }) => t.buildings > 0).map((t: { tx: number; ty: number }) => `${t.tx},${t.ty}`))
  const kitchenList = index.region === 'san-francisco' ? SF_KITCHENS.restaurants : index.region === 'paris' ? PARIS_KITCHENS.restaurants : []
  const kitchens: Source[] = kitchensOn ? kitchenList.map((k) => ({ ...k, ...pr.toLocal({ lat: k.lat, lon: k.lon }) })) as Source[] : []
  const crossings = (index.region === 'san-francisco' ? BAY_CROSSINGS : []).map((c) => {
    const f = pr.toLocal({ lat: c.from.lat, lon: c.from.lon })
    return { name: c.name, chance: c.chance, from: { x: f.x, z: f.z, r: c.from.r }, places: c.places.map((p) => ({ name: p.name, ...pr.toLocal({ lat: p.lat, lon: p.lon }) })) }
  })
  const delivery = new Delivery({
    builtAt: (x, z) => builtTiles.has(`${Math.floor(x / TILE)},${Math.floor(z / TILE)}`),
    nameAt: (x, z) => {
      let best: { name: string; d: number } | null = null
      const rc = rideColumns(rides)
      for (let ei = 0; ei < rc.ids.length; ei++) {
        const d = Math.hypot(rc.px[rc.pOff[ei]] - x, rc.pz[rc.pOff[ei]] - z)
        if (d >= 250 || (best && d >= best.d)) continue
        const name = rides.edges.get(rc.ids[ei])?.name
        if (name) best = { name, d }
      }
      return best ? `${best.name}` : null
    },
    buildingsNear: (x, z, r) => {
      const out: { id: number; ring: number[]; height: number; baseY: number }[] = []
      for (const t of tiles) {
        for (const bb of t.buildings) {
          if ((bb.minHeight ?? 0) > 1 || bb.ring.length < 6) continue
          if (Math.hypot(bb.ring[0] - x, bb.ring[1] - z) > r + 60) continue
          out.push({ id: bb.id, ring: bb.ring, height: bb.height ?? (bb.levels ? bb.levels * 3.2 : 10), baseY: bb.baseY ?? 0 })
        }
      }
      return out
    },
    streetDistance: (ring) => streetPoint(ring).d,
    junctionNear: (x, z, reach) => {
      let best: { name: string; d: number } | null = null
      const cells = Math.ceil(reach / 100), cx = Math.floor(x / 100), cz = Math.floor(z / 100)
      for (let i = -cells; i <= cells; i++) for (let j = -cells; j <= cells; j++) {
        for (const q of junctionGrid.get(`${cx + i},${cz + j}`) ?? []) {
          const d = Math.hypot(q.x - x, q.z - z)
          if (d <= reach && (!best || d < best.d)) best = { name: q.name, d }
        }
      }
      return best
    },
  }, { crossings, autoAccept: 12, sources: kitchens }, SEED)
  const levelFor = (n: number): number => Math.min(DEFAULTS.levels.length, 1 + Math.floor(n / 3))
  delivery.level = levelFor(0)

  // ---- the driver (MIRROR; tests/delivery_test.cpp) ----
  const out: string[] = []
  const put = (o: unknown): void => { out.push(JSON.stringify(o)) }
  const stopJ = (s: Stop): unknown => ({ buildingId: s.buildingId, x: s.x, z: s.z, label: s.label, far: !!s.far, height: nz(s.height), baseY: nz(s.baseY), ring: s.ring })
  const jobJ = (j: Job): unknown => ({ id: j.id, pickup: stopJ(j.pickup), dropoff: stopJ(j.dropoff), metres: j.metres, source: nz(j.source?.id), item: nz(j.item?.name) })
  put({ k: 'meta', city, kitchens: kitchensOn, seed: SEED, jobs: JOBS, dt: DT, mtimes, buildings: tiles.reduce((n, t) => n + t.buildings.length, 0), mapEdges: graph.edges.size, mapNodes: graph.nodes.size,
    junctionCells: junctionGrid.size, sources: kitchens.length, crossings })
  let at = { x: rides.edges.get([...rides.edges.keys()][Math.floor(rides.edges.size / 2)])!.points[0].x, z: rides.edges.get([...rides.edges.keys()][Math.floor(rides.edges.size / 2)])!.points[0].z }
  let delivered = 0, finished = 0, pickups = 0, quiet = 0
  const routeTo = (s: Stop): unknown => {
    const p = streetPoint(s.ring)
    const dest = { x: p.x, z: p.z }
    const on = nearestOnGraph(rides, at)
    const route = on ? planRoute(rides, { edgeId: on.edgeId, s: on.s, reversed: false }, dest) : null
    const r = route ? { length: route.length, turnRound: !!route.turnRound, nodes: route.nodes, leave: [...route.leave.entries()].sort((a, b) => a[0] - b[0]), target: { edgeId: route.target.edgeId, s: route.target.s, at: { x: route.target.at.x, z: route.target.at.z } }, line: route.line.map((q) => ({ x: q.x, z: q.z })) } : null
    at = { x: dest.x, z: dest.z }   // the rider arrives
    return { dest, from: on ? { edgeId: on.edgeId, s: on.s } : null, route: r }
  }
  const handle = (evs: DeliveryEvent[], step: number): void => {
    for (const ev of evs) {
      quiet = 0
      const rec: Record<string, unknown> = { k: 'ev', step, kind: ev.kind, job: jobJ(ev.job), level: delivery.level }
      if (ev.kind === 'accepted') rec.go = routeTo(ev.job.pickup)
      else if (ev.kind === 'pickedUp') { rec.go = routeTo(ev.job.dropoff); pickups++ }
      else if (ev.kind === 'stopMoved') { if (ev.stop === 'dropoff' || delivery.phase === 'toPickup') rec.go = routeTo(ev.job[ev.stop]); rec.stop = ev.stop }
      else if (ev.kind === 'delivered') { delivered++; delivery.level = levelFor(delivered); rec.seconds = ev.seconds; rec.bumps = ev.bumps; rec.delivered = delivered; rec.levelAfter = delivery.level; finished++ }
      else if (ev.kind === 'spoiled') finished++
      put(rec)
      if (ev.kind === 'pickedUp' && pickups % 3 === 0) handle(delivery.collided(), step)
    }
  }
  for (let step = 0; step < 400000 && finished < JOBS; step++) {
    handle(delivery.update(DT, at), step)
    quiet++
    if (quiet > 600 && delivery.target) { at = { x: delivery.target.x, z: delivery.target.z }; quiet = 0 }   // a far stop never reached by the street point: ride to it
  }
  put({ k: 'end', level: delivery.level, delivered, finished })
  writeFileSync(`runtime/golden/out/delivery-${city}-${kitchensOn ? 'k' : 'b'}.jsonl`, out.join('\n') + '\n')
  console.log(`${city} kitchens=${kitchensOn}: ${out.length} lines, delivered ${delivered}, finished ${finished}, sources ${kitchens.length}`)
}
console.warn = warn
