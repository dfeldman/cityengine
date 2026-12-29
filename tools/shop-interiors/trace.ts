/**
 * A small CPU ray tracer for shop interiors (render/shop-interiors-layout.ts says what it must produce).
 *
 * A room is its shell (floor, ceiling, two side walls, the back wall: each a material over metres in its plane)
 * and props: boxes, vertical cylinders and spheres, each with a material. Lights are points (ceiling spots,
 * pendants) with one shadow ray each, plus the daylight through the shopfront and an ambient term occluded by a
 * few hemisphere rays. Materials may be partly transparent (a display case's glass): the ray carries on and
 * composites. Metric frame: x across (−W/2..W/2), y up (0..H), z into the room (0..D).
 */
export type V3 = [number, number, number]
export interface Hit { t: number; p: V3; n: V3; uv: [number, number]; face: string }
/** what a surface is at a point: colour (linear-ish 0..1), opacity, glow (adds, unlit) */
export interface Look { c: V3; a?: number; e?: V3; gloss?: number
  /** wall paint the shader may recolour per shop (kit.plaster), honoured on the shell's walls only */
  paint?: boolean }
export type Mat = (h: Hit) => Look

export interface Prop {
  kind: 'box' | 'cyl' | 'sph' | 'grp'
  /** grp: its members, inside the box a..b (tested first) */
  kids?: Prop[]
  /** box: min/max corners; cyl: centre of the base, radius, height; sph: centre, radius */
  a: V3; b?: V3; r?: number; h?: number
  mat: Mat
  /** in the front cut-out layer, not the room */
  front?: boolean
  /** casts no shadow (glass, lamps) */
  noShadow?: boolean
}
export interface Light { p: V3; c: V3; r: number }
export interface Room {
  W: number; H: number; D: number
  shell: { floor: Mat; ceiling: Mat; left: Mat; right: Mat; back: Mat }
  props: Prop[]
  lights: Light[]
  ambient: V3
  /** daylight through the glass, from z < 0 */
  day: V3
}

const EPS = 1e-4
/** how much of a lamp's light goes up (sideways is half way) */
const LAMP_UP = 0.18
const add = (a: V3, b: V3): V3 => [a[0] + b[0], a[1] + b[1], a[2] + b[2]]
const mul = (a: V3, s: number): V3 => [a[0] * s, a[1] * s, a[2] * s]
const dot = (a: V3, b: V3): number => a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
const norm = (a: V3): V3 => { const l = Math.hypot(a[0], a[1], a[2]) || 1; return [a[0] / l, a[1] / l, a[2] / l] }

function hitBox(o: V3, d: V3, lo: V3, hi: V3, tMax: number): Hit | null {
  let t0 = EPS, t1 = tMax, axis = -1, sign = 0
  for (let i = 0; i < 3; i++) {
    if (Math.abs(d[i]) < 1e-12) { if (o[i] < lo[i] || o[i] > hi[i]) return null; continue }
    let ta = (lo[i] - o[i]) / d[i], tb = (hi[i] - o[i]) / d[i], s = -1
    if (ta > tb) { const q = ta; ta = tb; tb = q; s = 1 }
    if (ta > t0) { t0 = ta; axis = i; sign = s }
    if (tb < t1) t1 = tb
    if (t0 > t1) return null
  }
  if (axis < 0) return null
  const p = add(o, mul(d, t0))
  const n: V3 = [0, 0, 0]; n[axis] = sign
  // uv in metres across the face (x faces: z, y; y faces: x, z; z faces: x, y)
  const uv: [number, number] = axis === 0 ? [p[2] - lo[2], p[1] - lo[1]] : axis === 1 ? [p[0] - lo[0], p[2] - lo[2]] : [p[0] - lo[0], p[1] - lo[1]]
  const face = axis === 1 ? (sign > 0 ? 'top' : 'bottom') : axis === 2 ? (sign < 0 ? 'front' : 'back') : (sign < 0 ? 'left' : 'right')
  return { t: t0, p, n, uv, face }
}

function hitCyl(o: V3, d: V3, c: V3, r: number, h: number, tMax: number): Hit | null {
  let best: Hit | null = null
  const ox = o[0] - c[0], oz = o[2] - c[2]
  const A = d[0] * d[0] + d[2] * d[2], B = 2 * (ox * d[0] + oz * d[2]), C = ox * ox + oz * oz - r * r
  const disc = B * B - 4 * A * C
  if (A > 1e-12 && disc >= 0) {
    const sq = Math.sqrt(disc)
    for (const t of [(-B - sq) / (2 * A), (-B + sq) / (2 * A)]) {
      if (t < EPS || t > tMax) continue
      const y = o[1] + d[1] * t
      if (y < c[1] || y > c[1] + h) continue
      const p = add(o, mul(d, t))
      const ang = Math.atan2(p[2] - c[2], p[0] - c[0])
      best = { t, p, n: norm([p[0] - c[0], 0, p[2] - c[2]]), uv: [(ang + Math.PI) * r, y - c[1]], face: 'side' }
      break
    }
  }
  for (const [y, s] of [[c[1] + h, 1], [c[1], -1]] as const) {
    if (Math.abs(d[1]) < 1e-12) continue
    const t = (y - o[1]) / d[1]
    if (t < EPS || t > tMax || (best && t > best.t)) continue
    const p = add(o, mul(d, t))
    if ((p[0] - c[0]) ** 2 + (p[2] - c[2]) ** 2 > r * r) continue
    best = { t, p, n: [0, s, 0], uv: [p[0] - c[0], p[2] - c[2]], face: s > 0 ? 'top' : 'bottom' }
  }
  return best
}

function hitSph(o: V3, d: V3, c: V3, r: number, tMax: number): Hit | null {
  const oc: V3 = [o[0] - c[0], o[1] - c[1], o[2] - c[2]]
  const b = dot(oc, d), cc = dot(oc, oc) - r * r, disc = b * b - cc
  if (disc < 0) return null
  const sq = Math.sqrt(disc)
  let t = -b - sq
  if (t < EPS) t = -b + sq
  if (t < EPS || t > tMax) return null
  const p = add(o, mul(d, t))
  const n = norm([p[0] - c[0], p[1] - c[1], p[2] - c[2]])
  return { t, p, n, uv: [Math.atan2(n[2], n[0]), n[1]], face: 'side' }
}

function inside(o: V3, a: V3, b: V3): boolean { return o[0] >= a[0] && o[0] <= b[0] && o[1] >= a[1] && o[1] <= b[1] && o[2] >= a[2] && o[2] <= b[2] }

/** the nearest of a list (groups opened when their box is hit), with the prop hit */
function hitList(list: Prop[], o: V3, d: V3, tMax: number, skip: (p: Prop) => boolean): { h: Hit; prop: Prop } | null {
  let best: { h: Hit; prop: Prop } | null = null
  for (const pr of list) {
    if (skip(pr)) continue
    if (pr.kind === 'grp') {
      if (!inside(o, pr.a, pr.b!) && !hitBox(o, d, pr.a, pr.b!, tMax)) continue
      const r = hitList(pr.kids!, o, d, tMax, skip)
      if (r) { best = r; tMax = r.h.t }
      continue
    }
    const h = hitProp(pr, o, d, tMax)
    if (h) { best = { h, prop: pr }; tMax = h.t }
  }
  return best
}

function hitProp(pr: Prop, o: V3, d: V3, tMax: number): Hit | null {
  return pr.kind === 'box' ? hitBox(o, d, pr.a, pr.b!, tMax) : pr.kind === 'cyl' ? hitCyl(o, d, pr.a, pr.r!, pr.h!, tMax) : hitSph(o, d, pr.a, pr.r!, tMax)
}

/** the shell, from inside: the face the ray leaves the box by */
function hitShell(room: Room, o: V3, d: V3): { h: Hit; mat: Mat } | null {
  const { W, H, D } = room
  let best = Infinity, which = ''
  const test = (t: number, w: string): void => { if (t > EPS && t < best) { best = t; which = w } }
  if (d[0] > 0) test((W / 2 - o[0]) / d[0], 'right'); else if (d[0] < 0) test((-W / 2 - o[0]) / d[0], 'left')
  if (d[1] > 0) test((H - o[1]) / d[1], 'ceiling'); else if (d[1] < 0) test((0 - o[1]) / d[1], 'floor')
  if (d[2] > 0) test((D - o[2]) / d[2], 'back')
  if (!which) return null
  const p = add(o, mul(d, best))
  const s = room.shell
  // uv: metres, from the front-left-bottom; walls' v is up
  switch (which) {
    case 'floor': return { h: { t: best, p, n: [0, 1, 0], uv: [p[0] + W / 2, p[2]], face: which }, mat: s.floor }
    case 'ceiling': return { h: { t: best, p, n: [0, -1, 0], uv: [p[0] + W / 2, p[2]], face: which }, mat: s.ceiling }
    case 'left': return { h: { t: best, p, n: [1, 0, 0], uv: [p[2], p[1]], face: which }, mat: s.left }
    case 'right': return { h: { t: best, p, n: [-1, 0, 0], uv: [D - p[2], p[1]], face: which }, mat: s.right }
    default: return { h: { t: best, p, n: [0, 0, -1], uv: [p[0] + W / 2, p[1]], face: which }, mat: s.back }
  }
}

interface SceneHit { h: Hit; mat: Mat; prop: Prop | null }
function nearest(room: Room, o: V3, d: V3, front: boolean | null, skipShell = false): SceneHit | null {
  let best: SceneHit | null = null
  let tMax = Infinity
  const r = hitList(room.props, o, d, tMax, (pr) => front !== null && !!pr.front !== front)
  if (r) { best = { h: r.h, mat: r.prop.mat, prop: r.prop }; tMax = r.h.t }
  if (!skipShell) {
    const s = hitShell(room, o, d)
    if (s && s.h.t < tMax) best = { h: s.h, mat: s.mat, prop: null }
  }
  return best
}

/** a cheap hash for AO directions */
function rnd(i: number): number { const x = Math.sin(i * 12.9898) * 43758.5453; return x - Math.floor(x) }

function occluded(room: Room, p: V3, to: V3, dist: number, _front: boolean | null): boolean {
  return hitList(room.props, p, to, dist - 0.02, (pr) => !!pr.noShadow) !== null
}

function shade(room: Room, sh: SceneHit, d: V3, seed: number, front: boolean | null, aoRays: number): { c: V3; a: number; paint: number } {
  const look = sh.mat(sh.h)
  const paint = look.paint && !sh.prop && (sh.h.face === 'left' || sh.h.face === 'right' || sh.h.face === 'back') ? 1 : 0
  const a = look.a ?? 1
  const n = dot(sh.h.n, d) > 0 ? mul(sh.h.n, -1) : sh.h.n
  const p = add(sh.h.p, mul(n, 2e-3))
  // ambient, occluded by a few short hemisphere rays (props and the room's corners)
  let open = 0
  for (let i = 0; i < aoRays; i++) {
    const u = rnd(seed * 7.1 + i * 3.3), v = rnd(seed * 3.7 + i * 5.9)
    const ph = 2 * Math.PI * u, ct = Math.sqrt(v), st = Math.sqrt(1 - v)
    // a basis around n
    const t0: V3 = Math.abs(n[1]) < 0.9 ? norm([n[2], 0, -n[0]]) : [1, 0, 0]
    const t1: V3 = [n[1] * t0[2] - n[2] * t0[1], n[2] * t0[0] - n[0] * t0[2], n[0] * t0[1] - n[1] * t0[0]]
    const dir = norm(add(add(mul(t0, Math.cos(ph) * st), mul(t1, Math.sin(ph) * st)), mul(n, ct)))
    const far = 0.9
    let hit: boolean
    hit = hitList(room.props, p, dir, far, (pr) => !!pr.noShadow) !== null
    if (!hit) {
      // the shell's corners: within `far` of another wall
      const q = add(p, mul(dir, far))
      if (q[0] > -room.W / 2 && q[0] < room.W / 2 && q[1] > 0 && q[1] < room.H && q[2] < room.D) open++
      else open += 0.35
    }
  }
  const ao = aoRays ? open / aoRays : 1
  let light = mul(room.ambient, ao)
  // the daylight from the street, falling off into the room
  const dayK = Math.max(0, -n[2]) * 0.6 + 0.4 * Math.max(0, n[1])
  light = add(light, mul(room.day, dayK * Math.exp(-sh.h.p[2] * 0.35) * (0.5 + 0.5 * ao)))
  let spec = 0
  for (const L of room.lights) {
    const to: V3 = [L.p[0] - p[0], L.p[1] - p[1], L.p[2] - p[2]]
    const dist = Math.hypot(to[0], to[1], to[2])
    const dir = mul(to, 1 / dist)
    const ndl = dot(n, dir)
    if (ndl <= 0) continue
    if (occluded(room, p, dir, dist, front)) continue
    // shaded lamps: full below, LAMP_UP of it above (a ceiling is lit by its lamps' spill, not their face)
    const fall = (1 / (1 + (dist / L.r) ** 2)) * (LAMP_UP + (1 - LAMP_UP) * Math.max(0, dir[1]))
    light = add(light, mul(L.c, ndl * fall))
    if (look.gloss) {
      const hv = norm(add(dir, mul(d, -1)))
      spec += Math.pow(Math.max(0, dot(n, hv)), 40 * look.gloss) * fall * look.gloss
    }
  }
  const c: V3 = [look.c[0] * light[0] + spec, look.c[1] * light[1] + spec, look.c[2] * light[2] + spec]
  return { c: look.e ? add(c, look.e) : c, a, paint }
}

/** follow a ray through transparent surfaces, compositing front to back */
function trace(room: Room, o: V3, d: V3, front: boolean | null, seed: number, aoRays: number, skipShell = false): { c: V3; a: number; paint: number } {
  let acc: V3 = [0, 0, 0], T = 1, paint = 0
  let org = o
  for (let k = 0; k < 6 && T > 0.01; k++) {
    const sh = nearest(room, org, d, front, skipShell)
    if (!sh) break
    const s = shade(room, sh, d, seed + k * 101, front, aoRays)
    acc = add(acc, mul(s.c, T * s.a))
    paint += s.paint * T * s.a
    T *= 1 - s.a
    org = add(sh.h.p, mul(d, 2e-3))
  }
  return { c: acc, a: 1 - T, paint }
}

/** filmic-ish tone curve and gamma into a byte */
function toByte(x: number): number {
  const y = x / (1 + 0.25 * x) * 1.25
  return Math.max(0, Math.min(255, Math.round(Math.pow(Math.min(1, y), 1 / 2.2) * 255)))
}

/**
 * The room layer: px × px RGBA, row 0 at the top (the ceiling). Eye at z = −D / K on the box's axis.
 * ss: supersamples a side.
 */
export function renderRoom(room: Room, K: number, px: number, ss = 2, aoRays = 6): Uint8Array {
  const out = new Uint8Array(px * px * 4)
  const e: V3 = [0, room.H / 2, -room.D / K]
  for (let y = 0; y < px; y++) {
    for (let x = 0; x < px; x++) {
      let c: V3 = [0, 0, 0], paint = 0
      for (let sy = 0; sy < ss; sy++) for (let sx = 0; sx < ss; sx++) {
        const u = (x + (sx + 0.5) / ss) / px, v = (y + (sy + 0.5) / ss) / px
        const q: V3 = [(2 * u - 1) * room.W / 2, (1 - 2 * v) * room.H / 2 + room.H / 2, 0]
        const d = norm([q[0] - e[0], q[1] - e[1], q[2] - e[2]])
        const r = trace(room, q, d, false, (y * px + x) * 4 + sy * 2 + sx, aoRays)
        c = add(c, r.c)
        paint += r.paint
      }
      const o = (y * px + x) * 4
      // alpha carries the paint mask: 255 none, 128 all wall paint (kept high, so a decoder's premultiply loses nothing)
      out[o] = toByte(c[0] / (ss * ss)); out[o + 1] = toByte(c[1] / (ss * ss)); out[o + 2] = toByte(c[2] / (ss * ss)); out[o + 3] = 255 - Math.round(127 * paint / (ss * ss))
    }
  }
  return out
}

/**
 * The front layer: the front props only, seen straight on (orthographic, along +z), over x −W/2..W/2 and
 * y 0..midH, row 0 at the top. Alpha where nothing is.
 */
export function renderFront(room: Room, midH: number, px: number, ss = 2, aoRays = 6): Uint8Array {
  const out = new Uint8Array(px * px * 4)
  const d: V3 = [0, 0, 1]
  for (let y = 0; y < px; y++) {
    for (let x = 0; x < px; x++) {
      let c: V3 = [0, 0, 0], a = 0
      for (let sy = 0; sy < ss; sy++) for (let sx = 0; sx < ss; sx++) {
        const u = (x + (sx + 0.5) / ss) / px, v = (y + (sy + 0.5) / ss) / px
        const o: V3 = [(2 * u - 1) * room.W / 2, (1 - v) * midH, -1]
        const r = trace(room, o, d, true, (y * px + x) * 4 + sy * 2 + sx, aoRays, true)
        c = add(c, r.c); a += r.a
      }
      const o = (y * px + x) * 4
      const n = ss * ss
      // straight (not premultiplied) colour
      const al = a / n
      out[o] = toByte(al > 0 ? c[0] / n / al : 0); out[o + 1] = toByte(al > 0 ? c[1] / n / al : 0); out[o + 2] = toByte(al > 0 ? c[2] / n / al : 0)
      out[o + 3] = Math.round(al * 255)
    }
  }
  return out
}
