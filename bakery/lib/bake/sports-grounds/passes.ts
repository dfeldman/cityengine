/** The passes of the step `sports-grounds`: see ../passes.ts. */
import type { Kit, Passes } from '../passes.ts'

export const PASSES: Passes = {
  place: {
    load: () => import('../city/place.ts'),
    takes: [],
    leaves: ['proj', 'streetRegion', 'layerCaps'],
  },
  'sports-grounds': {
    load: () => import('./sports-grounds.ts'),
    takes: ['proj', 'streetRegion', 'areaWays'],
    leaves: ['sportsCourts'],
  },
}

export const KIT: Kit = {
  what: 'the sports grounds', passes: PASSES,
  given: ['areaWays'],
  result: ['sportsCourts'],
}
