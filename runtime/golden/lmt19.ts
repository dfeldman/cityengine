// lmT19: Paris long-tail builders (runtime/geo/landmarks/paris_lmt19*.hpp). Rows: key -> [fn, fit set]; set 'F3' = F3(30, 25, 25), 'ONE', 'T4L:hx,hz,h' = T4L(hx, hz, h).
import { ivryJeanneHachette, ivryEtoile } from '../../src/render/landmarks/paris/ivry/etoiles.ts'
import { palaisTokyoWest, palaisTokyoEast } from '../../src/render/landmarks/paris/batch4/tokyo-wings.ts'
import { fontaineAgam, bassinTakis, parvisPaving, parvisSlab } from '../../src/render/landmarks/paris/defense-famous/parvis.ts'
import { alicante, chassagne } from '../../src/render/landmarks/paris/defense-famous/societeGeneraleTwins.ts'
import { cbx } from '../../src/render/landmarks/paris/defense-famous/cbx.ts'
import { legende } from '../../src/render/landmarks/paris/defense-famous/legende.ts'
import { bagatelleRoseraie } from '../../src/render/landmarks/paris/batch6/roseraie.ts'
import { jardinPerspective, jardinAnnexes } from '../../src/render/landmarks/paris/rivegauche/jardin.ts'
import { unescoJardin } from '../../src/render/landmarks/paris/batch2/unesco-jardin.ts'
import { fraternite } from '../../src/render/landmarks/paris/defense2/fraternite.ts'
import { laChancellerie } from '../../src/render/landmarks/paris/defense2/laChancellerie.ts'
import { residenceLaSirene } from '../../src/render/landmarks/paris/defense2/residenceLaSirene.ts'
import { residenceMinerve } from '../../src/render/landmarks/paris/defense2/residenceMinerve.ts'
import { tourNuages1 } from '../../src/render/landmarks/paris/defense2/tourNuages1.ts'
import { tourNuages2 } from '../../src/render/landmarks/paris/defense2/tourNuages2.ts'
import { tourNuages3 } from '../../src/render/landmarks/paris/defense2/tourNuages3.ts'
import { sullyCourt } from '../../src/render/landmarks/paris/sully-court.ts'
import { saintDenysPortico } from '../../src/render/landmarks/paris/saint-denys-portico.ts'
import { fountainExpo } from '../../src/render/landmarks/paris/expo/fountainExpo.ts'
import { saintLouisSpire } from '../../src/render/landmarks/paris/saint-louis-spire.ts'
import { templeMarais } from '../../src/render/landmarks/paris/temple-marais.ts'
import { synagogueTournelles } from '../../src/render/landmarks/paris/synagogue-tournelles.ts'
import { curialTower } from '../../src/render/landmarks/paris/curial/towers.ts'
import { archipel } from '../../src/render/landmarks/paris/defense2/archipel.ts'
import { memorialShoah } from '../../src/render/landmarks/paris/monuments/memorial-shoah.ts'
//@@IMPORTS

export const LT19: Record<string, [Function, string]> = {
  ivryJeanneHachette: [ivryJeanneHachette, 'T4L:20,15,24'],
  ivryEtoile: [ivryEtoile, 'T4L:20,15,24'],
  palaisTokyoWest: [palaisTokyoWest, 'ONE'],
  palaisTokyoEast: [palaisTokyoEast, 'ONE'],
  fontaineAgam: [fontaineAgam, 'GK:30,10,5'],
  bassinTakis: [bassinTakis, 'GK:20,12,5'],
  parvisPaving: [parvisPaving, 'GK:100,40,5'],
  parvisSlab: [parvisSlab, 'GK:60,35,5'],
  alicante: [alicante, 'T4L:35,25,160'],
  chassagne: [chassagne, 'T4L:35,25,160'],
  cbx: [cbx, 'T4L:35,30,130'],
  legende: [legende, 'T4L:35,16,165'],
  bagatelleRoseraie: [bagatelleRoseraie, 'GK:30,25,5'],
  jardinPerspective: [jardinPerspective, 'GK:40,20,5'],
  jardinAnnexes: [jardinAnnexes, 'ONE'],
  unescoJardin: [unescoJardin, 'GK:25,24,5'],
  fraternite: [fraternite, 'T4L:30,30,54'],
  laChancellerie: [laChancellerie, 'T4L:15,15,52'],
  residenceLaSirene: [residenceLaSirene, 'T4L:25,25,50'],
  residenceMinerve: [residenceMinerve, 'T4L:35,35,45'],
  tourNuages1: [tourNuages1, 'T4L:20,15,100'],
  tourNuages2: [tourNuages2, 'T4L:20,15,100'],
  tourNuages3: [tourNuages3, 'T4L:15,12,55'],
  sullyCourt: [sullyCourt, 'T4L:12,11,12'],
  saintDenysPortico: [saintDenysPortico, 'T4L:15,22,17'],
  fountainExpo: [fountainExpo, 'ONE'],
  saintLouisSpire: [saintLouisSpire, 'ONE'],
  templeMarais: [templeMarais, 'T4L:15,22,17'],
  synagogueTournelles: [synagogueTournelles, 'T4L:12,20,17'],
  curialTower: [curialTower, 'T4L:15,15,62'],
  archipel: [archipel, 'T4L:40,25,105'],
  memorialShoah: [memorialShoah, 'T4L:12,22,19'],
//@@ROWS
}
