/**
 * GOLDEN: the landmark system's geometry core — render/landmarks/{kit,column,parts(ring helpers),fit}.ts, models.ts box/prism/disc,
 * the fit/placement math of render/landmarks.ts, and five whole builders (docs/archive/NATIVE-PORT-PLAN.md workstream A).
 *
 *   npx vite-node runtime/golden/landmarks.ts -- [out=runtime/golden/out/landmarks.jsonl] [rand=40]
 *
 * The non-exported functions of landmarks.ts (fitAt, fitTo, fitMinArea, fitAlong, inFrame, rectRing, modelHeight, pointInRing,
 * distanceToRing and the placeSteps closures `inward`/`shrink`) are read OUT OF THE SOURCE TEXT and evaluated (esbuild strips the
 * types), so the golden runs the real code without touching src/. The ~40 lines of placeSteps glue that turn an entry into a
 * placement are mirrored here (marked MIRROR) because they live inside a generator on `this`.
 *
 * One JSON object per line:
 *   { k:'prim',  name, args, mesh:{P,N,U,C,I} }       a kit/model/column call into a fresh MeshBuilder
 *   { k:'data',  name, args, result }                  a pure function's return value
 *   { k:'landmark', name, fit, mesh }                  a whole builder
 *   { k:'place', name, in, entry, out, probes, mesh, world }   entry + footprint -> Placement, a built model, its world vertices
 */
import { readFileSync, mkdirSync, writeFileSync, openSync, writeSync, closeSync } from 'node:fs'
import { dirname } from 'node:path'
import { transformSync } from 'esbuild'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { box, boxSubdivided, disc, prism, slopedSlab } from '../../src/render/models.ts'
import * as kit from '../../src/render/landmarks/kit.ts'
import { classicalColumn, lathe as colLathe, tierFor } from '../../src/render/landmarks/column.ts'
import { edgeAt, longestEdge, roundRing, boxAlong, offsetRing, setbackTiers } from '../../src/render/landmarks/parts.ts'
import { unpackPoints } from '../../src/city/package.ts'
import { surfaceTag } from '../../src/render/cartoon-material.ts'
import { coitTower } from '../../src/render/landmarks/sf/coit-tower.ts'
import { goldenHydrant } from '../../src/render/landmarks/sf/golden-hydrant.ts'
import { colonneVendome } from '../../src/render/landmarks/paris/colonne-vendome.ts'
import { tourSaintJacques } from '../../src/render/landmarks/paris/tour-saint-jacques.ts'
import { flamelHouse } from '../../src/render/landmarks/paris/flamel-house.ts'
import { brutBand, brutGrey, brutWarm, brutWhite, highriseBands, highriseCream, highriseFins, highriseGrey, highriseGrid, highriseSand, highriseWhite, massenaBeige, massenaWhite } from '../../src/render/landmarks/paris/batch8/highrises.ts'
import { orguesBloc, tourTotem, superItalie, fdsRibbed, fdsBanded, fdsBalcon, fdsBronze, fdsCristal, olympiadesBar, tripode, maineMontparnasse, fdsChimney, fdsHachette, fdsParisien } from '../../src/render/landmarks/paris/batch3/towers.ts'
import { louvrePyramid } from '../../src/render/landmarks/paris/louvre-pyramid.ts'
import { louvrePalace } from '../../src/render/landmarks/paris/louvre-palace.ts'
import { palaisChaillot } from '../../src/render/landmarks/paris/palais-chaillot.ts'
import { colonneDeJuillet } from '../../src/render/landmarks/paris/colonne-de-juillet.ts'
import { institutDome } from '../../src/render/landmarks/paris/institut-dome.ts'
import { salesforceTower } from '../../src/render/landmarks/sf/salesforce-tower.ts'
import { transamericaPyramid } from '../../src/render/landmarks/sf/transamerica.ts'
import { pompidou } from '../../src/render/landmarks/paris/pompidou.ts'
import { hotelDeVille } from '../../src/render/landmarks/paris/hotel-de-ville.ts'
import { parisCivic } from '../../src/render/landmarks/paris/kit/recipes.ts'
import { stream, pickStyle } from '../../src/render/landmarks/paris/kit/civic.ts'
import { tower as towerFn } from '../../src/render/landmarks/tower.ts'
import { madeleine } from '../../src/render/landmarks/paris/temple-front.ts'
import { ferryBuilding } from '../../src/render/landmarks/sf/ferry-building.ts'
import { eiffelTowerFull } from '../../src/render/landmarks/paris/eiffel-tower-full.ts'
import { montparnasse } from '../../src/render/landmarks/paris/montparnasse.ts'
import { notreDame } from '../../src/render/landmarks/paris/notre-dame.ts'
import { pantheon } from '../../src/render/landmarks/paris/pantheon.ts'
import { sacreCoeur } from '../../src/render/landmarks/paris/sacre-coeur.ts'
import { sutroTowerNear, sutroTower } from '../../src/render/landmarks/sf/sutro-tower.ts'
import { sainteChapelle } from '../../src/render/landmarks/paris/sainte-chapelle.ts'
import { institutWings } from '../../src/render/landmarks/paris/palaces/institut-wings.ts'
import { grandeArche } from '../../src/render/landmarks/paris/defense-famous/grandeArche.ts'
import { saintSulpice } from '../../src/render/landmarks/paris/monuments/saint-sulpice.ts'
import { galeriesLafayette } from '../../src/render/landmarks/paris/batch3/grands.ts'
import { conciergerie } from '../../src/render/landmarks/paris/conciergerie.ts'
import { bourseCommerce } from '../../src/render/landmarks/paris/museums/bourse-commerce.ts'
import { luxembourgPalace } from '../../src/render/landmarks/paris/palaces/luxembourg.ts'
import { pantheonFull } from '../../src/render/landmarks/paris/monuments/pantheon.ts'
import { areva } from '../../src/render/landmarks/paris/defense-famous/areva.ts'
import { petitPalais } from '../../src/render/landmarks/paris/petit-palais.ts'
import { carrouselArch, porteSaintDenis, porteSaintMartin } from '../../src/render/landmarks/paris/monuments/gates.ts'
import { grandPalais } from '../../src/render/landmarks/paris/grand-palais.ts'
import { invalidesDome } from '../../src/render/landmarks/paris/invalides-dome.ts'
import { museeOrsay } from '../../src/render/landmarks/paris/musee-orsay.ts'
import { invalides } from '../../src/render/landmarks/paris/palaces/invalides.ts'
import { palaceOfFineArts_3301_lyon } from '../../src/render/landmarks/sf/palace-of-fine-arts.ts'
import { cityHall } from '../../src/render/landmarks/sf/city-hall.ts'
import { deYoungMuseum } from '../../src/render/landmarks/sf/de-young.ts'
import { columbusTower_916_kearny } from '../../src/render/landmarks/sf/columbus-tower.ts'
import { sacreCoeurFull } from '../../src/render/landmarks/paris/monuments/sacre-coeur.ts'
import { conservatoryGlasshouse } from '../../src/render/landmarks/sf/ggp-buildings.ts'
import { legionOfHonor } from '../../src/render/landmarks/sf/legion.ts'
import { alcatrazCellhouse } from '../../src/render/landmarks/sf/alcatraz.ts'
import { missionDoloresBasilica } from '../../src/render/landmarks/sf/civic-center.ts'
import { notreDameFull } from '../../src/render/landmarks/paris/notre-dame-full.ts'
import { palaisGarnier } from '../../src/render/landmarks/paris/palais-garnier.ts'
import { arcDeTriomphe } from '../../src/render/landmarks/paris/arc-de-triomphe.ts'
// escalations (agent-sonnet-esc): the show kit, the east/north frame, three builders on them, the Golden Gate's profile
import * as sf from '../../src/render/landmarks/paris/palaces/showfront.ts'
import * as en from '../../src/render/landmarks/paris/museums/enframe.ts'
import { moulinRouge } from '../../src/render/landmarks/paris/palaces/moulin-rouge.ts'
import { goldenGateDeckY } from '../../src/city/sf/bridges.ts'
import { operaBastille } from '../../src/render/landmarks/paris/museums/opera-bastille.ts'
import { goldenGateBridgeNear, goldenGateBridge } from '../../src/render/landmarks/sf/golden-gate.ts'
import { bayBridge, bayBridgeNear } from '../../src/render/landmarks/sf/bay-bridge.ts'
import * as gt from '../../src/render/landmarks/paris/monuments/gothic.ts'
import { pal as churchPal } from '../../src/render/landmarks/paris/monuments/churches.ts'
import { saintEustache } from '../../src/render/landmarks/paris/monuments/saint-eustache.ts'
import { oratoireDuLouvre, egliseAmericaine, baptisteLille, christuskirche, egliseBethanie, egliseAscension, egliseAdventisteBineau } from '../../src/render/landmarks/paris/protestant.ts'
import { terrePlein } from '../../src/render/landmarks/paris/bugs/terre-plein.ts'
import { austerlitzCap } from '../../src/render/landmarks/paris/bugs/austerlitz-cap.ts'
import { tourD2 } from '../../src/render/landmarks/paris/defense-famous/tourD2.ts'
import { avrayEglise } from '../../src/render/landmarks/paris/versailles/avray-eglise.ts'
import { cb21 } from '../../src/render/landmarks/paris/defense-famous/cb21.ts'
import { engieT1 } from '../../src/render/landmarks/paris/defense-famous/engieT1.ts'
import { coeurDefense } from '../../src/render/landmarks/paris/defense-famous/coeurDefense.ts'
import { versaillesGrandTrianon } from '../../src/render/landmarks/paris/versailles/trianon.ts'
import { marriottRiveGauche, tourBlanqui, tourBred, tourQuaiSeine, tourVandrezanne2 } from '../../src/render/landmarks/paris/batch10/towers.ts'
import { tourFetes, fetesNord, fetesOuest, fetesCream15, fetesCream16, fetesCream17, fetesCream18, fetesCream19, fetesGrey } from '../../src/render/landmarks/paris/batch10/fetes.ts'
import { templeEtoile } from '../../src/render/landmarks/paris/protestant.ts'
import { templeSaintEsprit } from '../../src/render/landmarks/paris/protestant.ts'
import { templeRedemption } from '../../src/render/landmarks/paris/protestant.ts'
import { templePentemont } from '../../src/render/landmarks/paris/protestant.ts'
import { templeAnnonciation } from '../../src/render/landmarks/paris/protestant.ts'
import { pullmanMontparnasse, superChapelle, tourAlbert, tourMercuriales, tourItalie37, tourVandrezanne, tourSequana } from '../../src/render/landmarks/paris/batch9/towers.ts'
import { superMontparnasse, hautMesnil, tourMirabeau, tourMattei } from '../../src/render/landmarks/paris/batch9/photo-towers.ts'
import { mouchotte, gareMontparnasseSlab, vaugirardSlab, chateauEauMontmartre, usineElevatrice, archivesParis, fondationEtatsUnis, heronBuilding, woodUp, boisLePretre } from '../../src/render/landmarks/paris/batch11/buildings.ts'
import { perretFranklin, palatino, malakoffSlab } from '../../src/render/landmarks/paris/batch12/buildings.ts'
import { tourFirst } from '../../src/render/landmarks/paris/defense-famous/tourFirst.ts'
import { PARK_GATES, monceauArcade, monceauBridge, monceauPyramid } from '../../src/render/landmarks/paris/batch1/parks.ts'
import { templeBelleville } from '../../src/render/landmarks/paris/protestant.ts'
import { templeBatignolles } from '../../src/render/landmarks/paris/protestant.ts'
import { tourAlto } from '../../src/render/landmarks/paris/defense-famous/tourAlto.ts'
import { tourCoupole } from '../../src/render/landmarks/paris/defense-famous/tourCoupole.ts'
import { BRASSENS_BULLS, bercyRails, brassensBelfry, buttesGrotto, citroenBallon, citroenJets, gloriette, mireDuSud, montsourisCascade, ranelaghKiosk, ranelaghManege, villetteDragon } from '../../src/render/landmarks/paris/batch1/parks.ts'
import { carpeDiem } from '../../src/render/landmarks/paris/defense-famous/carpeDiem.ts'
import { granite } from '../../src/render/landmarks/paris/defense-famous/granite.ts'
import { hekla } from '../../src/render/landmarks/paris/defense-famous/hekla.ts'
import { chapeauEve, eoleCourts, lambertJet, legallObelisk, rochersDansLeCiel, templeKiosk, templeRocher } from '../../src/render/landmarks/paris/batch3/parks.ts'
import { majunga } from '../../src/render/landmarks/paris/defense-famous/majunga.ts'
import { saintGobain } from '../../src/render/landmarks/paris/defense-famous/saintGobain.ts'
import { lariboisiereGallery, hegpGlass, ensErnests } from '../../src/render/landmarks/paris/batch1/hospitals.ts'
import { fondationCartier } from '../../src/render/landmarks/paris/batch1/cartier.ts'
import { templeLuxembourg } from '../../src/render/landmarks/paris/protestant.ts'
import { templeFoyerAme } from '../../src/render/landmarks/paris/protestant.ts'
import { templeNeuilly } from '../../src/render/landmarks/paris/protestant.ts'
import { trinity } from '../../src/render/landmarks/paris/defense-famous/trinity.ts'
import { theLink } from '../../src/render/landmarks/paris/defense-famous/theLink.ts'
import { versaillesColonnade } from '../../src/render/landmarks/paris/versailles/colonnade.ts'
import { templePetiteEtoile } from '../../src/render/landmarks/paris/protestant.ts'
import { templePlaisance } from '../../src/render/landmarks/paris/protestant.ts'
import { totemCastelbajac } from '../../src/render/landmarks/paris/defense-famous/works/memorials.ts'
import { chaiseRouge } from '../../src/render/landmarks/paris/defense-famous/works/memorials.ts'
import { institutArt, institutOceano, ircamTower } from '../../src/render/landmarks/paris/batch7/institutes.ts'
import { templeSaintPaulMontmartre } from '../../src/render/landmarks/paris/protestant.ts'
import { gaullePuteaux } from '../../src/render/landmarks/paris/defense-famous/works/memorials.ts'
import { martyrsResistance } from '../../src/render/landmarks/paris/defense-famous/works/memorials.ts'
import { gaulleCourbevoie } from '../../src/render/landmarks/paris/defense-famous/works/memorials.ts'
import { beaugrenelleLinois, beaugrenelleMagnetic, beaugrenellePont, bercy2, grandEcran } from '../../src/render/landmarks/paris/batch3/malls.ts'
import { jauresPuteaux } from '../../src/render/landmarks/paris/defense-famous/works/memorials.ts'
import { lechevallierBust } from '../../src/render/landmarks/paris/defense-famous/works/memorials.ts'
import { versaillesNeptune } from '../../src/render/landmarks/paris/versailles/neptune.ts'
import { versaillesFontaineSaintLouis } from '../../src/render/landmarks/paris/versailles/minor/fontaines-saint-louis.ts'
import { versaillesParterreMidi, versaillesParterreNord, versaillesPointDuJour, versaillesFontaineDuSoir, versaillesCouronnes, versaillesCouronnesOuest } from '../../src/render/landmarks/paris/versailles/minor/parterre-basins.ts'
import { VERSAILLES_DEPENDANCES, versaillesMinistres, versaillesGrandCommun, versaillesReservoirs, versaillesMontansier, versaillesSaintLouis, versaillesNotreDame } from '../../src/render/landmarks/paris/versailles/communs.ts'
import { versaillesRimPlatFond, versaillesRimFerACheval, versaillesRimTrefle, versaillesRimPetiteGerbe, versaillesRimLaocoon, versaillesFontaineEnfantsOiseaux, versaillesFontaineEnfantsPoissons, versaillesFontaineAmour, versaillesPavillonFrancais, versaillesPavillonFrais, versaillesBuffetEau } from '../../src/render/landmarks/paris/versailles/minor/trianon-garden.ts'
import { versaillesTheatreEau, versaillesEnfantsDores, versaillesTroisFontaines, versaillesBassinDomes, versaillesObeliscBasin, versaillesBassinDauphin, versaillesBassinFranceTriomphante } from '../../src/render/landmarks/paris/versailles/minor/bosquets.ts'
import { bellevilleCascade, bellevilleBelvedere, bellevilleVines, batignollesRocks, batignollesKiosk, serresAuteuil, acclimVoliere, acclimSeoul, acclimRocher } from '../../src/render/landmarks/paris/batch2/parks.ts'
import { brassensHalls, closHut, brassensAmphi, bagatelleRocher, kahnVillage, kahnSerre, billancourtParasols, cloudCascade, cloudBasins, cloudGrandJet } from '../../src/render/landmarks/paris/batch6/parks.ts'
import { signauxLumineux, slatSerra, burenCarrefour, burenRonde, utsurohiMiyawaki, cheminees, voitureLampadaireBufalino } from '../../src/render/landmarks/paris/defense-famous/works/abstractWest.ts'
import { pointCroissance, defonce, venetLignes, sculpteurDeNuages, tracesDeNosPeres, afterOlympia, cubeSphereGold, bc1Jakober, bancPublic, nympheasPhilolaos, oiseauMecanique } from '../../src/render/landmarks/paris/defense-famous/works/abstractEast.ts'
import { defenseToscano, defenseMiro, defensePouvreau, defenseLieuxDuCorps, defenseHercules, defenseDameLune, defenseTerreDerbre, defenseGrenouille, defenseOphelie, defenseDanse, defenseSomnambule, defenseHommesCite, defenseCorolles, defenseDialogue } from '../../src/render/landmarks/paris/defense-famous/works/figurativeEast.ts'
import { versaillesFontaineQuatrePaves } from '../../src/render/landmarks/paris/versailles/minor/fontaines-saint-louis.ts'
import { oiseauJaz } from '../../src/render/landmarks/paris/defense-famous/works/memorials.ts'
import { perronetStatue } from '../../src/render/landmarks/paris/defense-famous/works/memorials.ts'
import { perspectiveKaravan } from '../../src/render/landmarks/paris/defense-famous/works/memorials.ts'
import { citeMusique } from '../../src/render/landmarks/paris/batch6/cite.ts'
import { arenesWestWall } from '../../src/render/landmarks/paris/batch6/arenes-wall.ts'
import { galerieVivienne, passageJouffroy, passagePanoramas } from '../../src/render/landmarks/paris/batch6/passages.ts'
import { templeRencontre } from '../../src/render/landmarks/paris/protestant.ts'
import { egliseBillettes } from '../../src/render/landmarks/paris/protestant.ts'
import { casinoParis, conseilDoor, gymnase, marigny, mogador, quaiOrsay, sallePleyel, trianonRochechouart, varietes } from '../../src/render/landmarks/paris/batch6/fronts.ts'
import { museeCernuschi, museeCamondo, hotelBiron, maisonBalzac, vieRomantique, museeMoreau, museeBourdelle, museeZadkine, maisonLaRoche } from '../../src/render/landmarks/paris/batch4/hotels.ts'
import { atlantiqueTwinEast, atlantiqueTwinWest, sncfCampus, sncfCampusCourt, mercureDrum, amundiVaugirard, bofillCatalogne, bofillCatalogneSouth, bofillCatalogneGlazed } from '../../src/render/landmarks/paris/montsud/atlantique.ts'
import { canalPasserelleBirkin, canalPasserelleSchneider, canalPasserelleRiva, canalPasserelleArletty, canalPasserelleMorgan, canalPasserelleVillette, canalQuaysMarais, canalQuaysRecollets, canalQuaysCombat } from '../../src/render/landmarks/paris/audit/canal-saint-martin.ts'
import { luxembourgBassin, luxembourgKiosque, tuileriesBassinRond, tuileriesOctogone, tuileriesKiosk, naumachie } from '../../src/render/landmarks/paris/venues/gardens.ts'
import { charlieParker, vasque, vasqueFloat, tunisieBooks, chronos10, mindAccumulation, tierraDeMexico, rougemontEspaces, globeSymbolique, spheradesWest, spheradesEast } from '../../src/render/landmarks/paris/bugs/artworks.ts'
import { egliseBonSecours } from '../../src/render/landmarks/paris/protestant.ts'
import { egliseDanoise } from '../../src/render/landmarks/paris/protestant.ts'
import { defenseGreen, tourCoupoleFar, tourTriangle } from '../../src/render/landmarks/paris/batch7/defense.ts'
import { egliseSuedoise } from '../../src/render/landmarks/paris/protestant.ts'
import { unescoEnclosure } from '../../src/render/landmarks/paris/batch2/unesco-enclosure.ts'
import { egliseTrinite } from '../../src/render/landmarks/paris/protestant.ts'
import { hotelMeridienEtoile, tourHorizons } from '../../src/render/landmarks/paris/audit/towers.ts'
import { citeRefugeArmeeDuSalut } from '../../src/render/landmarks/paris/audit/refuge.ts'
import { porcelaineriesClignancourt } from '../../src/render/landmarks/paris/industrial/porcelainerie-clignancourt.ts'
import { egliseSaintMarcel } from '../../src/render/landmarks/paris/protestant.ts'
import { hallSaintMartin, hallSaintQuentin, hallSecretan } from '../../src/render/landmarks/paris/audit/iron-halls.ts'
import { egliseSaintPierre } from '../../src/render/landmarks/paris/protestant.ts'
import { pavillonGabriel, pavillonLaurent, pavillonLedoyen, pavillonLenotre, theatreConcorde } from '../../src/render/landmarks/paris/audit/champs-pavilions.ts'
import { bnfEsplanadeDeck, squareVertGalant } from '../../src/render/landmarks/paris/audit/landscape.ts'
import { pagodeAsiatiqueRouge } from '../../src/render/landmarks/paris/worship.ts'
import { ministereCulture } from '../../src/render/landmarks/paris/audit/ministere-culture.ts'
import { templeTeoChew } from '../../src/render/landmarks/paris/worship.ts'
import { cathedraleSaintEtienne, synagogueBuffault, synagogueSainteIsaure, synagogueMichkenot, synagogueBelleville, synagogueNeuilly, eglisesSaintsArchanges, synagogueChasseloup } from '../../src/render/landmarks/paris/worship.ts'
import { cathedraleArmenienne } from '../../src/render/landmarks/paris/worship.ts'
import { eglisesSaintSava } from '../../src/render/landmarks/paris/worship.ts'
import { FOLIES, grandeHalle } from '../../src/render/landmarks/paris/venues/villette.ts'
import { templeAmour, templeAmitie, immeubleTheosophique } from '../../src/render/landmarks/paris/worship.ts'
import { centreEuropeenJudaisme } from '../../src/render/landmarks/paris/worship.ts'
import { centreCulturelMusulman } from '../../src/render/landmarks/paris/worship.ts'
import { synagogueLevallois } from '../../src/render/landmarks/paris/worship.ts'
import { bourbonGate } from '../../src/render/landmarks/paris/palaces/bourbon-gate.ts'
import { synagogueNazareth } from '../../src/render/landmarks/paris/worship.ts'
import { hotelGrandOrient } from '../../src/render/landmarks/paris/worship.ts'
import { templeAntoiniste, templeAntoiniste17, templeAntoiniste19, egliseSaintSerge, synagogueMjlf, synagogueLesPortesDeLaPaix, synagogueRashi, synagogueMichkenotYaacov, egliseArmenienneIssy, egliseSaintNicolasBoulogne, egliseSaintSeraphinSarov, chapelleHumanite, synagogueCopernic, theatreTourEiffel, cremationPereLachaise } from '../../src/render/landmarks/paris/worship.ts'  // lmW21
import { cloudReservoir } from '../../src/render/landmarks/paris/versailles/road.ts'
import { cloudRond } from '../../src/render/landmarks/paris/versailles/road.ts'
import { breteuil } from '../../src/render/landmarks/paris/versailles/road.ts'
import { cloudFronton } from '../../src/render/landmarks/paris/versailles/road.ts'
import { cloudGate } from '../../src/render/landmarks/paris/versailles/road.ts'
import { avrayFontaine } from '../../src/render/landmarks/paris/versailles/road.ts'
import { VERSAILLES_ROAD } from '../../src/render/landmarks/paris/versailles/road.ts'
import { grandeGalerieEvolution } from '../../src/render/landmarks/paris/audit/evolution.ts'
import { versaillesPetitTrianon } from '../../src/render/landmarks/paris/versailles/trianon.ts'
import { TRIANON_BUILDERS } from '../../src/render/landmarks/paris/versailles/trianon.ts'
import { anneFrankPergola, cainLapidaire, robinierCrutch, vivianiFontaine, vivianiStones } from '../../src/render/landmarks/paris/batch5/parks.ts'
import { SF_BUILDERS } from '../../src/render/landmarks/sf/index.ts'
import { P39_EDGES } from '../../src/render/landmarks/sf/pier39-style.ts'
import { PROCEDURAL } from '../../src/render/landmarks/procedural.ts'
import { PARIS_FLOWER_GARDENS } from '../../src/render/landmarks/paris/batch6/flower-gardens.ts'
import { boucicautKiosk, boucicautMonument, fontaineVierge } from '../../src/render/landmarks/paris/batch5/parks.ts'
import { ajaccioBust, ajaccioGroup, ajaccioStele, arsenalBoatsNorth, arsenalBoatsSouth } from '../../src/render/landmarks/paris/batch5/parks.ts'
import { tinoBay, tinoSculptures, tinoStar } from '../../src/render/landmarks/paris/batch5/parks.ts'
import { defensePlaza } from '../../src/render/landmarks/paris/defense2/defensePlaza.ts'
import { kupkaAB } from '../../src/render/landmarks/paris/defense2/kupkaAB.ts'
import { kupkaC } from '../../src/render/landmarks/paris/defense2/kupkaC.ts'
import { residenceLesDauphins } from '../../src/render/landmarks/paris/defense2/residenceLesDauphins.ts'
import { residenceMarechalLeclerc } from '../../src/render/landmarks/paris/defense2/residenceMarechalLeclerc.ts'
import { tourEnedis } from '../../src/render/landmarks/paris/defense2/tourEnedis.ts'
import { residenceVision80 } from '../../src/render/landmarks/paris/defense2/residenceVision80.ts'
import { hotelRenaissance } from '../../src/render/landmarks/paris/defense2/hotelRenaissance.ts'
import { tourPascalA } from '../../src/render/landmarks/paris/defense2/tourPascalA.ts'
import { tourPascalB } from '../../src/render/landmarks/paris/defense2/tourPascalB.ts'
import { tourIdemia } from '../../src/render/landmarks/paris/defense2/tourIdemia.ts'
import { lePacifique } from '../../src/render/landmarks/paris/defense2/lePacifique.ts'
import { tokyoParvis } from '../../src/render/landmarks/paris/palaces/tokyo.ts'
import { odeon } from '../../src/render/landmarks/paris/palaces/odeon.ts'
import { marcheSaintGermain } from '../../src/render/landmarks/paris/palaces/marche-saint-germain.ts'
import { iena } from '../../src/render/landmarks/paris/palaces/iena.ts'
import { hotelBeauvau } from '../../src/render/landmarks/paris/palaces/hotel-beauvau.ts'
import { residenceLouisPouey } from '../../src/render/landmarks/paris/defense2/residenceLouisPouey.ts'
import { apollonia } from '../../src/render/landmarks/paris/defense2/apollonia.ts'
import { leColisee } from '../../src/render/landmarks/paris/defense2/leColisee.ts'
import { drouot } from '../../src/render/landmarks/paris/palaces/drouot.ts'
import { quartierAudranA } from '../../src/render/landmarks/paris/defense2/quartierAudranA.ts'
import { quartierAudranB } from '../../src/render/landmarks/paris/defense2/quartierAudranB.ts'
import { espace21 } from '../../src/render/landmarks/paris/defense2/espace21.ts'
import { brongniart } from '../../src/render/landmarks/paris/palaces/brongniart.ts'
import { tourSequoia } from '../../src/render/landmarks/paris/defense2/tourSequoia.ts'
import { tourVoltaire } from '../../src/render/landmarks/paris/defense2/tourVoltaire.ts'
import { campusea } from '../../src/render/landmarks/paris/defense2/campusea.ts'
import { legionHonneur } from '../../src/render/landmarks/paris/palaces/legion-honneur.ts'
import { lesGemeaux } from '../../src/render/landmarks/paris/defense2/lesGemeaux.ts'
import { societeGenerale } from '../../src/render/landmarks/paris/defense2/societeGenerale.ts'
import { tourBasalte } from '../../src/render/landmarks/paris/defense2/tourBasalte.ts'
import { lapinAgile } from '../../src/render/landmarks/paris/palaces/lapin-agile.ts'
import { observatoireFountain } from '../../src/render/landmarks/paris/palaces/observatoire-fountain.ts'
import { tourEmblem } from '../../src/render/landmarks/paris/defense2/tourEmblem.ts'
import { tourFranklin } from '../../src/render/landmarks/paris/defense2/tourFranklin.ts'
import { egalite } from '../../src/render/landmarks/paris/defense2/egalite.ts'
import { observatoire } from '../../src/render/landmarks/paris/palaces/observatoire.ts'
import { laPacific } from '../../src/render/landmarks/paris/defense2/laPacific.ts'
import { tourEria } from '../../src/render/landmarks/paris/defense2/tourEria.ts'
import { olympia } from '../../src/render/landmarks/paris/palaces/olympia.ts'
import { chateletTheatre, theatreDeLaVille } from '../../src/render/landmarks/paris/palaces/chatelet.ts'
import { hotelMonnaie } from '../../src/render/landmarks/paris/palaces/hotel-monnaie.ts'
import { cigale } from '../../src/render/landmarks/paris/palaces/cigale.ts'
import { operaComique } from '../../src/render/landmarks/paris/palaces/opera-comique.ts'
import { nuagesTower } from '../../src/render/landmarks/paris/defense2/nuages-kit.ts'
import { keiko } from '../../src/render/landmarks/paris/commercial1/keiko.ts'
import { weworkFrance } from '../../src/render/landmarks/paris/commercial1/weworkFrance.ts'
import { creditMutuelBerthier } from '../../src/render/landmarks/paris/commercial1/creditMutuelBerthier.ts'
import { hyattEtoile } from '../../src/render/landmarks/paris/commercial1/hyattEtoile.ts'
import { rochechouart } from '../../src/render/landmarks/paris/palaces/rochechouart.ts'
import { bourseTravail } from '../../src/render/landmarks/paris/palaces/bourse-travail.ts'
import { orangeBridge } from '../../src/render/landmarks/paris/commercial1/orangeBridge.ts'
import { grandsMoulins } from '../../src/render/landmarks/paris/palaces/grands-moulins.ts'
import { tourLaSabliere } from '../../src/render/landmarks/paris/commercial1/tourLaSabliere.ts'
import { tourDGA } from '../../src/render/landmarks/paris/commercial1/tourDGA.ts'
import { franceTelevisions } from '../../src/render/landmarks/paris/commercial1/franceTelevisions.ts'
import { tribunalCommerce } from '../../src/render/landmarks/paris/palaces/tribunal-commerce.ts'
import { passyKennedy } from '../../src/render/landmarks/paris/commercial1/passyKennedy.ts'
import { lumiereBercy } from '../../src/render/landmarks/paris/commercial1/lumiereBercy.ts'
import { stMicroMontrouge } from '../../src/render/landmarks/paris/commercial1/stMicroMontrouge.ts'
import { elysee } from '../../src/render/landmarks/paris/palaces/elysee.ts'
import { posteLouvre } from '../../src/render/landmarks/paris/palaces/poste-louvre.ts'
import { lePigalle } from '../../src/render/landmarks/paris/commercial1/lePigalle.ts'
import { malesherbes5 } from '../../src/render/landmarks/paris/commercial1/malesherbes5.ts'
import { courComptes } from '../../src/render/landmarks/paris/palaces/cour-comptes.ts'
import { carreauTemple } from '../../src/render/landmarks/paris/palaces/carreau-temple.ts'
import { lesueurOperaBlock } from '../../src/render/landmarks/paris/commercial1/lesueurOperaBlock.ts'
import { plazaAthenee } from '../../src/render/landmarks/paris/commercial1/plazaAthenee.ts'
import { homeHamonicMasson } from '../../src/render/landmarks/paris/commercial1/homeHamonicMasson.ts'
import { paquebot } from '../../src/render/landmarks/paris/commercial1/paquebot.ts'
import { liszt7 } from '../../src/render/landmarks/paris/commercial1/liszt7.ts'
import { stHonore352 } from '../../src/render/landmarks/paris/commercial1/stHonore352.ts'
import { palaisBerlitz } from '../../src/render/landmarks/paris/commercial1/palaisBerlitz.ts'
import { hennebique } from '../../src/render/landmarks/paris/commercial1/hennebique.ts'
import { cercleNationalArmees } from '../../src/render/landmarks/paris/commercial1/cercleNationalArmees.ts'
import { liszt3 } from '../../src/render/landmarks/paris/commercial1/liszt3.ts'
import { creditLyonnais } from '../../src/render/landmarks/paris/commercial1/creditLyonnais.ts'
import { stHonore368 } from '../../src/render/landmarks/paris/commercial1/stHonore368.ts'
import { felixPotin } from '../../src/render/landmarks/paris/commercial1/felixPotin.ts'
import { hotelFauchon } from '../../src/render/landmarks/paris/commercial1/hotelFauchon.ts'
import { bhv } from '../../src/render/landmarks/paris/palaces/bhv.ts'
import { foliesBergere } from '../../src/render/landmarks/paris/palaces/folies-bergere.ts'
import { decouverte } from '../../src/render/landmarks/paris/palaces/decouverte.ts'
import { halleFreyssinet } from '../../src/render/landmarks/paris/palaces/halle-freyssinet.ts'
import { theatreChampsElysees } from '../../src/render/landmarks/paris/palaces/champs-elysees-theatre.ts'
import { hotelSale } from '../../src/render/landmarks/paris/palaces/hotel-sale.ts'
import { porteDoree } from '../../src/render/landmarks/paris/palaces/porte-doree.ts'
import { hotelToulouse } from '../../src/render/landmarks/paris/palaces/hotel-toulouse.ts'
import { bonMarche } from '../../src/render/landmarks/paris/palaces/bon-marche.ts'
import { lutetia } from '../../src/render/landmarks/paris/palaces/lutetia.ts'
import { medicisFountain } from '../../src/render/landmarks/paris/palaces/medicis-fountain.ts'
import { palaisFemme } from '../../src/render/landmarks/paris/palaces/palais-femme.ts'
import { bataclan } from '../../src/render/landmarks/paris/palaces/bataclan.ts'
import { cafeDeFlore, lesDeuxMagots, fouquets, laCoupole, leDome, laRotonde, maxims, bouillonChartier, laduree } from '../../src/render/landmarks/paris/palaces/cafes.ts'
import { bercyMinistry } from '../../src/render/landmarks/paris/palaces/bercy.ts'
import { grandRex } from '../../src/render/landmarks/paris/palaces/grand-rex.ts'
import { galliera, gallieraSquare } from '../../src/render/landmarks/paris/palaces/galliera.ts'
import { palaisAlma, russianCentreBlock } from '../../src/render/landmarks/paris/palaces/alma.ts'
import { canopee } from '../../src/render/landmarks/paris/palaces/canopee.ts'
import { palaisRoyal } from '../../src/render/landmarks/paris/palaces/palais-royal.ts'
import { bourbonCourts } from '../../src/render/landmarks/paris/palaces/bourbon-courts.ts'
import { maisonRadio } from '../../src/render/landmarks/paris/palaces/maison-radio.ts'
import { luxembourgMuseum, luxembourgOrangerie } from '../../src/render/landmarks/paris/palaces/luxembourg-museum.ts'
import { louxor } from '../../src/render/landmarks/paris/palaces/louxor.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/landmarks.jsonl'), RAND = +arg('rand', '40')
// streamed as emitted: holding every line in memory runs V8 out of heap once the golden passes ~2 GB
mkdirSync(dirname(OUT), { recursive: true })
// a scratch golden must not overwrite the shared one (agents did, twice, by passing the path positionally); checked before the open, which truncates
if (process.env.LMONLY && OUT === 'runtime/golden/out/landmarks.jsonl') { console.error('LMONLY set: pass out=<scratch path>, the shared golden is not overwritten by a partial run'); process.exit(2) }
const fd = openSync(OUT, 'w')
let nLines = 0
// closed on exit, so blocks appended at the end of this file still write (do not add a closeSync below)
process.on('exit', () => { closeSync(fd); console.log(`${nLines} lines → ${OUT}`) })
// R (rotors, each with its own sub-mesh), GR (grounds), DK (decks), W (water), PL (plants): only when non-empty, so every other record stays byte-identical
const mesh = (m: MeshBuilder): Record<string, unknown> => ({
  P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices,
  ...(m.rotors.length ? { R: m.rotors.map((r) => ({ x: r.x, y: r.y, z: r.z, nx: r.nx, ny: r.ny ?? 0, nz: r.nz, rpm: r.rpm, mesh: mesh(r.mb) })) } : {}),
  ...(m.grounds.length ? { GR: m.grounds } : {}),
  ...(m.decks.length ? { DK: m.decks } : {}),
  ...(m.water.length ? { W: m.water } : {}),  // moving water features (water.ts WaterFeature), raw
  ...(m.signs.length ? { SG: m.signs } : {}),  // signs the model asked for (signage.ts PlacedSign), raw; an undefined optional drops out. emit() keeps SG only for SG_PORTED names (SGALL=1 keeps all)
  ...(m.plants.length ? { PL: m.plants } : {}),  // library plants (buildings.ts plants), raw; an undefined dy drops out. emit() keeps PL only for PL_PORTED names
})
const ONLY = process.env.LMONLY ? new Set(process.env.LMONLY.split(',')) : null  // LMONLY=key,key: scratch golden of just those names
// builders whose C++ port fills MeshBuilder.plants (and so compare PL); all nine listed ports fill them (pier27Plaza, teaGardenLandscape, jardinPerspective, jardinAnnexes, unescoJardin, dahliaDell, lombardGardens, quaiBranly, hallesGarden)
const PL_PORTED = new Set<string>(['pier27Plaza', 'teaGardenLandscape', 'jardinPerspective', 'jardinAnnexes', 'unescoJardin', 'dahliaDell', 'lombardGardens', 'quaiBranly', 'hallesGarden'])
const stripPL = (x: any): void => { if (x && typeof x === 'object') { if (x.P && x.PL) delete x.PL; for (const v of Object.values(x)) stripPL(v) } }
// builders whose C++ port fills MeshBuilder.signs (and so compare SG): the list lives in runtime/golden/sg-ported.json (one name array), grown as headers are converted
const SG_PORTED = new Set<string>(JSON.parse(readFileSync('runtime/golden/sg-ported.json', 'utf8')))
const stripSG = (x: any): void => { if (x && typeof x === 'object') { if (x.P && x.SG) delete x.SG; for (const v of Object.values(x)) stripSG(v) } }
const emit = (o: unknown): void => { if (!PL_PORTED.has((o as any).name)) stripPL(o); if (!SG_PORTED.has((o as any).name) && !process.env.SGALL) stripSG(o); if (ONLY && !ONLY.has((o as any).name)) return; writeSync(fd, JSON.stringify(o) + '\n'); nLines++ }

// ---- deterministic randomness (mulberry32) ----
let seed = 0x1badf00d
const rnd = (): number => { seed = (seed + 0x6d2b79f5) | 0; let t = Math.imul(seed ^ (seed >>> 15), 1 | seed); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296 }
const R = (a: number, b: number): number => a + (b - a) * rnd()
const pick = <T,>(xs: T[]): T => xs[Math.floor(rnd() * xs.length)]
const col = (): number[] => [R(0, 1), R(0, 1), R(0, 1)]

// ---- the real non-exported functions of landmarks.ts, from source text ----
const src = readFileSync('src/render/landmarks.ts', 'utf8').split('\n')
const grab = (startRe: RegExp, endLine: string): string => {
  const s = src.findIndex((l) => startRe.test(l))
  if (s < 0) throw new Error('not found ' + startRe)
  let e = s
  while (src[e] !== endLine) e++
  return src.slice(s, e + 1).join('\n').replace(/^export /, '')
}
const FN = ['inFrame', 'pointInRing', 'distanceToRing', 'fitFront', 'fitSnug', 'fitAt', 'fitTo', 'fitMinArea', 'fitAlong', 'groundedParts', 'convexHull', 'partsUnion', 'rectRing', 'modelHeight']
const code = [
  ...FN.map((n) => grab(new RegExp(`^(export )?function ${n}\\(`), '}')),
  grab(/^ {6}const inward = /, '      }'),
  grab(/^ {6}const shrink = /, '      }'),
].join('\n')
const js = transformSync(code, { loader: 'ts' }).code
const L = new Function('offsetRing', 'unpackPoints', js + `\nreturn { ${[...FN, 'inward', 'shrink'].join(', ')} }`)(offsetRing, unpackPoints) as Record<string, (...a: any[]) => any>

// ---- a sample part for rotated / fourSides / placed ----
const samplePart = (k: number): MeshBuilder => {
  const m = new MeshBuilder()
  kit.block(m, -2, 2, -1, 0, 0, 3 + k, [0.7, 0.6, 0.5])
  kit.pane(m, '-z', -1, 0.5, 1, 1.2 + k, 1.5, [0.2, 0.2, 0.25])
  prism(m, 1, 1, 0, 2, 0.5, 6 + k, [0.4, 0.5, 0.6], 0, 0.3)
  if (k) kit.pediment(m, -2, 2, -1.2, 3 + k, 1.2, 0.6, [0.8, 0.8, 0.7])
  return m
}

// ---- prim cases: name -> runner over positional args (null = undefined) ----
type A = any[]
const U = (a: A): A => a.map((x) => (x === null ? undefined : x))
const PRIMS: Record<string, (m: MeshBuilder, a: A) => void> = {
  box: (m, a) => box(m, ...(a as [number, number, number, number, number, number, any, number?])),
  prism: (m, a) => (prism as any)(m, ...U(a)),
  disc: (m, a) => (disc as any)(m, ...U(a)),
  block: (m, a) => (kit.block as any)(m, ...a),
  roof: (m, a) => (kit.roof as any)(m, ...a),
  pane: (m, a) => (kit.pane as any)(m, ...U(a)),
  windows: (m, a) => (kit.windows as any)(m, ...U(a)),
  archedPane: (m, a) => (kit.archedPane as any)(m, ...a),
  pointedPane: (m, a) => (kit.pointedPane as any)(m, ...a),
  pediment: (m, a) => (kit.pediment as any)(m, ...a),
  dome: (m, a) => (kit.dome as any)(m, ...U(a)),
  pinnacle: (m, a) => (kit.pinnacle as any)(m, ...a),
  turret: (m, a) => (kit.turret as any)(m, ...a),
  column: (m, a) => (kit.column as any)(m, ...U(a)),
  classicalColumn: (m, a) => (classicalColumn as any)(m, ...U(a)),
  lathe: (m, a) => (colLathe as any)(m, ...U(a)),
  beam: (m, a) => (kit.beam as any)(m, ...U(a)),
  boxAlong: (m, a) => (boxAlong as any)(m, ...U(a)),
  courtFacade: (m, a) => (kit.courtFacade as any)(m, ...a),
  rotated: (m, a) => kit.rotated(m, samplePart(a[0]), a[1]),
  fourSides: (m, a) => kit.fourSides(m, samplePart(a[0])),
  placed: (m, a) => kit.placed(m, samplePart(a[0]), a[1], a[2], a[3]),
  // the facade callback is fixed: which wall decides the dressing (the C++ test carries the same lambda)
  courtWalls: (m, a) => kit.courtWalls(m, a[0], (q, len, which) =>
    kit.courtFacade(q, len, 10 + (which === 'far' ? 2 : which === 'near' ? 0 : 1),
      { stone: [0.8, 0.75, 0.65], trim: [0.9, 0.88, 0.8], dark: [0.1, 0.1, 0.12], reliefs: which === 'far', lucarnes: which !== 'side', passage: which === 'near' })),
}
// ---- escalation helpers: models.ts boxSubdivided + slopedSlab, showfront.ts letters/bands, enframe.ts tools (the C++ test carries the same toolsDemo) ----
export const toolsDemo = (T: en.Tools): void => {
  const sq: en.P2[] = [[0, 0], [6, 0], [6, 4], [0, 4]]
  const sqCW: en.P2[] = [...sq].reverse()
  const Lp: en.P2[] = [[0, 0], [8, 0], [8, 3], [3, 3], [3, 7], [0, 7]]
  const side: [number, number, number] = [0.8, 0.7, 0.6], top: [number, number, number] = [0.5, 0.5, 0.52]
  T.poly([[0, 0, 0], [4, 0, 0], [4, 0, 3], [0, 0, 3]], [0.5, 0.4, 0.3], [0, -1, 0])
  T.poly([[0, 0, 0], [4, 0, 0], [5, 0, 2], [2, 0, 4], [-1, 0, 2]], [0.3, 0.4, 0.5], [0, 1, 0])
  T.poly([[0, 0, 0], [1, 0, 0]], [0.3, 0.4, 0.5], [0, 1, 0])
  T.mottled([[0, 0, 0], [7, 0, 0], [7, 0, 5], [0, 0, 5]], [0.6, 0.6, 0.55], [0, -1, 0])
  T.mottled([[0, 0, 0], [7, 2, 0], [7, 2, 5], [0, 0, 5]], [0.6, 0.6, 0.55], [0, -1, 0], 1.6, 0.06)
  T.cap(Lp, 5, [0.5, 0.5, 0.5])
  T.wall([0, 0], [6, 0], 0, 4, [0.7, 0.7, 0.7])
  T.wall([0, 0], [6, 3], 1, (e, n) => 4 + 0.1 * e + 0.05 * n, [0.7, 0.6, 0.5], 2, 0.04)
  T.wall([0, 0], [0.01, 0], 0, 4, [0.7, 0.7, 0.7])
  T.prism(sq, 0, 5, side)
  T.prism(sqCW, 1, 6, side, null)
  T.prism(Lp, 0, 4, side, top, 3, 0.02)
  T.prism(sq, 0, (e, n) => 5 + 0.2 * e, side, top)
  T.prism(sq, (e) => 0.1 * e, 7, side, top, 2)
  T.beam([0, 0, 0], [0, 0, 5], 0.3, [0.4, 0.4, 0.4])
  T.beam([0, 0, 0], [4, 3, 2], 0.2, [0.4, 0.4, 0.4], 0.4)
  T.beam([1, 1, 1], [1, 1, 1.0005], 0.2, [0.4, 0.4, 0.4])
  T.band([[0, 0], [10, 0]], [[0, 3], [10, 3]], 0, 5, side, top)
  T.band([[10, 3], [0, 3]], [[10, 0], [0, 0]], 1, 4, side, top, 2.5, 0.05)
  T.band([[0, 0], [5, -1], [10, 0]], [[0, 4], [5, 3], [10, 4]], 0, 6, side, top, 3, 0.02)
}
Object.assign(PRIMS, {
  boxSubdivided: (m: MeshBuilder, a: A) => (boxSubdivided as any)(m, ...U(a)),
  slopedSlab: (m: MeshBuilder, a: A) => (slopedSlab as any)(m, a[0], a[1], a[2], a[3], (z: number) => a[4] + a[5] * z + a[6] * z * z, ...U(a.slice(7))),
  lettersOn: (m: MeshBuilder, a: A) => sf.lettersOn(m, a[0], a[1], a[2], a[3], a[4], a[5]),
  lettersRound: (m: MeshBuilder, a: A) => sf.lettersRound(m, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]),
  lettersAlong: (m: MeshBuilder, a: A) => sf.lettersAlong(m, a[0], a[1], a[2], a[3], a[4], a[5]),
  bandRound: (m: MeshBuilder, a: A) => sf.bandRound(m, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9] ?? undefined),
  capRound: (m: MeshBuilder, a: A) => (sf.capRound as any)(m, ...U(a)),
  litOn: (m: MeshBuilder, a: A) => (sf.litOn as any)(m, ...U(a)),
  discFront: (m: MeshBuilder, a: A) => (sf.discFront as any)(m, ...U(a)),
  // args: [ring (east/north), fit {hx, hz, height, ring?, grade?}, EN?]: registerRing (or registerRingEN with a toLocal turn) then toolsDemo
  enframeTools: (m: MeshBuilder, a: A) => toolsDemo(en.tools(m, a[2] ? en.registerRingEN(a[0], frameFit(a[1])) : en.registerRing(a[0], frameFit(a[1])))),
})
// fit.toLocal for the frame cases: a world point (x, z) turned by `rot` about (cx, cz), as placeSteps does
const frameFit = (f0: any): any => { const f = f0.gk ? { ...f0, groundAt: (x: number, z: number) => f0.gk[0] + f0.gk[1] * x + f0.gk[2] * z } : f0; return f.rot === undefined ? f : { ...f, toLocal: (wx: number, wz: number) => { const dx = wx - f.cx, dz = wz - f.cz; return { x: dx * Math.cos(f.rot) - dz * Math.sin(f.rot), z: dx * Math.sin(f.rot) + dz * Math.cos(f.rot) } } } }
// gothic.ts helpers: a face frame (face, plane) on the mesh, then the helper (agent-sonnet-esc2)
Object.assign(PRIMS, {
  roseWindow: (m: MeshBuilder, a: A) => gt.roseWindow(gt.faceFrame(m, a[0], a[1]), a[2], a[3], a[4], a[5]),
  gothicBalustrade: (m: MeshBuilder, a: A) => gt.gothicBalustrade(gt.faceFrame(m, a[0], a[1]), a[2], a[3], a[4], a[5], a[6]),
  gothicPinnacle: (m: MeshBuilder, a: A) => gt.pinnacle(m, a[0], a[1], a[2], a[3], a[4], a[5], a[6]),
  flyingButtress: (m: MeshBuilder, a: A) => gt.flyingButtress(m, a[0], a[1], a[2], a[3], a[4]),
  gothicPortal: (m: MeshBuilder, a: A) => gt.gothicPortal(gt.faceFrame(m, a[0], a[1]), a[2], a[3], a[4], a[5], a[6]),
  cappedTurret: (m: MeshBuilder, a: A) => (gt.cappedTurret as any)(m, ...U(a)),
})
const prim = (name: string, args: A): void => {
  const m = new MeshBuilder()
  PRIMS[name](m, args)
  emit({ k: 'prim', name, args, mesh: mesh(m) })
}
const FACES = ['-z', '+z', '-x', '+x']
const ORDERS = [undefined, 'tuscan', 'doric', 'ionic', 'corinthian']
const TIERS = [undefined, 'near', 'mid', 'far']

for (let i = 0; i < RAND; i++) {
  prim('box', [R(-5, 5), R(0, 9), R(-5, 5), R(0.1, 3), R(0.1, 3), R(0.1, 3), col(), pick([0, 1, 0.5, 0.125])])
  prim('prism', [R(-5, 5), R(-5, 5), R(0, 3), R(3, 9), R(0.2, 3), pick([3, 4, 5, 8, 12, 16]), col(), pick([null, 0, 0.109375]), pick([null, 0.02, 0.5, 2]), pick([null, true, false]), pick([null, 0, Math.PI / 4, 0.3])])
  prim('disc', [R(-5, 5), R(0, 5), R(-5, 5), R(0.1, 2), col(), pick([null, 0, 0.5]), pick([null, 6, 12, 7])])
  prim('block', [R(-9, 0), R(0, 9), R(-9, 0), R(0, 9), R(0, 2), R(3, 20), col()])
  prim('roof', [R(-9, -1), R(1, 9), R(-9, -1), R(1, 9), R(5, 15), R(1, 8), pick([0, 2, 4.5]), pick([0, 1, 3]), col()])
  prim('pane', [pick(FACES), R(-5, 5), R(-4, 4), R(0, 5), R(0.4, 3), R(0.5, 4), col(), pick([null, 0.02, 0.2])])
  prim('windows', [pick(FACES), R(-5, 5), R(-6, -1), R(1, 8), R(0, 4), R(0.6, 1.5), R(1, 2.5), R(1.5, 3.5), col(), pick([null, col()])])
  prim('archedPane', [R(-5, 5), R(-3, 3), R(0, 3), R(1, 3), R(2, 6), col()])
  prim('pointedPane', [R(-5, 5), R(-3, 3), R(0, 3), R(1, 3), R(3, 9), col()])
  prim('pediment', [R(-6, -1), R(1, 6), R(-3, 3), R(5, 12), R(0.5, 3), R(0.2, 2), col()])
  prim('dome', [R(-3, 3), R(-3, 3), R(5, 15), R(2, 9), R(1, 8), col(), pick([null, 8, 12, 16]), pick([null, col()])])
  prim('pinnacle', [R(-3, 3), R(-3, 3), R(5, 15), R(2, 9), R(0.3, 1.5), col()])
  prim('turret', [R(-3, 3), R(-3, 3), R(5, 9), R(10, 16), R(0.8, 2.5), R(1, 5), col(), col()])
  prim('beam', [[R(-5, 5), R(0, 9), R(-5, 5)], [R(-5, 5), R(0, 9), R(-5, 5)], R(0.05, 0.6), col(), pick([null, 0.03, 0.4])])
  prim('boxAlong', [R(-5, 5), R(0, 9), R(-5, 5), R(0.2, 4), R(0.2, 4), R(0.2, 4), R(-3.2, 3.2), col(), pick([null, 0.5])])
  prim('lathe', [R(-3, 3), R(-3, 3), [[R(0.3, 2), 0], [R(0.3, 2), R(0.5, 2)], [R(0.1, 2), R(2, 5)]], pick([3, 6, 12]), col(), pick([null, 0, 0.5]), pick([null, 0.07, 0.2])])
  const co = { order: pick(ORDERS), tier: pick(TIERS), tag: pick([undefined, 0, 0.125]), heading: pick([undefined, 0, 0.7, -2]), flutes: pick([undefined, true, false]), trim: pick([undefined, col()]) }
  const ca = [R(-5, 5), R(-5, 5), R(0, 2), R(0, 2) + pick([1, 3, 5, 8, 11, 14, 20]), R(0.15, 1.2), col(), co]
  prim('classicalColumn', ca)
  prim('column', [...ca.slice(0, 6), pick([undefined, co])])
}
// explicit coverage of every order x tier x height class
for (const order of ORDERS) for (const tier of TIERS) for (const h of [2, 5, 8, 14]) for (const flutes of [false, true])
  prim('classicalColumn', [1, -2, 0.5, 0.5 + h, 0.6, [0.8, 0.78, 0.7], { order, tier, flutes, heading: 0.4, trim: [0.9, 0.88, 0.8] }])
prim('classicalColumn', [0, 0, 0, 0.1, 0.5, [0.8, 0.8, 0.8], {}])
for (const [a, b, rv] of [[[0, 0, 0], [0, 5, 0], undefined], [[0, 0, 0], [0, 0.00001, 0], undefined], [[1, 1, 1], [1, 1, 5], 0.2], [[0, 0, 0], [3, 4, 0], 0.5], [[0, 0, 0], [0.0005, 3, 0], undefined]] as any[])
  prim('beam', [a, b, 0.2, [0.5, 0.5, 0.5], rv ?? null])
for (const k of [0, 1]) { prim('rotated', [k, 0.7]); prim('rotated', [k, -2.5]); prim('fourSides', [k]); prim('placed', [k, 1.1, 5, -3]); prim('placed', [k, 0, 0, 0]) }
for (const o of [{}, { reliefs: true }, { lucarnes: true }, { passage: true }, { reliefs: true, lucarnes: true, passage: true, ground: 1.2 }])
  for (const [len, eaves] of [[12, 14], [30, 18], [4, 10], [22.7, 16]]) prim('courtFacade', [len, eaves, { stone: [0.8, 0.75, 0.65], trim: [0.9, 0.88, 0.8], dark: [0.1, 0.1, 0.12], ...o }])
const ringBox = [{ x: -8, z: -5 }, { x: 8, z: -5 }, { x: 8, z: 5 }, { x: -8, z: 5 }]
const ringBent = [{ x: -9, z: -6 }, { x: 4, z: -7 }, { x: 4.2, z: -6.99 }, { x: 4.9, z: -6.9 }, { x: 9, z: -2 }, { x: 8, z: 7 }, { x: -2, z: 8 }, { x: -9.5, z: 3 }]
prim('courtWalls', [{ hx: 8, hz: 6, height: 20 }])
prim('courtWalls', [{ hx: 8, hz: 6, height: 20, ring: ringBox }])
prim('courtWalls', [{ hx: 9, hz: 8, height: 20, ring: ringBent }])
prim('courtWalls', [{ hx: 9, hz: 8, height: 20, ring: ringBent.slice(0, 2) }])

// ---- data: pure functions of rings and numbers ----
const data = (name: string, args: unknown, result: unknown): void => emit({ k: 'data', name, args, result })
const ring20 = Array.from({ length: 20 }, (_, i) => ({ x: 5 * Math.cos((i / 20) * Math.PI * 2), z: 3 * Math.sin((i / 20) * Math.PI * 2) }))
const rot = (r: { x: number; z: number }[], a: number, cx: number, cz: number) => r.map((p) => ({ x: cx + p.x * Math.cos(a) - p.z * Math.sin(a), z: cz + p.x * Math.sin(a) + p.z * Math.cos(a) }))
const lShape = [{ x: 0, z: 0 }, { x: 20, z: 0 }, { x: 20, z: 8 }, { x: 8, z: 8 }, { x: 8, z: 20 }, { x: 0, z: 20 }]
const RINGS: Record<string, { x: number; z: number }[]> = {
  box: ringBox, bent: ringBent, round: ring20, L: lShape, boxRot: rot(ringBox, 0.6, 300, -120), LRot: rot(lShape, -1.1, -50, 40), cw: [...rot(ringBox, 0.3, 10, 10)].reverse(),
  tri: [{ x: 0, z: 0 }, { x: 14, z: 3 }, { x: 5, z: 11 }], sliver: [{ x: 0, z: 0 }, { x: 30, z: 0 }, { x: 30, z: 0.0001 }, { x: 0, z: 0.5 }],
}
for (const [rn, ring] of Object.entries(RINGS)) {
  for (let i = 0; i < ring.length; i++) data('edgeAt', { ring, i }, (({ a, b, tx, tz, nx, nz, L: l, heading, mid }) => ({ a, b, tx, tz, nx, nz, L: l, heading, mid }))(edgeAt(ring, i)))
  data('edgeAt', { ring, i: ring.length + 1 }, edgeAt(ring, ring.length + 1))
  data('longestEdge', { ring }, longestEdge(ring))
  for (const [r, n] of [[1, 4], [3, 2], [50, 3], [0.5, 1]]) data('roundRing', { ring, r, n }, roundRing(ring, r, n))
  for (const d of [-2, -0.3, 0.7, 5]) data('offsetRing', { ring, d }, offsetRing(ring, d))
  data('setbackTiers', { ring, y0: 3, tiers: [{ height: 10, inset: 0 }, { height: 8, inset: 1.5 }, { height: 4, inset: 2 }, { height: 2 }] }, (() => {
    const calls: unknown[] = []
    const r = setbackTiers(ring, 3, [{ height: 10, inset: 0 }, { height: 8, inset: 1.5 }, { height: 4, inset: 2 }, { height: 2 }], (rg, y0, y1, i) => calls.push({ ring: rg, y0, y1, i }))
    return { ring: r.ring, y: r.y, calls }
  })())
  // landmarks.ts fit math
  for (const h of [12, 40]) {
    for (const f of [L.fitTo(ring, h), L.fitMinArea(ring, h)]) void f
    const ft = L.fitTo(ring, h), fm = L.fitMinArea(ring, h)
    data('fitTo', { ring, height: h }, { hx: ft.fit.hx, hz: ft.fit.hz, height: ft.fit.height, cx: ft.cx, cz: ft.cz, rotation: ft.rotation })
    data('fitMinArea', { ring, height: h }, { hx: fm.fit.hx, hz: fm.fit.hz, height: fm.fit.height, cx: fm.cx, cz: fm.cz, rotation: fm.rotation })
    for (const dir of [0, 0.5, -2.2, 3]) { const fa = L.fitAlong(ring, dir, h); data('fitAlong', { ring, dir, height: h }, { hx: fa.fit.hx, hz: fa.fit.hz, height: fa.fit.height, cx: fa.cx, cz: fa.cz, rotation: fa.rotation }) }
  }
  for (const bearing of [0, 37, 90, 181.5, 270, 359]) {
    data('fitFront', { ring, bearing }, L.fitFront(ring, bearing))
    data('fitSnug', { ring, bearing }, L.fitSnug(ring, bearing))
    data('fitAt', { ring, bearing }, L.fitAt(ring, bearing))
  }
  data('convexHull', { pts: ring }, L.convexHull(ring))
  data('rectRing', { cx: 3, cz: -4, hx: 5, hz: 2, rotation: 0.9 + rn.length }, L.rectRing(3, -4, 5, 2, 0.9 + rn.length))
  data('inFrame', { ring, cx: 3, cz: -4, rotation: 0.7 }, L.inFrame(ring, 3, -4, 0.7))
  for (const [x, z] of [[1, 1], [7, 7], [-20, 0], [10, 2], [4, 4]]) {
    data('pointInRing', { ring, x, z }, L.pointInRing(x, z, ring))
    data('distanceToRing', { ring, x, z }, L.distanceToRing(x, z, ring))
  }
  data('shrink', { ring }, L.shrink(ring))
  for (const d of [0.12, 0.4, 3]) data('inward', { ring, d }, L.inward(ring, d))
}
// parts union
const mkPart = (r: { x: number; z: number }[], height?: number, minHeight?: number) => ({ id: 1, ring: r.flatMap((p) => [p.x, p.z]), height, minHeight })
for (const parts of [[], [mkPart(ringBox, 30, 0)], [mkPart(ringBox, 30, 0), mkPart(rot(ringBox, 0.5, 20, 6), 55, 1), mkPart(lShape, 80, 5)], [mkPart(lShape, 12, 3), mkPart(ringBox, undefined, 4)], [mkPart(tri(), 9)]] as any[]) {
  const u = L.partsUnion(parts)
  data('partsUnion', { parts }, u)
  data('groundedParts', { parts }, L.groundedParts(parts).map((p: any) => p.id + ':' + p.ring.length))
}
function tri() { return [{ x: 0, z: 0 }, { x: 5, z: 0 }, { x: 0, z: 5 }] }
data('hex', ['#aaa18e', '#000000', '#ffffff', 'a3967d'], ['#aaa18e', '#000000', '#ffffff', 'a3967d'].map((h) => kit.hex(h)))
data('shade', [[0.3, 0.5, 0.7], 1.06], kit.shade([0.3, 0.5, 0.7], 1.06))
data('tierFor', [1, 5.99, 6, 11.99, 12, 40], [1, 5.99, 6, 11.99, 12, 40].map(tierFor))
data('surfaceTag', ['ashlar', 'metal', 'hide'], ['ashlar', 'metal', 'hide'].map((s) => surfaceTag(s as any)))

// ---- whole builders ----
const lm = (name: string, fn: (m: MeshBuilder, fit?: any) => void, fit?: any): void => {
  if (ONLY && !ONLY.has(name)) return
  if (typeof fn !== 'function') throw new Error(`golden lm(): no builder function for '${name}' (bad import or key)`)
  const m = new MeshBuilder()
  fn(m, fit)
  emit({ k: 'landmark', name, fit: fit ?? null, mesh: mesh(m) })
}
lm('coitTower', coitTower)
lm('coitTower', coitTower, { hx: 13, hz: 11, height: 64 })
lm('coitTower', coitTower, { hx: 30, hz: 4, height: 64 })
lm('goldenHydrant', goldenHydrant, { hx: 1, hz: 1, height: 1 })
lm('colonneVendome', colonneVendome)
lm('tourSaintJacques', tourSaintJacques)
for (const fit of [{ hx: 7, hz: 5, height: 20 }, { hx: 4.2, hz: 3.1, height: 16 }, { hx: 12, hz: 9, height: 22 }]) lm('flamelHouse', flamelHouse, fit)
lm('brutBand', brutBand, {hx: 14, hz: 10, height: 100})
lm('brutBand', brutBand, {hx: 9, hz: 9, height: 70})
lm('brutGrey', brutGrey, {hx: 14, hz: 10, height: 100})
lm('brutGrey', brutGrey, {hx: 9, hz: 9, height: 70})
lm('brutWarm', brutWarm, {hx: 14, hz: 10, height: 100})
lm('brutWarm', brutWarm, {hx: 9, hz: 9, height: 70})
lm('brutWhite', brutWhite, {hx: 14, hz: 10, height: 100})
lm('brutWhite', brutWhite, {hx: 9, hz: 9, height: 70})
lm('highriseBands', highriseBands, {hx: 14, hz: 10, height: 100})
lm('highriseBands', highriseBands, {hx: 9, hz: 9, height: 70})
lm('highriseCream', highriseCream, {hx: 14, hz: 10, height: 100})
lm('highriseCream', highriseCream, {hx: 9, hz: 9, height: 70})
lm('highriseGrey', highriseGrey, {hx: 14, hz: 10, height: 100})
lm('highriseGrey', highriseGrey, {hx: 9, hz: 9, height: 70})
lm('highriseGrid', highriseGrid, {hx: 14, hz: 10, height: 100})
lm('highriseGrid', highriseGrid, {hx: 9, hz: 9, height: 70})
lm('highriseSand', highriseSand, {hx: 14, hz: 10, height: 100})
lm('highriseSand', highriseSand, {hx: 9, hz: 9, height: 70})
lm('highriseWhite', highriseWhite, {hx: 14, hz: 10, height: 100})
lm('highriseWhite', highriseWhite, {hx: 9, hz: 9, height: 70})
lm('massenaBeige', massenaBeige, {hx: 14, hz: 10, height: 100})
lm('massenaBeige', massenaBeige, {hx: 9, hz: 9, height: 70})
lm('massenaWhite', massenaWhite, {hx: 14, hz: 10, height: 100})
lm('massenaWhite', massenaWhite, {hx: 9, hz: 9, height: 70})
lm('orguesBloc', orguesBloc, {hx: 14, hz: 11, height: 70})
lm('orguesBloc', orguesBloc, {hx: 22, hz: 9, height: 100})
lm('tourTotem', tourTotem, {hx: 14, hz: 14, height: 90})
lm('superItalie', superItalie, {hx: 12, hz: 12, height: 112})
lm('fdsRibbed', fdsRibbed, {hx: 20, hz: 14, height: 98})
lm('fdsBanded', fdsBanded, {hx: 20, hz: 14, height: 98})
lm('fdsBanded', fdsBanded, {hx: 10, hz: 8, height: 60})
lm('fdsBalcon', fdsBalcon, {hx: 20, hz: 14, height: 98})
lm('fdsBronze', fdsBronze, {hx: 20, hz: 14, height: 98})
lm('fdsCristal', fdsCristal, {hx: 20, hz: 14, height: 98})
lm('olympiadesBar', olympiadesBar, {hx: 30, hz: 8, height: 52})
lm('tripode', tripode, {hx: 18, hz: 18, height: 60})
lm('maineMontparnasse', maineMontparnasse, {hx: 30, hz: 14, height: 24})
lm('fdsChimney', fdsChimney, {hx: 4, hz: 4, height: 130})
lm('fdsHachette', fdsHachette, {hx: 25, hz: 10, height: 44})
lm('fdsParisien', fdsParisien, {hx: 16, hz: 12, height: 56})
lm('louvrePyramid', louvrePyramid)
lm('louvrePalace', louvrePalace)
lm('palaisChaillot', palaisChaillot)
lm('colonneDeJuillet', colonneDeJuillet)
lm('institutDome', institutDome)
for (const fit of [{ hx: 25, hz: 22, height: 326 }, { hx: 12, hz: 40, height: 300 }, { hx: 40, hz: 40, height: 326 }]) lm('salesforceTower', salesforceTower, fit)
for (const fit of [{ hx: 27, hz: 26, height: 260 }, { hx: 15, hz: 40, height: 260 }]) lm('transamericaPyramid', transamericaPyramid, fit)
for (const fit of [{ hx: 83, hz: 30, height: 60 }, { hx: 50, hz: 22, height: 30 }]) lm('pompidou', pompidou, fit)
for (const fit of [{ hx: 60, hz: 40, height: 40 }, { hx: 75, hz: 50, height: 40 }]) lm('hotelDeVille', hotelDeVille, fit)
for (const fit of [{ hx: 21, hz: 50, height: 30 }, { hx: 10, hz: 30, height: 30 }, { hx: 30, hz: 70, height: 30 }]) lm('madeleine', madeleine, fit)
for (const fit of [{ hx: 100, hz: 24, height: 30 }, { hx: 60, hz: 10, height: 30 }, { hx: 130, hz: 40, height: 30 }]) lm('ferryBuilding', ferryBuilding, fit)
lm('eiffelTowerFull', eiffelTowerFull)
// the far stand-ins of the skyline
lm('montparnasse', montparnasse)
lm('notreDame', notreDame)
lm('pantheon', pantheon)
lm('sacreCoeur', sacreCoeur)
lm('sutroTowerNear', sutroTowerNear)
lm('sutroTowerNear', sutroTowerNear, { hx: 20, hz: 20, height: 298 })
lm('sutroTower', sutroTower, { hx: 20, hz: 20, height: 298 })  // the skyline FAR level (skyline_port.cpp), its landmarks.ts:1272 bare fit
for (const fit of [{ hx: 8, hz: 18, height: 30 }, { hx: 6, hz: 12, height: 30 }, { hx: 12, hz: 25, height: 30 }]) lm('sainteChapelle', sainteChapelle, fit)

// ---- rows 18-30 (agent-lm18): palaces, monuments, museums, gates
const rr = (hx: number, hz: number) => [{ x: -hx, z: -hz }, { x: hx, z: -hz }, { x: hx, z: hz }, { x: -hx, z: hz }]
const F3 = (hx: number, hz: number, height = 30) => [{ hx, hz, height }, { hx: hx * 0.6, hz: hz * 1.3, height }, { hx: hx * 1.2, hz: hz * 0.8, height, ring: rr(hx * 1.2, hz * 0.8) }]
for (const fit of F3(87.2, 85.6)) lm('institutWings', institutWings, fit)
for (const fit of F3(53.4, 56.1)) lm('grandeArche', grandeArche, fit)
for (const fit of F3(20, 20, 178)) lm('areva', areva, fit)
for (const fit of F3(28.9, 61.2)) lm('saintSulpice', saintSulpice, fit)
for (const fit of F3(15.6, 22.4)) lm('oratoireDuLouvre', oratoireDuLouvre, fit)
for (const fit of F3(13.2, 19.5)) lm('egliseAmericaine', egliseAmericaine, fit)
for (const fit of F3(14.1, 19.1)) lm('baptisteLille', baptisteLille, fit)
for (const fit of F3(19.4, 9.5)) lm('christuskirche', christuskirche, fit)
for (const fit of F3(12.1, 12.6)) lm('egliseBethanie', egliseBethanie, fit)
for (const fit of F3(11.1, 14.5)) lm('egliseAscension', egliseAscension, fit)
for (const fit of F3(16.3, 14.0)) lm('egliseAdventisteBineau', egliseAdventisteBineau, fit)
for (const fit of F3(64.9, 59.8)) lm('galeriesLafayette', galeriesLafayette, fit)
lm('conciergerie', conciergerie)
for (const fit of F3(35, 35)) lm('bourseCommerce', bourseCommerce, fit)
for (const fit of F3(59.3, 74.9)) lm('luxembourgPalace', luxembourgPalace, fit)
for (const fit of F3(42.5, 56.1)) lm('pantheonFull', pantheonFull, fit)
lm('petitPalais', petitPalais, { hx: 65, hz: 45, height: 20 })
for (const fit of F3(9.2, 5.15, 18)) lm('carrouselArch', carrouselArch, fit)
for (const fit of F3(11.9, 3.6, 24)) lm('porteSaintDenis', porteSaintDenis, fit)
for (const fit of F3(9, 2.4, 18)) lm('porteSaintMartin', porteSaintMartin, fit)
for (const fit of [{ hx: 60, hz: 40, height: 30 }, { hx: 95, hz: 60, height: 30 }, { hx: 110, hz: 90, height: 30 }]) lm('grandPalais', grandPalais, fit)
lm('invalidesDome', invalidesDome)
for (const fit of F3(94.15, 38.85)) lm('museeOrsay', museeOrsay, fit)
for (const fit of F3(136.8, 128.2)) lm('invalides', invalides, fit)

// ---- rows 31-40 (agent-haiku31): sf palace of fine arts, and the rest as they land
for (const fit of [{ hx: 12, hz: 8, height: 18, ring: rr(12, 8) }, { hx: 30, hz: 14, height: 32, ring: rr(30, 14) }, { hx: 7, hz: 9, height: 11, ring: [{ x: -7, z: -9 }, { x: 7, z: -7 }, { x: 6, z: 9 }, { x: -6.5, z: 8 }] }]) lm('palaceOfFineArts_3301_lyon', palaceOfFineArts_3301_lyon, fit)
for (const fit of [{ hx: 58, hz: 40, height: 100 }, { hx: 50, hz: 36, height: 90 }, { hx: 66, hz: 48, height: 110 }]) lm('cityHall', cityHall, fit)
for (const fit of [{ hx: 60, hz: 40, height: 13 }, { hx: 40, hz: 30, height: 13 }, { hx: 80, hz: 50, height: 13 }]) lm('deYoungMuseum', deYoungMuseum, fit)
for (const fit of (() => { const c = (hx: number, hz: number, rr: number, steps: number) => { const r: any[] = [{ x: -hx, z: -hz }, { x: hx, z: -hz }]; for (let k = 0; k <= steps; k++) { const a = (k / steps) * Math.PI / 2; r.push({ x: hx - rr + Math.cos(a) * rr, z: hz - rr + Math.sin(a) * rr }) } r.push({ x: -hx, z: hz }); return r }; return [{ hx: 12, hz: 9, height: 40 }, { hx: 12, hz: 9, height: 40, ring: c(12, 9, 6, 10) }, { hx: 14, hz: 10, height: 50, ring: c(14, 10, 8, 12) }] })()) lm('columbusTower_916_kearny', columbusTower_916_kearny, fit)
for (const fit of F3(25.2, 48.1)) lm('sacreCoeurFull', sacreCoeurFull, fit)
for (const fit of [{ hx: 40, hz: 22, height: 20 }, { hx: 20, hz: 14, height: 12 }, { hx: 30, hz: 18, height: 16 }]) lm('conservatoryGlasshouse', conservatoryGlasshouse, fit)
for (const fit of [{ hx: 30, hz: 47, height: 14 }, { hx: 20, hz: 30, height: 10 }, { hx: 40, hz: 60, height: 20 }]) lm('legionOfHonor', legionOfHonor, fit)
for (const fit of [{ hx: 30, hz: 20, height: 14 }, { hx: 6, hz: 4, height: 14 }, { hx: 50, hz: 12, height: 14 }]) lm('alcatrazCellhouse', alcatrazCellhouse, fit)
for (const fit of [{ hx: 14, hz: 10, height: 14 }, { hx: 6, hz: 5, height: 14 }, { hx: 25, hz: 18, height: 14 }]) lm('missionDoloresBasilica', missionDoloresBasilica, fit)
for (const fit of [{ hx: 64, hz: 24, height: 70 }, { hx: 30, hz: 60, height: 70 }, { hx: 15, hz: 40, height: 60 }]) lm('notreDameFull', notreDameFull, fit)
for (const fit of [{ hx: 30, hz: 66.5, height: 50 }, { hx: 20, hz: 40, height: 40 }, { hx: 35, hz: 70, height: 50 }]) lm('palaisGarnier', palaisGarnier, fit)
// arc-de-triomphe (agent-haiku-b4)
for (const fit of [{ hx: 22.41, hz: 11.1, height: 49.54 }, { hx: 30, hz: 20, height: 50 }]) lm('arcDeTriomphe', arcDeTriomphe, fit)

// ---- escalations: showfront / enframe / models helpers, then moulinRouge, operaBastille, goldenGateBridgeNear (agent-sonnet-esc) ----
for (let i = 0; i < 12; i++) {
  prim('boxSubdivided', [R(-5, 5), R(0, 9), R(-5, 5), R(0.1, 40), R(0.1, 2), R(0.1, 60), col(), pick([null, 0, 1]), pick([null, 4, 16, 50])])
  prim('slopedSlab', [pick([0, 2.5]), R(2, 14), R(-80, 0), R(1, 120), R(40, 70), R(-0.03, 0.03), R(-1e-5, 1e-5), R(0.3, 1), col(), pick([null, 0]), pick([null, 4, 16]), pick([null, 8, 20, 61])])
}
const LO = { h: 1.2, c: [0.9, 0.2, 0.2] }
for (const f of FACES) {
  prim('lettersOn', [f, 3, 1.5, 0.5, 'MOULIN ROUGE', { ...LO, both: f === '+x' }])
  prim('lettersOn', [f, -2, -4, 2, "BAL-8 '7.", { h: 0.8, c: [1, 1, 1], wide: 0.4, th: 0.1, gap: 0.2, tag: 0.5, d: 0.02, both: true }])
  prim('litOn', [f, 3, -2, 5, 1, 1.4, [1, 0.9, 0.5], pick([null, 0.03])])
}
for (const text of ['ABCDEFGHIJKLM', 'NOPQRSTUVWXYZ', '0123456789', 'Q W-X', 'LA FEERIE', 'e!'])
  prim('lettersOn', ['-z', 0, 0, 0, text, { h: 1.5, c: [0.5, 0.4, 0.3], wide: pick([0.35, 0.62, 1]), th: pick([0.1, 0.2]) }])
for (const [rx, rz, at] of [[4.45, 2.6, 0], [4.45, 2.6, 1.2], [1.28, 1.28, -1.2], [10, 3, 3.1], [6, 6, -3.14]])
  prim('lettersRound', [1.5, -2, rx, rz, at, 3, 'MOULIN ROUGE', { h: 1.55, c: [0.6, 0.1, 0.1], wide: 0.27, th: 0.12, gap: 0.14, tag: 0.5, d: 0.1, both: at === 0 }])
prim('lettersAlong', [{ x: 0, z: 0 }, { x: 10, z: 4 }, 3, 2, 'BILLETTERIE', { h: 0.36, c: [1, 1, 1] }])
prim('lettersAlong', [{ x: 5, z: -3 }, { x: -9, z: 2 }, 1, 0.5, 'RUE DE LYON', { h: 1, c: [0.2, 0.2, 0.2], wide: 0.5, both: true }])
for (const o of [undefined, { segs: 14 }, { segs: 1, tag: 0.5 }, { segs: 5, flare: 0.4 }])
  prim('bandRound', [12.5, -41, 4.45, 2.6, -Math.PI / 2, Math.PI / 2, 4.85, 7.2, [0.8, 0.78, 0.7], o ?? null])
prim('capRound', [12.5, -41, 4.52, 2.67, -Math.PI / 2, Math.PI / 2, 4.75, [0.3, 0.3, 0.3], false, 14])
prim('capRound', [12.5, -41, 4.52, 2.67, -1, 2, 7.2, [0.6, 0.1, 0.1]])
prim('discFront', [0.6, 15.1, -38.4, 0.85, [0.5, 0.1, 0.1]])
prim('discFront', [0.6, 15.1, -38.5, 0.46, [0.5, 0.1, 0.1], 0.5, 9])
// the frame cases: registered onto no ring, a turned rectangle, and a mirrored+turned copy of an L
const ENL: en.P2[] = [[0, 0], [30, 0], [30, 12], [12, 12], [12, 40], [0, 40]]
const turn = (r: en.P2[], k: number, mirror: number, dx: number, dz: number) => r.map(([e, n]) => ({ x: Math.cos(k) * e - Math.sin(k) * mirror * n + dx, z: Math.sin(k) * e + Math.cos(k) * mirror * n + dz }))
const FRAME_FITS: any[] = [{ hx: 20, hz: 10, height: 30 }, { hx: 20, hz: 10, height: 30, grade: 2.5, ring: turn(ENL, 0.9, 1, 300, -120) }, { hx: 20, hz: 10, height: 30, grade: -1, ring: turn(ENL, -2.4, -1, -40, 77) },
  { hx: 20, hz: 10, height: 30, ring: turn(ENL, 3.0, 1, 5, 5), rot: 0.4, cx: 8, cz: -3 }, { hx: 20, hz: 10, height: 30, grade: 1.5, rot: -1.1, cx: 2, cz: 9 }]
for (const f of FRAME_FITS) {
  prim('enframeTools', [ENL, f])
  prim('enframeTools', [ENL, f, 1])
  const fr = en.registerRing(ENL, frameFit(f)), frEN = en.registerRingEN(ENL, frameFit(f))
  const probe = (F: en.Frame) => ({ y0: F.y0, p: [[0, 0, 0], [3, -2, 5], [-6, 4, 1.5]].map((q) => F.p(q[0], q[1], q[2])), n: [[1, 0, 0], [0, 1, 0], [0.3, -0.4, 0.5]].map((v) => F.n(v as any)), xz: [[0, 0], [7, -3]].map((q) => F.xz(q[0], q[1])) })
  data('frame', { ring: ENL, fit: f, en: 0 }, probe(fr))
  data('frame', { ring: ENL, fit: f, en: 1 }, probe(frEN))
}
const HP: en.P2[][] = [[[0, 0], [4, 0], [4, 4], [0, 4], [2, 2], [4, 0]], [[3, 1], [1, 5], [-2, 2], [0, 0], [2, 2], [5, 5], [1, 1]], [[0, 0], [1, 1]], [[0, 0], [2, 0], [4, 0], [6, 0], [3, 3]]]
for (const pts of HP) data('hull', { pts }, en.hull(pts))
for (const r of [ENL, [...ENL].reverse(), [[0, 0], [1, 0], [1, 1]]] as en.P2[][]) data('ccwEN', { r }, en.ccwEN(r))
for (const [c, r, b0, b1, n] of [[[3, 4], 10, 0, 90, 4], [[-16.2, 62.1], 41.1, 269, 356, 29], [[0, 0], 5, 356, 397, 8]] as any[]) data('arc', { c, r, b0, b1, n }, en.arc(c, r, b0, b1, n))
for (const d of [-3, 0.5, 2]) for (const path of [[[0, 0], [10, 0]], [[0, 0], [5, 5], [10, 0], [14, 6]], [[3, 3], [3, 3], [8, 1]]] as en.P2[][]) data('offsetPath', { path, d }, en.offsetPath(path, d))
data('hash', { xs: [[0, 0], [1, 2], [3.1, 7.7], [-4, 0.5], [100.25, -33]] }, [[0, 0], [1, 2], [3.1, 7.7], [-4, 0.5], [100.25, -33]].map(([a, b]) => en.hash(a, b)))
data('mixTone', { a: [0.1, 0.5, 0.9], b: [0.9, 0.5, 0.1], t: 0.3 }, { mix: en.mix([0.1, 0.5, 0.9], [0.9, 0.5, 0.1], 0.3), tone: en.tone([0.1, 0.5, 0.9], 1.7) })
data('lettersWidth', { texts: ['MOULIN ROUGE', 'I.I', "BAL-'", ''] }, ['MOULIN ROUGE', 'I.I', "BAL-'", ''].map((t) => [sf.lettersWidth(t, { h: 1.55, c: [0, 0, 0], wide: 0.27, gap: 0.14 }), sf.lettersWidth(t, { h: 1, c: [0, 0, 0] })]))
data('onRound', { a: [0, 0.7, -2.5] }, [0, 0.7, -2.5].map((a) => sf.onRound(1, 2, 4.45, 2.6, a)))
data('jsTan', { xs: [-3, -1.5, -0.7, -0.2, 0, 1e-9, 0.1, 0.6, 0.68, 0.7853981633974483, 1, 1.5, 2.5, 3.14, 10, 100.5] }, [-3, -1.5, -0.7, -0.2, 0, 1e-9, 0.1, 0.6, 0.68, 0.7853981633974483, 1, 1.5, 2.5, 3.14, 10, 100.5].map(Math.tan))
// builders
for (const fit of F3(39.25, 42.3, 25)) lm('moulinRouge', moulinRouge, fit)
const rrAt = (hx: number, hz: number, k: number, dx: number, dz: number) => rr(hx, hz).map((p) => ({ x: Math.cos(k) * p.x - Math.sin(k) * p.z + dx, z: Math.sin(k) * p.x + Math.cos(k) * p.z + dz }))
for (const fit of [{ hx: 60, hz: 120, height: 40 }, { hx: 70, hz: 110, height: 40, grade: 2, ring: rrAt(70, 110, 0.7, 300, -90) }, { hx: 90, hz: 70, height: 45, grade: 0.5, ring: turn(ENL.map(([e, n]) => [e * 3, n * 3] as en.P2), 2.2, -1, 50, 20) }]) lm('operaBastille', operaBastille, fit)
lm('goldenGateBridgeNear', goldenGateBridgeNear, { hx: 20, hz: 20, height: 100 })
lm('goldenGateBridge', goldenGateBridge, { hx: 20, hz: 20, height: 227 })  // the skyline FAR level (skyline_port.cpp)
// ---- saintEustache and the gothic.ts / churches.ts helpers it stands on (agent-sonnet-esc2) ----
const OP = <T,>(v: T, p = 0.5): T | undefined => (rnd() < p ? v : undefined)
for (let i = 0; i < 6; i++) {
  prim('roseWindow', [pick(FACES), R(-3, 3), R(-4, 4), R(5, 15), R(0.8, 5), { stone: col(), glass: col(), spokes: OP(pick([6, 8, 12, 14])), d: OP(R(0.1, 0.5)), panel: OP(R(1, 6)), far: OP(pick([true, false])) }])
  prim('gothicBalustrade', [pick(FACES), R(-3, 3), R(-8, 0), R(1, 12), R(0, 20), R(0.6, 1.5), { stone: col(), d: OP(R(0.2, 0.6)), pitch: OP(pick([0.62, 0.8, 1.3])), every: OP(pick([3, 5, 6])) }])
  prim('gothicPinnacle', [R(-5, 5), R(-5, 5), R(0, 30), R(2, 9), R(0.3, 1.2), col(), pick([1, 2, 3])])
  prim('flyingButtress', [[R(-5, 5), R(20, 30), R(-20, 20)], [R(-5, 5), R(24, 34), R(-20, 20)], R(0.3, 0.8), col(), { k: OP(pick([2, 4, 6])), drop: OP(R(1, 4)), thin: OP(R(0.2, 0.9)) }])
  prim('gothicPortal', [pick(FACES), R(-3, 3), R(-4, 4), R(0, 1), R(3, 9), R(7, 12), { stone: col(), dark: col(), door: col(), depth: OP(R(0.3, 1.5)), orders: OP(pick([1, 2, 3, 4])), head: OP(pick(['round', 'pointed'])) }])
  prim('cappedTurret', [R(-5, 5), R(-5, 5), R(20, 30), R(32, 40), R(0.8, 1.6), col(), col(), pick([6, 8, 12])])
}
prim('flyingButtress', [[0, 10, 0], [0, 12, 0], 0.5, [0.5, 0.5, 0.5], {}])
prim('cappedTurret', [1, 2, 28.4, 36.4, 1.28, [0.8, 0.75, 0.7], [0.3, 0.3, 0.3]])
data('pal', { stone: '#d3c9b4' }, ((P) => [P.stone, P.trim, P.deep, P.glass, P.slate, P.lead, P.gold, P.dark, P.bronze])(churchPal('#d3c9b4')))
data('pal', { stone: '#a39a88', slate: '#3d4549' }, ((P) => [P.stone, P.trim, P.deep, P.glass, P.slate, P.lead, P.gold, P.dark, P.bronze])(churchPal('#a39a88', '#3d4549')))
for (const fit of [{ hx: 24.7, hz: 54.3, height: 45 }, { hx: 20, hz: 60, height: 45 }]) lm('saintEustache', saintEustache, fit)
lm('bayBridge', bayBridge, { hx: 20, hz: 20, height: 100 })
lm('bayBridgeNear', bayBridgeNear, { hx: 20, hz: 20, height: 100 })
data('goldenGateDeckY', { zs: [-1700, -900, -640, -300, 0, 400, 640, 700, 1100, 1300] }, [-1700, -900, -640, -300, 0, 400, 640, 700, 1100, 1300].map(goldenGateDeckY))

lm('terrePlein', terrePlein, { hx: 12, hz: 9, height: 30 })
lm('austerlitzCap', austerlitzCap, { hx: 20, hz: 20, height: 30 })
lm('tourD2', tourD2, { hx: 20, hz: 20, height: 171, ring: rr(20, 20) })
lm('avrayEglise', avrayEglise, { hx: 14, hz: 8, height: 12 })
lm('cb21', cb21, { hx: 20, hz: 20, height: 179, ring: rr(20, 20) })
lm('engieT1', engieT1, { hx: 30, hz: 30, height: 167 })
lm('coeurDefense', coeurDefense, { hx: 60, hz: 40, height: 149 })
lm('versaillesGrandTrianon', versaillesGrandTrianon, { hx: 40, hz: 25, height: 12, ring: rr(40, 25) })
lm('marriottRiveGauche', marriottRiveGauche, {hx: 12, hz: 12, height: 54})
lm('tourBlanqui', tourBlanqui, {hx: 12, hz: 12, height: 66})
lm('tourBred', tourBred, {hx: 12, hz: 12, height: 63})
lm('tourQuaiSeine', tourQuaiSeine, {hx: 12, hz: 12, height: 93})
lm('tourVandrezanne2', tourVandrezanne2, {hx: 12, hz: 12, height: 91})
lm('tourVandrezanne2', tourVandrezanne2, {hx: 9, hz: 9, height: 70})
lm('tourFetes', tourFetes, {hx: 14, hz: 14, height: 80})
lm('fetesNord', fetesNord, {hx: 14, hz: 14, height: 58})
lm('fetesOuest', fetesOuest, {hx: 14, hz: 14, height: 47})
lm('fetesCream15', fetesCream15, {hx: 14, hz: 14, height: 46})
lm('fetesCream16', fetesCream16, {hx: 14, hz: 14, height: 49})
lm('fetesCream17', fetesCream17, {hx: 14, hz: 14, height: 52})
lm('fetesCream17', fetesCream17, {hx: 9, hz: 9, height: 52})
lm('fetesCream18', fetesCream18, {hx: 14, hz: 14, height: 55})
lm('fetesCream19', fetesCream19, {hx: 14, hz: 14, height: 58})
lm('fetesCream19', fetesCream19, {hx: 9, hz: 9, height: 58})
lm('fetesGrey', fetesGrey, {hx: 14, hz: 14, height: 55})
lm('templeEtoile', templeEtoile, F3(21.4, 23.3))
lm('templeSaintEsprit', templeSaintEsprit, F3(17.4, 17.8))
lm('templeRedemption', templeRedemption, F3(18.9, 14.1))
lm('templePentemont', templePentemont, F3(17.2, 19.5))
lm('templeAnnonciation', templeAnnonciation, F3(19.5, 16.9))
lm('pullmanMontparnasse', pullmanMontparnasse, {hx: 14, hz: 14, height: 116})
lm('superChapelle', superChapelle, {hx: 12, hz: 12, height: 78})
lm('tourAlbert', tourAlbert, {hx: 12, hz: 12, height: 66})
lm('tourMercuriales', tourMercuriales, {hx: 12, hz: 12, height: 122})
lm('tourMercuriales', tourMercuriales, {hx: 9, hz: 9, height: 100})
lm('tourItalie37', tourItalie37, {hx: 14, hz: 14, height: 104})
lm('tourVandrezanne', tourVandrezanne, {hx: 12, hz: 12, height: 92})
lm('tourVandrezanne', tourVandrezanne, {hx: 9, hz: 9, height: 70})
lm('tourSequana', tourSequana, {hx: 14, hz: 14, height: 100})
lm('superMontparnasse', superMontparnasse, {hx: 16, hz: 12, height: 88})
lm('hautMesnil', hautMesnil, {hx: 14, hz: 10, height: 58})
lm('hautMesnil', hautMesnil, {hx: 12, hz: 12, height: 58})
lm('hautMesnil', hautMesnil, {hx: 10, hz: 10, height: 50})
lm('tourMirabeau', tourMirabeau, {hx: 12, hz: 12, height: 74})
lm('tourMattei', tourMattei, {hx: 12, hz: 12, height: 59})
lm('mouchotte', mouchotte, {hx: 14, hz: 10, height: 49})
lm('gareMontparnasseSlab', gareMontparnasseSlab, {hx: 14, hz: 10, height: 78})
lm('montsudVaugirardSlab', vaugirardSlab, {hx: 14, hz: 10, height: 56})
lm('chateauEauMontmartre', chateauEauMontmartre, {hx: 6.5, hz: 6.5, height: 52})
lm('usineElevatrice', usineElevatrice, {hx: 12, hz: 8, height: 13})
lm('archivesParis', archivesParis, {hx: 12, hz: 12, height: 29})
lm('fondationEtatsUnis', fondationEtatsUnis, {hx: 14, hz: 10, height: 19})
lm('heronBuilding', heronBuilding, {hx: 12, hz: 12, height: 68})
lm('woodUp', woodUp, {hx: 12, hz: 12, height: 50})
lm('boisLePretre', boisLePretre, {hx: 12, hz: 12, height: 51})
lm('perretFranklin', perretFranklin, {hx: 12, hz: 14, height: 30})
lm('palatino', palatino, {hx: 14, hz: 12, height: 60})
lm('malakoffSlab', malakoffSlab, {hx: 16, hz: 6, height: 75})
lm('tourFirst', tourFirst, { hx: 40, hz: 42, height: 259, ring: rr(40, 42) })
lm('monceauPyramid', monceauPyramid, {hx: 4, hz: 4, height: 8})
lm('monceauArcade', monceauArcade, {hx: 5, hz: 1.5, height: 9})
lm('monceauBridge', monceauBridge, {hx: 8, hz: 2, height: 3})
lm('monceauGateVelasquez', PARK_GATES.monceauGateVelasquez, {hx: 16, hz: 5, height: 7})
lm('monceauGateRuysdael', PARK_GATES.monceauGateRuysdael, {hx: 16, hz: 5, height: 7})
lm('monceauGateVanDyck', PARK_GATES.monceauGateVanDyck, {hx: 16, hz: 5, height: 7})
lm('monceauGateCourcelles', PARK_GATES.monceauGateCourcelles, {hx: 16, hz: 5, height: 7})
lm('templeBelleville', templeBelleville, F3(18.5, 16.7))
lm('templeBatignolles', templeBatignolles, F3(19.3, 19.7))
lm('tourAlto', tourAlto, { hx: 25, hz: 25, height: 154, ring: rr(25, 25) })
lm('tourCoupole', tourCoupole, { hx: 30, hz: 50, height: 179 })
lm('acclimKiosk', ranelaghKiosk, {hx: 5, hz: 5, height: 7})
lm('bercyRails', bercyRails, {hx: 60, hz: 60, height: 1})
lm('brassensBelfry', brassensBelfry, {hx: 10, hz: 7, height: 24})
lm('brassensBullEast', BRASSENS_BULLS.brassensBullEast, {hx: 2, hz: 1.5, height: 3})
lm('brassensBullWest', BRASSENS_BULLS.brassensBullWest, {hx: 2, hz: 1.5, height: 3})
lm('buttesGrotto', buttesGrotto, {hx: 13, hz: 7, height: 15})
lm('citroenBallon', citroenBallon, {hx: 11, hz: 11, height: 1})
lm('citroenJets', citroenJets, {hx: 24, hz: 15, height: 3})
lm('gloriette', gloriette, {hx: 3, hz: 3, height: 8})
lm('mireDuSud', mireDuSud, {hx: 1, hz: 1, height: 5})
lm('montsourisCascade', montsourisCascade, {hx: 7, hz: 4, height: 5})
lm('ranelaghKiosk', ranelaghKiosk, {hx: 5, hz: 5, height: 7})
lm('ranelaghManege', ranelaghManege, {hx: 4, hz: 4, height: 5})
lm('villetteDragon', villetteDragon, {hx: 33, hz: 6, height: 18})
lm('carpeDiem', carpeDiem, { hx: 30, hz: 35, height: 166, ring: rr(30, 35) })
lm('granite', granite, { hx: 20, hz: 20, height: 184, ring: rr(20, 20) })
lm('hekla', hekla, { hx: 25, hz: 25, height: 220, ring: rr(25, 25) })
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('chapeauEve', chapeauEve, fit)
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('eoleCourts', eoleCourts, fit)
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('lambertJet', lambertJet, fit)
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('legallObelisk', legallObelisk, fit)
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('rochersDansLeCiel', rochersDansLeCiel, fit)
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('templeKiosk', templeKiosk, fit)
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('templeRocher', templeRocher, fit)
lm('majunga', majunga, { hx: 20, hz: 20, height: 194, ring: rr(20, 20) })
lm('saintGobain', saintGobain, { hx: 20, hz: 20, height: 178, ring: rr(20, 20) })
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('lariboisiereGallery', lariboisiereGallery, fit)
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('hegpGlass', hegpGlass, fit)
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('ensErnests', ensErnests, fit)
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('fondationCartier', fondationCartier, fit)
lm('templeLuxembourg', templeLuxembourg, F3(13.0, 11.3))
lm('templeFoyerAme', templeFoyerAme, F3(24, 22.5))
lm('templeNeuilly', templeNeuilly, F3(18, 16.5))
lm('trinity', trinity, { hx: 22, hz: 42, height: 151, ring: rr(22, 42) })
lm('theLink', theLink, { hx: 57, hz: 40, height: 242, ring: rr(57, 40) })
lm('versaillesColonnade', versaillesColonnade, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('templePetiteEtoile', templePetiteEtoile, F3(14.7, 14.8))
lm('templePlaisance', templePlaisance, F3(20.1, 23.1))
lm('totemCastelbajac', totemCastelbajac, { hx: 2, hz: 2, height: 5, ring: rr(2, 2) })
lm('chaiseRouge', chaiseRouge, { hx: 2, hz: 2, height: 4, ring: rr(2, 2) })
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('institutArt', institutArt, fit)
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('institutOceano', institutOceano, fit)
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('ircamTower', ircamTower, fit)
lm('templeSaintPaulMontmartre', templeSaintPaulMontmartre, F3(12.6, 11.7))
lm('gaullePuteaux', gaullePuteaux, { hx: 4, hz: 3, height: 9, ring: rr(4, 3) })
lm('martyrsResistance', martyrsResistance, { hx: 2, hz: 2, height: 3, ring: rr(2, 2) })
lm('gaulleCourbevoie', gaulleCourbevoie, { hx: 2, hz: 2, height: 3, ring: rr(2, 2) })
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('grandEcran', grandEcran, fit)
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('beaugrenelleLinois', beaugrenelleLinois, fit)
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('beaugrenelleMagnetic', beaugrenelleMagnetic, fit)
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('beaugrenellePont', beaugrenellePont, fit)
lm('jauresPuteaux', jauresPuteaux, { hx: 2, hz: 2, height: 4, ring: rr(2, 2) })
lm('lechevallierBust', lechevallierBust, { hx: 1, hz: 1, height: 2, ring: rr(1, 1) })
lm('versaillesNeptune', versaillesNeptune, { hx: 40, hz: 20, height: 4, ring: rr(40, 20) })
lm('versaillesFontaineSaintLouis', versaillesFontaineSaintLouis, { hx: 4.3, hz: 4.25, height: 6.1, ring: rr(4.3, 4.25) })
for (const fit of F3(45, 28, 2)) for (const [n, fn] of [['versaillesParterreMidi', versaillesParterreMidi], ['versaillesParterreNord', versaillesParterreNord], ['versaillesPointDuJour', versaillesPointDuJour], ['versaillesFontaineDuSoir', versaillesFontaineDuSoir], ['versaillesCouronnes', versaillesCouronnes], ['versaillesCouronnesOuest', versaillesCouronnesOuest]] as const) lm(n, fn, fit)
for (const fit of F3(25, 25, 10)) for (const [n, fn] of [['signauxLumineux', signauxLumineux], ['slatSerra', slatSerra], ['burenCarrefour', burenCarrefour], ['burenRonde', burenRonde], ['utsurohiMiyawaki', utsurohiMiyawaki], ['cheminees', cheminees], ['voitureLampadaireBufalino', voitureLampadaireBufalino], ['pointCroissance', pointCroissance], ['defonce', defonce], ['venetLignes', venetLignes], ['sculpteurDeNuages', sculpteurDeNuages], ['tracesDeNosPeres', tracesDeNosPeres], ['afterOlympia', afterOlympia], ['cubeSphereGold', cubeSphereGold], ['bc1Jakober', bc1Jakober], ['bancPublic', bancPublic], ['nympheasPhilolaos', nympheasPhilolaos], ['oiseauMecanique', oiseauMecanique]] as const) lm(n, fn, fit)
for (const fit of F3(25, 25, 10)) for (const [n, fn] of [['defenseToscano', defenseToscano], ['defenseMiro', defenseMiro], ['defensePouvreau', defensePouvreau], ['defenseLieuxDuCorps', defenseLieuxDuCorps], ['defenseHercules', defenseHercules], ['defenseDameLune', defenseDameLune], ['defenseTerreDerbre', defenseTerreDerbre], ['defenseGrenouille', defenseGrenouille], ['defenseOphelie', defenseOphelie], ['defenseDanse', defenseDanse], ['defenseSomnambule', defenseSomnambule], ['defenseHommesCite', defenseHommesCite], ['defenseCorolles', defenseCorolles], ['defenseDialogue', defenseDialogue]] as const) lm(n, fn, fit)
lm('versaillesFontaineQuatrePaves', versaillesFontaineQuatrePaves, { hx: 4.3, hz: 4.25, height: 6.1, ring: rr(4.3, 4.25) })
lm('oiseauJaz', oiseauJaz, { hx: 2, hz: 2, height: 4, ring: rr(2, 2) })
for (const fit of [{ hx: 12, hz: 8, height: 6 }, { hx: 9, hz: 9, height: 6, grade: 1.4 }]) for (const [n, fn] of [['versaillesTheatreEau', versaillesTheatreEau], ['versaillesEnfantsDores', versaillesEnfantsDores], ['versaillesTroisFontaines', versaillesTroisFontaines], ['versaillesBassinDomes', versaillesBassinDomes], ['versaillesObeliscBasin', versaillesObeliscBasin], ['versaillesBassinDauphin', versaillesBassinDauphin], ['versaillesBassinFranceTriomphante', versaillesBassinFranceTriomphante], ['versaillesRimPlatFond', versaillesRimPlatFond], ['versaillesRimFerACheval', versaillesRimFerACheval], ['versaillesRimTrefle', versaillesRimTrefle], ['versaillesRimPetiteGerbe', versaillesRimPetiteGerbe], ['versaillesRimLaocoon', versaillesRimLaocoon], ['versaillesFontaineEnfantsOiseaux', versaillesFontaineEnfantsOiseaux], ['versaillesFontaineEnfantsPoissons', versaillesFontaineEnfantsPoissons], ['versaillesFontaineAmour', versaillesFontaineAmour], ['versaillesPavillonFrancais', versaillesPavillonFrancais], ['versaillesPavillonFrais', versaillesPavillonFrais], ['versaillesBuffetEau', versaillesBuffetEau]] as const) lm(n, fn, fit)
for (const fit of F3(45, 28, 14)) for (const [n, fn] of [['versaillesGrandeEcurie', VERSAILLES_DEPENDANCES.versaillesGrandeEcurie], ['versaillesPetiteEcurie', VERSAILLES_DEPENDANCES.versaillesPetiteEcurie], ['versaillesEcuriesReine', VERSAILLES_DEPENDANCES.versaillesEcuriesReine], ['versaillesRecollets', VERSAILLES_DEPENDANCES.versaillesRecollets], ['versaillesGrandCommunPlan', VERSAILLES_DEPENDANCES.versaillesGrandCommunPlan], ['versaillesChancellerie', VERSAILLES_DEPENDANCES.versaillesChancellerie], ['versaillesGuerreMarine', VERSAILLES_DEPENDANCES.versaillesGuerreMarine], ['versaillesAffairesEtrangeres', VERSAILLES_DEPENDANCES.versaillesAffairesEtrangeres], ['versaillesChefferieGenie', VERSAILLES_DEPENDANCES.versaillesChefferieGenie], ['versaillesJeuDePaume', VERSAILLES_DEPENDANCES.versaillesJeuDePaume], ['versaillesHotelDeVille', VERSAILLES_DEPENDANCES.versaillesHotelDeVille], ['versaillesMinistres', versaillesMinistres], ['versaillesGrandCommun', versaillesGrandCommun], ['versaillesMontansier', versaillesMontansier], ['versaillesSaintLouis', versaillesSaintLouis], ['versaillesNotreDame', versaillesNotreDame]] as const) lm(n, fn, fit)
lm('versaillesReservoirs', versaillesReservoirs, { hx: 20, hz: 10, height: 12, ring: rr(20, 10) })
for (const fit of F3(40, 25, 12)) for (const [n, fn] of [['bellevilleCascade', bellevilleCascade], ['bellevilleBelvedere', bellevilleBelvedere], ['bellevilleVines', bellevilleVines], ['batignollesRocks', batignollesRocks], ['batignollesKiosk', batignollesKiosk], ['serresAuteuil', serresAuteuil], ['acclimVoliere', acclimVoliere], ['acclimSeoul', acclimSeoul], ['acclimRocher', acclimRocher]] as const) lm(n, fn, fit)
for (const fit of F3(40, 25, 12)) for (const [n, fn] of [['brassensHalls', brassensHalls], ['closHut', closHut], ['brassensAmphi', brassensAmphi], ['bagatelleRocher', bagatelleRocher], ['kahnVillage', kahnVillage], ['kahnSerre', kahnSerre], ['billancourtParasols', billancourtParasols], ['cloudCascade', cloudCascade], ['cloudBasins', cloudBasins], ['cloudGrandJet', cloudGrandJet]] as const) lm(n, fn, fit)
lm('perronetStatue', perronetStatue, { hx: 2, hz: 2, height: 4, ring: rr(2, 2) })
lm('perspectiveKaravan', perspectiveKaravan, { hx: 2, hz: 2, height: 4, ring: rr(2, 2) })
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('citeMusique', citeMusique, fit)
for (const fit of [{ hx: 8, hz: 8, height: 6 }, { hx: 14, hz: 9, height: 12, grade: 1.5 }]) lm('arenesWestWall', arenesWestWall, fit)
lm('galerieVivienne', galerieVivienne, { hx: 4, hz: 9, height: 12, grade: 0.5 })
lm('passageJouffroy', passageJouffroy, { hx: 4, hz: 9, height: 12, grade: 0.5 })
lm('passagePanoramas', passagePanoramas, { hx: 4, hz: 9, height: 12, grade: 0.5 })
lm('templeRencontre', templeRencontre, F3(8.6, 13.7))
lm('egliseBillettes', egliseBillettes, F3(14.1, 11.8))
lm('quaiOrsay', quaiOrsay, { hx: 38.8, hz: 19.4, height: 18 })
lm('conseilDoor', conseilDoor, { hx: 4, hz: 6, height: 8 })
lm('sallePleyel', sallePleyel, { hx: 23, hz: 41.4, height: 30 })
lm('casinoParis', casinoParis, { hx: 10, hz: 12, height: 18 })
lm('mogador', mogador, { hx: 12, hz: 12, height: 24 })
lm('trianonRochechouart', trianonRochechouart, { hx: 12.6, hz: 12, height: 20 })
lm('gymnase', gymnase, { hx: 11, hz: 12, height: 19 })
lm('varietes', varietes, { hx: 10, hz: 12, height: 15 })
lm('marigny', marigny, { hx: 10, hz: 10, height: 15 })
lm('egliseBonSecours', egliseBonSecours, F3(17.0, 8.5))
lm('egliseDanoise', egliseDanoise, F3(12.8, 12.2))
lm('defenseGreen', defenseGreen, { hx: 25, hz: 25, height: 150, ring: rr(25, 25) })
lm('tourTriangle', tourTriangle, { hx: 25, hz: 25, height: 180, ring: rr(25, 25) })
lm('tourCoupoleFar', tourCoupoleFar, { hx: 30, hz: 50, height: 179 })
lm('egliseSuedoise', egliseSuedoise, F3(13.45, 13.1))
lm('unescoEnclosure', unescoEnclosure, { hx: 60, hz: 40, height: 3 })
lm('egliseTrinite', egliseTrinite, F3(9.38, 12.53))
lm('tourHorizons', tourHorizons, { hx: 30, hz: 30, height: 88, ring: rr(30, 30) })
lm('hotelMeridienEtoile', hotelMeridienEtoile, { hx: 60, hz: 60, height: 33, ring: rr(60, 60) })
lm('citeRefugeArmeeDuSalut', citeRefugeArmeeDuSalut, frameFit({ hx: 40, hz: 20, height: 12, rot: 0.6, cx: 3290, cz: -3750 }))
lm('porcelaineriesClignancourt', porcelaineriesClignancourt, { hx: 8.3, hz: 9.3, height: 17, ring: rr(8.3, 9.3) })
lm('egliseSaintMarcel', egliseSaintMarcel, F3(13.2, 10.0))
lm('hallSecretan', hallSecretan, { hx: 25, hz: 19, height: 17.5, ring: rr(25, 19) })
lm('hallSaintQuentin', hallSaintQuentin, { hx: 22, hz: 16, height: 12.3, ring: rr(22, 16) })
lm('hallSaintMartin', hallSaintMartin, { hx: 14, hz: 12, height: 8.8, ring: rr(14, 12) })
lm('egliseSaintPierre', egliseSaintPierre, F3(12.1, 9.3))
lm('pavillonGabriel', pavillonGabriel, { hx: 32, hz: 12, height: 9, ring: rr(32, 12) })
lm('theatreConcorde', theatreConcorde, { hx: 40, hz: 15, height: 10, ring: rr(40, 15) })
lm('pavillonLedoyen', pavillonLedoyen, { hx: 15, hz: 15, height: 10.2, ring: rr(15, 15) })
lm('pavillonLaurent', pavillonLaurent, { hx: 12, hz: 14, height: 9.6, ring: rr(12, 14) })
lm('pavillonLenotre', pavillonLenotre, { hx: 13, hz: 12, height: 11, ring: rr(13, 12) })
lm('squareVertGalant', squareVertGalant, { hx: 30, hz: 20, height: 3, ring: rr(30, 20) })
lm('bnfEsplanadeDeck', bnfEsplanadeDeck, { hx: 60, hz: 50, height: 20, ring: rr(60, 50) })
lm('pagodeAsiatiqueRouge', pagodeAsiatiqueRouge, { hx: 5, hz: 5, height: 8.5, ring: rr(5, 5) })
lm('ministereCulture', ministereCulture, { hx: 20, hz: 12, height: 29, ring: [{ x: -20, z: -10 }, { x: 20, z: -10 }, { x: 20, z: 0 }, { x: 8, z: 0 }, { x: 8, z: 12 }, { x: -20, z: 12 }] })
lm('templeTeoChew', templeTeoChew, { hx: 4.5, hz: 6, height: 8, ring: rr(4.5, 6) })
lm('templeAmour', templeAmour, { hx: 6, hz: 6, height: 12.5, ring: rr(6, 6) })
lm('templeAmitie', templeAmitie, { hx: 5, hz: 8, height: 7, ring: rr(5, 8) })
lm('templeAmitie', templeAmitie, { hx: 4, hz: 6, height: 7 })
lm('immeubleTheosophique', immeubleTheosophique, { hx: 11, hz: 12, height: 22, ring: rr(11, 12) })
lm('immeubleTheosophique', immeubleTheosophique, { hx: 9, hz: 10, height: 22 })
lm('centreEuropeenJudaisme', centreEuropeenJudaisme, { hx: 10, hz: 12, height: 14.5, ring: rr(10, 12) })
lm('centreCulturelMusulman', centreCulturelMusulman, { hx: 9, hz: 9, height: 13.4, ring: rr(9, 9) })
lm('synagogueLevallois', synagogueLevallois, { hx: 12, hz: 10, height: 25, ring: rr(12, 10) })
lm('bourbonGate', bourbonGate, { hx: 27, hz: 7, height: 19, ring: rr(27, 7) })
lm('synagogueNazareth', synagogueNazareth, { hx: 6.5, hz: 25, height: 18, ring: rr(6.5, 25) })
lm('hotelGrandOrient', hotelGrandOrient, { hx: 7.5, hz: 12, height: 24, ring: rr(7.5, 12) })
lm('cloudReservoir', cloudReservoir, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('cloudRond', cloudRond, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('breteuil', breteuil, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('cloudFronton', cloudFronton, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('cloudGate', cloudGate, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('avrayFontaine', avrayFontaine, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('sevresMusee', VERSAILLES_ROAD.sevresMusee, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('sevresMairie', VERSAILLES_ROAD.sevresMairie, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('chavilleMairie', VERSAILLES_ROAD.chavilleMairie, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('avrayMairie', VERSAILLES_ROAD.avrayMairie, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('grandeGalerieEvolution', grandeGalerieEvolution, { hx: 45, hz: 29, height: 30, ring: [{ x: -45, z: -30 }, { x: 45, z: -28 }, { x: 45, z: 28 }, { x: -45, z: 30 }] })
lm('versaillesPetitTrianon', versaillesPetitTrianon, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('hameauMaisonReine', TRIANON_BUILDERS.hameauMaisonReine, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('hameauBillard', TRIANON_BUILDERS.hameauBillard, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('hameauMoulin', TRIANON_BUILDERS.hameauMoulin, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('hameauRechauffoir', TRIANON_BUILDERS.hameauRechauffoir, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('hameauBoudoir', TRIANON_BUILDERS.hameauBoudoir, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('hameauLaiterie', TRIANON_BUILDERS.hameauLaiterie, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('hameauColombier', TRIANON_BUILDERS.hameauColombier, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('hameauGarde', TRIANON_BUILDERS.hameauGarde, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('hameauFerme', TRIANON_BUILDERS.hameauFerme, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('hameauMarlborough', TRIANON_BUILDERS.hameauMarlborough, { hx: 22, hz: 22, height: 12, ring: rr(22, 22) })
lm('cainLapidaire', cainLapidaire, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('anneFrankPergola', anneFrankPergola, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('vivianiFontaine', vivianiFontaine, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('robinierCrutch', robinierCrutch, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('vivianiStones', vivianiStones, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('fontaineVierge', fontaineVierge, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('boucicautMonument', boucicautMonument, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('boucicautKiosk', boucicautKiosk, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('ajaccioBust', ajaccioBust, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('ajaccioGroup', ajaccioGroup, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('ajaccioStele', ajaccioStele, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('arsenalBoatsSouth', arsenalBoatsSouth, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('arsenalBoatsNorth', arsenalBoatsNorth, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('tinoBay', tinoBay, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('tinoStar', tinoStar, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('tinoSculptures', tinoSculptures, { hx: 14, hz: 9, height: 12, grade: 1.5 })
lm('defensePlaza', defensePlaza, { hx: 20, hz: 20, height: 50 })
lm('kupkaAB', kupkaAB, { hx: 20, hz: 20, height: 70 })
lm('kupkaC', kupkaC, { hx: 20, hz: 20, height: 36 })
lm('residenceLesDauphins', residenceLesDauphins, { hx: 20, hz: 20, height: 48 })
lm('residenceMarechalLeclerc', residenceMarechalLeclerc, { hx: 20, hz: 20, height: 55 })
lm('tourEnedis', tourEnedis, { hx: 20, hz: 20, height: 92 })
lm('residenceVision80', residenceVision80, { hx: 20, hz: 20, height: 44.3 })
lm('hotelRenaissance', hotelRenaissance, { hx: 20, hz: 20, height: 40.7 })
lm('tourPascalA', tourPascalA, { hx: 20, hz: 20, height: 60 })
lm('tourPascalB', tourPascalB, { hx: 20, hz: 20, height: 88.1 })
lm('tourIdemia', tourIdemia, { hx: 20, hz: 20, height: 45.6 })
lm('lePacifique', lePacifique, { hx: 20, hz: 20, height: 44 })
lm('tokyoParvis', tokyoParvis, { hx: 30, hz: 40, height: 20, ring: rr(30, 40) })
lm('odeon', odeon, { hx: 18.4, hz: 29.9, height: 28, ring: rr(18.4, 29.9) })
lm('marcheSaintGermain', marcheSaintGermain, { hx: 46.2, hz: 37.9, height: 16, ring: rr(46.2, 37.9) })
lm('iena', iena, { hx: 42.2, hz: 56.8, height: 22, ring: rr(42.2, 56.8) })
lm('hotelBeauvau', hotelBeauvau, { hx: 21.8, hz: 6.9, height: 21, ring: rr(21.8, 6.9) })
lm('residenceLouisPouey', residenceLouisPouey, { hx: 20, hz: 20, height: 42.6 })
lm('apollonia', apollonia, { hx: 20, hz: 20, height: 40 })
lm('leColisee', leColisee, { hx: 20, hz: 20, height: 40 })
lm('drouot', drouot, { hx: 35, hz: 28.8, height: 24, ring: rr(35, 28.8) })
lm('quartierAudranA', quartierAudranA, { hx: 20, hz: 20, height: 44.4 })
lm('quartierAudranB', quartierAudranB, { hx: 20, hz: 20, height: 44.5 })
lm('espace21', espace21, { hx: 20, hz: 20, height: 40 })
lm('brongniart', brongniart, { hx: 35.7, hz: 39.6, height: 20, ring: rr(35.7, 39.6) })
lm('tourSequoia', tourSequoia, { hx: 20, hz: 20, height: 119 })
lm('tourVoltaire', tourVoltaire, { hx: 20, hz: 20, height: 84 })
lm('campusea', campusea, { hx: 20, hz: 20, height: 62.9 })
lm('legionHonneur', legionHonneur, { hx: 35.1, hz: 42, height: 14.3, ring: rr(35.1, 42) })
lm('lesGemeaux', lesGemeaux, { hx: 20, hz: 20, height: 63.7 })
lm('societeGenerale', societeGenerale, { hx: 20, hz: 20, height: 42.8 })
lm('tourBasalte', tourBasalte, { hx: 20, hz: 20, height: 52 })
lm('lapinAgile', lapinAgile, { hx: 4.2, hz: 6.7, height: 7.1, ring: rr(4.2, 6.7) })
lm('observatoireFountain', observatoireFountain, { hx: 12, hz: 12, height: 11.7, ring: rr(12, 12) })
lm('tourEmblem', tourEmblem, { hx: 20, hz: 20, height: 97.6 })
lm('tourFranklin', tourFranklin, { hx: 20, hz: 20, height: 115 })
lm('egalite', egalite, { hx: 20, hz: 20, height: 51.4, ring: rr(20, 20) })
lm('observatoire', observatoire, { hx: 47.7, hz: 23.1, height: 30, ring: rr(47.7, 23.1) })
lm('laPacific', laPacific, { hx: 20, hz: 20, height: 90.6, ring: rr(20, 20) })
lm('tourEria', tourEria, { hx: 20, hz: 20, height: 55 })
lm('olympia', olympia, { hx: 4.5, hz: 6.2, height: 23.4, ring: rr(4.5, 6.2) })
lm('cigale', cigale, { hx: 21.05, hz: 22.6, height: 25.5, ring: rr(21.05, 22.6) })
lm('operaComique', operaComique, { hx: 15.2, hz: 28.5, height: 29.2, ring: rr(15.2, 28.5) })
lm('nuagesTower', nuagesTower, { hx: 20, hz: 20, height: 54, ring: rr(20, 20) })
lm('chateletTheatre', chateletTheatre, { hx: 23.1, hz: 45.75, height: 30.2, ring: rr(23.1, 45.75) })
lm('theatreDeLaVille', theatreDeLaVille, { hx: 23.0, hz: 24.1, height: 30.2, ring: rr(23.0, 24.1) })
lm('hotelMonnaie', hotelMonnaie, { hx: 58.5, hz: 20, height: 24, ring: rr(58.5, 20) })
lm('keiko', keiko, { hx: 40, hz: 40, height: 69 })
lm('weworkFrance', weworkFrance, { hx: 40, hz: 40, height: 34 })
lm('creditMutuelBerthier', creditMutuelBerthier, { hx: 40, hz: 40, height: 34 })
lm('hyattEtoile', hyattEtoile, { hx: 20, hz: 20, height: 130, ring: rr(20, 20) })
lm('rochechouart', rochechouart, { hx: 33.75, hz: 41.45, height: 22, ring: rr(33.75, 41.45) })
lm('bourseTravail', bourseTravail, { hx: 25.15, hz: 21.65, height: 24.6, ring: rr(25.15, 21.65) })
lm('orangeBridge', orangeBridge, { hx: 60, hz: 60, height: 60, ring: turn([[-61.5, -4.2], [-28.9, -18.8], [-6.6, -28.8], [7.5, -35.1], [3.1, -43.6], [21.3, -52.0], [25.9, -43.4], [32.1, -32.2], [43.2, -10.7], [63.9, 13.9], [46.6, 24.7], [10.7, 47.3], [-10.8, 60.7], [-35.3, 76.1], [-49.3, 48.8]], 0.5, 1, 40, -20) })
lm('grandsMoulins', grandsMoulins, { hx: 57.7, hz: 31, height: 40, ring: rr(57.7, 31) })
lm('tourLaSabliere', tourLaSabliere, { hx: 22, hz: 13, height: 77, ring: [{ x: -22, z: -13 }, { x: 22, z: -13 }, { x: 22, z: 4 }, { x: 8, z: 13 }, { x: -22, z: 13 }] })
lm('tourDGA', tourDGA, { hx: 60, hz: 60, height: 66.5, ring: turn([[-60.9, -2.8], [-60.5, -10.7], [-59.2, -17.6], [-57, -24.4], [-53.6, -31.5], [-50.1, -37.1], [-45.5, -42.6], [-40.5, -47.3], [-34.6, -51.7], [-28.5, -55], [-21.8, -57.7], [-14.6, -59.5], [-8.2, -60.3], [-0.3, -60.4], [6.4, -59.5], [13.5, -57.7], [19.6, -55.3], [26.3, -51.6], [32, -47.4], [37.3, -42.5], [42, -36.7], [45.6, -30.9], [48.6, -24.7], [50.9, -17.7], [52.2, -10.6], [52.6, -2.9], [52.2, 3.7], [50.9, 10.6], [49.1, 16.1], [46.8, 22.3], [44, 27.3], [48.9, 30.6], [44.9, 36.2], [38.8, 42.9], [32.4, 48], [26, 52], [20.5, 54.7], [18.2, 49.5], [13.4, 51.1], [5.6, 52.9], [-0.1, 53.6], [-8.1, 53.6], [-14.6, 52.9], [-21.8, 51], [-28.6, 48.3], [-35.2, 44.6], [-40.5, 40.6], [-45.5, 35.8], [-50.1, 30.4], [-54.1, 24], [-57.2, 17.2], [-59.3, 10.7], [-60.5, 3.7]], -0.7, 1, -300, 150) })
lm('franceTelevisions', franceTelevisions, { hx: 90, hz: 70, height: 32, ring: turn([[-71.8, -15.8], [-21.1, 68.0], [-2.7, 72.2], [8.0, 57.7], [1.6, 46.4], [5.8, 43.8], [-4.4, 26.0], [-0.6, 25.1], [3.9, 23.5], [17.8, 46.4], [18.6, 45.5], [26.3, 35.9], [35.2, 23.9], [82.4, -31.9], [108.9, -64.3], [90.0, -64.1], [74.9, -61.1], [-26.1, -30.0], [-27.5, -29.6], [-25.5, -26.0], [-30.4, -24.6], [-33.9, -23.6], [-39.2, -32.9], [-41.4, -31.6], [-44.2, -30.0], [-41.2, -25.5]], 2.1, -1, 20, 10) })
lm('tribunalCommerce', tribunalCommerce, { hx: 29.4, hz: 36.1, height: 46, ring: rr(29.4, 36.1) })
lm('passyKennedy', passyKennedy, { hx: 100, hz: 70, height: 37, ring: turn([[-71.2, -24.9], [-70.2, -34.5], [-68.5, -38.8], [-63.9, -45.1], [-60.6, -48.7], [-56.4, -47.3], [-49.7, -46.3], [-43.2, -46.8], [-36.7, -49.1], [-31.1, -53.4], [-27.4, -58.4], [-24.4, -65.6], [-24.0, -70.8], [-18.9, -69.4], [-9.8, -63.9], [-5.4, -59.7], [-2.4, -54.8], [0.0, -49.1], [1.5, -41.3], [-6.2, -40.6], [-12.9, -38.3], [-17.2, -35.0], [-21.9, -30.0], [-25.0, -24.1], [-26.8, -18.0], [-26.5, -13.5], [-25.3, -7.5], [-22.2, -0.3], [-10.5, 15.5], [-1.4, 24.5], [5.1, 30.0], [21.5, 39.7], [31.2, 43.8], [40.5, 45.7], [51.9, 46.8], [59.6, 46.5], [71.5, 44.9], [93.6, 39.6], [98.8, 37.9], [102.7, 46.8], [103.9, 55.8], [102.4, 64.5], [99.8, 70.1], [94.8, 68.9], [74.7, 66.5], [67.7, 66.1], [55.5, 66.8], [42.6, 66.3], [24.5, 62.6], [18.8, 60.7], [7.4, 55.6], [1.1, 52.2], [-11.4, 42.9], [-23.2, 31.8], [-30.3, 23.8], [-35.5, 16.8], [-41.2, 7.2], [-45.4, -1.9], [-48.5, -6.6], [-53.1, -10.6], [-59.2, -14.2], [-63.3, -15.5], [-70.0, -16.1]], 1.3, 1, 15, -30) })
lm('lumiereBercy', lumiereBercy, { hx: 80, hz: 30, height: 29, ring: [{ x: -80, z: -30 }, { x: 0, z: -34 }, { x: 80, z: -30 }, { x: 80, z: 30 }, { x: 10, z: 26 }, { x: -80, z: 30 }] })
lm('stMicroMontrouge', stMicroMontrouge, frameFit({ hx: 80, hz: 40, height: 33, rot: 0.3, cx: -570, cz: -4530 }))
lm('elysee', elysee, { hx: 53.3, hz: 60.7, height: 23, ring: rr(53.3, 60.7) })
lm('posteLouvre', posteLouvre, { hx: 38.3, hz: 61.8, height: 28, ring: rr(38.3, 61.8) })
lm('lePigalle', lePigalle, { hx: 18, hz: 14, height: 21, ring: [{ x: -18, z: -12 }, { x: 18, z: -12 }, { x: 18, z: 10 }, { x: 6, z: 14 }, { x: -18, z: 10 }] })
lm('malesherbes5', malesherbes5, { hx: 16, hz: 12, height: 24, ring: [{ x: -16, z: -10 }, { x: 0, z: -10.5 }, { x: 16, z: -10 }, { x: 16, z: 12 }, { x: 2, z: 12 }, { x: 2, z: 6 }, { x: -4, z: 6 }, { x: -4, z: 12 }, { x: -16, z: 12 }] })
lm('courComptes', courComptes, { hx: 29.5, hz: 42.4, height: 24, ring: rr(29.5, 42.4) })
lm('carreauTemple', carreauTemple, { hx: 33.05, hz: 36.15, height: 20, ring: rr(33.05, 36.15) })
lm('lesueurOperaBlock', lesueurOperaBlock, { hx: 24, hz: 16, height: 25, ring: [{ x: -24, z: -16 }, { x: 4, z: -16 }, { x: 24, z: -10 }, { x: 24, z: 16 }, { x: -10, z: 16 }, { x: -24, z: 8 }] })
lm('plazaAthenee', plazaAthenee, { hx: 22, hz: 14, height: 30, ring: turn([[-22,-14],[22,-14],[22,8],[10,14],[-22,14]], 0.3, 1, 8, 4) })
lm('homeHamonicMasson', homeHamonicMasson, { hx: 31, hz: 35, height: 51, ring: turn([[-11.4,34.7],[-9.6,32.3],[-8.8,31.1],[-0.7,19.6],[-0.7,4.9],[8.5,-9.8],[16,-5.3],[20.3,-2.6],[30.4,-19.3],[26.3,-21.8],[5,-34.8],[-5.2,-18.1],[-7.5,-14.4],[-22.2,9.2],[-30.4,22.7],[-14.8,32.6]], 0.5, 1, 12, -8) })
lm('paquebot', paquebot, { hx: 40, hz: 10, height: 24, ring: turn([[-40,-10],[30,-10],[40,-2],[40,10],[-30,10]], 0.2, 1, 6, -3) })
lm('liszt7', liszt7, { hx: 20, hz: 14, height: 26, ring: turn([[-20,-14],[20,-14],[20,4],[12,14],[-20,14]], 0.25, 1, 9, 5) })
lm('stHonore352', stHonore352, { hx: 8, hz: 14, height: 19, ring: turn([[-8,-14],[8,-14],[8,14],[-8,14]], 0.35, 1, 6, 7) })
lm('palaisBerlitz', palaisBerlitz, { hx: 25, hz: 20, height: 34, ring: turn([[-25,-16],[-21,-20],[21,-20],[25,-16],[25,16],[21,20],[-21,20],[-25,16]], 0.45, 1, -4, 9) })
lm('hennebique', hennebique, { hx: 16, hz: 12, height: 28, ring: turn([[-14,-10],[12,-10],[16,-6],[16,-2],[-14,12]], 0.15, 1, 5, -2) })
lm('cercleNationalArmees', cercleNationalArmees, { hx: 27, hz: 12, height: 31, ring: turn([[-20,-12],[20,-12],[20,-7],[21.81,-6.76],[23.5,-6.06],[24.95,-4.95],[26.06,-3.5],[26.76,-1.81],[27,0],[26.76,1.81],[26.06,3.5],[24.95,4.95],[23.5,6.06],[21.81,6.76],[20,7],[20,12],[-20,12]], 0.2, 1, 3, -4) })
lm('liszt3', liszt3, { hx: 10, hz: 8, height: 21, ring: turn([[-10,-8],[4,-8],[10,-3],[10,8],[-10,8]], 0.1, 1, 2, 3) })
lm('creditLyonnais', creditLyonnais, { hx: 40, hz: 25, height: 36, ring: turn([[-40,-25],[0,-25.5],[40,-25],[40,25],[-40,25]], 0.1, 1, -6, 4) })
lm('stHonore368', stHonore368, { hx: 9, hz: 14, height: 15, ring: turn([[-9,-14],[9,-14],[9,14],[-9,14]], 0.6, 1, -5, 3) })
lm('felixPotin', felixPotin, { hx: 20, hz: 14, height: 30, ring: turn([[-20,-14],[20,-14],[20,2],[8,14],[-20,14]], 0.2, 1, 7, -6) })
lm('hotelFauchon', hotelFauchon, { hx: 20, hz: 14, height: 21, ring: turn([[-20,-14],[20,-14],[20,6],[8,14],[-20,14]], 0.4, 1, 10, 6) })
lm('bhv', bhv, { hx: 51.4, hz: 33.5, height: 47, ring: rr(51.4, 33.5) })
lm('foliesBergere', foliesBergere, { hx: 14.75, hz: 43.35, height: 22, ring: rr(14.75, 43.35) })
lm('decouverte', decouverte, { hx: 74.5, hz: 26, height: 25, ring: rr(74.5, 26) })
lm('halleFreyssinet', halleFreyssinet, { hx: 153.8, hz: 36, height: 14, ring: rr(153.8, 36) })
lm('theatreChampsElysees', theatreChampsElysees, { hx: 22.3, hz: 46.3, height: 32, ring: rr(22.3, 46.3) })
lm('hotelSale', hotelSale, { hx: 20, hz: 14, height: 20, ring: rr(20, 14) })
lm('porteDoree', porteDoree, { hx: 44.3, hz: 33.4, height: 20, ring: rr(44.3, 33.4) })
lm('hotelToulouse', hotelToulouse, { hx: 125.25, hz: 56.15, height: 24, ring: rr(125.25, 56.15) })
lm('bonMarche', bonMarche, { hx: 96.65, hz: 71.55, height: 32, ring: rr(96.65, 71.55) })
lm('lutetia', lutetia, { hx: 48.5, hz: 24.75, height: 34, ring: rr(48.5, 24.75) })
lm('medicisFountain', medicisFountain, { hx: 7, hz: 30, height: 12, ring: rr(7, 30) })
lm('palaisFemme', palaisFemme, { hx: 36.95, hz: 26.6, height: 27, ring: rr(36.95, 26.6) })
lm('bataclan', bataclan, { hx: 22.15, hz: 23.1, height: 30, ring: rr(22.15, 23.1) })
lm('cafeDeFlore', cafeDeFlore, { hx: 7.75, hz: 4.9, height: 27, ring: rr(7.75, 4.9) })
lm('lesDeuxMagots', lesDeuxMagots, { hx: 12.45, hz: 17.75, height: 29, ring: rr(12.45, 17.75) })
lm('fouquets', fouquets, { hx: 18.8, hz: 17, height: 28, ring: rr(18.8, 17) })
lm('laCoupole', laCoupole, { hx: 24, hz: 14, height: 30, ring: rr(24, 14) })
lm('leDome', leDome, { hx: 15, hz: 12, height: 32, ring: rr(15, 12) })
lm('laRotonde', laRotonde, { hx: 15, hz: 12, height: 30, ring: rr(15, 12) })
lm('maxims', maxims, { hx: 8, hz: 6, height: 29, ring: rr(8, 6) })
lm('bouillonChartier', bouillonChartier, { hx: 5.5, hz: 6, height: 25, ring: rr(5.5, 6) })
lm('laduree', laduree, { hx: 5.6, hz: 6, height: 26, ring: rr(5.6, 6) })
lm('bercyMinistry', bercyMinistry, { hx: 168, hz: 15.8, height: 50, ring: rr(168, 15.8) })
lm('grandRex', grandRex, { hx: 28.45, hz: 21.05, height: 44, ring: rr(28.45, 21.05) })
lm('galliera', galliera, { hx: 32, hz: 31, height: 22, ring: rr(32, 31) })
lm('gallieraSquare', gallieraSquare, { hx: 60, hz: 70, height: 10, ring: rr(60, 70) })
lm('palaisAlma', palaisAlma, { hx: 70, hz: 72, height: 20, ring: rr(70, 72) })
lm('russianCentreBlock', russianCentreBlock, { hx: 12, hz: 9, height: 20, ring: rr(12, 9) })
lm('russianCentreBlock', russianCentreBlock, { hx: 8, hz: 14, height: 0 })
lm('canopee', canopee, { hx: 64.9, hz: 73.8, height: 16 })
lm('canopee', canopee, { hx: 50, hz: 60, height: 16, ring: rr(50, 60) })
lm('palaisRoyal', palaisRoyal, { hx: 71.8, hz: 68.4, height: 22, ring: rr(71.8, 68.4) })
lm('bourbonCourts', bourbonCourts, { hx: 73.5, hz: 70, height: 23, ring: rr(73.5, 70) })
lm('maisonRadio', maisonRadio, { hx: 76.35, hz: 80.75, height: 68, ring: rr(76.35, 80.75) })
lm('luxembourgMuseum', luxembourgMuseum, { hx: 9.7, hz: 21.5, height: 20, ring: rr(9.7, 21.5) })
lm('luxembourgOrangerie', luxembourgOrangerie, { hx: 36.7, hz: 7.75, height: 12, ring: rr(36.7, 7.75) })
lm('louxor', louxor, { hx: 15.6, hz: 18.8, height: 20, ring: rr(15.6, 18.8) })
// ---- parisCivic (recipes.ts) and what it stands on: civic, hotel, facade, church, tower ----
const rectRing = (hx: number, hz: number) => [{ x: -hx, z: -hz }, { x: hx, z: -hz }, { x: hx, z: hz }, { x: -hx, z: hz }]
const cv = (kit: any, hx: number, hz: number, height: number, extra: any = {}): void =>
  lm('parisCivic', (m, f) => parisCivic(m, f, f.kit), { hx, hz, height, ring: rectRing(hx, hz), kit, ...extra })
const KINDS_ALL = ['ecole', 'lycee', 'fac', 'hopital', 'hospice', 'mairie', 'ministere', 'hotel', 'bibliotheque', 'caserne', 'poste', 'police', 'tribunal', 'salle', 'equipement', 'square', 'pediment']
data('stream', [1, 7, 12345, 99991, 0, 2.5], [1, 7, 12345, 99991, 0, 2.5].map((sd) => { const r = stream(sd); return [r(), r(), r(), r(), r(), r(), r(), r()] }))
data('pickStyle', [], (() => { const o: any[] = []; for (const wall of ['stone', 'brickStone', 'brick', 'render', 'concrete', 'glass'])
  for (const windows of ['dressed', 'segmental', 'wide', 'horizontal', 'balanced', 'arched', 'continuous', 'vertical']) for (const sd of [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12])
    o.push(pickStyle({ wall, windows, roof: sd % 3 ? 'slate' : 'mansard', centre: sd % 4 ? 'pediment' : 'door', seed: sd } as any)); return o })())
KINDS_ALL.forEach((kind, i) => cv({ kind, p: 3, seed: i + 1 }, 18 + (i % 5) * 3, 11 + (i % 3) * 3, 14 + (i % 4) * 4))
for (const p of [1, 2, 4, 5, 6, 7, 8, 99, 10]) for (const kind of ['ecole', 'mairie', 'fac', 'hopital']) cv({ kind, p, seed: p * 3 + kind.length }, 22, 13, 20)
for (const [sd, hx, hz] of [[0, 20, 12], [1, 14, 9], [2, 30, 18], [3, 9, 22], [4, 25, 25], [5, 40, 15], [6, 17, 8]]) cv({ kind: 'ecole', p: sd % 2 ? 3 : 6, seed: sd }, hx, hz, 17)
cv({ kind: 'mairie', p: 2, word: 'MAIRIE DU 5E', seed: 9 }, 24, 14, 22)
cv({ kind: 'mairie', p: 6, word: 'Mairie', seed: 4 }, 24, 14, 22)
cv({ kind: 'ecole', p: 3, seed: 3, style: { ground: 'arcade', quoins: true, windows: null, sides: 'small', hue: 1, accent: 2 } }, 20, 12, 18)
cv({ kind: 'fac', p: 7, seed: 5, style: { canopy: true, clock: true, edge: 'balustrade', cornice: 'dentil' } }, 20, 12, 18)
cv(undefined as any, 12, 9, 12)
cv({ kind: 'nonsense', p: 3, seed: 2 }, 12, 9, 12)
const Lring = [{ x: -14, z: -9 }, { x: 14, z: -9 }, { x: 14, z: 0 }, { x: 4, z: 0 }, { x: 4, z: 11 }, { x: -14, z: 11 }]
for (const [kind, p] of [['ecole', 3], ['hopital', 5], ['ministere', 2], ['police', 6], ['hotel', 3]] as const) cv({ kind, p, seed: 7 }, 14, 11, 18, { ring: Lring })
cv({ kind: 'ecole', p: 3, seed: 2 }, 15, 10, 16, { grade: 2.6 })
// églises: faiths, sizes, dates, seed branches
for (const faith of ['temple', 'synagogue', 'mosque', 'chapelle']) for (const p of [3, 7]) cv({ kind: 'eglise', p, word: faith, seed: 1 }, 9, 12, 14)
for (const p of [1, 2, 3, 4, 5, 6, 9]) for (const [sd, hx, hz] of [[0, 10, 24], [1, 8, 12], [2, 12, 28], [5, 14, 30], [3, 7, 10], [10, 15, 35]]) cv({ kind: 'eglise', p, seed: sd }, hx, hz, 20)
cv({ kind: 'eglise', p: 3, seed: 5, noTower: true }, 14, 30, 22)
cv({ kind: 'eglise', p: 4, seed: 2, width: 10 }, 18, 30, 22)
cv({ kind: 'eglise', p: 2, seed: 1 }, 12, 26, 22, { grade: 3.4 })
cv({ kind: 'eglise', p: 3, seed: 1, spec: { tower: null, aisles: null, nave: { bays: 5, storeys: 2, roof: 'hip', pitch: 'low' }, crossingDome: { drum: 4, r: 0.6 }, front: { kind: 'baroque', portal: 'porch', window: 'medallion', steps: 3 }, walls: { material: 'limestone', openings: 'tracery', buttresses: 'flying' } } }, 12, 28, 24)
cv({ kind: 'eglise', p: 4, seed: 2, spec: { tower: { at: 'detached', stages: 4, plan: 'octagon', top: 'lantern' }, transept: { ends: 'projecting' }, aisles: { roof: 'flat' }, front: { kind: 'mission', portal: 'recessed', window: 'rose', steps: 2 }, walls: { material: 'stucco', openings: 'round', buttresses: 'stepped', masonrySpires: true } } }, 13, 28, 20)
cv({ kind: 'eglise', p: 5, seed: 0, spec: { tower: { at: 'crossing', stages: 3, plan: 'square', top: 'dome' }, chancel: { kind: 'square' }, front: { kind: 'pediment', portal: 'triple', window: 'wheel', steps: 1 } } }, 14, 30, 20)
// hôtels: court, mouth, plain front, lean retry
const holeA = [{ x: -6, z: -5 }, { x: 6, z: -5 }, { x: 6, z: 5 }, { x: -6, z: 5 }]
for (const sd of [1, 2, 3, 4, 6, 8]) cv({ kind: 'hotel', p: 3, seed: sd }, 18, 15, 16, { holes: [holeA] })
cv({ kind: 'hotel', p: 3, seed: 5 }, 18, 15, 16, { holes: [holeA], grade: 1.2 })
const Uring = [{ x: -12, z: -10 }, { x: 12, z: -10 }, { x: 12, z: 10 }, { x: 5, z: 10 }, { x: 5, z: 0 }, { x: -5, z: 0 }, { x: -5, z: 10 }, { x: -12, z: 10 }]
for (const sd of [1, 2, 3]) cv({ kind: 'hotel', p: 3, seed: sd }, 12, 10, 16, { ring: Uring })
for (const sd of [1, 2, 3, 4, 5, 6]) cv({ kind: 'hotel', p: 3, seed: sd }, 11, 8 + sd, 15)
cv({ kind: 'hotel', p: 3, seed: 7 }, 60, 40, 18)
cv({ kind: 'hotel', p: 3, seed: 8 }, 70, 50, 18, { holes: [[{ x: -30, z: -20 }, { x: 30, z: -20 }, { x: 30, z: 20 }, { x: -30, z: 20 }]] })
// tower() with a hard-coded spec (mirrored in the C++ test as 'towerSpec')
const TSPEC: any = { height: 60, base: { height: 5, face: { kind: 'punched', wall: [0.7, 0.65, 0.6], glass: [0.2, 0.22, 0.26], floor: 4.5, pitch: 3, solid: 0.5 }, canopy: { depth: 1.5, colour: [0.2, 0.2, 0.22] } },
  tiers: [{ to: 0.5, face: { kind: 'xbrace', wall: [0.5, 0.5, 0.55], glass: [0.2, 0.25, 0.3], floor: 3.6, brace: 4 }, cornice: { depth: 0.6, height: 0.5 } },
    { to: 1, inset: 3, face: { kind: 'fins', wall: [0.8, 0.8, 0.78], glass: [0.2, 0.25, 0.3], floor: 3.6, pitch: 2.5, solid: 0.4, depth: 0.4, continuous: true } }],
  cornices: [{ at: 0.3, depth: 0.5 }], crown: { kind: 'sawtooth', height: 2, pitch: 3, colour: [0.4, 0.4, 0.42] }, penthouse: 2 }
lm('towerSpec', (m, f) => towerFn(m, f, TSPEC), { hx: 14, hz: 10, height: 60, ring: rectRing(14, 10) })
lm('towerSpec', (m, f) => towerFn(m, f, { ...TSPEC, crown: { kind: 'balustrade', height: 1, pier: true, colour: [0.7, 0.7, 0.7] }, penthouse: 0 }), { hx: 14, hz: 10, height: 60, ring: Lring.map((p) => ({ x: p.x, z: p.z })) })

// ---- SF recipe rows (agent recipes): every key whose builder is fromRecipe(...), listed by runtime/tools/gen-recipe-rows.ts
for (const r of (JSON.parse(readFileSync('runtime/golden/sf-recipe-rows.json', 'utf8')) as { rows: { key: string; height: boolean }[] }).rows) {
  lm(r.key, SF_BUILDERS[r.key], { hx: 12, hz: 9, height: 30, ring: rr(12, 9) })
  if (!r.height) lm(r.key, SF_BUILDERS[r.key], { hx: 8, hz: 14, height: 0 })
}
// ---- SF facade rows (agent recipes): keys whose builder is exactly facade(out, fit, spec), listed by runtime/tools/gen-facade-rows.ts
{ const FR = JSON.parse(readFileSync('runtime/golden/sf-facade-rows.json', 'utf8')) as { fits: any[]; rows: { key: string }[] }; for (const r of FR.rows) for (const fit of FR.fits) lm(r.key, SF_BUILDERS[r.key], fit) }
// ---- SF tower rows (agent recipes): keys whose builder is exactly tower(out, fit, spec): the rows of runtime/data/landmarks/sf-towers.json
{ const TR = JSON.parse(readFileSync('runtime/golden/sf-tower-rows.json', 'utf8')) as { fits: any[]; rows: { key: string }[] }; for (const r of TR.rows) for (const fit of TR.fits) lm(r.key, SF_BUILDERS[r.key], fit) }
// ---- SF piers (piers.ts): the shared pier() builder's 22 keys, ported in geo/landmarks/sf_piers.hpp
{ const PIER_KEYS = ['pier1', 'pier3', 'pier5', 'pier9', 'pier15', 'pier17', 'pier19', 'pier23', 'pier24', 'pier26', 'pier28', 'pier29', 'pier31', 'pier33', 'pier35', 'pier38', 'pier40', 'pier45', 'pier48', 'fortMasonPier1', 'fortMasonPier2', 'fortMasonPier3']; const PIER_FITS = [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }]; for (const k of PIER_KEYS) for (const fit of PIER_FITS) lm(k, SF_BUILDERS[k], fit) }
// ---- SF batch-1006 (batch-1006.ts, owner list 2026-10-06): ported in geo/landmarks/sf_batch_1006.hpp
{ const B1006_KEYS = ['spreckelsMansion', 'fortMasonChapel', 'oneFrontPavilion', 'windArrows', 'fortMasonGate', 'alcatrazSmokestack', 'angelLight', 'detentionBarracks', 'brickParkRestaurant', 'pierBarrelHouse', 'haskellHouse', 'generalsResidence', 'beachTownhouse_287283877', 'beachTownhouse_287283863', 'beachTownhouse_287283846', 'beachTownhouse_287283848', 'beachTownhouse_287283852', 'beachTownhouse_287283853', 'beachTownhouse_287283851', 'beachTownhouse_287283857', 'beachTownhouse_287283861', 'beachTownhouse_287283843', 'beachTownhouse_287283856', 'beachTownhouse_287283862', 'beachTownhouse_287283834', 'beachTownhouse_287283858', 'beachTownhouse_287283844', 'beachTownhouse_287283867', 'beachTownhouse_287283868', 'beachTownhouse_287283869', 'beachTownhouse_287283871', 'beachTownhouse_287283842', 'beachTownhouse_287283860', 'beachTownhouse_287283866', 'beachTownhouse_287283874', 'beachTownhouse_287283865', 'beachTownhouse_287283876', 'beachTownhouse_287283875', 'harneyScience', 'kalmanovitzHall', 'kendrickHall', 'steppedCondo', 'spreckelsGreenhouse', 'presidioChapel', 'beachChalet1006', 'usfGym', 'fortMasonBlock', 'bayModel', 'tajMahalHouseboat']; for (const k of B1006_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF painted ladies (painted-ladies.ts) and church rows (kit-demo.ts): ported in geo/landmarks/sf_painted_ladies.hpp, sf_church.hpp
{ const LADY_FITS = [{ hx: 4.5, hz: 9, height: 12 }, { hx: 3, hz: 7, height: 10 }]; for (const k of ['paintedLady710', 'paintedLady712', 'paintedLady714', 'paintedLady716', 'paintedLady718', 'paintedLady720', 'paintedLady722']) for (const fit of LADY_FITS) lm(k, SF_BUILDERS[k], fit) }
{ const CHURCH_FIT = { hx: 10, hz: 17, height: 16 }; for (const k of ['kit_church_churchTower', 'kit_church_churchTower_parapet', 'kit_church_churchTower_lantern', 'kit_church_gothic', 'kit_church_brick', 'kit_church_baroque', 'kit_church_mission', 'kit_church_basilica', 'kit_church_hall']) lm(k, SF_BUILDERS[k], CHURCH_FIT) }
// ---- SF kit-churches rows (kit-churches.ts): church() specs, ported in geo/landmarks/sf_kit_churches.hpp
{ const KC_KEYS = ['shrineOfSaintFrancis', 'guadalupeChurch', 'saintDominics', 'saintBrigid', 'stVincentDePaulSanFrancisco', 'saintMarksLutheran', 'firstChurchOfChristScientist', 'saintAgnes', 'saintFrancisLutheran', 'swedenborgianChurch', 'centralAdventist', 'fifthChurchOfChristScientist', 'oldSacredHeart', 'saintJames', 'southVanNessBrickChurch', 'saintMonicas', 'stJohnsPresbyterian', 'parkPresidioMethodist', 'shaarZahav', 'nineteenthAvenueBaptist']; for (const k of KC_KEYS) for (const fit of [{ hx: 10, hz: 17, height: 16 }, { hx: 12, hz: 9, height: 30, ring: rr(12, 9) }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF civic-6 rows (civic-6.ts): tower-kit specs, ported in geo/landmarks/sf_civic_6.hpp
{ const C6_KEYS = ['flexdrive', 'multiServiceCenterSouth', 'tenderloinRecreationCenter', 'northernPoliceStation', 'californiaHighwayPatrol', 'crissyFieldCenter', 'westernAdditionBranchLibrary', 'pacificHeightsSchool', 'unitedPlayaz', 'sanFranciscoFireStation1', 'townSchoolForBoys']; for (const k of C6_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF churches-5 rows (churches-5.ts): church()/tower() specs, ported in geo/landmarks/sf_churches_5.hpp (firstChurchOfChristScientist is KIT_CHURCHES')
{ const C5_KEYS = ['thirdBaptistChurch', 'unity', 'christEpiscopalChurch', 'jonesMemorialUnitedMethodistChurch', 'fullGospelSanFranciscoChurch', 'missionaryTemple', 'sinaiMemorialChapel', 'loveChapelChurchOfGodInChrist', 'alTawheedMosque', 'koreanMethodistChurch', 'calvaryPresbyterianChurch', 'seventhDayAdventistJapaneseChurch', 'hamiltonMemorialChurchOfGodInChrist', 'sotoZenMissionSokoji']; for (const k of C5_KEYS) for (const fit of [{ hx: 10, hz: 17, height: 16 }, { hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF prominent rows (prominent.ts): the plain tower() rows, ported in geo/landmarks/sf_prominent.hpp (the ones with extra code follow in the same header)
{ const PR_KEYS = ['montgomeryGlassCube', 'gearyTower', 'pofaHall', 'cruiseTerminal27', 'cableCarBarn', 'warmingHut', 'stRegisTower', 'holidayInnTower', 'holidayInnPodium', 'somaGrand', 'isleHouse', 'oneMissionBay', 'symphonyTowers', 'jfkTowers', 'folsom230']; for (const k of PR_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF harrison-waterfront.ts rows (harrison-waterfront.ts): ported in geo/landmarks/sf_harrison_wf_rows.hpp
{ const HARRIS_KEYS = ['main365', 'mainBrickWarehouse']; const SB_L = [{ x: -10, z: -8 }, { x: 10, z: -8 }, { x: 10, z: 2 }, { x: 0, z: 2 }, { x: 0, z: 8 }, { x: -10, z: 8 }]; for (const k of HARRIS_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }, { hx: 10, hz: 8, height: 110, ring: SB_L }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF market-upper.ts rows (market-upper.ts): ported in geo/landmarks/sf_market_upper_rows.hpp
{ const MARKET_KEYS = ['mu_208345267', 'mu_252220171', 'mu_115433821']; const SB_L = [{ x: -10, z: -8 }, { x: 10, z: -8 }, { x: 10, z: 2 }, { x: 0, z: 2 }, { x: 0, z: 8 }, { x: -10, z: 8 }]; for (const k of MARKET_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }, { hx: 10, hz: 8, height: 110, ring: SB_L }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF districts/market-west.ts rows (districts/market-west.ts): ported in geo/landmarks/sf_market_west_rows.hpp
{ const MARKET_KEYS = ['oneSouthVanNess', 'market1455Podium', 'greenGlassTower']; const SB_L = [{ x: -10, z: -8 }, { x: 10, z: -8 }, { x: 10, z: 2 }, { x: 0, z: 2 }, { x: 0, z: 8 }, { x: -10, z: 8 }]; for (const k of MARKET_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }, { hx: 10, hz: 8, height: 110, ring: SB_L }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF embarcadero-south.ts rows (embarcadero-south.ts): ported in geo/landmarks/sf_embarcadero_south_rows.hpp
{ const EMBARC_KEYS = ['infinityTower', 'twoOOneSpear', 'hillsPlazaTower', 'baysidePlaza']; const SB_L = [{ x: -10, z: -8 }, { x: 10, z: -8 }, { x: 10, z: 2 }, { x: 0, z: 2 }, { x: 0, z: 8 }, { x: -10, z: 8 }]; for (const k of EMBARC_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }, { hx: 10, hz: 8, height: 110, ring: SB_L }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF hospitals.ts rows (hospitals.ts): ported in geo/landmarks/sf_hospitals_rows.hpp
{ const HOSPIT_KEYS = ['daviesWard', 'sfghWard10', 'sfghWard20', 'sfghWard30', 'sfghWard40', 'sfghWard50', 'sfghBuilding1', 'sfghBuilding80']; const SB_L = [{ x: -10, z: -8 }, { x: 10, z: -8 }, { x: 10, z: 2 }, { x: 0, z: 2 }, { x: 0, z: 8 }, { x: -10, z: 8 }]; for (const k of HOSPIT_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }, { hx: 10, hz: 8, height: 110, ring: SB_L }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF districts/union-square.ts rows (districts/union-square.ts): ported in geo/landmarks/sf_union_square_rows.hpp
{ const UNION__KEYS = ['hotelNikko', 'kensingtonPark', 'medicoDental', 'donatello', 'hotelG', 'nativeSons', 'elkanGunst', 'sutterStocktonGarage', 'camptonPlace', 'marinesMemorial', 'iMagninGrant']; const SB_L = [{ x: -10, z: -8 }, { x: 10, z: -8 }, { x: 10, z: 2 }, { x: 0, z: 2 }, { x: 0, z: 8 }, { x: -10, z: 8 }]; for (const k of UNION__KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }, { hx: 10, hz: 8, height: 110, ring: SB_L }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF districts/union-square.ts custom builders (sfP20): ported in geo/landmarks/sf_union_square.hpp
{ const US_KEYS = ['westinStFrancis', 'westinTower', 'macys', 'fourFiftySutter', 'grandHyatt', 'marriottUnionSquare', 'beaconGrand', 'jwMarriott', 'chancellorHotel', 'saks', 'tiffany', 'appleUnionSquare', 'neimanMarcus', 'hallidieBuilding', 'gumps', 'hotelUnionSquare', 'macysMens', 'vcMorris', 'gearyTheater', 'gearyBillboardBlock', 'unionSquarePlaza']; const SB_L = [{ x: -10, z: -8 }, { x: 10, z: -8 }, { x: 10, z: 2 }, { x: 0, z: 2 }, { x: 0, z: 8 }, { x: -10, z: 8 }]; for (const k of US_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }, { hx: 10, hz: 8, height: 110, ring: SB_L }, { hx: 30, hz: 20, height: 60, ring: rr(30, 20) }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF districts/market-east.ts custom builders (sfP20): ported in geo/landmarks/sf_market_east.hpp
{ const ME_KEYS = ['oneMaritimePlaza', 'crownZellerbach', 'bushPlazaPavilion', 'southernPacificBuilding', 'hyattRegency', 'hobartBuilding', 'oneSansomeHall', 'heinemanBuilding', 'plazaKiosk']; const SB_L = [{ x: -10, z: -8 }, { x: 10, z: -8 }, { x: 10, z: 2 }, { x: 0, z: 2 }, { x: 0, z: 8 }, { x: -10, z: 8 }]; for (const k of ME_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }, { hx: 10, hz: 8, height: 110, ring: SB_L }, { hx: 30, hz: 12, height: 80, ring: rr(30, 12) }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF pier39-style.ts pier39FlyerKiosk (sfP20): ported in geo/landmarks/sf_pier39_style.hpp
for (const fit of [{ hx: 3, hz: 2, height: 3 }, { hx: 1.5, hz: 1.2, height: 3 }, { hx: 3, hz: 2, height: 3, grade: 1.5 }]) lm('pier39FlyerKiosk', SF_BUILDERS['pier39FlyerKiosk'], fit)
// ---- SF pier39-style.ts the style buildings and galleries (sfP21): geo/landmarks/sf_pier39_style_parts.hpp. Each building also gets a
// ring whose edge lengths are its P39_EDGES row (a cyclic polygon), so the edge kinds, galleries and features are exercised.
{ const p39Ring = (Ls: number[]): { x: number; z: number }[] => {
    const big = Math.max(...Ls), others = Ls.reduce((a, b) => a + b, 0) - big, ang = (L: number, R: number) => 2 * Math.asin(Math.min(1, L / (2 * R)))
    const f = (R: number) => Ls.reduce((a, L) => a + ang(L, R), 0) - 2 * Math.PI
    const outside = f(big / 2) < 0, g = (R: number) => Ls.reduce((a, L) => a + ang(L, R), 0) - 2 * ang(big, R)
    let lo = big / 2, hi = big + others
    for (let k = 0; k < 200; k++) { const m = (lo + hi) / 2; if (outside ? g(m) < 0 : f(m) > 0) lo = m; else hi = m }
    const R = (lo + hi) / 2, bi = Ls.indexOf(big)
    let phi = 0; const pts = Ls.map((L, i) => { const p = { x: R * Math.cos(phi), z: R * Math.sin(phi) }; phi += outside && i === bi ? -ang(L, R) : ang(L, R); return p })
    const xs = pts.map((p) => p.x), zs = pts.map((p) => p.z), cx = (Math.min(...xs) + Math.max(...xs)) / 2, cz = (Math.min(...zs) + Math.max(...zs)) / 2
    return pts.map((p) => ({ x: p.x - cx, z: p.z - cz }))
  }
  const P39_IDS: [string, number][] = [['pier39A', 466623895], ['pier39AtmBooth', 466623896], ['pier39FogHarbor', 128240149], ['pier39B', 128240115], ['pier39C', 128240130], ['pier39D', 128240133], ['pier39E', 128240139], ['pier39F', 128240107], ['pier39G', 128240116], ['pier39H', 128240142], ['pier39I', 128240126], ['pier39J', 128240148], ['pier39K', 128240134], ['pier39L', 128240131], ['pier39M', 128240119], ['pier39N', 128240135], ['pier39O', 128240136], ['pier39P', 128240146], ['pier39Q', 288396171]]
  for (const [k, id] of P39_IDS) {
    const ring = p39Ring(P39_EDGES[id].e.map(([L]) => L)), hx = Math.max(...ring.map((p) => Math.abs(p.x))), hz = Math.max(...ring.map((p) => Math.abs(p.z)))
    for (const fit of [{ hx, hz, height: 12, ring }, frameFit({ hx, hz, height: 12, ring, gk: [1.2, 0.01, -0.02] }), frameFit({ hx, hz, height: 9, ring, gk: [-0.8, 0.02, 0.01] }), { hx: 8, hz: 5, height: 5 }, { hx: 14, hz: 8, height: 9, grade: 0.5, ring: [{ x: -14, z: -8 }, { x: 14, z: -8 }, { x: 14, z: 0 }, { x: 4, z: 0 }, { x: 4, z: 8 }, { x: -14, z: 8 }] }]) lm(k, SF_BUILDERS[k], fit)
  }
  for (const k of ['pier39GalleriesSouth', 'pier39GalleriesMiddle', 'pier39GalleriesNorth']) for (const fit of [{ hx: 60, hz: 150, height: 10 }, frameFit({ hx: 60, hz: 150, height: 10, gk: [0.3, 0.002, -0.001] })]) lm(k, SF_BUILDERS[k], fit)
}
// ---- SF downtown-t4 rows (downtown-t4.ts): ported in geo/landmarks/sf_downtown_t4.hpp
{ const DOWNTO_KEYS = ['t4b1_156123224', 't4b2_192328858', 't4b4_71504442', 't4b5_35176131', 't4b7_80296753', 't4b9_93817371', 't4b10_1258806534', 't4b12_35111958', 't4b13_80296729', 't4b14_333827281', 't4b17_148551352', 't4b19_35115837', 't4b19_397182870', 't4b20_32864968', 't4b21_25759090', 't4b22_256477871', 't4b23_288716386', 't4b24_112774492', 't4b25_192307107', 't4b27_617990577', 't4b28_148551351', 't4b28_148551346', 't4b29_112758588', 't4b30_1487160484', 't4b30_12734194', 't4b31Howard120', 't4b32Mosso', 't4b33Courtyard761', 't4b33Post747', 't4b33Alcazar', 't4b34SaintFrancisTower', 't4b35Harrison1', 't4b36_35174714', 't4b36_173237459', 't4b37_474341709', 't4b37_135174116', 't4b38_256720468', 't4b39_79377152', 't4b39_79377194', 't4b40_112864753', 't4b41_149757921', 't4b42_113347426', 't4b42_113347425', 't4b43_32947670', 't4b44_260140485', 't4b44_1258857968', 't4b46_3492934', 't4b47_132125160', 't4b48_15336268', 't4b49_71739089', 't4b50_33571523', 't4b51_93817363', 't4b52_243356609', 't4b53_173886663', 't4b54_123646088', 't4b55_33617520', 't4b55_941560578', 't4b55_147689078', 't4b56_35536720', 't4b57_80296763', 't4b58_260155572', 't4b59_288648571', 't4b60_260142631', 't4b61_32947055', 't4b63_25759093', 't4b64_939460954', 't4b65_1389915136', 't4b66_114709400', 't4b67_35024381', 't4b68_19306631', 't4b69_288532297', 't4b71_56723860', 't4b72_288647982', 't4b73_421816058', 't4b74_256499427', 't4b75_147508936', 't4b76_256072725', 't4b77_135174117', 't4b78_288487237', 't4b79_93817372', 't4b80_256047252', 't4b81_172250614', 't4b82_151980105', 't4b83_135174114', 't4b84_1059931715', 't4b85_346093777', 't4b86_260155577', 't4b87_112927453', 't4b88_192883910', 't4b89_259925713', 't4b90_114709401', 't4b91_35024386', 't4b92_79377213', 't4b93_159280391', 't4b94_129176911', 't4b94_148547440', 't4b96_149930902', 't4b97_80296754', 't4b98_112774496', 't4b100_260517113', 't4b101_260519112', 't4b102_112775864', 't4b102_113103851', 't4b103_260323193', 't4b104_403167643', 't4b105_35176282', 't4b106_147689076', 't4b107_260126021', 't4b108_35536855', 't4b109_113103848', 't4b111_24335195', 't4b112_179746912', 't4b113_288481830', 't4b114_172111600', 't4b115_197354892', 't4b116_1258513962', 't4b117_206621049', 't4b118_129176905', 't4b119_131297949', 't4b120_80296706', 't4b121_112927451', 't4b122_113103850', 't4b123_114709398', 't4b124_151979683', 't4b125_35024322', 't4b126_35536670', 't4b127_259974367', 't4b128_258127164', 't4b129_79377160', 't4b130_48995284', 't4b131_256733832', 't4b132_32947691', 't4b133_129176908', 't4b134_112759870', 't4b134_112758589', 't4b135_260517123', 't4b137_104627922', 't4b138_165846556', 't4b139_259990935', 't4b140_260129390']; const SB_L = [{ x: -10, z: -8 }, { x: 10, z: -8 }, { x: 10, z: 2 }, { x: 0, z: 2 }, { x: 0, z: 8 }, { x: -10, z: 8 }]; for (const k of DOWNTO_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }, { hx: 10, hz: 8, height: 110, ring: SB_L }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF Foundry Square and Agriculture Building (foundry.ts, ag-building.ts): ported in geo/landmarks/sf_foundry_ag.hpp
{ const FA_KEYS = ['foundrySquareI', 'foundrySquareII', 'foundrySquareIII', 'foundrySquareIV', 'agricultureBuilding']; for (const k of FA_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF towers with extras (fremont181.ts, mission-towers.ts, first-plaza.ts): ported in geo/landmarks/sf_towers_extra.hpp
{ const TE_KEYS = ['fremont181', 'fiveFiveFiveMission', 'fiveThreeFiveMission', 'oneHundredFirstPlaza', 'oneHundredFirstPodium']; for (const k of TE_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF small b4 rows (shell-building, dogpatch-corner, womens-building, cal-academy, scratch-2, stevenson-place): ported in geo/landmarks/sf_small_b4.hpp
{ const SB_KEYS = ['shellBuildingTower', 'shellBuildingWing', 'parkingGarage', 'dogpatchCopperColumns', 'dogpatchCopperBoxes', 'dogpatchGrey', 'womensBuilding', 'californiaAcademyOfSciences', 'waltDisneyFamilyMuseum', 'e12_stevensonPlace_149840694']; const SB_L = [{ x: -10, z: -8 }, { x: 10, z: -8 }, { x: 10, z: 2 }, { x: 0, z: 2 }, { x: 0, z: 8 }, { x: -10, z: 8 }]; for (const k of SB_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }, { hx: 10, hz: 8, height: 110, ring: SB_L }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF Pier 39 (pier39.ts): ported in geo/landmarks/sf_pier39.hpp (signs are no-ops; Fit.bare cannot be carried by an lm() fit)
{ const P9_KEYS = ['pier39Shop', 'fishAlleyShed', 'mirrorMazeSign', 'pier39StreetBridge']; for (const k of P9_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }, { hx: 3, hz: 5, height: 4 }, { hx: 14, hz: 8, height: 8, ring: [{ x: -14, z: -8 }, { x: 14, z: -8 }, { x: 14, z: 0 }, { x: 4, z: 0 }, { x: 4, z: 8 }, { x: -14, z: 8 }] }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF wharf-shops.ts (sfW20): ported in geo/landmarks/sf_wharf_shops.hpp (signs are no-ops)
{ const WS_KEYS = ['jeffersonAttractions', 'aliotosPlaza', 'lagoonOverlook', 'jeffersonInNOut', 'redWhiteBooth', 'scomas', 'memorialChapel', 'grotto9', 'capurros', 'jefferson490', 'aliotoLazio', 'taylorCorner', 'franciscanCrab', 'chowderHut', 'buenaVista', 'castagnolas', 'longshoremensHall', 'cioppinos', 'wharfStore', 'wharfStoreWing', 'franksFisherman', 'generalStore', 'leaseShed', 'lousFishShack', 'shellfishShed', 'hardRockFront', 'pumpingStation2', 'dolphinClubBoathouse', 'southEndRowingClub', 'pretzelKiosk', 'klamathPropellers', 'pier45ShedA', 'pier45ShedB', 'pier45ShedD']; for (const k of WS_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 12, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 8 }, { hx: 20, hz: 7, height: 8, grade: 2.5, ring: rr(20, 7) }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF wharf-carnival.ts (sfW20): geo/landmarks/sf_wharf_carnival.hpp (not ported: pier39Footbridge, wharfMarina*; sfCarousel39's rotor mesh is not in the static mesh)
{ const WC_KEYS = ['boudinBakery', 'boudinSilo', 'crabStand', 'wharfSign', 'skystarWheel', 'pier39Gate', 'sfCarousel39', 'pier39Stage']; for (const k of WC_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 12, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 8 }, { hx: 20, hz: 7, height: 8, grade: 2.5, ring: [{ x: -20, z: -7 }, { x: 20, z: -7 }, { x: 20, z: 0 }, { x: 8, z: 0 }, { x: 8, z: 7 }, { x: -20, z: 7 }] }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF wharf-landside.ts (sfW20): geo/landmarks/sf_wharf_landside.hpp
{ const WL_KEYS = ['argonautHotel', 'anchorsLandingGarage', 'anchorCourtHotel', 'anchorCourtLife', 'canneryNorth', 'canneryBeach', 'canneryCourt', 'jonesStrip', 'supremeCrab', 'taylorGalleries', 'taylorRow', 'hoodieStore', 'wharfInn', 'polloCampero', 'zephyrHotel', 'ripleys', 'anchorCourtWestA', 'anchorCourtWestB', 'anchorPassageA', 'anchorPassageB']; for (const k of WL_KEYS) for (const fit of [{ hx: 30, hz: 16, height: 12, ring: rr(30, 16) }, { hx: 14, hz: 22, height: 8 }, { hx: 26, hz: 12, height: 8, grade: 2.5, ring: [{ x: -26, z: -12 }, { x: 26, z: -12 }, { x: 26, z: 0 }, { x: 10, z: 0 }, { x: 10, z: 12 }, { x: -26, z: 12 }] }, { hx: 45, hz: 30, height: 14, ring: [{ x: -45, z: -30 }, { x: 45, z: -30 }, { x: 45, z: 30 }, { x: 5, z: 30 }, { x: 5, z: 4 }, { x: -20, z: 4 }, { x: -20, z: 30 }, { x: -45, z: 30 }] }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF market-fidi hand rows (market-fidi.ts): the six rows the generated tables could not say, ported in geo/landmarks/sf_market_fidi_rest.hpp
{ const MF_KEYS = ['unionTrustBank', 'market1017', 'firstNationalBankNorCal', 'market1000', 'market1201', 'jackson368BrownBrick']; const MF_L = [{ x: -10, z: -8 }, { x: 10, z: -8 }, { x: 10, z: 2 }, { x: 0, z: 2 }, { x: 0, z: 8 }, { x: -10, z: 8 }]; for (const k of MF_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }, { hx: 10, hz: 8, height: 30, ring: MF_L }, { hx: 12, hz: 9, height: 30, grade: 3, ring: rr(12, 9) }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF ring towers (ring-tower.ts): the shared ringTower() builder's 4 presets, ported in geo/landmarks/sf_ring_tower.hpp
{ const RT_KEYS = ['hiltonUnionSquare', 'parc55', 'millenniumTower', 'mosconeWest']; const RT_FITS = [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }]; for (const k of RT_KEYS) for (const fit of RT_FITS) lm(k, SF_BUILDERS[k], fit) }
// ---- SF speaker towers (speaker-towers.ts): the shared builders' 5 keys, ported in geo/landmarks/sf_speaker_towers.hpp
{ const ST_KEYS = ['speakerTowerEast', 'speakerTowerWest', 'potreroStack', 'ashburyTank', 'jonesStreetTank']; const ST_FITS = [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }]; for (const k of ST_KEYS) for (const fit of ST_FITS) lm(k, SF_BUILDERS[k], fit) }
// ---- SF BART plazas (bart-plazas.ts): the shared bartPlazaRound/bartPlazaLong builders' 4 keys, ported in geo/landmarks/sf_bart_plazas.hpp
{ const BP_KEYS = ['bartPlaza24thSW', 'bartPlaza24thNE', 'bartPlaza16thNE', 'bartPlaza16thSW']; const BP_FITS = [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }]; for (const k of BP_KEYS) for (const fit of BP_FITS) lm(k, SF_BUILDERS[k], fit) }
// ---- kit-demo classicalColumn rows (kit_classicalColumn_*): column.ts classicalColumn, ported in geo/landmarks/sf_classical_column.hpp
{ const CC_KEYS = ['kit_classicalColumn_tuscan', 'kit_classicalColumn_doric', 'kit_classicalColumn_ionic', 'kit_classicalColumn_corinthian']; for (const k of CC_KEYS) for (const fit of [{ hx: 10, hz: 17, height: 16 }, { hx: 8, hz: 14, height: 0 }]) lm(k, SF_BUILDERS[k], fit) }
// ---- SF placed-builder families (agent sfB6): ported in geo/landmarks/sf_b6.hpp (sf_art.hpp ...); one key list, extended per family
{ const SFB6_KEYS = ['heartLabyrinthine', 'heartButterflight', 'heartUnionSquare', 'heartMyHeart', 'heartOpen', 'heartRichmond', 'heartPanhandle', 'heartHaight', 'heartBronze', 'heartMetal', 'heartMigrant', 'heartWave', 'burnsPedestal', 'emmetPedestal', 'mckinnonPedestal', 'mcallisterPedestal', 'mariniPedestal', 'columbusPedestal', 'elCidPedestal', 'jeanneDarcPedestal', 'warfieldBuilding', 'warfieldAuditorium', 'goldenGateTheatre', 'hiberniaBank', 'hotelWhitcomb', 'vanNess100', 'market1455', 'market1145', 'singChong_Grant_California', 'singFat_Grant_California', 'grantSacramentoCorner', 'officersQuarters', 'officersQuartersNimitz', 'alcatrazWardensHouseRuin', 'alcatrazOfficersClubRuin', 'fontanaEast', 'fontanaWest', 'hooperOffices', 'hooperOfficesRear', 'ucsfPritzker', 'dogpatchSawtooth', 'dogpatchBronzeBoxes', 'genentechHall', 'byersHall', 'gladstoneInstitutes', 'dropboxOwens', 'sparkTent', 'sparkUmbrella', 'sparkTruck', 'sparkSocial', 'stagecoachGreens', 'smithCardiovascular', 'helenDiller', 'missionHall', 'rutterCenter', 'garage450South', 'pierShed', 'hooperShed', 'ucsfMissionBayHospital', 'ucsfMbCanopy', 'five88', 'mb360', 'thirdStreetGarage', 'owensGarage', 'owens1670Garage', 'hooperBridge', 'uiwShop']; const SB_L = [{ x: -10, z: -8 }, { x: 10, z: -8 }, { x: 10, z: 2 }, { x: 0, z: 2 }, { x: 0, z: 8 }, { x: -10, z: 8 }]; for (const k of SFB6_KEYS) for (const fit of [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 10, hz: 8, height: 110, ring: SB_L }]) lm(k, SF_BUILDERS[k], fit) }
// ---- sfS21 (sf_s21.hpp): art.ts / park-sights.ts / sf-memorials.ts / sf-modern-pieces.ts (ships, yerba-buena, first-harrison appended below)
{ const S21_KEYS = ['vaillancourtFountain', 'cupidsSpan', 'asawaMermaidFountain', 'redwoodParkBronzes', 'languageOfTheBirds', 'francisScottKeyCanopy', 'stevensonMemorial', 'bankersHeart', 'dandelionFountain', 'bisonPaddock', 'landsEndLabyrinth', 'bernalLabyrinth', 'graceLabyrinth', 'waveOrgan', 'portalsOfThePast', 'sutroParapet', 'tiledSteps', 'hiddenGardenSteps', 'ussSanFranciscoMemorial', 'westCoastMemorial', 'amundsenStele', 'veteransMemorial', 'koreanWarMemorial', 'circleOfFriends', 'vigilanteBell', 'mexicoLibertyBell', 'diSuveroPaxJerusalemme', 'stahlyFourSeasons', 'goldsworthyDrawnStone', 'goldsworthyWoodLine', 'hepworthPiercedMonolith', 'pepperIronColumns', 'zhanWangArtificialRock', 'balclutha', 'caThayer', 'eureka', 'hercules', 'alma', 'santaRosa', 'sfBelle', 'jeremiahOBrien', 'yerbaBuenaGardens', 'mlkWaterfall', 'mosconeNorth', 'mosconeSkybridge', 'mosconeSouthDeck', 'mosconeOpenBridge', 'sailorsUnionPacific', 'oneRinconSouth', 'oneRinconNorth', 'oneRinconPodium', 'moderaRinconHill', 'harrison511']; const S21_FITS = [{ hx: 20, hz: 14, height: 10 }, { hx: 9, hz: 6, height: 6 }, frameFit({ hx: 30, hz: 20, height: 12, gk: [0.9, 0.02, -0.01] })]; for (const k of S21_KEYS) for (const fit of S21_FITS) lm(k, SF_BUILDERS[k], fit) }
// ---- flower gardens (flower-gardens.ts gardenBuilder rows): SF keys via SF_BUILDERS, Paris batch6 keys via PARIS_FLOWER_GARDENS; ported in geo/landmarks/sf_flower_gardens.hpp
{ const FG_FITS = [{ hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 40, hz: 14, height: 14 }]; for (const k of ['ggpRoseGarden', 'ggpTulipGarden']) for (const fit of FG_FITS) lm(k, SF_BUILDERS[k], fit); for (const k of ['roseraieBercy', 'roseraieBrassens', 'roseraieMontsouris', 'roseraiePuteaux', 'roseraieSuresnes', 'irisVincennesNorth', 'irisVincennesSouth']) for (const fit of FG_FITS) lm(k, PARIS_FLOWER_GARDENS[k], fit) }
{ const PR = JSON.parse(readFileSync('runtime/golden/paris-tower-rows.json', 'utf8')) as { fits: any[]; rows: { key: string }[] }; for (const r of PR.rows) for (const fit of PR.fits) lm(r.key, PROCEDURAL[r.key] as any, fit) }  // Paris tower rows (runtime/data/landmarks/paris-towers.json)
{ const DR = JSON.parse(readFileSync('runtime/golden/paris-d3-rows.json', 'utf8')) as { fits: any[]; rows: { key: string }[] }; for (const r of DR.rows) for (const fit of DR.fits) lm(r.key, PROCEDURAL[r.key] as any, fit) }  // La Defense defense3 rows (runtime/data/landmarks/la-defense.json)

// ---- placement: entry + footprint -> Placement; MIRROR of placeSteps (landmarks.ts:1572-1672) ----
const terrain = (x: number, z: number): number => 4 + 0.03 * x - 0.02 * z + 1.5 * Math.sin(x * 0.05) + 0.8 * Math.cos(z * 0.07)
interface Entry { front?: number; exactFront?: boolean; rotateDeg?: number; size?: [number, number]; height?: number; offset?: number[]; scale?: number; inset?: number; baseY?: number; bare?: number[] }
interface PIn { ring?: { x: number; z: number }[]; isUnion?: boolean; buildingHeight?: number; holes?: { x: number; z: number }[][]; pointX?: number; pointZ?: number; atPoint?: boolean }
function place(e: Entry, inp: PIn) {
  const height = e.height ?? inp.buildingHeight ?? 30
  let cx = 0, cz = 0
  let rotation = ((e.rotateDeg ?? 0) * Math.PI) / 180
  let fit: any = { hx: (e.size?.[0] ?? 20) / 2, hz: (e.size?.[1] ?? 20) / 2, height }
  let ring: { x: number; z: number }[] | null = null
  if (inp.ring && !inp.atPoint) {
    ring = inp.ring
    if (typeof e.front === 'number') {
      const f = e.exactFront ? L.fitFront(ring, e.front) : L.fitSnug(ring, e.front)
      cx = f.cx; cz = f.cz; rotation = f.rotation
      fit = { hx: f.hx, hz: f.hz, height, ring: L.inFrame(ring, f.cx, f.cz, rotation) }
    } else {
      const f = inp.isUnion ? L.fitMinArea(ring, height) : L.fitTo(ring, height)
      cx = f.cx; cz = f.cz; fit = f.fit
      if (e.rotateDeg === undefined) rotation = f.rotation
      fit.ring = L.inFrame(ring, f.cx, f.cz, rotation)
    }
  } else {
    cx = inp.pointX ?? 0; cz = inp.pointZ ?? 0
    if (typeof e.front === 'number') rotation = ((e.front + 180) * Math.PI) / 180
  }
  if (inp.holes?.length && !inp.isUnion) fit.holes = inp.holes.map((h) => L.inFrame(h, cx, cz, rotation))
  const [ox, oy, oz] = e.offset ?? [0, 0, 0]
  const under = ring ?? L.rectRing(cx, cz, fit.hx, fit.hz, rotation)
  const y = e.baseY !== undefined ? e.baseY + oy : Math.min(...under.map((q: any) => terrain(q.x, q.z)), terrain(cx, cz)) - 0.5 + oy
  fit.grade = terrain(cx - fit.hz * Math.sin(rotation), cz - fit.hz * Math.cos(rotation)) - y
  fit.groundAt = (lx: number, lz: number): number => terrain(cx + lx * Math.cos(rotation) + lz * Math.sin(rotation), cz - lx * Math.sin(rotation) + lz * Math.cos(rotation)) - y
  fit.baseY = y
  fit.toLocal = (wx: number, wz: number) => { const dx = wx - cx - ox, dz = wz - cz - oz; return { x: dx * Math.cos(rotation) - dz * Math.sin(rotation), z: dx * Math.sin(rotation) + dz * Math.cos(rotation) } }
  if (e.bare?.length) fit.bare = e.bare.map((b) => {
    const wx = Math.sin((b * Math.PI) / 180), wz = Math.cos((b * Math.PI) / 180)
    return { x: wx * Math.cos(rotation) - wz * Math.sin(rotation), z: wx * Math.sin(rotation) + wz * Math.cos(rotation) }
  })
  const built = e.inset === 0 ? fit : e.inset ? { ...fit, hx: fit.hx - e.inset, hz: fit.hz - e.inset, ring: fit.ring ? L.inward(fit.ring, e.inset) : undefined }
    : ring && !inp.atPoint && fit.ring ? { ...fit, hx: fit.hx - 0.05, hz: fit.hz - 0.05, ring: L.shrink(fit.ring) } : fit
  return { cx, cz, rotation, y, ox, oy, oz, scale: e.scale ?? 1, fit, built, under }
}
const strip = (f: any) => ({ hx: f.hx, hz: f.hz, height: f.height, ring: f.ring ?? null, holes: f.holes ?? null, grade: f.grade ?? null, baseY: f.baseY ?? null, bare: f.bare ?? null })
const PROBES: [number, number][] = [[0, 0], [3, -2], [-5.5, 4], [12, 12]]
const CASES: { name: string; e: Entry; i: PIn }[] = [
  { name: 'front-box', e: { front: 180 }, i: { ring: RINGS.boxRot, buildingHeight: 22 } },
  { name: 'front-snug-L', e: { front: 95 }, i: { ring: RINGS.LRot, buildingHeight: 35 } },
  { name: 'front-exact-L', e: { front: 95, exactFront: true, height: 18 }, i: { ring: RINGS.LRot, buildingHeight: 35 } },
  { name: 'round-snug', e: { front: 270 }, i: { ring: RINGS.round, buildingHeight: 15 } },
  { name: 'fitTo-bent', e: {}, i: { ring: RINGS.bent, buildingHeight: 25 } },
  { name: 'fitTo-rotateDeg', e: { rotateDeg: 33 }, i: { ring: RINGS.boxRot } },
  { name: 'union', e: {}, i: { ring: RINGS.LRot, isUnion: true, buildingHeight: 80 } },
  { name: 'holes', e: { front: 0, height: 20 }, i: { ring: RINGS.boxRot, holes: [rot([{ x: -1, z: -1 }, { x: 1, z: -1 }, { x: 1, z: 1 }, { x: -1, z: 1 }], 0.3, 300, -120)], buildingHeight: 30 } },
  { name: 'inset', e: { front: 180, inset: 0.4 }, i: { ring: RINGS.box, buildingHeight: 22 } },
  { name: 'inset-L', e: { front: 90, inset: 0.12 }, i: { ring: RINGS.LRot, buildingHeight: 22 } },
  { name: 'inset0', e: { front: 180, inset: 0 }, i: { ring: RINGS.box, buildingHeight: 22 } },
  { name: 'point', e: { front: 45, size: [18, 11], height: 26, offset: [2, 1.5, -3], scale: 1.25 }, i: { pointX: 100, pointZ: -60, atPoint: true } },
  { name: 'point-nofront', e: { size: [8, 6], rotateDeg: 15, baseY: 7, bare: [0, 90, 200] }, i: { pointX: -30, pointZ: 44, atPoint: true } },
  { name: 'ring-and-size', e: { front: 200, size: [30, 10], baseY: 2.5, offset: [0, 4, 0] }, i: { ring: RINGS.cw, pointX: 5, pointZ: 5, atPoint: true } },
  { name: 'cw-tri-bare', e: { bare: [0, 45, 135, 300], scale: 0.9 }, i: { ring: RINGS.tri, buildingHeight: 12 } },
]
for (const c of CASES) {
  const p = place(c.e, c.i)
  const m = new MeshBuilder()
  flamelHouse(m, p.built)                                   // a builder that reads built.hx/hz
  const mc = new MeshBuilder()
  coitTower(mc, p.built)
  const worldOf = (mb: MeshBuilder): number[] => {
    const w: number[] = []
    const cr = Math.cos(p.rotation), sr = Math.sin(p.rotation), sc = p.scale
    for (let i = 0; i < mb.positions.length; i += 3) {
      const px = mb.positions[i], pz = mb.positions[i + 2]
      w.push(p.cx + p.ox + (px * cr + pz * sr) * sc, p.y + mb.positions[i + 1] * sc, p.cz + p.oz + (-px * sr + pz * cr) * sc)
    }
    return w
  }
  emit({
    k: 'place', name: c.name, entry: c.e, in: c.i,
    out: { cx: p.cx, cz: p.cz, rotation: p.rotation, y: p.y, fit: strip(p.fit), built: strip(p.built), under: p.under },
    probes: PROBES.map(([x, z]) => ({ groundAt: p.fit.groundAt(x, z), toLocal: p.fit.toLocal(x + p.cx + p.ox, z + p.cz + p.oz) })),
    mesh: mesh(m), world: worldOf(m), meshCoit: mesh(mc), worldCoit: worldOf(mc), height: L.modelHeight(m),
  })
}
// villette.ts: folies + Grande Halle (lmW20)
for (const [k, fn] of Object.entries(FOLIES)) { lm(k, fn, { hx: 6, hz: 6, height: 11.5 }); if (k === 'folieL5' || k === 'folieN6' || k === 'folieP8') lm(k, fn, { hx: 8, hz: 8, height: 11.5, grade: 1.2 }) }
lm('grandeHalle', grandeHalle, { hx: 43, hz: 120, height: 19 })
lm('grandeHalle', grandeHalle, { hx: 20, hz: 60, height: 19, grade: 2.5 })
// worship.ts batch lmW20
lm('cathedraleSaintEtienne', cathedraleSaintEtienne, { hx: 12, hz: 22, height: 18, ring: rr(12, 22) })
lm('cathedraleSaintEtienne', cathedraleSaintEtienne, { hx: 9, hz: 9, height: 18, ring: [{ x: -9, z: -7 }, { x: 9, z: -7 }, { x: 9, z: 3 }, { x: 3, z: 3 }, { x: 3, z: 9 }, { x: -9, z: 9 }] })
lm('synagogueBuffault', synagogueBuffault, { hx: 9, hz: 16, height: 20, ring: rr(9, 16) })
lm('synagogueBuffault', synagogueBuffault, { hx: 9, hz: 9, height: 20, ring: [{ x: -9, z: -7 }, { x: 9, z: -7 }, { x: 9, z: 3 }, { x: 3, z: 3 }, { x: 3, z: 9 }, { x: -9, z: 9 }] })
lm('synagogueSainteIsaure', synagogueSainteIsaure, { hx: 12, hz: 14.3, height: 14.5, ring: rr(12, 14.3) })
lm('synagogueSainteIsaure', synagogueSainteIsaure, { hx: 9, hz: 9, height: 14.5, ring: [{ x: -9, z: -7 }, { x: 9, z: -7 }, { x: 9, z: 3 }, { x: 3, z: 3 }, { x: 3, z: 9 }, { x: -9, z: 9 }] })
lm('synagogueMichkenot', synagogueMichkenot, { hx: 5.35, hz: 12, height: 10, ring: rr(5.35, 12) })
lm('synagogueMichkenot', synagogueMichkenot, { hx: 9, hz: 9, height: 10, ring: [{ x: -9, z: -7 }, { x: 9, z: -7 }, { x: 9, z: 3 }, { x: 3, z: 3 }, { x: 3, z: 9 }, { x: -9, z: 9 }] })
lm('synagogueBelleville', synagogueBelleville, { hx: 9, hz: 10, height: 11, ring: rr(9, 10) })
lm('synagogueBelleville', synagogueBelleville, { hx: 9, hz: 9, height: 11, ring: [{ x: -9, z: -7 }, { x: 9, z: -7 }, { x: 9, z: 3 }, { x: 3, z: 3 }, { x: 3, z: 9 }, { x: -9, z: 9 }] })
lm('synagogueNeuilly', synagogueNeuilly, { hx: 10, hz: 14, height: 12, ring: rr(10, 14) })
lm('synagogueNeuilly', synagogueNeuilly, { hx: 9, hz: 9, height: 12, ring: [{ x: -9, z: -7 }, { x: 9, z: -7 }, { x: 9, z: 3 }, { x: 3, z: 3 }, { x: 3, z: 9 }, { x: -9, z: 9 }] })
lm('eglisesSaintsArchanges', eglisesSaintsArchanges, { hx: 9, hz: 16, height: 17, ring: rr(9, 16) })
lm('eglisesSaintsArchanges', eglisesSaintsArchanges, { hx: 9, hz: 9, height: 17, ring: [{ x: -9, z: -7 }, { x: 9, z: -7 }, { x: 9, z: 3 }, { x: 3, z: 3 }, { x: 3, z: 9 }, { x: -9, z: 9 }] })
lm('synagogueChasseloup', synagogueChasseloup, { hx: 9, hz: 16, height: 14, ring: rr(9, 16) })
lm('synagogueChasseloup', synagogueChasseloup, { hx: 9, hz: 9, height: 14, ring: [{ x: -9, z: -7 }, { x: 9, z: -7 }, { x: 9, z: 3 }, { x: 3, z: 3 }, { x: 3, z: 9 }, { x: -9, z: 9 }] })
lm('eglisesSaintSava', eglisesSaintSava, { hx: 12, hz: 16, height: 16, ring: rr(12, 16) })
lm('eglisesSaintSava', eglisesSaintSava, { hx: 9, hz: 9, height: 16, ring: [{ x: -9, z: -7 }, { x: 9, z: -7 }, { x: 9, z: 3 }, { x: 3, z: 3 }, { x: 3, z: 9 }, { x: -9, z: 9 }] })
lm('cathedraleArmenienne', cathedraleArmenienne, { hx: 12, hz: 9, height: 18, ring: rr(12, 9) })
lm('cathedraleArmenienne', cathedraleArmenienne, { hx: 9, hz: 9, height: 18, ring: [{ x: -9, z: -7 }, { x: 9, z: -7 }, { x: 9, z: 3 }, { x: 3, z: 3 }, { x: 3, z: 9 }, { x: -9, z: 9 }] })
// lmQ21: grands.ts (paris_grands.hpp)
import { printempsMain, printempsWest, galeriesHomme, galeriesMaison, printempsNorth, samaritaine, samaritaineRivoli } from '../../src/render/landmarks/paris/batch3/grands.ts'
for (const [k, f, hx, hz] of [['printempsMain', printempsMain, 46.2, 32.9], ['printempsWest', printempsWest, 42.2, 21.9], ['galeriesHomme', galeriesHomme, 30, 25], ['galeriesMaison', galeriesMaison, 28, 22], ['printempsNorth', printempsNorth, 12, 30], ['samaritaine', samaritaine, 47.1, 61.9], ['samaritaineRivoli', samaritaineRivoli, 35.5, 30.7]] as const) for (const fit of F3(hx, hz)) lm(k, f as any, fit)
// lmQ21: fronts.ts (paris_batch2_fronts.hpp)
import { tenonGate, trousseauGate, rothschildGate, debreGate, fochGate, carmesChurch } from '../../src/render/landmarks/paris/batch2/fronts.ts'
for (const [k, f, hx, hz] of [['tenonGate', tenonGate, 12, 4], ['trousseauGate', trousseauGate, 12, 4], ['rothschildGate', rothschildGate, 12, 4], ['debreGate', debreGate, 12, 4], ['fochGate', fochGate, 12, 4], ['carmesChurch', carmesChurch, 25.5, 14]] as const) { for (const fit of F3(hx, hz)) lm(k, f as any, fit); lm(k, f as any, { hx, hz, height: 20, grade: 1.7 }) }
// lmM20: hotels.ts, atlantique.ts, canal-saint-martin.ts, gardens.ts, artworks.ts
for (const fn of [museeCernuschi, museeCamondo, hotelBiron, maisonBalzac, vieRomantique, museeMoreau, museeBourdelle, museeZadkine, maisonLaRoche]) lm(fn.name, fn, { hx: 10, hz: 10, height: 15 })
const L_RING = [{ x: -40, z: -25 }, { x: 40, z: -25 }, { x: 40, z: 0 }, { x: 10, z: 0 }, { x: 10, z: 25 }, { x: -40, z: 25 }]
const L_HOLE = [[{ x: -30, z: -10 }, { x: -15, z: -10 }, { x: -15, z: 10 }, { x: -30, z: 10 }]]
const ATL_FITS = [
  frameFit({ hx: 40, hz: 25, height: 40, ring: L_RING, holes: L_HOLE, rot: 0.5, cx: 100, cz: -50 }),
  frameFit({ hx: 40, hz: 25, height: 90, ring: L_RING, rot: -0.9, cx: -960, cz: -2570 }),
  { hx: 40, hz: 25, height: 40, ring: L_RING, holes: L_HOLE }, { hx: 30, hz: 20, height: 12 }]
for (const [k, fn] of Object.entries({ atlantiqueTwinEast, atlantiqueTwinWest, sncfCampus, sncfCampusCourt, mercureDrum, bofillCatalogne, bofillCatalogneSouth, bofillCatalogneGlazed })) for (const fit of ATL_FITS) lm(k, fn, fit)
for (const fit of [frameFit({ hx: 60, hz: 15, height: 60, ring: rr(60, 15), rot: 0.4, cx: 10, cz: 20 }), frameFit({ hx: 60, hz: 15, height: 70, ring: rr(60, 15), rot: 2.6, cx: 10, cz: 20 }), { hx: 60, hz: 15, height: 60, ring: rr(60, 15) }]) lm('amundiVaugirard', amundiVaugirard, fit)
const CANAL_PASS: [string, Function, number, number][] = [['canalPasserelleBirkin', canalPasserelleBirkin, 2530, 1034], ['canalPasserelleSchneider', canalPasserelleSchneider, 2472, 1149], ['canalPasserelleRiva', canalPasserelleRiva, 2418, 1254], ['canalPasserelleArletty', canalPasserelleArletty, 2338, 1410], ['canalPasserelleMorgan', canalPasserelleMorgan, 2295, 1492], ['canalPasserelleVillette', canalPasserelleVillette, 2854, 2575]]
for (const [k, fn, cx, cz] of CANAL_PASS) { lm(k, fn as any, frameFit({ hx: 20, hz: 5, height: 8, rot: 0.7, cx, cz, gk: [1.5, 0.004, -0.003] })); lm(k, fn as any, { hx: 20, hz: 5, height: 8 }) }
const CANAL_QUAYS: [string, Function, number, number, number][] = [['canalQuaysMarais', canalQuaysMarais, 2400, 1250, 0.8], ['canalQuaysRecollets', canalQuaysRecollets, 2300, 1470, 5], ['canalQuaysCombat', canalQuaysCombat, 2560, 2010, 11]]
for (const [k, fn, cx, cz, g] of CANAL_QUAYS) { lm(k, fn as any, frameFit({ hx: 60, hz: 20, height: 8, rot: 0.3, cx, cz, baseY: 0, gk: [g, 0.002, -0.001] })); lm(k, fn as any, frameFit({ hx: 60, hz: 20, height: 8, rot: -0.5, cx, cz, baseY: 1.5, gk: [g + 3, -0.003, 0.002] })); lm(k, fn as any, { hx: 60, hz: 20, height: 8 }) }
for (const fn of [luxembourgBassin, tuileriesBassinRond, tuileriesOctogone, naumachie]) { lm(fn.name, fn, { hx: 30, hz: 30, height: 5 }); lm(fn.name, fn, frameFit({ hx: 30, hz: 30, height: 5, gk: [0.3, 0.004, -0.003] })) }
for (const fit of [{ hx: 6, hz: 6, height: 6 }, { hx: 3, hz: 9, height: 6 }, frameFit({ hx: 12, hz: 12, height: 6, gk: [0.2, 0.01, 0.01] })]) lm('luxembourgKiosque', luxembourgKiosque, fit)
for (const fit of [{ hx: 4, hz: 4, height: 5 }, { hx: 6, hz: 6.5, height: 5 }, frameFit({ hx: 9, hz: 2, height: 5, gk: [0.3, 0.02, -0.01] })]) lm('tuileriesKiosk', tuileriesKiosk, fit)
for (const fn of [charlieParker, vasque, chronos10, mindAccumulation, tierraDeMexico, rougemontEspaces, globeSymbolique]) lm(fn.name, fn, { hx: 3, hz: 2, height: 1 })
lm('vasqueFloat', vasqueFloat as any)
lm('tunisieBooks', tunisieBooks, { hx: 2.65, hz: 1.65, height: 2 })
lm('tunisieBooks', tunisieBooks, { hx: 4, hz: 2.2, height: 2 })
for (const fn of [spheradesWest, spheradesEast]) for (const fit of [{ hx: 2.9, hz: 2.6, height: 1 }, { hx: 0, hz: 0, height: 1 }]) lm(fn.name, fn, fit)
// worship.ts batch lmW21
const LR = [{ x: -9, z: -7 }, { x: 9, z: -7 }, { x: 9, z: 3 }, { x: 3, z: 3 }, { x: 3, z: 9 }, { x: -9, z: 9 }]
const W21: [string, any, number, number, number][] = [
  ['templeAntoiniste', templeAntoiniste, 6, 14, 10.2], ['templeAntoiniste17', templeAntoiniste17, 6, 12, 9.2], ['templeAntoiniste19', templeAntoiniste19, 8, 7, 9.0],
  ['egliseSaintSerge', egliseSaintSerge, 9, 16, 13], ['synagogueMjlf', synagogueMjlf, 14, 8, 15.4],
  ['synagogueLesPortesDeLaPaix', synagogueLesPortesDeLaPaix, 12, 8, 15.2], ['synagogueRashi', synagogueRashi, 6, 12, 15.8], ['synagogueMichkenotYaacov', synagogueMichkenotYaacov, 8, 10, 9.6],
  ['egliseArmenienneIssy', egliseArmenienneIssy, 9, 14, 12.8], ['egliseSaintNicolasBoulogne', egliseSaintNicolasBoulogne, 5, 11, 6.6], ['egliseSaintSeraphinSarov', egliseSaintSeraphinSarov, 4, 10, 4.9],
  ['chapelleHumanite', chapelleHumanite, 12, 8, 10.2], ['synagogueCopernic', synagogueCopernic, 12, 8, 19.5], ['theatreTourEiffel', theatreTourEiffel, 12, 9, 22], ['cremationPereLachaise', cremationPereLachaise, 14, 11, 31],
]
for (const [k, fn, hx, hz, h] of W21) { lm(k, fn, { hx, hz, height: h, ring: rrAt(hx, hz, 0.6, 3, -2) }); lm(k, fn, { hx, hz, height: h, ring: rrAt(hx, hz, 2.3, -1, 4) }); lm(k, fn, { hx, hz, height: h }); lm(k, fn, { hx, hz, height: h, ring: rr(hx, hz) }); lm(k, fn, { hx: 9, hz: 9, height: h, ring: LR }) }
// lmQ21: bois.ts (paris_batch4_bois.hpp; water side channel is a no-op in C++, so the TS water list is not compared)
import { grandeCascade, petiteCascade, chaletDesIles, kiosqueEmpereur, daumesnilTemple, tourAuxFigures, rothschildChateau, rothschildRocks } from '../../src/render/landmarks/paris/batch4/bois.ts'
for (const [k, f, hx, hz] of [['grandeCascade', grandeCascade, 17, 10], ['petiteCascade', petiteCascade, 8, 3], ['chaletDesIles', chaletDesIles, 11.5, 10.5], ['kiosqueEmpereur', kiosqueEmpereur, 4, 4], ['daumesnilTemple', daumesnilTemple, 9, 9], ['tourAuxFigures', tourAuxFigures, 4.5, 4.5], ['rothschildChateau', rothschildChateau, 28.5, 13], ['rothschildRocks', rothschildRocks, 8, 3]] as const) { for (const fit of F3(hx, hz)) lm(k, f as any, fit); lm(k, f as any, { hx, hz, height: 20, grade: 1.7 }) }
// lmQ21: quarter.ts (paris_minor_quarter.hpp)
import { ceinturePavilion, extensionDrums, bergeresCupolas, tourBoucry, aubervilliersWarehouse, aubervilliersShed, puteauxCemetery, valDeGraceCloitre } from '../../src/render/landmarks/paris/minor/quarter.ts'
for (const [k, f, hx, hz] of [['ceinturePavilion', ceinturePavilion, 24, 11], ['extensionDrums', extensionDrums, 30, 30], ['bergeresCupolas', bergeresCupolas, 30, 30], ['tourBoucry', tourBoucry, 14, 10], ['aubervilliersWarehouse', aubervilliersWarehouse, 60, 25], ['aubervilliersShed', aubervilliersShed, 200, 20], ['puteauxCemetery', puteauxCemetery, 40, 40], ['valDeGraceCloitre', valDeGraceCloitre, 31.8, 28]] as const) { for (const fit of F3(hx, hz)) lm(k, f as any, fit); lm(k, f as any, { hx, hz, height: 20, grade: 1.7 }) }
// lmQ21: figurativeWest.ts (paris_defense_figurative_west.hpp)
import * as figW from '../../src/render/landmarks/paris/defense-famous/works/figurativeWest.ts'
for (const k of ['defenseTindaro', 'defenseIkaria', 'defenseColosse', 'defenseQuatreTetes', 'defenseTelephone', 'defenseConnaissance', 'defenseBronzeVoyageur', 'defenseBeauTemps', 'defenseEnvol', 'defensePoire', 'defenseSerpent']) { for (const fit of F3(1.5, 1.2, 4)) lm(k, (figW as any)[k], fit); lm(k, (figW as any)[k], frameFit({ hx: 1.5, hz: 1.2, height: 4, grade: 1.7, gk: [2.4, 0.02, -0.01] })) }
// lmA22: audit/churches-c/d/e, boulogne, montmartre-sites (paris_lma22.hpp)
import * as chC from '../../src/render/landmarks/paris/audit/churches-c.ts'
import * as chD from '../../src/render/landmarks/paris/audit/churches-d.ts'
import * as chE from '../../src/render/landmarks/paris/audit/churches-e.ts'
import * as boul from '../../src/render/landmarks/paris/audit/boulogne.ts'
import * as mms from '../../src/render/landmarks/paris/audit/montmartre-sites.ts'
for (const [mod, keys] of [[chC, ['saintNicolasDuChardonnet', 'saintMedard', 'saintPierreDuGrosCaillou']], [chD, ['basiliqueSainteJeanneDArc', 'notreDameDAuteuil', 'saintOdile', 'chapelleNotreDameDeCompassion']], [chE, ['saintPierreDeMontrouge', 'saintGermainDeCharonne', 'saintAnneButteAuxCailles', 'saintMarguerite']], [boul, ['basiliqueNotreDameDeBoulogne', 'hotelDeVilleBoulogne', 'immeubleMolitor']], [mms, ['closMontmartre', 'museeDeMontmartre', 'bateauLavoir']]] as [any, string[]][]) for (const k of keys) for (const fit of F3(30, 25, 25)) lm(k, mod[k], fit)
// lmA22 (monuments): statues.ts, plaza-statues.ts, la-defense.ts, monument-bicyclette-ensevelie.ts (paris_lma22.hpp)
import * as mst from '../../src/render/landmarks/paris/monuments/statues.ts'
import * as mps from '../../src/render/landmarks/paris/monuments/plaza-statues.ts'
import * as mld from '../../src/render/landmarks/paris/monuments/la-defense.ts'
import * as mbe from '../../src/render/landmarks/paris/monuments/minor/monument-bicyclette-ensevelie.ts'
for (const [mod, keys] of [[mst, ['triompheRepublique', 'troneColumnSaintLouis', 'troneColumnPhilippeAuguste', 'lionDeBelfort']], [mps, ['statueLiberte', 'monumentMoncey', 'monumentPasteur', 'washingtonIena']], [mld, ['domeImax', 'araigneeRouge', 'lePouce']], [mbe, ['bicycletteSelle', 'bicyclettePedale', 'bicycletteGuidon', 'bicycletteRoue']]] as [any, string[]][]) for (const k of keys) for (const fit of F3(30, 25, 25)) lm(k, mod[k], fit)
for (const fit of [{ hx: 263.3, hz: 102.3, height: 30, gk: [0.5, 0.01, 0.02] }, { hx: 150, hz: 120, height: 30, gk: [1.5, -0.02, 0.015] }, { hx: 263.3, hz: 102.3, height: 30 }]) lm('quatreTemps', qt4, frameFit(fit))
for (const fit of F3(107.7, 93.9, 46)) lm('cnitVault', cnit4, fit)
// lmR21: racecourses, parks, roland-garros, extras, malletstevens, olympiades, rive-gauche, zoo (paris_lmr21.hpp)
import { longchampGrandstand, auteuilStand } from '../../src/render/landmarks/paris/venues/racecourses.ts'
import { sibylleTemple, chateauBagatelle, rotondeChartres, citroenGreenhouse } from '../../src/render/landmarks/paris/venues/parks.ts'
import { rgChatrier, rgLenglen, rgSimonneMathieu, rgCourts } from '../../src/render/landmarks/paris/venues/roland-garros.ts'
import { barriereEnfer, railPortal, roadPortal, fontaineGambetta, ecoleDeDroit } from '../../src/render/landmarks/paris/extras.ts'
import { quatreTemps as qt4 } from '../../src/render/landmarks/paris/defense-famous/quatreTemps.ts'
import { cnitVault as cnit4 } from '../../src/render/landmarks/paris/defense-famous/cnitVault.ts'
import { villaAllatini, villaDreyfus, hotelMartel, villaReifenberg, hotelMalletStevens } from '../../src/render/landmarks/paris/batch12/malletstevens.ts'
import { olympiadesDalle, olympiadesTower, olympiadesPale, olympiadesRust } from '../../src/render/landmarks/paris/batch3/olympiades.ts'
import { mk2Bibliotheque, lesFrigos, halleAuxFarines, ugcBercy, bercyVillageNorth, bercyVillageSouth } from '../../src/render/landmarks/paris/rivegauche/rive-gauche.ts'
import { fauverie, singerie, reptiles, vivarium, menagerieHouse } from '../../src/render/landmarks/paris/rivegauche/zoo.ts'
const R21GK = [[2.4, 0.02, -0.01], [0, 0, -0.4], [0, 0, -0.5], [0, 0, -1.5], [3, 0.1, 0.2]]
for (const [k, f, hx, hz, h] of [['longchampGrandstand', longchampGrandstand, 76, 15, 25], ['auteuilStandA', auteuilStand, 24, 8, 19], ['auteuilStandB', auteuilStand, 40, 10, 19], ['auteuilStandC', auteuilStand, 20, 6, 19], ['auteuilStandD', auteuilStand, 50, 12, 19],
  ['sibylleTemple', sibylleTemple, 3.2, 3.2, 10], ['chateauBagatelle', chateauBagatelle, 9.6, 9.3, 14], ['rotondeChartres', rotondeChartres, 7, 7, 20], ['citroenSerreNord', citroenGreenhouse, 20, 7, 18], ['citroenSerreSud', citroenGreenhouse, 14, 6, 18],
  ['rgChatrier', rgChatrier, 55, 55, 35], ['rgLenglen', rgLenglen, 40.6, 38.8, 25], ['rgSimonneMathieu', rgSimonneMathieu, 40.8, 33, 12], ['rgCourts', rgCourts, 30, 30, 6],
  ['barriereEnfer', barriereEnfer, 12, 12, 13], ['fontaineGambetta', fontaineGambetta, 10, 10, 5], ['ecoleDeDroit', ecoleDeDroit, 40.7, 26.9, 20],
  ['villaAllatini', villaAllatini, 8, 10, 10], ['villaDreyfus', villaDreyfus, 7, 12, 7], ['hotelMartel', hotelMartel, 6, 9, 10], ['villaReifenberg', villaReifenberg, 9, 11, 12], ['hotelMalletStevens', hotelMalletStevens, 8, 8, 13],
  ['olympiadesDalle', olympiadesDalle, 137, 160, 8], ['olympiadesTower', olympiadesTower, 18, 18, 104], ['olympiadesPale', olympiadesPale, 18, 18, 104], ['olympiadesRust', olympiadesRust, 18, 18, 104],
  ['mk2Bibliotheque', mk2Bibliotheque, 17.05, 49.7, 15], ['lesFrigos', lesFrigos, 29.1, 42.9, 25], ['halleAuxFarines', halleAuxFarines, 78.3, 16.2, 25], ['ugcBercy', ugcBercy, 35.4, 24.4, 24],
  ['bercyVillageNorth', bercyVillageNorth, 108.3, 17.1, 10], ['bercyVillageSouth', bercyVillageSouth, 98, 22.4, 10],
  ['fauverie', fauverie, 20.2, 24.6, 12], ['singerie', singerie, 14.4, 14.5, 11], ['reptiles', reptiles, 21.85, 18.9, 12], ['vivarium', vivarium, 13.8, 13.3, 8],
  ['menagerieHouse', menagerieHouse, 4, 5, 5], ['menagerieHouse', menagerieHouse, 12, 8, 9]] as const) {
  for (const fit of F3(hx, hz, h)) lm(k, f as any, fit)
  lm(k, f as any, { hx, hz, height: h, grade: 1.7 })
  lm(k, f as any, frameFit({ hx, hz, height: h, grade: 1.7, gk: R21GK[0] }))
  lm(k, f as any, frameFit({ hx, hz, height: h, grade: 1.7, gk: R21GK[1] }))
  lm(k, f as any, { hx, hz, height: h, ring: rrAt(hx, hz, 0.4, 2, -1) })
}
for (const [k, f] of [['railPortal', railPortal], ['roadPortal', roadPortal]] as const) for (const [hx, hz] of [[10, 4], [6, 3], [14, 5]]) {
  lm(k, f as any, { hx, hz, height: 9 })
  for (const gk of R21GK) lm(k, f as any, frameFit({ hx, hz, height: 9, grade: 1.7, gk }))
}
// lmG22: monuments/churches.ts + montmartre.ts over the rest of gothic.ts (paris_gothic.hpp, paris_monuments_churches_builders.hpp, paris_monuments_montmartre.hpp)
import * as mch from '../../src/render/landmarks/paris/monuments/churches.ts'
import * as mmm from '../../src/render/landmarks/paris/monuments/montmartre.ts'
for (const [k, f, hx, hz, h] of [['laTrinite', mch.laTrinite, 17.35, 46, 65], ['saintRoch', mch.saintRoch, 63.4, 19.55, 34], ['saintGermainAuxerrois', mch.saintGermainAuxerrois, 39.15, 20.3, 50], ['saintGermainDesPres', mch.saintGermainDesPres, 19.05, 52.1, 60], ['saintPierreMontmartre', mmm.saintPierreMontmartre, 15.55, 27.1, 26], ['moulinGalette', mmm.moulinGalette, 4.1, 4.1, 19], ['moulinRadet', mmm.moulinRadet, 2.8, 2.8, 14]] as const) {
  for (const fit of F3(hx, hz, h)) lm(k, f as any, fit)
}
// lmG22: the other gothic.ts users (paris_saint_severin/vincent_de_paul/sainte_clotilde/synagogue_victoire/saint_augustin/saint_etienne_du_mont/saint_gervais/saint_paul/batch5_churches.hpp)
import { saintSeverin as g22a } from '../../src/render/landmarks/paris/monuments/saint-severin.ts'
import { stVincentDePaulParis as g22b } from '../../src/render/landmarks/paris/monuments/saint-vincent-de-paul.ts'
import { sainteClotilde as g22c } from '../../src/render/landmarks/paris/monuments/sainte-clotilde.ts'
import { synagogueVictoire as g22d } from '../../src/render/landmarks/paris/monuments/synagogue-victoire.ts'
import { saintAugustin as g22e } from '../../src/render/landmarks/paris/monuments/saint-augustin.ts'
import { saintEtienneDuMont as g22f } from '../../src/render/landmarks/paris/monuments/saint-etienne-du-mont.ts'
import { saintGervais as g22g } from '../../src/render/landmarks/paris/saint-gervais.ts'
import { saintPaul as g22h } from '../../src/render/landmarks/paris/saint-paul.ts'
import { saintJulienPauvre as g22i, americanCathedral as g22j } from '../../src/render/landmarks/paris/batch5/churches.ts'
for (const [k, f, hx, hz, h] of [['saintSeverin', g22a, 19.45, 26.45, 45], ['stVincentDePaulParis', g22b, 18.1, 47.1, 45], ['sainteClotilde', g22c, 19.25, 46.7, 66], ['synagogueVictoire', g22d, 21.4, 30.75, 36], ['saintAugustin', g22e, 19.4, 47.55, 85], ['saintEtienneDuMont', g22f, 17.35, 38, 52], ['saintGervais', g22g, 17, 40, 40], ['saintPaul', g22h, 18, 45, 55], ['saintJulienPauvre', g22i, 8.6, 14.2, 18], ['americanCathedral', g22j, 21.5, 24.1, 85]] as const) {
  for (const fit of F3(hx, hz, h)) lm(k, f as any, fit)
}
// lmT3: Versailles minor/garden, Vincennes, Cite U (paris_lmt3.hpp)
import { versaillesBassinBacchus, versaillesBassinCeres, versaillesBassinFlore, versaillesBassinSaturne } from '../../src/render/landmarks/paris/versailles/minor/bassins-saisons.ts'
import { versaillesBassinApollon, versaillesBassinMiroir } from '../../src/render/landmarks/paris/versailles/minor/bassin-apollon.ts'
import { versaillesCentMarches, versaillesCentMarchesEst } from '../../src/render/landmarks/paris/versailles/cent-marches.ts'
const T3GK = [[2.4, 0.02, -0.01], [0, 0, -0.4], [1.5, -0.05, 0.03]]
for (const [k, f, hx, hz, h] of [['versaillesBassinBacchus', versaillesBassinBacchus, 10, 10, 3], ['versaillesBassinCeres', versaillesBassinCeres, 10, 10, 3], ['versaillesBassinFlore', versaillesBassinFlore, 8, 8, 3], ['versaillesBassinSaturne', versaillesBassinSaturne, 8, 8, 3],
  ['versaillesBassinApollon', versaillesBassinApollon, 40, 56, 5], ['versaillesBassinMiroir', versaillesBassinMiroir, 38, 44, 5],
  ['versaillesCentMarches', versaillesCentMarches, 28, 12, 13], ['versaillesCentMarchesEst', versaillesCentMarchesEst, 28, 12, 13]] as const) {
  for (const fit of F3(hx, hz, h)) lm(k, f as any, fit)
  lm(k, f as any, { hx, hz, height: h, grade: 1.7 })
  for (const gk of T3GK) lm(k, f as any, frameFit({ hx, hz, height: h, grade: 1.7, gk }))
}
// lmT2: SF churches (churches-1..4), libraries, castro-theatre, chinatown-gate, pickwick (runtime/geo/landmarks/sf_lmt2.hpp)
{ const T2_KEYS = ['churchForFellowshipOfAllPeople', 'saintsPeterAndPaul', 'oldSaintMarysCathedral', 'saintPatrickChurch', 'stMaryTheVirginEpiscopalChurch', 'saintJosephsArtsSociety', 'saintJohnsPresbyterian', 'starOfTheSea', 'way223211125Church', 'way277035386Church', 'way286297924Church', 'way260152155Church',
    'potreroBranchLibrary', 'missionBranchLibrary', 'noeValleyBranchLibrary', 'parkBranchLibrary', 'sunsetBranchLibrary', 'castroTheatre', 'vogueTheatre', 'curranTheatre', 'dragonGate', 'hydeTurnaround', 'hydeApproach', 'pickwickHotel', 'pickwickCourt', 'japantownYagura', 'nemaTower', 'nemaPodium', 'properHotel']
  for (const k of T2_KEYS) for (const fit of [{ hx: 10, hz: 17, height: 16 }, { hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 14, hz: 10, height: 40, ring: rrAt(14, 10, 0.4, 2, -1) }, frameFit({ hx: 10, hz: 17, height: 22, grade: 1.7, gk: [0.5, 0.01, 0.02] }), { hx: 14, hz: 12, height: 106, ring: rrAt(14, 12, 0.3, 1, 2) }, { hx: 22, hz: 10, height: 73, ring: rrAt(22, 10, -0.2, 0, 1) }, { hx: 22, hz: 10, height: 0, ring: rr(22, 10) }, { hx: 20, hz: 12, height: 30, ring: [{ x: -20, z: -12 }, { x: 20, z: -12 }, { x: 20, z: 12 }, { x: -6, z: 12 }, { x: -20, z: 4 }] }]) lm(k, SF_BUILDERS[k], fit) }
import { versaillesBainsApollon, versaillesEnceladeTreillage, versaillesLanterne } from '../../src/render/landmarks/paris/versailles/garden-structures.ts'
import { versaillesBelvedere, versaillesGrotteTrianon, versaillesTempleAmour } from '../../src/render/landmarks/paris/versailles/trianon-follies.ts'
import { versaillesPyramide, versaillesNymphes, versaillesAlleeEau, versaillesDragon } from '../../src/render/landmarks/paris/versailles/minor/north-axis.ts'
import { bassinDeLatone, bassinDesLezards } from '../../src/render/landmarks/paris/versailles/minor/bassin-latone.ts'
import { versaillesSalleDeBal } from '../../src/render/landmarks/paris/versailles/salle-de-bal.ts'
const t3oct = (r: number, k = 0) => Array.from({ length: 8 }, (_, i) => ({ x: Math.cos(i * Math.PI / 4 + k) * r, z: Math.sin(i * Math.PI / 4 + k) * r }))
const t3circ = (r: number, n = 32) => Array.from({ length: n }, (_, i) => ({ x: Math.cos(i / n * Math.PI * 2) * r * (1 + 0.04 * Math.sin(i * 3)), z: Math.sin(i / n * Math.PI * 2) * r }))
const T3U = [{ x: -27.3, z: -17.6 }, { x: -19.8, z: -19.1 }, { x: -12.7, z: 12.3 }, { x: 17.7, z: 4.8 }, { x: 10.5, z: -26.5 }, { x: 18.1, z: -28.4 }, { x: 25.6, z: 3.1 }, { x: 21.5, z: 3.8 }]
for (const [k, f, hx, hz, h] of [['versaillesBainsApollon', versaillesBainsApollon, 18, 15, 14], ['versaillesTempleAmour', versaillesTempleAmour, 8, 8, 12], ['versaillesBelvedere', versaillesBelvedere, 6, 6, 9], ['versaillesGrotteTrianon', versaillesGrotteTrianon, 10, 7, 8],
  ['versaillesPyramide', versaillesPyramide, 10, 10, 4], ['versaillesNymphes', versaillesNymphes, 8, 8, 4], ['versaillesAlleeEau', versaillesAlleeEau, 75, 40, 2], ['versaillesDragon', versaillesDragon, 20, 20, 3]] as const) {
  for (const fit of F3(hx, hz, h)) lm(k, f as any, fit)
  lm(k, f as any, { hx, hz, height: h, grade: 1.7 })
  for (const gk of T3GK) lm(k, f as any, frameFit({ hx, hz, height: h, grade: 1.7, gk }))
}
lm('versaillesEnceladeTreillage', versaillesEnceladeTreillage as any, { hx: 27, hz: 27, height: 6, grade: 1.2, ring: t3oct(27, 0.3), holes: [t3oct(22, 0.3)] })
lm('versaillesEnceladeTreillage', versaillesEnceladeTreillage as any, { hx: 27, hz: 27, height: 6, grade: 0.5, ring: t3oct(26) })
lm('versaillesEnceladeTreillage', versaillesEnceladeTreillage as any, { hx: 25, hz: 22, height: 6 })
lm('versaillesLanterne', versaillesLanterne as any, { hx: 27, hz: 28, height: 10, grade: 1, ring: T3U })
lm('versaillesLanterne', versaillesLanterne as any, { hx: 27, hz: 28, height: 10 })
lm('versaillesLanterne', versaillesLanterne as any, { hx: 15, hz: 12, height: 10, ring: rr(15, 12), holes: [rr(5, 4)] })
for (const [k, f, r0] of [['bassinDeLatone', bassinDeLatone, 17], ['bassinDesLezards', bassinDesLezards, 7.2]] as const) {
  lm(k, f as any, { hx: r0, hz: r0, height: 5, grade: 1.1, ring: t3circ(r0) })
  lm(k, f as any, { hx: r0, hz: r0, height: 5, grade: 0.4 })
  lm(k, f as any, { hx: r0, hz: r0, height: 5, ring: rrAt(r0, r0 * 0.8, 0.3, 1, 0) })
}
lm('versaillesSalleDeBal', versaillesSalleDeBal as any, { hx: 29.5, hz: 23.5, height: 8, grade: 1.3, ring: Array.from({ length: 40 }, (_, k) => ({ x: Math.cos(k / 40 * Math.PI * 2) * 29.5, z: Math.sin(k / 40 * Math.PI * 2) * 23.5 })) })
lm('versaillesSalleDeBal', versaillesSalleDeBal as any, { hx: 29.5, hz: 23.5, height: 8 })
lm('versaillesSalleDeBal', versaillesSalleDeBal as any, { hx: 30, hz: 24, height: 8, grade: 0.6, ring: rrAt(30, 24, 0.1, 0.5, -0.5) })
import { versaillesChateau } from '../../src/render/landmarks/paris/versailles/chateau.ts'
import { hippodromeVincennes } from '../../src/render/landmarks/paris/vincennes/hippodrome.ts'
import { pavillonFloral, espaceDelta } from '../../src/render/landmarks/paris/vincennes/floral.ts'
import { enceinteVincennes } from '../../src/render/landmarks/paris/vincennes/enceinte.ts'
import { porteChinoise, templeIndochinois, pavillonIndochine } from '../../src/render/landmarks/paris/vincennes/agronomie.ts'
for (const [k, f, hx, hz, h] of [['versaillesChateau', versaillesChateau, 211.5, 74.7, 33], ['hippodromeVincennes', hippodromeVincennes, 90, 25, 28], ['enceinteVincennes', enceinteVincennes, 90, 165, 40],
  ['porteChinoise', porteChinoise, 5, 2, 8], ['templeIndochinois', templeIndochinois, 6, 6, 7], ['pavillonIndochine', pavillonIndochine, 22, 7, 12]] as const) {
  for (const fit of F3(hx, hz, h)) lm(k, f as any, fit)
  lm(k, f as any, { hx, hz, height: h, grade: 1.7 })
  for (const gk of T3GK) lm(k, f as any, frameFit({ hx, hz, height: h, grade: 1.7, gk }))
}
for (const [k, f] of [['pavillonFloral', pavillonFloral], ['espaceDelta', espaceDelta]] as const) {
  lm(k, f as any, { hx: 12, hz: 10, height: 8 })
  lm(k, f as any, { hx: 12, hz: 10, height: 8, ring: t3oct(11, 0.2), grade: 1 })
  lm(k, f as any, { hx: 14, hz: 9, height: 8, ring: rrAt(14, 9, 0.5, 2, 1) })
  lm(k, f as any, { hx: 9, hz: 9, height: 8, ring: t3circ(9, 12) })
}
{ const T2P_KEYS = ['newConservatoryTheatre', 'californiaHall', 'tharpSchool']
  const NOTCH = [{ x: -20, z: -17 }, { x: 20, z: -17 }, { x: 20, z: 17 }, { x: 4, z: 17 }, { x: 4, z: 8 }, { x: -20, z: 8 }]
  for (const k of T2P_KEYS) for (const fit of [{ hx: 10, hz: 17, height: 16 }, { hx: 20, hz: 17, height: 36, ring: rr(20, 17) }, { hx: 8, hz: 14, height: 0 }, { hx: 20, hz: 17, height: 36, ring: NOTCH }, { hx: 24, hz: 12, height: 30, ring: rrAt(24, 12, 0.4, 2, -1) }, frameFit({ hx: 20, hz: 17, height: 30, ring: rr(20, 17), grade: 1.7, gk: [0.5, 0.01, 0.02] })]) lm(k, SF_BUILDERS[k], fit) }
// lmT2: mcallister (the ring is the real tower/wing outline, moved and turned so locate() finds it)
{ const MC = { tower: [[208.6, -1.7], [209.6, -8.1], [212.3, -24.3], [234.4, -20.8], [230.8, 2.0], [214.8, -0.6]], north: [[214.8, -0.6], [212.1, 18.1], [227.9, 20.6], [230.8, 2.0]], base: [[212.1, 18.1], [186.6, 14.1], [190.6, -11.3], [209.6, -8.1], [208.6, -1.7], [214.8, -0.6]], south: [[209.6, -8.1], [212.3, -24.3], [193.1, -27.3], [190.6, -11.3]] } as Record<string, number[][]>
  const mv = (pts: number[][], th: number, mirror: boolean) => pts.map(([x, z]) => { const zz = mirror ? -z : z; const cx = 210, cz = -8; const dx = x - cx, dz = zz - cz; return { x: 5 + dx * Math.cos(th) - dz * Math.sin(th), z: 7 + dx * Math.sin(th) + dz * Math.cos(th) } })
  for (const [part, k, th, mirror] of [['tower', 'mcallisterTower', 0, false], ['tower', 'mcallisterTower', 0.7, true], ['north', 'mcallisterWing', 0.3, false], ['south', 'mcallisterWing', 2.1, false], ['base', 'mcallisterWing', 0, true]] as const) {
    lm(k, SF_BUILDERS[k], { hx: 20, hz: 20, height: part === 'tower' ? 114 : 56, ring: mv(MC[part], th, mirror) })
  }
  lm('mcallisterTower', SF_BUILDERS.mcallisterTower, { hx: 20, hz: 20, height: 100, ring: rr(14, 12) }); lm('mcallisterWing', SF_BUILDERS.mcallisterWing, { hx: 20, hz: 12, height: 0, ring: rr(20, 12) }); lm('mcallisterWing', SF_BUILDERS.mcallisterWing, { hx: 8, hz: 14, height: 40 }) }
// lmT1: SF tower()/facade()/bankTemple() builders that draw more (runtime/geo/landmarks/sf_lmt1.hpp)
{ const T1_KEYS = ['academyOfArtLiberalArts_332374374', 'b4_bank_32947510', 'b5_civic_32863779', 'savingsUnionBank_32946683', 'cliffHouse_168942988', 'e14_ribbonTower_260318176', 'rinconAnnex', 'strandTheatre', 'b11_mileRocksLighthouse_847856761', 'b11_nobHillTheatre_256733821', 'b11_powerhouse_27996721', 'b3_substation_192883977', 'b4_residential_172886856', 'bimbos365Club', 'buchanan745', 'esplanadeMainStage', 'buddhistChurchOfSanFrancisco', 'ccsfChinatownNorthBeach', 'ccsfCivicCenter', 'clockTowerBuilding', 'clubFugazi', 'columbarium_273493901', 'contemporaryJewishMuseum', 'e9_ATT_430Bush', 'e9_WellsFargo', 'eightyEightKearny', 'emporiumWestfield', 'ghirardelliClockTower', 'gladTidingsChurch', 'greatStarTheater', 'hamiltonSquareBaptistChurch', 'holyTrinityOrthodoxCathedral', 'humboldtBankBuilding', 'mountZionBaptistChurch', 'oneMontgomeryStreet', 'operaPlazaCourtyard', 'presidioOfficersClub', 'randallMuseum_705309578', 'spreckelsTempleOfMusic', 'stJohnColtraneChurch', 'theIndependent', 'transbayTransitionStructure', 'ukrainianOrthodoxStMichael', 'ussPampanito', 'batteryChamberlin', 'batteryCrosby', 'batteryGodfrey']
  for (const k of T1_KEYS) for (const fit of [{ hx: 10, hz: 17, height: 16 }, { hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 14, hz: 10, height: 40, ring: rrAt(14, 10, 0.4, 2, -1) }, frameFit({ hx: 10, hz: 17, height: 22, grade: 1.7, gk: [0.5, 0.01, 0.02] }), { hx: 14, hz: 12, height: 106, ring: rrAt(14, 12, 0.3, 1, 2) }, { hx: 22, hz: 10, height: 73, ring: rrAt(22, 10, -0.2, 0, 1) }, { hx: 22, hz: 10, height: 0, ring: rr(22, 10) }, { hx: 20, hz: 12, height: 30, ring: [{ x: -20, z: -12 }, { x: 20, z: -12 }, { x: 20, z: 12 }, { x: -6, z: 12 }, { x: -20, z: 4 }] }]) lm(k, SF_BUILDERS[k], fit) }
// lmT3 (2): Vincennes chapelle, donjon, pavillons, pagode, kagyuDzong
import { chapelleVincennes } from '../../src/render/landmarks/paris/vincennes/chapelle.ts'
import { donjonVincennes } from '../../src/render/landmarks/paris/vincennes/donjon.ts'
import { pavillonsVincennes } from '../../src/render/landmarks/paris/vincennes/pavillons.ts'
import { kagyuDzong, pagodeVincennes } from '../../src/render/landmarks/paris/vincennes/pagode.ts'
for (const [k, f, hx, hz, h] of [['chapelleVincennes', chapelleVincennes, 20, 10, 40], ['donjonVincennes', donjonVincennes, 30, 25, 52], ['pavillonsVincennes', pavillonsVincennes, 90, 50, 29],
  ['pagodeVincennes', pagodeVincennes, 14, 14, 22], ['kagyuDzong', kagyuDzong, 8, 6, 11]] as const) {
  lm(k, f as any, { hx, hz, height: h })
  lm(k, f as any, { hx, hz, height: h, grade: 1.7 })
  for (const gk of T3GK) lm(k, f as any, frameFit({ hx, hz, height: h, grade: 1.7, gk }))
}
// lmT7: grandRocher (paris_vincennes_grand_rocher.hpp)
import { grandRocher } from '../../src/render/landmarks/paris/vincennes/grand-rocher.ts'
for (const fit of [{ hx: 40, hz: 45, height: 64 }, { hx: 40, hz: 45, height: 64, ring: rr(40, 45) }, { hx: 50, hz: 40, height: 60, ring: rrAt(50, 40, 0.5, 3, -2), grade: 1.2 }]) lm('grandRocher', grandRocher as any, fit)
lm('grandRocher', grandRocher as any, frameFit({ hx: 40, hz: 45, height: 64, grade: 1.7, gk: T3GK[0] }))
import { grandeSerre, grandeVoliere, belvedere } from '../../src/render/landmarks/paris/vincennes/zoo.ts'
for (const [k, f, hx, hz, h] of [['grandeSerre', grandeSerre, 30, 12, 17], ['grandeVoliere', grandeVoliere, 30, 30, 15], ['belvedere', belvedere, 25, 25, 14]] as const) {
  for (const fit of F3(hx, hz, h)) lm(k, f as any, fit)
  lm(k, f as any, { hx, hz, height: h, grade: 1.7 })
  lm(k, f as any, { hx, hz, height: h, ring: rrAt(hx, hz, 0.4, 3, -2), grade: 1.2 })
  for (const gk of T3GK) lm(k, f as any, frameFit({ hx, hz, height: h, grade: 1.7, gk }))
  lm(k, f as any, frameFit({ hx, hz, height: h, grade: 1.7, gk: T3GK[2], ring: rrAt(hx, hz, 0.4, 3, -2), cx: 5, cz: -3, rot: 0.5 }))
}
import { versaillesOrangerieParterre } from '../../src/render/landmarks/paris/versailles/orangerie-parterre.ts'
{ const [k, f, hx, hz, h] = ['versaillesOrangerieParterre', versaillesOrangerieParterre, 90, 80, 4] as const
  for (const fit of F3(hx, hz, h)) lm(k, f as any, fit)
  lm(k, f as any, { hx, hz, height: h, grade: 1.7 })
  lm(k, f as any, { hx, hz, height: h, ring: rrAt(hx, hz, 0.4, 3, -2), grade: 1.2 })
  for (const gk of T3GK) lm(k, f as any, frameFit({ hx, hz, height: h, grade: 1.7, gk }))
}
// lmT7: Cite U (paris_citeu_*.hpp)
import * as CU from '../../src/render/landmarks/paris/citeu/index.ts'
const CU_NOTCH = [{ x: -20, z: -17 }, { x: 20, z: -17 }, { x: 20, z: 17 }, { x: 4, z: 17 }, { x: 4, z: 8 }, { x: -20, z: 8 }]
const CU_FITS = (hx: number, hz: number, h: number): any[] => [{ hx, hz, height: h }, { hx, hz, height: h, grade: 1.7 }, { hx: hx * 0.8, hz: hz * 1.2, height: h, ring: rr(hx * 0.8, hz * 1.2), grade: 0.5 },
  { hx, hz, height: h, ring: rrAt(hx, hz, 0.4, 3, -2), grade: 1.2 }, { hx: 20, hz: 17, height: h, ring: CU_NOTCH, grade: 1 }, frameFit({ hx, hz, height: h, grade: 1.7, gk: T3GK[2] })]
const CITEU_KEYS7 = ['fondationDeutschMeurthe', 'fondationEmileLouise', 'pavillonPasteur', 'pavillonCurie', 'pavillonGreard', 'pavillonLiard', 'maisonTunisie', 'pavillonBourguiba', 'fondationMonaco', 'citeUEntrance', 'pavillonAppell',
  'collegeEspagne', 'fondationArgentine', 'fondationAvicenne', 'fondationDanoise', 'fondationHellenique', 'fondationVictorLyon', 'maisonEgypte', 'maisonCanada', 'maisonMaroc', 'maisonNorvege', 'maisonMexique', 'maisonHeine', 'maisonItalie', 'maisonCambodge', 'maisonCoree', 'maisonSuede', 'maisonPortugal', 'maisonJapon']
for (const k of CITEU_KEYS7) for (const fit of CU_FITS(14, 10, 20)) lm(k, (CU as any).PARIS_CITEU[k], fit)
// lmT11: remaining Cite U houses (paris_citeu_h..r.hpp)
const CITEU_KEYS11 = ['maisonAgroParisTech', 'maisonIndustriesAgricoles', 'maisonArtsMetiers', 'maisonArtsMetiersNouvelle', 'maisonInde', 'maisonLiban', 'maisonArmeniens',
  'maisonInternationale', 'maisonIleDeFrance', 'maisonProvincesFrance', 'pavillonAdministratif', 'collegeFrancoBritannique', 'fondationBiermansLapotre']
const CU_U = [{ x: -30, z: -10 }, { x: -12, z: -10 }, { x: -12, z: -2 }, { x: 12, z: -2 }, { x: 12, z: -10 }, { x: 30, z: -10 }, { x: 30, z: 10 }, { x: -30, z: 10 }]
for (const k of CITEU_KEYS11) {
  for (const fit of CU_FITS(14, 10, 20)) lm(k, (CU as any).PARIS_CITEU[k], fit)
  lm(k, (CU as any).PARIS_CITEU[k], { hx: 30, hz: 10, height: 20, ring: CU_U, grade: 0.8 })
  lm(k, (CU as any).PARIS_CITEU[k], { hx: 40, hz: 18, height: 25, ring: rr(40, 18), grade: 0 })
}
// lmT2: market-deco (furnitureMart, dolbyBuilding, missionSubstation)
{ const WIDE = [{ x: -35, z: -15 }, { x: 35, z: -15 }, { x: 35, z: 15 }, { x: -35, z: 15 }]
  const DSTEP = [{ x: -30, z: -20 }, { x: 30, z: -20 }, { x: 30, z: 20 }, { x: 8, z: 20 }, { x: 8, z: 4 }, { x: -30, z: 4 }]
  for (const [k, fits] of [['furnitureMart', [{ hx: 35, hz: 15, height: 41, ring: WIDE }, { hx: 22, hz: 14, height: 0, ring: rr(22, 14) }, { hx: 40, hz: 12, height: 38, ring: rrAt(40, 12, 0.5, 3, 1) }, { hx: 20, hz: 15, height: 41, ring: DSTEP.map((p) => ({ x: p.x * 0.7, z: p.z * 0.8 })) }]],
    ['dolbyBuilding', [{ hx: 30, hz: 20, height: 80, ring: rr(30, 20) }, { hx: 30, hz: 20, height: 80, ring: DSTEP }, { hx: 30, hz: 20, height: 0, ring: rrAt(30, 20, 0.6, 1, 2) }, { hx: 30, hz: 20, height: 75, ring: DSTEP.map((p) => ({ x: p.x * 0.6, z: p.z * 0.7 })) }]],
    ['missionSubstation', [{ hx: 20, hz: 12, height: 34, ring: rr(20, 12) }, { hx: 25, hz: 14, height: 0, ring: rrAt(25, 14, 0.3, 2, -1) }, { hx: 30, hz: 20, height: 30, ring: DSTEP }, { hx: 10, hz: 8, height: 0 }]]] as [string, any[]][]) for (const fit of fits) lm(k, SF_BUILDERS[k], fit) }
// lmT10: long-tail SF (sf_lmt10.hpp); keys live in runtime/golden/lmt10.ts
import { LT10_KEYS, ODD10 } from './lmt10.ts'
{
  const circ10 = (r: number, n = 24) => Array.from({ length: n }, (_, i) => ({ x: Math.cos(i / n * Math.PI * 2) * r * (1 + 0.03 * Math.sin(i * 3)), z: Math.sin(i / n * Math.PI * 2) * r }))
  const T10FITS: any[] = [{ hx: 10, hz: 17, height: 16 }, { hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 },
    { hx: 14, hz: 10, height: 40, ring: rrAt(14, 10, 0.4, 2, -1) }, frameFit({ hx: 10, hz: 17, height: 22, grade: 1.7, gk: [0.5, 0.01, 0.02] }),
    { hx: 22, hz: 10, height: 0, ring: rr(22, 10) }, { hx: 30, hz: 20, height: 55, ring: rrAt(30, 20, -0.6, 10, 5), grade: 1.2 },
    { hx: 20, hz: 20, height: 52, ring: circ10(20, 24) }, { hx: 26, hz: 12, height: 48, ring: [{ x: -26, z: -12 }, { x: 10, z: -12 }, { x: 22, z: -8 }, { x: 26, z: 0 }, { x: 22, z: 8 }, { x: 10, z: 12 }, { x: -26, z: 12 }, { x: -19, z: 8 }] }]
  for (const k of LT10_KEYS) for (const [i, fit] of T10FITS.entries()) { if (ODD10.has(k) && i >= 7) continue; lm(k, SF_BUILDERS[k], fit) }
}
// lmT6: long-tail Paris (paris_lmt6.hpp); the rows live in runtime/golden/lmt6.ts
import { LT6 } from './lmt6.ts'
{
  const rrot = (hx: number, hz: number, k: number, dx: number, dz: number) => rrAt(hx, hz, k, dx, dz)
  const circ = (r: number, n = 24) => Array.from({ length: n }, (_, i) => ({ x: Math.cos(i / n * Math.PI * 2) * r * (1 + 0.03 * Math.sin(i * 3)), z: Math.sin(i / n * Math.PI * 2) * r }))
  const T6FITS: any[] = [{ hx: 10, hz: 17, height: 16 }, { hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 },
    { hx: 14, hz: 10, height: 40, ring: rrot(14, 10, 0.4, 2, -1) }, frameFit({ hx: 10, hz: 17, height: 22, grade: 1.7, gk: [0.5, 0.01, 0.02] }),
    { hx: 22, hz: 10, height: 0, ring: rr(22, 10) }, { hx: 15, hz: 15, height: 20, ring: circ(15) }, { hx: 30, hz: 20, height: 30, ring: rrot(30, 20, -0.6, 10, 5), grade: 1.2 }]
  for (const k of Object.keys(LT6)) for (const fit of T6FITS) lm(k, LT6[k], fit)
}
// lmT4: minor fountains/monuments + carousels (paris_lmt4.hpp)
import { fontaineBaleineBleue } from '../../src/render/landmarks/paris/monuments/minor/fontaine-baleine-bleue.ts'
import { fontaineDiane } from '../../src/render/landmarks/paris/monuments/minor/fontaine-diane.ts'
import { colonneDaubenton } from '../../src/render/landmarks/paris/monuments/minor/colonne-daubenton.ts'
import { fontaineEmbacle } from '../../src/render/landmarks/paris/monuments/minor/fontaine-embacle.ts'
import { danseFontaineEmergente } from '../../src/render/landmarks/paris/monuments/minor/danse-fontaine-emergente.ts'
import { droitsDeLHomme } from '../../src/render/landmarks/paris/monuments/minor/droits-de-l-homme.ts'
import { fontaineArtsMetiers } from '../../src/render/landmarks/paris/monuments/minor/fontaine-arts-metiers.ts'
import { fontaineLouvois } from '../../src/render/landmarks/paris/monuments/minor/fontaine-louvois.ts'
import { fontaineAmbassadeurs } from '../../src/render/landmarks/paris/monuments/minor/fontaine-ambassadeurs.ts'
import { fontaineAvril } from '../../src/render/landmarks/paris/monuments/minor/fontaine-avril.ts'
import { fontaineBaqueIssy } from '../../src/render/landmarks/paris/monuments/minor/fontaine-baque-issy.ts'
import { fontaineBassinSoufflot } from '../../src/render/landmarks/paris/monuments/minor/fontaine-bassin-soufflot.ts'
import { bassinRondPalais, bassinOvalePalais } from '../../src/render/landmarks/paris/monuments/minor/fontaine-bassins-palais.ts'
import { fontaineChildebert } from '../../src/render/landmarks/paris/monuments/minor/fontaine-childebert.ts'
import { fontaineCirque } from '../../src/render/landmarks/paris/monuments/minor/fontaine-cirque.ts'
import { fontaineEphresienne } from '../../src/render/landmarks/paris/monuments/minor/fontaine-ephresienne.ts'
import { fontaineGaillon } from '../../src/render/landmarks/paris/monuments/minor/fontaine-gaillon.ts'
import { fontaineGrilleCoq } from '../../src/render/landmarks/paris/monuments/minor/fontaine-grille-coq.ts'
import { fontaineEugeneDelacroix } from '../../src/render/landmarks/paris/monuments/minor/fontaine-eugene-delacroix.ts'
import { fontaineMarcheCarmes } from '../../src/render/landmarks/paris/monuments/minor/fontaine-marche-carmes.ts'
import { fontaineMiroirEau } from '../../src/render/landmarks/paris/monuments/minor/fontaine-miroir-eau.ts'
import { fontainePastorale } from '../../src/render/landmarks/paris/monuments/minor/fontaine-pastorale.ts'
import { fontainePlaceFrancoisIer } from '../../src/render/landmarks/paris/monuments/minor/fontaine-place-francois-ier.ts'
import { fontainePolypores } from '../../src/render/landmarks/paris/monuments/minor/fontaine-polypores.ts'
import { fontainePuitsButteAuxCailles } from '../../src/render/landmarks/paris/monuments/minor/fontaine-puits-butte-aux-cailles.ts'
import { fontaineSaussure } from '../../src/render/landmarks/paris/monuments/minor/fontaine-saussure.ts'
import { fontaineSquareLamartine } from '../../src/render/landmarks/paris/monuments/minor/fontaine-square-lamartine.ts'
import { fontaineSquareTolstoi } from '../../src/render/landmarks/paris/monuments/minor/fontaine-square-tolstoi.ts'
import { fontaineLionsNubie } from '../../src/render/landmarks/paris/monuments/minor/fontaine-lions-nubie.ts'
import { fontaineDejean } from '../../src/render/landmarks/paris/monuments/minor/fontaine-dejean.ts'
import { fontaineGavarni } from '../../src/render/landmarks/paris/monuments/minor/fontaine-gavarni.ts'
import { fontaineGrenelle } from '../../src/render/landmarks/paris/monuments/minor/fontaine-grenelle.ts'
import { parisManege } from '../../src/render/landmarks/paris/carousels.ts'
const T4L = (hx: number, hz: number, height: number) => [{ hx, hz, height }, { hx: hx * 0.6, hz: hz * 1.3, height }, { hx: hx * 1.2, hz: hz * 0.8, height, ring: rr(hx * 1.2, hz * 0.8) }, { hx, hz, height, grade: 1.7 }, { hx: hx * 1.1, hz: hz * 0.9, height, grade: 0.4, ring: rrAt(hx, hz, 0.4, 2, -1) }]
for (const [k, f, hx, hz, h] of [['fontaineBaleineBleue', fontaineBaleineBleue, 5.95, 5.45, 2],
  ['fontaineDiane', fontaineDiane, 3.2, 3.2, 4],
  ['colonneDaubenton', colonneDaubenton, 1.2, 1.6, 6],
  ['fontaineEmbacle', fontaineEmbacle, 3.6, 2.4, 2],
  ['danseFontaineEmergente', danseFontaineEmergente, 15.8, 3.4, 3],
  ['droitsDeLHomme', droitsDeLHomme, 7.5, 7.5, 20],
  ['fontaineArtsMetiers', fontaineArtsMetiers, 11.5, 18, 4],
  ['fontaineLouvois', fontaineLouvois, 7.1, 7.1, 8],
  ['fontaineAmbassadeurs', fontaineAmbassadeurs, 3.2, 3.2, 3],
  ['fontaineAvril', fontaineAvril, 4.7, 4.7, 3],
  ['fontaineBaqueIssy', fontaineBaqueIssy, 4.2, 4.2, 4],
  ['fontaineBassinSoufflot', fontaineBassinSoufflot, 7.3, 7.3, 2],
  ['bassinRondPalais', bassinRondPalais, 4, 4, 3],
  ['bassinOvalePalais', bassinOvalePalais, 5.5, 4, 3],
  ['fontaineChildebert', fontaineChildebert, 1.4, 1.5, 4],
  ['fontaineCirque', fontaineCirque, 4.4, 4.4, 5],
  ['fontaineEphresienne', fontaineEphresienne, 1.8, 1.8, 5],
  ['fontaineGaillon', fontaineGaillon, 3, 2.25, 8],
  ['fontaineGrilleCoq', fontaineGrilleCoq, 3.2, 3.2, 3],
  ['fontaineEugeneDelacroix', fontaineEugeneDelacroix, 4.9, 2.6, 3],
  ['fontaineMarcheCarmes', fontaineMarcheCarmes, 1.5, 1.5, 3],
  ['fontaineMiroirEau', fontaineMiroirEau, 5.8, 5, 2],
  ['fontainePastorale', fontainePastorale, 1.9, 1.4, 4],
  ['fontainePlaceFrancoisIer', fontainePlaceFrancoisIer, 3, 3, 4],
  ['fontainePolypores', fontainePolypores, 5.6, 5.6, 5],
  ['fontainePuitsButteAuxCailles', fontainePuitsButteAuxCailles, 1.6, 1.2, 2],
  ['fontaineSaussure', fontaineSaussure, 8, 8, 2],
  ['fontaineSquareLamartine', fontaineSquareLamartine, 2.4, 1.8, 3],
  ['fontaineSquareTolstoi', fontaineSquareTolstoi, 3.5, 3.03, 2],
  ['fontaineLionsNubie', fontaineLionsNubie, 13, 13, 6],
  ['fontaineDejean', fontaineDejean, 1.6, 1.6, 4],
  ['fontaineGavarni', fontaineGavarni, 3.6, 3.6, 7],
  ['fontaineGrenelle', fontaineGrenelle, 1.7, 1.7, 5],
  ['parisManege', parisManege, 6, 6, 8],
  ['acclimCarrousel', parisManege, 5, 5, 8]] as const) for (const fit of T4L(hx, hz, h)) lm(k, f as any, fit)
// lmT8: long-tail minor monuments/equestrian/stations (runtime/golden/lmt8.ts, runtime/geo/landmarks/paris_lmt8.hpp); LT8 rows: [fn, hx, hz, height]
import { LT8 } from './lmt8.ts'
for (const k of Object.keys(LT8)) { const [f, hx, hz, h] = LT8[k]; for (const fit of T4L(hx, hz, h)) lm(k, f as any, fit) }
// lmT12: more long-tail Paris builders (runtime/golden/lmt12.ts, runtime/geo/landmarks/paris_lmt12.hpp)
import { LT12 } from './lmt12.ts'
for (const k of Object.keys(LT12)) { const [f, hx, hz, h] = LT12[k]; for (const fit of [...T4L(hx, hz, h), ...(k === 'murDesFederes' ? [frameFit({ hx, hz, height: h, gk: [0.6, 0.01, -0.02] }), frameFit({ hx: hx * 0.8, hz, height: h, gk: [-0.4, 0.02, 0.03] })] : [])]) lm(k, f as any, fit) }
// lmT12b: more long-tail Paris builders (runtime/golden/lmt12b.ts, runtime/geo/landmarks/paris_lmt12b.hpp)
import { LT12B, LT12B_D3 } from './lmt12b.ts'
for (const k of Object.keys(LT12B)) { const [f, hx, hz, h] = LT12B[k]; for (const fit of T4L(hx, hz, h)) lm(k, f as any, fit) }
{ const DR = JSON.parse(readFileSync('runtime/golden/paris-d3-rows.json', 'utf8')) as { fits: any[] }; for (const k of LT12B_D3) for (const fit of DR.fits) lm(k, PROCEDURAL[k] as any, fit) }
// lmT5: SF long-tail builders (strawberry-hill, fountains, gg-commons, pier39-fronts, thirty-otis, ybi-light, marina, monuments, sheds, art-institute, ccsf-mission; runtime/geo/landmarks/sf_lmt5.hpp)
{ const T5_KEYS = ['huntingtonFalls', 'goldenGatePavilion', 'goldenGateCarousel', 'tideGaugeHouse', 'yodaFountain', 'sanFranciscoMint', 'leviPlazaFountain', 'auroraFountain', 'ggCommonsHouse', 'ggCommonsGateway', 'ggCommonsPodiumDrumm', 'ggCommonsPodiumFront', 'fogHarborFront', 'playersBubbaFront', 'seaLionSign', 'seaLionViewing', 'thirtyOtis', 'bayViewTower', 'yerbaBuenaLofts', 'eightOctavia', 'ybiLightTower', 'ybiFogSignal', 'limePointLight', 'pointDiabloLight', 'marina', 'mooringField', 'plazaDeck', 'pioneerMonument', 'mckinleyMonument', 'goetheSchiller', 'figureOnPedestal', 'emptyPedestal', 'hangar640', 'fieldStation', 'konkoChurch', 'sfaiMain', 'sfaiAddition', 'ccsfMissionBartlett', 'ccsfMissionValencia', 'countyJailTwo', 'pitStopToilet', 'weillNeurosciences', 'marinaLibrary', 'concreteFootbridge', 'pointBonitaLighthouse', 'pointBonitaBridge', 'newMissionTheater', 'wiggleSharrows', 'balmyAlley', 'clarionAlley', 'masonicTemple', 'seaStacks', 'ghirardelliSign', 'fireboatStation', 'fortPoint', 'bankOfCalifornia', 'tunnelPortal', 'rampPortal', 'tiburonDepot', 'transbayBusRampBridge', 'hydeStreetPier', 'bocceLanes', 'sausalitoHouseboatDocks']
  const T5_L = [{ x: -10, z: -8 }, { x: 10, z: -8 }, { x: 10, z: 2 }, { x: 0, z: 2 }, { x: 0, z: 8 }, { x: -10, z: 8 }]
  for (const k of T5_KEYS) for (const fit of [{ hx: 10, hz: 17, height: 16 }, { hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 14, hz: 10, height: 45, ring: rrAt(14, 10, 0.4, 2, -1) }, frameFit({ hx: 10, hz: 17, height: 22, grade: 1.7, gk: [0.5, 0.01, 0.02] }), { hx: 10, hz: 8, height: 12, ring: T5_L, grade: 0.8 }, { hx: 40, hz: 36, height: 8, grade: 1.2 }]) lm(k, SF_BUILDERS[k], fit) }
// lmT5b: more SF long-tail builders (sutro-base, seward-slides ...; runtime/geo/landmarks/sf_lmt5_*.hpp), same fits as above
{ const T5B_KEYS = ['sutroBunker', 'sutroBunkerPanels', 'sewardSlides', 'mclarenLodge', 'stowLakeBoathouse', 'alcatrazLighthouse', 'alcatrazWaterTower', 'aquaticBleachers', 'missionHighSchool', 'notreDameSchool', 'millwrightCottage', 'stMarysCathedral', 'municipalPier', 'macangMonasteryFront', 'macangArtGallery', 'huaZangSi', 'kezarNorthStand', 'kezarSouthStand', 'kezarField', 'loneMountainMain', 'loneMountainGate', 'garfieldMonument', 'marriottMarquis_missionAt4th', 'carmeliteMonastery', 'galileoHigh']
  const T5_L = [{ x: -10, z: -8 }, { x: 10, z: -8 }, { x: 10, z: 2 }, { x: 0, z: 2 }, { x: 0, z: 8 }, { x: -10, z: 8 }]
  for (const k of T5B_KEYS) for (const fit of [{ hx: 10, hz: 17, height: 16 }, { hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 }, { hx: 14, hz: 10, height: 45, ring: rrAt(14, 10, 0.4, 2, -1) }, frameFit({ hx: 10, hz: 17, height: 22, grade: 1.7, gk: [0.5, 0.01, 0.02] }), { hx: 10, hz: 8, height: 12, ring: T5_L, grade: 0.8 }, { hx: 40, hz: 36, height: 8, grade: 1.2 }]) lm(k, SF_BUILDERS[k], fit) }// lmT15: the Paris termini and minor stations (runtime/golden/lmt15.ts, runtime/geo/landmarks/paris_lmt15.hpp)
import { LT15 } from './lmt15.ts'
{
  const NORD_U = [{ x: -95, z: -20 }, { x: 95, z: -20 }, { x: 95, z: 30 }, { x: 60, z: 30 }, { x: 60, z: 0 }, { x: -60, z: 0 }, { x: -60, z: 30 }, { x: -95, z: 30 }]
  const NORD_SET = [{ x: -95, z: -20 }, { x: 62, z: -20 }, { x: 62, z: -14 }, { x: 95, z: -14 }, { x: 95, z: 30 }, { x: -95, z: 30 }]
  const T15: Record<string, any[]> = {
    one: [{ hx: 70, hz: 90, height: 30 }],
    nord: [{ hx: 95, hz: 30, height: 30, ring: NORD_U }, { hx: 90, hz: 25, height: 30 }, { hx: 20, hz: 10, height: 20 }, { hx: 95, hz: 30, height: 30, ring: NORD_SET }],
    ground: [{ hx: 30, hz: 30, height: 12 }, { hx: 30, hz: 30, height: 12, grade: 1.7 }, frameFit({ hx: 30, hz: 30, height: 12, grade: 0.5, gk: [0.5, 0.02, 0.05] }),
      frameFit({ hx: 30, hz: 30, height: 12, grade: 0.5, gk: [-3, 0.03, 0.04] })],
  }
  for (const k of Object.keys(LT15)) { const [f, set] = LT15[k]; for (const fit of T15[set]) lm(k, f as any, fit) }
}
// lmT17: SF long tail (runtime/golden/lmt17.ts, runtime/geo/landmarks/sf_lmt17.hpp)
import { LT17 } from './lmt17.ts'
{
  const T17FITS: any[] = [{ hx: 10, hz: 17, height: 16 }, { hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 },
    { hx: 14, hz: 10, height: 40, ring: rrAt(14, 10, 0.4, 2, -1) }, frameFit({ hx: 10, hz: 17, height: 22, grade: 1.7, gk: [0.5, 0.01, 0.02] }),
    { hx: 22, hz: 10, height: 0, ring: rr(22, 10) }, { hx: 6, hz: 6, height: 10 }, { hx: 40, hz: 36, height: 28, grade: 0.8 },
    frameFit({ hx: 30, hz: 30, height: 12, grade: 0.5, gk: [-3, 0.03, 0.04] })]
  for (const k of Object.keys(LT17)) for (const fit of T17FITS) lm(k, LT17[k] as any, fit)
}
// lmSC: the SF park windmills (sf/districts/parks.ts): their sails are a rotor (runtime/geo/landmarks/sf_lmsc_windmills.hpp)
import { PARKS as SC_PARKS } from '../../src/render/landmarks/sf/districts/parks.ts'
for (const k of ['dutchWindmill', 'murphyWindmill']) {
  for (const fit of [{ hx: 6, hz: 6, height: 20 }, { hx: 7, hz: 5, height: 24, ring: rr(7, 5) }, frameFit({ hx: 6.5, hz: 6.5, height: 22, grade: 1.7, gk: [0.5, 0.01, 0.02] })]) lm(k, SC_PARKS[k], fit)
}
// lmT13: SF notable.ts builders (runtime/geo/landmarks/sf_lmt13.hpp); keys live in runtime/golden/lmt13.ts
import { LT13_KEYS } from './lmt13.ts'
{
  const T13FITS: any[] = [{ hx: 10, hz: 17, height: 16 }, { hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 },
    { hx: 14, hz: 10, height: 40, ring: rrAt(14, 10, 0.4, 2, -1) }, frameFit({ hx: 10, hz: 17, height: 22, grade: 1.7, gk: [0.5, 0.01, 0.02] }),
    { hx: 22, hz: 10, height: 0, ring: rr(22, 10) }, { hx: 30, hz: 20, height: 55, ring: rrAt(30, 20, -0.6, 10, 5), grade: 1.2 },
    { hx: 6, hz: 6, height: 10 }, { hx: 40, hz: 36, height: 28, grade: 0.8 }]
  for (const k of LT13_KEYS) for (const fit of T13FITS) lm(k, SF_BUILDERS[k], fit)
  // notable.ts:9476 gguLaw's sign is only on the 'entrance' edge, which needs a notched ring (an inner back edge): no T13FITS reaches it
  const NOTCH = [{ x: -15, z: -10 }, { x: -3, z: -10 }, { x: -3, z: 0 }, { x: 15, z: 0 }, { x: 15, z: 12 }, { x: -15, z: 12 }]
  if (LT13_KEYS.includes('gguLaw_536_Mission')) lm('gguLaw_536_Mission', SF_BUILDERS['gguLaw_536_Mission'], { hx: 15, hz: 11, height: 20, ring: NOTCH })
}
// lmT27: SF long tail (runtime/golden/lmt27.ts, runtime/geo/landmarks/sf_lmt27.hpp)
import { LT27, LT27_L, LT27_DUMB } from './lmt27.ts'
{
  const rot = (ring: any[], k: number) => ring.map((p) => ({ x: Math.cos(k) * p.x - Math.sin(k) * p.z, z: Math.sin(k) * p.x + Math.cos(k) * p.z }))
  const T27FITS: any[] = [{ hx: 10, hz: 17, height: 16 }, { hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 14, hz: 10, height: 40, ring: rrAt(14, 10, 0.4, 2, -1) },
    frameFit({ hx: 10, hz: 17, height: 22, grade: 1.7, gk: [0.5, 0.01, 0.02] }), { hx: 30, hz: 20, height: 14, ring: LT27_L }, { hx: 30, hz: 20, height: 20, ring: rot(LT27_L, 1.1), grade: 0.5 },
    { hx: 34, hz: 16, height: 36, ring: LT27_DUMB }, { hx: 34, hz: 16, height: 36, ring: rot(LT27_DUMB, 2.3), grade: 0.8 }, { hx: 34, hz: 16, height: 36, ring: rot(LT27_DUMB, -0.5).map((p: any) => ({ x: p.x, z: -p.z })).reverse() }]
  for (const k of Object.keys(LT27)) for (const fit of T27FITS) lm(k, LT27[k] as any, fit)
}
// lmT23: SF long tail (runtime/golden/lmt23.ts, runtime/geo/landmarks/sf_lmt23.hpp)
import { LT23 } from './lmt23.ts'
{
  const T23FITS: any[] = [{ hx: 10, hz: 17, height: 16 }, { hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 },
    { hx: 14, hz: 10, height: 40, ring: rrAt(14, 10, 0.4, 2, -1) }, frameFit({ hx: 10, hz: 17, height: 22, grade: 1.7, gk: [0.5, 0.01, 0.02] }),
    { hx: 22, hz: 10, height: 0, ring: rr(22, 10) }, { hx: 6, hz: 6, height: 10 }, { hx: 40, hz: 36, height: 28, grade: 0.8 },
    frameFit({ hx: 30, hz: 30, height: 12, grade: 0.5, gk: [-3, 0.03, 0.04] })]
  for (const k of Object.keys(LT23)) for (const fit of T23FITS) lm(k, LT23[k] as any, fit)
}
// lmT21: SF long tail (runtime/golden/lmt21.ts, runtime/geo/landmarks/sf_lmt21.hpp)
import { LT21 } from './lmt21.ts'
{
  const T21FITS: any[] = [{ hx: 10, hz: 17, height: 16 }, { hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 },
    { hx: 14, hz: 10, height: 40, ring: rrAt(14, 10, 0.4, 2, -1) }, frameFit({ hx: 10, hz: 17, height: 22, grade: 1.7, gk: [0.5, 0.01, 0.02] }),
    { hx: 22, hz: 10, height: 0, ring: rr(22, 10) }, { hx: 6, hz: 6, height: 10 }, { hx: 40, hz: 36, height: 28, grade: 0.8 },
    frameFit({ hx: 30, hz: 30, height: 12, grade: 0.5, gk: [-3, 0.03, 0.04] })]
  for (const k of Object.keys(LT21)) for (const fit of T21FITS) lm(k, LT21[k] as any, fit)
}
// lmT20: SF notable.ts last builders (runtime/geo/landmarks/sf_lmt20.hpp); keys and pack-frame fits live in runtime/golden/lmt20.ts
import { LT20_KEYS, lt20Fits } from './lmt20.ts'
{
  const T20 = lt20Fits({ frameFit })
  for (const k of LT20_KEYS) for (const fit of T20[k]) lm(k, SF_BUILDERS[k], fit)
}
// lmT19: Paris long-tail builders (runtime/golden/lmt19.ts, runtime/geo/landmarks/paris_lmt19.hpp)
import { LT19 } from './lmt19.ts'
for (const k of Object.keys(LT19)) {
  const [f, set] = LT19[k]
  const fits: any[] = set === 'ONE' ? [{ hx: 20, hz: 20, height: 20 }] : set === 'F3' ? F3(30, 25, 25) : set.startsWith('T4L:') ? (T4L as any)(...set.slice(4).split(',').map(Number)) : set.startsWith('GK:') ? ((hx: number, hz: number, height: number) => [{ hx, hz, height }, frameFit({ hx, hz, height, grade: 1.7, gk: [0.5, 0.01, 0.02] }), frameFit({ hx: hx * 1.1, hz: hz * 0.9, height, grade: 0.4, ring: rr(hx * 1.1, hz * 0.9), gk: [0.2, -0.01, 0.015] }), { hx: hx * 0.5, hz: hz * 0.5, height, grade: 0.3 }])(...(set.slice(3).split(',').map(Number) as [number, number, number])) : []
  for (const fit of fits) lm(k, f as any, fit)
}
// lmT18: Paris long-tail builders (runtime/golden/lmt18.ts, runtime/geo/landmarks/paris_lmt18.hpp)
import { LT18 } from './lmt18.ts'
for (const k of Object.keys(LT18)) {
  const [f, set] = LT18[k]
  const fits: any[] = set === 'ONE' ? [{ hx: 20, hz: 20, height: 20 }] : set === 'F3' ? F3(30, 25, 25) : set.startsWith('T4L:') ? (T4L as any)(...set.slice(4).split(',').map(Number)) : []
  for (const fit of fits) lm(k, f as any, fit)
}
// lmT16: SF long-tail builders sf/ a..l (runtime/golden/lmt16.ts, runtime/geo/landmarks/sf_lmt16.hpp)
import { LT16_KEYS } from './lmt16.ts'
{
  const T16FITS: any[] = [{ hx: 10, hz: 17, height: 16 }, { hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 },
    { hx: 14, hz: 10, height: 40, ring: rrAt(14, 10, 0.4, 2, -1) }, frameFit({ hx: 10, hz: 17, height: 22, grade: 1.7, gk: [0.5, 0.01, 0.02] }),
    { hx: 22, hz: 10, height: 0, ring: rr(22, 10) }, { hx: 30, hz: 20, height: 55, ring: rrAt(30, 20, -0.6, 10, 5), grade: 1.2 },
    { hx: 6, hz: 6, height: 10 }, { hx: 40, hz: 36, height: 28, grade: 0.8 }]
  for (const k of LT16_KEYS) for (const fit of T16FITS) { if (k === 'ica_345_montgomery' && !(fit.height > 0)) continue; lm(k, PROCEDURAL[k] as any, fit) }  // ica loops forever on height 0
}
// lmT22: SF builders (runtime/golden/lmt22.ts, runtime/geo/landmarks/sf_lmt22.hpp); the Transit Center's real fit first, then clamped ones
import { LT22_KEYS, LT22_RING_KEYS } from './lmt22.ts'
{
  const T22FITS: any[] = [{ hx: 219, hz: 28, height: 21 }, { hx: 150, hz: 22, height: 21 }, { hx: 10, hz: 17, height: 16 }, { hx: 80, hz: 8, height: 0 }]
  for (const k of LT22_KEYS) for (const fit of T22FITS) lm(k, PROCEDURAL[k] as any, fit)
  const T22RFITS: any[] = [{ hx: 30, hz: 25, height: 130 }, { hx: 31, hz: 27, height: 130, ring: rrAt(31, 27, 0.3, 2, -1) },
    frameFit({ hx: 30, hz: 26, height: 130, grade: 1.7, gk: [0.5, 0.01, 0.02] }), { hx: 8, hz: 6, height: 20, ring: rr(8, 6) },
    { hx: 25, hz: 15, height: 42, ring: [{ x: -25, z: -15 }, { x: 20, z: -15 }, { x: 23.5, z: -13.2 }, { x: 24, z: -11 }, { x: 22, z: -8.5 }, { x: -25, z: 15 }, { x: -25.1, z: 0 }] },
    { hx: 30, hz: 25, height: 130, ring: [{ x: -30, z: -25 }, { x: 30, z: -25 }, { x: 30, z: 25 }, { x: 12, z: 25 }, { x: 12.3, z: 2 }, { x: -12, z: 1.7 }, { x: -12, z: 25 }, { x: -30, z: 25 }] },
    { hx: 40, hz: 36, height: 120, ring: rrAt(40, 36, -0.6, 10, 5), grade: 0.8 }]
  for (const k of LT22_RING_KEYS) for (const fit of T22RFITS) lm(k, PROCEDURAL[k] as any, fit)
}
// lmSPa: SF showpieces (runtime/golden/showpieces_a.ts, runtime/geo/landmarks/sf_showpieces_a.hpp), real OSM outlines
import { spa } from './showpieces_a.ts'
for (const [k, f, fits] of spa(frameFit)) for (const fit of fits) lm(k, f as any, fit)
// lmT25: Paris long tail (runtime/golden/lmt25.ts, runtime/geo/landmarks/paris_lmt25.hpp)
import { lt25 } from './lmt25.ts'
for (const [k, f, fits] of lt25({ frameFit, rr, rrAt })) for (const fit of fits) lm(k, f as any, fit)
// lmT28: Paris big venues (runtime/golden/lmt28.ts, runtime/geo/landmarks/paris_lmt28.hpp)
import { lt28 } from './lmt28.ts'
for (const [k, f, fits] of lt28({ frameFit })) for (const fit of fits) lm(k, f as any, fit)

// lmPC: builders over runtime/geo/polygon_clipping.hpp (runtime/golden/lmpc.ts)
import { LMPC } from './lmpc.ts'
for (const [n, fn, fits] of LMPC) for (const f of fits) lm(n, fn, f)
// lmSPb: SF showpieces (runtime/golden/showpieces_b.ts, dispatch runtime/geo/landmarks/sf_showpieces_b.hpp); real OSM fits first
import { spb } from './showpieces_b.ts'
for (const [k, f, fits] of spb({ L, frameFit, rrAt })) for (const fit of fits) lm(k, f, fit)
// lmT32: SF showpieces (runtime/golden/showpieces_c.ts, dispatch runtime/geo/landmarks/sf_showpieces_c.hpp); real OSM fits first
import { spc as L32_spc } from './showpieces_c.ts'
for (const [k, f, fits] of L32_spc({ L, frameFit, rrAt })) for (const fit of fits) lm(k, f, fit)
// lmT32: Paris long tail (runtime/golden/lmt32.ts, runtime/geo/landmarks/paris_lmt32.hpp)
import { lt32 as L32_lt32 } from './lmt32.ts'
for (const [k, f, fits] of L32_lt32({ frameFit, rr, rrAt })) for (const fit of fits) lm(k, f as any, fit)

// lmT29: Paris long tail (runtime/golden/lmt29.ts, runtime/geo/landmarks/paris_lmt29.hpp)
import { lt29 as L29_lt29 } from './lmt29.ts'
for (const [k, f, fits] of L29_lt29({ frameFit, rr, rrAt })) for (const fit of fits) lm(k, f as any, fit)

// lmT31: Paris churches and monuments (runtime/golden/lmt31.ts, runtime/geo/landmarks/paris_lmt31.hpp)
import { lt31 as L31_lt31 } from './lmt31.ts'
for (const [k, f, fits] of L31_lt31({ frameFit, rr, rrAt })) for (const fit of fits) lm(k, f as any, fit)

// lmT30: Paris long tail (runtime/golden/lmt30.ts, runtime/geo/landmarks/paris_lmt30.hpp)
import { lt30 as L30_lt30 } from './lmt30.ts'
for (const [k, f, fits] of L30_lt30({ frameFit, rr, rrAt })) for (const fit of fits) lm(k, f as any, fit)

// lmF4: Paris long tail (runtime/golden/lmf4.ts, runtime/geo/landmarks/paris_lmf4.hpp)
import { lf4 as LF4_lf4 } from './lmf4.ts'
for (const [k, f, fits] of LF4_lf4({ frameFit, rr, rrAt })) for (const fit of fits) lm(k, f as any, fit)

// lmF5: the last SF builders with no port (runtime/golden/lmf5.ts, runtime/geo/landmarks/sf_lmf5.hpp)
import { LF5, LF5_WF } from './lmf5.ts'
{
  const F5FITS: any[] = [{ hx: 10, hz: 17, height: 16 }, { hx: 12, hz: 9, height: 30, ring: rr(12, 9) }, { hx: 8, hz: 14, height: 0 },
    { hx: 14, hz: 10, height: 40, ring: rrAt(14, 10, 0.4, 2, -1) }, frameFit({ hx: 10, hz: 17, height: 22, grade: 1.7, gk: [0.5, 0.01, 0.02] }),
    { hx: 22, hz: 10, height: 0, ring: rr(22, 10) }, { hx: 6, hz: 6, height: 10 }, { hx: 40, hz: 36, height: 28, ring: rr(40, 36), grade: 0.8 },
    frameFit({ hx: 30, hz: 30, height: 12, grade: 0.5, gk: [-3, 0.03, 0.04] })]
  for (const k of Object.keys(LF5)) for (const fit of F5FITS) lm(k, LF5[k] as any, fit)
}

// lmF6: Paris churches, fountains (runtime/golden/lmf6.ts, runtime/geo/landmarks/paris_lmf6.hpp)
import { lf6 as LF6_lf6 } from './lmf6.ts'
for (const [k, f, fits] of LF6_lf6({ frameFit, rr, rrAt })) for (const fit of fits) lm(k, f as any, fit)
for (const [k, f, fits] of LF5_WF) for (const fit of fits) lm(k, f as any, fit)

// lmF11: nine Paris churches (runtime/golden/lmf11.ts, runtime/geo/landmarks/paris_lmf11.hpp)
import { lf11 as LF11_lf11 } from './lmf11.ts'
for (const [k, f, fits] of LF11_lf11({ frameFit, rr, rrAt })) for (const fit of fits) lm(k, f as any, fit)

// lmF8: parisRecipe, cloudStatues (runtime/golden/lmf8.ts, runtime/geo/landmarks/paris_lmf8.hpp)
import { LF8 as LF8_run } from './lmf8.ts'
LF8_run(lm as any, frameFit, rr)
