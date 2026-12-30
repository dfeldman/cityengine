// lmF6: Paris churches, fountains (runtime/geo/landmarks/paris_lmf6.hpp). A key is added here in the same step as its dispatch row.
import { chapelleDeConflans } from '../../src/render/landmarks/paris/catholic/chapelle-de-conflans.ts'
import { chapelleSaintSauveur } from '../../src/render/landmarks/paris/catholic/chapelle-saint-sauveur.ts'
import { immaculeeConceptionBoulogne } from '../../src/render/landmarks/paris/catholic/immaculee-conception-boulogne.ts'
import { maisonEphrem } from '../../src/render/landmarks/paris/catholic/maison-ephrem.ts'
import { notreDameArcheAlliance } from '../../src/render/landmarks/paris/catholic/notre-dame-arche-alliance.ts'
import { chapelleSainteJeanneDArc } from '../../src/render/landmarks/paris/catholic/chapelle-sainte-jeanne-d-arc.ts'
import { notreDameDeLAssomption } from '../../src/render/landmarks/paris/catholic/notre-dame-de-l-assomption.ts'
import { notreDameDeLaCroix } from '../../src/render/landmarks/paris/catholic/notre-dame-de-la-croix.ts'
import { notreDameDeLaGare } from '../../src/render/landmarks/paris/catholic/notre-dame-de-la-gare.ts'
import { notreDameDeClignancourt } from '../../src/render/landmarks/paris/catholic/notre-dame-clignancourt.ts'
import { notreDameDesChamps } from '../../src/render/landmarks/paris/catholic/notre-dame-des-champs.ts'
import { notreDameDuTravail } from '../../src/render/landmarks/paris/catholic/notre-dame-du-travail.ts'
import { saintJacquesHautPas } from '../../src/render/landmarks/paris/catholic/saint-jacques-haut-pas.ts'
import { saintJosephDesNations } from '../../src/render/landmarks/paris/catholic/saint-joseph-des-nations.ts'
import { saintAntoineQuinzeVingts } from '../../src/render/landmarks/paris/catholic/saint-antoine-quinze-vingts.ts'
import { saintJeanBaptisteBelleville } from '../../src/render/landmarks/paris/catholic/saint-jean-baptiste-belleville.ts'
import { saintThomasAquin } from '../../src/render/landmarks/paris/catholic/saint-thomas-d-aquin.ts'
import { sainteCecileBoulogne } from '../../src/render/landmarks/paris/catholic/sainte-cecile-boulogne.ts'
import { sainteJeanneDeChantal } from '../../src/render/landmarks/paris/catholic/sainte-jeanne-de-chantal.ts'
import { saintMarieBatignolles } from '../../src/render/landmarks/paris/catholic/sainte-marie-batignolles.ts'
import { fontaineDuPalmier } from '../../src/render/landmarks/paris/monuments/fontaine-palmier.ts'
import { fontaineQuatreSaisons } from '../../src/render/landmarks/paris/monuments/fontaine-quatre-saisons.ts'
import { fontaineSaintSulpice } from '../../src/render/landmarks/paris/monuments/fontaine-saint-sulpice.ts'
import { fontaineVarsovie } from '../../src/render/landmarks/paris/monuments/fontaine-varsovie.ts'
import { fontaineStravinsky } from '../../src/render/landmarks/paris/monuments/fontaine-stravinsky.ts'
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
    ['immaculeeConceptionBoulogne', immaculeeConceptionBoulogne, mk(14, 15, 14)],
    ['maisonEphrem', maisonEphrem, mk(14, 20, 20)],
['notreDameArcheAlliance', notreDameArcheAlliance, mk(9.5, 9.5, 24)],
    ['chapelleSainteJeanneDArc', chapelleSainteJeanneDArc, mk(10, 12, 18)],
    ['notreDameDeLAssomption', notreDameDeLAssomption, mk(10, 12, 18)],
    ['notreDameDeLaCroix', notreDameDeLaCroix, mk(10, 12, 18)],
    ['notreDameDeLaGare', notreDameDeLaGare, mk(10, 12, 18)],
    ['notreDameDeClignancourt', notreDameDeClignancourt, mk(10, 12, 18)],
    ['notreDameDesChamps', notreDameDesChamps, mk(10, 12, 18)],
    ['notreDameDuTravail', notreDameDuTravail, mk(10, 12, 18)],
    ['saintJacquesHautPas', saintJacquesHautPas, mk(10, 12, 18)],
    ['saintJosephDesNations', saintJosephDesNations, mk(10, 12, 18)],
    ['saintAntoineQuinzeVingts', saintAntoineQuinzeVingts, mk(10, 12, 18)],
    ['saintJeanBaptisteBelleville', saintJeanBaptisteBelleville, mk(10, 12, 18)],
    ['saintThomasAquin', saintThomasAquin, mk(10, 12, 18)],
    ['sainteCecileBoulogne', sainteCecileBoulogne, mk(10, 12, 18)],
    ['sainteJeanneDeChantal', sainteJeanneDeChantal, mk(10, 12, 18)],
    ['saintMarieBatignolles', saintMarieBatignolles, mk(10, 12, 18)],
    ['fontaineDuPalmier', fontaineDuPalmier, mk(10, 12, 18)],
    ['fontaineQuatreSaisons', fontaineQuatreSaisons, mk(10, 12, 18)],
    ['fontaineSaintSulpice', fontaineSaintSulpice, mk(10, 12, 18)],
    ['fontaineVarsovie', fontaineVarsovie, mk(10, 12, 18)],
    ['fontaineStravinsky', fontaineStravinsky, mk(10, 12, 18)],
//@@ENTRIES
  ]
}
