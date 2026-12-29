/**
 * LA GALERIE DES GOBELINS (13e, 42 avenue des Gobelins; OSM way/78407170): Formigé's front building of the Manufacture,
 * 1912-14: a long two-storey gallery in stone and red brick. A rusticated stone ground storey with arched windows, a
 * first floor of brick panels (with stone medallions) between stone pilasters, a stone frieze and cornice, a low grey
 * slate roof, and a central avant-corps: great arched window between paired columns over the door, an attic with a
 * sculpted cartouche and a shallow blue-grey dome. IGN lidar MNS (docs/landmarks/MODEL-GOBELINS.md): eaves ~15 m,
 * ridge 17-19 m, dome 24 m. The OSM outline is a staggered parallelogram, so the builder takes the fit's box
 * (hx × hz) and draws its own rectangle in it (front −z, the avenue). Tunables in T.
 *
 *   galerieGobelins    way/78407170
 *   ateliersGobelins   relation 2154052's historic workshops round the courts are left to the generic pipeline (a
 *                      restyle entry in audit.json gives them brick and slate); only the front is drawn here.
 */
import { MeshBuilder } from '../../../buildings.ts'
import { box, prism, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import type { Fit } from '../../fit.ts'
import { dome, hex, roof } from '../../kit.ts'
import { edgeAt, boxAlong } from '../../parts.ts'
import { arched, band, head, panel, pil, type E, type P2, STUCCO, METAL, GLASSY } from './evolution.ts'

const BRICK = surfaceTag('brick')
const T = {
  plinth: 1.0, ground: 6.6, eaves: 13.2, roofRise: 4.2, roofLip: 0.5,
  bay: 3.9, pavW: 14, pavProj: 1.6, pavTop: 17.4, atticH: 2.6,
  domeR: 6.4, domeH: 4.0, drumH: 1.4,
  endBrick: 0.0,
}
const STONE: Rgb = [0.84, 0.8, 0.7], BRICKC: Rgb = [0.7, 0.38, 0.28], SLATE = hex('#4f565d'), DOME = hex('#46586a')
const IRON: Rgb = [0.12, 0.13, 0.14]

function wall(out: MeshBuilder, e: E, c: Rgb, y0: number, y1: number, tag: number): void { panel(out, e, 0, e.L, y0, y1, 0, c, tag) }

export function galerieGobelins(out: MeshBuilder, fit: Fit): void {
  const hx = fit.hx, hz = Math.min(fit.hz, 11)
  const R: P2[] = [{ x: -hx, z: -hz }, { x: hx, z: -hz }, { x: hx, z: hz }, { x: -hx, z: hz }]
  const front = edgeAt(R, 0)
  for (let i = 0; i < 4; i++) {
    const e = edgeAt(R, i)
    const isFront = i === 0
    // stone ground storey, brick first floor, stone attic course
    wall(out, e, STONE, 0, T.ground, 0)
    wall(out, e, BRICKC, T.ground, T.eaves, BRICK)
    band(out, e, -0.2, e.L + 0.2, 0, T.plinth, 0.35, STONE)
    band(out, e, -0.2, e.L + 0.2, T.ground - 0.3, T.ground + 0.4, 0.45, STONE)
    band(out, e, -0.3, e.L + 0.3, T.eaves - 1.8, T.eaves, 0.8, STONE)
    const n = Math.max(1, Math.round((e.L - 2) / (isFront ? T.bay : 4.2))), step = (e.L - 2) / n
    for (let j = 0; j < n; j++) {
      const u = 1 + step * (j + 0.5), w = Math.min(step - 1.4, 2.2)
      // ground: arched window in a stone surround; first floor: a stone medallion on the brick
      arched(out, e, u, T.plinth + 0.8, T.ground - 0.6, w, 0.1)
      const mx = e.a.x + e.tx * u + e.nx * 0.12, mz = e.a.z + e.tz * u + e.nz * 0.12
      for (let k = 0; k < 8; k++) {
        const a0 = (k / 8) * 6.283, a1 = ((k + 1) / 8) * 6.283, r = 0.9, yc = (T.ground + T.eaves - 1.8) / 2
        const q = (a: number, rr: number): [number, number, number] => [mx + e.tx * Math.cos(a) * rr, yc + Math.sin(a) * rr, mz + e.tz * Math.cos(a) * rr]
        out.quad([q(0, 0), q(a0, r), q(a1, r), q(0, 0)], [e.nx, 0, e.nz], [[0, 0], [1, 0], [1, 1], [0, 1]], STONE, STUCCO)
      }
      if (isFront && j > 0) pil(out, e, 1 + step * j, T.ground + 0.4, T.eaves - 1.7, 0.9, 0.25)
    }
    if (isFront) for (const u of [0.7, e.L - 0.7]) pil(out, e, u, T.ground + 0.4, T.eaves - 1.7, 1.2, 0.3)
  }
  // roof: a low hip in slate behind the cornice
  roof(out, -hx - T.roofLip, hx + T.roofLip, -hz - T.roofLip, hz + T.roofLip, T.eaves, T.roofRise, Math.min(hz, 8), Math.min(hz, 8) - 0.001, SLATE)
  // central avant-corps
  const e = front, uc = e.L / 2, w = T.pavW, d = T.pavProj
  const P = (u: number, dd: number): { x: number; z: number } => ({ x: e.a.x + e.tx * u + e.nx * dd, z: e.a.z + e.tz * u + e.nz * dd })
  const c0 = P(uc, d - 5)
  boxAlong(out, c0.x, T.pavTop / 2, c0.z, w / 2, T.pavTop / 2, 5, e.heading, STONE, 0)
  band(out, e, uc - w / 2 - 0.3, uc + w / 2 + 0.3, 0, T.plinth, d + 0.35, STONE)
  band(out, e, uc - w / 2 - 0.3, uc + w / 2 + 0.3, T.ground - 0.3, T.ground + 0.4, d + 0.45, STONE)
  band(out, e, uc - w / 2 - 0.3, uc + w / 2 + 0.3, T.eaves - 1.8, T.eaves, d + 0.8, STONE)
  // door, and the great arched window between two pairs of columns
  panel(out, e, uc - 1.5, uc + 1.5, T.plinth, T.ground - 1.6, d + 0.06, IRON, GLASSY)
  head(out, e, uc, T.ground - 1.6, 3.0, d + 0.06, IRON, GLASSY)
  arched(out, e, uc, T.ground + 1.0, T.pavTop - 3.2, 4.8, d + 0.1, 0.5)
  for (const s of [-1, 1]) {
    arched(out, e, uc + s * 4.6, T.ground + 1.2, T.eaves - 1.6, 1.5, d + 0.1, 0.25)
    for (const dx of [2.9, 3.9]) {
      const p = P(uc + s * (dx + 0.6), d + 0.45)
      prism(out, p.x, p.z, T.plinth, T.eaves - 1.8, 0.32, 10, STONE, 0)
    }
  }
  // attic, cartouche, balustrade
  band(out, e, uc - w / 2, uc + w / 2, T.eaves, T.pavTop, d + 0.4, STONE)
  band(out, e, uc - 2.4, uc + 2.4, T.pavTop - T.atticH + 0.3, T.pavTop - 0.4, d + 0.7, [0.68, 0.64, 0.54])
  band(out, e, uc - w / 2 - 0.3, uc + w / 2 + 0.3, T.pavTop, T.pavTop + 0.7, d + 0.8, STONE)
  // dome: a drum and a flat blue-grey cap
  const dc = P(uc, -2.4)
  prism(out, dc.x, dc.z, T.pavTop + 0.7, T.pavTop + 0.7 + T.drumH, T.domeR * 1.02, 16, STONE, 0)
  dome(out, dc.x, dc.z, T.pavTop + 0.7 + T.drumH, T.domeR, T.domeH, DOME, 20)
  prism(out, dc.x, dc.z, T.pavTop + 0.7 + T.drumH + T.domeH, T.pavTop + 0.7 + T.drumH + T.domeH + 2.2, 0.1, 6, IRON, METAL)
  // an iron railing along the avenue
  box(out, 0, 0.5, -hz - 1.6, hx, 0.5, 0.03, IRON, METAL)
}
