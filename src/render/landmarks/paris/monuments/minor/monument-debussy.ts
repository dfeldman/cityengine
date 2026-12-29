import { MeshBuilder } from '../../../../buildings.ts'
import { box, type Rgb } from '../../../../models.ts'
import { hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { surfaceTag } from '../../../../cartoon-material.ts'
import { signText } from '../../../parts.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'
import { Relief, figure, smallFigure } from '../../minor/sculpt.ts'

/*
 * LE MONUMENT A CLAUDE DEBUSSY (Jardin Claude-Debussy, Boulevard Lannes, Paris 16e; Wikidata Q23593768; Jan and Joël
 * Martel, 1932): a stone portico at the head of a long pool. Four deep piers under a flat slab; between the inner two a
 * solid panel carved on both faces, in each outer bay an inscribed block carrying a standing figure (Modly
 * `debussy-violinist` on −x, `debussy-lyre` on +x, attached in paris-statues.json at VIOLINIST_AT / LYRE_AT).
 *
 * Frame: −z is the pool side (bearing ~120, SE: the face of Commons "Fontaine Debussy dans le jardin Debussy (Paris).jpg",
 * a tall draped figure in relief, CLAUDE DEBUSSY / MUSICIEN FRANÇAIS on the blocks' cornices, the blocks' faces stained
 * dark); +z the garden side toward the boulevard (the owner's photograph, 2026-12-11: the orchestra, choir, organ and
 * pianist in relief over an inscription with a stave of music, the blocks' backs carved with the list of works).
 * x across, y up from the ground (G). Placed on OSM way/81130655 (9.9 × 1.7 m); every height is scaled by eye off the
 * two photographs against that width, not surveyed.
 */
export const HX = 4.96
export const HZ = 0.86

// tunables: plan (x half-widths out from the centre) and heights above the ground
const X_PANEL = 1.45        // the carved centre panel
const X_INNER = 2.15        // the inner piers' outer faces
const X_BAY = 4.1           // the outer piers' inner faces
const PIER_Z = HZ           // piers run the full depth
const PANEL_Z = 0.6         // the panel and the blocks stand back from the piers' faces
const H = 7.1               // top of the slab
const SLAB = 0.4            // slab thickness
const SLAB_OUT = 0.06       // slab overhang
const BLOCK_H = 2.5         // inscribed block, to the cornice
const CORNICE_H = 0.25, CORNICE_OUT = 0.06
const FOOT_H = 0.35         // the darker weathered foot
export const VIOLINIST_AT: [number, number, number] = [-(X_INNER + X_BAY) / 2, G + BLOCK_H + CORNICE_H, 0]
export const LYRE_AT: [number, number, number] = [(X_INNER + X_BAY) / 2, G + BLOCK_H + CORNICE_H, 0]

const STONE: Rgb = hex('#c9c4b7')
const FOOT: Rgb = hex('#a9a594')
const STAIN: Rgb = hex('#8a8569')       // the pool-side blocks' faces, dark with damp
const LETTER: Rgb = hex('#77756c')
const smooth = surfaceTag('stucco')

const slab = (q: MeshBuilder, x0: number, x1: number, z0: number, z1: number, y0: number, y1: number, c: Rgb): void =>
  box(q, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, c, smooth)

/** rows of carved text: thin dark bars on a face at z (facing −z), widths as fractions of w */
function lines(q: MeshBuilder, cx: number, w: number, z: number, y0: number, y1: number, rows: number[]): void {
  const step = (y1 - y0) / rows.length
  rows.forEach((f, i) => {
    if (f <= 0) return
    const yc = y1 - step * (i + 0.5), lw = w * f
    slab(q, cx - w / 2, cx - w / 2 + lw, z - 0.012, z, yc - step * 0.22, yc + step * 0.22, LETTER)
  })
}

/** the parts that are the same seen from either side: piers, slab, blocks, the panel's core */
function core(q: MeshBuilder): void {
  const y = (v: number): number => G + v
  for (const s of [-1, 1]) {
    for (const [a, b] of [[X_BAY, HX], [X_PANEL, X_INNER]]) {
      const x0 = s < 0 ? -b : a, x1 = s < 0 ? -a : b
      slab(q, x0, x1, -PIER_Z, PIER_Z, y(FOOT_H), y(H - SLAB), STONE)
      slab(q, x0 - 0.01, x1 + 0.01, -PIER_Z - 0.01, PIER_Z + 0.01, y(0), y(FOOT_H), FOOT)
    }
    // the inscribed block in the bay, its cornice the statue's ledge
    const bx0 = s < 0 ? -X_BAY : X_INNER, bx1 = s < 0 ? -X_INNER : X_BAY
    slab(q, bx0, bx1, -PANEL_Z, PANEL_Z, y(0), y(BLOCK_H), STONE)
    slab(q, bx0, bx1, -PANEL_Z - CORNICE_OUT, PANEL_Z + CORNICE_OUT, y(BLOCK_H), y(BLOCK_H + CORNICE_H), shade(STONE, 1.03))
  }
  slab(q, -X_PANEL, X_PANEL, -PANEL_Z, PANEL_Z, y(0), y(H - SLAB), STONE)
  slab(q, -HX - SLAB_OUT, HX + SLAB_OUT, -PIER_Z - SLAB_OUT, PIER_Z + SLAB_OUT, y(H - SLAB), y(H), shade(STONE, 0.97))
}

/** the pool side, drawn on −z */
function poolSide(q: MeshBuilder): void {
  const z = -PANEL_Z
  // the blocks' damp faces
  for (const s of [-1, 1]) {
    const cx = s * (X_INNER + X_BAY) / 2, w = X_BAY - X_INNER - 0.24
    slab(q, cx - w / 2, cx + w / 2, z - 0.015, z, G + 0.25, G + BLOCK_H - 0.12, STAIN)
  }
  // the relief: a tall draped figure raising a lyre, waves at her feet, a disc and boughs about her
  const r = new Relief(q, 0, G, z, STONE, 0.35)
  figure(r, {
    hip: [-0.15, 3.1, 0.14], chest: [-0.1, 4.45, 0.16], head: [-0.05, 5.4, 0.15], k: 0.46,
    armL: [[-0.75, 4.0, 0.16], [-0.55, 3.35, 0.2]], armR: [[0.55, 4.95, 0.16], [0.75, 5.7, 0.18]],
  })
  // her robe, one smooth sheet to the feet (a pleated drape shaded black under the material's sun band)
  r.loft([
    { c: [-0.15, 3.05, 0.12], rx: 0.5, rw: 0.14 },
    { c: [-0.17, 2.0, 0.12], rx: 0.52, rw: 0.13 },
    { c: [-0.2, 0.9, 0.1], rx: 0.6, rw: 0.11 },
    { c: [-0.2, 0.45, 0.08], rx: 0.66, rw: 0.09 },
  ], 8)
  r.disc([0.85, 5.95, 0.08], 0.38, 0.08, 12)                    // the lyre she holds up
  r.tube([0.62, 5.62, 0.14], [0.62, 6.25, 0.14], 0.035, 0.035, 4)
  r.tube([1.08, 5.62, 0.14], [1.08, 6.25, 0.14], 0.035, 0.035, 4)
  r.disc([-0.85, 1.25, 0.06], 0.42, 0.07, 14)                   // a sun low on the left
  for (let i = 0; i < 4; i++) {                                 // waves along the foot
    const v = 0.35 + i * 0.32
    r.tube([0.35, v, 0.06], [1.3, v + 0.18, 0.06], 0.07, 0.05, 4, 0.6, true)
  }
  r.fan([-1.2, 6.5, 0.05], -1.2, -0.2, 0.7, 6, 0.1)         // boughs, top left
  r.wing([0.95, 2.6, 0.08], 1.1, 2.2, 1.1, 7)                   // a flourish of sound to the right
}

/** the garden side, drawn on −z in its own frame and turned round */
function gardenSide(q: MeshBuilder): void {
  const z = -PANEL_Z
  const RZ = 2.7     // the relief's foot; the inscription below
  const r = new Relief(q, 0, G, z, STONE, 0.3)
  r.wing([-1.0, 5.9, 0.06], 0.3, 1.5, 0.9, 8)                  // flames / wings, top left
  r.disc([0.72, 5.55, 0.06], 0.55, 0.1, 16)                    // the moon, top right
  r.lump([0.9, 5.65, 0.16], 0.32, 0.4, 0.08, 6, true, 2)
  for (let i = 0; i < 6; i++) {                                // organ pipes
    const u = -0.55 + i * 0.14, top = 5.15 - Math.abs(i - 2.5) * 0.12
    r.tube([u, 4.1, 0.05], [u, top, 0.05], 0.045, 0.045, 4, 0.6, true)
  }
  for (let row = 0; row < 2; row++) {                          // the choir's heads
    for (let i = 0; i < 9; i++) {
      const u = -1.25 + i * 0.3 + (row ? 0.15 : 0)
      r.lump([u, 4.0 - row * 0.3, 0.08], 0.1, 0.12, 0.08, 5, true, 2)
    }
  }
  for (let i = 0; i < 4; i++) smallFigure(r, -1.15 + i * 0.3, RZ + 0.05, 1.0, i, 0.06)   // the orchestra
  // the grand piano: its raised lid across the bottom right, the pianist at the keys
  r.face([0.2, RZ + 0.15, 0.04], [1.38, RZ + 0.15, 0.04], [1.38, RZ + 1.35, 0.14], [0.2, RZ + 0.45, 0.14], [0, -0.2, 1])
  smallFigure(r, 0.05, RZ + 0.05, 0.9, 1, 0.12)
  // the inscription and its stave
  lines(q, 0, 2.6, z, G + 0.4, G + RZ - 0.1, [0.95, 0.9, 0.7, 0.25, 0, 0, 0.85, 0.9, 0.9, 0.6, 0.4])
  for (let i = 0; i < 5; i++) slab(q, -0.9, 0.9, z - 0.01, z, G + 1.95 + i * 0.04, G + 1.965 + i * 0.04, LETTER)
  // the list of works on the blocks' backs
  for (const s of [-1, 1]) {
    const cx = s * (X_INNER + X_BAY) / 2
    lines(q, cx, X_BAY - X_INNER - 0.2, z, G + 0.15, G + BLOCK_H - 0.08, [0.95, 0.9, 0.95, 0.85, 0.95, 0.9, 0.95, 0.9, 0.85, 0.95, 0.9, 0.95, 0.8, 0.9, 0.95, 0.6])
  }
  // the pool side's cornice names, which face +z here and so −z once turned; x mirrors with the turn
  signText(q, 'CLAUDE DEBUSSY', (X_INNER + X_BAY) / 2, G + BLOCK_H + CORNICE_H / 2, PANEL_Z + CORNICE_OUT + 0.005, 0.13, LETTER)
  signText(q, 'MUSICIEN FRANÇAIS', -(X_INNER + X_BAY) / 2, G + BLOCK_H + CORNICE_H / 2, PANEL_Z + CORNICE_OUT + 0.005, 0.13, LETTER)
}

/** append b to out turned half round y (x → −x, z → −z) */
function turned(out: MeshBuilder, b: MeshBuilder): void {
  const base = out.positions.length / 3
  for (let i = 0; i < b.positions.length; i += 3) {
    out.positions.push(-b.positions[i], b.positions[i + 1], -b.positions[i + 2])
    out.normals.push(-b.normals[i], b.normals[i + 1], -b.normals[i + 2])
  }
  for (const u of b.uvs) out.uvs.push(u)
  for (const c of b.colors) out.colors.push(c)
  for (const i of b.indices) out.indices.push(base + i)
}

function draw(q: MeshBuilder): void {
  core(q)
  poolSide(q)
  const back = new MeshBuilder()
  gardenSide(back)
  turned(q, back)
}

export function monumentDebussy(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
