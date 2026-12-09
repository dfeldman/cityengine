/**
 * COINCIDENT FACES, REMOVED (the goal: "around Union Square, several of our custom buildings … have severe Z fighting").
 *
 * Landmarks are drawn double-sided, so two faces in one plane fight wherever they overlap — whichever way they face. A
 * probe over every model within 250 m of Union Square (triangles bucketed by plane, overlaps clipped exactly) found the
 * causes are all in the builders' own geometry: `box()`'s bottom face lying on the deck or the box beneath it (every
 * pavilion, step and plinth on Union Square's deck), two boxes abutting so their touching faces coincide, a facade band
 * drawn twice over the same storeys (Macy's: 4 400 m² of wall against itself).
 *
 * One rule covers them all: a triangle lying wholly within larger coplanar ones (within a centimetre) is dropped. A face inside another one is either hidden by it or fighting it — never seen alone — and
 * dropping only the contained one leaves no hole. Faces offset on purpose (a window 4 cm proud of its wall) are more than
 * a centimetre away and untouched. Runs on the indices only: the vertices stay where they are.
 */
import type { MeshBuilder } from '../buildings.ts'

const GAP = 0.015
const EPS = 0.01
/** triangles `dropCoincidentFacesSteps` files or tests between pauses: render/landmarks.ts places a model across frames (2026-12-09) */
export const COPLANAR_SLICE = 2048

/** dropCoincidentFacesSteps run through at once */
export function dropCoincidentFaces(mb: MeshBuilder): number {
  const g = dropCoincidentFacesSteps(mb)
  for (;;) { const r = g.next(); if (r.done) return r.value }
}

/**
 * The same in steps, pausing every COPLANAR_SLICE triangles; nothing else touches `mb` between them, so what is dropped is unchanged.
 * (each triangle's plane, corners, box and area in flat typed arrays, not an object with three tuples and a key array: a big model's
 *  100k triangles were ~1M small objects and a collector pause in the frame it was placed, 2026-12-09)
 */
export function* dropCoincidentFacesSteps(mb: MeshBuilder): Generator<void, number, void> {
  const p = mb.positions
  const idx = mb.indices
  const n = idx.length / 3
  if (n < 2) return 0
  // a vertex's position, as one number (to the millimetre), so shared corners compare without strings
  const vkey = (k: number): number => {
    const x = Math.round(p[k] * 1000), y = Math.round(p[k + 1] * 1000), z = Math.round(p[k + 2] * 1000)
    // (30 bits: a small integer, not a boxed double)
    return ((x * 73856093) ^ (y * 19349663) ^ (z * 83492791)) & 0x3fffffff
  }
  // (FL: DOWN faces down, UP faces up, from the declared normal; KEY: the corners' vkeys; UV: the corners in the plane; BOX: x0 x1 y0 y1)
  const DOWN = 1, UP = 2
  const FL = new Uint8Array(n), KEY = new Int32Array(n * 3), D = new Float64Array(n), UV = new Float64Array(n * 6)
  const BOX = new Float64Array(n * 4), AREA = new Float64Array(n)
  const buckets = new Map<number, number[]>()
  let work = 0
  for (let t = 0; t < n; t++) {
    if (++work % COPLANAR_SLICE === 0) yield
    const a = idx[t * 3] * 3, b = idx[t * 3 + 1] * 3, c = idx[t * 3 + 2] * 3
    const ux = p[b] - p[a], uy = p[b + 1] - p[a + 1], uz = p[b + 2] - p[a + 2]
    const vx = p[c] - p[a], vy = p[c + 1] - p[a + 1], vz = p[c + 2] - p[a + 2]
    let nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx
    const L = Math.hypot(nx, ny, nz)
    if (L < 1e-4) continue
    nx /= L; ny /= L; nz /= L
    // (which way it FACES from the declared normal: quad()'s winding does not follow it)
    const dny = mb.normals[idx[t * 3] * 3 + 1]
    FL[t] = (dny < -0.9 && Math.abs(ny) > 0.9 ? DOWN : 0) | (dny > 0.9 && Math.abs(ny) > 0.9 ? UP : 0)
    if (nx < -1e-6 || (Math.abs(nx) < 1e-6 && (ny < -1e-6 || (Math.abs(ny) < 1e-6 && nz < 0)))) { nx = -nx; ny = -ny; nz = -nz }
    const d = nx * p[a] + ny * p[a + 1] + nz * p[a + 2]
    // (the helper axis as scalars: y when the face looks along x, else x)
    const ay = Math.abs(nx) > 0.9 ? 1 : 0, ax0 = 1 - ay
    let ex = ay * nz, ey = -ax0 * nz, ez = ax0 * ny - ay * nx
    const EL = Math.hypot(ex, ey, ez); ex /= EL; ey /= EL; ez /= EL
    const fx = ny * ez - nz * ey, fy = nz * ex - nx * ez, fz = nx * ey - ny * ex
    const o = t * 6
    UV[o] = p[a] * ex + p[a + 1] * ey + p[a + 2] * ez; UV[o + 1] = p[a] * fx + p[a + 1] * fy + p[a + 2] * fz
    UV[o + 2] = p[b] * ex + p[b + 1] * ey + p[b + 2] * ez; UV[o + 3] = p[b] * fx + p[b + 1] * fy + p[b + 2] * fz
    UV[o + 4] = p[c] * ex + p[c + 1] * ey + p[c + 2] * ez; UV[o + 5] = p[c] * fx + p[c + 1] * fy + p[c + 2] * fz
    const nk = ((Math.round(nx * 200) + 400) * 1000003 + (Math.round(ny * 200) + 400) * 1009 + (Math.round(nz * 200) + 400)) * 100003
    KEY[t * 3] = vkey(a); KEY[t * 3 + 1] = vkey(b); KEY[t * 3 + 2] = vkey(c)
    D[t] = d
    BOX[t * 4] = Math.min(UV[o], UV[o + 2], UV[o + 4]); BOX[t * 4 + 1] = Math.max(UV[o], UV[o + 2], UV[o + 4])
    BOX[t * 4 + 2] = Math.min(UV[o + 1], UV[o + 3], UV[o + 5]); BOX[t * 4 + 3] = Math.max(UV[o + 1], UV[o + 3], UV[o + 5])
    AREA[t] = L / 2
    const key = nk + Math.round(d / (2 * GAP))
    let list = buckets.get(key)
    if (!list) { list = []; buckets.set(key, list) }
    list.push(t)
  }
  const inside = (qx: number, qy: number, tri: number): boolean => {
    let sign = 0
    const o = tri * 6
    for (let k = 0; k < 3; k++) {
      const ia = o + k * 2, ib = o + (k === 2 ? 0 : k + 1) * 2
      const a0 = UV[ia], a1 = UV[ia + 1], b0 = UV[ib], b1 = UV[ib + 1]
      const len = Math.hypot(b0 - a0, b1 - a1) || 1
      const dist = ((b0 - a0) * (qy - a1) - (b1 - a1) * (qx - a0)) / len
      if (dist <= EPS && dist >= -EPS) continue
      const s = dist > 0 ? 1 : -1
      if (sign === 0) sign = s
      else if (s !== sign) return false
    }
    return true
  }
  const drop = new Uint8Array(n)
  let dropped = 0
  const CELL = 4
  const samples = new Float64Array(14)
  // (the triangles near the one tested, each once: stamped with its index + 1, not a Set cleared per triangle)
  const seen = new Int32Array(n)
  const near: number[] = []
  const cover: number[] = []
  for (const list of buckets.values()) {
    if (list.length < 2) continue
    // a grid over the plane, each triangle filed in every cell its box reaches
    // (15 bits each: a small-integer key, where `i * 1000003 + j` boxed a double on every lookup)
    const grid = new Map<number, number[]>()
    for (const t of list) {
      if (++work % COPLANAR_SLICE === 0) yield
      const i0 = Math.floor((BOX[t * 4] - EPS) / CELL), i1 = Math.floor((BOX[t * 4 + 1] + EPS) / CELL)
      const j0 = Math.floor((BOX[t * 4 + 2] - EPS) / CELL), j1 = Math.floor((BOX[t * 4 + 3] + EPS) / CELL)
      for (let i = i0; i <= i1; i++) for (let j = j0; j <= j1; j++) {
        const k = ((i & 0x7fff) << 15) | (j & 0x7fff)
        let c = grid.get(k)
        if (!c) { c = []; grid.set(k, c) }
        c.push(t)
      }
    }
    for (const S of list) {
      if (++work % COPLANAR_SLICE === 0) yield
      near.length = 0
      const sx0 = BOX[S * 4], sx1 = BOX[S * 4 + 1], sy0 = BOX[S * 4 + 2], sy1 = BOX[S * 4 + 3]
      const i0 = Math.floor((sx0 - EPS) / CELL), i1 = Math.floor((sx1 + EPS) / CELL)
      const j0 = Math.floor((sy0 - EPS) / CELL), j1 = Math.floor((sy1 + EPS) / CELL)
      for (let i = i0; i <= i1; i++) for (let j = j0; j <= j1; j++) {
        const c = grid.get(((i & 0x7fff) << 15) | (j & 0x7fff))
        if (c) for (const B of c) if (B !== S && seen[B] !== S + 1) { seen[B] = S + 1; near.push(B) }
      }
      if (!near.length) continue
      const so = S * 6
      const q00 = UV[so], q01 = UV[so + 1], q10 = UV[so + 2], q11 = UV[so + 3], q20 = UV[so + 4], q21 = UV[so + 5]
      samples[0] = q00; samples[1] = q01; samples[2] = q10; samples[3] = q11; samples[4] = q20; samples[5] = q21
      samples[6] = (q00 + q10) / 2; samples[7] = (q01 + q11) / 2; samples[8] = (q10 + q20) / 2; samples[9] = (q11 + q21) / 2
      samples[10] = (q20 + q00) / 2; samples[11] = (q21 + q01) / 2; samples[12] = (q00 + q10 + q20) / 3; samples[13] = (q01 + q11 + q21) / 3
      cover.length = 0
      let floorOn = false
      const sDown = (FL[S] & DOWN) !== 0, sd = D[S], sa = AREA[S]
      const sk0v = KEY[S * 3], sk1v = KEY[S * 3 + 1], sk2v = KEY[S * 3 + 2]
      for (const B of near) {
        if (drop[B] || Math.abs(D[B] - sd) > GAP) continue
        if (BOX[B * 4] > sx1 + EPS || BOX[B * 4 + 1] < sx0 - EPS || BOX[B * 4 + 2] > sy1 + EPS || BOX[B * 4 + 3] < sy0 - EPS) continue
        if (sDown && (FL[B] & UP) && !floorOn) {
          for (let k = 0; k < 14 && !floorOn; k += 2) if (inside(samples[k], samples[k + 1], B)) floorOn = true
        }
        if (AREA[B] < sa || (AREA[B] === sa && B > S)) continue
        const b0 = KEY[B * 3], b1 = KEY[B * 3 + 1], b2 = KEY[B * 3 + 2]
        let shared = 0, sk0 = -1, sk1 = -1
        for (let k = 0; k < 3; k++) {
          const sk = k === 0 ? sk0v : k === 1 ? sk1v : sk2v
          if (sk === b0 || sk === b1 || sk === b2) { shared++; if (sk0 < 0) sk0 = k; else sk1 = k }
        }
        if (shared === 2) {
          // an edge-sharing neighbour — the other half of the same quad — only touches, unless the two third corners
          // lie on the SAME side of that edge (a band drawn twice from the same end: Macy's)
          const e00 = UV[so + sk0 * 2], e01 = UV[so + sk0 * 2 + 1], e10 = UV[so + sk1 * 2], e11 = UV[so + sk1 * 2 + 1]
          const side = (q0: number, q1: number): number => (e10 - e00) * (q1 - e01) - (e11 - e01) * (q0 - e00)
          const st = so + (3 - sk0 - sk1) * 2
          const ka = KEY[S * 3 + sk0], kb = KEY[S * 3 + sk1]
          let bt = -1
          for (let k = 0; k < 3; k++) if (KEY[B * 3 + k] !== ka && KEY[B * 3 + k] !== kb) bt = B * 6 + k * 2
          if (bt < 0 || side(UV[st], UV[st + 1]) * side(UV[bt], UV[bt + 1]) <= 0) continue
        }
        cover.push(B)
      }
      let covered = cover.length > 0
      for (let k = 0; k < 14 && covered; k += 2) {
        let any = false
        for (const B of cover) if (inside(samples[k], samples[k + 1], B)) { any = true; break }
        if (!any) covered = false
      }
      if (covered || floorOn) { drop[S] = 1; dropped++ }
    }
  }
  if (dropped === 0) return 0
  const kept: number[] = []
  for (let t = 0; t < n; t++) if (!drop[t]) kept.push(idx[t * 3], idx[t * 3 + 1], idx[t * 3 + 2])
  idx.length = 0
  for (const k of kept) idx.push(k)
  return dropped
}

/**
 * Split every triangle with an edge longer than `max` metres into four, until none is — before a model is DRAPED on
 * the ground (render/landmarks.ts `drape`): a big slab draped only at its corners is a tilted plane, and the smaller
 * layers over it, draped at their own vertices, cut through it and fight (Union Square's deck, 2026-10-03).
 */
export function subdivideLong(mb: MeshBuilder, max: number): void {
  const P = mb.positions, N = mb.normals, U = mb.uvs, C = mb.colors
  const mid = (a: number, b: number): number => {
    P.push((P[a * 3] + P[b * 3]) / 2, (P[a * 3 + 1] + P[b * 3 + 1]) / 2, (P[a * 3 + 2] + P[b * 3 + 2]) / 2)
    N.push(N[a * 3], N[a * 3 + 1], N[a * 3 + 2])
    U.push((U[a * 2] + U[b * 2]) / 2, (U[a * 2 + 1] + U[b * 2 + 1]) / 2)
    C.push(C[a * 4], C[a * 4 + 1], C[a * 4 + 2], C[a * 4 + 3])
    return P.length / 3 - 1
  }
  const len = (a: number, b: number): number => Math.hypot(P[a * 3] - P[b * 3], P[a * 3 + 2] - P[b * 3 + 2])
  let tris = mb.indices.slice()
  for (let pass = 0; pass < 8; pass++) {
    const next: number[] = []
    let split = false
    for (let t = 0; t < tris.length; t += 3) {
      const [a, b, c] = [tris[t], tris[t + 1], tris[t + 2]]
      if (Math.max(len(a, b), len(b, c), len(c, a)) <= max) { next.push(a, b, c); continue }
      split = true
      const ab = mid(a, b), bc = mid(b, c), ca = mid(c, a)
      next.push(a, ab, ca, ab, b, bc, ca, bc, c, ab, bc, ca)
    }
    tris = next
    if (!split) break
  }
  mb.indices.length = 0
  for (const k of tris) mb.indices.push(k)
}
