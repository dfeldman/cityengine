// lmT27: SF long tail (ybca.ts, ms-gardens.ts). Port: runtime/geo/landmarks/sf_lmt27.hpp. A key is added here in the same step as its dispatch row.
import { ybcaGalleries_24563073, ybcaTheatre_24563077 } from '../../src/render/landmarks/sf/ybca.ts'
import { msGardens } from '../../src/render/landmarks/sf/ms-gardens.ts'

export const LT27: Record<string, Function> = {
  ybcaGalleries_24563073, ybcaTheatre_24563077, msGardens,
}

/** an L with a patio bitten out of the far corner (galleries), and a dumbbell with a waist (theatre); both counter-clockwise */
export const LT27_L = [{ x: -18, z: -20 }, { x: 30, z: -20 }, { x: 30, z: 0 }, { x: 0, z: 0 }, { x: 0, z: 20 }, { x: -30, z: 20 }, { x: -30, z: -8 }, { x: -18, z: -8 }]
export const LT27_DUMB = [{ x: -32, z: -14 }, { x: -10, z: -14 }, { x: -8, z: -9 }, { x: 8, z: -9 }, { x: 10, z: -14 }, { x: 34, z: -14 }, { x: 34, z: 16 }, { x: 10, z: 16 }, { x: 8, z: 9 }, { x: -8, z: 9 }, { x: -10, z: 16 }, { x: -32, z: 16 }]
