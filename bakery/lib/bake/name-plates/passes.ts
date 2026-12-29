/** The passes of the step `name-plates`: see ../passes.ts. */
import type { Kit, Passes } from '../passes.ts'

export const PASSES: Passes = {
  'name-plates': {
    load: () => import('./name-plates.ts'),
    takes: ['kept', 'named'],
    leaves: ['landmarks'],
  },
}

export const KIT: Kit = {
  what: 'the name plates', passes: PASSES,
  given: ['kept', 'named'],
  result: ['landmarks'],
}
