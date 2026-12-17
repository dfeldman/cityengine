// lmT29: Paris long tail (port/geo/landmarks/paris_lmt29.hpp). A key is added here in the same step as its dispatch row.
import { mairie11e } from '../../src/render/landmarks/paris/museums/mairie-11e.ts'
import { mairie12e } from '../../src/render/landmarks/paris/museums/mairie-12e.ts'
import { mairie13e } from '../../src/render/landmarks/paris/museums/mairie-13e.ts'
import { mairie18e } from '../../src/render/landmarks/paris/museums/mairie-18e.ts'
import { mairie19e } from '../../src/render/landmarks/paris/museums/mairie-19e.ts'
import { mairie20e } from '../../src/render/landmarks/paris/museums/mairie-20e.ts'
import { hotelBehague } from '../../src/render/landmarks/paris/hotel-behague.ts'
import { hotelRoquelaure } from '../../src/render/landmarks/paris/hotel-roquelaure.ts'
import { hotelVendome } from '../../src/render/landmarks/paris/hotel-vendome.ts'
import { hotelBrienne } from '../../src/render/landmarks/paris/hotel-brienne.ts'
import { hotelMiramion } from '../../src/render/landmarks/paris/hotel-miramion.ts'
import { soubiseCourt } from '../../src/render/landmarks/paris/soubise-court.ts'
//@@IMPORTS

type Entry = [string, (m: any, fit?: any) => void, any[]]
type H = { frameFit: (f: any) => any; rr: (hx: number, hz: number) => any[]; rrAt: (hx: number, hz: number, k: number, dx: number, dz: number) => any[] }
// fits: the design size, a ground-sloped one scaled off the design, and a squat one
export function lt29(h: H): Entry[] {
  const mk = (hx: number, hz: number, height: number): any[] => [{ hx, hz, height }, h.frameFit({ hx: hx * 1.1, hz: hz * 0.9, height, grade: 0.5, gk: [0.4, 0.01, -0.02] }), { hx: hx * 0.8, hz: hz * 1.2, height: height * 0.6 }]
  const NOFIT = [{ hx: 20, hz: 20, height: 20 }]  // builders drawn in their own frame take no fit
  return [
    ['mairie11e', mairie11e, mk(24.5, 27.9, 20)], ['mairie12e', mairie12e, mk(37.8, 24.3, 22)], ['mairie13e', mairie13e, mk(40.7, 27.6, 22)],
    ['mairie18e', mairie18e, mk(20.3, 34.4, 28)], ['mairie19e', mairie19e, mk(23.6, 25.2, 22)], ['mairie20e', mairie20e, mk(44, 29.9, 24)],
    ['hotelBehague', hotelBehague, NOFIT], ['hotelRoquelaure', hotelRoquelaure, NOFIT],
    ['hotelVendome', hotelVendome, NOFIT], ['hotelBrienne', hotelBrienne, NOFIT],
    ['hotelMiramion', hotelMiramion, NOFIT],
    ['soubiseCourt', soubiseCourt, [{ hx: 30, hz: 40, height: 20 }, { hx: 12, hz: 25, height: 20 }, h.frameFit({ hx: 24, hz: 31, height: 20, gk: [0.3, 0.01, 0.02] })]],
//@@ENTRIES
  ]
}
