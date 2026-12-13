/**
 * Shared parts for the Porte d'Orléans blocks (2026-12-12): the curved slab on the avenue (way/68754083), the slab head
 * and podium behind it (way/68754132), the boulevard slab (way/68754143) and the Piscine Brulé (way/779004544).
 * Rings are OSM's (= the bake's) paris-centre city metres, x east and z north, less each builder's ORIGIN. As in
 * stMicroMontrouge.ts the rings map straight through `fit.toLocal` where the loader gives it (registerRing on a cadastre
 * hull can come out turned), registerRing otherwise. Heights from IGN's LiDAR HD MNS (tools/ign-mns.ts, 2026-12-12):
 * the cadastre outlines take in one-storey podiums the slabs stand on, so each builder splits its ring by the lidar.
 */
import type { Fit } from '../../fit.ts'
import type { Rgb } from '../../kit.ts'
import { registerRing, tools, type Frame, type P2, type Tools, type V3 } from '../museums/enframe.ts'

export const rawRing = (origin: P2, xz: number[]): P2[] => {
  const o: P2[] = []
  for (let i = 0; i < xz.length; i += 2) o.push([xz[i] - origin[0], xz[i + 1] - origin[1]])
  return o
}

/** the frame: city metres straight through toLocal, else registerRing on `all` */
export const cityFrame = (fit: Fit, origin: P2, all: P2[]): Frame => {
  const base = registerRing(all, fit)
  const tl = fit.toLocal
  if (!tl) return base
  const o = tl(0, 0), ex = tl(1, 0), nz = tl(0, 1)
  const a = ex.x - o.x, d = ex.z - o.z, b = nz.x - o.x, f = nz.z - o.z
  const c0 = tl(origin[0], origin[1]), y0 = base.y0
  return {
    p: (e, n, h) => [a * e + b * n + c0.x, y0 + h, d * e + f * n + c0.z],
    n: (v) => [a * v[0] + b * v[1], v[2], d * v[0] + f * v[1]],
    xz: (e, n) => ({ x: a * e + b * n + c0.x, z: d * e + f * n + c0.z }),
    y0,
  }
}

export interface Facade {
  body: Rgb; glass: Rgb; frame: Rgb; shop: Rgb; balcony: Rgb; rail: Rgb
  ground: number; floor: number; floors: number; parapet: number
  bay: number; win: number; winH: number; sill: number
  /** balconies on edges whose outward normal dots this E/N direction above `balconyDot` */
  balconyDir?: P2; balconyDot?: number; balconyDepth?: number; railH?: number
  /** edges shorter than this are plain body */
  minEdge?: number
}

/**
 * A slab's walls over an anticlockwise ring: a glazed ground storey, `floors` storeys of punched windows in a pale body
 * (or, on balcony faces, a continuous glass ribbon behind slab-and-rail balconies at every floor), a parapet band.
 * Returns the height of the parapet's top.
 */
export const slabWalls = (T: Tools, r: P2[], K: Facade, base = 0): number => {
  const top = base + K.ground + K.floors * K.floor
  const out = 0.04
  for (let i = 0; i < r.length; i++) {
    const p = r[i], q = r[(i + 1) % r.length], l = Math.hypot(q[0] - p[0], q[1] - p[1])
    if (l < 0.05) continue
    const te = (q[0] - p[0]) / l, tn = (q[1] - p[1]) / l, ne = tn, nn = -te
    T.wall(p, q, base, base + K.ground, K.shop, 2.2, 0.06)
    T.wall(p, q, top, top + K.parapet, K.frame)
    if (l < (K.minEdge ?? 2.5)) { T.wall(p, q, base + K.ground, top, K.body, 3); continue }
    const bal = K.balconyDir && ne * K.balconyDir[0] + nn * K.balconyDir[1] > (K.balconyDot ?? 0.7)
    if (bal) {
      const D = K.balconyDepth ?? 1.3, rh = K.railH ?? 1.0
      const pd: P2 = [p[0] + ne * D, p[1] + nn * D], qd: P2 = [q[0] + ne * D, q[1] + nn * D]
      for (let f = 0; f < K.floors; f++) {
        const y = base + K.ground + f * K.floor
        T.wall(p, q, y, y + K.sill, K.body)
        T.wall(p, q, y + K.sill, y + K.floor, K.glass, 1.8, 0.07)
        if (f === 0) continue
        T.prism([p, q, qd, pd], y - 0.2, y, K.balcony, K.balcony)
        T.wall(pd, qd, y, y + rh, K.rail)
      }
      continue
    }
    T.wall(p, q, base + K.ground, top, K.body, 3.5, 0.03)
    const nb = Math.max(1, Math.round(l / K.bay)), bw = l / nb, w = Math.min(K.win, bw - 0.4)
    for (let f = 0; f < K.floors; f++) {
      const y = base + K.ground + f * K.floor + K.sill
      for (let b = 0; b < nb; b++) {
        const s0 = (b + 0.5) * bw - w / 2, s1 = s0 + w
        const a: V3 = [p[0] + te * s0 + ne * out, p[1] + tn * s0 + nn * out, y]
        const c: V3 = [p[0] + te * s1 + ne * out, p[1] + tn * s1 + nn * out, y]
        T.poly([a, c, [c[0], c[1], y + K.winH], [a[0], a[1], y + K.winH]], K.glass, [ne, nn, 0])
      }
    }
  }
  return top + K.parapet
}

/** a roof box (lift room / plant) of half-sizes he × hn at E/N centre c, turned to bearing `along` (E/N unit vector) */
export const roofBox = (T: Tools, c: P2, along: P2, he: number, hn: number, lo: number, hi: number, side: Rgb, top: Rgb): void => {
  const [ue, un] = along, ve = -un, vn = ue
  const pt = (s: number, t: number): P2 => [c[0] + ue * s + ve * t, c[1] + un * s + vn * t]
  T.prism([pt(-he, -hn), pt(he, -hn), pt(he, hn), pt(-he, hn)], lo, hi, side, top)
}

export { tools }
