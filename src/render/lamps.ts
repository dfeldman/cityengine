/**
 * The traffic lights' LIVE lamps (2026-09-29). The signal models used to have every lens lit at once — red, amber
 * and green together — which was scenery; now the lights are timed (sim/signals.ts) and the rider has to read
 * them, so the models' lenses are dark and this lights the one that is on, for every head the renderer drew.
 *
 * Three instanced emissive discs (red, amber, green), each placed over the lens that should be lit, rebuilt a few
 * times a second — a few hundred heads at most, so the cost is nothing.
 */
import { Matrix, Quaternion, Vector3 } from '@babylonjs/core/Maths/math.vector'
import { Color3 } from '@babylonjs/core/Maths/math.color'
import { CreateDisc } from '@babylonjs/core/Meshes/Builders/discBuilder'
import { CreatePlane } from '@babylonjs/core/Meshes/Builders/planeBuilder'
import { DynamicTexture } from '@babylonjs/core/Materials/Textures/dynamicTexture'
import { StandardMaterial } from '@babylonjs/core/Materials/standardMaterial'
import type { Mesh } from '@babylonjs/core/Meshes/mesh'
import type { Scene } from '@babylonjs/core/scene'
import type { Aspect } from '../sim/signals.ts'
import { signalFor } from './signal-models.ts'

type V3 = [number, number, number]

/** One signal head: the approach it controls, and where its red, amber and green lenses are (world). */
export interface SignalHead {
  nodeId: number
  edgeId: number
  /** the way the head faces (the model's +z), radians */
  facing: number
  scale: number
  /** traffic: red, amber, green. ped: stop, walk, and (US) the countdown */
  at: V3[]
  /** a pedestrian head (its `edgeId` is the carriageway it crosses), and which standard */
  ped?: 'us' | 'fr'
}

/** What a pedestrian head shows (Signals.walk). */
export type Walk = { state: 'walk' | 'clear' | 'stop'; left: number }

/**
 * The lenses of each region's signal model, in the model's own frame (render/models.ts: it faces +z), red first.
 * Must match `trafficLight`, `trafficLightParis`, `trafficLightMast` and `signalHead` there.
 */
export function signalLamps(style: string | undefined, half: number, reach: number): { scale: number; at: V3[]; facing: number; ped?: 'us' | 'fr' }[] {
  const own = signalFor(style, half, reach)
  if (own) return own.lamps.map((l) => ({ scale: l.scale, at: l.at, facing: l.facing, ped: l.kind === 'ped' ? l.look : undefined }))
  // the plain post (models.ts trafficLight): lamp boxes at 3.66 / 3.35 / 3.04, fronts at z 0.15
  return [{ scale: 0.95, facing: 0, at: [[0, 3.66, 0.156], [0, 3.35, 0.156], [0, 3.04, 0.156]] }]
}

const COLOURS: [Aspect, Color3][] = [
  ['red', new Color3(1, 0.12, 0.08)], ['amber', new Color3(1, 0.62, 0.05)], ['green', new Color3(0.2, 1, 0.45)],
]

/** pedestrian symbols, drawn once on a canvas: lit colour on the dark lens */
type Icon = 'usHand' | 'usWalk' | 'frStop' | 'frWalk'
const ICON_COLOUR: Record<Icon, string> = { usHand: '#ff8a1f', usWalk: '#f2f6ff', frStop: '#ff2a1a', frWalk: '#2cff70' }
/** the US countdown runs down from PED_CLEAR; one mesh per number */
const COUNT_MAX = 12

function drawIcon(ctx: CanvasRenderingContext2D, icon: Icon, n: number): void {
  ctx.fillStyle = '#060606'
  ctx.fillRect(0, 0, n, n)
  ctx.fillStyle = ctx.strokeStyle = ICON_COLOUR[icon]
  ctx.lineCap = 'round'
  ctx.lineJoin = 'round'
  const u = n / 64
  if (icon === 'usHand') {
    // a raised palm: the palm, four fingers, the thumb out to the side
    ctx.beginPath(); ctx.roundRect(19 * u, 28 * u, 26 * u, 24 * u, 6 * u); ctx.fill()
    for (let i = 0; i < 4; i++) { ctx.beginPath(); ctx.roundRect((19 + i * 6.8) * u, (12 + (i === 0 || i === 3 ? 4 : 0)) * u, 5.4 * u, 22 * u, 2.7 * u); ctx.fill() }
    ctx.lineWidth = 5.5 * u; ctx.beginPath(); ctx.moveTo(44 * u, 44 * u); ctx.lineTo(52 * u, 30 * u); ctx.stroke()
    return
  }
  // a figure: head, body, arms and legs
  const walking = icon !== 'frStop'
  ctx.beginPath(); ctx.arc(32 * u, 11 * u, 6 * u, 0, Math.PI * 2); ctx.fill()
  ctx.lineWidth = 7 * u
  const line = (pts: number[]): void => { ctx.beginPath(); ctx.moveTo(pts[0] * u, pts[1] * u); for (let i = 2; i < pts.length; i += 2) ctx.lineTo(pts[i] * u, pts[i + 1] * u); ctx.stroke() }
  if (walking) {
    line([31, 21, 29, 38])                    // body, leaning
    line([20, 32, 26, 22, 37, 24, 43, 33])    // arms swinging
    line([18, 58, 23, 46, 29, 38, 36, 47, 44, 57])   // legs striding
  } else {
    line([32, 21, 32, 38])
    line([24, 37, 25, 24, 39, 24, 40, 37])    // arms hanging
    line([27, 59, 28, 39, 36, 39, 37, 59])    // legs together
  }
}

function iconMesh(scene: Scene, name: string, size: number, draw: (ctx: CanvasRenderingContext2D, n: number) => void): Mesh {
  const tex = new DynamicTexture(`lamp:${name}`, { width: 64, height: 64 }, scene, true)
  draw(tex.getContext() as unknown as CanvasRenderingContext2D, 64)
  tex.update()
  const m = CreatePlane(`lamp:${name}`, { size }, scene)
  const mat = new StandardMaterial(`lamp:${name}`, scene)
  mat.emissiveTexture = tex
  mat.diffuseColor = Color3.Black()
  mat.specularColor = Color3.Black()
  mat.disableLighting = true
  m.material = mat
  m.isPickable = false
  m.renderingGroupId = 3
  m.alwaysSelectAsActiveMesh = true
  m.setEnabled(false)
  return m
}

export class SignalLamps {
  private readonly meshes: Mesh[]
  private readonly icons: Record<Icon, Mesh>
  private readonly counts: Mesh[] = []
  private next = 0

  constructor(private readonly scene: Scene) {
    this.meshes = COLOURS.map(([name, c]) => {
      const m = CreateDisc(`lamp:${name}`, { radius: 0.105, tessellation: 12, sideOrientation: 2 }, scene)
      const mat = new StandardMaterial(`lamp:${name}`, scene)
      mat.emissiveColor = c
      mat.diffuseColor = Color3.Black()
      mat.specularColor = Color3.Black()
      mat.disableLighting = true
      mat.backFaceCulling = false
      m.material = mat
      m.isPickable = false
      m.renderingGroupId = 3
      m.alwaysSelectAsActiveMesh = true
      m.setEnabled(false)
      return m
    })
    // the US symbol cell is ~0.16 m; the French lens 0.17 m across
    this.icons = {
      usHand: iconMesh(scene, 'usHand', 0.17, (c, n) => drawIcon(c, 'usHand', n)),
      usWalk: iconMesh(scene, 'usWalk', 0.17, (c, n) => drawIcon(c, 'usWalk', n)),
      frStop: iconMesh(scene, 'frStop', 0.16, (c, n) => { drawIcon(c, 'frStop', n); round(c, n) }),
      frWalk: iconMesh(scene, 'frWalk', 0.16, (c, n) => { drawIcon(c, 'frWalk', n); round(c, n) }),
    }
  }

  /** the countdown number `k`'s mesh, made the first time it is wanted */
  private count(k: number): Mesh {
    return this.counts[k] ??= iconMesh(this.scene, `count${k}`, 0.17, (c, n) => {
      c.fillStyle = '#060606'
      c.fillRect(0, 0, n, n)
      c.fillStyle = ICON_COLOUR.usHand
      c.font = `bold ${n * 0.62}px sans-serif`
      c.textAlign = 'center'
      c.textBaseline = 'middle'
      c.fillText(String(k), n / 2, n * 0.54)
    })
  }

  /**
   * Relight every head: `heads` are all the drawn ones (City.heads), `aspect` what each approach shows now and
   * `walk` what its pedestrians see. Cheap, but only a few times a second — a light changes every few seconds.
   */
  update(now: number, heads: Iterable<SignalHead[]>, aspect: (nodeId: number, edgeId: number) => Aspect | null,
         walk?: (nodeId: number, edgeId: number) => Walk | null): void {
    if (now < this.next) return
    this.next = now + 100
    const lists: number[][] = [[], [], []]
    const icons: Record<Icon, number[]> = { usHand: [], usWalk: [], frStop: [], frWalk: [] }
    const counts: number[][] = []
    const blink = Math.floor(now / 500) % 2 === 0
    const m = new Matrix()
    const put = (into: number[], h: SignalHead, p: V3): void => {
      // the disc and the plane face −z in their own frame; turned to face the way the head does
      Matrix.ComposeToRef(new Vector3(h.scale, h.scale, h.scale), Quaternion.RotationAxis(Vector3.Up(), h.facing + Math.PI),
        new Vector3(p[0], p[1], p[2]), m)
      for (let i = 0; i < 16; i++) into.push(m.m[i])
    }
    for (const list of heads) {
      for (const h of list) {
        if (h.ped) {
          const w = walk?.(h.nodeId, h.edgeId)
          if (!w) continue
          if (h.ped === 'fr') put(w.state === 'walk' ? icons.frWalk : icons.frStop, h, w.state === 'walk' ? h.at[1] : h.at[0])
          else {
            if (w.state === 'walk') put(icons.usWalk, h, h.at[1])
            else if (w.state === 'stop' || blink) put(icons.usHand, h, h.at[0])
            if (w.state === 'clear' && h.at[2]) {
              const k = Math.min(COUNT_MAX, Math.ceil(w.left))
              put(counts[k] ??= [], h, h.at[2])
            }
          }
          continue
        }
        const a = aspect(h.nodeId, h.edgeId)
        if (!a) continue
        const k = a === 'red' ? 0 : a === 'amber' ? 1 : 2
        put(lists[k], h, h.at[k])
      }
    }
    const fill = (mesh: Mesh, data: number[] | undefined): void => {
      if (!data || data.length === 0) { mesh.thinInstanceCount = 0; mesh.setEnabled(false); return }
      mesh.thinInstanceSetBuffer('matrix', new Float32Array(data), 16)
      mesh.thinInstanceRefreshBoundingInfo(false)
      mesh.setEnabled(true)
    }
    this.meshes.forEach((mesh, k) => fill(mesh, lists[k]))
    for (const icon of Object.keys(icons) as Icon[]) fill(this.icons[icon], icons[icon])
    this.counts.forEach((mesh, k) => fill(mesh, counts[k]))
    counts.forEach((data, k) => { if (data.length && !this.counts[k]) fill(this.count(k), data) })
  }
}

/** a round lens: everything outside the circle back to the dark housing */
function round(c: CanvasRenderingContext2D, n: number): void {
  c.fillStyle = '#060606'
  c.beginPath(); c.rect(0, 0, n, n); c.arc(n / 2, n / 2, n * 0.48, 0, Math.PI * 2, true); c.fill('evenodd')
}
