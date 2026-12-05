/** Porte de Champerret / Levallois slabs (champ) and the Front de Seine leftovers (fds2, builders in batch3/towers.ts), 2026-12-04, claude-opus-5-5. */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { champSlab } from './towers.ts'
import { fdsHachette, fdsParisien } from '../batch3/towers.ts'

export const PARIS_CHAMP: Record<string, (out: MeshBuilder, fit: Fit) => void> = { champSlab, fdsHachette, fdsParisien }
