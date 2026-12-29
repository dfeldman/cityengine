/**
 * George Rickey's kinetic stainless-steel sculptures in San Francisco (static pose; the wind-driven turning is not drawn).
 *  - rickeyDoubleL: Double L Excentric Gyratory (1982), Civic Center: a mast carrying two L-shaped blades on one pivot;
 *  - rickeyTwoOpenRectangles: Two Open Rectangles (Excentric), Embarcadero Center: two open tube rectangles on a mast.
 * Dimensions are estimated from Commons photos (no source gives them); every one is a constant below.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, strut, prism, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'

const STEEL: Rgb = [0.74, 0.75, 0.76]
const GRANITE: Rgb = [0.6, 0.59, 0.57]

/** Double L Excentric Gyratory, tunable */
const DL = { plinth: 0.35, mast: 8.4, pivot: 4.3, blade: 4.3, bladeW: 0.5, bladeT: 0.07, arm: 1.7, gap: 0.2 }
/** Two Open Rectangles, tunable */
const TR = { plinth: 0.3, mast: 4.6, pivot: 4.0, w: 1.6, h: 3.0, tube: 0.09, yaw: [0, 0.9], tilt: [0.25, -0.35], off: 0.22 }

function pedestal(out: MeshBuilder, half: number, h: number): number {
  box(out, 0, h / 2, 0, half, h / 2, half, GRANITE, surfaceTag('granite'))
  return h
}

export function rickeyDoubleL(out: MeshBuilder, fit: Fit): void {
  void fit
  const m = surfaceTag('metal')
  const y0 = pedestal(out, 0.9, DL.plinth)
  strut(out, [0, y0, 0], [0, y0 + DL.mast, 0], 0.12, 0.12, STEEL, m)
  const yp = y0 + DL.pivot
  for (const s of [-1, 1]) {
    const x = s * DL.gap
    // the long leg of the L, a flat blade facing along z, rising from the pivot
    strut(out, [x, yp - 0.1, 0.0], [x, yp + DL.blade, 0.0], DL.bladeT, DL.bladeW, STEEL, m)
    // the short leg, level with the pivot, pointing away from the other L
    strut(out, [x, yp, 0], [x + s * DL.arm, yp, 0], DL.bladeW, DL.bladeT, STEEL, m)
  }
}

export function rickeyTwoOpenRectangles(out: MeshBuilder, fit: Fit): void {
  void fit
  const m = surfaceTag('metal')
  const y0 = pedestal(out, 0.8, TR.plinth)
  const yp = y0 + TR.pivot
  strut(out, [0, y0, 0], [0, yp, 0], 0.14, 0.14, STEEL, m)
  for (let k = 0; k < 2; k++) {
    const ya = TR.yaw[k], ti = TR.tilt[k]
    const ux = Math.cos(ya), uz = Math.sin(ya)
    // rectangle corners in its own plane (a across, b up), rotated by tilt about the pivot, the pivot at one corner's side
    const corner = (a: number, b: number): [number, number, number] => {
      const aa = a * Math.cos(ti) - b * Math.sin(ti), bb = a * Math.sin(ti) + b * Math.cos(ti)
      return [ux * aa + uz * TR.off * (k ? -1 : 1), yp + bb, uz * aa - ux * TR.off * (k ? -1 : 1) * 0]
    }
    const W = TR.w / 2, H = TR.h / 2, cb = k ? -H * 0.35 : H * 0.35
    const P = [corner(-W, cb - H), corner(W, cb - H), corner(W, cb + H), corner(-W, cb + H)]
    for (let i = 0; i < 4; i++) strut(out, P[i], P[(i + 1) % 4], TR.tube, TR.tube, STEEL, m)
  }
  prism(out, 0, 0, yp - 0.1, yp + 0.1, 0.12, 8, STEEL, m, 0.12)
}
