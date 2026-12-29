/** Plaisance, 14e: Vercingétorix / Moulin de la Vierge / Bardinet towers (2026-12-04, claude-opus-5-5). */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { plaisanceTower, plaisanceTowerGrey } from './towers.ts'

export const PARIS_PLAISANCE: Record<string, (out: MeshBuilder, fit: Fit) => void> = { plaisanceTower, plaisanceTowerGrey }
