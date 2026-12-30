/**
 * IVY ON GENERIC BUILDINGS (owner, 2026-11-28: "add ivy on select buildings"). The mantle is the landmarks' own
 * (render/landmarks/ivy.ts ivyWall, the cartoon `foliage` surface); this file only decides WHICH walls get it:
 *
 *  - PICKS: buildings the Panoramax look pass (bakery/lib/city-model/buildings/paris-looks.json) saw ivy-covered, with how much of them;
 *  - a small RANDOM share by style: Boston ivy up the blind side and back walls — a party wall left bare when its
 *    neighbour came down, a courtyard flank — and now and then up the front of a low house with no shops.
 *
 * Every number a look depends on is in BUILDING_IVY. `?ivy=N` multiplies the random rates (for shots); `?ivy=0` none.
 */
import type { MeshBuilder } from './buildings.ts'
import { ivyWall } from './landmarks/ivy.ts'
import type { StyleId } from '../city/facade.ts'

type P2 = { x: number; z: number }

export interface IvyPick {
  /** which walls: every wall, or only those that do not face a street */
  walls: 'all' | 'side'
  /** how high it climbs, as a share of the walls' height */
  reach: number
}

/** From the photographs (paris-looks.json notes, Haiku 2026-11); the ones whose ivy hid another building are left out */
export const IVY_PICKS: Record<number, IvyPick> = {
  86424813: { walls: 'all', reach: 0.92 }, // "heavily covered in ivy; the wall is hidden"
  82228541: { walls: 'all', reach: 0.14 }, // "ivy-covered ground floor"
  82557203: { walls: 'all', reach: 0.3 },  // "ivy and foliage obscure the lower storeys"
  83235595: { walls: 'all', reach: 0.6 },  // "partly ivy-covered"
  79804346: { walls: 'all', reach: 0.85 }, // "largely hidden by dense ivy"
  63649303: { walls: 'all', reach: 0.55 }, // "low ivy-covered render block"
}

export const BUILDING_IVY = {
  /** the share of buildings of a style that carry ivy somewhere (before ?ivy=); unlisted styles take `other` */
  rate: {
    brick: 0.05, brownstone: 0.035, classical: 0.03, marais: 0.025, vosges: 0.03, victorian: 0.012, edwardian: 0.012,
    stucco: 0.015, sfapartment: 0.008, tenement: 0.01, haussmann: 0.006, bauhaus: 0.01, brutalist: 0.006,
    skyscraper: 0, operaGlass: 0, opera: 0, chinatown: 0,
  } as Partial<Record<StyleId, number>>,
  other: 0.01,
  /** of a picked building's side walls, the share that are grown over */
  sideWall: 0.65,
  /** the chance a picked low house's street front is grown over too */
  front: 0.35,
  /** a front is only grown over on a building this tall at most, with no shops, metres */
  frontMaxH: 11,
  /** the reach of a random mantle: a share of the wall's height, from..to */
  reach: [0.3, 0.8] as [number, number],
  /** and never more than this, metres (ivy rarely tops a five-storey wall) */
  maxReach: 12,
  /** walls shorter than this are left bare, metres */
  minWall: 3.5,
  /** the ground in front of a wall must be clear of other buildings this far out, metres */
  clearance: 0.7,
  /** how much a mantle's top wanders, as a share of its reach */
  vary: 0.3,
  /** how far a run of ivy tapers into the wall at its ends, metres */
  taper: 2.2,
  /** the mantle stands this far further off the wall than on a landmark: over the sills and string courses, metres */
  lift: 0.24,
  /** a shade lighter than the landmarks' green: a generic wall is seen from further off */
  colour: [0.24, 0.37, 0.17] as [number, number, number],
  /** stops this far under the wall's top, metres (the cornice, the gutter) */
  underTop: 0.4,
}

const PARAM = typeof location !== 'undefined' ? new URLSearchParams(location.search).get('ivy') : null
const MULT = PARAM === null ? 1 : Number(PARAM) || 0

/** where mantles went, for shots: wall middle, outward normal, reach (window.__ivy; the first 400) */
export const IVY_PLACED: { id: number; x: number; z: number; nx: number; nz: number; y: number; reach: number }[] = []
if (typeof window !== 'undefined') (window as unknown as { __ivy: typeof IVY_PLACED }).__ivy = IVY_PLACED

const hash01 = (id: number, salt: number): number => ((Math.imul((id * 131 + salt) ^ 0x2c1b3c6d, 0x85ebca6b) >>> 0) % 10007) / 10007

/** Whether a building carries any ivy: a pick, or its style's random share */
export function hasIvy(id: number, style: StyleId): boolean {
  if (IVY_PICKS[id]) return true
  return hash01(id, 7) < (BUILDING_IVY.rate[style] ?? BUILDING_IVY.other) * MULT
}

/**
 * Ivy over building `id`'s walls. `ring` anticlockwise, walls from `y` (the building's foot) to `y + height`;
 * `streetOf(i)` true where wall i faces a street; `groundAt` the terrain, so a mantle starts at the ground in
 * front of its wall, not at the foot buried in a slope; `clear` false inside another building. Writes into `out` (absolute heights).
 */
export function buildingIvy(out: MeshBuilder, id: number, style: StyleId, ring: P2[], y: number, height: number, noShops: boolean,
  streetOf: (i: number) => boolean, groundAt: (x: number, z: number) => number, clear: (x: number, z: number) => boolean): void {
  if (!hasIvy(id, style) || height < 2.5) return
  const pick = IVY_PICKS[id]
  const C = BUILDING_IVY
  const n = ring.length
  // first which walls, and how high each grows (its share of the wall), then the mantles, so a run of walls is one
  // mantle: its edge wanders on along the perimeter, and it tapers only where the run ends
  const share: number[] = new Array(n).fill(0)
  const ground: number[] = new Array(n).fill(0)
  for (let i = 0; i < n; i++) {
    const a = ring[i], b = ring[(i + 1) % n]
    const len = Math.hypot(b.x - a.x, b.z - a.z)
    if (len < C.minWall) continue
    const street = streetOf(i)
    if (pick) {
      if (pick.walls === 'side' && street) continue
    } else {
      const r = hash01(id, 31 + i)
      if (street ? !(noShops && height <= C.frontMaxH && r < C.front) : r >= C.sideWall) continue
    }
    const nx = (b.z - a.z) / len, nz = -(b.x - a.x) / len
    // open ground in front, all along it: a party wall against its neighbour stays bare (the clumps would come through)
    if (![0.15, 0.5, 0.85].every((t) => clear(a.x + (b.x - a.x) * t + nx * C.clearance, a.z + (b.z - a.z) * t + nz * C.clearance))) continue
    share[i] = pick ? pick.reach : C.reach[0] + (C.reach[1] - C.reach[0]) * hash01(id, 97)
    // the ground just in front of the wall, at its higher end (never under the foot)
    ground[i] = Math.max(y, Math.min(groundAt(a.x + nx * 0.8, a.z + nz * 0.8), groundAt(b.x + nx * 0.8, b.z + nz * 0.8)))
  }
  // a short return between two grown walls (a stepped front, a pilaster's side) is grown over too, so the run goes on
  for (let i = 0; i < n; i++) {
    const a = ring[i], b = ring[(i + 1) % n]
    const len = Math.hypot(b.x - a.x, b.z - a.z)
    if (share[i] > 0 || len >= C.minWall || len < 0.3) continue
    const p = share[(i + n - 1) % n], q = share[(i + 1) % n]
    if (p <= 0 && q <= 0) continue
    const nx = (b.z - a.z) / len, nz = -(b.x - a.x) / len
    if (!clear((a.x + b.x) / 2 + nx * C.clearance, (a.z + b.z) / 2 + nz * C.clearance)) continue
    share[i] = Math.max(p, q)
    ground[i] = Math.max(y, Math.min(groundAt(a.x + nx * 0.8, a.z + nz * 0.8), groundAt(b.x + nx * 0.8, b.z + nz * 0.8)))
  }
  const top = y + height - C.underTop
  const ph = hash01(id, 5) * 6.283
  let u0 = 0
  for (let i = 0; i < n; i++) {
    const a = ring[i], b = ring[(i + 1) % n]
    const len = Math.hypot(b.x - a.x, b.z - a.z)
    const start = u0
    u0 += len
    if (share[i] <= 0) continue
    const g = ground[i]
    const reach = Math.min(pick ? Infinity : C.maxReach, share[i] * height, top - g)
    if (reach < 0.8) continue
    const nx = (b.z - a.z) / len, nz = -(b.x - a.x) / len
    // a run tapers where it meets a long bare wall; against a grown wall or a short return it carries on
    const lenOf = (j: number): number => Math.hypot(ring[(j + 1) % n].x - ring[j].x, ring[(j + 1) % n].z - ring[j].z)
    const runs = (j: number): boolean => share[j] > 0 || lenOf(j) < C.minWall
    const taperEnds: [number, number] = [runs((i + n - 1) % n) ? 0 : C.taper, runs((i + 1) % n) ? 0 : C.taper]
    const vary = reach * C.vary
    const extent = (u: number): number => {
      const s = start + u
      return 0.25 + reach + vary * (0.55 * Math.sin(s * 0.21 + ph) + 0.3 * Math.sin(s * 0.53 + ph * 2.3) + 0.15 * Math.sin(s * 1.37 + ph * 3.1))
    }
    if (IVY_PLACED.length < 400) IVY_PLACED.push({ id, x: Math.round((a.x + b.x) * 5) / 10, z: Math.round((a.z + b.z) * 5) / 10, nx: Math.round(nx * 100) / 100, nz: Math.round(nz * 100) / 100, y: Math.round(g * 10) / 10, reach: Math.round(reach * 10) / 10 })
    ivyWall(out, a, b, { x: nx, z: nz }, { from: 'ground', y: g - 0.25, reach: 0, extent, taperEnds,
      max: top - g + 0.25, seed: id * 7 + i * 13, lift: C.lift, colour: C.colour })
  }
}
