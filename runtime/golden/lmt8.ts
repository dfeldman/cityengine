// lmT8: long-tail Paris builders (runtime/geo/landmarks/paris_lmt8*.hpp). Rows: key -> [fn, hx, hz, height]; landmarks.ts loops them over the T4L fit set.
import { arcDeplace, HX as arcDeplaceHX, HZ as arcDeplaceHZ } from '../../src/render/landmarks/paris/monuments/minor/arc-deplace.ts'
import { busteLucienGuitry } from '../../src/render/landmarks/paris/monuments/minor/buste-lucien-guitry.ts'
import { fontaineDuCoq } from '../../src/render/landmarks/paris/monuments/minor/fontaine-du-coq.ts'
import { fontaineJardinVillemin } from '../../src/render/landmarks/paris/monuments/minor/fontaine-jardin-villemin.ts'
import { fontaineJarente } from '../../src/render/landmarks/paris/monuments/minor/fontaine-jarente.ts'
import { fontaineJoyeuse } from '../../src/render/landmarks/paris/monuments/minor/fontaine-joyeuse.ts'
import { fontaineLabyrinthe } from '../../src/render/landmarks/paris/monuments/minor/fontaine-labyrinthe.ts'
import { fontaineLionsJardinPlantes } from '../../src/render/landmarks/paris/monuments/minor/fontaine-lions-jardin-plantes.ts'
import { fontaineMoliere } from '../../src/render/landmarks/paris/monuments/minor/fontaine-moliere.ts'
import { fontaineOctaveGreard } from '../../src/render/landmarks/paris/monuments/minor/fontaine-octave-greard.ts'
import { fontainePaix } from '../../src/render/landmarks/paris/monuments/minor/fontaine-paix.ts'
import { fontaineParadis } from '../../src/render/landmarks/paris/monuments/minor/fontaine-paradis.ts'
import { fontainePetiteHalle } from '../../src/render/landmarks/paris/monuments/minor/fontaine-petite-halle.ts'
import { fontainePorteDoree } from '../../src/render/landmarks/paris/monuments/minor/fontaine-porte-doree.ts'
import { fontainePreSaintGervais } from '../../src/render/landmarks/paris/monuments/minor/fontaine-pre-saint-gervais.ts'
import { fontaineReine } from '../../src/render/landmarks/paris/monuments/minor/fontaine-reine.ts'
import { fontaineReservoirMontmartre } from '../../src/render/landmarks/paris/monuments/minor/fontaine-reservoir-montmartre.ts'
import { fontaineRoseauxArgent } from '../../src/render/landmarks/paris/monuments/minor/fontaine-roseaux-argent.ts'
import { fontaineSainteGenevieve } from '../../src/render/landmarks/paris/monuments/minor/fontaine-sainte-genevieve.ts'
import { fontaineTheatreFrancaisMarine, fontaineTheatreFrancaisFluviale } from '../../src/render/landmarks/paris/monuments/minor/fontaine-theatre-francais.ts'
import { fontaineTrevise } from '../../src/render/landmarks/paris/monuments/minor/fontaine-trevise.ts'
import { fontaineVertBois } from '../../src/render/landmarks/paris/monuments/minor/fontaine-vert-bois.ts'
import { fusillesCascade } from '../../src/render/landmarks/paris/monuments/minor/fusilles-cascade.ts'
import { kiosqueNoctambules } from '../../src/render/landmarks/paris/monuments/minor/kiosque-noctambules.ts'
import { memorialAf447 } from '../../src/render/landmarks/paris/monuments/minor/memorial-af447.ts'
import { memorialCharmElCheikh } from '../../src/render/landmarks/paris/monuments/minor/memorial-charm-el-cheikh.ts'
import { monument1870Fontenoy } from '../../src/render/landmarks/paris/monuments/minor/monument-1870-fontenoy.ts'
import { monumentAlphand } from '../../src/render/landmarks/paris/monuments/minor/monument-alphand.ts'
import { monumentAssistancePublique } from '../../src/render/landmarks/paris/monuments/minor/monument-assistance-publique.ts'
import { jardinMemorialVelDHiv, monumentVelDHiv } from '../../src/render/landmarks/paris/monuments/minor/memorial-vel-d-hiv.ts'
import { monumentBancsPyramideNoire } from '../../src/render/landmarks/paris/monuments/minor/monument-bancs-pyramide-noire.ts'
import { monumentBarye } from '../../src/render/landmarks/paris/monuments/minor/monument-barye.ts'
import { monumentBazarCharite } from '../../src/render/landmarks/paris/monuments/minor/monument-bazar-charite.ts'
import { monumentCampagneTunisie } from '../../src/render/landmarks/paris/monuments/minor/monument-campagne-tunisie.ts'
import { monumentCorpsExpeditionnaireRusse } from '../../src/render/landmarks/paris/monuments/minor/monument-corps-expeditionnaire-russe.ts'
import { monumentDefenseursBelfort } from '../../src/render/landmarks/paris/monuments/minor/monument-defenseurs-belfort.ts'
import { monumentExpansionColoniale } from '../../src/render/landmarks/paris/monuments/minor/monument-expansion-coloniale.ts'
import { foretCandelabres } from '../../src/render/landmarks/paris/monuments/minor/monument-foret-candelabres.ts'
import { monumentGrandAssistant } from '../../src/render/landmarks/paris/monuments/minor/monument-grand-assistant.ts'
import { monumentHenrionBertier } from '../../src/render/landmarks/paris/monuments/minor/monument-henrion-bertier.ts'
import { monumentJeanneArcSaintAugustin } from '../../src/render/landmarks/paris/monuments/minor/monument-jeanne-arc-saint-augustin.ts'
import { monumentJeanneArcSaintMarcel } from '../../src/render/landmarks/paris/monuments/minor/monument-jeanne-arc-saint-marcel.ts'
import { monumentJeunesResistants } from '../../src/render/landmarks/paris/monuments/minor/monument-jeunes-resistants.ts'
import { monumentKomitas } from '../../src/render/landmarks/paris/monuments/minor/monument-komitas.ts'
import { monumentLamarck } from '../../src/render/landmarks/paris/monuments/minor/monument-lamarck.ts'
import { monumentLeclercBoulogne } from '../../src/render/landmarks/paris/monuments/minor/monument-leclerc-boulogne.ts'
import { monumentMemorialAlgerie } from '../../src/render/landmarks/paris/monuments/minor/monument-memorial-algerie.ts'
import { monumentMissionMarchand } from '../../src/render/landmarks/paris/monuments/minor/monument-mission-marchand.ts'
import { monumentMortsAfriqueDuNord } from '../../src/render/landmarks/paris/monuments/minor/monument-morts-afrique-du-nord.ts'
import { monumentMortsParisiensWw1 } from '../../src/render/landmarks/paris/monuments/minor/monument-morts-parisiens-ww1.ts'
import { monumentMortsPereLachaise } from '../../src/render/landmarks/paris/monuments/minor/monument-morts-pere-lachaise.ts'
import { monumentOpex } from '../../src/render/landmarks/paris/monuments/minor/monument-opex.ts'
import { monumentPhysichromieCruzDiez } from '../../src/render/landmarks/paris/monuments/minor/monument-physichromie-cruz-diez.ts'
import { monumentPortVendresMaillol } from '../../src/render/landmarks/paris/monuments/minor/monument-port-vendres-maillol.ts'
import { monumentSiegeParis1870 } from '../../src/render/landmarks/paris/monuments/minor/monument-siege-paris-1870.ts'
import { monumentSoldatsNoirs } from '../../src/render/landmarks/paris/monuments/minor/monument-soldats-noirs.ts'
import { monumentSoldatsTchecoslovaques } from '../../src/render/landmarks/paris/monuments/minor/monument-soldats-tchecoslovaques.ts'
import { monumentSolidarnosc } from '../../src/render/landmarks/paris/monuments/minor/monument-solidarnosc.ts'
import { monumentTravailleursMunicipaux } from '../../src/render/landmarks/paris/monuments/minor/monument-travailleurs-municipaux.ts'
import { monumentVentDesBatailles } from '../../src/render/landmarks/paris/monuments/minor/monument-vent-des-batailles.ts'
import { monumentVictimesJuin } from '../../src/render/landmarks/paris/monuments/minor/monument-victimes-juin.ts'
import { monumentVictimesOperaComique } from '../../src/render/landmarks/paris/monuments/minor/monument-victimes-opera-comique.ts'
import { monumentVolontairesAmericains } from '../../src/render/landmarks/paris/monuments/minor/monument-volontaires-americains.ts'
import { obelisqueAguesseau } from '../../src/render/landmarks/paris/monuments/minor/obelisque-aguesseau.ts'
import { steleGenocideTutsi } from '../../src/render/landmarks/paris/monuments/minor/stele-genocide-tutsi.ts'
export const LT8: Record<string, [Function, number, number, number]> = {
  arcDeplace: [arcDeplace, arcDeplaceHX, arcDeplaceHZ, 1],
  busteLucienGuitry: [busteLucienGuitry, 0.5, 0.45, 3],
  fontaineDuCoq: [fontaineDuCoq, 1.9, 1.3, 5],
  fontaineJardinVillemin: [fontaineJardinVillemin, 1.0, 0.8, 1],
  fontaineJarente: [fontaineJarente, 2.7, 1.6, 8],
  fontaineJoyeuse: [fontaineJoyeuse, 1.7, 1.0, 6],
  fontaineLabyrinthe: [fontaineLabyrinthe, 10.8, 10.8, 1],
  fontaineLionsJardinPlantes: [fontaineLionsJardinPlantes, 4.2, 2.6, 4],
  fontaineMoliere: [fontaineMoliere, 4.2, 4.5, 11],
  fontaineOctaveGreard: [fontaineOctaveGreard, 2.6, 1.15, 5],
  fontainePaix: [fontainePaix, 2.65, 1.9, 6],
  fontaineParadis: [fontaineParadis, 2.2, 1.0, 7],
  fontainePetiteHalle: [fontainePetiteHalle, 2.26, 2.58, 6],
  fontainePorteDoree: [fontainePorteDoree, 36.5, 5.5, 4],
  fontainePreSaintGervais: [fontainePreSaintGervais, 1.65, 2.15, 6],
  fontaineReine: [fontaineReine, 1.7, 1.6, 6],
  fontaineReservoirMontmartre: [fontaineReservoirMontmartre, 4.25, 5.25, 7],
  fontaineRoseauxArgent: [fontaineRoseauxArgent, 7.5, 7.5, 2],
  fontaineSainteGenevieve: [fontaineSainteGenevieve, 3.6, 3.6, 2],
  fontaineTheatreFrancaisMarine: [fontaineTheatreFrancaisMarine, 5.7, 5.7, 8],
  fontaineTheatreFrancaisFluviale: [fontaineTheatreFrancaisFluviale, 5.7, 5.7, 8],
  fontaineTrevise: [fontaineTrevise, 2.0, 2.0, 4],
  fontaineVertBois: [fontaineVertBois, 2.1, 1.0, 6],
  fusillesCascade: [fusillesCascade, 5, 5, 3],
  kiosqueNoctambules: [kiosqueNoctambules, 3.8, 2.0, 4],
  memorialAf447: [memorialAf447, 2.6, 1.6, 3],
  memorialCharmElCheikh: [memorialCharmElCheikh, 1.4, 1.3, 3],
  monument1870Fontenoy: [monument1870Fontenoy, 2.4, 2.35, 8],
  monumentAlphand: [monumentAlphand, 6.0, 3.6, 4],
  monumentAssistancePublique: [monumentAssistancePublique, 2.0, 1.6, 4],
  jardinMemorialVelDHiv: [jardinMemorialVelDHiv, 9.8, 9.1, 4],
  monumentVelDHiv: [monumentVelDHiv, 4.3, 6.0, 4],
  monumentBancsPyramideNoire: [monumentBancsPyramideNoire, 9, 7, 2],
  monumentBarye: [monumentBarye, 3.8, 2.9, 8],
  monumentBazarCharite: [monumentBazarCharite, 1.3, 1.2, 3],
  monumentCampagneTunisie: [monumentCampagneTunisie, 3.1, 1.5, 2],
  monumentCorpsExpeditionnaireRusse: [monumentCorpsExpeditionnaireRusse, 2.4, 1.4, 2],
  monumentDefenseursBelfort: [monumentDefenseursBelfort, 1.6, 1.5, 5],
  monumentExpansionColoniale: [monumentExpansionColoniale, 7, 7, 1],
  foretCandelabres: [foretCandelabres, 4.2, 2.2, 12],
  monumentGrandAssistant: [monumentGrandAssistant, 0.75, 0.75, 5],
  monumentHenrionBertier: [monumentHenrionBertier, 1.7, 1.2, 2],
  monumentJeanneArcSaintAugustin: [monumentJeanneArcSaintAugustin, 2.6, 1.6, 6],
  monumentJeanneArcSaintMarcel: [monumentJeanneArcSaintMarcel, 1.5, 1.5, 6],
  monumentJeunesResistants: [monumentJeunesResistants, 1.0, 1.4, 1],
  monumentKomitas: [monumentKomitas, 1.6, 1.4, 3],
  monumentLamarck: [monumentLamarck, 1.6, 1.6, 5],
  monumentLeclercBoulogne: [monumentLeclercBoulogne, 1.6, 0.5, 4],
  monumentMemorialAlgerie: [monumentMemorialAlgerie, 9.15, 5.35, 7],
  monumentMissionMarchand: [monumentMissionMarchand, 6.235, 0.97, 3],
  monumentMortsAfriqueDuNord: [monumentMortsAfriqueDuNord, 4.0, 2.6, 3],
  monumentMortsParisiensWw1: [monumentMortsParisiensWw1, 140, 0.6, 2],
  monumentMortsPereLachaise: [monumentMortsPereLachaise, 7.05, 4.0, 7],
  monumentOpex: [monumentOpex, 18.5, 18.5, 9],
  monumentPhysichromieCruzDiez: [monumentPhysichromieCruzDiez, 8.6, 8.6, 3],
  monumentPortVendresMaillol: [monumentPortVendresMaillol, 1.6, 1.2, 1],
  monumentSiegeParis1870: [monumentSiegeParis1870, 4.2, 1.6, 5],
  monumentSoldatsNoirs: [monumentSoldatsNoirs, 4.0, 2.2, 3],
  monumentSoldatsTchecoslovaques: [monumentSoldatsTchecoslovaques, 2.4, 1.4, 1.5],
  monumentSolidarnosc: [monumentSolidarnosc, 1.9, 1.7, 0.5],
  monumentTravailleursMunicipaux: [monumentTravailleursMunicipaux, 2.4, 2.4, 5],
  monumentVentDesBatailles: [monumentVentDesBatailles, 6.4, 4.2, 5],
  monumentVictimesJuin: [monumentVictimesJuin, 1.6, 1.5, 5],
  monumentVictimesOperaComique: [monumentVictimesOperaComique, 1.7, 1.7, 2],
  monumentVolontairesAmericains: [monumentVolontairesAmericains, 2.85, 1.75, 5],
  obelisqueAguesseau: [obelisqueAguesseau, 3.4, 3.4, 9],
  steleGenocideTutsi: [steleGenocideTutsi, 1.2, 0.7, 1.2],
//@@ROWS
}
