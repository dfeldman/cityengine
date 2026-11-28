/**
 * A manual wheelchair for the strangers (render/crowd-baked.ts seats a baked body in it): big rear wheels with push
 * rims, small front casters, a sling seat and back, footplate, push handles. Two merged meshes — the frame (tinted per
 * instance) and the dark parts (tyres, seat, back) — built in the body's own frame: +z forward, y up, feet on y = 0.
 */
import { MeshBuilder } from '@babylonjs/core/Meshes/meshBuilder'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { Vector3 } from '@babylonjs/core/Maths/math.vector'
import { Color3 } from '@babylonjs/core/Maths/math.color'
import { StandardMaterial } from '@babylonjs/core/Materials/standardMaterial'
import type { Scene } from '@babylonjs/core/scene'

/** tunables (metres) */
export const CHAIR = {
  seatY: 0.5,        // top of the seat cushion
  seatW: 0.42, seatD: 0.42, seatT: 0.05,
  backH: 0.42, backLean: 0.12,
  wheelR: 0.3, tyre: 0.022, wheelX: 0.29, wheelBack: 0.06,   // rear axle behind the seat's centre
  rimInset: 0.03,
  casterR: 0.075, casterFwd: 0.42, casterX: 0.2,
  tube: 0.012,
  footY: 0.09, footFwd: 0.42, footW: 0.3, footD: 0.14,
  handleH: 0.9,
}

/**
 * Build in the body's frame: the seat's centre over (`cx`, `cz`). `footFwd` is where the sat body's feet are (z),
 * so the footplate sits under them.
 */
export function buildWheelchair(scene: Scene, name: string, cx: number, cz: number, feetZ?: number): { frame: Mesh; dark: Mesh } | null {
  const C = CHAIR
  const frame: Mesh[] = []
  const dark: Mesh[] = []
  const tube = (a: Vector3, b: Vector3, r = C.tube): void => {
    frame.push(MeshBuilder.CreateTube(`${name}.t`, { path: [a, b], radius: r, tessellation: 6, cap: Mesh.CAP_ALL }, scene))
  }
  const sy = C.seatY - C.seatT
  const front = cz + C.seatD / 2
  const back = cz - C.seatD / 2
  const fz = feetZ !== undefined ? Math.max(front + 0.08, feetZ) : cz + C.footFwd
  // seat and back (dark sling)
  const seat = MeshBuilder.CreateBox(`${name}.seat`, { width: C.seatW, height: C.seatT, depth: C.seatD }, scene)
  seat.position.set(cx, sy + C.seatT / 2, cz)
  dark.push(seat)
  const backrest = MeshBuilder.CreateBox(`${name}.back`, { width: C.seatW, height: C.backH, depth: 0.03 }, scene)
  backrest.position.set(cx, C.seatY + C.backH / 2, back - C.backLean / 2)
  backrest.rotation.x = -Math.atan2(C.backLean, C.backH)
  dark.push(backrest)
  for (const s of [-1, 1]) {
    const x = cx + s * (C.seatW / 2 + 0.01)
    // side rails: seat, back post up to a push handle, down the front to the caster and footplate
    const postTop = new Vector3(x, C.handleH, back - C.backLean - 0.02)
    tube(new Vector3(x, sy, back), new Vector3(x, sy, front))
    tube(new Vector3(x, sy, back), postTop)
    tube(postTop, new Vector3(x, C.handleH, back - C.backLean - 0.12), 0.016)
    tube(new Vector3(x, sy, front), new Vector3(cx + s * C.casterX, C.casterR * 2 + 0.05, cz + C.casterFwd))
    tube(new Vector3(x, sy, front), new Vector3(cx + s * C.footW / 2, C.footY, fz))
    // caster fork and wheel
    const cxw = cx + s * C.casterX
    tube(new Vector3(cxw, C.casterR * 2 + 0.05, cz + C.casterFwd), new Vector3(cxw, C.casterR, cz + C.casterFwd - 0.03))
    const caster = MeshBuilder.CreateCylinder(`${name}.caster`, { diameter: C.casterR * 2, height: 0.025, tessellation: 12 }, scene)
    caster.rotation.z = Math.PI / 2
    caster.position.set(cxw, C.casterR, cz + C.casterFwd - 0.03)
    dark.push(caster)
    // rear wheel: tyre, hub, a few spokes, push rim
    const wx = cx + s * C.wheelX
    const az = cz - C.wheelBack
    const tyre = MeshBuilder.CreateTorus(`${name}.tyre`, { diameter: (C.wheelR - C.tyre) * 2, thickness: C.tyre * 2, tessellation: 28 }, scene)
    tyre.rotation.z = Math.PI / 2
    tyre.position.set(wx, C.wheelR, az)
    dark.push(tyre)
    const rim = MeshBuilder.CreateTorus(`${name}.rim`, { diameter: (C.wheelR - C.tyre * 2.2) * 2, thickness: 0.012, tessellation: 28 }, scene)
    rim.rotation.z = Math.PI / 2
    rim.position.set(wx, C.wheelR, az)
    frame.push(rim)
    const push = MeshBuilder.CreateTorus(`${name}.push`, { diameter: (C.wheelR - 0.04) * 2, thickness: 0.014, tessellation: 24 }, scene)
    push.rotation.z = Math.PI / 2
    push.position.set(wx + s * C.rimInset, C.wheelR, az)
    frame.push(push)
    for (let k = 0; k < 6; k++) {
      const a = (k / 6) * Math.PI
      const dz = Math.cos(a) * (C.wheelR - C.tyre * 2), dy = Math.sin(a) * (C.wheelR - C.tyre * 2)
      tube(new Vector3(wx, C.wheelR - dy, az - dz), new Vector3(wx, C.wheelR + dy, az + dz), 0.004)
    }
    // axle to the frame
    tube(new Vector3(wx, C.wheelR, az), new Vector3(x, C.wheelR, az), 0.014)
    tube(new Vector3(x, C.wheelR, az), new Vector3(x, sy, az), 0.014)
  }
  // cross brace and footplate
  tube(new Vector3(cx - C.seatW / 2, sy, cz), new Vector3(cx + C.seatW / 2, sy, cz))
  const foot = MeshBuilder.CreateBox(`${name}.foot`, { width: C.footW, height: 0.015, depth: C.footD }, scene)
  foot.position.set(cx, C.footY, fz)
  frame.push(foot)

  const f = Mesh.MergeMeshes(frame, true, true)
  const d = Mesh.MergeMeshes(dark, true, true)
  if (!f || !d) return null
  f.name = `${name}.frame`
  d.name = `${name}.dark`
  const fm = new StandardMaterial(`${name}.frame`, scene)
  fm.diffuseColor = new Color3(1, 1, 1)
  fm.specularColor.set(0.5, 0.5, 0.5)
  fm.specularPower = 48
  f.material = fm
  const dm = new StandardMaterial(`${name}.dark`, scene)
  dm.diffuseColor = new Color3(0.07, 0.07, 0.075)
  dm.specularColor.set(0.06, 0.06, 0.06)
  d.material = dm
  return { frame: f, dark: d }
}
