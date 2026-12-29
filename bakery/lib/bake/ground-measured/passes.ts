/** The passes of the step `ground-measured`: see ../passes.ts. */
import type { Kit, Passes } from '../passes.ts'

export const PASSES: Passes = {
  place: {
    load: () => import('../city/place.ts'),
    takes: [],
    leaves: ['proj', 'streetRegion', 'layerCaps'],
  },
  survey: {
    load: () => import('./survey.ts'),
    takes: ['proj'],
    leaves: ['ext', 'skylineGround', 'terrainCredit', 'fineBox', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'heights', 'fine'],
  },
  lidar: {
    load: () => import('./lidar.ts'),
    takes: ['proj', 'fineBox', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'heights', 'fine', 'lidarPosts'],
    leaves: [],
  },
  'lidar-from-cog': {
    load: () => import('./lidar-from-cog.ts'),
    takes: ['proj', 'fineBox', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'heights', 'fine', 'lidarPosts', 'terrainCredit'],
    leaves: [],
  },
}

export const KIT: Kit = {
  what: 'the measured ground', passes: PASSES,
  given: [],
  result: ['ext', 'fineBox', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'heights', 'fine', 'lidarPosts', 'skylineGround', 'terrainCredit'],
}
