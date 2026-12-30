// lmT18: Paris long-tail builders (runtime/geo/landmarks/paris_lmt18*.hpp). Rows: key -> [fn, fit set]; set 'F3' = F3(30, 25, 25), 'T4L:hx,hz,h' = T4L(hx, hz, h).
import { collegeDesBernardins } from '../../src/render/landmarks/paris/audit/bernardins.ts'
import { saintEspritDaumesnil } from '../../src/render/landmarks/paris/audit/saint-esprit.ts'
import { saintEugeneSainteCecile } from '../../src/render/landmarks/paris/audit/saint-eugene-sainte-cecile.ts'
import { saintPhilippeDuRoule } from '../../src/render/landmarks/paris/audit/saint-philippe-du-roule.ts'
import { saintPierreDeChaillot } from '../../src/render/landmarks/paris/audit/saint-pierre-de-chaillot.ts'
import { notreDameDeBonneNouvelle } from '../../src/render/landmarks/paris/audit/notre-dame-de-bonne-nouvelle.ts'
import { galerieGobelins } from '../../src/render/landmarks/paris/audit/gobelins.ts'
import { hotelSoubise } from '../../src/render/landmarks/paris/audit/soubise.ts'
import { hotelMatignon } from '../../src/render/landmarks/paris/audit/matignon.ts'
import { grandHotel } from '../../src/render/landmarks/paris/audit/grand-hotel.ts'
import { hotelPaiva } from '../../src/render/landmarks/paris/audit/hotels-2.ts'
import { hotelLambert } from '../../src/render/landmarks/paris/audit/hotels-2.ts'
import { ediculeDauphine } from '../../src/render/landmarks/paris/bois-gates/edicule.ts'
import { grilleAuteuil } from '../../src/render/landmarks/paris/bois-gates/auteuil.ts'
import { grilleBagatelle } from '../../src/render/landmarks/paris/bois-gates/bagatelle.ts'
import { pavillonBagatelle } from '../../src/render/landmarks/paris/bois-gates/pavillon.ts'
import { grilleCoq } from '../../src/render/landmarks/paris/bois-gates/grille-coq.ts'
import { ariane } from '../../src/render/landmarks/paris/defense-famous/ariane.ts'
import { egee } from '../../src/render/landmarks/paris/defense-famous/egee.ts'
import { eqho } from '../../src/render/landmarks/paris/defense-famous/eqho.ts'
import { hopen } from '../../src/render/landmarks/paris/defense-famous/hopen.ts'
import { ciel } from '../../src/render/landmarks/paris/defense-famous/ciel.ts'
import { europlaza } from '../../src/render/landmarks/paris/defense-famous/europlaza.ts'
//@@IMPORTS

export const LT18: Record<string, [Function, string]> = {
  collegeDesBernardins: [collegeDesBernardins, 'F3'],
  saintEspritDaumesnil: [saintEspritDaumesnil, 'F3'],
  saintEugeneSainteCecile: [saintEugeneSainteCecile, 'F3'],
  saintPhilippeDuRoule: [saintPhilippeDuRoule, 'F3'],
  saintPierreDeChaillot: [saintPierreDeChaillot, 'F3'],
  notreDameDeBonneNouvelle: [notreDameDeBonneNouvelle, 'F3'],
  galerieGobelins: [galerieGobelins, 'T4L:12,11,20'],
  hotelSoubise: [hotelSoubise, 'ONE'],
  hotelMatignon: [hotelMatignon, 'ONE'],
  grandHotel: [grandHotel, 'ONE'],
  hotelPaiva: [hotelPaiva, 'ONE'],
  hotelLambert: [hotelLambert, 'ONE'],
  ediculeDauphine: [ediculeDauphine, 'ONE'],
  grilleAuteuil: [grilleAuteuil, 'ONE'],
  grilleBagatelle: [grilleBagatelle, 'ONE'],
  pavillonBagatelle: [pavillonBagatelle, 'ONE'],
  grilleCoq: [grilleCoq, 'ONE'],
  ariane: [ariane, 'T4L:25,20,150'],
  egee: [egee, 'T4L:25,20,150'],
  eqho: [eqho, 'T4L:25,20,130'],
  hopen: [hopen, 'T4L:25,20,150'],
  ciel: [ciel, 'T4L:25,20,130'],
  europlaza: [europlaza, 'T4L:25,20,135'],
//@@ROWS
}
