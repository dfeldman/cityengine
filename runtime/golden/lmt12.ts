// lmT12: long-tail Paris builders (runtime/geo/landmarks/paris_lmt12*.hpp). Rows: key -> [fn, hx, hz, height]; landmarks.ts loops them over the T4L fit set.
import { sculptureArbreDesVoyelles, HX as arbreHX, HZ as arbreHZ } from '../../src/render/landmarks/paris/monuments/minor/sculpture-arbre-des-voyelles.ts'
import { sculptureFigureCoucheeMoore, HX as mooreHX, HZ as mooreHZ } from '../../src/render/landmarks/paris/monuments/minor/sculpture-figure-couchee-moore.ts'
import { sculptureLArc, HX as arcHX, HZ as arcHZ } from '../../src/render/landmarks/paris/monuments/minor/sculpture-l-arc.ts'
import { sculptureOiseauLunaire, HX as oiseauHX, HZ as oiseauHZ } from '../../src/render/landmarks/paris/monuments/minor/sculpture-oiseau-lunaire.ts'
import { sculptureVenusDesArts, HX as venusHX, HZ as venusHZ } from '../../src/render/landmarks/paris/monuments/minor/sculpture-venus-des-arts.ts'
import { sculptureHorizontalCalder, HX as calderHX, HZ as calderHZ } from '../../src/render/landmarks/paris/monuments/minor/sculpture-horizontal-calder.ts'
import { tombeAbbeDelille, HX as delilleHX, HZ as delilleHZ } from '../../src/render/landmarks/paris/monuments/minor/tombe-abbe-delille.ts'
import { tombeCenotapheBaudelaire, HX as baudHX, HZ as baudHZ } from '../../src/render/landmarks/paris/monuments/minor/tombe-cenotaphe-baudelaire.ts'
import { tombeDantan, HX as dantanHX, HZ as dantanHZ } from '../../src/render/landmarks/paris/monuments/minor/tombe-dantan.ts'
import { tombeDragon, HX as dragonHX, HZ as dragonHZ } from '../../src/render/landmarks/paris/monuments/minor/tombe-dragon.ts'
import { tombeLaFontaineMoliere, HX as lfmHX, HZ as lfmHZ } from '../../src/render/landmarks/paris/monuments/minor/tombe-la-fontaine-moliere.ts'
import { tombeLegruLhenoret, HX as legruHX, HZ as legruHZ } from '../../src/render/landmarks/paris/monuments/minor/tombe-legru-lhenoret.ts'
import { tombeGaspardMonge, HX as mongeHX, HZ as mongeHZ } from '../../src/render/landmarks/paris/monuments/minor/tombe-gaspard-monge.ts'
import { tombeHeloiseAbelard, HX as heloiseHX, HZ as heloiseHZ } from '../../src/render/landmarks/paris/monuments/minor/tombe-heloise-abelard.ts'

import { sculptureIdeeDiPietra, HX as SculptureIdeeDiPietraHX, HZ as SculptureIdeeDiPietraHZ } from '../../src/render/landmarks/paris/monuments/minor/sculpture-idee-di-pietra.ts'
import { sculptureBelCostume, HX as SculptureBelCostumeHX, HZ as SculptureBelCostumeHZ } from '../../src/render/landmarks/paris/monuments/minor/sculpture-bel-costume.ts'
import { sculptureEchiquierRichier, HX as SculptureEchiquierRichierHX, HZ as SculptureEchiquierRichierHZ } from '../../src/render/landmarks/paris/monuments/minor/sculpture-echiquier-richier.ts'
import { sculptureNaissanceFormes, sculptureFilsProdigue, HX as SculptureZadkineGroupsHX, HZ as SculptureZadkineGroupsHZ } from '../../src/render/landmarks/paris/monuments/minor/sculpture-zadkine-groups.ts'
import { equilibreHogommat, HX as EquilibreHogommatHX, HZ as EquilibreHogommatHZ } from '../../src/render/landmarks/paris/monuments/minor/equilibre-hogommat.ts'
import { murDesFederes, HX as MurDesFederesHX, HZ as MurDesFederesHZ } from '../../src/render/landmarks/paris/monuments/minor/mur-des-federes.ts'
import { twistedLamppostStar, HX as MonumentTwistedLamppostStarHX, HZ as MonumentTwistedLamppostStarHZ } from '../../src/render/landmarks/paris/monuments/minor/monument-twisted-lamppost-star.ts'
import { obelisquePyramideVincennes, HX as ObelisquePyramideVincennesHX, HZ as ObelisquePyramideVincennesHZ } from '../../src/render/landmarks/paris/monuments/minor/obelisque-pyramide-vincennes.ts'
import { regardMaussins, HX as RegardMaussinsHX, HZ as RegardMaussinsHZ } from '../../src/render/landmarks/paris/monuments/minor/regard-maussins.ts'
import { monumentDebussy, HX as MonumentDebussyHX, HZ as MonumentDebussyHZ } from '../../src/render/landmarks/paris/monuments/minor/monument-debussy.ts'
import { monumentLeclercOrleans, HX as MonumentLeclercOrleansHX, HZ as MonumentLeclercOrleansHZ } from '../../src/render/landmarks/paris/monuments/minor/monument-leclerc-orleans.ts'
import { pavillonReunion } from '../../src/render/landmarks/paris/monuments/minor/pavillon-reunion.ts'
import { pavillonPetiteMairie } from '../../src/render/landmarks/paris/monuments/minor/pavillon-petite-mairie.ts'
import { louisXIV, fochTrocadero } from '../../src/render/landmarks/paris/equestrian.ts'
import { placeConcorde, concordeGatePier, marlyPedestal } from '../../src/render/landmarks/paris/place-concorde.ts'
import { flammeLiberte, fontaineInnocents, fontaineSaintMichel } from '../../src/render/landmarks/paris/fountains.ts'
import { castelBeranger, hotelMezzara } from '../../src/render/landmarks/paris/batch12/guimard.ts'
import { eauxMinerales, sgraffiti } from '../../src/render/landmarks/paris/batch12/decorated.ts'
import { immeubleLavirotte, ceramicHotel } from '../../src/render/landmarks/paris/batch12/lavirotte.ts'
import { ceintureStation, ceintureStationBrick, ceintureStationPlain } from '../../src/render/landmarks/paris/ceinture/stations.ts'
import { gareAlmaRiver, gareAlmaStreet } from '../../src/render/landmarks/paris/stations/alma.ts'

export const LT12: Record<string, [Function, number, number, number]> = {
  sculptureArbreDesVoyelles: [sculptureArbreDesVoyelles, arbreHX, arbreHZ, 6],
  sculptureFigureCoucheeMoore: [sculptureFigureCoucheeMoore, mooreHX, mooreHZ, 2],
  sculptureLArc: [sculptureLArc, arcHX, arcHZ, 8],
  sculptureOiseauLunaire: [sculptureOiseauLunaire, oiseauHX, oiseauHZ, 3],
  sculptureVenusDesArts: [sculptureVenusDesArts, venusHX, venusHZ, 3],
  sculptureHorizontalCalder: [sculptureHorizontalCalder, calderHX, calderHZ, 8],
  tombeAbbeDelille: [tombeAbbeDelille, delilleHX, delilleHZ, 3],
  tombeCenotapheBaudelaire: [tombeCenotapheBaudelaire, baudHX, baudHZ, 4],
  tombeDantan: [tombeDantan, dantanHX, dantanHZ, 4],
  tombeDragon: [tombeDragon, dragonHX, dragonHZ, 2],
  tombeLaFontaineMoliere: [tombeLaFontaineMoliere, lfmHX, lfmHZ, 2],
  tombeLegruLhenoret: [tombeLegruLhenoret, legruHX, legruHZ, 3],
  tombeGaspardMonge: [tombeGaspardMonge, mongeHX, mongeHZ, 5],
  tombeHeloiseAbelard: [tombeHeloiseAbelard, heloiseHX, heloiseHZ, 6],
  sculptureIdeeDiPietra: [sculptureIdeeDiPietra, SculptureIdeeDiPietraHX, SculptureIdeeDiPietraHZ, 6],
  sculptureBelCostume: [sculptureBelCostume, SculptureBelCostumeHX, SculptureBelCostumeHZ, 4],
  sculptureEchiquierRichier: [sculptureEchiquierRichier, SculptureEchiquierRichierHX, SculptureEchiquierRichierHZ, 3],
  sculptureNaissanceFormes: [sculptureNaissanceFormes, SculptureZadkineGroupsHX, SculptureZadkineGroupsHZ, 3],
  sculptureFilsProdigue: [sculptureFilsProdigue, SculptureZadkineGroupsHX, SculptureZadkineGroupsHZ, 3],
  equilibreHogommat: [equilibreHogommat, EquilibreHogommatHX, EquilibreHogommatHZ, 3],
  murDesFederes: [murDesFederes, MurDesFederesHX, MurDesFederesHZ, 3],
  twistedLamppostStar: [twistedLamppostStar, MonumentTwistedLamppostStarHX, MonumentTwistedLamppostStarHZ, 7],
  obelisquePyramideVincennes: [obelisquePyramideVincennes, ObelisquePyramideVincennesHX, ObelisquePyramideVincennesHZ, 15],
  regardMaussins: [regardMaussins, RegardMaussinsHX, RegardMaussinsHZ, 3],
  monumentDebussy: [monumentDebussy, MonumentDebussyHX, MonumentDebussyHZ, 8],
  monumentLeclercOrleans: [monumentLeclercOrleans, MonumentLeclercOrleansHX, MonumentLeclercOrleansHZ, 6],
  pavillonReunion: [pavillonReunion, 4.5, 3.5, 6],
  pavillonPetiteMairie: [pavillonPetiteMairie, 2.5, 2, 5],
  louisXIV: [louisXIV, 3, 3, 12],
  fochTrocadero: [fochTrocadero, 3, 4, 10],
  placeConcorde: [placeConcorde, 3, 3, 12],
  concordeGatePier: [concordeGatePier, 2, 2, 8],
  marlyPedestal: [marlyPedestal, 2, 2, 8],
  flammeLiberte: [flammeLiberte, 3, 3, 8],
  fontaineInnocents: [fontaineInnocents, 6, 6, 12],
  fontaineSaintMichel: [fontaineSaintMichel, 8, 4, 12],
  castelBeranger: [castelBeranger, 13, 16, 26],
  hotelMezzara: [hotelMezzara, 9, 12, 14],
  eauxMinerales: [eauxMinerales, 8, 11, 24],
  sgraffiti: [sgraffiti, 8, 11, 17],
  immeubleLavirotte: [immeubleLavirotte, 9, 11, 25],
  ceramicHotel: [ceramicHotel, 10, 12, 27],
  ceintureStation: [ceintureStation, 9, 7, 14],
  ceintureStationBrick: [ceintureStationBrick, 8, 6, 11],
  ceintureStationPlain: [ceintureStationPlain, 7, 5, 9],
  gareAlmaRiver: [gareAlmaRiver, 20, 6.5, 4.5],
  gareAlmaStreet: [gareAlmaStreet, 20, 6.5, 4.5],
//@@ROWS
}
