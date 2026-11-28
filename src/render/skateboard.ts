/**
 * A skateboard for the strangers who ride one (render/crowd-baked.ts): a deck with kicked-up tails, two trucks and four
 * wheels. Two merged meshes — the deck (tinted per instance) and the trucks and wheels — built along the body's x axis
 * (a skater stands side-on to the way the board rolls), y up, the ground at y = 0.
 */
import { MeshBuilder } from '@babylonjs/core/Meshes/meshBuilder'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { Color3 } from '@babylonjs/core/Maths/math.color'
import { StandardMaterial } from '@babylonjs/core/Materials/standardMaterial'
import type { Scene } from '@babylonjs/core/scene'

/** tunables (metres) */
export const BOARD = {
  len: 0.62, wid: 0.21, thick: 0.014,   // the flat middle of the deck
  tail: 0.14, kick: 0.3,               // each tail's length, and its tilt up (radians)
  wheelR: 0.028, wheelW: 0.035, truckW: 0.17, truckH: 0.045,
  base: 0.4,                           // between the trucks' axles
}

/** The deck's top over the ground. */
export const BOARD_TOP = BOARD.wheelR * 2 + BOARD.truckH * 0.6 + BOARD.thick

export function buildSkateboard(scene: Scene, name: string): { deck: Mesh; gear: Mesh } | null {
  const B = BOARD
  const deckY = BOARD_TOP - B.thick / 2
  const deck: Mesh[] = []
  const gear: Mesh[] = []
  const mid = MeshBuilder.CreateBox(`${name}.mid`, { width: B.len, height: B.thick, depth: B.wid }, scene)
  mid.position.y = deckY
  deck.push(mid)
  for (const s of [-1, 1]) {
    const t = MeshBuilder.CreateBox(`${name}.tail`, { width: B.tail, height: B.thick, depth: B.wid * 0.92 }, scene)
    t.rotation.z = s * B.kick
    t.position.set(s * (B.len / 2 + Math.cos(B.kick) * B.tail / 2 - 0.004), deckY + Math.sin(B.kick) * B.tail / 2, 0)
    deck.push(t)
    // a truck: a hanger across under the deck and its two wheels
    const ax = s * B.base / 2
    const hanger = MeshBuilder.CreateBox(`${name}.truck`, { width: 0.04, height: B.truckH, depth: B.truckW }, scene)
    hanger.position.set(ax, B.wheelR * 2 + B.truckH / 2 - 0.01, 0)
    gear.push(hanger)
    for (const k of [-1, 1]) {
      const w = MeshBuilder.CreateCylinder(`${name}.wheel`, { diameter: B.wheelR * 2, height: B.wheelW, tessellation: 10 }, scene)
      w.rotation.x = Math.PI / 2
      w.position.set(ax, B.wheelR, k * (B.truckW / 2 + B.wheelW / 2))
      gear.push(w)
    }
  }
  const d = Mesh.MergeMeshes(deck, true, true)
  const g = Mesh.MergeMeshes(gear, true, true)
  if (!d || !g) return null
  d.name = `${name}.deck`
  g.name = `${name}.gear`
  const dm = new StandardMaterial(`${name}.deck`, scene)
  dm.diffuseColor = new Color3(1, 1, 1)
  dm.specularColor.set(0.1, 0.1, 0.1)
  d.material = dm
  const gm = new StandardMaterial(`${name}.gear`, scene)
  gm.diffuseColor = new Color3(0.78, 0.76, 0.7)
  gm.specularColor.set(0.4, 0.4, 0.4)
  g.material = gm
  return { deck: d, gear: g }
}
