/**
 * Three Montmartre sites a rider passes (audit 2026-12-07): the CLOS MONTMARTRE vineyard, the MUSÉE DE MONTMARTRE with its
 * Renoir garden, and the BATEAU-LAVOIR with its sloping square. Photos: Commons "Vignoble de Montmartre", "Montmartre vineyard
 * 2012-10-09 n1" (fence on a low rubble wall, vine rows, stone steps, a path through), "Musée de Montmartre, September 2012 01"
 * and "Jardins Renoir 805" (cream house, grey slate hip roof, lawn, pergola arches, rubble garden wall), "Bateau-Lavoir, Paris 21 May 2015"
 * (black timber shopfront, gold lettering, cream wall above).
 * Outlines are OSM's, in the paris-centre world frame (x = (lon-2.332)*73343, z = (lat-48.8605)*111200), carried into each model's
 * own frame by fit.toLocal; the ground comes from fit.groundAt at every point (the hill is steep). Dimensions the OSM doesn't give
 * (heights, vine spacing, hut position) are guesses and are knobs here.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { strut, prism } from '../../../models.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade, type Rgb } from '../../kit.ts'
import { block } from '../batch2/tag.ts'
import { tower } from '../../tower.ts'

type P = [number, number]
const hash = (a: number, b: number): number => { const v = Math.sin(a * 12.9898 + b * 78.233) * 43758.5453; return v - Math.floor(v) }
const groundOf = (fit: Fit) => (x: number, z: number): number => fit.groundAt?.(x, z) ?? fit.grade ?? 0
const toLoc = (fit: Fit, pts: P[]): P[] => pts.map(([x, z]) => { const l = fit.toLocal?.(x, z) ?? { x, z }; return [l.x, l.z] })

function inside(poly: P[], x: number, z: number): boolean {
  let c = false
  for (let i = 0, j = poly.length - 1; i < poly.length; j = i++) {
    const [xi, zi] = poly[i], [xj, zj] = poly[j]
    if ((zi > z) !== (zj > z) && x < ((xj - xi) * (z - zi)) / (zj - zi) + xi) c = !c
  }
  return c
}
function edgeDist(poly: P[], x: number, z: number): number {
  let best = 1e9
  for (let i = 0; i < poly.length; i++) {
    const [ax, az] = poly[i], [bx, bz] = poly[(i + 1) % poly.length]
    const dx = bx - ax, dz = bz - az, t = Math.max(0, Math.min(1, ((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz || 1)))
    best = Math.min(best, Math.hypot(x - ax - dx * t, z - az - dz * t))
  }
  return best
}

/* ------------------------------------------------------------------------------------------------ 1. Clos Montmartre */

/** OSM way 77784652 "Vigne du Clos Montmartre", world frame */
const CLOS: P[] = [[574, 3070], [622, 3062], [623, 3068], [629, 3107], [582, 3109], [578, 3106], [575, 3086], [575, 3080]]
const ROW_GAP = 1.5          // between vine rows
const STEP = 1.7             // one hedge block of leaf along a row
const EDGE_MARGIN = 1.1      // vines keep this far from the fence / walls
const PATH_HALF = 0.8        // the earth path through the rows
const TERRACE_EVERY = 6      // a low rubble terrace wall at every n-th row
const STAKE_EVERY = 3
const VINE_LEAF = hex('#46702a')
const VINE_AUTUMN = hex('#7d5a2a')
const FENCE_GREEN = hex('#2f5a3e')
const RUBBLE = hex('#a89f8c')
const HUT_WALL = hex('#e5dfd0')
const HUT_ROOF = hex('#8b3b2a')
const HUT_AT: P = [604, 3100]  // guessed: against the north fence, by the footpath
/** the footpaths OSM draws across it (way 180016872/3/80), world frame; the vines stop short of them */
const CLOS_PATHS: P[][] = [[[611, 3081], [623, 3079]], [[619, 3093], [611, 3081], [592, 3082]], [[575, 3080], [592, 3082], [593, 3094], [619, 3093]]]

function segDist(a: P, b: P, x: number, z: number): number {
  const dx = b[0] - a[0], dz = b[1] - a[1], t = Math.max(0, Math.min(1, ((x - a[0]) * dx + (z - a[1]) * dz) / (dx * dx + dz * dz || 1)))
  return Math.hypot(x - a[0] - dx * t, z - a[1] - dz * t)
}

/**
 * The CLOS MONTMARTRE, the last vineyard of Paris (rue des Saules / rue Saint-Vincent): vine rows laid along the contours of the slope
 * (taken from the ground itself), a leaf head and a stake to each stock, low rubble terrace walls between them, a green wire-mesh
 * fence on a stone kerb round it, and the vignerons' little white hut with a tiled roof.
 */
export function closMontmartre(out: MeshBuilder, fit: Fit): void {
  const g = groundOf(fit), poly = toLoc(fit, CLOS), foliage = surfaceTag('foliage')
  const paths = CLOS_PATHS.map((l) => toLoc(fit, l))
  let cx = 0, cz = 0
  for (const [x, z] of poly) { cx += x / poly.length; cz += z / poly.length }
  // rows along the contour: perpendicular to the ground's fall line, or the polygon's long way when the ground is flat
  const gx = (g(cx + 6, cz) - g(cx - 6, cz)) / 12, gz = (g(cx, cz + 6) - g(cx, cz - 6)) / 12, gl = Math.hypot(gx, gz)
  let ux = 1, uz = 0
  if (gl > 0.03) { ux = -gz / gl; uz = gx / gl } else { const a = poly[0], b = poly[3]; const l = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1; ux = (b[0] - a[0]) / l; uz = (b[1] - a[1]) / l }
  const vx = -uz, vz = ux
  let smin = 1e9, smax = -1e9, tmin = 1e9, tmax = -1e9
  for (const [x, z] of poly) { const s = (x - cx) * vx + (z - cz) * vz, t = (x - cx) * ux + (z - cz) * uz; smin = Math.min(smin, s); smax = Math.max(smax, s); tmin = Math.min(tmin, t); tmax = Math.max(tmax, t) }
  const ok = (x: number, z: number): boolean => inside(poly, x, z) && edgeDist(poly, x, z) > EDGE_MARGIN && !paths.some((l) => { for (let i = 0; i + 1 < l.length; i++) if (segDist(l[i] as P, l[i + 1] as P, x, z) < PATH_HALF + 0.5) return true; return false })
  let row = 0
  for (let s = smin + 1; s <= smax - 1; s += ROW_GAP, row++) {
    for (let t = tmin; t <= tmax; t += STEP) {
      const x = cx + ux * t + vx * s, z = cz + uz * t + vz * s
      if (!ok(x, z)) continue
      const y = g(x, z), j = hash(row, Math.round(t))
      const leaf = j < 0.05 ? VINE_AUTUMN : VINE_LEAF
      block(out, x - 0.5 * STEP * 0.92, x + 0.5 * STEP * 0.92, z - 0.34, z + 0.34, y + 0.35, y + 0.35 + 0.65 + j * 0.25, shade(leaf, 0.8 + j * 0.4), foliage)
      if (Math.round(t / STEP) % STAKE_EVERY === 0) block(out, x - 0.04, x + 0.04, z - 0.04, z + 0.04, y, y + 1.5, hex('#5b4a38'))
    }
    // a terrace wall every few rows: short rubble lengths following the ground
    if (row % TERRACE_EVERY === 3) {
      for (let t = tmin; t <= tmax; t += 2) {
        const xa = cx + ux * t + vx * (s - 0.75), za = cz + uz * t + vz * (s - 0.75), xb = xa + ux * 2, zb = za + uz * 2
        if (!ok(xa, za) || !ok(xb, zb)) continue
        strut(out, [xa, g(xa, za) - 0.1, za], [xb, g(xb, zb) - 0.1, zb], 0.45, 0.6, shade(RUBBLE, 0.9 + hash(row, t) * 0.2), surfaceTag('rock'))
      }
    }
  }
  // the fence: green mesh on a rubble kerb, posts every 3 m, a top rail; open where the steps come in at the north-east corner
  for (let i = 0; i < poly.length; i++) {
    const [ax, az] = poly[i], [bx, bz] = poly[(i + 1) % poly.length], L = Math.hypot(bx - ax, bz - az), n = Math.max(1, Math.round(L / 3))
    for (let k = 0; k < n; k++) {
      const x0 = ax + ((bx - ax) * k) / n, z0 = az + ((bz - az) * k) / n, x1 = ax + ((bx - ax) * (k + 1)) / n, z1 = az + ((bz - az) * (k + 1)) / n
      const y0 = g(x0, z0), y1 = g(x1, z1)
      strut(out, [x0, y0 - 0.1, z0], [x1, y1 - 0.1, z1], 0.4, 0.75, RUBBLE, surfaceTag('rock'))
      strut(out, [x0, y0 + 0.7, z0], [x1, y1 + 0.7, z1], 0.03, 1.1, FENCE_GREEN)
      block(out, x0 - 0.04, x0 + 0.04, z0 - 0.04, z0 + 0.04, y0 + 0.6, y0 + 1.9, FENCE_GREEN)
    }
  }
  // the hut
  const [hx, hz] = toLoc(fit, [HUT_AT])[0], hy = g(hx, hz)
  block(out, hx - 1.6, hx + 1.6, hz - 1.3, hz + 1.3, hy - 0.2, hy + 2.3, HUT_WALL)
  block(out, hx - 0.35, hx + 0.35, hz - 1.33, hz - 1.3, hy, hy + 1.9, hex('#4a3a2c'))
  block(out, hx - 1.9, hx + 1.9, hz - 0.1, hz + 0.1, hy + 2.3, hy + 3.3, HUT_ROOF)  // a ridge-line stand-in, replaced just below by the slopes
  for (const s of [-1, 1]) out.quad([[hx - 1.9, hy + 2.2, hz + s * 1.6], [hx + 1.9, hy + 2.2, hz + s * 1.6], [hx + 1.9, hy + 3.2, hz], [hx - 1.9, hy + 3.2, hz]], [0, 0.7, s * 0.7], [[0, 0], [1, 0], [1, 1], [0, 1]], HUT_ROOF, 0)
}

/* ------------------------------------------------------------------------------------------------ 2. Musée de Montmartre */

/** the Jardins Renoir (OSM way 1410394316), world frame */
const RENOIR: P[] = [[618, 3041], [626, 3039], [624, 3032], [626, 3029], [630, 3028], [632, 3028], [634, 3037], [634, 3040], [639, 3039], [638, 3032], [643, 3031], [646, 3031], [656, 3029], [657, 3025], [659, 3024], [660, 3031], [663, 3030], [669, 3053], [643, 3059], [632, 3060], [622, 3062], [621, 3056], [620, 3052], [619, 3043]]
const LAWN = hex('#5f8d3c')
const SLATE = hex('#5d6268')
const HOUSE_WALL = hex('#ddd5bf')
const HEDGE = hex('#3d6b30')
const PERGOLA = hex('#2f5a3e')
const GRAVEL = hex('#cfc4a6')
const HOUSE_EAVES = 6.6   // two storeys of a 17th-century house
const HOUSE_ROOF = 3.8
/** pergola arches (guess off the photo: a row of green iron hoops along the garden's west side), world frame */
const ARCH_LINE: [P, P] = [[624, 3046], [624, 3056]]

/**
 * The MUSÉE DE MONTMARTRE, 12 rue Cortot: the old house (Rose de Rosimond's, later Renoir's, Valadon's, Utrillo's) as a cream
 * two-storey house under a slate hip roof with dormers, built on OSM's footprint (way 77725895), and the JARDINS RENOIR below it:
 * lawn, gravel walks, a green iron pergola of arches, clipped hedge borders, a rubble garden wall along the east, a lamp and benches.
 */
export function museeDeMontmartre(out: MeshBuilder, fit: Fit): void {
  tower(out, fit, {
    height: HOUSE_EAVES + HOUSE_ROOF,
    roof: SLATE,
    tiers: [{
      to: 1,
      face: { kind: 'punched', wall: HOUSE_WALL, glass: hex('#38414a'), pitch: 3.0, solid: 0.72, floor: 3.2, depth: 0.1, material: 'stucco' },
      cornice: { depth: 0.2, colour: shade(HOUSE_WALL, 0.92) },
    }],
    crown: { kind: 'hip', height: HOUSE_ROOF, inset: 3.2, colour: SLATE, material: 'tile', dormers: 4 },
  } as never)
  const g = groundOf(fit), poly = toLoc(fit, RENOIR), foliage = surfaceTag('foliage')
  let minx = 1e9, maxx = -1e9, minz = 1e9, maxz = -1e9
  for (const [x, z] of poly) { minx = Math.min(minx, x); maxx = Math.max(maxx, x); minz = Math.min(minz, z); maxz = Math.max(maxz, z) }
  // lawn: ground-following cells just proud of the baked ground
  const C = 2.4
  for (let x = minx; x < maxx; x += C) for (let z = minz; z < maxz; z += C) {
    const mx = x + C / 2, mz = z + C / 2
    if (!inside(poly, mx, mz) || edgeDist(poly, mx, mz) < 0.6) continue
    const y = [g(x, z), g(x + C, z), g(x + C, z + C), g(x, z + C)].map((v) => v + 0.07)
    out.quad([[x, y[0], z], [x, y[3], z + C], [x + C, y[2], z + C], [x + C, y[1], z]], [0, 1, 0], [[0, 0], [0, 1], [1, 1], [1, 0]], shade(LAWN, 0.94 + hash(x, z) * 0.12), 0)
  }
  // the pergola of arches
  const [a, b] = toLoc(fit, ARCH_LINE)
  const L = Math.hypot(b[0] - a[0], b[1] - a[1]), nA = Math.round(L / 2.2), dx = (b[0] - a[0]) / L, dz = (b[1] - a[1]) / L
  for (let i = 0; i <= nA; i++) {
    const x = a[0] + (dx * L * i) / nA, z = a[1] + (dz * L * i) / nA, y = g(x, z), nx = -dz, nz = dx
    for (const s of [-1, 1]) strut(out, [x + nx * s * 1.1, y, z + nz * s * 1.1], [x + nx * s * 1.1, y + 2.3, z + nz * s * 1.1], 0.06, 0.06, PERGOLA)
    strut(out, [x + nx * 1.1, y + 2.3, z + nz * 1.1], [x, y + 2.9, z], 0.05, 0.05, PERGOLA)
    strut(out, [x - nx * 1.1, y + 2.3, z - nz * 1.1], [x, y + 2.9, z], 0.05, 0.05, PERGOLA)
    block(out, x - 0.6, x + 0.6, z - 0.4, z + 0.4, y + 2.4, y + 3.1, shade(HEDGE, 0.9 + hash(i, 3) * 0.3), foliage)
  }
  // a gravel walk along the pergola and a hedge border along the south edge of the lawn
  for (let t = 0; t < L; t += 2) {
    const x = a[0] + dx * t + 1.4, z = a[1] + dz * t, y = g(x, z) + 0.09
    block(out, x - 0.9, x + 0.9, z - 1.0, z + 1.0, y, y + 0.03, GRAVEL)
  }
  for (let i = 0; i < poly.length; i++) {
    const [ax, az] = poly[i], [bx, bz] = poly[(i + 1) % poly.length], len = Math.hypot(bx - ax, bz - az)
    if (len < 3) continue
    const n = Math.round(len / 1.8)
    for (let k = 0; k < n; k++) {
      const x = ax + ((bx - ax) * (k + 0.5)) / n, z = az + ((bz - az) * (k + 0.5)) / n, h = hash(i, k)
      if (h < 0.35) continue
      block(out, x - 0.7, x + 0.7, z - 0.4, z + 0.4, g(x, z), g(x, z) + 0.9 + h * 0.7, shade(HEDGE, 0.85 + h * 0.35), foliage)
    }
  }
  // two small trees on the lawn, a lamp and a green bench (photo)
  const [t1, t2, lamp, bench] = toLoc(fit, [[638, 3050], [650, 3044], [640, 3036], [655, 3040]])
  for (const [x, z] of [t1, t2]) {
    const y = g(x, z), h = 3.4 + hash(x, z) * 1.2
    prism(out, x, z, y, y + h * 0.55, 0.12, 6, hex('#4d3f31'), surfaceTag('planks'), 0.09)
    prism(out, x, z, y + h * 0.4, y + h + 1.4, 1.9, 7, shade(hex('#4b7a2e'), 0.9 + hash(z, x) * 0.2), foliage, 0.5)
  }
  prism(out, lamp[0], lamp[1], g(lamp[0], lamp[1]), g(lamp[0], lamp[1]) + 3.6, 0.05, 6, hex('#1f2a26'))
  prism(out, lamp[0], lamp[1], g(lamp[0], lamp[1]) + 3.6, g(lamp[0], lamp[1]) + 4.0, 0.18, 6, hex('#e8e0c0'), 0, 0.08)
  const by = g(bench[0], bench[1])
  block(out, bench[0] - 0.9, bench[0] + 0.9, bench[1] - 0.25, bench[1] + 0.25, by + 0.42, by + 0.5, PERGOLA)
  block(out, bench[0] - 0.9, bench[0] + 0.9, bench[1] + 0.22, bench[1] + 0.27, by + 0.5, by + 0.95, PERGOLA)
  // the rubble garden wall on the east side (the neighbour's stone wall in the photo), 3.5 m high, along the garden's east edge
  const wall = toLoc(fit, [[663, 3030], [669, 3053]])
  const [w0, w1] = wall, wl = Math.hypot(w1[0] - w0[0], w1[1] - w0[1]), nw = Math.round(wl / 2)
  for (let k = 0; k < nw; k++) {
    const x0 = w0[0] + ((w1[0] - w0[0]) * k) / nw, z0 = w0[1] + ((w1[1] - w0[1]) * k) / nw, x1 = w0[0] + ((w1[0] - w0[0]) * (k + 1)) / nw, z1 = w0[1] + ((w1[1] - w0[1]) * (k + 1)) / nw
    strut(out, [x0, g(x0, z0) - 0.2, z0], [x1, g(x1, z1) - 0.2, z1], 0.5, 3.5, shade(RUBBLE, 0.82 + hash(k, 2) * 0.2), surfaceTag('rock'))
  }
}

/* ------------------------------------------------------------------------------------------------ 3. Bateau-Lavoir */

/** the shopfront edge on the square, OSM's building outline between its corners (414,2834) and (419,2842), world frame */
const SHOP: [P, P] = [[414, 2834], [419, 2842]]
const SHOP_BLACK = hex('#1b2224')
const SHOP_GOLD = hex('#c8a34c')
const SHOP_H = 3.3
const BL_WALL = hex('#e0d6bd')
const BL_HEIGHT = 11
/** the Wallace fountain and its place on the sloping square (OSM's pedestrian polygon spans x 414..447, z 2803..2852) */
const WALLACE_AT: P = [429, 2830]
const WALLACE_GREEN = hex('#2f5a40')

/**
 * The BATEAU-LAVOIR, 13 place Émile-Goudeau (burned 1970, rebuilt 1978): a plain cream rendered block on the OSM outline, and on the
 * square its black timber shopfront, gold lettering board, glazed window and the door numbered 11 bis (photos); on the small sloping
 * cobbled square, the Wallace fountain in green and two cast-iron lamps. The square's trees and benches are OSM's, drawn elsewhere.
 */
export function bateauLavoir(out: MeshBuilder, fit: Fit): void {
  tower(out, fit, {
    height: BL_HEIGHT,
    roof: hex('#7d8588'),
    tiers: [{
      to: 1,
      face: { kind: 'punched', wall: BL_WALL, glass: hex('#2e3b52'), pitch: 3.4, solid: 0.7, floor: 3.2, depth: 0.1, material: 'stucco' },
      cornice: { depth: 0.2, colour: shade(BL_WALL, 0.9) },
    }],
    crown: { kind: 'parapet', height: 0.6, colour: shade(BL_WALL, 0.9) },
  } as never)
  const g = groundOf(fit)
  const [a, b] = toLoc(fit, SHOP), dx = b[0] - a[0], dz = b[1] - a[1], L = Math.hypot(dx, dz), ex = dx / L, ez = dz / L
  // outward normal: toward the square, which is to the right of the edge in OSM's anticlockwise ring order (local frame may be mirrored, so test against the ring)
  let nx = ez, nz = -ex
  const mx = (a[0] + b[0]) / 2, mz = (a[1] + b[1]) / 2
  if (fit.ring && inside(fit.ring.map((p) => [p.x, p.z] as P), mx + nx * 0.6, mz + nz * 0.6)) { nx = -nx; nz = -nz }
  const at = (t: number, off: number): P => [a[0] + ex * L * t + nx * off, a[1] + ez * L * t + nz * off]
  const panel = (t0: number, t1: number, y0: number, y1: number, off: number, c: Rgb): void => {
    const p0 = at(t0, off), p1 = at(t1, off), q0 = g(p0[0], p0[1]), q1 = g(p1[0], p1[1])
    out.quad([[p0[0], q0 + y0, p0[1]], [p1[0], q1 + y0, p1[1]], [p1[0], q1 + y1, p1[1]], [p0[0], q0 + y1, p0[1]]], [nx, 0, nz], [[0, 0], [1, 0], [1, 1], [0, 1]], c, 0)
  }
  const slab = (t0: number, t1: number, y0: number, y1: number, off0: number, off1: number, c: Rgb): void => {
    const p = at(t0, off0), q = at(t1, off1), y = Math.min(g(p[0], p[1]), g(q[0], q[1]))
    strut(out, [p[0], y + (y0 + y1) / 2, p[1]], [q[0], y + (y0 + y1) / 2, q[1]], Math.abs(off1 - off0), y1 - y0, c)
  }
  // black timber frame all along, then the glass, the gold board, the door
  slab(0.02, 0.98, 0, SHOP_H, 0.1, 0.1, SHOP_BLACK)
  panel(0.1, 0.62, 0.9, 2.5, 0.16, hex('#6f8b96'))
  panel(0.08, 0.64, 2.6, 3.1, 0.16, SHOP_BLACK)
  panel(0.12, 0.6, 2.68, 3.02, 0.18, SHOP_GOLD)
  panel(0.7, 0.88, 0.3, 2.7, 0.16, hex('#14191b'))
  panel(0.74, 0.84, 0.6, 2.4, 0.18, hex('#2c3636'))
  panel(0.68, 0.9, 2.75, 3.1, 0.16, SHOP_BLACK)
  // the Wallace fountain
  const [wx, wz] = toLoc(fit, [WALLACE_AT])[0], wy = g(wx, wz)
  prism(out, wx, wz, wy, wy + 0.35, 0.45, 8, WALLACE_GREEN)
  prism(out, wx, wz, wy + 0.35, wy + 0.95, 0.3, 8, WALLACE_GREEN, 0, 0.26)
  for (let i = 0; i < 4; i++) { const t = (i / 4) * Math.PI * 2 + Math.PI / 4; prism(out, wx + Math.sin(t) * 0.2, wz + Math.cos(t) * 0.2, wy + 0.95, wy + 1.95, 0.06, 6, WALLACE_GREEN) }
  prism(out, wx, wz, wy + 1.95, wy + 2.15, 0.36, 8, WALLACE_GREEN)
  prism(out, wx, wz, wy + 2.15, wy + 2.55, 0.34, 8, WALLACE_GREEN, 0, 0.08)
  prism(out, wx, wz, wy + 2.55, wy + 2.72, 0.05, 6, WALLACE_GREEN, 0, 0)
  // two cast-iron lamps on the square
  for (const lp of toLoc(fit, [[426, 2838], [436, 2821]])) {
    const y = g(lp[0], lp[1])
    prism(out, lp[0], lp[1], y, y + 3.4, 0.06, 6, hex('#1f2a26'))
    prism(out, lp[0], lp[1], y + 3.4, y + 3.8, 0.2, 6, hex('#e8e0c0'), 0, 0.08)
  }
}
