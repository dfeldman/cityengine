// lmT31: Paris churches and monuments (runtime/geo/landmarks/paris_lmt31.hpp). A key is added here in the same step as its dispatch row.
import { chapelleExpiatoire } from '../../src/render/landmarks/paris/monuments/chapelle-expiatoire.ts'
import { memorialDeportation } from '../../src/render/landmarks/paris/monuments/memorial-deportation.ts'
import { sainteTrinite } from '../../src/render/landmarks/paris/monuments/sainte-trinite.ts'
import { fontaineChateauEau } from '../../src/render/landmarks/paris/monuments/fontaine-chateau-eau.ts'
import { creditMunicipal } from '../../src/render/landmarks/paris/museums/credit-municipal.ts'
import { sainteRosalie } from '../../src/render/landmarks/paris/catholic/sainte-rosalie.ts'
import { saintJacquesNeuilly } from '../../src/render/landmarks/paris/catholic/saint-jacques-neuilly.ts'
import { saintJeanDeuxMoulins } from '../../src/render/landmarks/paris/catholic/saint-jean-deux-moulins.ts'
import { saintHonoreEylauNouvelle } from '../../src/render/landmarks/paris/catholic/saint-honore-eylau-nouvelle.ts'
//@@IMPORTS

type Entry = [string, (m: any, fit?: any) => void, any[]]
type H = { frameFit: (f: any) => any; rr: (hx: number, hz: number) => any[]; rrAt: (hx: number, hz: number, k: number, dx: number, dz: number) => any[] }
export function lt31(h: H): Entry[] {
  // fits: the design size, a ground-sloped one scaled off the design, and a squat one with a ring
  const mk = (hx: number, hz: number, height: number): any[] => [{ hx, hz, height }, h.frameFit({ hx: hx * 1.1, hz: hz * 0.9, height, grade: 0.5, gk: [0.4, 0.01, -0.02] }), { hx: hx * 0.8, hz: hz * 1.2, height: height * 0.6, ring: h.rr(hx * 0.8, hz * 1.2) }]
  const NOFIT = [{ hx: 20, hz: 20, height: 20 }]
  return [
    ['chapelleExpiatoire', chapelleExpiatoire, mk(18.55, 31.85, 20)], ['memorialDeportation', memorialDeportation, NOFIT],
    ['sainteTrinite', sainteTrinite, mk(11.45, 11.55, 37)], ['fontaineChateauEau', fontaineChateauEau, mk(15.2, 15.2, 10)],
    ['creditMunicipal', creditMunicipal, mk(48, 38.2, 20)], ['sainteRosalie', sainteRosalie, mk(20, 18, 17)],
    ['saintJacquesNeuilly', saintJacquesNeuilly, mk(15, 15, 13)], ['saintJeanDeuxMoulins', saintJeanDeuxMoulins, mk(60, 30, 33)],
    ['saintHonoreEylauNouvelle', saintHonoreEylauNouvelle, mk(30, 18, 22)],
//@@ENTRIES
  ]
}
