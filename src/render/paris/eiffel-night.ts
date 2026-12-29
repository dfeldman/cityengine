/**
 * THE EIFFEL TOWER AFTER DARK (owner, 2026-12-11: the classic Paris sights in the sky): the beacon on the top, four
 * beams turning slowly over the city, and the SPARKLE — thousands of white bulbs flashing at random all over the
 * tower for five minutes (in life on the hour; here every SPARKLE_PERIOD of the ride, the first soon after the start).
 *
 * Two copies of the same three meshes:
 *   FAR   children of the skyline stand-in (`skyline:Tour Eiffel`, render/landmarks.ts), so they ride its per-frame
 *         camera-relative shrink and its boost: from the Marais the beams sweep exactly where the stand-in's top is.
 *         Group 0 like the stand-in — the city draws over them, so they show only against the sky.
 *   NEAR  at the tower's own point, group 3 with the city, shown whenever the stand-in has given way to the real model.
 * Built only at dusk and night (NIGHT ≥ ON_NIGHT); by day nothing exists. Everything is additive, no depth writes.
 *
 * Geometry is in the tower's frame turned 45° (the T of ./landmarks/paris/eiffel-tower.ts); the sparkle's spread is
 * symmetric under quarter turns, so the stand-in's own extra turn does not matter.
 */
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { TransformNode } from '@babylonjs/core/Meshes/transformNode'
import { VertexData } from '@babylonjs/core/Meshes/mesh.vertexData'
import { ShaderMaterial } from '@babylonjs/core/Materials/shaderMaterial'
import { Effect } from '@babylonjs/core/Materials/effect'
import { Constants } from '@babylonjs/core/Engines/constants'
import { Vector2, Vector3 } from '@babylonjs/core/Maths/math.vector'
import { Color3 } from '@babylonjs/core/Maths/math.color'
import type { Scene } from '@babylonjs/core/scene'
import { Projection } from '../../city/geo.ts'
import { NIGHT } from '../facade-material.ts'
import { half, legW } from '../landmarks/paris/eiffel-tower-full.ts'

// ---- tunables ----
const TOWER: [number, number] = [48.85826, 2.2945]      // the manifest's point (public/landmarks/paris.json)
const STAND_IN = 'skyline:Tour Eiffel'
const ON_NIGHT = 0.5             // NIGHT at or over this (dusk 0.55, night 1) lights it
// the beacon
const BEACON_Y = 312             // m over the tower's foot
const BEAMS = 4                  // evenly round
const BEAM_TURN = 40             // s per turn
const BEAM_LEN = 6000            // m
const BEAM_HALF = 0.9            // the cone's half-angle, degrees
const BEAM_TILT = 1.2            // above level, degrees
const BEAM_FADE = 1800           // m: the beam's brightness falls to 1/e this far out
const BEAM_GAIN = 0.32
/** the beam fades out between these distances from the eye, before the camera's far plane (1400 m) cuts it */
const BEAM_CLIP: [number, number] = [900, 1350]
const BEAM_COLOUR: [number, number, number] = [1.0, 0.9, 0.72]
const LAMP_SIZE = 2.2            // m, the beacon's own glow ...
const LAMP_MIN_PX = 3            // ... never under this many pixels
const LAMP_FLASH = 3.5           // its glow × this when a beam points at the eye
const LAMP_FLASH_SHARP = 60      // how narrow that flash is (cos^N)
// the sparkle
const SPARKLE_N = 2600
const SPARKLE_SIZE = 0.9         // m, one bulb's glow
const SPARKLE_MIN_PX = 1.6
const SPARKLE_RATE: [number, number] = [1.2, 2.6]   // flashes a second
const SPARKLE_DUTY = 0.13        // share of each cycle a bulb is lit
const SPARKLE_GAIN = 1.1
/** a bulb held at SPARKLE_MIN_PX (far off) is dimmed toward its true size's share, × this, but never under 0.3: crowded, they read as a white smear */
const SPARKLE_DIM_FAR = 2.5
const SPARKLE_COLOUR: [number, number, number] = [0.85, 0.92, 1.0]
const SPARKLE_PERIOD = 900       // s between the starts of two sparkles
const SPARKLE_ON = 300           // s it lasts
const SPARKLE_FIRST = 30         // s into the ride the first starts
const SPARKLE_RAMP = 1.5         // s to come on / go off

const BEAM_VS = `
precision highp float;
attribute vec3 position;
attribute vec3 normal;
attribute vec2 uv;
uniform mat4 world;
uniform mat4 viewProjection;
varying vec3 vW;
varying vec3 vN;
varying float vAlong;
void main(void) {
  vec4 wp = world * vec4(position, 1.0);
  vW = wp.xyz;
  vN = normalize(mat3(world) * normal);
  vAlong = uv.x;
  gl_Position = viewProjection * wp;
}
`
const BEAM_FS = `
precision highp float;
varying vec3 vW;
varying vec3 vN;
varying float vAlong;
uniform vec3 eye;
uniform vec3 colour;
uniform float gain;
uniform vec2 clip;
void main(void) {
  float face = abs(dot(vN, normalize(eye - vW)));   // 1 across the beam's middle, 0 at its edges
  float k = gain * exp(-vAlong) * face * face * (1.0 - smoothstep(clip.x, clip.y, distance(eye, vW)));
  gl_FragColor = vec4(colour * k, 1.0);
}
`
const DOT_VS = `
precision highp float;
attribute vec3 position;
attribute vec2 uv;
attribute vec4 color;              // seed, flashes a second (0 = always lit), size m, duty
uniform mat4 world;
uniform mat4 viewProjection;
uniform mat4 projection;
uniform vec2 screen;
uniform float time;
uniform float minPx;
uniform float dimFar;
varying vec2 vUV;
varying float vOn;
void main(void) {
  vec4 c = viewProjection * world * vec4(position, 1.0);
  float scale = length(world[0].xyz);
  float w = color.z * scale * projection[1][1], s = max(w, 2.0 * minPx / screen.y * c.w);
  c.xy += uv * s * vec2(screen.y / screen.x, 1.0);
  gl_Position = c;
  vUV = uv;
  vOn = color.y > 0.0 ? step(fract(time * color.y + color.x), color.w) * clamp(dimFar * w / s, 0.3, 1.0) : 1.0;

}
`
const DOT_FS = `
precision highp float;
varying vec2 vUV;
varying float vOn;
uniform vec3 colour;
uniform float gain;
void main(void) {
  float k = pow(max(0.0, 1.0 - length(vUV)), 2.0) * vOn * gain;
  if (k <= 0.0) discard;
  gl_FragColor = vec4(colour * k, 1.0);
}
`

function additive(m: ShaderMaterial): ShaderMaterial {
  m.alphaMode = Constants.ALPHA_ONEONE
  m.disableDepthWrite = true
  m.backFaceCulling = false
  m.depthFunction = Constants.LEQUAL
  return m
}

let registered = false
function materials(scene: Scene): { beam: ShaderMaterial; dot: () => ShaderMaterial } {
  if (!registered) {
    Effect.ShadersStore['eiffelBeamVertexShader'] = BEAM_VS
    Effect.ShadersStore['eiffelBeamFragmentShader'] = BEAM_FS
    Effect.ShadersStore['eiffelDotVertexShader'] = DOT_VS
    Effect.ShadersStore['eiffelDotFragmentShader'] = DOT_FS
    registered = true
  }
  const beam = additive(new ShaderMaterial('eiffelBeam', scene, { vertex: 'eiffelBeam', fragment: 'eiffelBeam' }, {
    attributes: ['position', 'normal', 'uv'], uniforms: ['world', 'viewProjection', 'eye', 'colour', 'gain', 'clip'], needAlphaBlending: true }))
  const dot = (): ShaderMaterial => additive(new ShaderMaterial('eiffelDot', scene, { vertex: 'eiffelDot', fragment: 'eiffelDot' }, {
    attributes: ['position', 'uv', 'color'],
    uniforms: ['world', 'viewProjection', 'projection', 'screen', 'time', 'minPx', 'dimFar', 'colour', 'gain'], needAlphaBlending: true }))
  return { beam, dot }
}

/** the tower's frame turned 45°, as the skyline model's T */
const C = Math.SQRT1_2
const T = (x: number, y: number, z: number): [number, number, number] => [(x + z) * C, y, (z - x) * C]

/** BEAMS cones from the origin, level-ish, about the y axis; uv.x is the distance out in units of BEAM_FADE */
function beamData(): VertexData {
  const pos: number[] = [], nor: number[] = [], uv: number[] = [], idx: number[] = []
  const SIDES = 10, rings = [0, 0.01, 0.05, 0.2, 0.5, 1]
  const tan = Math.tan(BEAM_HALF * Math.PI / 180), tilt = BEAM_TILT * Math.PI / 180
  for (let b = 0; b < BEAMS; b++) {
    const a = (b / BEAMS) * Math.PI * 2
    const d = new Vector3(Math.sin(a) * Math.cos(tilt), Math.sin(tilt), Math.cos(a) * Math.cos(tilt))
    const p = Vector3.Cross(d, Vector3.Up()).normalize(), q = Vector3.Cross(p, d).normalize()
    const base = pos.length / 3
    for (const s of rings) {
      const r = 0.6 + s * BEAM_LEN * tan
      for (let j = 0; j < SIDES; j++) {
        const t = (j / SIDES) * Math.PI * 2
        const n = p.scale(Math.cos(t)).add(q.scale(Math.sin(t)))
        pos.push(d.x * s * BEAM_LEN + n.x * r, d.y * s * BEAM_LEN + n.y * r, d.z * s * BEAM_LEN + n.z * r)
        nor.push(n.x, n.y, n.z)
        uv.push((s * BEAM_LEN) / BEAM_FADE, 0)
      }
    }
    for (let i = 0; i < rings.length - 1; i++) for (let j = 0; j < SIDES; j++) {
      const a0 = base + i * SIDES + j, a1 = base + i * SIDES + (j + 1) % SIDES, b0 = a0 + SIDES, b1 = a1 + SIDES
      idx.push(a0, b0, a1, a1, b0, b1)
    }
  }
  const v = new VertexData()
  v.positions = pos; v.normals = nor; v.uvs = uv; v.indices = idx
  return v
}

/** camera-facing dots: each a quad of four corners sharing its centre */
function dotData(points: { p: [number, number, number]; c: [number, number, number, number] }[]): VertexData {
  const pos: number[] = [], uv: number[] = [], col: number[] = [], idx: number[] = []
  for (const { p, c } of points) {
    const b = pos.length / 3
    for (const [u, w] of [[-1, -1], [1, -1], [1, 1], [-1, 1]]) { pos.push(...p); uv.push(u, w); col.push(...c) }
    idx.push(b, b + 1, b + 2, b, b + 2, b + 3)
  }
  const v = new VertexData()
  v.positions = pos; v.uvs = uv; v.colors = col; v.indices = idx
  return v
}

/** SPARKLE_N bulbs over the tower's outer faces, evenly by area: the four legs below the second floor, the shaft above */
function bulbs(r: () => number): { p: [number, number, number]; c: [number, number, number, number] }[] {
  const out: { p: [number, number, number]; c: [number, number, number, number] }[] = []
  while (out.length < SPARKLE_N) {
    const y = 2 + r() * (BEACON_Y - 6), h = half(y)
    const shaft = y > 115.7
    const width = shaft ? 2 * h : 2 * Math.min(h, legW(y))       // what of the face is iron at this height
    if (r() * 125 > width) continue
    const z = shaft ? (r() * 2 - 1) * h : (r() < 0.5 ? -1 : 1) * (h - r() * Math.min(h, legW(y)))
    const face = Math.floor(r() * 4)
    const [x, zz] = face === 0 ? [h, z] : face === 1 ? [-h, z] : face === 2 ? [z, h] : [z, -h]
    out.push({ p: T(x, y, zz), c: [r(), SPARKLE_RATE[0] + r() * (SPARKLE_RATE[1] - SPARKLE_RATE[0]), SPARKLE_SIZE, SPARKLE_DUTY] })
  }
  return out
}

interface Lit { root: TransformNode; beams: Mesh; sparkle: Mesh; lamp: Mesh }

export class EiffelNight {
  private readonly sets: Lit[] = []
  private readonly near: Lit
  private far: Lit | null = null
  private readonly beamMat: ShaderMaterial
  private readonly sparkMat: ShaderMaterial
  private readonly lampMat: ShaderMaterial
  private readonly beamV = beamData()
  private readonly sparkV: VertexData
  private readonly lampV = dotData([{ p: [0, BEACON_Y, 0], c: [0, 0, LAMP_SIZE, 1] }])
  private t = 0
  private readonly base: Vector3

  /** null by day: nothing to light */
  static create(scene: Scene, origin: { lat: number; lon: number }, heightAt: (x: number, z: number) => number): EiffelNight | null {
    return NIGHT >= ON_NIGHT ? new EiffelNight(scene, origin, heightAt) : null
  }

  private constructor(private readonly scene: Scene, origin: { lat: number; lon: number }, heightAt: (x: number, z: number) => number) {
    const q = new Projection(origin).toLocal({ lat: TOWER[0], lon: TOWER[1] })
    this.base = new Vector3(q.x, heightAt(q.x, q.z), q.z)
    let seed = 20261211
    const r = (): number => { seed = (seed * 1664525 + 1013904223) >>> 0; return seed / 4294967296 }
    this.sparkV = dotData(bulbs(r))
    const M = materials(scene)
    this.beamMat = M.beam
    this.beamMat.setColor3('colour', new Color3(...BEAM_COLOUR))
    this.beamMat.setVector2('clip', new Vector2(...BEAM_CLIP))
    this.sparkMat = M.dot()
    this.sparkMat.setFloat('minPx', SPARKLE_MIN_PX)
    this.sparkMat.setFloat('dimFar', SPARKLE_DIM_FAR)
    this.sparkMat.setColor3('colour', new Color3(...SPARKLE_COLOUR))
    this.lampMat = M.dot()
    this.lampMat.setFloat('minPx', LAMP_MIN_PX)
    this.lampMat.setFloat('dimFar', 1)
    this.lampMat.setColor3('colour', new Color3(...BEAM_COLOUR))
    const root = new TransformNode('eiffelNight:near', scene)
    root.position.copyFrom(this.base)
    this.near = this.build(root, 3)
    ;(window as unknown as { __eiffelNight?: EiffelNight }).__eiffelNight = this
  }

  private build(root: TransformNode, group: number): Lit {
    const mk = (name: string, v: VertexData, mat: ShaderMaterial): Mesh => {
      const m = new Mesh(`${root.name}:${name}`, this.scene)
      v.applyToMesh(m)
      m.material = mat
      m.parent = root
      m.renderingGroupId = group
      m.isPickable = false
      m.alwaysSelectAsActiveMesh = true
      return m
    }
    const beams = mk('beams', this.beamV, this.beamMat)
    beams.position.y = BEACON_Y
    const s: Lit = { root, beams, sparkle: mk('sparkle', this.sparkV, this.sparkMat), lamp: mk('lamp', this.lampV, this.lampMat) }
    this.sets.push(s)
    return s
  }

  /** whether the sparkle is on now, and how far up its ramp */
  sparkleLevel(t = this.t): number {
    if (t < SPARKLE_FIRST) return 0
    const u = (t - SPARKLE_FIRST) % SPARKLE_PERIOD
    return Math.max(0, Math.min(1, u / SPARKLE_RAMP, (SPARKLE_ON - u) / SPARKLE_RAMP))
  }

  /** for shots: put the ride clock into the middle of a sparkle */
  sparkleNow(): void { if (this.sparkleLevel() === 0) this.t = SPARKLE_FIRST + SPARKLE_ON / 2 }

  update(dt: number): void {
    this.t += dt
    // the stand-in arrives with the skyline; the far set rides it from then on
    if (!this.far) {
      const s = this.scene.getMeshByName(STAND_IN)
      if (s) this.far = this.build(s as unknown as TransformNode, 0)
    }
    const standIn = this.far ? (this.far.root as unknown as Mesh).isEnabled(false) : false
    this.near.root.setEnabled(!standIn)
    const cam = this.scene.activeCamera
    if (!cam) return
    const eye = cam.globalPosition
    const spin = (this.t / BEAM_TURN) * Math.PI * 2
    const sp = this.sparkleLevel()
    const eng = this.scene.getEngine()
    const screen = new Vector2(eng.getRenderWidth(), eng.getRenderHeight())
    this.beamMat.setVector3('eye', eye)
    this.beamMat.setFloat('gain', BEAM_GAIN * Math.min(1, NIGHT))
    // the lamp flares as a beam swings past the eye (the bearing from the tower to the eye against each beam's)
    const set = standIn && this.far ? this.far : this.near
    const top = set.beams.getAbsolutePosition()
    const look = Math.atan2(eye.x - top.x, eye.z - top.z)
    const turned = set.beams.absoluteRotationQuaternion.toEulerAngles().y
    let flash = 0
    for (let b = 0; b < BEAMS; b++) flash = Math.max(flash, Math.cos(look - turned - (b / BEAMS) * Math.PI * 2))
    this.lampMat.setFloat('gain', 0.9 * (1 + LAMP_FLASH * Math.max(0, flash) ** LAMP_FLASH_SHARP))
    for (const m of [this.sparkMat, this.lampMat]) {
      m.setMatrix('projection', cam.getProjectionMatrix())
      m.setVector2('screen', screen)
      m.setFloat('time', this.t)
    }
    this.sparkMat.setFloat('gain', SPARKLE_GAIN * sp)
    for (const s of this.sets) {
      s.beams.rotation.y = spin
      s.sparkle.setEnabled(sp > 0)
    }
  }
}
