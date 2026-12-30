// lmT6: long-tail Paris builders (runtime/geo/landmarks/paris_lmt6*.hpp). Add rows to LT6; landmarks.ts loops them over a fit set once.
import { laBarge } from '../../src/render/landmarks/paris/issy/laBarge.ts'
import { dgac } from '../../src/render/landmarks/paris/issy/dgac.ts'
import { aquaOffice } from '../../src/render/landmarks/paris/issy/aquaOffice.ts'
import { capgemini } from '../../src/render/landmarks/paris/issy/capgemini.ts'
import { mirrorPrism } from '../../src/render/landmarks/paris/issy/mirrorPrism.ts'
import { boatWings } from '../../src/render/landmarks/paris/issy/boatWings.ts'
import { leLarge, leLargeMain } from '../../src/render/landmarks/paris/issy/leLarge.ts'
import { cirqueBormann } from '../../src/render/landmarks/paris/issy/cirqueBormann.ts'
import { heliport } from '../../src/render/landmarks/paris/issy/heliport.ts'
import { aquaboulevard } from '../../src/render/landmarks/paris/issy/aquaboulevard.ts'
import { guimetRotunda } from '../../src/render/landmarks/paris/museums/guimet-rotunda.ts'
import { geode } from '../../src/render/landmarks/paris/museums/geode.ts'
import { citeDesSciences } from '../../src/render/landmarks/paris/museums/cite-des-sciences.ts'
import { tourZamansky } from '../../src/render/landmarks/paris/museums/tour-zamansky.ts'
import { beauxArts } from '../../src/render/landmarks/paris/museums/beaux-arts.ts'
import { mairie5e } from '../../src/render/landmarks/paris/museums/mairie-5e.ts'
import { collegeDeFrance } from '../../src/render/landmarks/paris/museums/college-de-france.ts'
import { clunyThermes } from '../../src/render/landmarks/paris/museums/cluny-thermes.ts'
import { jacquemartAndre } from '../../src/render/landmarks/paris/museums/jacquemart-andre.ts'
import { pavillonArsenal } from '../../src/render/landmarks/paris/museums/pavillon-arsenal.ts'
import { piscineJosephineBaker } from '../../src/render/landmarks/paris/museums/piscine-josephine-baker.ts'
import { salpetriere } from '../../src/render/landmarks/paris/museums/salpetriere.ts'
import { mairie10e } from '../../src/render/landmarks/paris/museums/mairie-10e.ts'
import { mairie6e } from '../../src/render/landmarks/paris/museums/mairie-6e.ts'
import { orguesDeFlandre, flandreSlab, flandreModern } from '../../src/render/landmarks/paris/orgues-de-flandre.ts'
import { chapellePereLachaise, tombeThiers, mausoleePereLachaise } from '../../src/render/landmarks/paris/chapelle-pere-lachaise.ts'
import { rondPointFountain, carreMarignyTimbres } from '../../src/render/landmarks/paris/audit/champs-fountains.ts'
import { palaisJusticeMai, palaisJusticeHarlay } from '../../src/render/landmarks/paris/palais-justice.ts'

import { fondationSuisse, maisonBresil } from '../../src/render/landmarks/paris/batch2/cite.ts'
import { saintMartinChevet } from '../../src/render/landmarks/paris/batch4/saint-martin.ts'

export const LT6: Record<string, (m: any, fit?: any) => void> = {
  laBarge, dgac, aquaOffice, capgemini, mirrorPrism, boatWings, leLarge, leLargeMain, cirqueBormann, heliport, aquaboulevard,
  guimetRotunda, geode, citeDesSciences, tourZamansky, beauxArts, mairie5e, collegeDeFrance, clunyThermes,
  jacquemartAndre, pavillonArsenal, piscineJosephineBaker, salpetriere,
  mairie10e, mairie6e,
  orguesDeFlandre, flandreSlab, flandreModern,
  chapellePereLachaise, tombeThiers, mausoleePereLachaise,
  rondPointFountain, carreMarignyTimbres,
  palaisJusticeMai, palaisJusticeHarlay, fondationSuisse, maisonBresil, saintMartinChevet,
}
