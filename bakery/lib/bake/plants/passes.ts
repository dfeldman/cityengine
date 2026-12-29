/** The passes of the step `plants`: see ../passes.ts. */
import type { Kit, Passes } from '../passes.ts'

export const PASSES: Passes = {
  place: {
    load: () => import('../city/place.ts'),
    takes: [],
    leaves: ['proj', 'streetRegion', 'layerCaps'],
  },
  gardens: {
    load: () => import('./gardens.ts'),
    takes: ['proj', 'kept', 'areas', 'gardenRows', 'gardenClears', 'garden'],
    leaves: [],
  },
  'street-trees-from-register': {
    load: () => import('./street-trees-from-register.ts'),
    takes: ['proj', 'streetTrees'],
    leaves: [],
  },
  trees: {
    load: () => import('./trees.ts'),
    takes: ['proj', 'kept', 'buildings', 'areas', 'zones', 'trees', 'streetTrees', 'gardenRows', 'gardenClears', 'garden'],
    leaves: ['plantings'],
  },
}

export const KIT: Kit = {
  what: 'the planted city', passes: PASSES,
  given: ['kept', 'buildings', 'areas', 'zones', 'trees'],
  result: ['trees', 'plantings', 'garden'],
}
