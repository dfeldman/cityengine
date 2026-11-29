import type { BaseTexture } from '@babylonjs/core/Materials/Textures/baseTexture.js'

/** Anisotropic filtering for the grazing-angle surfaces (facade walls, atlas, road page), desktop tier only. 8-16. */
export const DESKTOP_ANISOTROPY = 16
let level = 4 // Babylon's own default

/** game.ts, before any material is made: the desktop tier gets DESKTOP_ANISOTROPY, a phone or ultra keeps the default */
export function setAnisotropyForTier(tier: string): void {
  level = tier === 'desktop' ? DESKTOP_ANISOTROPY : 4
}

export function anisotropic<T extends BaseTexture>(t: T): T {
  t.anisotropicFilteringLevel = level
  return t
}
