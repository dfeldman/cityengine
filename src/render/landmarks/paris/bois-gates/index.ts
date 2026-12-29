/** The Bois de Boulogne's symbolic gates, and the Élysée's Grille du Coq (2026-12-11/12, claude-opus-5-5): public/landmarks/paris/bois-gates.json. */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { ediculeDauphine } from './edicule.ts'
import { grilleAuteuil } from './auteuil.ts'
import { grilleBagatelle } from './bagatelle.ts'
import { pavillonBagatelle } from './pavillon.ts'
import { grilleCoq } from './grille-coq.ts'

export const PARIS_BOIS_GATES: Record<string, (out: MeshBuilder, fit: Fit) => void> = { ediculeDauphine, grilleAuteuil, grilleBagatelle, pavillonBagatelle, grilleCoq }
