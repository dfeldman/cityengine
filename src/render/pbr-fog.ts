import { MaterialPluginBase } from '@babylonjs/core/Materials/materialPluginBase.js'
import { PBRBaseMaterial } from '@babylonjs/core/Materials/PBR/pbrBaseMaterial.js'
import type { Material } from '@babylonjs/core/Materials/material.js'
import type { Scene } from '@babylonjs/core/scene.js'
import type { UniformBuffer } from '@babylonjs/core/Materials/uniformBuffer.js'
import { DAYLIGHT } from './facade-material.ts'
import { PBR_FOG } from './photo.ts'

/**
 * The trees' and avatars' PBR fog, done the way the hand-written shaders do it (visual plan item 1).
 *
 * Babylon's own fog mixes in LINEAR light before the gamma, which at any density that matches the roofs washes
 * the foliage's saturation out (measured: near trees on SF Mission 0.52 vs 0.64 with fog off). This plugin turns
 * Babylon's fog off for the material and, after image processing (so in display space like every shader here),
 * mixes `1 - exp(-depth * density)` toward DAYLIGHT.fogColour. The density is whatever `scene.fogDensity` holds
 * divided by `PBR_FOG` — so setFog / setRegionFog / photo mode (render/photo.ts) keep driving it unchanged.
 */
const GAMMA_FOG_SCALE = 1

class PbrGammaFog extends MaterialPluginBase {
  constructor(material: Material) {
    super(material, 'GammaFog', 200, {}, true, true)
    material.fogEnabled = false
  }
  override getClassName(): string { return 'PbrGammaFog' }
  override getUniforms() {
    return {
      ubo: [{ name: 'gammaFogColour', size: 3, type: 'vec3' }, { name: 'gammaFogDensity', size: 1, type: 'float' }],
      fragment: 'uniform vec3 gammaFogColour;\nuniform float gammaFogDensity;\n',
    }
  }
  override bindForSubMesh(ub: UniformBuffer, scene: Scene): void {
    const c = DAYLIGHT.fogColour
    ub.updateFloat3('gammaFogColour', c.r, c.g, c.b)
    ub.updateFloat('gammaFogDensity', (scene.fogDensity / PBR_FOG) * GAMMA_FOG_SCALE)
  }
  override getCustomCode(shaderType: string): { [pointName: string]: string } | null {
    if (shaderType !== 'fragment') return null
    return {
      CUSTOM_FRAGMENT_BEFORE_FRAGCOLOR: `
        float gfDepth = 1.0 / gl_FragCoord.w;
        finalColor.rgb = mix(finalColor.rgb, gammaFogColour, clamp(1.0 - exp(-gfDepth * gammaFogDensity), 0.0, 1.0));
      `,
    }
  }
}

const done = new WeakSet<Material>()
function attach(m: Material): void {
  if (!(m instanceof PBRBaseMaterial) || done.has(m)) return
  done.add(m)
  new PbrGammaFog(m)
}

/** Every PBR material in the scene, now and as they appear, fogs in display space. Idempotent per material. */
export function installPbrGammaFog(scene: Scene): void {
  if (typeof location !== 'undefined' && /[?&]pbrfog=0/.test(location.search)) return // debug: Babylon's own linear fog, for before/after
  for (const m of scene.materials) attach(m)
  scene.onNewMaterialAddedObservable.add((m) => queueMicrotask(() => attach(m)))
}
