/** Ivry-sur-Seine: Centre Jeanne-Hachette, Les Étoiles, Tour Raspail (2026-12-04, claude-opus-5-5). */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { ivryJeanneHachette, ivryEtoile, ivryTourRaspail } from './etoiles.ts'

export const PARIS_IVRY: Record<string, (out: MeshBuilder, fit: Fit) => void> = { ivryJeanneHachette, ivryEtoile, ivryTourRaspail }
