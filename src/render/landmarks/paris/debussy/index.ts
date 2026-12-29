/** The block beside Square Claude-Debussy, Paris 16e (2026-12-11, claude-opus-5-5). */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { debussyBlob, montherlantGym } from './blocks.ts'

export const PARIS_DEBUSSY: Record<string, (out: MeshBuilder, fit: Fit) => void> = { debussyBlob, montherlantGym }
