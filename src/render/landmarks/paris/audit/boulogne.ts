/**
 * Three Boulogne-Billancourt buildings of the coverage audit (docs/landmarks/MODEL-BOULOGNE-BB.md). Plans from the OSM
 * ways, heights from the IGN lidar MNS (2 m grids read in each building's own E/N frame), forms from Commons photos
 * (docs/landmarks/refs/boulogne-bb/).
 *  - basiliqueNotreDameDeBoulogne: the Gothic church (NOT an Art Deco dome): cross plan, one steep slate roof over nave and
 *    choir, buttresses, lancets, a slender stone spire over the crossing.
 *  - hotelDeVilleBoulogne: Tony Garnier 1934: two parallel white-clad concrete blocks, rows of tall windows, a taller
 *    NE bar, a half-round canopy over a glazed hall bay.
 *  - immeubleMolitor: Le Corbusier's apartment block: a steel-and-glass curtain front over pilotis, glass-block edges,
 *    a set-back rooftop studio.
 * Frame of each: metres east/north of the lidar centre (the same origin as the ring).
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade } from '../../kit.ts'
import { registerRing, tools, ccwEN, type P2, type V3 } from '../museums/enframe.ts'
import type { Rgb } from '../../../models.ts'
import { churchKit } from '../catholic/common.ts'

type Kit = ReturnType<typeof churchKit>
type Tl = ReturnType<typeof tools>

/** a surface of revolution about (uc, vc): profile [radius, height], n sides */
function lathe(T: Tl, k: Kit, uc: number, vc: number, prof: [number, number][], n: number, col: Rgb, rot = 0, band = 0.04): void {
  for (let s = 0; s + 1 < prof.length; s++) {
    const [r0, h0] = prof[s], [r1, h1] = prof[s + 1]
    const c = band ? shade(col, s % 2 ? 1 + band : 1 - band) : col
    for (let i = 0; i < n; i++) {
      const a0 = rot + (i / n) * Math.PI * 2, a1 = rot + ((i + 1) / n) * Math.PI * 2, am = (a0 + a1) / 2
      const q = (a: number, r: number, h: number): V3 => k.P(uc + r * Math.cos(a), vc + r * Math.sin(a), h)
      const pts: V3[] = r1 < 1e-6 ? [q(a0, r0, h0), q(a1, r0, h0), q(am, 0, h1)] : [q(a0, r0, h0), q(a1, r0, h0), q(a1, r1, h1), q(a0, r1, h1)]
      const dh = h1 - h0, dr = r0 - r1
      T.poly(pts, c, [...k.en(Math.cos(am) * Math.max(dh, 0.02), Math.sin(am) * Math.max(dh, 0.02)), dr] as V3)
    }
  }
}

// ══════════════════════════════════════════════════ BASILIQUE NOTRE-DAME DE BOULOGNE ══════════════════════════════════════════════════
// u = east, v = north (axis 0). The nave runs east-west, the apse at the east; the transept crosses at u ~ 3.
const B_NAVE_U0 = -23, B_NAVE_U1 = 22, B_NAVE_V0 = -6.5, B_NAVE_V1 = 6.5
const B_EAVE = 12.5, B_RIDGE = 20.4, B_APSE_H = 19.0
const B_TR_U0 = -2.5, B_TR_U1 = 8.5, B_TR_V0 = -12.5, B_TR_V1 = 14.8, B_TR_RIDGE = 20.8
const B_CROSS_U = 3, B_CROSS_V = 0
const B_SPIRE_R = 2.7, B_SPIRE_BASE = 20.8, B_DRUM_H = 3, B_SPIRE_TOP = 44
const B_BUTT_PITCH = 5.2
const B_STONE = '#d6c7a0', B_TRIM = '#e4d8b8', B_ROOF = '#5d6068', B_GLASS = '#2e3544', B_SPIRE = '#a9a38f', B_DOOR = '#5a3a2a'
const B_OSM: P2[] = [[-21.2,-7.0],[-21.2,-8.1],[-22.2,-8.3],[-23.1,-7.6],[-23.1,-6.7],[-22.4,-5.7],[-22.7,-2.7],[-23.0,0.4],[-24.0,1.2],[-24.1,2.1],[-23.1,3.1],[-22.3,3.2],[-22.1,2.2],[-21.2,2.3],[-21.2,3.4],[-20.4,4.9],[-18.9,5.0],[-18.2,4.3],[-18.0,3.3],[-17.1,3.3],[-17.1,4.3],[-16.6,4.4],[-16.7,5.3],[-17.2,5.7],[-16.8,6.2],[-16.4,5.9],[-13.3,6.2],[-13.3,6.9],[-12.6,6.9],[-12.5,6.4],[-9.9,6.6],[-9.4,7.2],[-8.9,6.8],[-9.3,6.3],[-9.2,5.3],[-8.7,5.3],[-8.5,4.3],[-3.4,4.7],[-3.4,5.9],[-2.6,6.0],[-3.6,14.6],[-2.7,14.7],[-2.5,14.0],[5.5,14.9],[5.1,18.7],[18.3,20.1],[19.7,9.3],[20.1,9.3],[20.4,7.3],[22.1,6.9],[23.3,8.7],[24.1,8.2],[23.2,6.3],[24.4,5.3],[26.1,5.8],[26.5,4.9],[24.9,4.0],[25.1,2.1],[27.0,1.5],[27.0,0.7],[24.8,0.6],[23.9,-0.8],[25.4,-2.1],[24.9,-2.9],[23.1,-1.4],[21.3,-2.1],[21.5,-4.0],[20.6,-4.0],[20.4,-2.2],[18.6,-2.5],[18.8,-4.3],[17.6,-4.4],[17.4,-2.7],[13.7,-3.1],[13.9,-4.7],[12.7,-4.8],[12.6,-3.2],[9.4,-3.6],[9.4,-4.6],[8.3,-4.7],[9.1,-10.9],[10.1,-10.8],[10.2,-11.7],[9.2,-11.9],[9.2,-12.8],[8.2,-12.8],[8.1,-12.0],[0.6,-12.8],[0.6,-13.7],[-0.3,-13.8],[-0.4,-12.9],[-1.2,-13.1],[-1.4,-12.0],[-0.5,-11.9],[-1.0,-7.8],[-2.5,-7.9],[-3.1,-7.5],[-5.2,-7.7],[-7.6,-7.9],[-7.8,-6.9],[-8.5,-7.0],[-8.8,-5.8],[-15.0,-6.4],[-15.0,-7.6],[-15.9,-7.8],[-16.1,-6.5]]

export function basiliqueNotreDameDeBoulogne(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(B_OSM, fit), T = tools(out, F)
  const stone = hex(B_STONE), trim = hex(B_TRIM), roofC = hex(B_ROOF), glass = hex(B_GLASS), spireC = hex(B_SPIRE), door = hex(B_DOOR)
  const k = churchKit({ axisDeg: 0, T, roofC, stone, trim, discN: 12, corniceH: 0.45, corniceOut: 0.25 })
  const { P, en, solid, decal, pointed, cornice, ridge } = k
  const lanc = (u: number, v: number, nu: number, nv: number, t: number, y0: number, w: number, h: number): void => {
    decal(u, v, nu, nv, 0.04, pointed(t, y0 - 0.15, w + 0.5, h + 0.3), trim)
    decal(u, v, nu, nv, 0.09, pointed(t, y0, w, h), glass)
  }
  const gableU = (uPlane: number, vc: number, half: number, hE: number, hR: number, outward: 1 | -1): void =>
    T.poly([P(uPlane, vc - half, hE), P(uPlane, vc + half, hE), P(uPlane, vc, hR)], stone, [...en(outward, 0), 0] as V3)
  const gableV = (vPlane: number, uc: number, half: number, hE: number, hR: number, outward: 1 | -1): void =>
    T.poly([P(uc - half, vPlane, hE), P(uc + half, vPlane, hE), P(uc, vPlane, hR)], stone, [...en(0, outward), 0] as V3)
  const nc = (B_NAVE_V0 + B_NAVE_V1) / 2, nh = (B_NAVE_V1 - B_NAVE_V0) / 2
  const tc = (B_TR_U0 + B_TR_U1) / 2, th = (B_TR_U1 - B_TR_U0) / 2

  // nave and choir: one long slate gable
  solid(B_NAVE_U0, B_NAVE_U1, B_NAVE_V0, B_NAVE_V1, 0, B_EAVE, stone, null, 3)
  cornice(B_NAVE_U0, B_NAVE_U1, B_NAVE_V0, B_NAVE_V1, B_EAVE, 0.5, 0.3)
  ridge('u', B_NAVE_U0, B_NAVE_U1, nc, nh + 0.3, B_EAVE, B_RIDGE)
  gableU(B_NAVE_U0 - 0.05, nc, nh + 0.3, B_EAVE, B_RIDGE, -1)
  // polygonal apse (a hexagon whose west half is inside the nave)
  lathe(T, k, B_NAVE_U1, nc, [[7.5, 0], [7.5, B_EAVE], [7.9, B_EAVE], [7.9, B_EAVE + 0.4], [0, B_APSE_H]], 6, stone, 0, 0.0)
  // transept: a gabled arm across the nave
  solid(B_TR_U0, B_TR_U1, B_TR_V0, B_TR_V1, 0, B_EAVE, stone, null, 3)
  cornice(B_TR_U0, B_TR_U1, B_TR_V0, B_TR_V1, B_EAVE, 0.5, 0.3)
  ridge('v', B_TR_V0, B_TR_V1, tc, th + 0.3, B_EAVE, B_TR_RIDGE)
  gableV(B_TR_V0 - 0.05, tc, th + 0.3, B_EAVE, B_TR_RIDGE, -1)
  gableV(B_TR_V1 + 0.05, tc, th + 0.3, B_EAVE, B_TR_RIDGE, 1)
  // low sacristy annex on the north-east
  solid(5.5, 19, 9.5, 19.5, 0, 4.6, shade(stone, 0.96), shade(stone, 0.8), 3)

  // buttresses and lancets down both nave flanks
  for (let u = B_NAVE_U0 + 2.6; u < B_NAVE_U1 - 1; u += B_BUTT_PITCH) {
    if (u > B_TR_U0 - 1.2 && u < B_TR_U1 + 1.2) continue
    for (const [v, s] of [[B_NAVE_V0, -1], [B_NAVE_V1, 1]] as [number, number][]) {
      solid(u - 0.45, u + 0.45, s > 0 ? v : v - 1.15, s > 0 ? v + 1.15 : v, 0, 9.2, shade(stone, 0.97), trim, 1)
      solid(u - 0.35, u + 0.35, s > 0 ? v : v - 0.7, s > 0 ? v + 0.7 : v, 9.2, 12.9, shade(stone, 0.97), trim, 1)
      lanc(u + B_BUTT_PITCH / 2, v, 0, s, 0, 3.6, 1.6, 7.4)
    }
  }
  // transept ends: great three-light window over a portal, corner buttresses with pinnacles
  for (const [v, s] of [[B_TR_V0, -1], [B_TR_V1, 1]] as [number, number][]) {
    lanc(tc, v, 0, s, 0, 6.2, 3.4, 11.6)
    lanc(tc, v, 0, s, -3.6, 4.6, 1.2, 6.4); lanc(tc, v, 0, s, 3.6, 4.6, 1.2, 6.4)
    decal(tc, v, 0, s, 0.06, pointed(0, 0, 3.6, 5.2), shade(trim, 0.92))
    decal(tc, v, 0, s, 0.1, pointed(0, 0, 2.8, 4.4), door)
    for (const u of [B_TR_U0 + 0.1, B_TR_U1 - 0.1]) {
      solid(u - 0.7, u + 0.7, s > 0 ? v - 0.1 : v - 1.0, s > 0 ? v + 1.0 : v + 0.1, 0, 13.5, shade(stone, 0.97), trim, 1)
      lathe(T, k, u, s > 0 ? v + 0.45 : v - 0.45, [[0.55, 13.5], [0.55, 14.6], [0, 17.2]], 4, trim, 0.785, 0.0)
    }
  }
  // west front: portal and a big window in the gable
  const wu = B_NAVE_U0 - 0.05
  decal(wu, nc, -1, 0, 0.06, pointed(0, 0, 4.0, 6.2), shade(trim, 0.92))
  decal(wu, nc, -1, 0, 0.1, pointed(0, 0, 3.0, 5.2), door)
  lanc(wu, nc, -1, 0, 0, 7.4, 3.0, 9.4)
  for (const s of [-1, 1]) { solid(wu - 1.1, wu + 0.2, s > 0 ? B_NAVE_V1 - 1.2 : B_NAVE_V0 - 0.1, s > 0 ? B_NAVE_V1 + 0.1 : B_NAVE_V0 + 1.2, 0, 13.6, shade(stone, 0.97), trim, 1) }
  // apse windows: one lancet per face
  for (let i = 0; i < 6; i++) {
    const a = ((i + 0.5) / 6) * Math.PI * 2
    const c = Math.cos(a), s = Math.sin(a)
    if (c < 0.2) continue
    lanc(B_NAVE_U1 + 7.0 * c, nc + 7.0 * s, c, s, 0, 3.6, 1.5, 7.2)
  }
  // the spire: octagonal drum over the crossing, then a tall tapering stone spire with a cross
  lathe(T, k, B_CROSS_U, B_CROSS_V, [[B_SPIRE_R + 0.1, B_SPIRE_BASE - 0.4], [B_SPIRE_R + 0.1, B_SPIRE_BASE + B_DRUM_H], [B_SPIRE_R + 0.45, B_SPIRE_BASE + B_DRUM_H], [B_SPIRE_R - 0.3, B_SPIRE_BASE + B_DRUM_H + 0.35]], 8, stone, 0.3927, 0.03)
  lathe(T, k, B_CROSS_U, B_CROSS_V, [[B_SPIRE_R - 0.3, B_SPIRE_BASE + B_DRUM_H + 0.35], [B_SPIRE_R - 0.6, B_SPIRE_BASE + B_DRUM_H + 6], [0.35, B_SPIRE_TOP - 1.2], [0.0, B_SPIRE_TOP]], 8, spireC, 0.3927, 0.05)
  for (let i = 0; i < 4; i++) {   // lucarnes on the drum
    const a = (i / 4) * Math.PI * 2
    decal(B_CROSS_U + (B_SPIRE_R + 0.1) * Math.cos(a), B_CROSS_V + (B_SPIRE_R + 0.1) * Math.sin(a), Math.cos(a), Math.sin(a), 0.05, pointed(0, B_SPIRE_BASE + 0.6, 1.0, 2.2), glass)
  }
  solid(B_CROSS_U - 0.04, B_CROSS_U + 0.04, B_CROSS_V - 0.3, B_CROSS_V + 0.3, B_SPIRE_TOP - 1.8, B_SPIRE_TOP - 1.4, trim, trim, 0)
  void roofC; void door
}

// ══════════════════════════════════════════════════ HÔTEL DE VILLE ══════════════════════════════════════════════════
const H_AXIS_DEG = -28.7           // the long bars run this many degrees from east
const H_HEIGHT = 21, H_TALL = 25.5, H_FLOOR = 3.5, H_WIN_W = 1.3, H_WIN_H = 2.2, H_PITCH = 3.0, H_SILL = 1.0
const H_TALL_U0 = -29, H_TALL_U1 = 37, H_TALL_V0 = 11.4, H_TALL_V1 = 26.0   // the taller NE bar, in the bars' own frame
const H_CANOPY_R = 5.2, H_CANOPY_Y = 5.0, H_ENTRY_EDGE = 3        // the entrance on ring edge 3 (C-D)
const H_WALL = '#e9e4d6', H_TOP = '#c9c3b4', H_GLASS = '#34404f', H_TRIM = '#efe9db', H_DARK = '#2a2420'
const H_OSM: P2[] = [[-20.6,41.0],[-34.4,15.7],[-25.3,10.6],[-37.6,-11.8],[-16.3,-23.5],[-8.6,-27.7],[-1.4,-31.7],[19.8,-43.3],[32.1,-20.8],[41.4,-25.9],[55.2,-0.5],[20.1,18.7],[17.2,20.3],[12.8,22.7]]

export function hotelDeVilleBoulogne(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(H_OSM, fit), T = tools(out, F)
  const wall = hex(H_WALL), top = hex(H_TOP), glass = hex(H_GLASS), trim = hex(H_TRIM), dark = hex(H_DARK)
  const ring = ccwEN(H_OSM)
  const A = (H_AXIS_DEG * Math.PI) / 180, CA = Math.cos(A), SA = Math.sin(A)
  const en = (u: number, v: number): P2 => [u * CA - v * SA, u * SA + v * CA]
  // the main mass: the OSM outline, and the taller NE bar over its north-east part
  T.prism(ring, 0, H_HEIGHT, wall, top, 4)
  const bar: P2[] = [en(H_TALL_U0, H_TALL_V0), en(H_TALL_U1, H_TALL_V0), en(H_TALL_U1, H_TALL_V1), en(H_TALL_U0, H_TALL_V1)]
  T.prism(bar, H_HEIGHT - 0.5, H_TALL, wall, top, 4)
  // cornice band round the lower roof
  for (let i = 0; i < ring.length; i++) {
    const a = ring[i], b = ring[(i + 1) % ring.length], l = Math.hypot(b[0] - a[0], b[1] - a[1])
    if (l < 0.5) continue
    const dx = (b[0] - a[0]) / l, dy = (b[1] - a[1]) / l, ox = dy, oy = -dx
    T.prism([[a[0], a[1]], [b[0], b[1]], [b[0] + ox * 0.35, b[1] + oy * 0.35], [a[0] + ox * 0.35, a[1] + oy * 0.35]], H_HEIGHT - 0.7, H_HEIGHT, trim, trim, 0)
  }
  // the entrance: the middle of one long outer edge
  const entryIdx = ring.findIndex((p) => Math.hypot(p[0] - H_OSM[H_ENTRY_EDGE][0], p[1] - H_OSM[H_ENTRY_EDGE][1]) < 0.05)
  const ea0 = ring[entryIdx], eb0 = ring[(entryIdx + 1) % ring.length]
  // windows: a grid on every outer edge, except round the entrance bay
  const faceWindows = (a: P2, b: P2, yMin: number, yMax: number, skip: [number, number] | null): void => {
    const l = Math.hypot(b[0] - a[0], b[1] - a[1])
    if (l < 5) return
    const dx = (b[0] - a[0]) / l, dy = (b[1] - a[1]) / l, hint: V3 = [dy, -dx, 0]
    const n = Math.floor((l - 2) / H_PITCH)
    for (let i = 0; i < n; i++) {
      const t = 1 + (l - 2) * ((i + 0.5) / n)
      if (skip && t > skip[0] && t < skip[1]) continue
      for (let y = yMin; y + H_WIN_H < yMax - 0.2; y += H_FLOOR) {
        const p = (tt: number, yy: number): V3 => [a[0] + dx * tt + dy * 0.06, a[1] + dy * tt - dx * 0.06, yy]
        const w = H_WIN_W / 2
        T.poly([p(t - w - 0.1, y - 0.1), p(t + w + 0.1, y - 0.1), p(t + w + 0.1, y + H_WIN_H + 0.1), p(t - w - 0.1, y + H_WIN_H + 0.1)], trim, hint)
        const q = (tt: number, yy: number): V3 => [a[0] + dx * tt + dy * 0.1, a[1] + dy * tt - dx * 0.1, yy]
        T.poly([q(t - w, y), q(t + w, y), q(t + w, y + H_WIN_H), q(t - w, y + H_WIN_H)], glass, hint)
      }
    }
  }
  const ent = { mid: [(ea0[0] + eb0[0]) / 2, (ea0[1] + eb0[1]) / 2] as P2, len: Math.hypot(eb0[0] - ea0[0], eb0[1] - ea0[1]) }
  for (let i = 0; i < ring.length; i++) {
    const a = ring[i], b = ring[(i + 1) % ring.length]
    faceWindows(a, b, H_SILL, H_HEIGHT, i === entryIdx ? [ent.len / 2 - 5, ent.len / 2 + 5] : null)
  }
  // the NE bar's own faces above the lower roof: one storey of windows on its SW and end faces
  const barEdges: [P2, P2][] = [[bar[0], bar[1]], [bar[1], bar[2]], [bar[3], bar[0]]]
  for (const [a, b] of barEdges) faceWindows(a, b, H_HEIGHT + 0.9, H_TALL, null)
  // entrance: half-round canopy on piers, a tall glazed hall bay above it, steps in a fan
  {
    const [a, b] = [ea0, eb0], l = ent.len, dx = (b[0] - a[0]) / l, dy = (b[1] - a[1]) / l, ox = dy, oy = -dx
    const m = ent.mid
    const semi = (r: number, n = 14): P2[] => {
      const pts: P2[] = []
      for (let i = 0; i <= n; i++) { const f = -Math.PI / 2 + (i / n) * Math.PI; pts.push([m[0] + r * (Math.cos(f) * ox + Math.sin(f) * dx), m[1] + r * (Math.cos(f) * oy + Math.sin(f) * dy)]) }
      return pts
    }
    for (let s = 0; s < 3; s++) T.prism(semi(H_CANOPY_R + 3.2 - s * 1.0), 0, 0.4 + s * 0.4, trim, top, 0)
    T.prism(semi(H_CANOPY_R), H_CANOPY_Y, H_CANOPY_Y + 0.7, trim, shade(top, 0.95), 0)
    // glazed hall bay: tall glass wall with stone mullions from the canopy to the roof
    const pt = (t: number, y: number, off: number): V3 => [m[0] + dx * t + ox * off, m[1] + dy * t + oy * off, y]
    const hint: V3 = [ox, oy, 0]
    T.poly([pt(-4.6, H_CANOPY_Y + 0.7, 0.12), pt(4.6, H_CANOPY_Y + 0.7, 0.12), pt(4.6, H_HEIGHT - 0.9, 0.12), pt(-4.6, H_HEIGHT - 0.9, 0.12)], glass, hint)
    for (let t = -4.6; t <= 4.61; t += 1.15) T.poly([pt(t - 0.1, H_CANOPY_Y + 0.7, 0.2), pt(t + 0.1, H_CANOPY_Y + 0.7, 0.2), pt(t + 0.1, H_HEIGHT - 0.9, 0.2), pt(t - 0.1, H_HEIGHT - 0.9, 0.2)], trim, hint)
    for (let y = H_CANOPY_Y + 0.7 + 3.5; y < H_HEIGHT - 1; y += 3.5) T.poly([pt(-4.6, y, 0.2), pt(4.6, y, 0.2), pt(4.6, y + 0.18, 0.2), pt(-4.6, y + 0.18, 0.2)], trim, hint)
    T.poly([pt(-1.9, 0.4, 0.14), pt(1.9, 0.4, 0.14), pt(1.9, H_CANOPY_Y - 0.4, 0.14), pt(-1.9, H_CANOPY_Y - 0.4, 0.14)], dark, hint)
    for (const t of [-3.4, 3.4]) T.prism([pt(t - 0.4, 0, 3.4), pt(t + 0.4, 0, 3.4), pt(t + 0.4, 0, 3.0), pt(t - 0.4, 0, 3.0)].map((p) => [p[0], p[1]] as P2), 0, H_CANOPY_Y, wall, null, 0)
  }
  // flat roof: dark skylights along the lower roof
  const sky = (u0: number, u1: number, v0: number, v1: number, h: number): void => T.prism([en(u0, v0), en(u1, v0), en(u1, v1), en(u0, v1)], h, h + 0.35, shade(glass, 1.2), shade(glass, 1.3), 0)
  sky(-20, 8, -6, 0, H_HEIGHT); sky(-18, 20, -22, -14, H_HEIGHT)
}

// ══════════════════════════════════════════════════ IMMEUBLE MOLITOR ══════════════════════════════════════════════════
// u = out of the street front (WNW), v to its left (south); front plane at u = M_FRONT_U.
const M_AXIS = 166.1
const M_FRONT_U = 12.95, M_BACK_U = -12.8, M_V0 = -5.8, M_V1 = 6.8
const M_GROUND = 4.3, M_FLOOR = 2.95, M_FLOORS = 7, M_TOP = M_GROUND + M_FLOOR * M_FLOORS + 0.5
const M_STUDIO_H = 3.0
const M_WALL = '#e9e3d4', M_ROOF = '#bdb7a8', M_GLASS = '#232c36', M_BLOCK = '#aeb8bb', M_FRAME = '#1c2126', M_STONE = '#a89c88', M_COL = '#f0ece2'
const M_OSM: P2[] = [[-3.1,6.6],[-11.2,8.7],[-12.7,2.6],[-14.2,-3.5],[-5.2,-5.8],[-4.7,-3.7],[3.0,-5.7],[2.5,-7.7],[10.3,-9.7],[12.3,-3.6],[14.2,2.3],[5.5,4.5],[4.4,4.7],[-1.6,6.2]]

export function immeubleMolitor(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(M_OSM, fit), T = tools(out, F)
  const wall = hex(M_WALL), roof = hex(M_ROOF), glass = hex(M_GLASS), block = hex(M_BLOCK), frame = hex(M_FRAME), stoneC = hex(M_STONE), colC = hex(M_COL)
  const k = churchKit({ axisDeg: M_AXIS, T, roofC: roof, stone: wall, trim: wall, discN: 8 })
  const { P, en, solid } = k
  const FU = M_FRONT_U, hint: V3 = [...en(1, 0), 0] as V3
  const fr = (v0: number, v1: number, y0: number, y1: number, off: number, col: Rgb): void => T.poly([P(FU + off, v0, y0), P(FU + off, v1, y0), P(FU + off, v1, y1), P(FU + off, v0, y1)], col, hint)
  // the core: a plain white block; the front is drawn over it
  solid(M_BACK_U, FU - 0.1, M_V0, M_V1, M_GROUND, M_TOP, wall, roof, 3)
  // ground floor: a recessed glazed shop front behind white pilotis
  solid(M_BACK_U, FU - 2.0, M_V0, M_V1, 0, M_GROUND, wall, null, 3)
  fr(M_V0 + 0.2, M_V1 - 0.2, 0.2, M_GROUND - 0.5, -1.95, glass)
  for (let v = M_V0 + 0.7; v < M_V1; v += 2.1) lathe(T, k, FU - 0.5, v, [[0.28, 0], [0.28, M_GROUND]], 8, colC, 0, 0)
  solid(FU - 1.9, FU - 0.1, M_V0, M_V1, M_GROUND - 0.5, M_GROUND, wall, wall, 0)   // slab over the pilotis
  // the curtain wall: glazed bays with white spandrels, glass-block edges, steel mullions
  const G0 = M_V0 + 1.3, G1 = M_V1 - 1.3
  for (let f = 0; f < M_FLOORS; f++) {
    const y0 = M_GROUND + f * M_FLOOR
    fr(G0, G1, y0 + 0.95, y0 + M_FLOOR - 0.05, 0.0, glass)
    fr(M_V0, M_V1, y0, y0 + 0.95, 0.04, wall)
    for (const [a, b] of [[M_V0, G0], [G1, M_V1]] as [number, number][]) {
      fr(a, b, y0 + 0.95, y0 + M_FLOOR - 0.05, 0.05, block)
      for (let y = y0 + 1.4; y < y0 + M_FLOOR - 0.1; y += 0.45) fr(a, b, y, y + 0.05, 0.07, shade(block, 0.75))
    }
    for (let v = G0 + 1.1; v < G1 - 0.2; v += 1.1) fr(v - 0.04, v + 0.04, y0 + 0.95, y0 + M_FLOOR - 0.05, 0.08, frame)
    fr(G0 - 0.05, G0 + 0.05, y0 + 0.95, y0 + M_FLOOR - 0.05, 0.08, frame); fr(G1 - 0.05, G1 + 0.05, y0 + 0.95, y0 + M_FLOOR - 0.05, 0.08, frame)
    fr(G0, G1, y0 + 1.55, y0 + 1.6, 0.09, frame)
  }
  // balconies with black rails on the second and fourth floors
  for (const f of [1, 3]) {
    const y = M_GROUND + f * M_FLOOR
    solid(FU, FU + 1.0, G0 - 0.3, G1 + 0.3, y, y + 0.16, wall, roof, 0)
    solid(FU + 0.92, FU + 0.98, G0 - 0.3, G1 + 0.3, y + 0.16, y + 1.1, frame, frame, 0)
  }
  // party-wall return at the front corners, and the roof edge
  solid(M_BACK_U, FU + 0.05, M_V0 - 0.05, M_V1 + 0.05, M_TOP - 0.25, M_TOP, wall, roof, 0)
  // the rooftop studio: set back, white, with a rubble-stone side wall
  solid(M_BACK_U + 2.2, FU - 8.0, M_V0 + 1.0, M_V1 - 2.0, M_TOP, M_TOP + M_STUDIO_H, wall, roof, 3)
  solid(M_BACK_U + 2.2, FU - 8.0, M_V1 - 2.05, M_V1 - 1.9, M_TOP, M_TOP + M_STUDIO_H, stoneC, stoneC, 3)
  fr(M_V0 + 1.5, M_V1 - 2.5, M_TOP + 0.6, M_TOP + M_STUDIO_H - 0.3, -7.95, glass)
  // vault over the studio
  for (let i = 0; i < 6; i++) {
    const v0 = M_V0 + 1.0 + ((M_V1 - 2.0 - M_V0 - 1.0) * i) / 6, v1 = M_V0 + 1.0 + ((M_V1 - 2.0 - M_V0 - 1.0) * (i + 1)) / 6
    const h = (v: number): number => M_TOP + M_STUDIO_H + 0.5 * Math.sin(((v - (M_V0 + 1.0)) / (M_V1 - 2.0 - M_V0 - 1.0)) * Math.PI)
    T.poly([P(M_BACK_U + 2.2, v0, h(v0)), P(FU - 8.0, v0, h(v0)), P(FU - 8.0, v1, h(v1)), P(M_BACK_U + 2.2, v1, h(v1))], roof, [0, 0, 1])
  }
}
