/** Montparnasse south, 15e (2026-12-04, claude-opus-5-5). */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { vaugirardSlab } from '../batch11/buildings.ts'
import { montsudPasteurCurve, montsudCatalogneTower } from './montsud-buildings.ts'
import { atlantiqueTwinEast, atlantiqueTwinWest, sncfCampus, sncfCampusCourt, mercureDrum, amundiVaugirard, bofillCatalogne, bofillCatalogneSouth, bofillCatalogneGlazed } from './atlantique.ts'

export const PARIS_MONTSUD: Record<string, (out: MeshBuilder, fit: Fit) => void> = { montsudVaugirardSlab: vaugirardSlab, montsudPasteurCurve, montsudCatalogneTower,
  atlantiqueTwinEast, atlantiqueTwinWest, sncfCampus, sncfCampusCourt, mercureDrum, amundiVaugirard, bofillCatalogne, bofillCatalogneSouth, bofillCatalogneGlazed }
