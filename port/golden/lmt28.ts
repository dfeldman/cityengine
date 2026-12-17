// lmT28: big Paris venues over lmT25's shapes/shell kits (port/geo/landmarks/paris_lmt28.hpp). A key is added here in the same step as its dispatch row.
// Fits: the real placements (public/landmarks/paris/{museums,venues}.json: point + size, hx = size/2, hz = size/2, the entry's height), one with a
// ground slope (groundMid), and one outside each builder's clamp/scale range.
import { fondationLouisVuitton } from '../../src/render/landmarks/paris/museums/fondation-louis-vuitton.ts'
import { institutMondeArabe } from '../../src/render/landmarks/paris/museums/institut-monde-arabe.ts'
import { quaiBranly } from '../../src/render/landmarks/paris/museums/quai-branly.ts'
import { seineMusicale } from '../../src/render/landmarks/paris/venues/seine-musicale.ts'
import { palaisCongres } from '../../src/render/landmarks/paris/venues/palais-congres.ts'
import { citeDeLaMode } from '../../src/render/landmarks/paris/museums/cite-de-la-mode.ts'
import { plenitudeArena } from '../../src/render/landmarks/paris/venues/plenitude-arena.ts'
import { domeParis } from '../../src/render/landmarks/paris/venues/dome-paris.ts'
import { piscineVallerey } from '../../src/render/landmarks/paris/venues/vallerey.ts'
import { piscineMolitor } from '../../src/render/landmarks/paris/venues/molitor.ts'
import { stadeCoubertin } from '../../src/render/landmarks/paris/venues/coubertin.ts'

// OSM relation/1103345 outer ring, fitSnug to front, in the model frame (built fit: hx/hz - 0.05)
const VALLEREY = { hx: 28.05, hz: 42.71, height: 21, ring: [{ x: -26.96, z: 14.72 }, { x: -28.09, z: 13.59 }, { x: -28.10, z: 7.92 }, { x: -27.18, z: 6.83 }, { x: -23.78, z: 6.86 }, { x: -23.58, z: -6.88 }, { x: -27.04, z: -6.86 }, { x: -28.04, z: -7.87 }, { x: -28.04, z: -13.61 }, { x: -26.90, z: -14.76 }, { x: -23.59, z: -14.71 }, { x: -23.61, z: -32.66 }, { x: -26.75, z: -35.82 }, { x: -26.69, z: -37.85 }, { x: -21.79, z: -42.76 }, { x: -19.80, z: -42.72 }, { x: -16.72, z: -39.61 }, { x: -14.03, z: -39.60 }, { x: -14.02, z: -41.14 }, { x: -1.37, z: -41.17 }, { x: 14.02, z: -41.21 }, { x: 14.07, z: -40.39 }, { x: 14.04, z: -39.65 }, { x: 16.66, z: -39.63 }, { x: 19.77, z: -42.70 }, { x: 21.76, z: -42.73 }, { x: 26.66, z: -37.95 }, { x: 26.64, z: -35.97 }, { x: 23.52, z: -32.86 }, { x: 23.51, z: -31.49 }, { x: 23.40, z: -18.42 }, { x: 23.38, z: -14.99 }, { x: 26.87, z: -14.98 }, { x: 27.99, z: -13.85 }, { x: 27.99, z: -11.81 }, { x: 27.96, z: -9.64 }, { x: 28.01, z: -8.16 }, { x: 26.90, z: -7.05 }, { x: 23.39, z: -7.03 }, { x: 23.39, z: -4.93 }, { x: 23.41, z: 6.68 }, { x: 26.92, z: 6.66 }, { x: 28.03, z: 7.76 }, { x: 28.10, z: 9.84 }, { x: 28.06, z: 11.84 }, { x: 28.06, z: 13.49 }, { x: 26.88, z: 14.60 }, { x: 23.48, z: 14.57 }, { x: 23.67, z: 32.21 }, { x: 26.63, z: 35.55 }, { x: 26.70, z: 37.51 }, { x: 23.94, z: 40.20 }, { x: 21.80, z: 42.34 }, { x: 19.72, z: 42.40 }, { x: 19.73, z: 42.62 }, { x: 0.49, z: 42.69 }, { x: -18.88, z: 42.76 }, { x: -18.88, z: 42.58 }, { x: -21.78, z: 42.59 }, { x: -25.31, z: 39.06 }, { x: -26.69, z: 37.69 }, { x: -26.70, z: 35.21 }, { x: -24.02, z: 32.54 }, { x: -23.76, z: 14.62 }] }
// OSM relation/1309184 outer ring, fitSnug to front, in the model frame (built fit: hx/hz - 0.05)
const COUBERTIN = { hx: 69.10, hz: 61.94, height: 21, ring: [{ x: -47.76, z: 58.20 }, { x: -57.67, z: 61.60 }, { x: -59.12, z: 57.34 }, { x: -63.54, z: 58.84 }, { x: -68.79, z: 43.96 }, { x: -49.15, z: 36.70 }, { x: -67.66, z: -15.21 }, { x: -67.12, z: -16.79 }, { x: -66.74, z: -18.67 }, { x: -66.47, z: -21.98 }, { x: -66.53, z: -23.66 }, { x: -67.63, z: -23.29 }, { x: -68.03, z: -24.13 }, { x: -66.24, z: -24.79 }, { x: -66.72, z: -26.14 }, { x: -66.75, z: -26.79 }, { x: -66.57, z: -27.35 }, { x: -65.93, z: -28.06 }, { x: -65.51, z: -28.27 }, { x: -64.91, z: -28.34 }, { x: -64.50, z: -28.26 }, { x: -63.87, z: -27.92 }, { x: -63.50, z: -27.57 }, { x: -63.28, z: -26.84 }, { x: -61.89, z: -27.30 }, { x: -69.15, z: -47.69 }, { x: -28.31, z: -61.99 }, { x: -22.29, z: -45.01 }, { x: 5.18, z: -54.67 }, { x: 56.72, z: -37.51 }, { x: 59.34, z: -34.96 }, { x: 59.13, z: -34.74 }, { x: 65.51, z: -28.56 }, { x: 65.70, z: -28.76 }, { x: 69.15, z: -25.42 }, { x: 67.00, z: -8.33 }, { x: 44.61, z: 26.44 }, { x: 37.68, z: 37.22 }, { x: 9.77, z: 46.56 }, { x: 12.46, z: 53.76 }, { x: 6.53, z: 55.79 }, { x: -4.91, z: 59.79 }, { x: -7.01, z: 53.76 }, { x: -30.41, z: 61.99 }, { x: -31.70, z: 57.63 }, { x: -34.31, z: 58.61 }, { x: -35.69, z: 53.90 }, { x: -42.01, z: 56.35 }, { x: -41.77, z: 56.99 }, { x: -47.51, z: 58.97 }] }
// OSM relation/3705800 outer ring, fitSnug to front, in the model frame (built fit: hx/hz - 0.05)
const CENTQUATRE = { hx: 111.25, hz: 35.92, height: 24, ring: [{ x: -111.21, z: -35.90 }, { x: -97.50, z: -35.81 }, { x: -81.41, z: -35.85 }, { x: -33.01, z: -35.84 }, { x: -32.97, z: -33.72 }, { x: -31.00, z: -33.75 }, { x: -31.03, z: -35.83 }, { x: -1.94, z: -35.82 }, { x: 37.47, z: -35.97 }, { x: 37.55, z: -29.35 }, { x: 86.91, z: -29.09 }, { x: 86.85, z: -35.88 }, { x: 92.57, z: -35.90 }, { x: 104.42, z: -35.89 }, { x: 107.64, z: -35.88 }, { x: 108.68, z: -35.88 }, { x: 109.98, z: -0.38 }, { x: 111.30, z: 35.75 }, { x: 106.77, z: 35.97 }, { x: 86.59, z: 35.95 }, { x: 86.61, z: 29.54 }, { x: 26.98, z: 29.50 }, { x: 26.95, z: 35.96 }, { x: -31.56, z: 35.55 }, { x: -31.51, z: 33.39 }, { x: -33.57, z: 33.46 }, { x: -33.55, z: 35.54 }, { x: -71.87, z: 35.59 }, { x: -101.87, z: 35.62 }, { x: -110.87, z: 35.63 }, { x: -110.90, z: 31.85 }, { x: -110.97, z: 26.19 }, { x: -111.14, z: 12.38 }, { x: -111.30, z: -0.38 }, { x: -111.26, z: -11.94 }, { x: -111.23, z: -26.55 }, { x: -111.22, z: -32.40 }] }
// OSM relation/3950441 outer ring, fitSnug to front, in the model frame (built fit: hx/hz - 0.05)
const MOLITOR = { hx: 73.05, hz: 27.60, height: 13, ring: [{ x: 68.67, z: -22.03 }, { x: 68.89, z: -22.06 }, { x: 69.44, z: -22.12 }, { x: 70.48, z: -21.93 }, { x: 71.45, z: -21.47 }, { x: 71.87, z: -21.14 }, { x: 72.82, z: -19.84 }, { x: 73.10, z: -18.80 }, { x: 73.10, z: -18.27 }, { x: 72.95, z: -17.21 }, { x: 72.49, z: -16.24 }, { x: 72.14, z: -15.82 }, { x: 70.88, z: -14.89 }, { x: 69.82, z: -14.60 }, { x: 70.28, z: -12.04 }, { x: 68.40, z: -11.73 }, { x: 68.87, z: -9.14 }, { x: 62.68, z: -7.97 }, { x: 62.85, z: -6.90 }, { x: 60.22, z: -6.43 }, { x: 60.27, z: -6.26 }, { x: 26.99, z: 5.74 }, { x: -19.28, z: 22.63 }, { x: -32.70, z: 27.65 }, { x: -39.00, z: 25.58 }, { x: -45.94, z: 23.28 }, { x: -68.98, z: -9.00 }, { x: -67.21, z: -12.26 }, { x: -69.98, z: -16.47 }, { x: -70.64, z: -17.45 }, { x: -70.82, z: -18.19 }, { x: -70.49, z: -19.19 }, { x: -73.10, z: -20.59 }, { x: -72.06, z: -22.63 }, { x: -71.04, z: -24.61 }, { x: -68.45, z: -23.27 }, { x: -68.03, z: -23.83 }, { x: -67.11, z: -24.35 }, { x: -66.08, z: -24.49 }, { x: -66.03, z: -25.73 }, { x: -63.50, z: -25.75 }, { x: -63.50, z: -24.45 }, { x: -61.29, z: -24.58 }, { x: -59.54, z: -27.65 }, { x: -31.65, z: -27.45 }, { x: -0.13, z: -27.22 }, { x: 31.52, z: -26.98 }, { x: 56.56, z: -26.80 }, { x: 56.60, z: -26.50 }, { x: 59.35, z: -27.00 }, { x: 59.52, z: -25.94 }, { x: 65.60, z: -27.04 }, { x: 66.13, z: -24.36 }, { x: 68.04, z: -24.73 }] }

type Entry = [string, (m: any, fit?: any) => void, any[]]
type H = { frameFit: (f: any) => any }
export function lt28(h: H): Entry[] {
  const pt = (w: number, d: number, height: number): any[] => [{ hx: w / 2, hz: d / 2, height },
    h.frameFit({ hx: w / 2, hz: d / 2, height, grade: 0.6, gk: [0.4, 0.01, -0.02] }), { hx: w / 4, hz: d * 0.8, height }]
  return [
    ['fondationLouisVuitton', fondationLouisVuitton, pt(122, 57, 46)],
    ['institutMondeArabe', institutMondeArabe, pt(77, 35, 31)],
    ['quaiBranly', quaiBranly, pt(209, 85, 26)],
    ['seineMusicale', seineMusicale, pt(338, 101.8, 24)],
    ['palaisCongres', palaisCongres, pt(173.6, 181.2, 40)],
    ['citeDeLaMode', citeDeLaMode, [...pt(175.2, 40.3, 23), { hx: 0, hz: 0, height: 23 }]],
    ['plenitudeArena', plenitudeArena, [...pt(201.4, 165, 49), { hx: 100, hz: 80, height: 0 }]],
    ['domeParis', domeParis, pt(80, 71, 29)],
    // the footprint builders (towerRing(fit)): the real OSM ring, the same with a slope, and the plain box
    ...(['piscineVallerey', 'piscineMolitor', 'stadeCoubertin'] as const).map((k, i): Entry => {
      const R = [VALLEREY, MOLITOR, COUBERTIN][i]
      const f = [piscineVallerey, piscineMolitor, stadeCoubertin][i]
      return [k, f, [R, h.frameFit({ ...R, grade: 0.5, gk: [0.3, 0.01, 0.02] }), { hx: R.hx, hz: R.hz, height: R.height }]]
    }),
  ]
}
