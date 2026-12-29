/**
 * Four Paris churches of the coverage audit (docs/landmarks/MODEL-CHURCHES-D.md), each replacing a generic parisCivic:eglise.
 * Plans and heights from the IGN lidar MNS (2 m grid, read in each church's own frame) and Commons photographs
 * (docs/landmarks/refs/churches-d/); window counts and ornament are guessed.
 *  - basiliqueSainteJeanneDArc: the unfinished 1930s basilica, rue Marx-Dormoy; grey ashlar front with a pointed portal and
 *    two canted flank towers, a taller crossing mass behind with an octagonal crown, a flat-roofed concrete nave.
 *  - notreDameDAuteuil: Vaudremer's cream-limestone neo-Romanesque church, a tower over the porch with an ogival scaled spire (~56 m).
 *  - saintOdile: Barge's pink-brick church (1930s), a round-arched front, a crenellated nave with three green domes and a
 *    tapering 72 m round bell tower at the front corner.
 *  - chapelleNotreDameDeCompassion: the small neo-Romanesque votive chapel at Porte Maillot, a Greek cross behind a great archivolt.
 * Frame of each: metres east/north of the OSM way's box centre; u along the nave toward the front (AXIS), v across (left of +u).
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade } from '../../kit.ts'
import { registerRing, tools, type P2, type V3 } from '../museums/enframe.ts'
import type { Rgb } from '../../../models.ts'
import { churchKit } from '../catholic/common.ts'

type Kit = ReturnType<typeof churchKit>
type Tl = ReturnType<typeof tools>

/** a surface of revolution about (uc, vc): profile [radius, height] from bottom to top, n sides, courses alternate in tone */
function lathe(T: Tl, k: Kit, uc: number, vc: number, prof: [number, number][], n: number, col: Rgb, rot = 0, band = 0.05): void {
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
/** a flat disc/polygon cap facing up */
function capUV(T: Tl, k: Kit, uc: number, vc: number, r: number, n: number, h: number, col: Rgb, rot = 0): void {
  const pts: V3[] = Array.from({ length: n }, (_, i) => k.P(uc + r * Math.cos(rot + (i / n) * Math.PI * 2), vc + r * Math.sin(rot + (i / n) * Math.PI * 2), h))
  T.poly(pts, col, [0, 0, 1])
}
/** a hipped/pyramid roof over u0..u1 x v0..v1 */
function pyramid(T: Tl, k: Kit, u0: number, u1: number, v0: number, v1: number, h0: number, h1: number, col: Rgb, over = 0.3): void {
  const uc = (u0 + u1) / 2, vc = (v0 + v1) / 2, a = u0 - over, b = u1 + over, c = v0 - over, d = v1 + over
  const A = k.P(uc, vc, h1)
  const sides: [V3, V3, number, number][] = [
    [k.P(a, c, h0), k.P(b, c, h0), 0, -1], [k.P(b, c, h0), k.P(b, d, h0), 1, 0], [k.P(b, d, h0), k.P(a, d, h0), 0, 1], [k.P(a, d, h0), k.P(a, c, h0), -1, 0]]
  for (const [p, q, nu, nv] of sides) T.poly([p, q, A], col, [...k.en(nu, nv), 0.7] as V3)
}
/** a window on a wall: frame + glass, round or pointed head */
function winK(k: Kit, kind: 'r' | 'p', trim: Rgb, glass: Rgb): (u: number, v: number, nu: number, nv: number, t: number, y0: number, w: number, h: number) => void {
  const f = kind === 'r' ? k.round : k.pointed
  return (u, v, nu, nv, t, y0, w, h) => {
    k.decal(u, v, nu, nv, 0.04, f(t, y0 - 0.15, w + 0.5, h + 0.3), trim)
    k.decal(u, v, nu, nv, 0.09, f(t, y0, w, h), glass)
  }
}
const rectDec = (t0: number, t1: number, y0: number, y1: number): [number, number][] => [[t0, y0], [t1, y0], [t1, y1], [t0, y1]]

// ══════════════════════════════════════════════════ BASILIQUE SAINTE-JEANNE-D'ARC ══════════════════════════════════════════════════
// +u toward the front on rue Marx-Dormoy (west); the nave runs east, flat-roofed; walls are grey ashlar / concrete.
const J_AXIS = 187.8
const J_FRONT_U = 39.5                 // front wall
const J_V0 = -10.2, J_V1 = 12.3        // building width; centre line v = 1.05
const J_NAVE_U0 = -37, J_NAVE_H = 15.8 // nave from the east end to the crossing mass
const J_MASS_U0 = 13.5, J_MASS_U1 = 26.5, J_MASS_H = 21.8   // the tall crossing mass behind the front
const J_CROWN_U = 19.5, J_CROWN_V = 1.5, J_CROWN_R = 7.2, J_CROWN_H = 28.6  // its octagonal crown
const J_FRONT_H = 16.8, J_CENTRE_H = 19.6, J_CENTRE_V0 = -4.2, J_CENTRE_V1 = 6.3   // flank towers / central block of the front
const J_CHAMFER = 4.2
const J_STONE = '#9b978d', J_TRIM = '#b4b0a4', J_CONC = '#8c8b86', J_DARK = '#2a2a2e', J_DOOR = '#4a3b2f'
const J_OSM: P2[] = [[10.3,-11],[-37.5,-17.6],[-37.8,-12.2],[-35.8,-10.4],[-35.5,-10.4],[-35.6,-6],[-35.7,-2.3],[-36.1,-2.3],[-38.2,-0.3],[-38.4,4.8],[-33.6,5.3],[-33.6,5.8],[-33.3,6.2],[-32.6,6.6],[-31.9,6.6],[-31.4,6.1],[-31.2,5.6],[-25.2,6.2],[-25.2,6.6],[-22.1,6.9],[-19.5,6.8],[-19.5,7.2],[-11.3,8.2],[-11.5,9.9],[-9.7,10.2],[-10.4,14.7],[4.5,16.9],[5.6,10.6],[16.1,12.2],[15.9,12.7],[15.8,17.6],[21.1,17.4],[21.6,14.3],[22.5,13.1],[28.6,14],[29.2,9.2],[36.7,10.3],[38.4,-2.1],[34.7,-2.7],[31,-3.3],[31.7,-8.1]]

export function basiliqueSainteJeanneDArc(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(J_OSM, fit), T = tools(out, F)
  const stone = hex(J_STONE), trim = hex(J_TRIM), conc = hex(J_CONC), dark = hex(J_DARK), door = hex(J_DOOR)
  const k = churchKit({ axisDeg: J_AXIS, T, roofC: conc, stone, trim, discN: 8, corniceH: 0.5, corniceOut: 0.25 })
  const { en, solid, decal, pointed, cornice } = k
  const lanc = winK(k, 'p', trim, dark)
  const vc = (J_V0 + J_V1) / 2
  const poly = (pts: P2[], y0: number, y1: number, col: Rgb, top: Rgb | null = col, m = 3): void => T.prism(pts.map(([u, v]) => en(u, v)), y0, y1, col, top, m)
  // nave: a plain flat-roofed concrete box with tall slit windows between shallow piers
  const NV0 = J_V0 + 0.3, NV1 = J_V1 - 0.3
  solid(J_NAVE_U0, J_MASS_U0 + 0.5, NV0, NV1, 0, J_NAVE_H, conc, shade(conc, 0.9), 3)
  cornice(J_NAVE_U0, J_MASS_U0 + 0.5, NV0, NV1, J_NAVE_H, 0.7, 0.3)
  for (let u = J_NAVE_U0 + 4; u < J_MASS_U0 - 2; u += 6) for (const [v, s] of [[NV0, -1], [NV1, 1]] as [number, number][]) {
    solid(u - 0.45, u + 0.45, s > 0 ? v - 0.05 : v - 0.45, s > 0 ? v + 0.45 : v + 0.05, 0, J_NAVE_H, shade(conc, 1.05), trim, 1)   // piers
    lanc(u + 3, v, 0, s, 0, 4.2, 1.5, 8.6)
  }
  solid(J_NAVE_U0 - 0.3, J_NAVE_U0 + 0.1, NV0 + 3, NV1 - 3, 3, 12.5, conc, conc, 2)    // east end: a blank wall with a low projecting bay
  // the crossing mass and its octagonal crown
  solid(J_MASS_U0, J_MASS_U1, J_V0, J_V1, 0, J_MASS_H, stone, trim, 2.4)
  cornice(J_MASS_U0, J_MASS_U1, J_V0, J_V1, J_MASS_H, 0.7, 0.3)
  for (const [u, v, nu, nv, w] of [[J_MASS_U0, vc, -1, 0, 8], [J_MASS_U1, vc, 1, 0, 8]] as [number, number, number, number, number][]) { lanc(u, v, nu, nv, -w, 9, 1.4, 8); lanc(u, v, nu, nv, w, 9, 1.4, 8) }
  for (const [v, s] of [[J_V0, -1], [J_V1, 1]] as [number, number][]) for (let u = J_MASS_U0 + 3; u < J_MASS_U1 - 2; u += 4.2) lanc(u, v, 0, s, 0, 11, 1.3, 7)
  lathe(T, k, J_CROWN_U, J_CROWN_V, [[J_CROWN_R, J_MASS_H - 0.2], [J_CROWN_R, J_CROWN_H - 0.7], [J_CROWN_R + 0.35, J_CROWN_H - 0.7], [J_CROWN_R + 0.35, J_CROWN_H], [J_CROWN_R - 0.5, J_CROWN_H]], 8, stone, 0.3927, 0.03)
  capUV(T, k, J_CROWN_U, J_CROWN_V, J_CROWN_R - 0.5, 8, J_CROWN_H, shade(conc, 0.9), 0.3927)
  for (let i = 0; i < 8; i++) {       // tall slits round the crown
    const a = 0.3927 + ((i + 0.5) / 8) * Math.PI * 2, r = J_CROWN_R * 0.93
    for (const d of [-0.5, 0.5]) decal(J_CROWN_U + r * Math.cos(a), J_CROWN_V + r * Math.sin(a), Math.cos(a), Math.sin(a), 0.1, rectDec(d - 0.2, d + 0.2, J_MASS_H + 1.2, J_CROWN_H - 1.6), dark)
  }
  // the front: canted flank towers, a taller central block, a great pointed portal
  const FU = J_FRONT_U, c = J_CHAMFER
  poly([[J_MASS_U1 - 0.5, J_V0], [FU - c, J_V0], [FU, J_V0 + c], [FU, J_V1 - c], [FU - c, J_V1], [J_MASS_U1 - 0.5, J_V1]], 0, J_FRONT_H, stone, trim, 2.4)
  cornice(J_MASS_U1 - 0.5, FU - c + 0.3, J_V0, J_V1, J_FRONT_H, 0.6, 0.25)
  solid(J_MASS_U1 - 0.5, FU + 0.4, J_CENTRE_V0, J_CENTRE_V1, J_FRONT_H - 1, J_CENTRE_H, stone, trim, 2.4)
  cornice(J_MASS_U1 - 0.5, FU + 0.4, J_CENTRE_V0, J_CENTRE_V1, J_CENTRE_H, 0.7, 0.3)
  const fcv = (J_CENTRE_V0 + J_CENTRE_V1) / 2
  // stepped ribs up the canted corners
  for (const s of [-1, 1]) for (let i = 0; i < 4; i++) {
    const vv = s > 0 ? J_V1 - c * 0.5 : J_V0 + c * 0.5
    solid(FU - c * 0.5 - 0.5, FU - c * 0.5 + 0.5, vv - 0.4 * s - 0.5, vv - 0.4 * s + 0.5, 2 + i * 3.6, 2.3 + i * 3.6, trim, trim, 0)
  }
  // portal: pointed arch (width 6.6, 10.6 high) with a darker reveal and door
  decal(FU + 0.4, fcv, 1, 0, 0.05, pointed(0, 0, 7.6, 11.4), shade(trim, 0.9))
  decal(FU + 0.4, fcv, 1, 0, 0.1, pointed(0, 0, 6.4, 10.4), dark)
  decal(FU + 0.4, fcv, 1, 0, 0.14, pointed(0, 0, 3.8, 6), door)
  // flank windows: tall narrow lancets, two a side; the central block gets a grid of small slit windows
  for (const s of [-1, 1]) {
    const v = s > 0 ? J_V1 - c - 0.8 : J_V0 + c + 0.8
    for (const d of [-2, 2]) lanc(FU - c + 0.1 + 0 * d, s > 0 ? J_V1 - c + 0.1 : J_V0 + c - 0.1, 0, s, d * 0.0 + (d > 0 ? 1.3 : -1.3), 3.6, 1.1, 8.6)
    lanc(FU - 0.05 - 0, v, 1, 0, 0, 3.4, 1.2, 8.4)
  }
  for (let r = 0; r < 3; r++) for (let q = -2; q <= 2; q++) if (!(r === 0 && Math.abs(q) < 2)) decal(FU + 0.42, fcv, 1, 0, 0.1, rectDec(q * 1.5 - 0.3, q * 1.5 + 0.3, 11.2 + r * 2.4, 12.6 + r * 2.4), dark)
}

// ══════════════════════════════════════════════════ NOTRE-DAME-D'AUTEUIL ══════════════════════════════════════════════════
const A_AXIS = -32.6               // +u toward the front (south-east, place d'Auteuil), +v to its left
const A_U0 = -26, A_UF = 28        // nave from the chevet to the front wall
const A_NV0 = -5.6, A_NV1 = 6.9    // nave walls
const A_AV0 = -11.6, A_AV1 = 12.9  // outer aisle walls (the narrow rear aisles stop at -9.1 / 10.1)
const A_EAVE = 19.8, A_RIDGE = 25.2, A_AEAVE = 12.6, A_ACLR = 15.8
const A_TR_U0 = 1.5, A_TR_U1 = 14   // transept
const A_TW_U0 = 19.8, A_TW_V0 = -3.4, A_TW_V1 = 4.8, A_TW_H1 = 27, A_TW_H2 = 34.5, A_SPIRE_TOP = 56.4
const A_PORCH_D = 3.2, A_PORCH_H = 8.4
const A_STONE = '#d3c6a3', A_TRIM = '#e2d8bb', A_ROOF = '#5a5d66', A_GLASS = '#33394a', A_SPIRE = '#b6ae96', A_DARK = '#26272c'
const A_OSM: P2[] = [[17.2,-24.8],[20.6,-19.4],[21.8,-18.1],[23.6,-18.5],[25.2,-18.2],[26.6,-17.2],[27.5,-15.8],[27.7,-14.1],[27.4,-12.5],[26.4,-11.2],[27.1,-9.5],[30.3,-4],[15.6,5.3],[3.4,12.9],[2.1,10.8],[-20,24.8],[-22.1,21.5],[-28.9,12.2],[-30.3,8.5],[-17.4,0.4],[-8.2,-5.5],[-9.6,-7.6],[-5.4,-10.3],[11.7,-21.2]]

export function notreDameDAuteuil(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(A_OSM, fit), T = tools(out, F)
  const stone = hex(A_STONE), trim = hex(A_TRIM), roofC = hex(A_ROOF), glass = hex(A_GLASS), spireC = hex(A_SPIRE), dark = hex(A_DARK)
  const k = churchKit({ axisDeg: A_AXIS, T, roofC, stone, trim, discN: 16, corniceH: 0.55, corniceOut: 0.28 })
  const { P, en, solid, decal, round, disc, cornice, ridge, gable } = k
  const win = winK(k, 'r', trim, glass)
  const nc = (A_NV0 + A_NV1) / 2, nh = (A_NV1 - A_NV0) / 2
  const tvc = (A_TW_V0 + A_TW_V1) / 2, thv = (A_TW_V1 - A_TW_V0) / 2, tuc = (A_TW_U0 + A_UF) / 2, thu = (A_UF - A_TW_U0) / 2
  // aisles: front stretch full width, rear stretch narrower; lean-to slate against the nave wall
  for (const [va, vb, s, vrear] of [[A_AV0, A_NV0, -1, -9.1], [A_NV1, A_AV1, 1, 10.1]] as [number, number, 1 | -1, number][]) {
    solid(A_TR_U0, A_UF, va, vb, 0, A_AEAVE, stone, null, 3)
    const vr = s > 0 ? vrear : vrear
    solid(A_U0 + 4, A_TR_U0 + 0.2, s > 0 ? vb : vr, s > 0 ? vr : vb, 0, A_AEAVE, stone, null, 3)
    const vo = s > 0 ? vb : va, vi = s > 0 ? va : vb
    T.poly([P(A_U0 + 3.7, (s > 0 ? vr : vr) + s * 0.3, A_AEAVE - 0.2), P(A_UF - 0.2, vo + s * 0.35, A_AEAVE - 0.2), P(A_UF - 0.2, vi, A_ACLR), P(A_U0 + 3.7, vi, A_ACLR)], roofC, [...en(0, s), 0.8] as V3)
    cornice(A_TR_U0, A_UF, s > 0 ? vb - 0.1 : va, s > 0 ? vb : va + 0.1, A_AEAVE, 0.5, 0.25)
    for (let u = A_TR_U1 + 3; u < A_UF - 3; u += 4.6) win(u, vo, 0, s, 0, 3.6, 1.7, 5.6)
    for (let u = A_TR_U1 + 5.3; u < A_UF - 2; u += 4.6) solid(u - 0.4, u + 0.4, s > 0 ? vb - 0.1 : va - 0.7, s > 0 ? vb + 0.7 : va + 0.1, 0, A_AEAVE, shade(stone, 0.97), trim, 1)
  }
  // nave: clerestory and one long slate gable
  solid(A_U0, A_UF, A_NV0, A_NV1, A_ACLR - 0.6, A_EAVE, stone, null, 3)
  solid(A_U0 + 4, A_UF, A_NV0, A_NV1, 0, A_ACLR, stone, null, 3)
  cornice(A_U0, A_UF, A_NV0, A_NV1, A_EAVE, 0.55, 0.3)
  ridge('u', A_U0, A_UF - 0.4, nc, nh + 0.3, A_EAVE, A_RIDGE)
  gable('u', A_U0 - 0.1, nc, nh + 0.3, A_EAVE, A_RIDGE, -1)
  for (let u = A_U0 + 3; u < A_UF - 3; u += 4.6) if (u < A_TR_U0 - 1.5 || u > A_TR_U1 + 1.5) for (const [v, s] of [[A_NV0, -1], [A_NV1, 1]] as [number, number][]) win(u, v, 0, s, 0, 14.4, 1.5, 4.2)
  // transept: a gabled arm across, round windows in the ends
  solid(A_TR_U0, A_TR_U1, A_AV0, A_AV1, 0, A_EAVE, stone, null, 3)
  cornice(A_TR_U0, A_TR_U1, A_AV0, A_AV1, A_EAVE, 0.55, 0.3)
  const tc = (A_TR_U0 + A_TR_U1) / 2, th = (A_TR_U1 - A_TR_U0) / 2, cv = (A_AV0 + A_AV1) / 2
  ridge('v', A_AV0, A_AV1, tc, th + 0.3, A_EAVE, A_RIDGE - 0.4)
  gable('v', A_AV0 - 0.3, tc, th + 0.3, A_EAVE, A_RIDGE - 0.4, -1); gable('v', A_AV1 + 0.3, tc, th + 0.3, A_EAVE, A_RIDGE - 0.4, 1)
  for (const [v, s] of [[A_AV0, -1], [A_AV1, 1]] as [number, number][]) { win(tc, v, 0, s, 0, 5.5, 2.2, 7.2); decal(tc, v, 0, s, 0.08, disc(0, 17.2, 1.5), glass); win(tc - 4, v, 0, s, 0, 4, 1.3, 5); win(tc + 4, v, 0, s, 0, 4, 1.3, 5) }
  void cv
  // chevet: a low semicircular apse
  solid(A_U0 - 3, A_U0 + 4.5, A_NV0 + 0.8, A_NV1 - 0.8, 0, 13.4, stone, trim, 3)
  lathe(T, k, A_U0 - 3, nc, [[nh - 0.8, 0], [nh - 0.8, 13.4], [nh + 0.1, 13.4], [nh + 0.1, 14], [0, 19.5]], 10, stone, Math.PI / 2 + 0.1, 0.0)
  // ── front: gable, aisle ends, the tower over a gabled porch ──
  gable('u', A_UF, nc, nh + 0.3, A_EAVE, A_RIDGE, 1)
  solid(A_UF - 0.2, A_UF + 0.35, A_AV0, A_AV1, 0, A_AEAVE + 0.5, shade(stone, 1.02), trim, 2)
  solid(A_UF - 0.2, A_UF + 0.3, A_NV0, A_NV1, A_AEAVE, A_EAVE, stone, trim, 2.4)
  for (const s of [-1, 1]) { const v = s > 0 ? (A_NV1 + A_AV1) / 2 : (A_NV0 + A_AV0) / 2; win(A_UF + 0.35, v, 1, 0, 0, 3.6, 1.8, 5.8); win(A_UF + 0.35, nc + s * 3.8, 1, 0, 0, 12.5, 1.1, 4.4) }
  // porch
  const pc = tvc, pu1 = A_UF + A_PORCH_D
  solid(A_UF, pu1, pc - 2.8, pc + 2.8, 0, A_PORCH_H, shade(stone, 1.03), trim, 1.4)
  ridge('u', A_UF, pu1 + 0.2, pc, 3.1, A_PORCH_H, A_PORCH_H + 2.4, 0.3)
  gable('u', pu1 + 0.25, pc, 3.1, A_PORCH_H, A_PORCH_H + 2.4, 1, trim)
  decal(pu1 + 0.02, pc, 1, 0, 0.05, round(0, 0, 3.4, 5.6), shade(trim, 0.9)); decal(pu1 + 0.02, pc, 1, 0, 0.1, round(0, 0, 2.6, 5), hex('#3a2a20'))
  for (const s of [-1, 1]) { solid(pu1 - 0.1, pu1 + 0.55, pc + s * 2.6 - 0.4, pc + s * 2.6 + 0.4, 0, A_PORCH_H - 0.6, trim, trim, 0.5) }
  for (let i = 0; i < 3; i++) solid(pu1 + 0.1 + i * 0.4, pu1 + 0.5 + i * 0.4, pc - 2.2 - i * 0.2, pc + 2.2 + i * 0.2, 0, 0.5 - i * 0.16, stone, trim, 0)
  // tower: shaft, belfry, cornice, ogival scaled spire with corner pinnacles
  solid(A_TW_U0, A_UF + 0.4, A_TW_V0, A_TW_V1, A_EAVE - 3, A_TW_H1, stone, trim, 2.4)
  cornice(A_TW_U0, A_UF + 0.4, A_TW_V0, A_TW_V1, A_TW_H1, 0.7, 0.28)
  solid(A_TW_U0 + 0.6, A_UF - 0.2, A_TW_V0 + 0.6, A_TW_V1 - 0.6, A_TW_H1, A_TW_H2, shade(stone, 1.02), trim, 2)
  cornice(A_TW_U0 + 0.6, A_UF - 0.2, A_TW_V0 + 0.6, A_TW_V1 - 0.6, A_TW_H2, 0.6, 0.25)
  for (const [u, v, nu, nv, half] of [[A_UF - 0.2, tvc, 1, 0, thv - 0.6], [A_TW_U0 + 0.6, tvc, -1, 0, thv - 0.6], [tuc, A_TW_V0 + 0.6, 0, -1, thu - 0.6], [tuc, A_TW_V1 - 0.6, 0, 1, thu - 0.6]] as [number, number, number, number, number][]) {
    for (const t of [-half * 0.4, half * 0.4]) { decal(u, v, nu, nv, 0.04, round(t, A_TW_H1 + 0.9, half * 0.62, 5.8), trim); decal(u, v, nu, nv, 0.09, round(t, A_TW_H1 + 1.1, half * 0.42, 5.4), dark) }
  }
  const fu = A_UF + 0.4
  decal(fu, tvc, 1, 0, 0.06, disc(0, 21.6, 1.35), trim); decal(fu, tvc, 1, 0, 0.1, disc(0, 21.6, 1.1), hex('#ece6d0'))
  decal(fu, tvc, 1, 0, 0.14, rectDec(-0.06, 0.06, 21.6, 22.5), dark)
  win(fu, tvc, 1, 0, -1.9, 14.6, 1.0, 3.6); win(fu, tvc, 1, 0, 1.9, 14.6, 1.0, 3.6)
  win(fu, tvc, 1, 0, 0, 9.8, 1.5, 3.6)
  // spire: eight-sided ogive, scaled; its drum and lucarnes
  const SU = tuc, SV = tvc
  lathe(T, k, SU, SV, [[4.2, A_TW_H2], [4.5, A_TW_H2 + 1.4], [4.7, A_TW_H2 + 4.5], [4.55, A_TW_H2 + 8], [3.9, A_TW_H2 + 11.5], [2.9, A_TW_H2 + 15], [1.8, A_TW_H2 + 18.2], [0.9, A_TW_H2 + 20.3], [0.25, A_TW_H2 + 21.6], [0, A_SPIRE_TOP]], 8, spireC, 0.3927, 0.045)
  for (const [u, v] of [[A_TW_U0 + 0.5, A_TW_V0 + 0.5], [A_UF - 0.6, A_TW_V0 + 0.5], [A_TW_U0 + 0.5, A_TW_V1 - 0.5], [A_UF - 0.6, A_TW_V1 - 0.5]]) {
    solid(u - 0.4, u + 0.4, v - 0.4, v + 0.4, A_TW_H2, A_TW_H2 + 1.6, stone, trim, 1)
    pyramid(T, k, u - 0.4, u + 0.4, v - 0.4, v + 0.4, A_TW_H2 + 1.6, A_TW_H2 + 3.6, spireC, 0.1)
  }
}

// ══════════════════════════════════════════════════ SAINTE-ODILE ══════════════════════════════════════════════════
const O_AXIS = -30                  // +u toward the front (east-south-east), the 72 m tower beside it at -v
const O_U0 = -34, O_NU0 = -4, O_FU = 43.5
const O_V0 = -4.5, O_V1 = 9.5       // nave walls (centre v 2.5)
const O_WALL_H = 16.4, O_CREST_H = 17.6
const O_DOMES: number[] = [2, 17.5, 33], O_DOME_R = 6.4, O_DRUM_H = 20.6, O_DOME_H = 25.8
const O_TW_U = 43.6, O_TW_V = -6.0, O_TW_R0 = 4.9, O_TW_H = 72.5
const O_BRICK = '#a8705a', O_TRIM = '#c69a7c', O_GREEN = '#6f917f', O_GLASS = '#3a3f4c', O_DARK = '#24201f', O_RELIEF = '#cfae94'
const O_OSM: P2[] = [[-40.5,18.4],[-36.7,18.3],[-18.8,4],[-16.1,2.3],[-7.7,-2.5],[-5.6,-5],[-6,-6.8],[-5.5,-9.3],[-4.2,-11.1],[-2.3,-12.3],[0.5,-12.5],[2.5,-11.7],[4,-10.2],[7.4,-12.2],[7.1,-14.3],[7.3,-16.2],[9,-18.5],[10.9,-19.5],[12.3,-19.8],[14.1,-19.6],[16,-18.6],[17,-17.6],[20.5,-19.4],[20,-21.8],[20.5,-23.7],[21.6,-25.4],[22.7,-26.3],[24.1,-26.9],[25.6,-27.1],[27,-26.9],[28.4,-26.2],[29.6,-25.3],[30.3,-24.3],[31.4,-24.4],[33.4,-24.8],[33.1,-26.8],[34,-28.7],[35.8,-29.8],[38.3,-29.6],[39.3,-28.3],[40.2,-26],[41.1,-20.5],[41.9,-15],[42.2,-13.5],[39.9,-12.5],[38.2,-11.3],[37.6,-11.2],[25.6,-4.4],[23.8,-2.1],[22.8,-2.9],[14.9,1.6],[14.8,2.9],[12.9,4],[11.9,3.3],[-0.7,10.2],[-34.5,29.8],[-42.2,28.3]]

export function saintOdile(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(O_OSM, fit), T = tools(out, F)
  const brick = hex(O_BRICK), trim = hex(O_TRIM), green = hex(O_GREEN), glass = hex(O_GLASS), dark = hex(O_DARK), relief = hex(O_RELIEF)
  const k = churchKit({ axisDeg: O_AXIS, T, roofC: green, stone: brick, trim, discN: 16, corniceH: 0.5, corniceOut: 0.25 })
  const { P, en, solid, decal, round, cornice, ridge, gable } = k
  const win = winK(k, 'r', trim, glass)
  const nc = (O_V0 + O_V1) / 2
  // nave: brick walls, tall arched window groups of vertical blades under each dome, a crenellated crest
  solid(O_NU0, O_FU, O_V0, O_V1, 0, O_WALL_H, brick, shade(brick, 0.9), 3)
  cornice(O_NU0, O_FU, O_V0, O_V1, O_CREST_H - 0.6, 0.6, 0.3)
  for (const [v, s] of [[O_V0, -1], [O_V1, 1]] as [number, number][]) {
    for (let u = O_NU0 + 0.6; u < O_FU - 0.6; u += 1.9) solid(u, u + 1.0, s > 0 ? v - 0.3 : v - 0.1, s > 0 ? v + 0.1 : v + 0.3, O_CREST_H - 0.6, O_CREST_H + 0.5, brick, trim, 0)   // merlons
    for (const du of O_DOMES) {
      decal(du, v, 0, s, 0.04, round(0, 1.2, 8.6, 13.6), shade(trim, 0.95))
      decal(du, v, 0, s, 0.08, round(0, 1.4, 8.0, 13.2), shade(brick, 0.82))
      for (let i = -3; i <= 3; i++) decal(du, v, 0, s, 0.12, round(i * 1.05, 2.2, 0.7, 8.8 - Math.abs(i) * 0.9), glass)
    }
    for (const u of [(O_DOMES[0] + O_DOMES[1]) / 2, (O_DOMES[1] + O_DOMES[2]) / 2, O_NU0 + 0.4]) solid(u - 0.5, u + 0.5, s > 0 ? v - 0.1 : v - 0.9, s > 0 ? v + 0.9 : v + 0.1, 0, O_WALL_H, shade(brick, 1.04), trim, 1)   // piers
  }
  // domes on drums
  for (const du of O_DOMES) {
    lathe(T, k, du, nc, [[O_DOME_R, O_WALL_H - 0.2], [O_DOME_R, O_DRUM_H - 0.4], [O_DOME_R + 0.4, O_DRUM_H - 0.4], [O_DOME_R + 0.4, O_DRUM_H]], 16, brick, 0, 0.03)
    lathe(T, k, du, nc, [[O_DOME_R + 0.2, O_DRUM_H], [O_DOME_R - 0.4, O_DRUM_H + 0.3], [O_DOME_R - 1.4, O_DRUM_H + 1.6], [O_DOME_R - 2.8, O_DRUM_H + 3.2], [O_DOME_R - 4.6, O_DRUM_H + 4.5], [1.0, O_DOME_H], [0, O_DOME_H + 0.4]], 16, green, 0, 0.0)
    for (let i = 0; i < 16; i += 1) { const a = ((i + 0.5) / 16) * Math.PI * 2; decal(du + O_DOME_R * Math.cos(a), nc + O_DOME_R * Math.sin(a), Math.cos(a), Math.sin(a), 0.12, round(0, O_WALL_H + 0.8, 0.8, 2.4), dark) }
  }
  // choir (hipped green roof), a lower apse annex behind it
  const CV0 = nc - 6, CV1 = nc + 6
  solid(-14, O_NU0 + 0.4, CV0, CV1, 0, 15.8, brick, null, 3); cornice(-14, O_NU0 + 0.4, CV0, CV1, 15.8, 0.5, 0.25)
  ridge('u', -14, O_NU0 + 0.4, nc, 6.2, 15.8, 19.4, 0.4)
  gable('u', -14.2, nc, 6.2, 15.8, 19.4, -1)
  lathe(T, k, -14, nc, [[5.9, 0], [5.9, 12.6], [6.3, 12.8], [4.6, 14.6], [0, 16.6]], 12, brick, 0, 0.02)
  solid(O_U0, -14, nc - 5, nc + 5, 0, 8, shade(brick, 0.97), null, 3); cornice(O_U0, -14, nc - 5, nc + 5, 8, 0.45, 0.25)
  ridge('u', O_U0, -14, nc, 5, 8, 10.2, 0.3); gable('u', O_U0 - 0.2, nc, 5, 8, 10.2, -1)
  for (let u = O_U0 + 3; u < -16; u += 4.2) for (const s of [-1, 1]) win(u, nc + s * 5, 0, s, 0, 2.4, 1.2, 3.8)
  // front: crenellated bay, a deep round portal with the relief tympanum
  solid(O_FU - 0.1, O_FU + 0.5, O_V0 + 0.3, O_V1 - 0.3, 0, O_CREST_H, shade(brick, 1.03), trim, 2)
  decal(O_FU + 0.5, nc + 2, 1, 0, 0.05, round(0, 0, 8.4, 12.8), shade(trim, 0.92)); decal(O_FU + 0.5, nc + 2, 1, 0, 0.1, round(0, 0, 7.2, 11.6), relief)
  decal(O_FU + 0.5, nc + 2, 1, 0, 0.14, round(0, 0, 3.8, 5.0), dark); decal(O_FU + 0.5, nc + 2, 1, 0, 0.16, round(0, 0, 3.0, 4.4), hex('#2b2c30'))
  for (const s of [-1, 1]) for (let i = 0; i < 3; i++) decal(O_FU + 0.5, nc + 2, 1, 0, 0.18, rectDec(s * 2.8 - 0.4 + i * 0.0, s * 2.8 + 0.4, 5.6 + i * 1.6, 6.8 + i * 1.6), shade(relief, 0.8))
  for (let i = 0; i < 3; i++) solid(O_FU + 0.5 + i * 0.4, O_FU + 0.9 + i * 0.4, nc + 2 - 2.2 - i * 0.3, nc + 2 + 2.2 + i * 0.3, 0, 0.45 - i * 0.14, trim, trim, 0)
  // the tower: round, tapering, vertical blades of slit lights in the top third, a lantern
  const TU = O_TW_U, TV = O_TW_V, R0 = O_TW_R0
  const tp: [number, number][] = []
  for (let h = 0; h <= 60; h += 4) tp.push([R0 - (R0 - 3.7) * (h / 60), h])
  tp.push([3.55, 68], [3.55, 68.4], [3.95, 68.4], [3.95, 69.2], [3.3, 69.2], [2.2, 70.6], [1.0, 71.8], [0, O_TW_H])
  lathe(T, k, TU, TV, tp, 16, brick, 0.1, 0.045)
  const rAt = (h: number): number => (h <= 60 ? R0 - (R0 - 3.7) * (h / 60) : 3.6) * Math.cos(Math.PI / 16)
  for (let i = 0; i < 16; i++) {
    const a = 0.1 + ((i + 0.5) / 16) * Math.PI * 2, nu = Math.cos(a), nv = Math.sin(a)
    for (const [h0, h1, w] of [[3, 5.5, 0.5], [18, 21, 0.4], [32, 35.5, 0.4], [46, 50, 0.4]] as [number, number, number][]) if (i % 4 === 0) decal(TU + rAt(h0) * nu, TV + rAt(h0) * nv, nu, nv, 0.1, rectDec(-w, w, h0, h1), dark)
    for (const t of [-0.7, 0, 0.7]) decal(TU + rAt(60) * nu, TV + rAt(60) * nv, nu, nv, 0.1, rectDec(t - 0.22, t + 0.22, 55, 67.4), dark)
    decal(TU + rAt(60) * nu, TV + rAt(60) * nv, nu, nv, 0.08, rectDec(-1.1, 1.1, 54.6, 67.8), shade(brick, 0.82))
  }
  for (let h = 12; h < 60; h += 12) lathe(T, k, TU, TV, [[R0 - (R0 - 3.7) * (h / 60) + 0.15, h], [R0 - (R0 - 3.7) * (h / 60) + 0.15, h + 0.35]], 16, trim, 0.1, 0)
  void P; void en; void gable
}

// ══════════════════════════════════════════════════ CHAPELLE NOTRE-DAME-DE-COMPASSION ══════════════════════════════════════════════════
const C_AXIS = -120                 // +u toward the front arm (south-south-west, the portal and steps)
const C_CROSS = 4.6                 // crossing half-width
const C_ARM_L = 9.2, C_ARM_HW = 3.7 // arms reach u = ±C_ARM_L, half-width
const C_EAVE = 6.4, C_RIDGE = 9.6, C_CROSS_H = 10.8
const C_STONE = '#c4b690', C_TRIM = '#d6cba9', C_ROOF = '#6a6d72', C_GLASS = '#2b3140', C_DARK = '#23201f'
const C_OSM: P2[] = [[6,-6.5],[8.6,-5.4],[7.7,-4.6],[9.4,-3.2],[8.5,-2.4],[5.4,-0.3],[5.5,0.4],[6.9,2.1],[8,2.8],[7,3.6],[3.3,6.1],[2.6,7.2],[1.8,6.3],[0.6,4.4],[0,4.3],[-1.3,5.3],[-2.2,6.1],[-3.8,5.5],[-4.5,5.9],[-4.5,7],[-6.2,8.4],[-7.9,8.4],[-9.4,6.6],[-9.3,5],[-7.6,3.4],[-6.4,2.9],[-5.9,1.5],[-5.7,0.2],[-4.2,-0.4],[-5.6,-2.8],[-6.7,-3.5],[-5.7,-4.4],[-2.2,-6.9],[-1.5,-8],[-0.7,-7],[0.5,-5.2],[1.4,-5.1],[4.2,-7.5],[4.9,-8.4],[5.7,-7.5]]

export function chapelleNotreDameDeCompassion(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(C_OSM, fit), T = tools(out, F)
  const stone = hex(C_STONE), trim = hex(C_TRIM), roofC = hex(C_ROOF), glass = hex(C_GLASS), dark = hex(C_DARK)
  const k = churchKit({ axisDeg: C_AXIS, T, roofC, stone, trim, discN: 14, corniceH: 0.4, corniceOut: 0.22 })
  const { solid, decal, round, cornice, ridge, gable } = k
  const win = winK(k, 'r', trim, glass)
  const hw = C_ARM_HW, L = C_ARM_L, X = C_CROSS
  // crossing block with a low octagonal lantern, four gabled arms
  solid(-X, X, -X, X, 0, C_EAVE + 1, stone, null, 2); cornice(-X, X, -X, X, C_EAVE + 1, 0.4, 0.2)
  lathe(T, k, 0, 0, [[X * 0.78, C_EAVE + 0.8], [X * 0.78, C_CROSS_H - 1.2], [X * 0.9, C_CROSS_H - 1.2], [X * 0.55, C_CROSS_H + 0.8], [0, C_CROSS_H + 2.4]], 8, roofC, 0.3927, 0)
  for (let i = 0; i < 8; i++) { const a = 0.3927 + ((i + 0.5) / 8) * Math.PI * 2; decal(X * 0.78 * Math.cos(a), X * 0.78 * Math.sin(a), Math.cos(a), Math.sin(a), 0.1, round(0, C_EAVE + 1.4, 0.9, 2.2), glass) }
  const arm = (a: number, front: boolean): void => {
    // `a`: 0 = +u, 1 = +v, 2 = -u, 3 = -v
    const sg = a < 2 ? 1 : -1, alongU = a % 2 === 0
    const u0 = alongU ? (sg > 0 ? X - 0.3 : -L) : -hw, u1 = alongU ? (sg > 0 ? L : -X + 0.3) : hw
    const v0 = alongU ? -hw : (sg > 0 ? X - 0.3 : -L), v1 = alongU ? hw : (sg > 0 ? L : -X + 0.3)
    solid(u0, u1, v0, v1, 0, C_EAVE, stone, null, 2); cornice(u0, u1, v0, v1, C_EAVE, 0.4, 0.2)
    const [a0, a1] = alongU ? [u0, u1] : [v0, v1]
    ridge(alongU ? 'u' : 'v', a0 - 0.1, a1 + 0.1, 0, hw + 0.2, C_EAVE, C_RIDGE, 0.3)
    const wallA = sg > 0 ? L : -L
    const nu = alongU ? sg : 0, nv = alongU ? 0 : sg
    gable(alongU ? 'u' : 'v', wallA + sg * 0.05, 0, hw + 0.2, C_EAVE, C_RIDGE, sg as 1 | -1)
    const wu = alongU ? wallA : 0, wv = alongU ? 0 : wallA
    if (front) {
      // great archivolt over the portal, flanked by pilasters; round fanlight above
      decal(wu, wv, nu, nv, 0.05, round(0, 0, 2 * hw - 0.4, C_RIDGE - 0.2), shade(trim, 0.88))
      decal(wu, wv, nu, nv, 0.1, round(0, 0.6, 2 * hw - 1.6, C_RIDGE - 1.6), shade(stone, 1.04))
      decal(wu, wv, nu, nv, 0.15, round(0, 0, 2.2, 4.1), dark)
      decal(wu, wv, nu, nv, 0.16, round(0, 0, 1.6, 3.7), glass)
      decal(wu, wv, nu, nv, 0.14, k.disc(0, 6.8, 0.9), glass)
    } else {
      win(wu, wv, nu, nv, 0, 2.2, 1.3, 3.6); decal(wu, wv, nu, nv, 0.09, k.disc(0, 7, 0.7), glass)
    }
  }
  arm(0, true); arm(1, false); arm(2, false); arm(3, false)
  // small half-round bays beside the front arm and the entrance steps
  for (const s of [-1, 1]) lathe(T, k, X + 2.2, s * (hw + 0.2), [[1.8, 0], [1.8, 3.8], [2.1, 4.0], [0, 5.4]], 8, stone, 0, 0.02)
  for (let i = 0; i < 5; i++) solid(L + 0.1 + i * 0.45, L + 0.55 + i * 0.45, -2.1 - i * 0.2, 2.1 + i * 0.2, 0, 0.9 - i * 0.18, stone, trim, 0)
}
