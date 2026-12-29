/**
 * Makes the finer ground of the quays, and the function that later finds their walls on the finished ground. Adds tiles with fine
 * ground.
 *
 * Takes: proj, streetRegion, kept, boatWays, buildings, areas, fx0, fz0, fcols, frows, inRing, wetIndex, fineGround, datumRaw,
 *   blockTiles, fineTiles.
 * Leaves: quayDetail, lowKeys, quayNodeKey, quayWallsOf.
 */
import { type QuayWall, unpackPoints } from '../../../../src/city/package.ts'
import { TILE } from '../../../../src/city/tiles.ts'
import { waterLookup } from '../../../../src/render/watermask.ts'
import { sampleGridF } from '../relief.ts'
import { area } from '../rings.ts'
import { FINE_STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec } = given
  // the quays' detail ground (below, by the GroundModel): its post spacing — 4, the fine grid's own (1 m shipped 367 tiles at 16x the posts for the same profile, 2026-11-06); (0 = off), how far from the water a quay street counts, the survey fetch
  const QD_STEP = 4, QD_REACH = 60, QD_PX = 1024, QD_DECK_PAD = 1.5,
    QD_BOAT_PAD = 1, QD_WATER_EPS = 0.4, QD_UNDER = 0.6, QD_RIVER_AREA = 8000, QD_HOUSE_PAD = 1,
    QD_BAND = 45, QD_FADE = 10
  // QD_MODE=fake: no 1 m survey; an artificial lower quay along OSM's lower roads, a wall elsewhere (owner, 2026-11-06)
  // the quay walls (render/quays.ts): the shelf runs LQ_UNDER_WALL under the wall's cap; a wall where the high side stands QW_MIN_DROP
// over the low, its top read QW_TOP_AT out, its cap reaching (at most QW_CAP_MAX) to where the ground is within QW_CAP_EPS of the top
  const LQ_UNDER_WALL = 4, QW_MIN_DROP = 1.2, QW_TOP_AT = 9, QW_CAP_MAX = 6, QW_CAP_EPS = 0.25, QW_PIECE = 4, QW_SEEK = 40, QW_DUP = 2, QW_SPILL_MAX = 5, QW_SPILL_EPS = 0.1, QW_SMOOTH = 3, QW_TOP_FIND = 25
  /** a wall whose ground QW_NEAR_AT behind it is this far under the street beyond tops out at that ground (a shelf's river edge) */
  const QW_NEAR_AT = 3, QW_STREET_GAP = 2
  const QD_FAKE = true, LQ_H = 2.1, LQ_MARGIN = 3, LQ_FIND = 40, LQ_RAMP = 0.08, LQ_LOW_MAX = 4.5, LQ_DROP = 2.5, LQ_DROP_R = 25, LQ_UPPER_R = 60
  const LQ_NEAR = 30
  /*
   * THE QUAYS AT THE SURVEY'S OWN RESOLUTION (owner, 2026-11-05: "the quays probably ARE on lidar, but we smooth the lidar data …
   * we could use finer grained lidar near the river"). At 4 m posts a quay's wall is a grass bank a cell or two wide, the lower
   * quay's level reaches up under the parapet, and walkers on the pavement go down it. Every tile with a `Quai ` street within
   * QD_REACH m of the water ships the bare-earth lidar at QD_STEP m, fetched at QD_PX pixels a 0.01° tile (≈0.7–1.1 m). Not in
   * the water: the survey interpolates across the river, and the fine ground (lowered under it) stands there.
   */
  s.quayDetail = undefined
  // the quays' walls as lines, from the ground as finally shipped (below, at the package)
  // the lower quays' segment ends (nodeKey), found from the ground in the quay detail: the bridgehead plates leave them and their ramps alone
  s.lowKeys = new Set<string>()
  s.quayNodeKey = (q: { x: number; z: number }) => `${Math.round(q.x * 2)},${Math.round(q.z * 2)}`
  s.quayWallsOf = null
  if (spec.region === 'paris' && QD_STEP > 0) {
    const blocks = new Set(s.blockTiles.map(([tx, tz]) => `${tx},${tz}`))
    const tiles = new Set<string>()
    // the river only (owner: "we're shipping 1m ground for things like ponds"): a river body of QD_RIVER_AREA m² or more, as
    // the river's level is set further down; not a pond, a lake or a canal
    // (its own lookup: `wetIndex` answers a level, not which body)
    const riverBodies = s.areas.filter((a) => a.kind === 'water' && a.river && Math.abs(area(unpackPoints(a.ring))) >= QD_RIVER_AREA)
    const riverIndex = waterLookup(riverBodies.map((w) => {
      const ring = unpackPoints(w.ring)
      let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
      for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
      return { ring, holes: (w.holes ?? []).map(unpackPoints), x0, x1, z0, z1, level: 0 }
    }))
    const inRiver = (x: number, z: number): boolean => riverIndex(x, z) !== null
    for (const e of s.kept) {
      if (!e.name || !/^(Quai |Port |Voie Georges)/.test(e.name) || e.bridge || e.tunnel) continue
      for (const q of unpackPoints(e.points)) {
        let wet = false
        for (const [dx, dz] of [[QD_REACH, 0], [-QD_REACH, 0], [0, QD_REACH], [0, -QD_REACH], [0, 0]]) { if (inRiver(q.x + dx, q.z + dz)) wet = true }
        if (!wet) continue
        for (const [dx, dz] of [[0, 0], [QD_REACH, 0], [-QD_REACH, 0], [0, QD_REACH], [0, -QD_REACH]]) {
          const k = `${Math.floor((q.x + dx) / TILE)},${Math.floor((q.z + dz) / TILE)}`
          if (blocks.has(k)) { s.fineTiles.add(k); tiles.add(k) }
        }
      }
    }
    // fetched tile by tile: only the survey tiles under the quays, not the whole city's at 16x the pixels
    const { ignLidar } = await import('../../../../tools/ign-lidar.ts')
    const by = new Map<string, (lat: number, lon: number) => number | null>()
    let surveyed = 0
    for (const k of QD_FAKE ? [] : tiles) {
      const [tx, tz] = k.split(',').map(Number)
      const a = s.proj.toLatLon({ x: tx * TILE - 2, z: tz * TILE - 2 }), b = s.proj.toLatLon({ x: (tx + 1) * TILE + 2, z: (tz + 1) * TILE + 2 })
      const l = await ignLidar({ south: Math.min(a.lat, b.lat), north: Math.max(a.lat, b.lat), west: Math.min(a.lon, b.lon), east: Math.max(a.lon, b.lon) }, QD_PX)
      by.set(k, l.at)
      surveyed += l.tiles
    }
    // the survey reads true metres (IGN69); the ground here is already in the datum frame, `datumRaw` under them
    const raw = (x: number, z: number): number | null => {
      const at = by.get(`${Math.floor(x / TILE)},${Math.floor(z / TILE)}`) ?? by.get(`${Math.floor((x - 1) / TILE)},${Math.floor((z - 1) / TILE)}`)
      if (!at) return null
      const ll = s.proj.toLatLon({ x, z })
      const v = at(ll.lat, ll.lon)
      return v === null ? null : v - s.datumRaw
    }
    /*
     * …but not a bridge's deck (owner, 2026-11-06): at 1 m the survey keeps the Pont du Carrousel's deck where the lower quay runs
     * under it, 35 m over a 29 m quay, and the bridge would stand on "ground" that is itself the bridge. In a bridge's corridor
     * the ground is the mean of the survey just outside it either side, across the bridge (along the river): the lower quay
     * under the arch, the street at the bridge's head.
     */
    const decks = s.kept.filter((b) => b.bridge && !b.tunnel).map((b) => {
      const p = unpackPoints(b.points), r = b.width / 2 + (b.foot ? 0.5 : b.walk) + QD_DECK_PAD
      return { p, r, x0: Math.min(...p.map((q) => q.x)) - r, x1: Math.max(...p.map((q) => q.x)) + r, z0: Math.min(...p.map((q) => q.z)) - r, z1: Math.max(...p.map((q) => q.z)) + r }
    })
    const underDeck = (x: number, z: number): { ux: number; uz: number; r: number; d: number } | null => {
      for (const { p, r, x0, x1, z0, z1 } of decks) if (x >= x0 && x <= x1 && z >= z0 && z <= z1) for (let i = 1; i < p.length; i++) {
        const a = p[i - 1], b = p[i], dx = b.x - a.x, dz = b.z - a.z, L = Math.hypot(dx, dz) || 1
        const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (L * L)))
        const ox = x - (a.x + dx * t), oz = z - (a.z + dz * t)
        const d = Math.hypot(ox, oz)
        if (d < r && t > 0 && t < 1) return { ux: -dz / L, uz: dx / L, r, d: ox * (-dz / L) + oz * (dx / L) }
      }
      return null
    }
    /*
     * …nor a boat, nor the waterline (owner, 2026-11-06: "if things aren't aligned exactly with the map … they'll cause steep bumps").
     * The river's outline is often traced round the péniches, and the survey under one is the water's surface: at the drawn
     * water's own level it fights the plane, and an outline a metre off makes a ridge. Within QD_BOAT_PAD of a boat, and
     * wherever the survey is within QD_WATER_EPS of the river's level, the ground goes QD_UNDER under the water.
     */
    const river = s.streetRegion.riverLevel !== undefined ? s.streetRegion.riverLevel - s.datumRaw : null
    const hulls = s.boatWays.map((w) => {
      const r = w.geometry.slice(0, -1).map((g) => s.proj.toLocal(g))
      return { r, x0: Math.min(...r.map((q) => q.x)) - QD_BOAT_PAD, x1: Math.max(...r.map((q) => q.x)) + QD_BOAT_PAD, z0: Math.min(...r.map((q) => q.z)) - QD_BOAT_PAD, z1: Math.max(...r.map((q) => q.z)) + QD_BOAT_PAD }
    })
    const nearHull = (x: number, z: number): boolean => hulls.some((h) => {
      if (x < h.x0 || x > h.x1 || z < h.z0 || z > h.z1) return false
      let o = false
      for (let i = 0, j = h.r.length - 1; i < h.r.length; j = i++) {
        const a = h.r[i], b = h.r[j]
        if ((a.z > z) !== (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) o = !o
        const dx = b.x - a.x, dz = b.z - a.z, t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1)))
        if (Math.hypot(a.x + dx * t - x, a.z + dz * t - z) < QD_BOAT_PAD) return true
      }
      return o
    })
    const sink = (v: number | null): number | null => (v === null || river === null ? v : v <= river + QD_WATER_EPS ? Math.min(v, river - QD_UNDER) : v)
    /*
     * …nor a building the survey kept (owner: "the 1m ground will in fact contain some buildings"): the 4 m ground has been opened and
     * its building bumps taken out (above); the 1 m survey has not. Inside a footprint and QD_HOUSE_PAD round it, the fine ground stands.
     */
    const HB = 50
    const houses = new Map<string, number[][]>()
    for (const b of s.buildings) {
      const r = b.ring
      let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
      for (let i = 0; i < r.length; i += 2) { x0 = Math.min(x0, r[i]); x1 = Math.max(x1, r[i]); z0 = Math.min(z0, r[i + 1]); z1 = Math.max(z1, r[i + 1]) }
      for (let cx = Math.floor((x0 - QD_HOUSE_PAD) / HB); cx <= Math.floor((x1 + QD_HOUSE_PAD) / HB); cx++)
        for (let cz = Math.floor((z0 - QD_HOUSE_PAD) / HB); cz <= Math.floor((z1 + QD_HOUSE_PAD) / HB); cz++) {
          const k = `${cx},${cz}`
          if (!tiles.has(`${Math.floor(cx * HB / TILE)},${Math.floor(cz * HB / TILE)}`)) continue
          ;(houses.get(k) ?? houses.set(k, []).get(k)!).push(r)
        }
    }
    const inHouse = (x: number, z: number): boolean => {
      for (const r of houses.get(`${Math.floor(x / HB)},${Math.floor(z / HB)}`) ?? []) {
        if (s.inRing(r, x, z)) return true
        for (let q = 0, j = r.length - 2; q < r.length; j = q, q += 2) {
          const ax = r[j], az = r[j + 1], dx = r[q] - ax, dz = r[q + 1] - az
          const t = Math.max(0, Math.min(1, ((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz || 1)))
          if (Math.hypot(ax + dx * t - x, az + dz * t - z) < QD_HOUSE_PAD) return true
        }
      }
      return false
    }
    /*
     * …and only near the river (owner: "only use 1m ground on the seine … places it's needed, not whole tiles"): within QD_BAND m of
     * the river's water, eased into the fine ground over its last QD_FADE m. A tile stores one spacing, so a quay tile ships 1 m
     * posts throughout, but away from the bank they carry the fine ground's own surface. The distance is a chamfer over the
     * fine grid's cells, from the river's.
     */
    const riverDist = new Float32Array(s.fcols * s.frows).fill(Infinity)
    {
      const queue: number[] = []
      for (const k of tiles) {
        const [tx, tz] = k.split(',').map(Number)
        const c0 = Math.max(0, Math.floor((tx * TILE - QD_BAND - s.fx0) / FINE_STEP)), c1 = Math.min(s.fcols - 1, Math.ceil(((tx + 1) * TILE + QD_BAND - s.fx0) / FINE_STEP))
        const r0 = Math.max(0, Math.floor((tz * TILE - QD_BAND - s.fz0) / FINE_STEP)), r1 = Math.min(s.frows - 1, Math.ceil(((tz + 1) * TILE + QD_BAND - s.fz0) / FINE_STEP))
        for (let r = r0; r <= r1; r++) for (let c = c0; c <= c1; c++) {
          const i = r * s.fcols + c
          if (riverDist[i] === 0) continue
          if (inRiver(s.fx0 + c * FINE_STEP, s.fz0 + r * FINE_STEP)) { riverDist[i] = 0; queue.push(i) }
        }
      }
      // Dijkstra-ish on 8 neighbours, out to the band only
      for (let h = 0; h < queue.length; h++) {
        const i = queue[h], r = Math.floor(i / s.fcols), c = i - r * s.fcols, d0 = riverDist[i]
        for (const [dc, dr, w] of [[1, 0, 1], [-1, 0, 1], [0, 1, 1], [0, -1, 1], [1, 1, 1.414], [1, -1, 1.414], [-1, 1, 1.414], [-1, -1, 1.414]]) {
          const cc = c + dc, rr = r + dr
          if (cc < 0 || rr < 0 || cc >= s.fcols || rr >= s.frows) continue
          const j = rr * s.fcols + cc, d = d0 + w * FINE_STEP
          if (d < riverDist[j] && d <= QD_BAND + FINE_STEP) { riverDist[j] = d; queue.push(j) }
        }
      }
    }
    const distAt = (x: number, z: number): number => riverDist[Math.min(s.frows - 1, Math.max(0, Math.round((z - s.fz0) / FINE_STEP))) * s.fcols + Math.min(s.fcols - 1, Math.max(0, Math.round((x - s.fx0) / FINE_STEP)))]
    const fineAt = (x: number, z: number): number => sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, x, z)
    const lidarAt = (x: number, z: number): number | null => {
      if (s.wetIndex(x, z) !== null) return null
      if (inHouse(x, z)) return null
      if (river !== null && nearHull(x, z)) return river - QD_UNDER
      const u = underDeck(x, z)
      if (!u) return sink(raw(x, z))
      const a = raw(x + u.ux * (u.r - u.d + 1), z + u.uz * (u.r - u.d + 1))
      const b = raw(x - u.ux * (u.r + u.d + 1), z - u.uz * (u.r + u.d + 1))
      if (a === null || b === null) return sink(a ?? b)
      // weighted by nearness, so the ground under the deck runs straight from one side to the other
      const wa = (u.r + u.d + 1) / (2 * u.r + 2)
      return sink(a * wa + b * (1 - wa))
    }
    /*
     * THE FAKE QUAY. Lower roads (Port …, Voie Georges Pompidou) carry a level: LQ_H over the river, rising at LQ_RAMP to the
     * street where a way joins one that is not a lower road (owner: "the lower quay rises up a hill and merges with the upper",
     * 48.862884, 2.300680). Between such a road's landward edge (+LQ_MARGIN) and the water the ground is that level; elsewhere
     * between a Quai street and the water it is held up to the street's level, a wall straight into the river.
     */
    type Seg = { ax: number; az: number; bx: number; bz: number; la: number; lb: number; hw: number }
    const segBuckets = (segs: Seg[]) => {
      const m = new Map<string, Seg[]>(), C = 50
      for (const g of segs) for (let cx = Math.floor((Math.min(g.ax, g.bx) - LQ_FIND) / C); cx <= Math.floor((Math.max(g.ax, g.bx) + LQ_FIND) / C); cx++)
        for (let cz = Math.floor((Math.min(g.az, g.bz) - LQ_FIND) / C); cz <= Math.floor((Math.max(g.az, g.bz) + LQ_FIND) / C); cz++) { const k = `${cx},${cz}`; (m.get(k) ?? m.set(k, []).get(k)!).push(g) }
      return (x: number, z: number) => {
        let best: { d: number; px: number; pz: number; l: number; hw: number } | null = null
        for (const g of m.get(`${Math.floor(x / C)},${Math.floor(z / C)}`) ?? []) {
          const dx = g.bx - g.ax, dz = g.bz - g.az, t = Math.max(0, Math.min(1, ((x - g.ax) * dx + (z - g.az) * dz) / (dx * dx + dz * dz || 1)))
          const px = g.ax + dx * t, pz = g.az + dz * t, d = Math.hypot(x - px, z - pz)
          if (d <= LQ_FIND && (!best || d < best.d)) best = { d, px, pz, l: g.la + (g.lb - g.la) * t, hw: g.hw }
        }
        return best
      }
    }
    const fineAt0 = (x: number, z: number): number => sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, x, z)
    const nodeKey = s.quayNodeKey
    /*
     * Which pieces are low: names can't say (upper and lower roads are both "Quai …"; Port de la Concorde is a road, then
     * footways under other names, then a road), so it is decided per SEGMENT, by the 4 m ground: any way, road or footway,
     * not a bridge or tunnel, within LQ_NEAR of the river whose segment's middle is under LQ_LOW_MAX over the water (or is
     * tagged layer < 0). The 4 m ground smears the shelf but its middle still reads metres under the street.
     */
    const shelfY = river === null ? 0 : river + LQ_H
    type RS = { a: { x: number; z: number }; b: { x: number; z: number }; hw: number; name?: string }
    const lowSegs: RS[] = [], cand: RS[] = [], otherNodes = new Set<string>()
    const nearRiver = (x: number, z: number): boolean => [[0, 0], [LQ_NEAR, 0], [-LQ_NEAR, 0], [0, LQ_NEAR], [0, -LQ_NEAR]].some(([dx, dz]) => inRiver(x + dx, z + dz))
    for (const e of s.kept) {
      if (e.tunnel) continue
      const p = unpackPoints(e.points), hw = e.width / 2 + (e.foot ? 0 : e.walk)
      for (let i = 1; i < p.length; i++) {
        const mx = (p[i - 1].x + p[i].x) / 2, mz = (p[i - 1].z + p[i].z) / 2
        const g0 = fineAt0(mx, mz)
        // …with a real drop beside it: ground LQ_DROP higher within LQ_DROP_R (not a low town by the river, Île Seguin, Issy)
        const drop = () => { let m = -Infinity; for (let k = 0; k < 8; k++) m = Math.max(m, fineAt0(mx + Math.cos(k * Math.PI / 4) * LQ_DROP_R, mz + Math.sin(k * Math.PI / 4) * LQ_DROP_R)); return m - g0 >= LQ_DROP }
        const low = !e.bridge && river !== null && nearRiver(mx, mz) && ((e.layer ?? 0) < 0 || g0 < river + LQ_LOW_MAX) && drop()
        if (low) cand.push({ a: p[i - 1], b: p[i], hw, name: e.name }); else { otherNodes.add(nodeKey(p[i - 1])); otherNodes.add(nodeKey(p[i])) }
      }
    }
    /*
     * …and only below an upper quay the region lists (owner: "enumerate all the lower quays"; island streets are within reach of
     * the water too and may or may not have one): the nearest named street within LQ_UPPER_R that is not itself low must be in
     * regions.json `lowerQuays`. Otherwise the piece stays as it was, a high street.
     */
    const lqNames = new Set(s.streetRegion.lowerQuays ?? [])
    const candSet = new Set(cand.map((g) => nodeKey(g.a) + '|' + nodeKey(g.b)))
    const uppers: { ax: number; az: number; bx: number; bz: number; name: string }[] = []
    for (const e of s.kept) {
      if (!e.name || e.foot || e.bridge || e.tunnel) continue
      const p = unpackPoints(e.points)
      for (let i = 1; i < p.length; i++) if (!candSet.has(nodeKey(p[i - 1]) + '|' + nodeKey(p[i]))) uppers.push({ ax: p[i - 1].x, az: p[i - 1].z, bx: p[i].x, bz: p[i].z, name: e.name })
    }
    const UB = new Map<string, typeof uppers>(), UC = 60
    for (const u of uppers) for (let cx = Math.floor((Math.min(u.ax, u.bx) - LQ_UPPER_R) / UC); cx <= Math.floor((Math.max(u.ax, u.bx) + LQ_UPPER_R) / UC); cx++)
      for (let cz = Math.floor((Math.min(u.az, u.bz) - LQ_UPPER_R) / UC); cz <= Math.floor((Math.max(u.az, u.bz) + LQ_UPPER_R) / UC); cz++) { const k = `${cx},${cz}`; (UB.get(k) ?? UB.set(k, []).get(k)!).push(u) }
    const upperName = (x: number, z: number): string | null => {
      let best = LQ_UPPER_R, name: string | null = null
      for (const u of UB.get(`${Math.floor(x / UC)},${Math.floor(z / UC)}`) ?? []) {
        const dx = u.bx - u.ax, dz = u.bz - u.az, t = Math.max(0, Math.min(1, ((x - u.ax) * dx + (z - u.az) * dz) / (dx * dx + dz * dz || 1)))
        const d = Math.hypot(x - u.ax - dx * t, z - u.az - dz * t)
        if (d < best) { best = d; name = u.name }
      }
      return name
    }
    for (const g of cand) {
      const n = upperName((g.a.x + g.b.x) / 2, (g.a.z + g.b.z) / 2)
      if (n && lqNames.has(n)) lowSegs.push(g); else { otherNodes.add(nodeKey(g.a)); otherNodes.add(nodeKey(g.b)) }
    }
    // Dijkstra along the low pieces from every node they share with a high one: the ramp's distance from its top
    const adj = new Map<string, { k: string; w: number }[]>(), pos = new Map<string, { x: number; z: number }>()
    for (const g of lowSegs) {
      const k = nodeKey(g.a), j = nodeKey(g.b), w = Math.hypot(g.b.x - g.a.x, g.b.z - g.a.z)
      pos.set(k, g.a); pos.set(j, g.b)
      ;(adj.get(k) ?? adj.set(k, []).get(k)!).push({ k: j, w }); (adj.get(j) ?? adj.set(j, []).get(j)!).push({ k, w })
    }
    const lvl = new Map<string, number>()
    const open: string[] = []
    for (const [k, q] of pos) if (otherNodes.has(k)) { lvl.set(k, Math.max(shelfY, fineAt0(q.x, q.z))); open.push(k) }
    while (open.length) {
      let bi = 0; for (let i = 1; i < open.length; i++) if (lvl.get(open[i])! > lvl.get(open[bi])!) bi = i
      const k = open.splice(bi, 1)[0], l = lvl.get(k)!
      for (const { k: j, w } of adj.get(k) ?? []) { const nl = Math.max(shelfY, l - w * LQ_RAMP); if (nl > (lvl.get(j) ?? -Infinity)) { lvl.set(j, nl); open.push(j) } }
    }
    const L = (q: { x: number; z: number }) => lvl.get(nodeKey(q)) ?? shelfY
    const lowerAt = segBuckets(lowSegs.map((g) => ({ ax: g.a.x, az: g.a.z, bx: g.b.x, bz: g.b.z, la: L(g.a), lb: L(g.b), hw: g.hw })))
    const lowers = lowSegs
    for (const g of lowSegs) { s.lowKeys.add(nodeKey(g.a)); s.lowKeys.add(nodeKey(g.b)) }
    const segsOf = (es: typeof s.kept, level: (q: { x: number; z: number }) => number): Seg[] => es.flatMap((e) => {
      const p = unpackPoints(e.points), hw = e.width / 2 + (e.foot ? 0 : e.walk)
      return p.slice(1).map((b, i) => ({ ax: p[i].x, az: p[i].z, bx: b.x, bz: b.z, la: level(p[i]), lb: level(b), hw }))
    })
    const streetAt = segBuckets(segsOf(s.kept.filter((e) => e.name && /^(Quai |Cours |Avenue de New-York|Port )/.test(e.name) && !e.bridge && !e.tunnel && !e.foot && !(e.layer ?? 0)), (q) => fineAt0(q.x, q.z)))
    const rd = Float64Array.from(riverDist, (v) => (Number.isFinite(v) ? v : QD_BAND * 4))
    const wdist = (x: number, z: number): number => sampleGridF(rd, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, x, z)
    const fakeAt = (x: number, z: number): number | null => {
      if (s.wetIndex(x, z) !== null || inHouse(x, z)) return null
      const dw = wdist(x, z)
      const lo = lowerAt(x, z)
      if (lo && dw <= wdist(lo.px, lo.pz) + lo.hw + LQ_MARGIN + LQ_UNDER_WALL) return lo.l
      const st = streetAt(x, z)
      if (st && dw < wdist(st.px, st.pz)) return Math.max(fineAt0(x, z), st.l)
      return null
    }
    /*
     * THE WALLS, as lines (owner, 2026-11-06: "the walls on lower quays look really bad (both sides)"). The 4 m ground can only
     * slope between two levels; the renderer (render/quays.ts) stands a vertical face on each of these lines and a paved cap on its
     * high side over the slope. Two kinds: the wall between a lower road's shelf and the street above it, LQ_MARGIN beyond the road's
     * landward edge (the shelf runs LQ_UNDER_WALL further, under the cap, so the ground in front of the face is flat); and the
     * river wall, along the water's outline wherever the land beside it stands QW_MIN_DROP over the river. Measured on the ground as
     * SHIPPED (`G`), so the cap covers exactly the slope the game will draw.
     */
    s.quayWallsOf = (G) => {
      const out: QuayWall[] = []
      let shelfEdges = 0
      const capOf = (x: number, z: number, nx: number, nz: number, top: number): number => {
        for (let o = 0.5; o <= QW_CAP_MAX; o += 0.5) if (G(x + nx * o, z + nz * o) >= top - QW_CAP_EPS) return o + 0.3
        return QW_CAP_MAX
      }
      // pieces are staged in runs (one ring, one road) and smoothed along them before they are kept: the spill and the top read
      // piece by piece jog the face in and out and step the cap (2026-11-06, the Quai des Tuileries from the water)
      type Cand = { ax: number; az: number; bx: number; bz: number; nx: number; nz: number; low: number; top: number; off: number; med: boolean }
      let run: Cand[] = []
      const flush = () => {
        for (let i = 0; i < run.length; i++) {
          const win = run.slice(Math.max(0, i - QW_SMOOTH), i + QW_SMOOTH + 1)
          // a river wall goes out as far as its neighbours' (clear of the slope); a shelf wall takes their median line (no jogs)
          const offs = win.map((c) => c.off).sort((a, b) => a - b)
          const c = run[i], { nx, nz } = c
          const off = c.med ? offs[offs.length >> 1] : offs[0]
          const tops = win.map((c) => c.top).sort((a, b) => a - b), top = tops[tops.length >> 1]
          const ax = c.ax + nx * off, az = c.az + nz * off, bx = c.bx + nx * off, bz = c.bz + nz * off
          const left = (bx - ax) * nz - (bz - az) * nx < 0
          const r = (v: number) => Math.round(v * 10) / 10
          out.push({ ax: r(left ? ax : bx), az: r(left ? az : bz), bx: r(left ? bx : ax), bz: r(left ? bz : az), top: r(top), low: r(c.low), cap: r(capOf((ax + bx) / 2, (az + bz) / 2, nx, nz, top)) })
        }
        run = []
      }
      const push = (ax: number, az: number, bx: number, bz: number, nx: number, nz: number, low: number, floor: number, o = 0, med = false) => {
        // the high side is (nx, nz); stored so that it is to the LEFT of a→b. (a→b is the base line; the wall stands `o` out from it)
        const mx = (ax + bx) / 2 + nx * o, mz = (az + bz) / 2 + nz * o
        // the top is the street's above it (its own heights, as ridden), else the ground QW_TOP_AT out
        // (only where the ground behind really rises: a street 25 m off does not make a wall in the middle of a lower quay)
        const rise = G(mx + nx * QW_TOP_AT, mz + nz * QW_TOP_AT)
        // (…but not over a lower level between: a lower quay's river edge took the street's top 14 m on, past the street's own wall,
        //  and its cap stood over the shelf at street height, a lid — owner, 2026-11-06, the Port de la Concorde, 48.863382, 2.321998)
        const st = streetTop(mx, mz, nx, nz), near = G(mx + nx * QW_NEAR_AT, mz + nz * QW_NEAR_AT)
        const top = st !== null && st - near > QW_STREET_GAP ? (shelfEdges++, near) : st ?? rise
        if (rise - low < QW_MIN_DROP || top - low < QW_MIN_DROP || inHouse(mx, mz)) { flush(); return }
        // the face goes out past the slope's foot: where the shipped ground is down to the floor (the water, the shelf), so no
        // ground stands proud in front of it — the 4 m posts put the slope across the river's outline, not behind it
        let spill = 0
        while (spill < QW_SPILL_MAX && G(mx - nx * spill, mz - nz * spill) > floor + QW_SPILL_EPS) spill += 0.25
        run.push({ ax, az, bx, bz, nx, nz, low, top, off: o - spill, med })
      }
      // the streets above: every named road or footway piece not on a shelf, not a bridge or a tunnel, with its heights
      const ST = new Map<string, { ax: number; az: number; bx: number; bz: number; ha: number; hb: number }[]>(), SC = 30
      const streetTop = (x: number, z: number, nx: number, nz: number): number | null => {
        let best = QW_TOP_FIND, y: number | null = null
        for (const q of ST.get(`${Math.floor(x / SC)},${Math.floor(z / SC)}`) ?? []) {
          const dx = q.bx - q.ax, dz = q.bz - q.az, t = Math.max(0, Math.min(1, ((x - q.ax) * dx + (z - q.az) * dz) / (dx * dx + dz * dz || 1)))
          const px = q.ax + dx * t - x, pz = q.az + dz * t - z, d = Math.hypot(px, pz)
          // on the high side, more or less square to the wall
          if (d < best && px * nx + pz * nz > d * 0.6) { best = d; y = q.ha + (q.hb - q.ha) * t }
        }
        return y
      }
      const onShelf = (x: number, z: number): boolean => {
        if (s.wetIndex(x, z) !== null) return false
        const lo = lowerAt(x, z)
        return !!lo && wdist(x, z) <= wdist(lo.px, lo.pz) + lo.hw + LQ_MARGIN + LQ_UNDER_WALL
      }
      for (const e of s.kept) {
        if (!e.name || e.bridge || e.tunnel || !e.heights?.length) continue
        const p = unpackPoints(e.points)
        if (e.heights.length !== p.length) continue
        for (let i = 1; i < p.length; i++) {
          const a = p[i - 1], b = p[i]
          if (onShelf((a.x + b.x) / 2, (a.z + b.z) / 2)) continue
          const q = { ax: a.x, az: a.z, bx: b.x, bz: b.z, ha: e.heights[i - 1], hb: e.heights[i] }
          for (let cx = Math.floor((Math.min(a.x, b.x) - QW_TOP_FIND) / SC); cx <= Math.floor((Math.max(a.x, b.x) + QW_TOP_FIND) / SC); cx++)
            for (let cz = Math.floor((Math.min(a.z, b.z) - QW_TOP_FIND) / SC); cz <= Math.floor((Math.max(a.z, b.z) + QW_TOP_FIND) / SC); cz++) {
              const k = `${cx},${cz}`
              ;(ST.get(k) ?? ST.set(k, []).get(k)!).push(q)
            }
        }
      }
      const made = new Map<string, { x: number; z: number }[]>()
      const seen = (x: number, z: number): boolean => {
        const k = `${Math.floor(x / 10)},${Math.floor(z / 10)}`
        for (let cx = -1; cx <= 1; cx++) for (let cz = -1; cz <= 1; cz++)
          for (const q of made.get(`${Math.floor(x / 10) + cx},${Math.floor(z / 10) + cz}`) ?? []) if (Math.hypot(q.x - x, q.z - z) < QW_DUP) return true
        ;(made.get(k) ?? made.set(k, []).get(k)!).push({ x, z })
        return false
      }
      // the shelf's walls
      for (const g of lowSegs) {
        const L0 = L(g.a), L1 = L(g.b), dx = g.b.x - g.a.x, dz = g.b.z - g.a.z, len = Math.hypot(dx, dz)
        if (len < 0.5) continue
        let nx = -dz / len, nz = dx / len
        const mx = (g.a.x + g.b.x) / 2, mz = (g.a.z + g.b.z) / 2, o0 = g.hw + LQ_MARGIN
        if (wdist(mx + nx * (o0 + 6), mz + nz * (o0 + 6)) < wdist(mx - nx * (o0 + 6), mz - nz * (o0 + 6))) { nx = -nx; nz = -nz }
        const n = Math.max(1, Math.round(len / QW_PIECE))
        for (let k = 0; k < n; k++) {
          const t0 = k / n, t1 = (k + 1) / n
          // out to where the shelf ENDS, whichever lower road's it is (a footway's shelf inside a road's has no wall of its own)
          const px = g.a.x + dx * (t0 + t1) / 2, pz = g.a.z + dz * (t0 + t1) / 2
          let o = o0
          while (o < QW_SEEK && onShelf(px + nx * (o + LQ_UNDER_WALL + 0.5), pz + nz * (o + LQ_UNDER_WALL + 0.5))) o += 0.5
          if (seen(px + nx * o, pz + nz * o)) { flush(); continue }
          push(g.a.x + dx * t0, g.a.z + dz * t0, g.a.x + dx * t1, g.a.z + dz * t1, nx, nz, L0 + (L1 - L0) * (t0 + t1) / 2, L0 + (L1 - L0) * (t0 + t1) / 2, o, true)
        }
      }
      flush()
      // the river's walls: every ring of the river, cut into pieces, the land side found by a probe
      if (river !== null) for (const w of riverBodies) for (const ring of [unpackPoints(w.ring), ...(w.holes ?? []).map(unpackPoints)]) {
        flush()
        for (let i = 0; i < ring.length; i++) {
          const a = ring[i], b = ring[(i + 1) % ring.length], dx = b.x - a.x, dz = b.z - a.z, len = Math.hypot(dx, dz)
          if (len < 0.5) continue
          const n = Math.max(1, Math.round(len / QW_PIECE))
          for (let k = 0; k < n; k++) {
            const t0 = k / n, t1 = (k + 1) / n, mx = a.x + dx * (t0 + t1) / 2, mz = a.z + dz * (t0 + t1) / 2
            if (!(distAt(mx, mz) <= QD_BAND)) { flush(); continue }
            let nx = -dz / len, nz = dx / len
            const wetL = inRiver(mx + nx * 2, mz + nz * 2), wetR = inRiver(mx - nx * 2, mz - nz * 2)
            if (wetL === wetR) { flush(); continue }
            if (wetL) { nx = -nx; nz = -nz }
            push(a.x + dx * t0, a.z + dz * t0, a.x + dx * t1, a.z + dz * t1, nx, nz, river - QD_UNDER, river)
          }
        }
      }
      flush()
      console.log(`  quay walls: ${shelfEdges} pieces topped at the shelf behind them, not the street beyond`)
      return out
    }
    let fakeLog = 0; if (QD_FAKE) console.log(`  lower roads: ${[...new Set(lowers.map((e) => e.name ?? '(unnamed)'))].join(', ')}`)
    s.quayDetail = { tiles, step: QD_STEP, at: (x, z) => {
      if (QD_FAKE) {
        const d = distAt(x, z)
        if (!(d <= QD_BAND)) return null
        const v = fakeAt(x, z)
        if (v !== null) fakeLog++
        return v
      }
      const d = distAt(x, z)
      if (!(d <= QD_BAND)) return null
      const v = lidarAt(x, z)
      if (v === null) return null
      const w = Math.min(1, (QD_BAND - d) / QD_FADE)
      return w >= 1 ? v : fineAt(x, z) + (v - fineAt(x, z)) * w
    } }
    console.log(`  quay detail (${QD_FAKE ? `fake, ${lowers.length} low segments` : 'lidar'}): ${tiles.size} tiles ship the ground at ${QD_STEP} m (${surveyed} survey-tile reads at ${QD_PX} px)`)
  }
}
