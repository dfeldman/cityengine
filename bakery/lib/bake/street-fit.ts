/** Fits the width of streets between the walls of the buildings beside them. */
import { type PackedBuilding, type PackedEdge, unpackPoints } from '../city-model/package.ts'
import { pavementFor } from '../city-model/streets/pavement.ts'

/**
 * Fit each street into the gap its buildings actually leave. Kerb-to-kerb defaults are right for a Brooklyn
 * avenue and far too wide for Love Lane, where they put the roadway wall to wall and the sidewalks inside
 * the buildings. Every 10 m along a street, the distance to the nearest wall on each side; the median of
 * the sums is the street's real corridor. Only ever shrinks: the pavements first (to 1 m), then the roadway
 * (to 3 m). Streets with open ground on a side (a park, a plaza) keep their width.
 */
const GAP_CELL = 40

/** the buildings' walls, filed by 40 m cell, for `medianGap` */
function wallGrid(buildings: PackedBuilding[]): Map<string, number[][]> {
  const grid = new Map<string, number[][]>()
  for (const b of buildings) {
    const r = b.ring
    for (let i = 0; i < r.length; i += 2) {
      const j = (i + 2) % r.length
      const seg = [r[i], r[i + 1], r[j], r[j + 1]]
      const k = `${Math.floor((seg[0] + seg[2]) / 2 / GAP_CELL)},${Math.floor((seg[1] + seg[3]) / 2 / GAP_CELL)}`
      // (pushed, not spread into a fresh array: that copied every cell's list once per wall — fine for a borough,
      //  quadratic for the river city's 150,000 buildings)
      const list = grid.get(k)
      if (list) list.push(seg)
      else grid.set(k, [seg])
    }
  }
  return grid
}

/** Every 10 m along a street, the distance to the nearest wall on each side: the median of the sums, or null */
function medianGap(e: PackedEdge, grid: Map<string, number[][]>): number | null {
  const pts = unpackPoints(e.points)
  const gaps: number[] = []
  let acc = 0
  for (let i = 1; i < pts.length; i++) {
    const dx = pts[i].x - pts[i - 1].x
    const dz = pts[i].z - pts[i - 1].z
    const L = Math.hypot(dx, dz)
    if (L < 0.01) continue
    const nx = -dz / L
    const nz = dx / L
    for (let t = acc; t < L; t += 10) {
      const px = pts[i - 1].x + (dx * t) / L
      const pz = pts[i - 1].z + (dz * t) / L
      let left = 20
      let right = 20
      const gx = Math.floor(px / GAP_CELL)
      const gz = Math.floor(pz / GAP_CELL)
      for (let ox = -1; ox <= 1; ox++) {
        for (let oz = -1; oz <= 1; oz++) {
          for (const [ax, az, bx, bz] of grid.get(`${gx + ox},${gz + oz}`) ?? []) {
            // where the perpendicular through p meets this wall, if it does
            const sx = bx - ax
            const sz = bz - az
            const den = nx * sz - nz * sx
            if (Math.abs(den) < 1e-6) continue
            const d = ((ax - px) * sz - (az - pz) * sx) / den
            const u = ((ax - px) * nz - (az - pz) * nx) / den
            if (u < 0 || u > 1) continue
            if (d > 0) left = Math.min(left, d)
            else right = Math.min(right, -d)
          }
        }
      }
      if (left < 20 && right < 20) gaps.push(left + right)
    }
    acc = (acc + 10 - (L % 10)) % 10
  }
  if (gaps.length < 2) return null
  gaps.sort((a, b) => a - b)
  return gaps[Math.floor(gaps.length / 2)]
}

/**
 * Fit each street into the gap its buildings actually leave. Kerb-to-kerb defaults are right for a Brooklyn
 * avenue and far too wide for Love Lane, where they put the roadway wall to wall and the sidewalks inside
 * the buildings. Every 10 m along a street, the distance to the nearest wall on each side; the median of
 * the sums is the street's real corridor. Only ever shrinks: the pavements first (to 1 m), then the roadway
 * (to 3 m). Streets with open ground on a side (a park, a plaza) keep their width.
 */
export function fitStreetsBetweenBuildings(edges: PackedEdge[], buildings: PackedBuilding[]): void {
  const grid = wallGrid(buildings)
  let shrunk = 0
  for (const e of edges) {
    if (e.foot) continue
    const gap = medianGap(e, grid)
    if (gap === null) continue
    const want = e.width + 2 * e.walk
    if (want <= gap) continue
    const walk = Math.max(e.walk > 0 ? 1 : 0, Math.min(e.walk, (gap - e.width) / 2))
    e.walk = Math.round(walk * 100) / 100
    if (e.width + 2 * e.walk > gap) e.width = Math.round(Math.max(3, gap - 2 * e.walk) * 100) / 100
    shrunk++
  }
  console.log(`  ${shrunk} streets fitted between their buildings`)
}

/** a region whose OSM widths are kerb to kerb (North America): `mainCarriageway` is not applied there */
export const kerbToKerbRegion = (r: { streetWidth?: string }): boolean => r.streetWidth === 'carriageway'

/** a widened main road keeps this much clear of a parallel road's carriageway (a dual carriageway's median), m */
const MAIN_PAIR_GAP = 0.6

/** …looking this far to each side for one, m, and only at roads within this angle of parallel (cos) */
const MAIN_PAIR_LOOK = 25, MAIN_PAIR_COS = 0.85

/**
 * FIT THE WIDENED MAIN ROADS (`mainCarriageway`, docs/archive/ROAD-WIDTHS-PENDING.md). A lane count kept whole can be more
 * than the street has room for:
 *   - a DUAL CARRIAGEWAY's two one-way ways (Pont de Sèvres, Versailles's Avenue du Général de Gaulle, Sèvres's Rue
 *     Troyon) sit closer than their widened halves, and overlapped each other; a contre-allée beside its avenue
 *     (Avenue Kléber) the same. Every 10 m, the nearest parallel driving way each side on the same level; the gap
 *     between the centre lines is shared in proportion to the two widths, less MAIN_PAIR_GAP;
 *   - the BUILDINGS (`medianGap`): the pavements give way first (to 1 m), then the carriageway.
 * Never below what the old rule gave (`mainOld`). Only edges `mainCarriageway` widened are touched.
 */
export function fitMainRoads(edges: PackedEdge[], buildings: PackedBuilding[]): void {
  type Main = PackedEdge & { mainOld?: number; mainOldWalk?: number }
  const mains = (edges as Main[]).filter((e) => e.mainOld !== undefined)
  if (!mains.length) return
  const DRIVE = /^(motorway|trunk|primary|secondary|tertiary|residential|unclassified|living_street|service)(_link)?$/
  const CELL = 50
  const segs: { e: PackedEdge; ax: number; az: number; bx: number; bz: number }[] = []
  const grid = new Map<string, number[]>()
  for (const e of edges) {
    if (e.foot || e.tunnel || !DRIVE.test(e.kind ?? '')) continue
    const p = unpackPoints(e.points)
    for (let i = 1; i < p.length; i++) {
      const id = segs.length
      segs.push({ e, ax: p[i - 1].x, az: p[i - 1].z, bx: p[i].x, bz: p[i].z })
      const x0 = Math.floor(Math.min(p[i - 1].x, p[i].x) / CELL), x1 = Math.floor(Math.max(p[i - 1].x, p[i].x) / CELL)
      const z0 = Math.floor(Math.min(p[i - 1].z, p[i].z) / CELL), z1 = Math.floor(Math.max(p[i - 1].z, p[i].z) / CELL)
      for (let gx = x0; gx <= x1; gx++) for (let gz = z0; gz <= z1; gz++) { const k = `${gx},${gz}`; (grid.get(k) ?? grid.set(k, []).get(k)!).push(id) }
    }
  }
  let paired = 0
  for (const e of mains) {
    const p = unpackPoints(e.points)
    const rooms: number[] = []
    let len = 0
    let total = 0
    for (let i = 1; i < p.length; i++) total += Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z)
    for (let i = 1; i < p.length; i++) {
      const dx = p[i].x - p[i - 1].x, dz = p[i].z - p[i - 1].z, L = Math.hypot(dx, dz)
      if (L < 1e-6) continue
      const ux = dx / L, uz = dz / L, nx = -uz, nz = ux
      for (let t = 5; t < L; t += 10) {
        // (not within 6 m of its start on a longer edge: a junction's other arms are not parallel neighbours)
        if (len + t < 6 && total > 16) continue
        const px = p[i - 1].x + ux * t, pz = p[i - 1].z + uz * t
        let room = Infinity
        const seen = new Set<number>()
        for (let gx = Math.floor((px - MAIN_PAIR_LOOK) / CELL); gx <= Math.floor((px + MAIN_PAIR_LOOK) / CELL); gx++) for (let gz = Math.floor((pz - MAIN_PAIR_LOOK) / CELL); gz <= Math.floor((pz + MAIN_PAIR_LOOK) / CELL); gz++) for (const id of grid.get(`${gx},${gz}`) ?? []) {
          if (seen.has(id)) continue
          seen.add(id)
          const s = segs[id], o = s.e
          if (o.id === e.id || o.a === e.a || o.a === e.b || o.b === e.a || o.b === e.b) continue
          if ((o.layer ?? 0) !== (e.layer ?? 0) || !!o.bridge !== !!e.bridge) continue
          const sx = s.bx - s.ax, sz = s.bz - s.az, sl = Math.hypot(sx, sz)
          if (sl < 1e-6 || Math.abs((sx * ux + sz * uz) / sl) < MAIN_PAIR_COS) continue
          // where the perpendicular through p meets it
          const den = nx * sz - nz * sx
          if (Math.abs(den) < 1e-6) continue
          const d = ((s.ax - px) * sz - (s.az - pz) * sx) / den
          const u = ((s.ax - px) * nz - (s.az - pz) * nx) / den
          if (u < 0 || u > 1 || Math.abs(d) > MAIN_PAIR_LOOK) continue
          const share = Math.abs(d) * e.width / (e.width + o.width) - MAIN_PAIR_GAP / 2
          room = Math.min(room, share)
        }
        if (room < Infinity) rooms.push(room)
      }
      len += L
    }
    // the room along most of it (its lower quartile: a pair splaying apart at one end still overlaps along the rest)
    if (rooms.length >= 1) {
      rooms.sort((a, b) => a - b)
      const half = rooms[Math.floor(rooms.length / 4)]
      if (half * 2 < e.width) { e.width = Math.round(Math.max(e.mainOld!, half * 2) * 100) / 100; e.walk = Math.min(e.walk, pavementFor(e.width)); paired++ }
    }
  }
  const walls = wallGrid(buildings)
  let fitted = 0
  for (const e of mains) {
    const gap = medianGap(e, walls)
    if (gap !== null && e.width + 2 * e.walk > gap) {
      const floor = Math.min(e.walk, Math.max(1, e.mainOldWalk ?? 1))
      e.walk = Math.round(Math.max(floor, Math.min(e.walk, (gap - e.width) / 2)) * 100) / 100
      if (e.width + 2 * e.walk > gap) e.width = Math.round(Math.max(e.mainOld!, gap - 2 * e.walk) * 100) / 100
      fitted++
    }
    delete e.mainOld
    delete e.mainOldWalk
  }
  console.log(`  widened main roads: ${mains.length}, ${paired} narrowed beside a parallel road, ${fitted} fitted between their buildings`)
}

/**
 * THE RIVER CITY'S PARKING LANE (Mapillary sampling and the owner's street view, 2026-10-29: cars parked along the kerbs of
 * nearly every street; "parking bays marked in dashes along the kerb"). The class defaults make a the river city rue one lane
 * between its pavements — 3.4 m of carriageway on 184 km of one-way street in the core — where the real street is
 * that lane AND a parking lane, 6 m kerb to kerb. Where the buildings leave the room (the median gap between the walls
 * has 2.4 m to spare beyond the street as drawn), the carriageway gains the parking lane: to 5.6 m on a one-way rue, and
 * on a two-way street of 6 m or more one each side (render/city.ts `kerbBays` paints the bays and parks the cars,
 * only where a parked car clears the traffic lane). Never narrows anything; a street with open ground beside it (no
 * wall within 20 m on a side) is left as it is.
 */
export function parkingLanes(edges: PackedEdge[], buildings: PackedBuilding[]): void {
  const grid = wallGrid(buildings)
  let widened = 0
  for (const e of edges) {
    if (e.foot || e.bridge || e.tunnel || !/^(residential|tertiary|secondary|unclassified)$/.test(e.kind ?? '')) continue
    const need = e.oneway ? (e.width < 5.6 ? 5.6 - e.width : 0) : e.width >= 6 && e.width < 11.6 ? 11.6 - e.width : 0
    if (need <= 0 || need > 5.6) continue
    const gap = medianGap(e, grid)
    if (gap === null || gap < e.width + 2 * e.walk + need + 0.4) continue
    e.width = Math.round((e.width + need) * 100) / 100
    widened++
  }
  console.log(`  ${widened} streets given their parking lane`)
}
