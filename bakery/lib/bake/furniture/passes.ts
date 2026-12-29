/** The passes of the step `furniture`: see ../passes.ts. */
import type { Kit, Passes } from '../passes.ts'

export const PASSES: Passes = {
  place: {
    load: () => import('../city/place.ts'),
    takes: [],
    leaves: ['proj', 'streetRegion', 'layerCaps'],
  },
  'park-roads': {
    load: () => import('../city/park-roads.ts'),
    takes: ['reg', 'kept', 'areas'],
    leaves: [],
  },
  furniture: {
    load: () => import('./furniture.ts'),
    takes: ['ways', 'proj', 'reg', 'kept', 'roundabouts', 'areas', 'waterBodies'],
    leaves: ['furniture'],
  },
}

export const KIT: Kit = {
  what: 'the street furniture', passes: PASSES,
  given: ['ways', 'reg', 'kept', 'roundabouts', 'areas', 'waterBodies'],
  result: ['furniture'],
}
