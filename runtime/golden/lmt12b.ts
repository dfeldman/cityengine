// lmT12b: more long-tail Paris builders (runtime/geo/landmarks/paris_lmt12b.hpp). Rows: key -> [fn, hx, hz, height]; landmarks.ts loops them over the T4L fit set.
import { burenColumns } from '../../src/render/landmarks/paris/buren-columns.ts'
import { carnavaletCourt } from '../../src/render/landmarks/paris/carnavalet-court.ts'
import { carrouselMontmartre } from '../../src/render/landmarks/paris/carrousel-montmartre.ts'
import { COULEE_VIADUCT } from '../../src/render/landmarks/paris/batch2/parks.ts'
import { cirqueHiver } from '../../src/render/landmarks/paris/cirque-hiver.ts'
import { monumentRepublique } from '../../src/render/landmarks/paris/monument-republique.ts'
import { courCarreeFountain } from '../../src/render/landmarks/paris/cour-carree-fountain.ts'
import { louvreInverted } from '../../src/render/landmarks/paris/louvre-inverted.ts'
import { louvreMoat } from '../../src/render/landmarks/paris/louvre-moat.ts'
import { louvrePyramidBasins } from '../../src/render/landmarks/paris/louvre-basins.ts'
import { dalidaBust } from '../../src/render/landmarks/paris/montmartre/dalida-bust.ts'
import { maisonLoo } from '../../src/render/landmarks/paris/maison-loo.ts'
import { leBisEnsci } from '../../src/render/landmarks/paris/le-bis-ensci.ts'
import { hotelDeSens } from '../../src/render/landmarks/paris/hotel-de-sens.ts'
import { fontaineAlfredStevens } from '../../src/render/landmarks/paris/monuments/minor/fontaine-alfred-stevens.ts'

export const LT12B: Record<string, [Function, number, number, number]> = {
  burenColumns: [burenColumns, 32, 20.7, 1],
  carnavaletCourt: [carnavaletCourt, 9, 11, 12],
  carrouselMontmartre: [carrouselMontmartre, 5.6, 5.5, 7],
  fontaineAlfredStevens: [fontaineAlfredStevens, 5, 1, 7],
  ...Object.fromEntries(Object.keys(COULEE_VIADUCT).map((k) => [k, [COULEE_VIADUCT[k], 60, 14, 9] as [Function, number, number, number]])),
  cirqueHiver: [cirqueHiver, 21, 21, 23],
  monumentRepublique: [monumentRepublique, 11, 11, 15.5],
  courCarreeFountain: [courCarreeFountain, 9.4, 9.4, 3],
  louvreInverted: [louvreInverted, 11.4, 11.4, 1],
  louvreMoat: [louvreMoat, 30, 10, 1],
  louvrePyramidBasins: [louvrePyramidBasins, 10, 10, 1],
  dalidaBust: [dalidaBust, 0.5, 0.45, 2.5],
  maisonLoo: [maisonLoo, 12, 10, 19],
  leBisEnsci: [leBisEnsci, 20, 15, 25],
  hotelDeSens: [hotelDeSens, 22, 14, 21],
//@@ROWS
}
// keys that run over the La Defense fit set (runtime/golden/paris-d3-rows.json): [key] -> PROCEDURAL builder
export const LT12B_D3 = ['d3GlassCrest']
