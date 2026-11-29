/**
 * The model kit: every moving thing in the city, built out of boxes.
 *
 * Nothing here is loaded from a file. A car is nine boxes, a person is seven, a bird is two triangles — which
 * is the right trade for a city that wants forty cars and two hundred people on screen and has to draw them
 * all in a couple of calls. It is also why they can be recoloured per copy: the body panels are tagged so the
 * instance colour replaces them, and the glass and the wheels are tagged so it does not.
 *
 * The tag is the vertex colour's ALPHA: 1 means "this is a body panel, paint it whatever colour this copy
 * is", 0 means "keep the colour it was built with". Without that, a fleet of instanced cars is a fleet of
 * identical cars, or a fleet of cars with coloured windscreens.
 */
import { MeshBuilder } from './buildings.ts'

export type Rgb = [number, number, number]

export const BODY = 1      // recoloured per copy
export const FIXED = 0     // keeps its built colour
/**
 * A light source: keeps its built colour, and glows after dark.
 *
 * Carried in the vertex colour's alpha, like the body/fixed distinction. A street at night with dark lamp
 * heads on its lamp posts reads as a power cut, and the lamps are most of what gives a night street its
 * rhythm — a row of warm points receding down the road.
 */
export const EMIT = 0.5

/** An axis-aligned box from its centre and half-extents. Six quads, correctly wound and normalled. */
export function box(out: MeshBuilder, cx: number, cy: number, cz: number,
                    hx: number, hy: number, hz: number, colour: Rgb, tag = BODY): void {
  const faces: [[number, number, number][], [number, number, number]][] = [
    [[[-1, -1, 1], [1, -1, 1], [1, 1, 1], [-1, 1, 1]], [0, 0, 1]],
    [[[1, -1, -1], [-1, -1, -1], [-1, 1, -1], [1, 1, -1]], [0, 0, -1]],
    [[[1, -1, 1], [1, -1, -1], [1, 1, -1], [1, 1, 1]], [1, 0, 0]],
    [[[-1, -1, -1], [-1, -1, 1], [-1, 1, 1], [-1, 1, -1]], [-1, 0, 0]],
    [[[-1, 1, 1], [1, 1, 1], [1, 1, -1], [-1, 1, -1]], [0, 1, 0]],
    [[[-1, -1, -1], [1, -1, -1], [1, -1, 1], [-1, -1, 1]], [0, -1, 0]],
  ]
  for (const [corners, n] of faces) {
    out.quad(
      corners.map(([sx, sy, sz]) => [cx + sx * hx, cy + sy * hy, cz + sz * hz] as [number, number, number]),
      n, [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag,
    )
  }
}

/**
 * A planar quad, subdivided into a grid so no single triangle's edge exceeds `maxEdge`. Only for a face big
 * enough that depth precision or per-vertex interpolation actually suffers — a bridge deck slab, not a car
 * roof (BUGS.md #154: huge polygons on the bay bridge and the water break depth sorting and smear
 * per-vertex lighting across the middle of the triangle). `p` are the four corners, wound as `quad()` wants.
 */
function quadGrid(
  out: MeshBuilder,
  p: [number, number, number][],
  n: [number, number, number],
  uv: [number, number][],
  tint: [number, number, number],
  kind: number,
  maxEdge: number,
): void {
  const lenU = Math.hypot(p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2])
  const lenV = Math.hypot(p[3][0] - p[0][0], p[3][1] - p[0][1], p[3][2] - p[0][2])
  const nu = Math.max(1, Math.ceil(lenU / maxEdge))
  const nv = Math.max(1, Math.ceil(lenV / maxEdge))
  const at = (i: number, j: number): [number, number, number] => {
    const u = i / nu
    const v = j / nv
    // bilinear on the quad's four corners (p0..p3 in bl, br, tr, tl order, per quad()'s own convention)
    const bx = (1 - u) * (1 - v)
    const by = u * (1 - v)
    const cx2 = u * v
    const dx = (1 - u) * v
    return [
      p[0][0] * bx + p[1][0] * by + p[2][0] * cx2 + p[3][0] * dx,
      p[0][1] * bx + p[1][1] * by + p[2][1] * cx2 + p[3][1] * dx,
      p[0][2] * bx + p[1][2] * by + p[2][2] * cx2 + p[3][2] * dx,
    ]
  }
  const uvAt = (i: number, j: number): [number, number] => {
    const u = i / nu
    const v = j / nv
    return [
      uv[0][0] * (1 - u) * (1 - v) + uv[1][0] * u * (1 - v) + uv[2][0] * u * v + uv[3][0] * (1 - u) * v,
      uv[0][1] * (1 - u) * (1 - v) + uv[1][1] * u * (1 - v) + uv[2][1] * u * v + uv[3][1] * (1 - u) * v,
    ]
  }
  for (let j = 0; j < nv; j++) {
    for (let i = 0; i < nu; i++) {
      out.quad(
        [at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1)],
        n, [uvAt(i, j), uvAt(i + 1, j), uvAt(i + 1, j + 1), uvAt(i, j + 1)], tint, kind,
      )
    }
  }
}

/**
 * A box like `box()`, but its top and bottom faces — the only ones ever wide AND long enough to matter — are
 * subdivided so no triangle's edge exceeds `maxEdge`. For long flat things: a bridge deck slab, not a strut.
 */
export function boxSubdivided(out: MeshBuilder, cx: number, cy: number, cz: number,
                              hx: number, hy: number, hz: number, colour: Rgb, tag = BODY, maxEdge = 20): void {
  const P = (sx: number, sy: number, sz: number): [number, number, number] => [cx + sx * hx, cy + sy * hy, cz + sz * hz]
  // the four side faces: always thin in one dimension (hy, the slab's own thickness), so left alone
  const sides: [[number, number, number][], [number, number, number]][] = [
    [[[1, -1, 1], [1, -1, -1], [1, 1, -1], [1, 1, 1]], [1, 0, 0]],
    [[[-1, -1, -1], [-1, -1, 1], [-1, 1, 1], [-1, 1, -1]], [-1, 0, 0]],
  ]
  for (const [corners, n] of sides) {
    out.quad(corners.map(([sx, sy, sz]) => P(sx, sy, sz)), n, [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag)
  }
  quadGrid(out, [P(-1, 1, 1), P(1, 1, 1), P(1, 1, -1), P(-1, 1, -1)], [0, 1, 0],
    [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag, maxEdge)
  quadGrid(out, [P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1)], [0, -1, 0],
    [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag, maxEdge)
}

/**
 * A slab that follows a PROFILE: `hx` either side of x = `cx`, from z0 to z1, its top at `y(z)` and `thick` deep,
 * cut along z every `chunk` metres (each piece a plane between the profile's heights at its ends) and its top and
 * bottom subdivided to `maxEdge`. A bridge's roadway on a grade: `boxSubdivided` draws it in level steps, which at
 * 3% and 60 m a box is a 1.8 m stair the rider sinks into and floats over.
 */
export function slopedSlab(out: MeshBuilder, cx: number, hx: number, z0: number, z1: number, y: (z: number) => number,
                           thick: number, colour: Rgb, tag = BODY, maxEdge = 20, chunk = 20): void {
  const n = Math.max(1, Math.ceil((z1 - z0) / chunk))
  const uv: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
  for (let k = 0; k < n; k++) {
    const za = z0 + ((z1 - z0) * k) / n
    const zb = z0 + ((z1 - z0) * (k + 1)) / n
    const ya = y(za)
    const yb = y(zb)
    const xl = cx - hx
    const xr = cx + hx
    quadGrid(out, [[xl, yb, zb], [xr, yb, zb], [xr, ya, za], [xl, ya, za]], [0, 1, 0], uv, colour, tag, maxEdge)
    quadGrid(out, [[xl, ya - thick, za], [xr, ya - thick, za], [xr, yb - thick, zb], [xl, yb - thick, zb]], [0, -1, 0], uv, colour, tag, maxEdge)
    out.quad([[xr, yb - thick, zb], [xr, ya - thick, za], [xr, ya, za], [xr, yb, zb]], [1, 0, 0], uv, colour, tag)
    out.quad([[xl, ya - thick, za], [xl, yb - thick, zb], [xl, yb, zb], [xl, ya, za]], [-1, 0, 0], uv, colour, tag)
  }
}

/**
 * A straight member of rectangular section from a to b: `w` across it horizontally, `h` in the vertical plane through
 * it (for a vertical member, `w` along x). Beams, poles, cables, truss diagonals.
 */
export function strut(out: MeshBuilder, a: [number, number, number], b: [number, number, number], w: number, h: number, colour: Rgb, tag = FIXED, caps = true): void {
  const d = [b[0] - a[0], b[1] - a[1], b[2] - a[2]]
  const L = Math.hypot(d[0], d[1], d[2])
  if (L < 1e-4) return
  const t = [d[0] / L, d[1] / L, d[2] / L]
  let sv = Math.abs(t[1]) > 0.98 ? [1, 0, 0] : [t[2], 0, -t[0]]
  const sl = Math.hypot(sv[0], sv[1], sv[2])
  sv = [sv[0] / sl, sv[1] / sl, sv[2] / sl]
  const u = [t[1] * sv[2] - t[2] * sv[1], t[2] * sv[0] - t[0] * sv[2], t[0] * sv[1] - t[1] * sv[0]]
  const P = (p: [number, number, number], i: number, j: number): [number, number, number] =>
    [p[0] + sv[0] * i * w / 2 + u[0] * j * h / 2, p[1] + sv[1] * i * w / 2 + u[1] * j * h / 2, p[2] + sv[2] * i * w / 2 + u[2] * j * h / 2]
  const faces: [number, number, number, number][] = [[-1, -1, 1, -1], [1, -1, 1, 1], [1, 1, -1, 1], [-1, 1, -1, -1]]
  for (const [i0, j0, i1, j1] of faces) {
    const n: [number, number, number] = [sv[0] * (i0 + i1) / 2 + u[0] * (j0 + j1) / 2, sv[1] * (i0 + i1) / 2 + u[1] * (j0 + j1) / 2, sv[2] * (i0 + i1) / 2 + u[2] * (j0 + j1) / 2]
    out.quad([P(a, i0, j0), P(a, i1, j1), P(b, i1, j1), P(b, i0, j0)], n, [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag)
  }
  if (!caps) return               // a thin member seen from afar: its ends are never seen
  out.quad([P(a, -1, -1), P(a, -1, 1), P(a, 1, 1), P(a, 1, -1)], [-t[0], -t[1], -t[2]], [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag)
  out.quad([P(b, -1, -1), P(b, 1, -1), P(b, 1, 1), P(b, -1, 1)], [t[0], t[1], t[2]], [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag)
}

/**
 * Where a street lamp's light is, in the model's own frame (the lamp centre, metres): a lamp model registers itself
 * here (`LAMP_LIGHTS.set(parisLamp, [[0, 7.3, 0]])`) and the city's placer, finding it, lays the pool of light on the
 * ground under each head after dark (render/lamp-glow.ts). `r` overrides the pool's radius (default 0.7 × the height).
 */
export const LAMP_LIGHTS = new Map<(o: MeshBuilder) => void, { at: [number, number, number]; r?: number; warm?: number }[]>()

/** a vertex straight into a builder, with its own normal (for the smooth-shaded primitives below) */
function vtx(out: MeshBuilder, p: V3, n: V3, colour: Rgb, tag: number): number {
  const i = out.positions.length / 3
  const l = Math.hypot(n[0], n[1], n[2]) || 1
  out.positions.push(p[0], p[1], p[2])
  out.normals.push(n[0] / l, n[1] / l, n[2] / l)
  out.uvs.push(0, 0)
  out.colors.push(colour[0], colour[1], colour[2], tag)
  return i
}
/** a triangle of existing vertices, wound to face the mean of their normals (MeshBuilder.quad's convention) */
function tri(out: MeshBuilder, a: number, b: number, c: number): void {
  const P = out.positions, N = out.normals
  const ax = P[b * 3] - P[a * 3], ay = P[b * 3 + 1] - P[a * 3 + 1], az = P[b * 3 + 2] - P[a * 3 + 2]
  const bx = P[c * 3] - P[a * 3], by = P[c * 3 + 1] - P[a * 3 + 1], bz = P[c * 3 + 2] - P[a * 3 + 2]
  const nx = N[a * 3] + N[b * 3] + N[c * 3], ny = N[a * 3 + 1] + N[b * 3 + 1] + N[c * 3 + 1], nz = N[a * 3 + 2] + N[b * 3 + 2] + N[c * 3 + 2]
  const facing = (ay * bz - az * by) * nx + (az * bx - ax * bz) * ny + (ax * by - ay * bx) * nz
  if (facing > 0) out.indices.push(a, c, b)
  else out.indices.push(a, b, c)
}
type V3 = [number, number, number]

/**
 * A SMOOTH-SHADED solid of revolution about the vertical through (cx, cz): `profile` is [radius, y] from the bottom up,
 * each ring of `sides` vertices sharing one normal per vertex, so an eight-sided column shades round, as cast iron does,
 * for the triangles of a faceted prism. A step in the profile (two points at one y) makes a crisp ledge — a plinth's top,
 * a collar. A radius of 0 closes the end to a point; `capTop`/`capBottom` close a flat end. `phase` turns the first vertex
 * off +z (π/4 on four sides squares a lantern to the axes); `hard` gives each side its own normal (a faceted lantern pane).
 */
export function lathe(out: MeshBuilder, cx: number, cz: number, profile: [number, number][], sides: number, colour: Rgb,
                      tag = FIXED, o: { phase?: number; capTop?: boolean; capBottom?: boolean; hard?: boolean } = {}): void {
  const ph = o.phase ?? 0
  const ang = (j: number): number => (j / sides) * Math.PI * 2 + ph
  // per profile segment, its slope normal (dr/dy), averaged at shared points unless the step is a ledge
  const segN = (k: number): [number, number] => {
    const [r0, y0] = profile[k], [r1, y1] = profile[k + 1]
    const dy = y1 - y0, dr = r1 - r0, l = Math.hypot(dy, dr) || 1
    return [dy / l, -dr / l]                      // (radial, up)
  }
  for (let k = 0; k < profile.length - 1; k++) {
    const [r0, y0] = profile[k], [r1, y1] = profile[k + 1]
    if (r0 < 1e-5 && r1 < 1e-5) continue
    // smooth across the joint when the neighbouring segment turns gently (< ~40°), crisp otherwise
    const here = segN(k)
    const blend = (j: number): [number, number] => {
      if (j < 0 || j >= profile.length - 1) return here
      const t = segN(j)
      return here[0] * t[0] + here[1] * t[1] > 0.76 ? [(here[0] + t[0]) / 2, (here[1] + t[1]) / 2] : here
    }
    const nb = blend(k - 1), nt = blend(k + 1)
    if (o.hard) {
      for (let j = 0; j < sides; j++) {
        const am = (ang(j) + ang(j + 1)) / 2
        const n: V3 = [Math.sin(am) * here[0], here[1], Math.cos(am) * here[0]]
        const q = [[r0, y0, j], [r0, y0, j + 1], [r1, y1, j + 1], [r1, y1, j]].map(([r, y, jj]) => vtx(out, [cx + Math.sin(ang(jj)) * r, y, cz + Math.cos(ang(jj)) * r], n, colour, tag))
        tri(out, q[0], q[1], q[2]); tri(out, q[0], q[2], q[3])
      }
      continue
    }
    const bot: number[] = [], top: number[] = []
    for (let j = 0; j < sides; j++) {
      const s = Math.sin(ang(j)), c = Math.cos(ang(j))
      bot.push(vtx(out, [cx + s * r0, y0, cz + c * r0], [s * nb[0], nb[1], c * nb[0]], colour, tag))
      top.push(vtx(out, [cx + s * r1, y1, cz + c * r1], [s * nt[0], nt[1], c * nt[0]], colour, tag))
    }
    for (let j = 0; j < sides; j++) {
      const j1 = (j + 1) % sides
      if (r0 > 1e-5) tri(out, bot[j], bot[j1], top[j1])
      if (r1 > 1e-5) tri(out, bot[j], top[j1], top[j])
    }
  }
  const cap = (r: number, y: number, up: number): void => {
    if (r < 1e-5) return
    const c = vtx(out, [cx, y, cz], [0, up, 0], colour, tag)
    const ring: number[] = []
    for (let j = 0; j < sides; j++) ring.push(vtx(out, [cx + Math.sin(ang(j)) * r, y, cz + Math.cos(ang(j)) * r], [0, up, 0], colour, tag))
    for (let j = 0; j < sides; j++) tri(out, c, ring[j], ring[(j + 1) % sides])
  }
  if (o.capTop) cap(profile[profile.length - 1][0], profile[profile.length - 1][1], 1)
  if (o.capBottom) cap(profile[0][0], profile[0][1], -1)
}

/**
 * A SMOOTH round tube along a polyline — a crook arm, a scroll, a mast arm — `sides` round (5–6 is plenty for a thin arm),
 * the radius per point (taper) or one for all. Rings are turned by parallel transport, so a curl does not twist.
 */
export function tube(out: MeshBuilder, path: V3[], r: number | number[], sides: number, colour: Rgb, tag = FIXED): void {
  if (path.length < 2) return
  const rad = (i: number): number => (typeof r === 'number' ? r : r[Math.min(i, r.length - 1)])
  const sub = (a: V3, b: V3): V3 => [a[0] - b[0], a[1] - b[1], a[2] - b[2]]
  const norm = (a: V3): V3 => { const l = Math.hypot(a[0], a[1], a[2]) || 1; return [a[0] / l, a[1] / l, a[2] / l] }
  const cross = (a: V3, b: V3): V3 => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
  const tan = path.map((_, i) => norm(sub(path[Math.min(path.length - 1, i + 1)], path[Math.max(0, i - 1)])))
  let u = norm(cross(tan[0], Math.abs(tan[0][1]) > 0.9 ? [1, 0, 0] : [0, 1, 0]))
  let prev: number[] | null = null
  for (let i = 0; i < path.length; i++) {
    // carry the frame along: project the last side vector off the new tangent
    const t = tan[i]
    const d = u[0] * t[0] + u[1] * t[1] + u[2] * t[2]
    u = norm([u[0] - t[0] * d, u[1] - t[1] * d, u[2] - t[2] * d])
    const v = cross(t, u)
    const ring: number[] = []
    for (let j = 0; j < sides; j++) {
      const a = (j / sides) * Math.PI * 2
      const n: V3 = [u[0] * Math.cos(a) + v[0] * Math.sin(a), u[1] * Math.cos(a) + v[1] * Math.sin(a), u[2] * Math.cos(a) + v[2] * Math.sin(a)]
      const R = rad(i)
      ring.push(vtx(out, [path[i][0] + n[0] * R, path[i][1] + n[1] * R, path[i][2] + n[2] * R], n, colour, tag))
    }
    if (prev) for (let j = 0; j < sides; j++) {
      const j1 = (j + 1) % sides
      tri(out, prev[j], prev[j1], ring[j1]); tri(out, prev[j], ring[j1], ring[j])
    }
    prev = ring
  }
}

/** A box with its top face inset — a car roof, a bus front, anything that should not look like a brick. */
export function wedge(out: MeshBuilder, cx: number, cy: number, cz: number,
                      hx: number, hy: number, hz: number, inset: number, colour: Rgb, tag = BODY): void {
  const y0 = cy - hy
  const y1 = cy + hy
  const i = inset
  const p = (x: number, y: number, z: number): [number, number, number] => [cx + x, y, cz + z]
  // four sloping sides
  out.quad([p(-hx, y0, hz), p(hx, y0, hz), p(hx - i, y1, hz - i), p(-hx + i, y1, hz - i)],
    [0, 0.4, 0.9], [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag)
  out.quad([p(hx, y0, -hz), p(-hx, y0, -hz), p(-hx + i, y1, -hz + i), p(hx - i, y1, -hz + i)],
    [0, 0.4, -0.9], [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag)
  out.quad([p(hx, y0, hz), p(hx, y0, -hz), p(hx - i, y1, -hz + i), p(hx - i, y1, hz - i)],
    [0.9, 0.4, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag)
  out.quad([p(-hx, y0, -hz), p(-hx, y0, hz), p(-hx + i, y1, hz - i), p(-hx + i, y1, -hz + i)],
    [-0.9, 0.4, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag)
  out.quad([p(-hx + i, y1, hz - i), p(hx - i, y1, hz - i), p(hx - i, y1, -hz + i), p(-hx + i, y1, -hz + i)],
    [0, 1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag)
  out.quad([p(-hx, y0, -hz), p(hx, y0, -hz), p(hx, y0, hz), p(-hx, y0, hz)],
    [0, -1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag)
}

/**
 * A short cylinder about the x axis — a wheel.
 *
 * Worth the segments where a box is not: a bicycle's wheels are the two most recognisable circles in the
 * frame, they are close to the camera the whole session, and a square wheel is the sort of thing that makes
 * everything around it look unfinished.
 */
export function wheel(out: MeshBuilder, cx: number, cy: number, cz: number, r: number, halfWidth: number,
                      colour: Rgb, segments = 14): void {
  const ring = (s: number): [number, number, number][] =>
    Array.from({ length: segments }, (_, i) => {
      const a = (i / segments) * Math.PI * 2
      return [cx + s * halfWidth, cy + Math.sin(a) * r, cz + Math.cos(a) * r] as [number, number, number]
    })
  const left = ring(-1)
  const right = ring(1)
  for (let i = 0; i < segments; i++) {
    const j = (i + 1) % segments
    const nx = 0
    const ny = (left[i][1] - cy) / r
    const nz = (left[i][2] - cz) / r
    out.quad([left[i], right[i], right[j], left[j]], [nx, ny, nz],
      [[0, 0], [1, 0], [1, 1], [0, 1]], colour, FIXED)
  }
  // the sides, as fans, so a wheel seen head-on is not a hole
  for (const [side, dir] of [[left, -1], [right, 1]] as const) {
    for (let i = 0; i < segments; i++) {
      const j = (i + 1) % segments
      const base = out.positions.length / 3
      const centre: [number, number, number] = [cx + dir * halfWidth, cy, cz]
      const tri = dir > 0 ? [centre, side[i], side[j]] : [centre, side[j], side[i]]
      for (const v of tri) {
        out.positions.push(v[0], v[1], v[2])
        out.normals.push(dir, 0, 0)
        out.uvs.push(0, 0)
        out.colors.push(colour[0], colour[1], colour[2], FIXED)
      }
      out.indices.push(base, base + 1, base + 2)
    }
  }
}

const TYRE: Rgb = [0.09, 0.09, 0.10]
const GLASS: Rgb = [0.30, 0.44, 0.52]
const LIGHT: Rgb = [1.0, 0.94, 0.72]
const RED: Rgb = [0.75, 0.13, 0.10]
const DARK: Rgb = [0.16, 0.16, 0.18]

/** Wheels, as flattened boxes. At this scale nobody counts the sides of a cylinder. */
function wheels(out: MeshBuilder, halfLength: number, halfWidth: number, r: number, axles: number[]): void {
  for (const z of axles) {
    for (const s of [-1, 1]) {
      box(out, s * halfWidth, r, z * halfLength, 0.09, r, r, TYRE, FIXED)
    }
  }
}

/**
 * A car, built from a **side profile swept across the width** rather than from stacked boxes.
 *
 * A car is one of the few shapes everybody knows by heart, and a box with a smaller box on top does not read
 * as one — it reads as a box with a smaller box on top, which is what the first version looked like. What
 * makes a silhouette a car is the profile: a low nose, a bonnet rising to a raked windscreen, a roof, a
 * faster-raked rear screen, a short boot, and wheel arches cut into the bottom. Sweeping that outline gives
 * all of it for about ninety triangles.
 *
 * The sweep is done in three slices — near side, centre, far side — with the outer slices pulled in and down
 * slightly, which rounds the body off and catches the light along the flanks instead of leaving a flat slab.
 *
 * Local frame: +z is forward, y up, origin on the road, so a vehicle's matrix is a position and a heading.
 */
export function car(out: MeshBuilder): void {
  const L = 2.1        // half length
  const W = 0.86       // half width
  const paint: Rgb = [0.8, 0.8, 0.8]

  // the profile, as (z, y) pairs running clockwise from the front bumper over the roof and back
  const profile: [number, number][] = [
    [L, 0.34], [L, 0.62], [L * 0.86, 0.74],          // nose and bonnet line
    [L * 0.42, 0.80], [L * 0.24, 1.16],              // scuttle up into the windscreen
    [-L * 0.16, 1.24], [-L * 0.52, 1.10],            // roof, then the rear screen falling away
    [-L * 0.80, 0.86], [-L, 0.78], [-L, 0.34],       // boot and tail
  ]

  // three slices across the width: the body tucks in at the sides
  const slices: [number, number, number][] = [[-W, 0.90, 0.97], [0, 1, 1], [W, 0.90, 0.97]]
  const at = (si: number, pi: number): [number, number, number] => {
    const [x, tuck, drop] = slices[si]
    const [z, y] = profile[pi]
    return [x, 0.34 + (y - 0.34) * drop, z * (si === 1 ? 1 : tuck * 0.02 + 0.98)]
  }

  // the shell: quads between neighbouring slices, all the way round the profile
  for (let si = 0; si < slices.length - 1; si++) {
    for (let pi = 0; pi < profile.length - 1; pi++) {
      const a = at(si, pi)
      const b = at(si, pi + 1)
      const c = at(si + 1, pi + 1)
      const d = at(si + 1, pi)
      // the outward normal of a shell panel points away from the car's middle
      const nz = profile[pi + 1][1] - profile[pi][1]
      const ny = profile[pi][0] - profile[pi + 1][0]
      const len = Math.hypot(ny, nz) || 1
      out.quad([a, b, c, d], [0, ny / len, nz / len], [[0, 0], [1, 0], [1, 1], [0, 1]], paint, BODY)
    }
  }

  // the flanks, capping the sweep at each side
  for (const [si, dir] of [[0, -1], [slices.length - 1, 1]] as const) {
    for (let pi = 1; pi < profile.length - 1; pi++) {
      const a = at(si, 0)
      const b = at(si, pi)
      const c = at(si, pi + 1)
      const base = out.positions.length / 3
      for (const v of dir < 0 ? [a, c, b] : [a, b, c]) {
        out.positions.push(v[0], v[1], v[2])
        out.normals.push(dir, 0, 0)
        out.uvs.push(0, 0)
        out.colors.push(paint[0], paint[1], paint[2], BODY)
      }
      out.indices.push(base, base + 1, base + 2)
    }
  }

  // the floor, so the car is closed from below
  out.quad([[-W, 0.3, -L], [W, 0.3, -L], [W, 0.3, L], [-W, 0.3, L]],
    [0, -1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], [0.12, 0.12, 0.13], FIXED)

  // glass, sitting just proud of the shell so it never z-fights with the panel behind it
  const glassAt = (z: number, y0: number, y1: number, w: number): void => {
    box(out, 0, (y0 + y1) / 2, z, w, (y1 - y0) / 2, 0.03, GLASS, FIXED)
  }
  glassAt(L * 0.30, 0.86, 1.18, W * 0.78)        // windscreen
  glassAt(-L * 0.46, 0.88, 1.12, W * 0.76)       // rear screen
  for (const s of [-1, 1]) box(out, s * W * 0.93, 1.02, -L * 0.1, 0.03, 0.15, L * 0.28, GLASS, FIXED)

  box(out, 0, 0.55, L * 1.005, W * 0.66, 0.09, 0.05, LIGHT, EMIT)      // headlights
  box(out, 0, 0.60, -L * 1.005, W * 0.66, 0.08, 0.05, RED, EMIT)       // tail lights
  box(out, 0, 0.40, L * 1.01, W * 0.82, 0.08, 0.04, DARK, FIXED)       // front bumper
  box(out, 0, 0.40, -L * 1.01, W * 0.82, 0.08, 0.04, DARK, FIXED)      // rear bumper

  // wheels sitting in their arches, with a hub so they do not read as black blocks
  for (const z of [L * 0.62, -L * 0.62]) {
    for (const sx of [-1, 1]) {
      box(out, sx * W * 0.95, 0.32, z, 0.08, 0.32, 0.32, TYRE, FIXED)
      box(out, sx * W * 1.0, 0.32, z, 0.03, 0.15, 0.15, [0.62, 0.63, 0.66], FIXED)
    }
  }
}

/**
 * A city bus, swept from a side profile like the car.
 *
 * A bus is a box in a way a car is not, but it is not a brick: the windscreen rakes back, the roof is domed,
 * the skirt tucks under below the windows, and the front is rounded. Those four things are the difference
 * between a bus and the orange slab this used to be.
 */
export function bus(out: MeshBuilder): void {
  const L = 5.6         // half length
  const W = 1.28        // half width
  const paint: Rgb = [0.85, 0.35, 0.18]

  // (z, y) round the side, from the bottom of the nose over the roof to the tail
  const profile: [number, number][] = [
    [L, 0.42], [L, 1.9], [L * 0.97, 2.62],              // nose, up the raked windscreen
    [L * 0.84, 3.02], [L * 0.4, 3.12],                  // over the front of the roof
    [-L * 0.55, 3.12], [-L * 0.9, 3.0],                 // the roof, doming down at the back
    [-L, 2.6], [-L, 0.42],                              // the tail
  ]
  const slices: [number, number][] = [[-W, 0.965], [0, 1], [W, 0.965]]
  const at = (si: number, pi: number): [number, number, number] => {
    const [x, tuck] = slices[si]
    const [z, y] = profile[pi]
    return [x, 0.42 + (y - 0.42) * (si === 1 ? 1 : 0.995), z * tuck]
  }

  for (let si = 0; si < slices.length - 1; si++) {
    for (let pi = 0; pi < profile.length - 1; pi++) {
      const nz = profile[pi + 1][1] - profile[pi][1]
      const ny = profile[pi][0] - profile[pi + 1][0]
      const len = Math.hypot(ny, nz) || 1
      out.quad([at(si, pi), at(si, pi + 1), at(si + 1, pi + 1), at(si + 1, pi)],
        [0, ny / len, nz / len], [[0, 0], [1, 0], [1, 1], [0, 1]], paint, BODY)
    }
  }
  for (const [si, dir] of [[0, -1], [slices.length - 1, 1]] as const) {
    for (let pi = 1; pi < profile.length - 1; pi++) {
      const base = out.positions.length / 3
      const tri = dir < 0 ? [at(si, 0), at(si, pi + 1), at(si, pi)] : [at(si, 0), at(si, pi), at(si, pi + 1)]
      for (const v of tri) {
        out.positions.push(v[0], v[1], v[2])
        out.normals.push(dir, 0, 0)
        out.uvs.push(0, 0)
        out.colors.push(paint[0], paint[1], paint[2], BODY)
      }
      out.indices.push(base, base + 1, base + 2)
    }
  }
  out.quad([[-W, 0.4, -L], [W, 0.4, -L], [W, 0.4, L], [-W, 0.4, L]],
    [0, -1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], [0.12, 0.12, 0.13], FIXED)

  // the glazing: a long band down each side, a raked screen at each end
  for (const s of [-1, 1]) box(out, s * W * 0.99, 2.22, -0.2, 0.035, 0.46, L * 0.8, GLASS, FIXED)
  box(out, 0, 2.28, L * 0.955, W * 0.88, 0.5, 0.04, GLASS, FIXED)
  box(out, 0, 2.3, -L * 0.97, W * 0.88, 0.42, 0.04, GLASS, FIXED)
  box(out, 0, 2.86, L * 0.93, W * 0.5, 0.15, 0.05, [0.1, 0.1, 0.12], FIXED)   // destination blind
  box(out, 0, 0.55, L * 0.99, W * 0.78, 0.2, 0.05, LIGHT, FIXED)
  box(out, 0, 0.68, -L * 0.99, W * 0.78, 0.17, 0.05, RED, FIXED)
  box(out, 0, 0.72, 0, W * 1.0, 0.3, L * 0.97, DARK, FIXED)                    // the skirt under the windows
  // the doors, which are most of what says "bus" from the pavement
  for (const z of [L * 0.55, -L * 0.15]) box(out, W * 1.0, 1.55, z, 0.03, 0.95, 0.42, DARK, FIXED)
  wheels(out, L * 0.72, W * 0.94, 0.46, [-1, 1])
}

/**
 * One carriage of a train, swept from a side profile like the car and the bus.
 *
 * A carriage is the most box-like thing in the city and still not a box: the ends are rounded, the roof is
 * domed and carries equipment, and the body tucks in above the solebar. Trains are seen end-on down a track
 * more often than side-on, so the nose is where the effort goes.
 */
export function carriage(out: MeshBuilder): void {
  const L = 8.5
  const W = 1.42
  const paint: Rgb = [0.74, 0.76, 0.80]

  const profile: [number, number][] = [
    [L, 0.95], [L, 2.3], [L * 0.94, 3.0],            // the nose, raking back into the cab roof
    [L * 0.8, 3.36], [L * 0.45, 3.44],
    [-L * 0.45, 3.44], [-L * 0.8, 3.36],             // the roof, domed along its length
    [-L * 0.94, 3.0], [-L, 2.3], [-L, 0.95],
  ]
  const slices: [number, number][] = [[-W, 0.96], [0, 1], [W, 0.96]]
  const at = (si: number, pi: number): [number, number, number] => {
    const [x, tuck] = slices[si]
    const [z, y] = profile[pi]
    return [x, 0.95 + (y - 0.95) * (si === 1 ? 1 : 0.99), z * tuck]
  }

  for (let si = 0; si < slices.length - 1; si++) {
    for (let pi = 0; pi < profile.length - 1; pi++) {
      const nz = profile[pi + 1][1] - profile[pi][1]
      const ny = profile[pi][0] - profile[pi + 1][0]
      const len = Math.hypot(ny, nz) || 1
      out.quad([at(si, pi), at(si, pi + 1), at(si + 1, pi + 1), at(si + 1, pi)],
        [0, ny / len, nz / len], [[0, 0], [1, 0], [1, 1], [0, 1]], paint, BODY)
    }
  }
  for (const [si, dir] of [[0, -1], [slices.length - 1, 1]] as const) {
    for (let pi = 1; pi < profile.length - 1; pi++) {
      const base = out.positions.length / 3
      const tri = dir < 0 ? [at(si, 0), at(si, pi + 1), at(si, pi)] : [at(si, 0), at(si, pi), at(si, pi + 1)]
      for (const v of tri) {
        out.positions.push(v[0], v[1], v[2])
        out.normals.push(dir, 0, 0)
        out.uvs.push(0, 0)
        out.colors.push(paint[0], paint[1], paint[2], BODY)
      }
      out.indices.push(base, base + 1, base + 2)
    }
  }

  box(out, 0, 1.28, 0, W * 1.005, 0.3, L * 0.99, [0.2, 0.36, 0.62], FIXED)     // livery stripe
  for (const s of [-1, 1]) box(out, s * W * 0.99, 2.6, 0, 0.035, 0.44, L * 0.86, GLASS, FIXED)
  box(out, 0, 2.62, L * 0.9, W * 0.86, 0.46, 0.05, GLASS, FIXED)               // cab windscreen
  box(out, 0, 2.62, -L * 0.9, W * 0.86, 0.46, 0.05, GLASS, FIXED)
  box(out, 0, 1.55, L * 0.99, W * 0.6, 0.18, 0.05, LIGHT, FIXED)               // headlights
  box(out, 0, 1.55, -L * 0.99, W * 0.6, 0.16, 0.05, RED, FIXED)
  box(out, 0, 3.56, 0.4, W * 0.5, 0.14, L * 0.35, DARK, FIXED)                 // roof equipment
  box(out, 0, 0.78, 0, W * 0.86, 0.22, L * 0.92, DARK, FIXED)                  // solebar and underframe
  for (const z of [L * 0.55, -L * 0.55]) box(out, W * 1.0, 2.0, z, 0.03, 0.85, 0.4, DARK, FIXED)  // doors
  wheels(out, L * 0.74, W * 0.8, 0.42, [-1, 1])
}

/**
 * A person. Seven boxes, and the only articulation is the legs and arms swinging — which is enough, because
 * what reads as walking at twenty metres is the gait, not the model.
 *
 * Built in three parts so the walk cycle can rotate them: `personBody`, `personLeg`, `personArm`. The limbs
 * have their pivot at the TOP of the box, at the origin, so a rotation about x swings them from the hip and
 * the shoulder rather than about their middle.
 */
export function personBody(out: MeshBuilder): void {
  box(out, 0, 1.26, 0, 0.19, 0.28, 0.12, [0.5, 0.5, 0.55])            // torso
  box(out, 0, 0.92, 0, 0.17, 0.10, 0.11, [0.28, 0.30, 0.36], FIXED)   // hips
}

/*
 * Head and hair are their own parts, each taking its colour per copy, so a walker's skin and hair are
 * THEIRS — and match the avatar-kit body they are given up close. Fixed colours made everyone in the city
 * the same person from the neck up.
 */
export function personHead(out: MeshBuilder): void {
  box(out, 0, 1.69, 0, 0.115, 0.135, 0.11, [1, 1, 1])
}

export function personHair(out: MeshBuilder): void {
  box(out, 0, 1.80, -0.01, 0.125, 0.06, 0.125, [1, 1, 1])
}

/**
 * A torso whose ORIGIN IS THE HIPS, for a rider leaning over the bars.
 *
 * `personBody` has its origin at the feet, which is right for someone standing and wrong for someone
 * leaning: rotating it forward swings the whole body about the ankles and folds the rider in half. A
 * cyclist pivots at the hips, so the model does too.
 */
export function riderTorso(out: MeshBuilder): void {
  box(out, 0, 0.30, 0, 0.19, 0.30, 0.13, [0.5, 0.5, 0.55])            // torso, hips to shoulders
  box(out, 0, 0.04, 0, 0.17, 0.09, 0.12, [0.28, 0.30, 0.36], FIXED)   // hips
  box(out, 0, 0.71, 0.02, 0.115, 0.13, 0.11, [0.86, 0.68, 0.54], FIXED)  // head
  box(out, 0, 0.83, 0.02, 0.125, 0.05, 0.12, [0.82, 0.24, 0.22], FIXED)  // helmet
  box(out, 0, 0.55, 0, 0.21, 0.06, 0.12, [0.5, 0.5, 0.55])            // shoulders
}

export function personLeg(out: MeshBuilder): void {
  box(out, 0, -0.44, 0, 0.075, 0.44, 0.09, [0.22, 0.24, 0.32], FIXED)
  box(out, 0, -0.86, 0.03, 0.08, 0.05, 0.13, [0.12, 0.12, 0.14], FIXED)   // shoe
}

export function personArm(out: MeshBuilder): void {
  box(out, 0, -0.26, 0, 0.055, 0.26, 0.065, [0.5, 0.5, 0.55])
  box(out, 0, -0.55, 0, 0.055, 0.05, 0.06, [0.86, 0.68, 0.54], FIXED)     // hand
}

/**
 * A bird: a pair of swept wings, drawn double-sided so it reads from above and below. At the size it is seen
 * it is four triangles and a suggestion.
 *
 * Both wings are built here as real geometry. An earlier version mirrored the first wing by pushing extra
 * POSITIONS only — leaving normals, colours and indices behind — which desynchronised the vertex buffers and
 * drew a pair of grey triangles the size of a city block across the middle of the screen.
 */
export function birdWing(out: MeshBuilder): void {
  const c: Rgb = [0.12, 0.12, 0.14]
  const tris: [number, number, number][][] = []
  for (const side of [1, -1]) {
    const tip: [number, number, number] = [0.62 * side, 0.10, -0.16]
    const root: [number, number, number] = [0, 0, 0.08]
    const tail: [number, number, number] = [0, 0, -0.08]
    // wound both ways so the bird is visible from above and below without turning culling off
    tris.push(side > 0 ? [root, tail, tip] : [tail, root, tip])
    tris.push(side > 0 ? [tail, root, tip] : [root, tail, tip])
  }
  for (const t of tris) {
    const base = out.positions.length / 3
    const n: [number, number, number] = [0, 1, 0]
    for (const p of t) {
      out.positions.push(p[0], p[1], p[2])
      out.normals.push(n[0], n[1], n[2])
      out.uvs.push(0, 0)
      out.colors.push(c[0], c[1], c[2], 0)
    }
    out.indices.push(base, base + 1, base + 2)
  }
}

/** An airliner, seen from a long way down: fuselage, wings, tail. */
export function plane(out: MeshBuilder): void {
  const white: Rgb = [0.92, 0.93, 0.95]
  box(out, 0, 0, 0, 1.1, 1.1, 9.5, white)                       // fuselage
  box(out, 0, 0, 1.0, 12.5, 0.22, 2.2, white)                   // wings
  box(out, 0, 0, -8.0, 4.6, 0.2, 1.2, white)                    // tailplane
  box(out, 0, 1.9, -8.2, 0.18, 1.9, 1.5, [0.22, 0.34, 0.6], FIXED)   // fin
  for (const s of [-1, 1]) box(out, s * 5.0, -0.7, 1.4, 0.8, 0.8, 1.6, [0.55, 0.57, 0.62], FIXED)
}

/** A lamp post: column, bracket and a head that glows a little even by day. */
/**
 * A lamp on a wall, the Paris way: an iron bracket out from the facade and a lantern hanging at its end.
 * Local +z points away from the wall.
 */
export function wallLamp(out: MeshBuilder): void {
  const iron: Rgb = [0.10, 0.11, 0.12]
  box(out, 0, 0, 0.03, 0.08, 0.12, 0.03, iron, FIXED)          // the plate on the wall
  box(out, 0, 0.06, 0.3, 0.025, 0.025, 0.3, iron, FIXED)       // the arm
  box(out, 0, -0.1, 0.58, 0.02, 0.14, 0.02, iron, FIXED)       // the drop
  box(out, 0, -0.34, 0.58, 0.13, 0.15, 0.13, [1.0, 0.92, 0.70], EMIT)
  box(out, 0, -0.16, 0.58, 0.16, 0.03, 0.16, iron, FIXED)      // the cap
}

export function lampPost(out: MeshBuilder): void {
  const iron: Rgb = [0.17, 0.18, 0.19]
  box(out, 0, 0.12, 0, 0.16, 0.12, 0.16, iron, FIXED)
  box(out, 0, 2.3, 0, 0.065, 2.2, 0.065, iron, FIXED)
  box(out, 0, 4.45, 0.28, 0.05, 0.05, 0.32, iron, FIXED)
  box(out, 0, 4.36, 0.58, 0.17, 0.10, 0.17, [1.0, 0.93, 0.72], EMIT)
}
LAMP_LIGHTS.set(lampPost, [{ at: [0, 4.3, 0.58] }])
LAMP_LIGHTS.set(wallLamp, [{ at: [0, -0.34, 0.9] }])

/**
 * A traffic light: a post, a head with three lamps, and a hood over each.
 *
 * Faces +z, which is the direction the traffic it stops comes FROM — so it is placed looking back down the
 * street at the drivers, not along it. Getting that backwards is the sort of thing nobody can name but
 * everybody notices.
 */
export function trafficLight(out: MeshBuilder): void {
  const iron: Rgb = [0.16, 0.17, 0.18]
  box(out, 0, 0.1, 0, 0.14, 0.1, 0.14, iron, FIXED)                      // base
  box(out, 0, 1.6, 0, 0.055, 1.5, 0.055, iron, FIXED)                    // post
  box(out, 0, 3.35, 0, 0.16, 0.42, 0.11, [0.1, 0.11, 0.12], FIXED)       // the head
  // red, amber, green, each in its own hood — DARK lenses: the lit one is drawn live over it (render/lamps.ts),
  // because the lights are timed now (sim/signals.ts) and all three glowing at once could not be read
  const lamps: [number, Rgb][] = [[3.66, [0.22, 0.06, 0.05]], [3.35, [0.24, 0.17, 0.05]], [3.04, [0.05, 0.2, 0.09]]]
  for (const [y, colour] of lamps) {
    box(out, 0, y, 0.12, 0.085, 0.085, 0.03, colour, FIXED)
    box(out, 0, y + 0.11, 0.15, 0.1, 0.02, 0.06, [0.08, 0.09, 0.1], FIXED)   // the hood above it
  }
}

/** A bench, facing +z. */
/**
 * A bollard — a Paris potelet: a slim dark post with a ring near the top, knee to thigh high, set along
 * the kerb every metre and a half to keep cars off a narrow pavement. A factory rather than a model,
 * because the colour belongs to the region.
 */
export function bollard(colour: Rgb, height: number): (out: MeshBuilder) => void {
  // (the post and its ring with no faces underneath, and no cap: forty vertices, not seventy-two — Paris has hundreds of
  // thousands of them, and a tile's worth of pavement is thousands: owner, 2026-10-29, "paris has them very commonly")
  const open = (out: MeshBuilder, cy: number, h: number, r: number): void => {
    const P = (sx: number, sy: number, sz: number): [number, number, number] => [sx * r, cy + sy * h, sz * r]
    for (const [c, n] of [
      [[P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1)], [0, 0, 1]],
      [[P(1, -1, -1), P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1)], [0, 0, -1]],
      [[P(1, -1, 1), P(1, -1, -1), P(1, 1, -1), P(1, 1, 1)], [1, 0, 0]],
      [[P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1)], [-1, 0, 0]],
      [[P(-1, 1, 1), P(1, 1, 1), P(1, 1, -1), P(-1, 1, -1)], [0, 1, 0]],
    ] as [[number, number, number][], [number, number, number]][]) out.quad(c, n, [[0, 0], [1, 0], [1, 1], [0, 1]], colour, FIXED)
  }
  return (out) => {
    open(out, height / 2, height / 2, 0.045)
    open(out, height - 0.09, 0.025, 0.062)
  }
}

/**
 * A box of half-extents (hx, hy, hz) about (cx, cy, cz), turned `tilt` radians about the x axis (positive leans its
 * top towards −z). For a bench's slats and its frames' raked members.
 */
export function slab(out: MeshBuilder, cx: number, cy: number, cz: number, hx: number, hy: number, hz: number, tilt: number,
              colour: Rgb, tag = FIXED): void {
  const c = Math.cos(tilt), s = Math.sin(tilt)
  // (y, z) turned about x: y' = y c + z s, z' = −y s + z c
  const P = (sx: number, sy: number, sz: number): [number, number, number] => {
    const y = sy * hy, z = sz * hz
    return [cx + sx * hx, cy + y * c + z * s, cz - y * s + z * c]
  }
  const N = (x: number, y: number, z: number): [number, number, number] => [x, y * c + z * s, -y * s + z * c]
  const faces: [[number, number, number][], [number, number, number]][] = [
    [[[-1, -1, 1], [1, -1, 1], [1, 1, 1], [-1, 1, 1]], N(0, 0, 1)],
    [[[1, -1, -1], [-1, -1, -1], [-1, 1, -1], [1, 1, -1]], N(0, 0, -1)],
    [[[1, -1, 1], [1, -1, -1], [1, 1, -1], [1, 1, 1]], N(1, 0, 0)],
    [[[-1, -1, -1], [-1, -1, 1], [-1, 1, 1], [-1, 1, -1]], N(-1, 0, 0)],
    [[[-1, 1, 1], [1, 1, 1], [1, 1, -1], [-1, 1, -1]], N(0, 1, 0)],
    [[[-1, -1, -1], [1, -1, -1], [1, -1, 1], [-1, -1, 1]], N(0, -1, 0)],
  ]
  for (const [corners, n] of faces) out.quad(corners.map(([a, b, d]) => P(a, b, d)), n, [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag)
}

/** A member along a side profile at x: boxes from point to point of `pts` ([z, y]), `w` wide in x and `t` thick. */
export function member(out: MeshBuilder, x: number, pts: [number, number][], w: number, t: number, colour: Rgb): void {
  for (let k = 0; k + 1 < pts.length; k++) {
    const [za, ya] = pts[k], [zb, yb] = pts[k + 1]
    const L = Math.hypot(zb - za, yb - ya)
    // (each piece runs half a thickness past its ends, so the joints close)
    slab(out, x, (ya + yb) / 2, (za + zb) / 2, w / 2, t / 2, L / 2 + t / 2, Math.atan2(yb - ya, zb - za), colour)
  }
}

/**
 * THE SIDEWALK BENCH (owner, 2026-10-06, with photographs of real ones: "the legs and arms are not aligned with the
 * wood parts … we only need one bench, but it should look really good"): San Francisco's permanent pavement bench,
 * black cast-iron ends and weathered hardwood slats. 1.8 m long, seat 0.44 m up. Faces +z, the sitter's back to −z.
 *
 * Everything hangs off ONE side profile, the curve the slats lie on: forward along the seat, rounding up into the
 * reclined back. The slats are laid on it at a fixed pitch, and each iron frame is the same curve lowered by a slat's
 * thickness, so the wood rests on the iron wherever it is. The legs come down from points ON that frame, the arm
 * scrolls down onto the seat's front edge, and its back end meets the back.
 */
export function bench(out: MeshBuilder): void {
  const iron: Rgb = [0.065, 0.07, 0.075]
  const woods: Rgb[] = [[0.44, 0.37, 0.29], [0.41, 0.34, 0.27], [0.46, 0.39, 0.31], [0.42, 0.36, 0.29], [0.45, 0.37, 0.28]]
  const L = 0.9, SLAT = 0.024
  // the curve the slats lie on, [z, y], front of the seat to the top of the back
  const curve: [number, number][] = [[0.25, 0.445], [0.12, 0.432], [-0.02, 0.42], [-0.13, 0.425], [-0.2, 0.455], [-0.245, 0.52],
    [-0.272, 0.6], [-0.292, 0.69], [-0.308, 0.78], [-0.32, 0.86]]
  const lens: number[] = [0]
  for (let k = 1; k < curve.length; k++) lens.push(lens[k - 1] + Math.hypot(curve[k][0] - curve[k - 1][0], curve[k][1] - curve[k - 1][1]))
  const total = lens[lens.length - 1]
  const at = (s: number): { z: number; y: number; tz: number; ty: number } => {
    let k = 1
    while (k < curve.length - 1 && lens[k] < s) k++
    const u = (s - lens[k - 1]) / (lens[k] - lens[k - 1] || 1)
    const [za, ya] = curve[k - 1], [zb, yb] = curve[k]
    const d = lens[k] - lens[k - 1] || 1
    return { z: za + (zb - za) * u, y: ya + (yb - ya) * u, tz: (zb - za) / d, ty: (yb - ya) / d }
  }
  // the slats: 6.5 cm wide at 8.5 cm pitch, each turned to the curve where it lies
  let n = 0
  for (let s = 0.035; s < total - 0.02; s += 0.085, n++) {
    const p = at(s)
    // lifted half a slat off the curve along its normal (the curve runs front to back, so (ty, −tz) is up on the seat
    // and forward, towards the sitter, on the back)
    const nz = p.ty, ny = -p.tz
    slab(out, 0, p.y + ny * SLAT / 2, p.z + nz * SLAT / 2, L, SLAT / 2, 0.0325, Math.atan2(p.ty, p.tz), woods[n % woods.length])
  }
  // the frames: the curve lowered by a slat (along the same normal), sampled up to the top slat's top edge and no
  // further, so nothing stands up past the wood
  const top = 0.035 + (n - 1) * 0.085 + 0.03
  const frame: [number, number][] = []
  for (let s = 0; ; s = Math.min(top, s + 0.04)) {
    const p = at(s)
    frame.push([p.z - p.ty * 0.022, p.y + p.tz * 0.022])
    if (s >= top) break
  }
  for (const x of [-0.8, 0, 0.8]) {
    const outer = x !== 0
    member(out, x, frame, outer ? 0.045 : 0.035, 0.04, iron)
    // the front leg, splayed a little forward to its foot; the rear leg, raked back from under the seat
    member(out, x, [[0.235, 0.41], [0.25, 0.22], [0.29, 0.03]], outer ? 0.05 : 0.04, 0.045, iron)
    member(out, x, [[-0.11, 0.405], [-0.2, 0.2], [-0.31, 0.03]], outer ? 0.05 : 0.04, 0.045, iron)
    // the feet
    box(out, x, 0.015, 0.3, outer ? 0.04 : 0.03, 0.015, 0.055, iron, FIXED)
    box(out, x, 0.015, -0.32, outer ? 0.04 : 0.03, 0.015, 0.055, iron, FIXED)
    if (!outer) continue
    // the arm: from the back, level forward over the seat, scrolled over at its front and down onto the seat's edge
    member(out, x * 1.02, [[-0.275, 0.64], [-0.1, 0.655], [0.1, 0.655], [0.2, 0.645], [0.245, 0.625], [0.262, 0.592], [0.255, 0.56],
      [0.232, 0.548], [0.236, 0.5], [0.24, 0.45]], 0.055, 0.032, iron)
  }
  // a stretcher between the ends, low down and back from the legs
  box(out, 0, 0.16, -0.17, 0.8, 0.014, 0.014, iron, FIXED)
}

/** An upright n-sided prism about the y axis, from y0 to y1, radius r (optionally narrowing to r1 at the top). */
export function prism(out: MeshBuilder, cx: number, cz: number, y0: number, y1: number, r: number, sides: number,
                      colour: Rgb, tag = FIXED, r1 = r, cap = true, phase = 0): void {
  // (`phase` turns the first vertex off +z: π/4 on four sides stands a square lantern square to the axes)
  for (let i = 0; i < sides; i++) {
    const a0 = (i / sides) * Math.PI * 2 + phase
    const a1 = ((i + 1) / sides) * Math.PI * 2 + phase
    const am = (a0 + a1) / 2
    out.quad([
      [cx + Math.sin(a0) * r, y0, cz + Math.cos(a0) * r], [cx + Math.sin(a1) * r, y0, cz + Math.cos(a1) * r],
      [cx + Math.sin(a1) * r1, y1, cz + Math.cos(a1) * r1], [cx + Math.sin(a0) * r1, y1, cz + Math.cos(a0) * r1],
    ], [Math.sin(am), (r - r1) / Math.max(0.01, y1 - y0), Math.cos(am)], [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag)
  }
  if (!cap || r1 <= 0.001) return
  for (let i = 0; i < sides; i += 2) {
    const p = (k: number): [number, number, number] => {
      const a = (k / sides) * Math.PI * 2 + phase
      return [cx + Math.sin(a) * r1, y1, cz + Math.cos(a) * r1]
    }
    out.quad([p(i), p(i + 1), p(i + 2), [cx, y1, cz]], [0, 1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag)
  }
}

const PARIS_GREEN: Rgb = [0.16, 0.27, 0.21]

/**
 * A Métro entrance in Hector Guimard's cast iron: a low green balustrade round three sides of the stair
 * opening, and at its open end two tall stems curling in to hold orange lamps and the yellow METROPOLITAIN
 * board between them. The most recognisable piece of street furniture in Paris. Local +z runs along the
 * pavement; the stairs go down towards −z.
 */
export function guimardEntrance(out: MeshBuilder): void {
  const iron: Rgb = [0.24, 0.38, 0.32]                                           // verdigris cast iron
  const stone: Rgb = [0.84, 0.76, 0.64]
  const W = 0.95, L = 2.05
  box(out, 0, 0.17, 0, 0.75, 0.01, L, [0.05, 0.05, 0.06], FIXED)               // the dark stairwell
  // the stone parapet round three sides, the iron standing on it
  for (const s of [-1, 1]) box(out, s * W, 0.38, -0.02, 0.11, 0.23, L + 0.06, stone, FIXED)
  box(out, 0, 0.38, -L - 0.02, W + 0.11, 0.23, 0.11, stone, FIXED)
  const top = 0.61
  // one railing panel from a to b (along a side): flared posts, an arched top rail, the shield and its two buds
  const panel = (ax: number, az: number, bx: number, bz: number, post: boolean): void => {
    const P = (t: number, y: number): [number, number, number] => [ax + (bx - ax) * t, y, az + (bz - az) * t]
    if (post) prism(out, ax, az, top, top + 0.95, 0.075, 6, iron, FIXED, 0.035)
    strut(out, P(0, top + 0.12), P(1, top + 0.12), 0.03, 0.03, iron)            // the bottom rail
    strut(out, P(0, top + 0.6), P(1, top + 0.6), 0.025, 0.025, iron)            // the rail under the arch
    const n = 6
    for (let i = 0; i < n; i++) {                                               // the arch, springing from the posts
      const t0 = i / n, t1 = (i + 1) / n
      const y0 = top + 0.68 + 0.2 * Math.sin(t0 * Math.PI), y1 = top + 0.68 + 0.2 * Math.sin(t1 * Math.PI)
      strut(out, P(t0, y0), P(t1, y1), 0.035, 0.035, iron)
    }
    for (let i = 0; i < 10; i++) {                                              // the oval shield
      const a0 = (i / 10) * Math.PI * 2, a1 = ((i + 1) / 10) * Math.PI * 2
      strut(out, P(0.5 + Math.cos(a0) * 0.2, top + 0.36 + Math.sin(a0) * 0.13), P(0.5 + Math.cos(a1) * 0.2, top + 0.36 + Math.sin(a1) * 0.13), 0.025, 0.025, iron)
    }
    for (const t of [0.2, 0.8]) {                                               // the two buds, and their stalks curling up
      const [x, y, z] = P(t, top + 0.42)
      prism(out, x, z, y - 0.08, y + 0.07, 0.05, 6, iron, FIXED, 0.02)
      strut(out, P(t, top + 0.12), P(t + (t < 0.5 ? 0.06 : -0.06), top + 0.36), 0.02, 0.02, iron)
    }
  }
  const seg = 4
  for (const s of [-1, 1]) for (let i = 0; i < seg; i++) {
    const z0 = -L + (i / seg) * 2 * L, z1 = -L + ((i + 1) / seg) * 2 * L
    panel(s * W, z0, s * W, z1, true)
  }
  panel(-W, -L, 0, -L, false)
  panel(0, -L, W, -L, true)
  // the two stems at the open end: a stone footing, the stalk rising, curving in over the sign and hooking to hold the lamp
  const path: [number, number][] = [[W, 0.62], [W, 1.3], [W - 0.02, 2.0], [W - 0.06, 2.6], [W - 0.14, 3.1], [W - 0.28, 3.45], [W - 0.45, 3.55], [W - 0.56, 3.45]]
  for (const s of [-1, 1]) {
    prism(out, s * W, L, 0.15, 0.62, 0.24, 8, stone, FIXED, 0.17)
    prism(out, s * W, L, 0.62, 1.05, 0.13, 8, iron, FIXED, 0.06)                // the stalk's flared foot
    for (let i = 0; i + 1 < path.length; i++) {
      const [x0, y0] = path[i], [x1, y1] = path[i + 1]
      const w = 0.075 - i * 0.006
      strut(out, [s * x0, y0, L], [s * x1, y1, L], w, w, iron)
    }
    // the lamp: a red bud hanging from the hook, in its iron cup
    const lx = s * (W - 0.56)
    prism(out, lx, L, 3.12, 3.42, 0.06, 6, iron, FIXED, 0.1)
    prism(out, lx, L, 3.0, 3.3, 0.06, 8, [0.95, 0.12, 0.08], EMIT, 0.1)
  }
  // the crossbar: springing from the stems, rising gently to the middle, the sign's frame hung under it
  const cb = (t: number): [number, number, number] => [(t * 2 - 1) * (W - 0.03), 2.62 + 0.12 * Math.sin(t * Math.PI), L]
  for (let i = 0; i < 8; i++) strut(out, cb(i / 8), cb((i + 1) / 8), 0.06, 0.06, iron)
  // the sign: an amber oval in an iron rim (render/metrosigns.ts letters it)
  const n = 16
  for (let i = 0; i < n; i++) {
    const a0 = (i / n) * Math.PI * 2, a1 = ((i + 1) / n) * Math.PI * 2
    const R = (a: number): [number, number, number] => [Math.cos(a) * 0.74, 2.32 + Math.sin(a) * 0.2, L]
    strut(out, R(a0), R(a1), 0.04, 0.05, iron)
  }
  // the amber oval under the lettering, both faces
  const amber: Rgb = [0.86, 0.79, 0.5]
  for (let i = 0; i < n; i++) {
    const a0 = (i / n) * Math.PI * 2, a1 = ((i + 1) / n) * Math.PI * 2
    for (const f of [-1, 1]) {
      const z = L + f * 0.02
      const c: [number, number, number] = [0, 2.32, z]
      const A: [number, number, number] = [Math.cos(a0) * 0.73, 2.32 + Math.sin(a0) * 0.19, z]
      const B: [number, number, number] = [Math.cos(a1) * 0.73, 2.32 + Math.sin(a1) * 0.19, z]
      out.quad(f > 0 ? [c, A, B, c] : [c, B, A, c], [0, 0, f], [[0, 0], [1, 0], [1, 1], [0, 1]], amber, FIXED)
    }
  }
}

/** A Paris entrance that is not one of Guimard's: the stone parapet and a plain green railing; the totem stands beside it. */
export function parisEntrance(out: MeshBuilder): void {
  const iron: Rgb = [0.2, 0.3, 0.26]
  const stone: Rgb = [0.8, 0.74, 0.64]
  box(out, 0, 0.17, 0, 0.75, 0.01, 2.0, [0.05, 0.05, 0.06], FIXED)
  for (const s of [-1, 1]) {
    box(out, s * 0.92, 0.38, 0, 0.1, 0.23, 2.05, stone, FIXED)
    box(out, s * 0.92, 1.5, 0, 0.03, 0.02, 2.05, iron, FIXED)
    for (let z = -1.95; z <= 2.0; z += 0.15) box(out, s * 0.92, 1.05, z, 0.012, 0.45, 0.012, iron, FIXED)
  }
  box(out, 0, 0.38, -2.05, 1.02, 0.23, 0.1, stone, FIXED)
  box(out, 0, 1.5, -2.05, 0.92, 0.02, 0.03, iron, FIXED)
  for (let x = -0.85; x <= 0.86; x += 0.15) box(out, x, 1.05, -2.05, 0.012, 0.45, 0.012, iron, FIXED)
}

/** A New York subway entrance: railings round the stair and a pair of green globe lamps at the top. */
export function nycSubwayEntrance(out: MeshBuilder): void {
  const iron: Rgb = [0.12, 0.2, 0.15]
  box(out, 0, 0.17, 0, 0.75, 0.01, 1.9, [0.05, 0.05, 0.06], FIXED)
  for (const s of [-1, 1]) {
    box(out, s * 0.8, 0.95, 0, 0.03, 0.03, 1.95, iron, FIXED)
    box(out, s * 0.8, 0.55, 0, 0.02, 0.4, 1.95, iron, FIXED)
    box(out, s * 0.8, 1.2, 1.95, 0.05, 1.05, 0.05, iron, FIXED)
    prism(out, s * 0.8, 1.95, 2.25, 2.55, 0.16, 8, [0.3, 0.85, 0.4], EMIT, 0.16)    // the green globe
  }
  box(out, 0, 0.55, -1.95, 0.8, 0.4, 0.02, iron, FIXED)
}

/** A CTA entrance: railings and a sign post carrying the blue-and-white station board. */
export function ctaEntrance(out: MeshBuilder): void {
  const steel: Rgb = [0.22, 0.24, 0.26]
  box(out, 0, 0.17, 0, 0.75, 0.01, 1.9, [0.05, 0.05, 0.06], FIXED)
  for (const s of [-1, 1]) box(out, s * 0.8, 0.55, 0, 0.03, 0.4, 1.95, steel, FIXED)
  box(out, 0, 0.55, -1.95, 0.8, 0.4, 0.02, steel, FIXED)
  box(out, 1.05, 1.5, 1.9, 0.05, 1.35, 0.05, steel, FIXED)
  box(out, 1.05, 2.75, 1.9, 0.04, 0.3, 0.5, [0.1, 0.3, 0.65], FIXED)
  box(out, 1.08, 2.75, 1.9, 0.01, 0.12, 0.4, [0.95, 0.95, 0.95], FIXED)
}

/** Anywhere else: railings and a post with a plain M board. */
export function genericEntrance(out: MeshBuilder): void {
  const steel: Rgb = [0.25, 0.26, 0.28]
  box(out, 0, 0.17, 0, 0.75, 0.01, 1.9, [0.05, 0.05, 0.06], FIXED)
  for (const s of [-1, 1]) box(out, s * 0.8, 0.55, 0, 0.03, 0.4, 1.95, steel, FIXED)
  box(out, 0, 0.55, -1.95, 0.8, 0.4, 0.02, steel, FIXED)
  box(out, 1.05, 1.4, 1.9, 0.05, 1.25, 0.05, steel, FIXED)
  box(out, 1.05, 2.6, 1.9, 0.04, 0.3, 0.3, [0.9, 0.9, 0.9], FIXED)
}


/** Any other drinking tap: a slim post with a little basin. */
export function drinkingTap(out: MeshBuilder): void {
  const metal: Rgb = [0.35, 0.37, 0.4]
  box(out, 0, 0.5, 0, 0.1, 0.5, 0.1, metal, FIXED)
  box(out, 0, 0.95, 0.12, 0.16, 0.04, 0.16, metal, FIXED)
}

/**
 * A Morris column: the green advertising drum of the Paris pavement, plastered with theatre posters under
 * a fluted cap. The poster band is a ring of colours — at street distance that is what a poster is.
 */
export function morrisColumn(out: MeshBuilder): void {
  const g = PARIS_GREEN
  prism(out, 0, 0, 0, 0.3, 0.72, 12, g)
  prism(out, 0, 0, 0.3, 2.7, 0.6, 12, [0.92, 0.9, 0.84])
  // (its posters are the region's poster library, pasted round the drum: render/posters.ts)
  prism(out, 0, 0, 2.7, 2.85, 0.7, 12, g)
  prism(out, 0, 0, 2.85, 3.4, 0.66, 12, g, FIXED, 0.22)
  prism(out, 0, 0, 3.4, 3.7, 0.12, 8, g, FIXED, 0)
}

/**
 * One panel of Paris's low kerb barrier (owner, 2026-10-29: "a lot of inexplicable low black fences, probably to stop people
 * from crossing outside crosswalks"): the black iron frame with its Saint-Andrew's cross, 1.25 m long and 0.9 m high,
 * along +z. In runs from the corners, past the crossing (render/city.ts).
 */
export function parisBarrier(out: MeshBuilder): void {
  const iron: Rgb = [0.08, 0.1, 0.09]
  const L = 0.625, H = 0.9
  for (const z of [-L, L]) box(out, 0, H / 2, z, 0.025, H / 2, 0.025, iron, FIXED)
  box(out, 0, H - 0.02, 0, 0.018, 0.02, L, iron, FIXED)
  box(out, 0, 0.12, 0, 0.018, 0.02, L, iron, FIXED)
  // the cross, both faces
  for (const f of [1, -1] as const) {
    const x = f * 0.012, t = 0.02
    for (const [z0, y0, z1, y1] of [[-L, 0.14, L, H - 0.04], [-L, H - 0.04, L, 0.14]] as const) {
      const dz = z1 - z0, dy = y1 - y0, l = Math.hypot(dz, dy), nz = (-dy / l) * t, ny = (dz / l) * t
      const pts: [number, number, number][] = [[x, y0 - ny, z0 - nz], [x, y1 - ny, z1 - nz], [x, y1 + ny, z1 + nz], [x, y0 + ny, z0 + nz]]
      out.quad(f > 0 ? [pts[3], pts[2], pts[1], pts[0]] : pts, [f, 0, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], iron, FIXED)
    }
  }
}


/**
 * The Métro's totem (owner, 2026-10-29: "the big M in a circle signs seem to signal stairs down to the metro, which are
 * otherwise hard to see"): a dark post with a disc at the top, the yellow ring and the yellow M on both faces, standing by
 * each entrance. About 3.6 m. Local frame: the faces toward ±z.
 */
export function metroTotem(out: MeshBuilder): void {
  const post: Rgb = [0.16, 0.2, 0.22]
  const yellow: Rgb = [0.98, 0.78, 0.14]
  const disc: Rgb = [0.12, 0.2, 0.3]
  box(out, 0, 1.45, 0, 0.05, 1.45, 0.05, post, FIXED)
  const cy = 3.2, R = 0.42
  for (const f of [1, -1] as const) {
    const z = f * 0.045
    // the ring and the dark disc inside it
    for (let i = 0; i < 16; i++) {
      const a0 = (i / 16) * Math.PI * 2, a1 = ((i + 1) / 16) * Math.PI * 2
      const ring = (r: number, a: number): [number, number, number] => [Math.cos(a) * r, cy + Math.sin(a) * r, z]
      const q = (pts: [number, number, number][]) => out.quad(f > 0 ? pts : [pts[3], pts[2], pts[1], pts[0]], [0, 0, f], [[0, 0], [1, 0], [1, 1], [0, 1]], yellow, EMIT)
      q([ring(R * 0.84, a0), ring(R, a0), ring(R, a1), ring(R * 0.84, a1)])
      const d = (pts: [number, number, number][]) => out.quad(f > 0 ? pts : [pts[3], pts[2], pts[1], pts[0]], [0, 0, f], [[0, 0], [1, 0], [1, 1], [0, 1]], disc, FIXED)
      d([[0, cy, z - f * 0.002], ring(R * 0.84, a0).map((v, k) => (k === 2 ? z - f * 0.002 : v)) as [number, number, number], ring(R * 0.84, a1).map((v, k) => (k === 2 ? z - f * 0.002 : v)) as [number, number, number], [0, cy, z - f * 0.002]])
    }
    // the M: two stems and two diagonals meeting low in the middle (read from the front: mirrored on the back)
    const zz = z + f * 0.004, h = 0.26, w = 0.2, t = 0.045
    const stroke = (x0: number, y0: number, x1: number, y1: number): void => {
      const dx = x1 - x0, dy = y1 - y0, L = Math.hypot(dx, dy) || 1, nx = (-dy / L) * t, ny = (dx / L) * t
      const pts: [number, number, number][] = [[x0 - nx, cy + y0 - ny, zz], [x1 - nx, cy + y1 - ny, zz], [x1 + nx, cy + y1 + ny, zz], [x0 + nx, cy + y0 + ny, zz]]
      out.quad(f > 0 ? pts : [pts[3], pts[2], pts[1], pts[0]], [0, 0, f], [[0, 0], [1, 0], [1, 1], [0, 1]], yellow, EMIT)
    }
    stroke(-w, -h / 2, -w, h / 2); stroke(w, -h / 2, w, h / 2)
    stroke(-w, h / 2, 0, -h / 6); stroke(0, -h / 6, w, h / 2)
  }
}



/**
 * A Paris news kiosque, after Davioud's: hexagonal, dark green, a frieze of posters, a scalloped canopy and a
 * small dome. Its counter faces the pavement (+x) and it stands along the street.
 */
export function parisNewsstand(out: MeshBuilder): void {
  // BUGS.md #12: the Davioud kiosque's gist — a hexagonal green body, magazines pinned round its shutters, a
  // frieze of posters, a scalloped canopy, and a little dome with its lantern and finial
  const g: Rgb = [0.1, 0.25, 0.18]
  const dark: Rgb = [0.05, 0.14, 0.1]
  const R = 1.2
  const face = (k: number): { cx: number; cz: number; nx: number; nz: number; tx: number; tz: number } => {
    const a = ((k + 0.5) / 6) * Math.PI * 2
    const ap = R * Math.cos(Math.PI / 6)
    return { cx: Math.sin(a) * ap, cz: Math.cos(a) * ap, nx: Math.sin(a), nz: Math.cos(a), tx: Math.cos(a), tz: -Math.sin(a) }
  }
  prism(out, 0, 0, 0, 0.18, R + 0.06, 6, dark, FIXED)
  prism(out, 0, 0, 0.18, 2.3, R, 6, g, FIXED)
  const posterColours: Rgb[] = [[0.92, 0.86, 0.72], [0.82, 0.3, 0.24], [0.25, 0.42, 0.66], [0.95, 0.78, 0.3], [0.9, 0.9, 0.88], [0.55, 0.25, 0.45]]
  const flat = (c: { cx: number; cz: number; nx: number; nz: number; tx: number; tz: number }, off: number, dx: number, y: number, hw: number, hh: number, col: Rgb, tag = FIXED): void => {
    const x = c.cx + c.nx * off + c.tx * dx
    const z = c.cz + c.nz * off + c.tz * dx
    out.quad([[x - c.tx * hw, y - hh, z - c.tz * hw], [x + c.tx * hw, y - hh, z + c.tz * hw], [x + c.tx * hw, y + hh, z + c.tz * hw], [x - c.tx * hw, y + hh, z - c.tz * hw]],
      [c.nx, 0, c.nz], [[0, 0], [1, 0], [1, 1], [0, 1]], col, tag)
  }
  for (let k = 0; k < 6; k++) {
    const c = face(k)
    // the frieze: a poster on every face, framed in dark green
    flat(c, 0.015, 0, 2.05, 0.5, 0.2, dark)
    flat(c, 0.02, 0, 2.05, 0.46, 0.17, posterColours[k])
    if (k === 1) {
      // the front (+x): the counter's opening, a shelf, and the day's papers across it
      flat(c, 0.02, 0, 1.3, 0.48, 0.55, [0.08, 0.08, 0.08])
      box(out, c.cx + c.nx * 0.2, 0.8, c.cz + c.nz * 0.2, 0.45, 0.03, 0.2, dark, FIXED)
      for (let i = 0; i < 4; i++) flat(c, 0.03, -0.33 + i * 0.22, 1.05, 0.09, 0.13, posterColours[(i + 2) % 6])
      // the PRESSE board over the opening, cream with its dark lettering (owner, 2026-11-03: "newsstands… more paris-y"),
      // in the frieze's place on this face
      flat(c, 0.03, 0, 2.05, 0.46, 0.17, [0.93, 0.88, 0.72])
      for (let i = 0; i < 6; i++) flat(c, 0.04, -0.3 + i * 0.12, 2.05, 0.035, 0.07, dark)
      // the postcard carousel by the counter: a turning rack, cards in rows round it
      const rx = c.cx + c.nx * 0.55 + c.tx * 0.95, rz = c.cz + c.nz * 0.55 + c.tz * 0.95
      prism(out, rx, rz, 0, 0.05, 0.2, 6, dark)
      prism(out, rx, rz, 0.05, 1.7, 0.02, 6, [0.4, 0.4, 0.4])
      for (let row = 0; row < 4; row++) prism(out, rx, rz, 0.5 + row * 0.3, 0.72 + row * 0.3, 0.16, 6, posterColours[(row + k) % 6], FIXED, 0.16, false)
    } else {
      // the shutters, with magazines pinned in two rows
      for (let r = 0; r < 2; r++) for (let i = 0; i < 3; i++) flat(c, 0.02, -0.3 + i * 0.3, 1.0 + r * 0.42, 0.12, 0.16, posterColours[(k + r * 2 + i) % 6])
    }
  }
  // the canopy: flaring out over the frieze, with a scalloped edge hanging from it
  prism(out, 0, 0, 2.3, 2.42, R + 0.05, 6, dark, FIXED, R + 0.42)
  for (let k = 0; k < 12; k++) {
    const a = (k / 12) * Math.PI * 2 + Math.PI / 12
    const x = Math.sin(a) * (R + 0.36)
    const z = Math.cos(a) * (R + 0.36)
    const tx = Math.cos(a) * 0.17
    const tz = -Math.sin(a) * 0.17
    out.quad([[x - tx, 2.3, z - tz], [x + tx, 2.3, z + tz], [x, 2.14, z], [x, 2.14, z]], [Math.sin(a), 0, Math.cos(a)], [[0, 0], [1, 0], [1, 1], [0, 1]], g, FIXED)
  }
  // the dome: two stages curving in, the lantern, the finial
  prism(out, 0, 0, 2.42, 2.7, R + 0.42, 6, g, FIXED, R * 0.72)
  prism(out, 0, 0, 2.7, 2.95, R * 0.72, 6, g, FIXED, R * 0.36)
  prism(out, 0, 0, 2.95, 3.25, 0.22, 6, dark, FIXED, 0.2)
  prism(out, 0, 0, 3.25, 3.35, 0.3, 6, g, FIXED, 0.08)
  prism(out, 0, 0, 3.35, 3.62, 0.05, 6, [0.72, 0.6, 0.3], FIXED, 0.015)
}

export function parisKiosk(out: MeshBuilder): void {
  const g = PARIS_GREEN
  prism(out, 0, 0, 0, 2.3, 1.2, 8, g)
  for (let i = 0; i < 8; i++) {
    const a = ((i + 0.5) / 8) * Math.PI * 2
    box(out, Math.sin(a) * 1.13, 1.45, Math.cos(a) * 1.13, 0.4, 0.3, 0.01,
      [[0.85, 0.3, 0.25], [0.95, 0.85, 0.4], [0.3, 0.5, 0.75], [0.9, 0.9, 0.88]][i % 4] as Rgb, FIXED)
  }
  prism(out, 0, 0, 2.3, 2.45, 1.4, 8, g)
  prism(out, 0, 0, 2.45, 3.2, 1.35, 8, g, FIXED, 0.2)
  prism(out, 0, 0, 3.2, 3.5, 0.1, 6, g, FIXED, 0)
}

/** A kiosk anywhere else: a small box with a striped canopy. */
export function kiosk(out: MeshBuilder): void {
  box(out, 0, 1.2, 0, 1.2, 1.2, 0.9, [0.55, 0.57, 0.6], FIXED)
  box(out, 0, 2.5, 0.3, 1.35, 0.06, 1.25, [0.75, 0.2, 0.18], FIXED)
}

/*
 * ONE PARKED BICYCLE, shared by every rack, hoop row and dock (owner, 2026-11-27: "distractingly cubical"; there are a
 * ton of them, so it stays cheap). Round tyres (BIKE_TYRE_SEG flat-faced segments, a band and both side rings, with no
 * spokes, so the wheel reads see-through), and a frame of thin open tubes: the diamond, the stays and fork, a saddle on its post,
 * the bars across. About 140 quads, the same as the old boxes. Built along +x (rear hub at x = 0, front at BIKE_BASE),
 * in the plane z = 0, then stamped into `out` at (x0, z), turned `yaw` about y.
 */
export const BIKE_TYRE_SEG = 10
export const BIKE_WHEEL_R = 0.33
export const BIKE_TYRE = 0.03          // radial depth of the tyre ring
export const BIKE_TYRE_W = 0.036       // the tyre's width across
export const BIKE_TUBE = 0.03          // frame tube thickness
export const BIKE_BASE = 1.05          // wheelbase
export const BIKE_BASKET: V3 = [0.12, 0.06, 0.13]   // the front basket's half sizes
export interface BikeLook { colour: Rgb; bars?: number; basket?: Rgb | null; step?: boolean; tyre?: Rgb }
const BIKE_METAL: Rgb = [0.55, 0.55, 0.57]

function bikeAt0(b: MeshBuilder, o: BikeLook): void {
  const tyre = o.tyre ?? [0.08, 0.08, 0.08]
  const c = o.colour, R = BIKE_WHEEL_R, Y = R, hw = BIKE_TYRE_W / 2, T = BIKE_TUBE
  const uv: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
  for (const wx of [0, BIKE_BASE]) {
    const pt = (a: number, r: number, z: number): V3 => [wx + Math.cos(a) * r, Y + Math.sin(a) * r, z]
    for (let k = 0; k < BIKE_TYRE_SEG; k++) {
      const a0 = (k / BIKE_TYRE_SEG) * Math.PI * 2, a1 = ((k + 1) / BIKE_TYRE_SEG) * Math.PI * 2, am = (a0 + a1) / 2
      b.quad([pt(a0, R, -hw), pt(a0, R, hw), pt(a1, R, hw), pt(a1, R, -hw)], [Math.cos(am), Math.sin(am), 0], uv, tyre, FIXED)
      for (const s of [1, -1] as const) {
        const q = [pt(a0, R, s * hw), pt(a0, R - BIKE_TYRE, s * hw), pt(a1, R - BIKE_TYRE, s * hw), pt(a1, R, s * hw)]
        b.quad(s > 0 ? q : [q[3], q[2], q[1], q[0]], [0, 0, s], uv, tyre, FIXED)
      }
    }
    strut(b, [wx, Y, -0.05], [wx, Y, 0.05], 0.025, 0.025, BIKE_METAL, FIXED, false)        // the hub
  }
  const bb: V3 = [0.42, 0.3, 0], seat: V3 = [0.32, 0.8, 0], headT: V3 = [0.9, 0.84, 0], headB: V3 = [0.94, 0.68, 0]
  const tube = (a: V3, e: V3, w = T): void => strut(b, a, e, w, w, c, FIXED, false)
  tube(bb, seat)
  tube(headB, bb, T * 1.2)
  if (o.step) tube([0.92, 0.6, 0], [0.5, 0.36, 0], T * 1.2)                                  // a step-through's low tube
  else tube(seat, headT)
  tube(headT, headB, T * 1.2)
  for (const s of [-1, 1]) {
    tube(bb, [0, Y, s * 0.05], T * 0.7)                                                     // chain stays
    tube([0.33, 0.76, 0], [0, Y, s * 0.05], T * 0.7)                                        // seat stays
    tube(headB, [BIKE_BASE, Y, s * 0.045], T * 0.8)                                         // the fork
  }
  strut(b, seat, [0.3, 0.9, 0], 0.022, 0.022, BIKE_METAL, FIXED, false)                     // the seat post
  strut(b, [0.19, 0.92, 0], [0.42, 0.92, 0], 0.075, 0.04, tyre, FIXED, true)                // the saddle
  const stem: V3 = [0.88, 0.98, 0]
  tube(headT, stem, 0.024)
  const ba = o.bars ?? 0, bx = Math.sin(ba) * 0.25, bz = Math.cos(ba) * 0.25
  strut(b, [stem[0] - bx, stem[1], -bz], [stem[0] + bx, stem[1], bz], 0.024, 0.024, tyre, FIXED, false)   // the bars
  if (o.basket) box(b, 1.1, 0.86, 0, BIKE_BASKET[0], BIKE_BASKET[1], BIKE_BASKET[2], o.basket, FIXED)
}

/** Stamp one parked bike into `out`: rear hub at (x0, 0, z), running along +x turned by `yaw` (−π/2: along +z). */
export function parkedBike(out: MeshBuilder, x0: number, z: number, yaw: number, look: BikeLook): void {
  const b = new MeshBuilder()
  bikeAt0(b, look)
  const cs = Math.cos(yaw), sn = Math.sin(yaw), base = out.positions.length / 3
  for (let i = 0; i < b.positions.length; i += 3) {
    const px = b.positions[i], pz = b.positions[i + 2]
    out.positions.push(x0 + px * cs + pz * sn, b.positions[i + 1], z - px * sn + pz * cs)
    const nx = b.normals[i], nz = b.normals[i + 2]
    out.normals.push(nx * cs + nz * sn, b.normals[i + 1], -nx * sn + nz * cs)
  }
  for (const u of b.uvs) out.uvs.push(u)
  for (const u of b.colors) out.colors.push(u)
  for (const k of b.indices) out.indices.push(base + k)
}

/** An inverted-U hoop of round-ish steel, legs at x = xa and xb, top at y = h, in the plane z (alongZ: legs at z = xa, xb in the plane x = z). */
export function hoop(out: MeshBuilder, xa: number, xb: number, z: number, h: number, colour: Rgb, alongZ = false): void {
  const r = (xb - xa) / 2, cx = (xa + xb) / 2, yk = h - r * 0.8
  const P = (u: number, y: number): V3 => alongZ ? [z, y, u] : [u, y, z]
  const pts: V3[] = [P(xa, 0), P(xa, yk)]
  for (let k = 1; k < 4; k++) { const a = Math.PI - (k / 4) * Math.PI; pts.push(P(cx + Math.cos(a) * r, yk + Math.sin(a) * r * 0.8)) }
  pts.push(P(xb, yk), P(xb, 0))
  for (let i = 0; i + 1 < pts.length; i++) strut(out, pts[i], pts[i + 1], 0.045, 0.045, colour, FIXED, false)
}

/** A bike-share station: a terminal and a row of docks along the kerb, some with a bike in. */
/*
 * The model factories hand back the SAME function for the same arguments, so render/city.ts `placeModel` builds each
 * model once and copies it after (2026-11-06: the bikes were rebuilt for every one placed, ~12 GB of garbage flying a
 * lap of central Paris). A parked row's arrangement is one of BIKE_PARKING_VARIANTS per length.
 */
const BIKE_PARKING_VARIANTS = 8
const docksMemo = new Map<string, (out: MeshBuilder) => void>()
const parkingMemo = new Map<string, (out: MeshBuilder) => void>()

export function bikeDocks(colour: Rgb): (out: MeshBuilder) => void {
  const k = colour.join()
  const had = docksMemo.get(k)
  if (had) return had
  const made = bikeDocksOf(colour)
  docksMemo.set(k, made)
  return made
}

function bikeDocksOf(colour: Rgb): (out: MeshBuilder) => void {
  return (out) => {
    box(out, 0, 0.7, -3.4, 0.16, 0.7, 0.14, colour, FIXED)                       // the terminal
    box(out, 0, 1.15, -3.26, 0.13, 0.18, 0.01, [0.1, 0.12, 0.14], FIXED)
    for (let i = 0; i < 7; i++) {
      const z = -2.6 + i * 0.85
      box(out, 0, 0.38, z, 0.04, 0.38, 0.07, colour, FIXED)
      if (i % 3 !== 1) parkedBike(out, 0.15, z, 0, { colour, step: true, basket: [0.2, 0.21, 0.22], bars: (i % 2 - 0.5) * 0.4 })
    }
  }
}

/**
 * A VÉLIB' station (owner, 2026-10-29: "many streets have massive bike share depots"): a long row of grey docks along the
 * kerb, `n` of them 0.8 m apart along z, two in three with a bike — the green mechanical ones, a third the turquoise
 * electric — each with its wheels, frame and the basket over the front wheel; the grey terminal pillar with its map at
 * the end. The bikes stand out toward +x.
 */
export function velibStation(n: number, seed: number): (out: MeshBuilder) => void {
  return (out) => {
    const grey: Rgb = [0.42, 0.44, 0.45]
    const tyre: Rgb = [0.08, 0.08, 0.08]
    const L = (n - 1) * 0.8
    box(out, 0, 0.95, -L / 2 - 0.9, 0.22, 0.95, 0.16, grey, FIXED)
    box(out, 0.17, 1.2, -L / 2 - 0.9, 0.06, 0.45, 0.13, [0.86, 0.86, 0.82], FIXED)
    let h = seed >>> 0
    const r = (): number => { h = (Math.imul(h ^ (h >>> 15), 0x2c1b3c6d) + 0x9e3779b9) >>> 0; return h / 4294967296 }
    for (let i = 0; i < n; i++) {
      const z = -L / 2 + i * 0.8
      box(out, 0, 0.42, z, 0.06, 0.42, 0.09, grey, FIXED)
      if (r() < 0.33) continue
      const c: Rgb = r() < 0.35 ? [0.32, 0.62, 0.66] : [0.42, 0.68, 0.28]
      parkedBike(out, 0.3, z, 0, { colour: c, step: true, basket: [0.2, 0.21, 0.22], bars: (r() - 0.5) * 0.5, tyre })
    }
  }
}

/**
 * A row of bike PARKING hoops at the kerb (owner, 2026-10-29: "very common bike parking areas that are almost always full"):
 * the inverted-U stands 0.9 m apart along z, nearly every one with a bike or two locked to it in their owners' colours, the
 * shared e-bikes' greens and greys among them. The bikes stand out toward +x.
 */
const skew0 = (u: number): number => (u - 0.5) * 0.5

export function bikeParking(n: number, seed: number): (out: MeshBuilder) => void {
  const v = (seed >>> 0) % BIKE_PARKING_VARIANTS
  const k = `${n},${v}`
  const had = parkingMemo.get(k)
  if (had) return had
  const made = bikeParkingOf(n, v * 0x9e3779b1)
  parkingMemo.set(k, made)
  return made
}

function bikeParkingOf(n: number, seed: number): (out: MeshBuilder) => void {
  return (out) => {
    const steel: Rgb = [0.42, 0.43, 0.44]
    const tyre: Rgb = [0.08, 0.08, 0.08]
    const PAINT: Rgb[] = [[0.1, 0.1, 0.11], [0.12, 0.13, 0.16], [0.55, 0.56, 0.58], [0.72, 0.12, 0.12], [0.16, 0.3, 0.55], [0.48, 0.74, 0.2],
      [0.88, 0.88, 0.86], [0.3, 0.32, 0.3], [0.75, 0.45, 0.2]]
    let h = seed >>> 0
    const r = (): number => { h = (Math.imul(h ^ (h >>> 15), 0x2c1b3c6d) + 0x9e3779b9) >>> 0; return h / 4294967296 }
    const L = (n - 1) * 0.9
    /*
     * MESSY, and mostly full (owner, 2026-11-03: "almost every block has a big, messy bike rack. Usually close to full,
     * although that varies"): each row has its own fill, and every bike stands askew — turned a little, pushed in or out,
     * its bars turned — built at the origin and stamped in, so one in a dozen can lie locked across the row's end too.
     */
    const bike = (z: number, x0: number, c: Rgb, yaw: number): void => {
      const bars = (r() - 0.5) * 0.9
      const basket: Rgb | null = r() < 0.25 ? (r() < 0.5 ? [0.1, 0.1, 0.1] : [0.5, 0.38, 0.22]) : null
      parkedBike(out, x0, z, yaw, { colour: c, bars, basket, step: r() < 0.3, tyre })
    }
    const fill = 0.45 + r() * 0.55
    for (let i = 0; i < n; i++) {
      const z = -L / 2 + i * 0.9
      // the hoop: two legs and the bar across, 0.8 m tall
      hoop(out, 0.15, 0.75, z, 0.82, steel)
      const skew = (): number => (r() - 0.5) * 0.36
      if (r() < fill) bike(z + 0.12 + (r() - 0.5) * 0.08, -0.05 - r() * 0.25, PAINT[Math.floor(r() * PAINT.length)], skew())
      if (r() < fill * 0.8) bike(z - 0.12 + (r() - 0.5) * 0.08, 0.05 - r() * 0.2, PAINT[Math.floor(r() * PAINT.length)], skew())
    }
    // one across the end of the row, locked to the last hoop
    // (turned so it runs on from the row's end, along it, rather than back through the last hoop)
    if (r() < 0.35) bike(L / 2 + 0.35, 0.35, PAINT[Math.floor(r() * PAINT.length)], -Math.PI / 2 + skew0(r()))
  }
}

/**
 * Two-wheelers parked in a row at the kerb (OSM amenity=motorcycle_parking): Paris's scooters and motorbikes, nose to
 * the kerb, a metre apart, the bay rarely empty (owner, 2026-10-29: two-wheelers parked in rows along the kerb). Each
 * along +x, the row along z, like bikeParking.
 */
export function motoParking(n: number, seed: number): (out: MeshBuilder) => void {
  return (out) => {
    const tyre: Rgb = [0.07, 0.07, 0.07]
    const seat: Rgb = [0.1, 0.09, 0.09]
    const chrome: Rgb = [0.55, 0.56, 0.58]
    const PAINT: Rgb[] = [[0.08, 0.08, 0.09], [0.9, 0.9, 0.88], [0.55, 0.56, 0.58], [0.2, 0.21, 0.24], [0.62, 0.1, 0.1],
      [0.14, 0.24, 0.45], [0.7, 0.72, 0.62], [0.1, 0.1, 0.11]]
    let h = seed >>> 0
    const r = (): number => { h = (Math.imul(h ^ (h >>> 15), 0x2c1b3c6d) + 0x9e3779b9) >>> 0; return h / 4294967296 }
    const L = (n - 1) * 1.0
    for (let i = 0; i < n; i++) {
      if (r() < 0.12) continue
      const z = -L / 2 + i * 1.0 + (r() - 0.5) * 0.15
      const c = PAINT[Math.floor(r() * PAINT.length)]
      if (r() < 0.7) {
        // a scooter: small wheels, the floor between them, the leg shield and its column, the seat over the engine
        for (const wx of [0.25, 1.55]) box(out, wx, 0.22, z, 0.22, 0.22, 0.05, tyre, FIXED)
        box(out, 0.9, 0.32, z, 0.4, 0.06, 0.17, c, FIXED)
        box(out, 1.4, 0.65, z, 0.08, 0.33, 0.2, c, FIXED)
        box(out, 0.45, 0.5, z, 0.3, 0.16, 0.18, c, FIXED)
        box(out, 0.5, 0.71, z, 0.32, 0.05, 0.15, seat, FIXED)
        box(out, 1.42, 1.02, z, 0.05, 0.03, 0.33, chrome, FIXED)
        // (one in three carries the top case)
        if (r() < 0.35) box(out, 0.08, 0.9, z, 0.16, 0.14, 0.19, PAINT[0], FIXED)
      } else {
        // a motorbike: bigger wheels, the tank and the seat on the frame, the bars and the fork
        for (const wx of [0.3, 1.75]) box(out, wx, 0.32, z, 0.32, 0.32, 0.06, tyre, FIXED)
        box(out, 1.0, 0.55, z, 0.45, 0.14, 0.13, chrome, FIXED)
        box(out, 1.2, 0.85, z, 0.25, 0.12, 0.16, c, FIXED)
        box(out, 0.65, 0.83, z, 0.3, 0.05, 0.14, seat, FIXED)
        box(out, 1.62, 0.75, z, 0.04, 0.35, 0.05, chrome, FIXED)
        box(out, 1.55, 1.08, z, 0.04, 0.03, 0.36, tyre, FIXED)
      }
    }
  }
}

/** A fire hydrant: a barrel (red unless painted otherwise), a domed cap — its bonnet — two side nozzles and a chain-ring. 0.75 m. */
export function hydrant(out: MeshBuilder, body: Rgb = [0.78, 0.16, 0.12], top: Rgb = body): void {
  prism(out, 0, 0, 0, 0.08, 0.17, 8, body)
  prism(out, 0, 0, 0.08, 0.6, 0.12, 8, body)
  prism(out, 0, 0, 0.6, 0.66, 0.15, 8, top)
  prism(out, 0, 0, 0.66, 0.78, 0.12, 8, top, FIXED, 0.04)
  for (const s of [-1, 1]) box(out, s * 0.16, 0.42, 0, 0.05, 0.05, 0.05, body, FIXED)
  box(out, 0, 0.42, 0.15, 0.06, 0.06, 0.04, [0.85, 0.85, 0.8], FIXED)
}

/** A disc facing +z, for lamp lenses and clock faces. */
export function disc(out: MeshBuilder, cx: number, cy: number, cz: number, r: number, colour: Rgb, tag = FIXED, n = 10): void {
  for (let i = 0; i < n; i += 2) {
    const p = (k: number): [number, number, number] => {
      const a = (k / n) * Math.PI * 2
      return [cx + Math.cos(a) * r, cy + Math.sin(a) * r, cz]
    }
    out.quad([[cx, cy, cz], p(i + 2), p(i + 1), p(i)], [0, 0, 1], [[0, 0], [1, 0], [1, 1], [0, 1]], colour, tag)
  }
}

/**
 * A signal head facing +z: housing, a backplate if asked, three lenses each under a hood. The lenses are
 * EMIT, so they glow after dark; the hoods are what make it read as a traffic light rather than three dots.
 */
function signalHead(out: MeshBuilder, x: number, y: number, z: number, housing: Rgb, backplate: boolean, scale = 1): void {
  const s = scale
  box(out, x, y, z, 0.15 * s, 0.46 * s, 0.12 * s, housing, FIXED)
  if (backplate) box(out, x, y, z - 0.13 * s, 0.26 * s, 0.56 * s, 0.01, [0.06, 0.06, 0.07], FIXED)
  // dark lenses: the lit one is drawn live over it (render/lamps.ts)
  const lamps: [number, Rgb][] = [[0.29, [0.22, 0.05, 0.04]], [0, [0.24, 0.17, 0.04]], [-0.29, [0.04, 0.2, 0.08]]]
  for (const [dy, c] of lamps) {
    disc(out, x, y + dy * s, z + 0.121 * s, 0.1 * s, c, FIXED)
    // the hood over each lens: a little roof and two cheeks
    box(out, x, y + (dy + 0.12) * s, z + 0.19 * s, 0.12 * s, 0.012 * s, 0.07 * s, housing, FIXED)
    for (const sx of [-1, 1]) box(out, x + sx * 0.115 * s, y + (dy + 0.04) * s, z + 0.19 * s, 0.006, 0.08 * s, 0.07 * s, housing, FIXED)
  }
}

/**
 * A Paris signal: a slim dark-green post, a compact black head at 2.6 m facing the traffic, and the small
 * repeater at eye height that Parisian signals carry for the driver at the stop line. Faces +z.
 */
export function trafficLightParis(out: MeshBuilder): void {
  const green: Rgb = [0.13, 0.2, 0.17]
  prism(out, 0, 0, 0, 0.12, 0.13, 8, green)
  prism(out, 0, 0, 0.12, 3.1, 0.055, 8, green, FIXED, 0.05)
  signalHead(out, 0, 2.6, 0.1, [0.08, 0.09, 0.1], false, 0.8)
  signalHead(out, 0.14, 1.55, 0.05, [0.08, 0.09, 0.1], false, 0.35)   // the repeater
  box(out, 0, 3.12, 0, 0.07, 0.02, 0.07, green, FIXED)
}

/**
 * A North American signal: a galvanized pole at the kerb and a mast arm reaching out over the carriageway,
 * the heads hanging from it over the lanes, yellow housings on black backplates; a pedestrian signal box
 * on the pole. `reach` is how far the arm runs out over the road. Faces +z — INTO the junction, at the
 * traffic coming across it, which is the far-side signal an American driver watches — and the arm runs
 * along −x: as city.ts places it (on the kerb, facing the junction) local +x points out towards the kerb,
 * so −x is over the road. Getting this backwards hung every arm over the pavement.
 */
export function trafficLightMast(reach: number): (out: MeshBuilder) => void {
  return (out) => {
    const steel: Rgb = [0.55, 0.57, 0.58]
    prism(out, 0, 0, 0, 0.25, 0.22, 8, steel)
    prism(out, 0, 0, 0.25, 6.2, 0.13, 8, steel, FIXED, 0.1)
    const arm = Math.max(2, reach)
    // the arm, slightly tapering, and its brace
    box(out, -arm / 2, 5.9, 0, arm / 2, 0.07, 0.07, steel, FIXED)
    box(out, -0.7, 5.5, 0, 0.7, 0.03, 0.03, steel, FIXED)
    const yellow: Rgb = [0.9, 0.72, 0.1]
    const heads = arm > 5 ? [arm * 0.55, arm * 0.95] : [arm * 0.9]
    for (const hx of heads) {
      box(out, -hx, 5.72, 0, 0.02, 0.12, 0.02, steel, FIXED)
      signalHead(out, -hx, 5.12, 0.02, yellow, true, 1)
    }
    // the pedestrian signal on the pole, facing across the street
    box(out, 0.22, 2.6, 0, 0.08, 0.2, 0.2, yellow, FIXED)
    box(out, 0.305, 2.6, 0, 0.005, 0.15, 0.15, [0.95, 0.5, 0.2], EMIT)
  }
}
