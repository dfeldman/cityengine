/**
 * POINT OF INFINITY (Hiroshi Sugimoto, 2023, Q120108192), the top of Yerba Buena Island: a 21 m spire, a surface of
 * revolution that tapers hyperbolically to a point; the lower 5.6 m (18.5 ft) is eight glass-fibre-reinforced concrete
 * panels, the rest polished stainless steel (Wikipedia / SF Standard / KQED). Base width is not published: BASE_R is
 * a guess from photos (about 1 m across at the top of the concrete, ~2.4 m at the foot).
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { lathe, prism, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'

const HEIGHT = 21           // m
const BASE_R = 1.2          // radius at the foot, m (guess)
const TAPER = 2.6           // r = BASE_R * (1 - t)^TAPER: larger = needle-like
const TIP_R = 0.03
const CONCRETE_H = 5.6      // m, the GFRC panel section
const STEPS = 28
const SIDES = 20
const PAD_R = 3.2           // the paved round under it
const CONCRETE: Rgb = [0.72, 0.71, 0.68]
const STEEL: Rgb = [0.86, 0.88, 0.9]
const PAD: Rgb = [0.6, 0.6, 0.58]

const rAt = (y: number): number => Math.max(TIP_R, BASE_R * Math.pow(1 - y / HEIGHT, TAPER))

export function sugimotoPointOfInfinity(out: MeshBuilder, _fit: Fit): void {
  void _fit
  prism(out, 0, 0, 0, 0.12, PAD_R, 24, PAD, surfaceTag('concrete'))
  const lower: [number, number][] = [], upper: [number, number][] = []
  for (let i = 0; i <= STEPS; i++) {
    const y = 0.12 + (CONCRETE_H * i) / STEPS
    lower.push([rAt(y - 0.12), y])
  }
  lathe(out, 0, 0, lower, SIDES, CONCRETE, surfaceTag('concrete'), { capBottom: false, capTop: false })
  const n = STEPS * 2
  for (let i = 0; i <= n; i++) {
    const t = i / n
    const y = 0.12 + CONCRETE_H + (HEIGHT - CONCRETE_H) * (1 - Math.pow(1 - t, 1.5))   // denser samples near the tip
    upper.push([rAt(y - 0.12 > HEIGHT ? HEIGHT : y - 0.12), y])
  }
  lathe(out, 0, 0, upper, SIDES, STEEL, surfaceTag('metal'), { capBottom: false })
}
