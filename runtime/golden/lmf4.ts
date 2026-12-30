// lmF4: Paris long tail (runtime/geo/landmarks/paris_lmf4.hpp). A key is added here in the same step as its dispatch row.
import { immeubleFulton } from '../../src/render/landmarks/paris/bugs/fulton.ts'
import { valDeGraceHopital } from '../../src/render/landmarks/paris/museums/val-de-grace-hopital.ts'
import { hautesHerbes } from '../../src/render/landmarks/paris/monuments/hautes-herbes.ts'
import { toursDuo } from '../../src/render/landmarks/paris/rivegauche/duo.ts'
import { faculteMedecine } from '../../src/render/landmarks/paris/museums/faculte-medecine.ts'
import { facultePharmacie } from '../../src/render/landmarks/paris/museums/faculte-pharmacie.ts'
import { bnfRichelieu } from '../../src/render/landmarks/paris/museums/bnf-richelieu.ts'
import { hotelDieu } from '../../src/render/landmarks/paris/museums/hotel-dieu.ts'
import { prefecturePolice } from '../../src/render/landmarks/paris/museums/prefecture-police.ts'
import { mobilierNational } from '../../src/render/landmarks/paris/museums/mobilier-national.ts'
import { ensam } from '../../src/render/landmarks/paris/museums/ensam.ts'
import { ecoleMilitairePortico } from '../../src/render/landmarks/paris/ecole-militaire.ts'
import { assembleePortico } from '../../src/render/landmarks/paris/temple-front.ts'
import { stravinskySquare } from '../../src/render/landmarks/paris/bugs/stravinsky-square.ts'
import { jeanBouin } from '../../src/render/landmarks/paris/venues/jean-bouin.ts'
import { parcDesPrinces } from '../../src/render/landmarks/paris/venues/parc-des-princes.ts'
import { accorArena } from '../../src/render/landmarks/paris/venues/accor-arena.ts'
import { artDecoApartments78006277 } from '../../src/render/landmarks/paris/montmartre/apartments-78006277.ts'
import { fers } from '../../src/render/landmarks/paris/monuments/fers.ts'
import { hopitalSaintLouis } from '../../src/render/landmarks/paris/museums/hopital-saint-louis.ts'
import { sacreCoeurTerraces } from '../../src/render/landmarks/paris/monuments/sacre-coeur-terraces.ts'
import { auteuilGrounds } from '../../src/render/landmarks/paris/minor/auteuil.ts'
import { arenesLutece } from '../../src/render/landmarks/paris/monuments/arenes-lutece.ts'
import { valDeGrace } from '../../src/render/landmarks/paris/monuments/val-de-grace.ts'
import { montparnasseFull } from '../../src/render/landmarks/paris/monuments/modern.ts'
import { gabrielPalaces } from '../../src/render/landmarks/paris/gabriel-palaces.ts'
import { trocaderoParvis } from '../../src/render/landmarks/paris/trocadero-parvis.ts'
import { grandesSerres } from '../../src/render/landmarks/paris/venues/serres.ts'
import { grandeMosquee } from '../../src/render/landmarks/paris/monuments/mosquee.ts'
import { bercy2 } from '../../src/render/landmarks/paris/batch3/malls.ts'
import { tribunal } from '../../src/render/landmarks/paris/museums/tribunal.ts'
//@@IMPORTS

type Entry = [string, (m: any, fit?: any) => void, any[]]
type H = { frameFit: (f: any) => any; rr: (hx: number, hz: number) => any[]; rrAt: (hx: number, hz: number, k: number, dx: number, dz: number) => any[] }
export function lf4(h: H): Entry[] {
  // fits: the design size, a ground-sloped one scaled off the design, and a squat one with a ring
  const mk = (hx: number, hz: number, height: number): any[] => [{ hx, hz, height }, h.frameFit({ hx: hx * 1.1, hz: hz * 0.9, height, grade: 0.5, gk: [0.4, 0.01, -0.02] }), { hx: hx * 0.8, hz: hz * 1.2, height: height * 0.6, ring: h.rr(hx * 0.8, hz * 1.2) }]
  const NOFIT = [{ hx: 20, hz: 20, height: 20 }]
  return [
    ['immeubleFulton', immeubleFulton, NOFIT],
    ['valDeGraceHopital', valDeGraceHopital, mk(48.3, 70, 27)],
    ['hautesHerbes', hautesHerbes, mk(3.4, 3.4, 5)],
    ['toursDuo', toursDuo, mk(68.7, 58.2, 180)],
    ['faculteMedecine', faculteMedecine, mk(69.9, 40.8, 20)],
    ['facultePharmacie', facultePharmacie, mk(52.6, 98.2, 22)],
    ['bnfRichelieu', bnfRichelieu, mk(88, 47, 22)],
    ['hotelDieu', hotelDieu, mk(68.2, 85.3, 18)],
    ['prefecturePolice', prefecturePolice, mk(63.8, 48.3, 24)],
    ['mobilierNational', mobilierNational, mk(38.2, 36.9, 26)],
    ['ensam', ensam, mk(79.7, 67.7, 18)],
    ['ecoleMilitairePortico', ecoleMilitairePortico, mk(20, 20, 38)],
    ['assembleePortico', assembleePortico, mk(24, 30, 25)],
    ['stravinskySquare', stravinskySquare, mk(20, 30, 20)],
    ['jeanBouin', jeanBouin, mk(95.7, 82.8, 28)],
    ['parcDesPrinces', parcDesPrinces, mk(119, 88, 45)],
    ['accorArena', accorArena, mk(84, 98, 30)],
    ['artDecoApartments78006277', artDecoApartments78006277, [h.frameFit({ hx: 25, hz: 32, height: 33, ring: [{ x: -20, z: -30 }, { x: 25, z: -30 }, { x: 22, z: 10 }, { x: -5, z: 32 }, { x: -20, z: 25 }], rot: 0.4, cx: 30, cz: -10 }), h.frameFit({ hx: 25, hz: 32, height: 33, ring: [{ x: -20, z: -30 }, { x: 25, z: -30 }, { x: 22, z: 10 }, { x: -5, z: 32 }, { x: -20, z: 25 }], rot: -2.2, cx: -40, cz: 20, gk: [0.4, 0.01, -0.02] }), { hx: 25, hz: 32, height: 33, ring: [{ x: -20, z: -30 }, { x: 25, z: -30 }, { x: 22, z: 10 }, { x: -5, z: 32 }, { x: -20, z: 25 }] }]],
    ['fers', fers, mk(4.5, 2.2, 6)],
    ['hopitalSaintLouis', hopitalSaintLouis, mk(60.35, 64.4, 24)],
    ['sacreCoeurTerraces', sacreCoeurTerraces, mk(40, 50, 8)],
    ['auteuilGrounds', auteuilGrounds, mk(100, 120, 3)],
    ['arenesLutece', arenesLutece, NOFIT],
    ['valDeGrace', valDeGrace, mk(29.7, 36.7, 60)],
    ['montparnasseFull', montparnasseFull, mk(19.6, 31, 210)],
    ['gabrielPalaces', gabrielPalaces, NOFIT],
    ['trocaderoParvis', trocaderoParvis, NOFIT],
    ['grandesSerres', grandesSerres, mk(60, 15, 20)],
    ['grandeMosquee', grandeMosquee, mk(63.95, 52.25, 20)],
    ['bercy2', bercy2, mk(94.1, 111.3, 25)],
    ['tribunal', tribunal, mk(88.9, 84.9, 160)],
//@@ENTRIES
  ]
}
