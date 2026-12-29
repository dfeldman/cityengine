/**
 * The coverage-audit builders (docs/paris-audit/README.md, 2026-12-07): famous or prominent Paris buildings, gardens and
 * structures the audit found generic or missing. Entries in public/landmarks/paris/audit.json (included FIRST in
 * paris.json, so an entry here wins over an older generic one for the same OSM way). One import line and one registry
 * line per builder.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { rondPointFountain, carreMarignyTimbres } from './champs-fountains.ts'

import { grandeGalerieEvolution } from './evolution.ts'
import { galerieGobelins } from './gobelins.ts'
import { saintPhilippeDuRoule } from './saint-philippe-du-roule.ts'
import { notreDameDesVictoires } from './notre-dame-des-victoires.ts'
import { saintEugeneSainteCecile } from './saint-eugene-sainte-cecile.ts'
import { notreDameDeBonneNouvelle } from './notre-dame-de-bonne-nouvelle.ts'
import { saintPierreDeChaillot } from './saint-pierre-de-chaillot.ts'
import { tourHorizons, hotelMeridienEtoile } from './towers.ts'
import { pavillonGabriel, theatreConcorde, pavillonLedoyen, pavillonLaurent, pavillonLenotre } from './champs-pavilions.ts'
import { hallSecretan, hallSaintQuentin, hallSaintMartin } from './iron-halls.ts'

import { saintNicolasDuChardonnet, saintMedard, saintPierreDuGrosCaillou } from './churches-c.ts'
import { basiliqueSainteJeanneDArc, notreDameDAuteuil, saintOdile, chapelleNotreDameDeCompassion } from './churches-d.ts'
import { saintPierreDeMontrouge, saintGermainDeCharonne, saintAnneButteAuxCailles, saintMarguerite } from './churches-e.ts'
import { hotelSoubise } from './soubise.ts'
import { hotelMatignon } from './matignon.ts'
import { hotelPaiva, hotelLambert } from './hotels-2.ts'
import { citeRefugeArmeeDuSalut } from './refuge.ts'
import { mairie15e } from './mairie-15e.ts'
import { canalPasserelleBirkin, canalPasserelleSchneider, canalPasserelleRiva, canalPasserelleArletty, canalPasserelleMorgan, canalPasserelleVillette, canalQuaysMarais, canalQuaysRecollets, canalQuaysCombat } from './canal-saint-martin.ts'
import { squareVertGalant, bnfEsplanadeDeck } from './landscape.ts'
import { closMontmartre, museeDeMontmartre, bateauLavoir } from './montmartre-sites.ts'
import { basiliqueNotreDameDeBoulogne, hotelDeVilleBoulogne, immeubleMolitor } from './boulogne.ts'
import { grandHotel } from './grand-hotel.ts'
import { saintEspritDaumesnil } from './saint-esprit.ts'
import { collegeDesBernardins } from './bernardins.ts'
import { ministereCulture } from './ministere-culture.ts'

export const PARIS_AUDIT: Record<string, (out: MeshBuilder, fit: Fit) => void> = {
  basiliqueNotreDameDeBoulogne, hotelDeVilleBoulogne, immeubleMolitor,
  grandHotel,
  saintEspritDaumesnil,
  collegeDesBernardins,
  ministereCulture,
  saintPierreDeMontrouge, saintGermainDeCharonne, saintAnneButteAuxCailles, saintMarguerite,
  saintPhilippeDuRoule,
  notreDameDesVictoires,
  saintEugeneSainteCecile,
  notreDameDeBonneNouvelle,
  saintPierreDeChaillot,
  grandeGalerieEvolution,
  galerieGobelins,
  tourHorizons,
  hotelMeridienEtoile,
  rondPointFountain,
  carreMarignyTimbres,
  pavillonGabriel, theatreConcorde, pavillonLedoyen, pavillonLaurent, pavillonLenotre,
  hallSecretan, hallSaintQuentin, hallSaintMartin,
  saintNicolasDuChardonnet, saintMedard, saintPierreDuGrosCaillou,
  basiliqueSainteJeanneDArc, notreDameDAuteuil, saintOdile, chapelleNotreDameDeCompassion,
  hotelSoubise, hotelMatignon,
  hotelPaiva, hotelLambert,
  citeRefugeArmeeDuSalut, mairie15e,
  canalPasserelleBirkin, canalPasserelleSchneider, canalPasserelleRiva, canalPasserelleArletty, canalPasserelleMorgan, canalPasserelleVillette,
  canalQuaysMarais, canalQuaysRecollets, canalQuaysCombat,
  squareVertGalant, bnfEsplanadeDeck,
  closMontmartre, museeDeMontmartre, bateauLavoir,
}
