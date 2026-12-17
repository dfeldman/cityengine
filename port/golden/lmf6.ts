// lmF6: Paris churches, fountains (port/geo/landmarks/paris_lmf6.hpp). A key is added here in the same step as its dispatch row.
import { chapelleDeConflans } from '../../src/render/landmarks/paris/catholic/chapelle-de-conflans.ts'
import { chapelleSaintSauveur } from '../../src/render/landmarks/paris/catholic/chapelle-saint-sauveur.ts'
import { chapelleSainteJeanneDArc } from '../../src/render/landmarks/paris/catholic/chapelle-sainte-jeanne-d-arc.ts'
import { immaculeeConceptionBoulogne } from '../../src/render/landmarks/paris/catholic/immaculee-conception-boulogne.ts'
import { maisonEphrem } from '../../src/render/landmarks/paris/catholic/maison-ephrem.ts'
import { notreDameArcheAlliance } from '../../src/render/landmarks/paris/catholic/notre-dame-arche-alliance.ts'
//@@IMPORTS

type Entry = [string, (m: any, fit?: any) => void, any[]]
type H = { frameFit: (f: any) => any; rr: (hx: number, hz: number) => any[]; rrAt: (hx: number, hz: number, k: number, dx: number, dz: number) => any[] }
export function lf6(h: H): Entry[] {
  const mk = (hx: number, hz: number, height: number): any[] => [{ hx, hz, height }, h.frameFit({ hx: hx * 1.1, hz: hz * 0.9, height, grade: 0.5, gk: [0.4, 0.01, -0.02] }), { hx: hx * 0.8, hz: hz * 1.2, height: height * 0.6, ring: h.rr(hx * 0.8, hz * 1.2) }]
  const NOFIT = [{ hx: 20, hz: 20, height: 20 }]
  void mk; void NOFIT
  return [
    ['chapelleDeConflans', chapelleDeConflans, mk(10, 12, 18)],
['chapelleSaintSauveur', chapelleSaintSauveur, mk(10, 12, 18)],
    ['chapelleSainteJeanneDArc', chapelleSainteJeanneDArc, mk(10, 12, 18)],
    ['immaculeeConceptionBoulogne', immaculeeConceptionBoulogne, mk(14, 15, 14)],
    ['maisonEphrem', maisonEphrem, mk(14, 20, 20)],
['notreDameArcheAlliance', notreDameArcheAlliance, mk(9.5, 9.5, 24)],
//@@ENTRIES
  ]
}
