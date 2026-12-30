// lmT32: Paris long tail (runtime/geo/landmarks/paris_lmt32.hpp). A key is added here in the same step as its dispatch row.
import { templeBoulogne as L32_templeBoulogne } from '../../src/render/landmarks/paris/protestant.ts'

type L32Entry = [string, (m: any, fit?: any) => void, any[]]
type L32H = { frameFit: (f: any) => any; rr: (hx: number, hz: number) => any[]; rrAt: (hx: number, hz: number, k: number, dx: number, dz: number) => any[] }
// fits: the design size, a ground-sloped one scaled off the design, a squat one, and one with a turned ring
export function lt32(h: L32H): L32Entry[] {
  const mk = (hx: number, hz: number, height: number): any[] => [{ hx, hz, height },
    h.frameFit({ hx: hx * 1.1, hz: hz * 0.9, height, grade: 0.5, gk: [0.4, 0.01, -0.02] }),
    { hx: hx * 0.8, hz: hz * 1.2, height: height * 0.8 },
    { hx: hx * 1.2, hz: hz * 0.8, height, ring: h.rrAt(hx * 1.2, hz * 0.8, 0.3, 1, -1) }]
  return [
    ['templeBoulogne', L32_templeBoulogne, mk(12.6, 11.3, 14)],
  ]
}
