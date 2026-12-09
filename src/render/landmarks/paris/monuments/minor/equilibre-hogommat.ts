import type { MeshBuilder } from '../../../../buildings.ts'
import { box, type Rgb } from '../../../../models.ts'
import { hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { FIXED } from '../common.ts'
import { blob } from '../plaza-common.ts'
import { G, hoop, sweptTube } from './monument-kit.ts'

/*
 * L'ÉQUILIBRE (André Hogommat, 2003; OSM node/8397836795, Clichy side of the Porte de Clichy): a slim dancer welded from thin strips of brown steel (owner, 2026-12-09) poised on
 * the toes of one foot, the other leg kicked up behind, one arm flung high and back, the other low and back, the head
 * thrown forward. It stands on a tall square dark-stone pedestal in a low square planter. Wholly procedural (owner,
 * 2026-12-09: stylised modern pieces get a builder, not a GLB): the figure is swept tubes through joints traced off ONE
 * side-on Commons photograph (L'Equilibre_-_Place_Jacques_Chirac,_Clichy.jpg, CC BY-SA 4.0), in that photo's pixels
 * (image-left = the figure's front), scaled so the figure is FIG_H tall. Heights are photo ratios (the IGN lidar has no
 * return off the figure), not surveyed.
 * Frame: −z is the figure's front; x is its left-right; y up from the base, pavement at G.
 */
export const HX = 1.7
export const HZ = 1.7

// tunables (m)
const FIG_H = 2.9          // toe to raised fingertip
const PED_H = 2.0          // the dark pedestal
const PED_W = 0.72
const CAP = 0.06           // a thin top slab, a little proud
const BED = 1.7            // planter half-side
const BED_H = 0.42         // planter kerb height
const KERB = 0.18          // kerb thickness
const SPREAD = 0.13        // the limbs' sideways offset from the body's mid-plane
const BODY_R = 0.15        // torso radius at the waist (the chest 25% more)
const LEG_R = 0.115        // thigh radius at the hip, tapering to the toe
const ARM_R = 0.065        // upper-arm radius at the shoulder, tapering to the fingers
const CORE = 0.55          // the solid core's share of each part's radius (the rest is open strip-work)
const STRIPS = 7           // strips round each part
const BAR = 0.014          // strip half-thickness
const TWIST = 0.05         // radians a strip turns per 8 cm step
const HOOP_PITCH = 0.22    // a cross-hoop every this many metres along a part

const STEEL: Rgb = hex('#6b4a30')   // weathered brown steel
const PED: Rgb = hex('#3b3936')
const KERB_C: Rgb = hex('#b9b5ac')
const SOIL: Rgb = hex('#4b3c2d')

type V = [number, number, number]

// the joints in the photo's pixels: [x (right = back), y (down)], with the standing toe at FOOT
const FOOT: [number, number] = [207, 485]
const TOP_PX = 28
const J = {
  toe: [212, 484], ankle: [204, 456], knee: [150, 366], hip: [180, 302],
  hip2: [196, 296], knee2: [180, 345], ankle2: [232, 302], toe2: [247, 312],
  pelvis: [190, 292], waist: [182, 245], chest: [162, 190], neck: [128, 145], head: [104, 133],
  sh1: [146, 133], el1: [200, 86], wr1: [252, 44], tip1: [268, 30],
  sh2: [166, 160], el2: [214, 206], wr2: [262, 250], tip2: [272, 262],
} as const

function draw(q: MeshBuilder): void {
  // planter: kerbs round a soil bed
  for (const s of [-1, 1]) {
    box(q, 0, G + BED_H / 2, s * (BED - KERB / 2), BED, BED_H / 2, KERB / 2, KERB_C, FIXED)
    box(q, s * (BED - KERB / 2), G + BED_H / 2, 0, KERB / 2, BED_H / 2, BED - KERB, KERB_C, FIXED)
  }
  box(q, 0, G + BED_H - 0.08, 0, BED - KERB, 0.04, BED - KERB, SOIL, FIXED)
  // pedestal and its top slab
  box(q, 0, G + PED_H / 2, 0, PED_W / 2, PED_H / 2, PED_W / 2, PED, FIXED)
  box(q, 0, G + PED_H - CAP / 2, 0, PED_W / 2 + 0.03, CAP / 2, PED_W / 2 + 0.03, shade(PED, 1.08), FIXED)
  // the figure: each part a cage of thin steel strips round a slimmer solid core
  const s = FIG_H / (FOOT[1] - TOP_PX)
  const y0 = G + PED_H
  const P = (k: keyof typeof J, side = 0): V => [side * SPREAD, y0 + (FOOT[1] - J[k][1]) * s, (J[k][0] - FOOT[0]) * s]
  const part = (pts: V[], r: (t: number) => number): void => {
    sweptTube(q, pts, { r: (t) => r(t) * CORE, sides: 6, c: shade(STEEL, 0.8), caps: true })
    cage(q, pts, r)
  }
  const limb = (ks: (keyof typeof J)[], side: number, r0: number, r1: number): void =>
    part(ks.map((k) => P(k, side)), (t) => r0 + (r1 - r0) * t)
  // the body: pelvis to neck, thickest at the chest
  part((['pelvis', 'waist', 'chest', 'neck'] as const).map((k) => P(k)),
    (t) => BODY_R * (1 + 0.25 * Math.sin(t * Math.PI)) - 0.09 * Math.max(0, t - 0.75) * 4)
  // the head: a solid core inside three crossed hoops
  const h = P('head')
  blob(q, h[0], h[1], h[2], 0.1 * CORE, 0.12 * CORE, 0.12 * CORE, shade(STEEL, 0.8), 6, 4)
  for (const ax of [[1, 0, 0], [0, 1, 0], [0, 0.4, 1]] as V[]) hoop(q, h, ax, 0.115, BAR, STEEL, 10)
  limb(['hip', 'knee', 'ankle', 'toe'], 0.6, LEG_R, LEG_R * 0.35)        // the standing leg
  limb(['hip2', 'knee2', 'ankle2', 'toe2'], -0.6, LEG_R * 0.95, LEG_R * 0.32)   // the leg kicked up behind
  limb(['sh1', 'el1', 'wr1', 'tip1'], -1, ARM_R, ARM_R * 0.4)          // the raised arm
  limb(['sh2', 'el2', 'wr2', 'tip2'], 1, ARM_R, ARM_R * 0.4)           // the low arm
  // shoulder line and hips, so the limbs join the body
  part([P('sh2', 1), P('sh1', -1)], () => ARM_R * 1.2)
  part([P('hip', 0.6), P('pelvis'), P('hip2', -0.6)], () => BODY_R * 1.05)
}

/** STRIPS thin bars running along `pts` at radius r(t), with a hoop every HOOP_PITCH: the welded strips of the figure. */
function cage(q: MeshBuilder, pts: V[], r: (t: number) => number): void {
  // resample to ~8 cm steps so the strips follow the bends
  const path: V[] = []
  for (let i = 0; i < pts.length - 1; i++) {
    const a = pts[i], b = pts[i + 1], n = Math.max(1, Math.ceil(Math.hypot(b[0] - a[0], b[1] - a[1], b[2] - a[2]) / 0.08))
    for (let k = 0; k < n; k++) path.push([a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n, a[2] + (b[2] - a[2]) * k / n])
  }
  path.push(pts[pts.length - 1])
  const N = path.length - 1
  const tan = (i: number): V => {
    const a = path[Math.max(0, i - 1)], b = path[Math.min(N, i + 1)], l = Math.hypot(b[0] - a[0], b[1] - a[1], b[2] - a[2]) || 1
    return [(b[0] - a[0]) / l, (b[1] - a[1]) / l, (b[2] - a[2]) / l]
  }
  const frame = (t: V): [V, V] => {
    const ref: V = Math.abs(t[0]) > 0.9 ? [0, 1, 0] : [1, 0, 0]
    let n: V = [t[1] * ref[2] - t[2] * ref[1], t[2] * ref[0] - t[0] * ref[2], t[0] * ref[1] - t[1] * ref[0]]
    const nl = Math.hypot(...n) || 1
    n = [n[0] / nl, n[1] / nl, n[2] / nl]
    return [n, [t[1] * n[2] - t[2] * n[1], t[2] * n[0] - t[0] * n[2], t[0] * n[1] - t[1] * n[0]]]
  }
  for (let k = 0; k < STRIPS; k++) {
    const th = (k / STRIPS) * Math.PI * 2 + 0.3 * k // a slight twist so the strips do not line up
    const strip = path.map((p, i) => {
      const [n, b] = frame(tan(i)), rr = r(i / N) * (1 + 0.12 * Math.sin(i * 0.9 + k))
      const tw = th + i * TWIST
      return [p[0] + (n[0] * Math.cos(tw) + b[0] * Math.sin(tw)) * rr, p[1] + (n[1] * Math.cos(tw) + b[1] * Math.sin(tw)) * rr, p[2] + (n[2] * Math.cos(tw) + b[2] * Math.sin(tw)) * rr] as V
    })
    sweptTube(q, strip, { r: BAR, sides: 4, c: k % 2 ? STEEL : shade(STEEL, 1.15), caps: false })
  }
  let run = 0
  for (let i = 1; i <= N; i++) {
    const a = path[i - 1], b = path[i]
    run += Math.hypot(b[0] - a[0], b[1] - a[1], b[2] - a[2])
    if (run >= HOOP_PITCH) { run = 0; hoop(q, b, tan(i), r(i / N), BAR, STEEL, 8) }
  }
}

export function equilibreHogommat(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
