import { Matrix, Vector3 } from '@babylonjs/core/Maths/math.vector'
import type { ShaderMaterial } from '@babylonjs/core/Materials/shaderMaterial'
import type { Scene } from '@babylonjs/core/scene'


/*
 * CAMERA-RELATIVE PROJECTION. `viewProjection * worldPos` in 32-bit floats cancels two numbers the size of the distance from the
 * city's origin (16 km at Versailles) to get one the size of the distance from the camera, and the depths that came out were
 * centimetres wrong: every window at Versailles and on the road there fought its wall, 5–9 cm in front of it (owner, 2026-12-04;
 * Babylon's useLargeWorldRendering cleared it, but rewrites every shader's uniforms, the water's among them). Used by the cartoon and facade materials. Here the eye is taken
 * out in JS, in doubles, from the view matrix: the shader projects `worldPos − camPos` through the view's rotation and the
 * projection only, numbers the size of the scene in front of the camera.
 */
const VP_REL = new Matrix(), V_ROT = new Matrix(), CAM = new Vector3()
let relFrame = -1, relView: Matrix | null = null
export function cameraRelative(scene: Scene): { vpRel: Matrix; camPos: Vector3 } {
  const view = scene.getViewMatrix()
  if (relFrame !== scene.getRenderId() || relView !== view || view.updateFlag !== relFlag) {
    const m = view.m
    const t0 = m[12], t1 = m[13], t2 = m[14]
    CAM.set(-(t0 * m[0] + t1 * m[1] + t2 * m[2]), -(t0 * m[4] + t1 * m[5] + t2 * m[6]), -(t0 * m[8] + t1 * m[9] + t2 * m[10]))
    V_ROT.copyFrom(view)
    V_ROT.setTranslationFromFloats(0, 0, 0)
    V_ROT.multiplyToRef(scene.getProjectionMatrix(), VP_REL)
    relFrame = scene.getRenderId(); relView = view; relFlag = view.updateFlag
  }
  return { vpRel: VP_REL, camPos: CAM }
}
let relFlag = -1
export function bindCameraRelative(mat: ShaderMaterial, scene: Scene): void {
  mat.onBindObservable.add(() => {
    const fx = mat.getEffect()
    if (!fx) return
    const { vpRel, camPos } = cameraRelative(scene)
    fx.setMatrix('vpRel', vpRel)
    fx.setVector3('camPos', camPos)
  })
}

