/**
 * UNOCCUPIED BIKES: a bike standing on its own in the street, upright, nobody on it (owner, 2026-11-29: "it can just be
 * standing up straight with no person"). The avatar kit's own bike, built to the player's measurements, so the one the
 * player walks up to is the one they then ride, and the one they leave behind on a swap (render/rider.ts `swapBike`) is
 * the same model they were on. A game places them through ModeHost.standingBike; the engine adopts the player's old bike
 * on a swap. In group 3 with the city, like the rider.
 */
import { Color3, Quaternion, type Scene, type TransformNode } from '@babylonjs/core'
import { Bike, type BikeFit } from 'avatarkit'

export interface BikeSpot { x: number; z: number; heading: number }
export interface BikeLook { frame: string; accent?: string }
export interface StandingBike {
  readonly spot: BikeSpot
  move(spot: BikeSpot): void
  recolour(look: BikeLook): void
  remove(): void
}

export const STANDING_TUNE = {
  /** the kit bike's root is at the contact patch: this far above the ground, m */
  lift: 0.05,
}

let seq = 0

export class StandingBikes {
  private readonly all = new Set<StandingBike>()
  constructor(private readonly scene: Scene, private readonly groundY: (x: number, z: number) => number,
              private readonly fit: () => BikeFit | null) {}

  get count(): number { return this.all.size }

  /** a new bike standing at `spot` (built once the player's measurements are known: a moment after start) */
  place(spot: BikeSpot, look: BikeLook): StandingBike {
    let node: TransformNode | null = null
    let bike: Bike | null = null
    let gone = false
    let cur = { ...spot }
    let colour = look
    const self: StandingBike = {
      get spot() { return cur },
      move: (s) => { cur = { ...s }; if (node) this.put(node, cur) },
      recolour: (l) => { colour = l; if (node) paint(node, l) },
      remove: () => { gone = true; this.all.delete(self); bike?.dispose() },
    }
    this.all.add(self)
    const build = (): void => {
      if (gone) return
      const f = this.fit()
      if (!f) { setTimeout(build, 500); return }
      bike = new Bike(this.scene, f, { name: `standingBike${++seq}`, color: colour.frame, accent: colour.accent ?? '#f6f3ea' })
      node = bike.root
      for (const m of bike.getMeshes()) m.renderingGroupId = 3
      paint(node, colour)
      this.put(node, cur)
    }
    build()
    return self
  }

  /** take over a bike the rider let go of (render/rider.ts `swapBike` / `releaseParked`): it stays where it stands */
  adopt(node: TransformNode, spot: BikeSpot): StandingBike {
    let cur = { ...spot }
    node.parent = null
    for (const m of node.getChildMeshes()) m.renderingGroupId = 3
    this.put(node, cur)
    const self: StandingBike = {
      get spot() { return cur },
      move: (s) => { cur = { ...s }; this.put(node, cur) },
      recolour: (l) => paint(node, l),
      remove: () => { this.all.delete(self); node.dispose(false, true) },
    }
    this.all.add(self)
    return self
  }

  /** upright, on the ground, facing `heading` */
  private put(node: TransformNode, s: BikeSpot): void {
    node.position.set(s.x, this.groundY(s.x, s.z) + STANDING_TUNE.lift, s.z)
    node.rotationQuaternion = Quaternion.RotationYawPitchRoll(s.heading, 0, 0)
  }
}

/** the kit's frame and accent are one material each (`<name>.frame`, `<name>.accent`), as render/rider.ts recolours them */
function paint(node: TransformNode, l: BikeLook): void {
  for (const m of node.getChildMeshes()) {
    const mat = m.material as { name?: string; diffuseColor?: Color3 } | null
    if (!mat?.diffuseColor || !mat.name) continue
    if (mat.name.endsWith('.frame')) mat.diffuseColor = Color3.FromHexString(l.frame)
    else if (l.accent && mat.name.endsWith('.accent')) mat.diffuseColor = Color3.FromHexString(l.accent)
  }
}
