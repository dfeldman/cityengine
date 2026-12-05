/** 13e Secteur Italie towers, Rue Nationale / Jeanne-d'Arc (2026-12-04, claude-opus-5-5). */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { jdaTowerSand, jdaTowerPink, jdaTowerWhite } from './towers.ts'

export const PARIS_JDA: Record<string, (out: MeshBuilder, fit: Fit) => void> = { jdaTowerSand, jdaTowerPink, jdaTowerWhite }
