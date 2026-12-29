/** Cité Curial-Michelet towers, Paris 19e (2026-12-04, claude-opus-5-5). */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { curialTower } from './towers.ts'

export const PARIS_CURIAL: Record<string, (out: MeshBuilder, fit: Fit) => void> = { curialTower }
