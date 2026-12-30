// lmF8: parisRecipe (kit JSON in the fit) and cloudStatues (runtime/geo/landmarks/paris_lmf8.hpp)
import { parisRecipe as lf8ParisRecipe } from '../../src/render/landmarks/paris/recipe/tower.ts'
import { cloudStatues as lf8CloudStatues } from '../../src/render/landmarks/paris/versailles/road.ts'

const lf8Poly = (n: number, hx: number, hz: number, wob: number) => Array.from({ length: n }, (_, i) => {
  const a = (i / n) * Math.PI * 2, r = 1 + wob * Math.sin(i * 2.3)
  return { x: Math.cos(a) * hx * r, z: Math.sin(a) * hz * r }
})
const LF8_KITS: any[] = [
  { wall: '#c9b48e', glass: '#4d555b', windows: 'grid', crown: 'plant' },
  { wall: '#7f98a8', glass: '#3c4a54', windows: 'curtain', crown: 'plant' },
  { wall: '#d8d4c8', windows: 'ribbon', crown: 'stepped', setback: { at: 0.6, by: 2.5 } },
  { wall: '#b8b0a0', windows: 'fins', crown: 'none', taper: 'slight', base: '#556677', baseH: 8 },
  { wall: '#a09890', windows: 'balconies', base: '#556677', setback: { at: 0.1, by: 1.5 }, taper: 'slight' },
  { wall: '#e8e4da' },
]
export const LF8 = (lm: (k: string, f: any, fit: any) => void, frameFit: (f: any) => any, rr: (hx: number, hz: number) => any) => {
  for (const kit of LF8_KITS) {
    for (const fit of [
      { hx: 14, hz: 12, height: 81, ring: lf8Poly(30, 14, 12, 0.03), kit },
      { hx: 10, hz: 10, height: 15, ring: rr(10, 10), kit },
      { hx: 12, hz: 9, height: 60, ring: lf8Poly(8, 12, 9, 0), grade: 0.8, kit },
    ]) lm('parisRecipe', (m: any, f: any) => lf8ParisRecipe(m, f, f.kit), fit)
  }
  lm('parisRecipe', (m: any, f: any) => lf8ParisRecipe(m, f, f.kit), { hx: 12, hz: 9, height: 40, ring: rr(12, 9) })
  for (const fit of [{ hx: 22, hz: 22, height: 12, ring: rr(22, 22) }, frameFit({ hx: 40, hz: 30, height: 5, grade: 0.5, gk: [0.5, 0.01, 0.02] }), { hx: 10, hz: 10, height: 0 }]) lm('cloudStatues', lf8CloudStatues, fit)
}
