/**
 * POSTERS AT THE STATIONS (owner, 2026-11-27: "add ads on transit stations when appropriate"). Where the real ones are:
 * - a plain Paris métro entrance (not one of Guimard's, listed ironwork that carries nothing but its METROPOLITAIN
 *   board): RATP's lit panel on a post at the closed end of the balustrade, the poster facing out to the pavement and
 *   the neighbourhood map facing the stair;
 * - a BART entrance on Market Street: the same lit sheet on its steel post behind the far cheek wall.
 * Not at every one (STATION_PANEL.every); the poster is the library's (render/affiches.ts), picked by where it stands.
 * And a shelter at each tram stop (TRAM_SHELTER, below), with the shelter's own poster.
 * The viaduct métro's platforms carry none here: their models have no back wall to hang one on.
 */
import type { MeshBuilder } from './buildings.ts'
import { affiche, AFFICHE_LIFT } from './affiches.ts'
import { box, parisEntrance, FIXED, type Rgb } from './models.ts'
import { bartEntrance } from './sf/furniture.ts'
import { parisBusStop } from './paris/furniture.ts'
import { busShelter } from './us-furniture.ts'

export const STATION_PANEL = {
  /** one entrance in `every` gets a panel (Paris, SF) */
  every: { paris: 2, sf: 2 },
  /** the 2 m² sheet's half size, its centre's height, the frame's border and depth (metres) */
  hw: 0.6, hh: 0.88, y: 1.5, border: 0.06, depth: 0.07,
  /** where it stands in the entrance's frame (the stair opens to +z): just past the closed end */
  parisZ: -2.45, bartZ: -7.0,
}

const RATP: Rgb = [0.22, 0.27, 0.26]
const STEEL: Rgb = [0.3, 0.31, 0.33]
const MAP: Rgb = [0.9, 0.9, 0.86]

/** A lit panel at (x, z) in the model's frame, the poster facing −z; the map (or a second poster) facing +z. */
function stationPanel(out: MeshBuilder, x: number, z: number, frame: Rgb, mapBack: boolean, seed: number): void {
  const { hw, hh, y, border: b, depth: d } = STATION_PANEL
  box(out, x, y, z, hw + b, hh + b, d, frame, FIXED)
  for (const s of [-1, 1]) box(out, x + s * (hw - 0.1), (y - hh - b) / 2, z, 0.04, (y - hh - b) / 2, 0.04, frame, FIXED)
  affiche(out, 'portrait', x, y, z - d - AFFICHE_LIFT, 0, -1, hw, hh, seed)
  if (!mapBack) { affiche(out, 'portrait', x, y, z + d + AFFICHE_LIFT, 0, 1, hw, hh, seed + 3); return }
  // the plan du quartier: pale paper, a few streets and the river in blue, the station's red dot
  box(out, x, y, z + d + 0.004, hw, hh, 0.004, MAP, FIXED)
  for (let i = 0; i < 4; i++) box(out, x, y - hh * 0.6 + i * hh * 0.4, z + d + 0.01, hw * 0.92, 0.012, 0.002, [0.78, 0.76, 0.7], FIXED)
  box(out, x - hw * 0.3, y + hh * 0.2, z + d + 0.01, 0.018, hh * 0.8, 0.002, [0.4, 0.6, 0.8], FIXED)
  box(out, x + hw * 0.15, y, z + d + 0.013, 0.03, 0.03, 0.002, [0.85, 0.15, 0.1], FIXED)
}

/** A plain Paris entrance with RATP's panel at its closed end. */
export function parisEntrancePanel(out: MeshBuilder): void {
  parisEntrance(out)
  stationPanel(out, 0, STATION_PANEL.parisZ, RATP, true, 11)
}

/** A BART entrance with its poster on a post behind the far wall. */
export function bartEntrancePanel(out: MeshBuilder): void {
  bartEntrance(out)
  stationPanel(out, 0, STATION_PANEL.bartZ, STEEL, false, 23)
}

/** whether this entrance (by OSM's node) is one that carries a panel */
export const hasStationPanel = (x: number, z: number, every: number): boolean =>
  ((Math.imul(Math.round(x * 10) | 0, 73856093) ^ Math.imul(Math.round(z * 10) | 0, 19349663)) >>> 0) % every === 0

/*
 * THE TRAM STOP'S SHELTER (owner, 2026-11-27, the same request): OSM maps a tram stop as a node on the track, and nothing
 * stood there but the tram stopping. Paris's tramway stops and Muni Metro's and the F-line's are glass shelters with the
 * lit poster at one end, the region's own bus shelter. One each side of the track(s), open to them, as near as the street
 * lets it stand: clear of every carriageway, building and track, else a little further out (on a Muni street, the
 * pavement). None at a cable car's stop, which is a pole and a painted line.
 */
export const TRAM_SHELTER = {
  on: true,
  /** the tracks a stop belongs to: within this of its node, metres, and as near parallel as this (|cos|) */
  reach: 9, parallel: 0.9,
  /** the shelter's centre from the outermost track: the nearest, the furthest it may go, the step between */
  clear: 2.4, far: 9, step: 0.5,
  /** its half length (along the track), how far it keeps from a carriageway and a track's centre */
  half: 1.9, kerb: 0.3, track: 2.0,
  /** no second shelter this near one already standing (a stop mapped once per track) */
  apart: 10,
}
export const parisTramShelter = (o: MeshBuilder): void => parisBusStop(o, true, 0)
export const sfTramShelter = (o: MeshBuilder): void => busShelter(o, 0)

export interface TramSeg { ax: number; az: number; bx: number; bz: number; cable: boolean }

/**
 * Where a stop's shelters stand: [x, z, heading] each (local +z, the open side, to the track), from the tram track pieces
 * round it; none for a cable car's stop. `free` says whether a point is clear of carriageways and buildings.
 */
export function tramShelterSpots(x: number, z: number, segs: TramSeg[], free: (x: number, z: number) => boolean): [number, number, number][] {
  const T = TRAM_SHELTER
  const near = segs.map((s) => {
    const sx = s.bx - s.ax, sz = s.bz - s.az, L2 = sx * sx + sz * sz || 1
    const t = Math.max(0, Math.min(1, ((x - s.ax) * sx + (z - s.az) * sz) / L2))
    const cx = s.ax + sx * t, cz = s.az + sz * t
    return { s, cx, cz, d: Math.hypot(x - cx, z - cz) }
  }).filter((q) => q.d < T.reach).sort((a, b) => a.d - b.d)
  if (!near.length || near.some((q) => q.s.cable)) return []
  const s0 = near[0].s
  const L = Math.hypot(s0.bx - s0.ax, s0.bz - s0.az) || 1
  const ux = (s0.bx - s0.ax) / L, uz = (s0.bz - s0.az) / L, nx = uz, nz = -ux
  // the tracks across the stop, as offsets along the normal
  let lo = 0, hi = 0
  for (const q of near) {
    const qx = q.s.bx - q.s.ax, qz = q.s.bz - q.s.az, ql = Math.hypot(qx, qz) || 1
    if (Math.abs((qx * ux + qz * uz) / ql) < T.parallel) continue
    const o = (q.cx - x) * nx + (q.cz - z) * nz
    lo = Math.min(lo, o); hi = Math.max(hi, o)
  }
  const offTrack = (px: number, pz: number): boolean => near.every((q) => {
    const sx = q.s.bx - q.s.ax, sz = q.s.bz - q.s.az, L2 = sx * sx + sz * sz || 1
    const t = Math.max(0, Math.min(1, ((px - q.s.ax) * sx + (pz - q.s.az) * sz) / L2))
    return Math.hypot(px - q.s.ax - sx * t, pz - q.s.az - sz * t) >= T.track
  })
  const out: [number, number, number][] = []
  for (const side of [-1, 1]) {
    const edge = side < 0 ? lo : hi
    for (let d = T.clear; d <= T.far; d += T.step) {
      const o = edge + side * d
      const cx = x + nx * o, cz = z + nz * o
      // its two ends, its middle, and its back (the side away from the track)
      const pts = [[cx, cz], [cx + ux * T.half, cz + uz * T.half], [cx - ux * T.half, cz - uz * T.half], [cx + nx * side, cz + nz * side]]
      if (!pts.every(([px, pz]) => free(px, pz) && offTrack(px, pz))) continue
      out.push([cx, cz, Math.atan2(-side * nx, -side * nz)])
      break
    }
  }
  return out
}
