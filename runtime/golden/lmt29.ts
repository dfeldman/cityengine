// lmT29: Paris long tail (runtime/geo/landmarks/paris_lmt29.hpp). A key is added here in the same step as its dispatch row.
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
import { hotelColbertTorcy } from '../../src/render/landmarks/paris/hotel-colbert-torcy.ts'
import { hotelGunsburg } from '../../src/render/landmarks/paris/hotel-gunsburg.ts'
import { hotelPotocki } from '../../src/render/landmarks/paris/hotel-potocki.ts'
import { hotelSaintFlorentin } from '../../src/render/landmarks/paris/hotel-saint-florentin.ts'
import { hotelGaillard } from '../../src/render/landmarks/paris/hotel-gaillard.ts'
import { hotelCastries } from '../../src/render/landmarks/paris/hotel-castries.ts'
import { hotelLandolfoCarcano } from '../../src/render/landmarks/paris/hotel-landolfo-carcano.ts'
import { hotelRohan } from '../../src/render/landmarks/paris/hotel-rohan.ts'
import { hotelMercyArgenteau } from '../../src/render/landmarks/paris/hotel-mercy-argenteau.ts'
import { vosgesGarden } from '../../src/render/landmarks/paris/vosges-garden.ts'
import { synagogueGuimard } from '../../src/render/landmarks/paris/synagogue-guimard.ts'
import { synagogueBoulogne } from '../../src/render/landmarks/paris/synagogue-boulogne.ts'
import { leMonde } from '../../src/render/landmarks/paris/rivegauche/le-monde.ts'
import { hallePajol } from '../../src/render/landmarks/paris/minor/halle-pajol.ts'
import { maisonRose } from '../../src/render/landmarks/paris/montmartre/maison-rose.ts'
import { placeDuTertre } from '../../src/render/landmarks/paris/montmartre/place-du-tertre.ts'
import { curvedTerraces } from '../../src/render/landmarks/paris/montmartre/curved-terraces.ts'
import { cinematheque } from '../../src/render/landmarks/paris/rivegauche/cinematheque.ts'
import { grandeRotonde } from '../../src/render/landmarks/paris/rivegauche/rotonde.ts'
import { placeVosges } from '../../src/render/landmarks/paris/place-vosges.ts'
import { placeVendome } from '../../src/render/landmarks/paris/place-vendome.ts'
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
    ['hotelColbertTorcy', hotelColbertTorcy, NOFIT],
    ['hotelGunsburg', hotelGunsburg, NOFIT],
    ['hotelPotocki', hotelPotocki, NOFIT],
    ['hotelSaintFlorentin', hotelSaintFlorentin, NOFIT],
    ['hotelGaillard', hotelGaillard, NOFIT],
    ['hotelCastries', hotelCastries, NOFIT],
    ['hotelLandolfoCarcano', hotelLandolfoCarcano, NOFIT],
    ['hotelRohan', hotelRohan, NOFIT],
    ['hotelMercyArgenteau', hotelMercyArgenteau, NOFIT],
    ['vosgesGarden', vosgesGarden, NOFIT],
    ['synagogueGuimard', synagogueGuimard, mk(7, 8, 21)],
    ['synagogueBoulogne', synagogueBoulogne, mk(9, 16, 14)],
    ['leMonde', leMonde, mk(69.8, 23.2, 30)],
    ['hallePajol', hallePajol, mk(20.55, 70.3, 15)], ['maisonRose', maisonRose, NOFIT],
    ['placeDuTertre', placeDuTertre, mk(30, 30, 5)],
    ['curvedTerraces', curvedTerraces, [...mk(38, 14, 28), { hx: 38, hz: 14, height: 28, ring: [...Array.from({ length: 9 }, (_, i) => ({ x: Math.cos(Math.PI * (1 - i / 8)) * 38, z: -14 + Math.sin(Math.PI * (i / 8)) * -4 })), { x: 38, z: 14 }, { x: -38, z: 14 }] }]],
    ['cinematheque', cinematheque, mk(28.4, 35.9, 33)], ['grandeRotonde', grandeRotonde, mk(17.05, 16.4, 26)],
    ['placeVosges', placeVosges, NOFIT], ['placeVendome', placeVendome, NOFIT],
//@@ENTRIES
  ]
}
