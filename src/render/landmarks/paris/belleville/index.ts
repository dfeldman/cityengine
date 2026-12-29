/** Belleville (19e/20e) 1970s slabs around Place Marcel Achard (2026-12-04, claude-opus-5-5). */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { bellevilleTower, bellevilleBeige, bellevilleLace, bellevilleYellow, bellevilleGold } from './towers.ts'

export const PARIS_BELLEVILLE: Record<string, (out: MeshBuilder, fit: Fit) => void> = { bellevilleTower, bellevilleBeige, bellevilleLace, bellevilleYellow, bellevilleGold }
