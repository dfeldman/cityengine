/** Montmartre's notable buildings the owner named or OSM tags (2026-12-07). Each builder lives in its own family folder. */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { gustaveRouanet } from '../schools/gustave-rouanet.ts'
import { carrouselMontmartre } from '../carrousel-montmartre.ts'
import { notreDameDeClignancourt } from '../catholic/notre-dame-clignancourt.ts'
import { lyceeBelliard } from '../schools/lycee-belliard.ts'
import { hotelMercureMontmartre } from '../schools/hotel-mercure-montmartre.ts'
import { halleSaintPierre } from '../schools/halle-saint-pierre.ts'
import { maisonTzara } from '../schools/maison-tzara.ts'
import { villaJunot } from '../schools/villa-junot.ts'
import { fontaineAlfredStevens } from '../../fountains/fontaine-alfred-stevens.ts'
import { dalidaBust } from './dalida-bust.ts'
import { maisonRose } from './maison-rose.ts'
import { placeDuTertre } from './place-du-tertre.ts'
import { curvedTerraces } from './curved-terraces.ts'
import { modernApartments77725812 } from './apartments-77725812.ts'
import { modernApartments68925699 } from './apartments-68925699.ts'
import { modernApartments77757523 } from './apartments-77757523.ts'
import { artDecoApartments78006277 } from './apartments-78006277.ts'
import { porcelaineriesClignancourt } from '../industrial/porcelainerie-clignancourt.ts'

export const PARIS_MONTMARTRE: Record<string, (out: MeshBuilder, fit: Fit) => void> = {
  gustaveRouanet, carrouselMontmartre, notreDameDeClignancourt, lyceeBelliard, hotelMercureMontmartre, halleSaintPierre, maisonTzara,
  villaJunot, fontaineAlfredStevens, dalidaBust, curvedTerraces, modernApartments77725812, modernApartments68925699,
  modernApartments77757523, artDecoApartments78006277, maisonRose, placeDuTertre,
  porcelaineriesClignancourt,
}
