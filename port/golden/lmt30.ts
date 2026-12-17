// lmT30: Paris long tail (port/geo/landmarks/paris_lmt30.hpp). A key is added here in the same step as its dispatch row.
// Fits: the real placements (public/landmarks/paris*.json: point + size, hx = size/2, the entry's height), one with a ground slope, one outside the clamp range.
import { centQuatre } from '../../src/render/landmarks/paris/venues/cent-quatre.ts'
import { hallesGarden } from '../../src/render/landmarks/paris/venues/halles-garden.ts'
import { hexagoneBalard } from '../../src/render/landmarks/paris/museums/hexagone-balard.ts'
import { stadeCharlety } from '../../src/render/landmarks/paris/venues/charlety.ts'
import { canyoneaustrate } from '../../src/render/landmarks/fountains/canyoneaustrate.ts'
//@@IMPORTS

// OSM relation/3705800 outer ring, fitSnug to front, in the model frame (built fit: hx/hz - 0.05)
const CENTQUATRE = { hx: 111.25, hz: 35.92, height: 24, ring: [{ x: -111.21, z: -35.90 }, { x: -97.50, z: -35.81 }, { x: -81.41, z: -35.85 }, { x: -33.01, z: -35.84 }, { x: -32.97, z: -33.72 }, { x: -31.00, z: -33.75 }, { x: -31.03, z: -35.83 }, { x: -1.94, z: -35.82 }, { x: 37.47, z: -35.97 }, { x: 37.55, z: -29.35 }, { x: 86.91, z: -29.09 }, { x: 86.85, z: -35.88 }, { x: 92.57, z: -35.90 }, { x: 104.42, z: -35.89 }, { x: 107.64, z: -35.88 }, { x: 108.68, z: -35.88 }, { x: 109.98, z: -0.38 }, { x: 111.30, z: 35.75 }, { x: 106.77, z: 35.97 }, { x: 86.59, z: 35.95 }, { x: 86.61, z: 29.54 }, { x: 26.98, z: 29.50 }, { x: 26.95, z: 35.96 }, { x: -31.56, z: 35.55 }, { x: -31.51, z: 33.39 }, { x: -33.57, z: 33.46 }, { x: -33.55, z: 35.54 }, { x: -71.87, z: 35.59 }, { x: -101.87, z: 35.62 }, { x: -110.87, z: 35.63 }, { x: -110.90, z: 31.85 }, { x: -110.97, z: 26.19 }, { x: -111.14, z: 12.38 }, { x: -111.30, z: -0.38 }, { x: -111.26, z: -11.94 }, { x: -111.23, z: -26.55 }, { x: -111.22, z: -32.40 }] }

type Entry = [string, (m: any, fit?: any) => void, any[]]
type H = { frameFit: (f: any) => any; rr: (hx: number, hz: number) => any[]; rrAt: (hx: number, hz: number, k: number, dx: number, dz: number) => any[] }
export function lt30(h: H): Entry[] {
  const pt = (w: number, d: number, height: number): any[] => [{ hx: w / 2, hz: d / 2, height },
    h.frameFit({ hx: w / 2, hz: d / 2, height, grade: 0.6, gk: [0.4, 0.01, -0.02] }), { hx: w / 4, hz: d * 0.8, height }]
  return [
    // off until the port matches (see paris_lmt30.hpp): ['centQuatre', centQuatre, [CENTQUATRE, h.frameFit({ ...CENTQUATRE, grade: 0.5, gk: [0.3, 0.01, 0.02] }), { hx: 140, hz: 12, height: 24 }]],
    ['hallesGarden', hallesGarden, [...pt(320, 260, 2), h.frameFit({ hx: 160, hz: 130, height: 2, gk: [0.2, 0.004, -0.003] })]],
    ['hexagoneBalard', hexagoneBalard, pt(271.9, 169.4, 44)],
    ['stadeCharlety', stadeCharlety, [...pt(220, 184, 31), { hx: 150, hz: 100, height: 31 }]],
    ['canyoneaustrate', canyoneaustrate, pt(42, 42, 5)],
//@@ENTRIES
  ]
}
