/**
 * THE SEA LIONS AT PIER 39 (since 1990): the floating docks in the marina on the pier's west side, given over to
 * California sea lions — dozens of them hauled out in heaps, a few propped up on their fore flippers, the rest sprawled
 * or bent in the "banana" a dozing sea lion lies in, tail and head both up. Seen from the pier's west walkway, which a
 * rider passes on the Embarcadero's end. Placed at the sea's level (`deckAbove: 0`).
 *
 * What makes a heap read as many animals and not one brown blob: (1) every body is a smooth tapered loft with a thin
 * neck, a small head and a pointed muzzle, so the silhouette breaks between animals; (2) the poses vary, and the
 * raised heads are what say "sea lion" at forty metres; (3) neighbours differ in coat, from dry golden tan to wet
 * near-black, and every belly is darker than its back; (4) they lie in loosely parallel clusters, overlapping, some
 * lying across others, not as boxes thrown at random. Everything tunable is in the constants below.
 */
import type { MeshBuilder } from '../../buildings.ts'
import type { Fit } from '../fit.ts'
import { box, type Rgb } from '../../models.ts'
import { surfaceTag } from '../../cartoon-material.ts'

type V3 = [number, number, number]

// ---- the floats: small square rafts (about 10×16 ft) in rows with water between
const FLOAT_L = 5.0          // along local x
const FLOAT_W = 3.4          // along local z
const FLOAT_GAP_X = 1.3
const FLOAT_GAP_Z = 1.9
const FLOAT_TOP = 0.32       // freeboard
const FLOAT_DECK: Rgb = [0.4, 0.38, 0.35]
const FLOAT_SIDE: Rgb = [0.27, 0.26, 0.24]
const FLOAT_EMPTY = 0.12     // share of floats left bare
// ---- the crowd
const DENSITY = 1.0         // sea lions a square metre of float, at most (packing stops it sooner)
const MAX_TRIES = 140         // placement attempts a float
const BODY_R = 0.22          // collision radius of a body's capsule
const STACK = 0.45           // a placement that hits another may lie across it instead, this often
const STACK_Y = 0.26
const CLUSTER_JITTER = 0.45  // radians of yaw about the float's shared heading
const RANDOM_YAW = 0.22      // share of bodies at any heading
const SWIMMERS = 8          // heads up in the channels
// ---- the body
const SIDES = 8              // round each ring
const LEN = [1.6, 2.0]       // nose to tail, cows and young (bulls are BULL_SCALE bigger)
const BULL = 0.14            // share of bulls: bigger, darker, a thick neck
const BULL_SCALE = 1.22
const P_BANANA = 0.28
const P_PROPPED = 0.17       // the rest lie flat
const BELLY_SHADE = 0.5      // belly colour as a share of the back's
const BACK_SHADE = 1.08
// stations tail (0) → nose (1): half-width, half-height (scaled by length / 2)
const ST_T = [0, 0.07, 0.22, 0.42, 0.58, 0.7, 0.79, 0.86, 0.93, 1]
const ST_RX = [0.04, 0.14, 0.26, 0.33, 0.34, 0.27, 0.15, 0.135, 0.08, 0.028]
const ST_RY = [0.03, 0.1, 0.19, 0.25, 0.26, 0.22, 0.14, 0.12, 0.068, 0.026]
// spine pitch (radians, + is nose-ward rising) at each station, per pose
const PITCH_FLAT = [-0.1, -0.05, 0, 0, 0, 0.05, 0.15, 0.08, -0.05, -0.12]
const PITCH_BANANA = [-0.65, -0.5, -0.25, 0, 0.12, 0.35, 0.55, 0.35, 0.1, 0]
const PITCH_PROPPED = [-0.2, -0.12, 0, 0.25, 0.85, 1.15, 1.05, 0.45, 0.05, -0.1]
// coats: dry golden tan … wet near-black. Bulls draw from the dark end.
const COATS: Rgb[] = [
  [0.64, 0.52, 0.38], [0.56, 0.43, 0.3], [0.5, 0.37, 0.24], [0.4, 0.29, 0.19],
  [0.3, 0.22, 0.15], [0.2, 0.15, 0.11], [0.13, 0.1, 0.08],
]
const SWIM_COAT: Rgb = [0.12, 0.1, 0.08]
/** the bodies' surface: soft wrapped light and a wet gloss (cartoon-material.ts HIDE, tunables H_ there) */
const HIDE = surfaceTag('hide')

const hash = (i: number, k: number): number => { const s = Math.sin(i * 12.9898 + k * 78.233) * 43758.5453; return s - Math.floor(s) }

// ---- raw mesh helpers (models.ts keeps its own private); every vertex here is HIDE
function vtx(out: MeshBuilder, p: V3, n: V3, c: Rgb): number {
  const i = out.positions.length / 3
  const l = Math.hypot(n[0], n[1], n[2]) || 1
  out.positions.push(p[0], p[1], p[2])
  out.normals.push(n[0] / l, n[1] / l, n[2] / l)
  out.uvs.push(0, 0)
  out.colors.push(c[0], c[1], c[2], HIDE)
  return i
}
function tri(out: MeshBuilder, a: number, b: number, c: number): void {
  const P = out.positions, N = out.normals
  const ax = P[b * 3] - P[a * 3], ay = P[b * 3 + 1] - P[a * 3 + 1], az = P[b * 3 + 2] - P[a * 3 + 2]
  const bx = P[c * 3] - P[a * 3], by = P[c * 3 + 1] - P[a * 3 + 1], bz = P[c * 3 + 2] - P[a * 3 + 2]
  const nx = N[a * 3] + N[b * 3] + N[c * 3], ny = N[a * 3 + 1] + N[b * 3 + 1] + N[c * 3 + 1], nz = N[a * 3 + 2] + N[b * 3 + 2] + N[c * 3 + 2]
  if ((ay * bz - az * by) * nx + (az * bx - ax * bz) * ny + (ax * by - ay * bx) * nz > 0) out.indices.push(a, c, b)
  else out.indices.push(a, b, c)
}
const sub = (a: V3, b: V3): V3 => [a[0] - b[0], a[1] - b[1], a[2] - b[2]]
const add = (a: V3, b: V3, s = 1): V3 => [a[0] + b[0] * s, a[1] + b[1] * s, a[2] + b[2] * s]
const norm = (a: V3): V3 => { const l = Math.hypot(a[0], a[1], a[2]) || 1; return [a[0] / l, a[1] / l, a[2] / l] }
const cross = (a: V3, b: V3): V3 => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
const shade = (c: Rgb, k: number): Rgb => [c[0] * k, c[1] * k, c[2] * k]

/** a smooth loft of elliptical rings along a spine, both ends closed to a point; the back lit, the belly dark */
function loft(out: MeshBuilder, spine: V3[], rx: number[], ry: number[], coat: Rgb): void {
  const n = spine.length
  const rings: number[][] = []
  for (let i = 0; i < n; i++) {
    const t = norm(sub(spine[Math.min(n - 1, i + 1)], spine[Math.max(0, i - 1)]))
    const w = Math.abs(t[1]) > 0.97 ? [1, 0, 0] as V3 : norm(cross(t, [0, 1, 0]))
    const up = norm(cross(w, t))
    const ring: number[] = []
    for (let j = 0; j < SIDES; j++) {
      const a = (j / SIDES) * Math.PI * 2
      const c = Math.cos(a), s = Math.sin(a)
      const p = add(add(spine[i], w, c * rx[i]), up, s * ry[i])
      const nn = add(add([0, 0, 0], w, c / rx[i]), up, s / ry[i])
      ring.push(vtx(out, p, nn, shade(coat, BELLY_SHADE + (BACK_SHADE - BELLY_SHADE) * (s + 1) / 2)))
    }
    rings.push(ring)
  }
  for (let i = 1; i < n; i++) for (let j = 0; j < SIDES; j++) {
    const j1 = (j + 1) % SIDES, a = rings[i - 1], b = rings[i]
    tri(out, a[j], a[j1], b[j1]); tri(out, a[j], b[j1], b[j])
  }
  for (const [e, o] of [[0, 1], [n - 1, n - 2]]) {
    const dir = norm(sub(spine[e], spine[o]))
    const tip = vtx(out, add(spine[e], dir, Math.min(rx[e], ry[e])), dir, shade(coat, 0.8))
    for (let j = 0; j < SIDES; j++) tri(out, rings[e][j], rings[e][(j + 1) % SIDES], tip)
  }
}

/** a flat flipper, both faces: from `root` to `tip`, `w0` wide at the root and `w1` at the tip, its face along `nrm` */
function flipper(out: MeshBuilder, root: V3, tip: V3, nrm: V3, w0: number, w1: number, c: Rgb): void {
  const side = norm(cross(sub(tip, root), nrm))
  const th = 0.018
  for (const sgn of [1, -1]) {
    const o: V3 = [nrm[0] * th * sgn, nrm[1] * th * sgn, nrm[2] * th * sgn]
    const nn: V3 = [nrm[0] * sgn, nrm[1] * sgn, nrm[2] * sgn]
    const q = [add(add(root, side, w0), o), add(add(tip, side, w1), o), add(add(tip, side, -w1), o), add(add(root, side, -w0), o)]
    const v = q.map(p => vtx(out, p, nn, c))
    tri(out, v[0], v[1], v[2]); tri(out, v[0], v[2], v[3])
  }
}

type Pose = 'flat' | 'banana' | 'propped'

/** one sea lion, its belly on the plane y = `y0`, centred on (x, z), heading `a` (radians; local +u = (sin a, cos a)) */
function seaLion(out: MeshBuilder, x: number, y0: number, z: number, a: number, i: number, tilt = 0): void {
  const bull = hash(i, 13) < BULL
  const L = (LEN[0] + hash(i, 11) * (LEN[1] - LEN[0])) * (bull ? BULL_SCALE : 1)
  const coat = COATS[bull ? COATS.length - 1 - Math.floor(hash(i, 3) * 3) : Math.floor(hash(i, 3) * COATS.length)]
  const r = hash(i, 7)
  const pose: Pose = r < P_PROPPED ? 'propped' : r < P_PROPPED + P_BANANA ? 'banana' : 'flat'
  const pitch = pose === 'propped' ? PITCH_PROPPED : pose === 'banana' ? PITCH_BANANA : PITCH_FLAT
  const headLift = pose === 'flat' ? hash(i, 17) * 0.5 : pose === 'propped' ? (hash(i, 17) - 0.3) * 0.5 : 0
  const curl = (hash(i, 19) * 2 - 1) * (pose === 'propped' ? 0.3 : 0.9)
  const sc = L / 2
  const neck = bull ? 1.45 : 1
  const rx = ST_RX.map((v, k) => v * sc * (k >= 5 && k <= 7 ? neck : 1))
  const ry = ST_RY.map((v, k) => v * sc * (k >= 5 && k <= 7 ? neck : 1))
  // walk the spine in the body's own frame (u forward, y up, s left) from the tail
  const loc: V3[] = [[0, 0, 0]]
  for (let k = 1; k < ST_T.length; k++) {
    const ds = (ST_T[k] - ST_T[k - 1]) * L
    const p = (pitch[k] + pitch[k - 1]) / 2 + (ST_T[k] > 0.75 ? headLift : 0) + tilt
    const yaw = curl * ((ST_T[k] + ST_T[k - 1]) / 2 - 0.5)
    const q = loc[k - 1]
    loc.push([q[0] + Math.cos(p) * Math.cos(yaw) * ds, q[1] + Math.sin(p) * ds, q[2] + Math.cos(p) * Math.sin(yaw) * ds])
  }
  // centre the belly on the point and drop it so it rests on the plane
  const mid = loc[3]
  let drop = Infinity
  for (let k = 0; k < loc.length; k++) drop = Math.min(drop, loc[k][1] - ry[k])
  const ca = Math.cos(a), sa = Math.sin(a)
  const W = (p: V3): V3 => {
    const u = p[0] - mid[0], s = p[2] - mid[2]
    return [x + sa * u + ca * s, y0 + p[1] - drop, z + ca * u - sa * s]
  }
  const spine = loc.map(W)
  loft(out, spine, rx, ry, coat)
  // flippers, darker than the coat
  const fc = shade(coat, 0.62)
  const fwd: V3 = [sa, 0, ca], left: V3 = [ca, 0, -sa]
  const ground = y0 + 0.02
  for (const sgn of [1, -1]) {
    const sh = spine[5]
    const sideV: V3 = [left[0] * sgn, 0, left[2] * sgn]
    const root = add(add(sh, sideV, rx[5] * 0.75), [0, 1, 0], -ry[5] * 0.4)
    if (pose === 'propped') {
      const tip: V3 = add(add([root[0], ground, root[2]], fwd, 0.12 * sc), sideV, 0.12 * sc)
      flipper(out, root, tip, fwd, 0.07 * sc, 0.1 * sc, fc)
    } else {
      const tip: V3 = add(add([root[0], ground + 0.02, root[2]], sideV, 0.36 * sc), fwd, -0.3 * sc)
      flipper(out, [root[0], Math.max(ground + 0.03, root[1] - 0.06), root[2]], tip, [0, 1, 0], 0.08 * sc, 0.05 * sc, fc)
    }
    // hind flippers: splayed back from the tail
    const tail = spine[1]
    const back = norm(sub(spine[0], spine[2]))
    const htip = add(add(spine[0], back, 0.28 * sc), sideV, 0.2 * sc)
    flipper(out, add(tail, sideV, rx[1] * 0.5), htip, [0, 1, 0], 0.05 * sc, 0.11 * sc, fc)
  }
}

/** a swimmer: head and neck up out of the channel, the back's hump behind */
function swimmer(out: MeshBuilder, x: number, z: number, a: number, i: number): void {
  const ca = Math.cos(a), sa = Math.sin(a)
  const P = (u: number, y: number): V3 => [x + sa * u, y, z + ca * u]
  const up = hash(i, 23) * 0.12
  loft(out, [P(-0.7, -0.1), P(-0.35, -0.02), P(0, 0.0), P(0.2, 0.06 + up), P(0.34, 0.09 + up), P(0.46, 0.07 + up)],
    [0.1, 0.16, 0.13, 0.1, 0.07, 0.03], [0.06, 0.08, 0.08, 0.08, 0.055, 0.025], SWIM_COAT)
}

interface Body { x: number; z: number; a: number; y: number }

/** do the capsules of two bodies (length ≈ 1.8 m) come within 2 BODY_R? */
function hits(b: Body, x: number, z: number, a: number): boolean {
  const pts = (px: number, pz: number, pa: number): [number, number][] =>
    [-0.6, 0, 0.6].map(u => [px + Math.sin(pa) * u, pz + Math.cos(pa) * u])
  const P = pts(b.x, b.z, b.a), Q = pts(x, z, a)
  for (const p of P) for (const q of Q) if (Math.hypot(p[0] - q[0], p[1] - q[1]) < BODY_R * 2) return true
  return false
}

export function seaLionFloats(out: MeshBuilder, fit: Fit): void {
  const hx = Math.max(12, fit.hx)
  const hz = Math.max(10, fit.hz)
  const nx = Math.max(1, Math.floor((2 * hx + FLOAT_GAP_X) / (FLOAT_L + FLOAT_GAP_X)))
  const nz = Math.max(1, Math.floor((2 * hz + FLOAT_GAP_Z) / (FLOAT_W + FLOAT_GAP_Z)))
  const x0 = -((nx * (FLOAT_L + FLOAT_GAP_X) - FLOAT_GAP_X) / 2) + FLOAT_L / 2
  const z0 = -((nz * (FLOAT_W + FLOAT_GAP_Z) - FLOAT_GAP_Z) / 2) + FLOAT_W / 2
  let n = 0
  for (let row = 0; row < nz; row++) for (let k = 0; k < nx; k++) {
    const f = row * nx + k
    const cx = x0 + k * (FLOAT_L + FLOAT_GAP_X), cz = z0 + row * (FLOAT_W + FLOAT_GAP_Z)
    box(out, cx, FLOAT_TOP - 0.06, cz, FLOAT_L / 2, 0.06, FLOAT_W / 2, FLOAT_DECK, 0)
    box(out, cx, FLOAT_TOP / 2 - 0.06, cz, FLOAT_L / 2 + 0.04, FLOAT_TOP / 2 - 0.02, FLOAT_W / 2 + 0.04, FLOAT_SIDE, 0)
    if ((row < nz - 1 && hash(f, 31) < FLOAT_EMPTY)) continue
    // a shared heading for the float's heap: across it or along it
    const base = (hash(f, 37) < 0.6 ? 0 : Math.PI / 2) + (hash(f, 41) < 0.5 ? 0 : Math.PI)
    const bodies: Body[] = []
    const want = Math.floor(FLOAT_L * FLOAT_W * DENSITY * (0.6 + 0.4 * hash(f, 43)))
    for (let t = 0; t < MAX_TRIES && bodies.length < want; t++) {
      const s = f * 1000 + t
      const a = hash(s, 47) < RANDOM_YAW ? hash(s, 53) * Math.PI * 2
        : base + (hash(s, 59) * 2 - 1) * CLUSTER_JITTER + (hash(s, 61) < 0.3 ? Math.PI : 0)
      const x = cx + (hash(s, 67) * 2 - 1) * (FLOAT_L / 2 - 0.4)
      const z = cz + (hash(s, 71) * 2 - 1) * (FLOAT_W / 2 - 0.4)
      const hit = bodies.some(b => b.y === FLOAT_TOP && hits(b, x, z, a))
      if (hit && (hash(s, 73) > STACK || bodies.some(b => b.y > FLOAT_TOP && hits(b, x, z, a)))) continue
      const y = hit ? FLOAT_TOP + STACK_Y : FLOAT_TOP
      bodies.push({ x, z, a, y })
      seaLion(out, x, y, z, a, n++, hit ? (hash(s, 79) - 0.5) * 0.25 : 0)
    }
  }
  for (let i = 0; i < SWIMMERS; i++) {
    // in a channel between rows, anywhere along it
    const row = Math.floor(hash(i, 83) * Math.max(1, nz - 1))
    const z = z0 + row * (FLOAT_W + FLOAT_GAP_Z) + FLOAT_W / 2 + FLOAT_GAP_Z / 2 + (hash(i, 89) - 0.5) * 0.6
    swimmer(out, (hash(i, 97) * 2 - 1) * hx * 0.9, z, hash(i, 101) * Math.PI * 2, i)
  }
}

export const SEA_LIONS: Record<string, (out: MeshBuilder, fit: Fit) => void> = { seaLionFloats }
