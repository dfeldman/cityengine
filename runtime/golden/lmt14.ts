// lmT14: long-tail Paris builders (runtime/geo/landmarks/paris_lmt14*.hpp). Add rows to LT14; landmarks.ts loops them over a fit set once.
import { mairie15e } from '../../src/render/landmarks/paris/audit/mairie-15e.ts'
import { unescoPatios } from '../../src/render/landmarks/paris/batch2/unesco-patios.ts'
import { unescoSiege } from '../../src/render/landmarks/paris/batch2/unesco.ts'
import { hotelDeCluny } from '../../src/render/landmarks/paris/batch4/cluny.ts'
import { halleSaintPierre } from '../../src/render/landmarks/paris/schools/halle-saint-pierre.ts'
import { buttesSuspensionBridge, buttesSuicidesBridge } from '../../src/render/landmarks/paris/venues/buttes-bridges.ts'
import { orangerie, jeuDePaume } from '../../src/render/landmarks/paris/museums/orangerie.ts'
import { mairie1er } from '../../src/render/landmarks/paris/museums/mairie-1er.ts'
import { chapelleSorbonne } from '../../src/render/landmarks/paris/museums/chapelle-sorbonne.ts'
import { sainteGenevieve } from '../../src/render/landmarks/paris/museums/sainte-genevieve.ts'
import { sorbonne } from '../../src/render/landmarks/paris/museums/sorbonne.ts'
import { reservoirMontsouris } from '../../src/render/landmarks/paris/museums/reservoir-montsouris.ts'
import { rotondeVillette } from '../../src/render/landmarks/paris/museums/rotonde-villette.ts'
import { debussyBlob, montherlantGym } from '../../src/render/landmarks/paris/debussy/blocks.ts'
import { philharmonie } from '../../src/render/landmarks/paris/museums/philharmonie.ts'

export const LT14: Record<string, (m: any, fit?: any) => void> = {
  mairie15e, unescoPatios, unescoSiege, hotelDeCluny, halleSaintPierre, buttesSuspensionBridge, buttesSuicidesBridge, orangerie, jeuDePaume, mairie1er, chapelleSorbonne, sainteGenevieve, sorbonne, reservoirMontsouris, rotondeVillette, debussyBlob, montherlantGym, philharmonie,
}
