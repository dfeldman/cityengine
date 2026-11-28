/**
 * A pram for the strangers who push one (render/crowd-baked.ts): a hooded carrycot on a four-wheeled chassis, the handle
 * where the walker's hands are posed. Two merged meshes — the body and hood (tinted per instance) and the dark chassis,
 * wheels and handle — in the walker's frame: +z forward, y up, feet on y = 0.
 */
import { MeshBuilder } from '@babylonjs/core/Meshes/meshBuilder'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { Vector3 } from '@babylonjs/core/Maths/math.vector'
import { Color3 } from '@babylonjs/core/Maths/math.color'
import { StandardMaterial } from '@babylonjs/core/Materials/standardMaterial'
import type { Scene } from '@babylonjs/core/scene'

/** tunables (metres) */
export const PRAM = {
  handleW: 0.5,
  wheelR: 0.1, wheelT: 0.03, track: 0.52,
  base: 0.33,            // wheelbase
  cotLen: 0.78, cotW: 0.4, cotH: 0.24, cotY: 0.42,   // carrycot bottom height
  hoodR: 0.24,
  tube: 0.013,
}

/**
 * `hy`, `hz`: the handle's height and distance ahead of the walker's root. The carrycot hangs ahead of it.
 */
export function buildPram(scene: Scene, name: string, hy: number, hz: number): { body: Mesh; dark: Mesh } | null {
  const P = PRAM
  const body: Mesh[] = []
  const dark: Mesh[] = []
  const tube = (a: Vector3, b: Vector3, r = P.tube): void => {
    dark.push(MeshBuilder.CreateTube(`${name}.t`, { path: [a, b], radius: r, tessellation: 6, cap: Mesh.CAP_ALL }, scene))
  }
  // the cot starts a little ahead of the handle's foot
  const c0 = hz + 0.1
  const cz = c0 + P.cotLen / 2
  const rearZ = c0 + 0.12, frontZ = rearZ + P.base + 0.15
  // carrycot: a rounded tub
  const cot = MeshBuilder.CreateCapsule(`${name}.cot`, { radius: P.cotH / 2, height: P.cotLen, tessellation: 12, subdivisions: 1 }, scene)
  cot.rotation.x = Math.PI / 2
  cot.scaling.set(P.cotW / P.cotH, 1, 1)
  cot.position.set(0, P.cotY + P.cotH / 2, cz)
  body.push(cot)
  // hood: a half-dome over the handle end, where the baby's head is, open toward the front
  const hood = MeshBuilder.CreateSphere(`${name}.hood`, { diameter: P.hoodR * 2, segments: 10, slice: 0.5, sideOrientation: Mesh.DOUBLESIDE }, scene)
  hood.scaling.set(P.cotW / (P.hoodR * 2) * 1.02, 1.1, 1.3)
  hood.rotation.x = -Math.PI / 2 + 0.35
  hood.position.set(0, P.cotY + P.cotH * 0.7, c0 + 0.16)
  body.push(hood)
  for (const s of [-1, 1]) {
    const hx = s * P.handleW / 2
    // handle uprights down to the rear axle, struts to the front axle and up to the cot
    tube(new Vector3(hx, hy, hz), new Vector3(s * P.track / 2.4, P.wheelR, rearZ))
    tube(new Vector3(s * P.track / 2.4, P.wheelR, rearZ), new Vector3(s * P.track / 2.4, P.wheelR, frontZ))
    tube(new Vector3(s * P.track / 2.4, P.wheelR + 0.02, frontZ), new Vector3(s * P.cotW / 2.4, P.cotY + 0.04, cz + 0.15))
    tube(new Vector3(s * P.track / 2.4, P.wheelR + 0.02, rearZ + 0.08), new Vector3(s * P.cotW / 2.4, P.cotY + 0.04, cz - 0.2))
    for (const z of [rearZ, frontZ]) {
      const w = MeshBuilder.CreateCylinder(`${name}.wheel`, { diameter: P.wheelR * 2 * (z === frontZ ? 0.85 : 1), height: P.wheelT, tessellation: 14 }, scene)
      w.rotation.z = Math.PI / 2
      w.position.set(s * P.track / 2, P.wheelR * (z === frontZ ? 0.85 : 1), z)
      dark.push(w)
    }
  }
  // the handlebar, foam-grip thick, and the axles
  tube(new Vector3(-P.handleW / 2 - 0.02, hy, hz), new Vector3(P.handleW / 2 + 0.02, hy, hz), 0.018)
  tube(new Vector3(-P.track / 2, P.wheelR, rearZ), new Vector3(P.track / 2, P.wheelR, rearZ), 0.008)
  tube(new Vector3(-P.track / 2, P.wheelR * 0.85, frontZ), new Vector3(P.track / 2, P.wheelR * 0.85, frontZ), 0.008)

  const b = Mesh.MergeMeshes(body, true, true)
  const d = Mesh.MergeMeshes(dark, true, true)
  if (!b || !d) return null
  b.name = `${name}.body`
  d.name = `${name}.dark`
  const bm = new StandardMaterial(`${name}.body`, scene)
  bm.diffuseColor = new Color3(1, 1, 1)
  bm.specularColor.set(0.05, 0.05, 0.05)
  bm.backFaceCulling = false
  b.material = bm
  const dm = new StandardMaterial(`${name}.dark`, scene)
  dm.diffuseColor = new Color3(0.08, 0.08, 0.085)
  dm.specularColor.set(0.15, 0.15, 0.15)
  d.material = dm
  return { body: b, dark: d }
}
