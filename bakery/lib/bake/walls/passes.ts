/** The passes of the step `walls`: see ../passes.ts. */
import type { Kit, Passes } from '../passes.ts'

export const PASSES: Passes = {
  place: {
    load: () => import('../city/place.ts'),
    takes: [],
    leaves: ['proj', 'streetRegion', 'layerCaps'],
  },
  walls: {
    load: () => import('./walls.ts'),
    takes: ['proj'],
    leaves: ['walls'],
  },
  'park-railings': {
    load: () => import('./park-railings.ts'),
    takes: ['proj', 'areas', 'walls'],
    leaves: [],
  },
  'quay-openings': {
    load: () => import('./quay-openings.ts'),
    takes: ['kept', 'quayWalls'],
    leaves: [],
  },
}

export const KIT: Kit = {
  what: 'the walls', passes: PASSES,
  given: ['kept', 'areas', 'quayWalls'],
  result: ['walls', 'quayWalls'],
}
