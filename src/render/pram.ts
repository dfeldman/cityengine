/**
 * A pram for the strangers who push one (render/crowd-baked.ts): a deep bassinet with a hood at the handle end, on an
 * A-frame chassis with big rear and smaller front wheels, the handlebar where the walker's hands are posed. Two merged
 * meshes — bassinet and hood (tinted per instance) and the dark chassis, wheels and handle — in the walker's frame:
 * +z forward, y up, feet on y = 0.
 */
import { MeshBuilder } from '@babylonjs/core/Meshes/meshBuilder'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { Vector3 } from '@babylonjs/core/Maths/math.vector'
import { Color3 } from '@babylonjs/core/Maths/math.color'
import { StandardMaterial } from '@babylonjs/core/Materials/standardMaterial'
import type { Scene } from '@babylonjs/core/scene'

/** tunables (metres) */
export const PRAM = {
  handleW: 0.48,
  gap: 0.2,                       // handlebar to the bassinet's back
  cotLen: 0.74, cotW: 0.38, cotH: 0.27, cotY: 0.5,   // bassinet bottom height
  hoodLen: 0.36, hoodH: 0.24,
  rearR: 0.15, frontR: 0.11, wheelT: 0.035, track: 0.5,
  tube: 0.013,
}

export function buildPram(scene: Scene, name: string, hy: number, hz: number): { body: Mesh; dark: Mesh } | null {
  const P = PRAM
  const body: Mesh[] = []
  const dark: Mesh[] = []
  const tube = (a: Vector3, b: Vector3, r = P.tube): void => {
    dark.push(MeshBuilder.CreateTube(`${name}.t`, { path: [a, b], radius: r, tessellation: 6, cap: Mesh.CAP_ALL }, scene))
  }
  const back = hz + P.gap
  const front = back + P.cotLen
  const top = P.cotY + P.cotH
  /*
   * The bassinet: a U cross-section (round bottom, straight sides, a flat apron over the top) swept along its length,
   * pinched in at both ends so it reads as a tub, not a box.
   */
  const shape: Vector3[] = []
  const hw = P.cotW / 2, h = P.cotH
  for (let i = 0; i <= 10; i++) {
    const a = Math.PI + (i / 10) * Math.PI          // the round bottom, left to right
    shape.push(new Vector3(Math.cos(a) * hw, h * 0.45 + Math.sin(a) * h * 0.45, 0))
  }
  shape.push(new Vector3(hw * 0.96, h, 0), new Vector3(-hw * 0.96, h, 0))
  const path: Vector3[] = []
  for (let i = 0; i <= 12; i++) path.push(new Vector3(0, P.cotY, back + (i / 12) * P.cotLen))
  const cot = MeshBuilder.ExtrudeShapeCustom(`${name}.cot`, {
    shape, path, closeShape: true, cap: Mesh.CAP_ALL, sideOrientation: Mesh.DOUBLESIDE,
    scaleFunction: (i: number) => { const t = (i / 12) * 2 - 1; return Math.max(0.35, Math.pow(1 - Math.pow(Math.abs(t), 4), 0.35)) },
    rotationFunction: () => 0,
  }, scene)
  body.push(cot)
  // the hood: a quarter of an ellipsoid over the handle end, open toward the front
  const hood = MeshBuilder.CreateSphere(`${name}.hood`, { diameter: 1, segments: 12, slice: 0.5, sideOrientation: Mesh.DOUBLESIDE }, scene)
  hood.rotation.x = -Math.PI / 2
  hood.scaling.set(P.cotW * 1.04, P.hoodLen * 2, P.hoodH * 2)
  hood.position.set(0, top - 0.02, back + P.hoodLen * 0.95)
  body.push(hood)
  // chassis: on each side, the handle's upright down to a joint under the bassinet, legs out to both wheels
  const rearZ = back + 0.08, frontZ = front - 0.1
  for (const s of [-1, 1]) {
    const x = s * P.track / 2
    const fx = s * (P.track / 2 - 0.03)
    const joint = new Vector3(s * (P.cotW / 2 + 0.01), P.cotY + 0.02, back + P.cotLen * 0.3)
    tube(new Vector3(s * P.handleW / 2, hy, hz), joint)
    tube(joint, new Vector3(x - s * P.wheelT, P.rearR, rearZ))
    tube(joint, new Vector3(fx - s * P.wheelT, P.frontR, frontZ))
    // the bassinet's cradle bar along the side
    tube(new Vector3(s * (P.cotW / 2 + 0.01), P.cotY + 0.02, back + 0.06), new Vector3(s * (P.cotW / 2 + 0.01), P.cotY + 0.02, front - 0.08), 0.009)
    for (const [z, r, wx] of [[rearZ, P.rearR, x], [frontZ, P.frontR, fx]] as const) {
      const w = MeshBuilder.CreateTorus(`${name}.tyre`, { diameter: (r - 0.018) * 2, thickness: 0.036, tessellation: 20 }, scene)
      w.rotation.z = Math.PI / 2
      w.position.set(wx, r, z)
      dark.push(w)
      const hub = MeshBuilder.CreateCylinder(`${name}.hub`, { diameter: r * 0.9, height: 0.012, tessellation: 12 }, scene)
      hub.rotation.z = Math.PI / 2
      hub.position.set(wx, r, z)
      dark.push(hub)
    }
  }
  // the rear axle, and the handlebar, foam-grip thick
  tube(new Vector3(-P.track / 2, P.rearR, rearZ), new Vector3(P.track / 2, P.rearR, rearZ), 0.008)
  tube(new Vector3(-P.handleW / 2 - 0.02, hy, hz), new Vector3(P.handleW / 2 + 0.02, hy, hz), 0.017)

  const b = Mesh.MergeMeshes(body, true, true)
  const d = Mesh.MergeMeshes(dark, true, true)
  if (!b || !d) return null
  b.name = `${name}.body`
  d.name = `${name}.dark`
  const bm = new StandardMaterial(`${name}.body`, scene)
  bm.diffuseColor = new Color3(1, 1, 1)
  bm.specularColor.set(0.04, 0.04, 0.04)
  bm.backFaceCulling = false
  b.material = bm
  const dm = new StandardMaterial(`${name}.dark`, scene)
  dm.diffuseColor = new Color3(0.07, 0.07, 0.075)
  dm.specularColor.set(0.25, 0.25, 0.25)
  d.material = dm
  return { body: b, dark: d }
}
