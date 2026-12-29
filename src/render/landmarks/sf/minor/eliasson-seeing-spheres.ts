/**
 * SEEING SPHERES (Olafur Eliasson, 2019), the east plaza of Chase Center: five polished stainless-steel spheres, each
 * 4.8 m across and ~4.7 m high, on a ring ~22 m across (Dezeen, Studio Olafur Eliasson: "4.8 x 22 x 22 m"). Built as full
 * mirror spheres sitting on a thin dark foot; their ring orientation is a guess (RING_PHASE).
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { lathe, prism, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'

const COUNT = 5
const SPHERE_R = 2.4         // m (4.8 m across)
const RING_R = 8.6           // m, centre of the ring to a sphere's centre: 22 m overall = 2 * (8.6 + 2.4)
const RING_PHASE = 0.3       // rad, where the first sphere stands (guess)
const FOOT_R = 0.9           // the flat the sphere is cut to at its base
const FOOT_H = 0.15
const LAT_STEPS = 14
const SIDES = 28
const STEEL: Rgb = [0.88, 0.9, 0.93]
const FOOT: Rgb = [0.3, 0.3, 0.32]

export function eliassonSeeingSpheres(out: MeshBuilder, _fit: Fit): void {
  void _fit
  // sphere profile from the flat foot over the equator to the top pole
  const a0 = Math.asin(-0.95), prof: [number, number][] = []
  for (let i = 0; i <= LAT_STEPS; i++) {
    const a = a0 + ((Math.PI / 2 - a0) * i) / LAT_STEPS         // latitude, a0 .. pi/2
    prof.push([Math.max(0.02, SPHERE_R * Math.cos(a)), SPHERE_R * Math.sin(a)])
  }
  const cy = SPHERE_R * 0.95 + FOOT_H                            // the centre's height over the plaza
  for (let k = 0; k < COUNT; k++) {
    const a = RING_PHASE + (k / COUNT) * Math.PI * 2
    const x = Math.cos(a) * RING_R, z = Math.sin(a) * RING_R
    prism(out, x, z, 0, FOOT_H, FOOT_R, 12, FOOT, surfaceTag('metal'))
    lathe(out, x, z, prof.map(([r, y]) => [r, y + cy] as [number, number]), SIDES, STEEL, surfaceTag('metal'), { capBottom: true })
  }
}
