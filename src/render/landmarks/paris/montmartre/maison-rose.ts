/**
 * LA MAISON ROSE, 2 rue de l'Abreuvoir, Paris 18e (OSM cafe node 1904540725): the little pink corner house. Two storeys of
 * pink-rendered wall, green-shuttered windows, a pitched tile roof with a chimney, and a café terrace of tables and
 * green planters out front. Local frame: x along the street front, y = 0 the paving, the FRONT faces local −z.
 * Every number below is a knob.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex, pane } from '../../kit.ts'
import { box, FIXED } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'

// ---- tunables (metres)
const W = 9.5               // house width along x
const D = 7                 // depth along z
const GROUND_H = 3.0
const UPPER_H = 2.9
const EAVES_OVER = 0.35     // roof overhang
const RIDGE_H = 2.2         // roof rise
const BAY = 2.6             // window pitch
const WIN_W = 1.0
const WIN_H = 1.5
const SHUTTER_W = 0.5
const DOOR_W = 1.1
const DOOR_H = 2.2
const TERRACE_D = 3.0       // deck depth in front
const TABLES = 4
const WALL = '#e8a5ab'      // the famous pink
const TRIM = '#f1e4d8'
const SHUTTER = '#3f7a4a'
const GLASS = '#34404a'
const ROOF = '#a8553c'
const CHIMNEY = '#c9b8a4'
const DECK = '#7a6a58'
const PLANT = '#3b6f3a'
const TABLE = '#2c2c2c'

export const maisonRose = (out: MeshBuilder, _fit: Fit): void => {
  const stucco = surfaceTag('stucco')
  const tile = surfaceTag('tile')
  const hw = W / 2
  const hd = D / 2
  const H = GROUND_H + UPPER_H
  const wall = hex(WALL)
  // walls: one stucco block, plus a pale plinth and storey band
  box(out, 0, H / 2, 0, hw, H / 2, hd, wall, stucco)
  box(out, 0, 0.3, 0, hw + 0.03, 0.3, hd + 0.03, hex(TRIM), stucco)
  box(out, 0, GROUND_H, 0, hw + 0.04, 0.07, hd + 0.04, hex(TRIM), stucco)
  // openings on a face: ground windows (and a door at the corner end), upper windows with shutters
  const face = (f: '-z' | '+x' | '+z' | '-x', len: number, plane: number, door: boolean): void => {
    const n = Math.max(1, Math.round(len / BAY))
    const step = len / n
    for (let i = 0; i < n; i++) {
      const t = -len / 2 + step * (i + 0.5)
      const isDoor = door && i === n - 1
      if (isDoor) {
        pane(out, f, plane, t, 0.1, DOOR_W, DOOR_H, hex(SHUTTER), 0.06)
        pane(out, f, plane, t, 1.2, DOOR_W * 0.6, 0.9, hex(GLASS), 0.09)
      } else {
        pane(out, f, plane, t, 0.9, WIN_W, WIN_H, hex(GLASS), 0.05)
        for (const s of [-1, 1]) pane(out, f, plane, t + s * (WIN_W / 2 + SHUTTER_W / 2 + 0.03), 0.8, SHUTTER_W, WIN_H + 0.2, hex(SHUTTER), 0.07)
      }
      pane(out, f, plane, t, GROUND_H + 0.7, WIN_W, WIN_H, hex(GLASS), 0.05)
      for (const s of [-1, 1]) pane(out, f, plane, t + s * (WIN_W / 2 + SHUTTER_W / 2 + 0.03), GROUND_H + 0.6, SHUTTER_W, WIN_H + 0.2, hex(SHUTTER), 0.07)
    }
  }
  face('-z', W, -hd, true)
  face('+z', W, hd, false)
  face('-x', D, -hw, false)
  face('+x', D, hw, false)
  // pitched roof, ridge along x, with a little overhang
  const rx = hw + EAVES_OVER
  const rz = hd + EAVES_OVER
  const ry = H - 0.1
  const top = ry + RIDGE_H
  const UV: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
  const rc = hex(ROOF)
  const sl = RIDGE_H / rz
  out.quad([[-rx, ry, -rz], [rx, ry, -rz], [rx, top, 0], [-rx, top, 0]], [0, 1, -sl], UV, rc, tile)
  out.quad([[rx, ry, rz], [-rx, ry, rz], [-rx, top, 0], [rx, top, 0]], [0, 1, sl], UV, rc, tile)
  // gable ends (wall-coloured triangles)
  for (const s of [-1, 1]) {
    const x = s * (hw + 0.02)
    out.quad(s < 0
      ? [[x, H, hd], [x, H, -hd], [x, top - 0.1, 0], [x, top - 0.1, 0]]
      : [[x, H, -hd], [x, H, hd], [x, top - 0.1, 0], [x, top - 0.1, 0]], [s, 0, 0], UV, wall, stucco)
  }
  // chimney
  box(out, hw * 0.45, top + 0.2, 0.4, 0.35, 0.9, 0.35, hex(CHIMNEY), stucco)
  // terrace: low deck in front, planters at the edge, small round tables
  const dz = -hd - TERRACE_D / 2
  box(out, 0, 0.06, dz, hw + 0.5, 0.06, TERRACE_D / 2, hex(DECK), FIXED)
  for (const x of [-hw - 0.3, -hw * 0.3, hw * 0.4, hw + 0.3]) box(out, x, 0.45, -hd - TERRACE_D + 0.15, 0.4, 0.4, 0.25, hex(PLANT), FIXED)
  for (let i = 0; i < TABLES; i++) {
    const x = -hw + 1.2 + i * ((W - 2.4) / (TABLES - 1))
    const z = -hd - TERRACE_D * (i % 2 ? 0.7 : 0.4)
    box(out, x, 0.72, z, 0.4, 0.03, 0.4, hex(TABLE), FIXED)
    box(out, x, 0.36, z, 0.04, 0.36, 0.04, hex(TABLE), FIXED)
    for (const s of [-1, 1]) box(out, x + s * 0.65, 0.45, z, 0.22, 0.04, 0.22, hex(TABLE), FIXED)
  }
}
