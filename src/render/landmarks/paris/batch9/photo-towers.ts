/**
 * Four towers the owner photographed (2026-12-12; photos in that session's scratchpad, not kept), heights from IGN's
 * LiDAR HD surface model (tools/ign-mns.ts) over OSM's outline:
 *   superMontparnasse  Résidence Super-Montparnasse (way/80252199): white, deep balcony slots, a navy panel full
 *                      height on one face, a lower slab wing, an overhanging roof lip. Lidar 88 m top, ~76 m wing.
 *   hautMesnil         Résidence du Haut Mesnil, three slabs (ways 210609572, 70001151, 70001942): cream balcony bands
 *                      every floor, thin mullions, a roof pergola frame, a few orange panels. Lidar ~58 m (first).
 *   tourMirabeau       Tour Mirabeau, Quai André Citroën (way/53447028): the owner's
 *                      photo 3 was labelled Tour Mercure, but Mercure's outline is a plain quadrilateral; Mirabeau's is the
 *                      curved three-armed star of the photo. Lidar 66 m wings, 74 m core.
 *   tourMattei         Tour Mattéi (way/150143696): black glass box, MATTEI in white at the top of the front, a pale
 *                      two-level stone podium. Lidar ~59 m.
 * Directions are WORLD bearings (0 north, 90 east) turned into the model's frame through fit.toLocal.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { capPolygon } from '../../../buildings.ts'
import { box, type Rgb } from '../../../models.ts'
import { boxAlong } from '../../parts.ts'
import { hex } from '../../kit.ts'
import { sign } from '../../signage.ts'
import { faceBand, insetRing, simplifyRing, tower, towerRing, type Face } from '../../tower.ts'

type P2 = { x: number; z: number }

/** a world bearing (degrees) as a unit vector in the model's frame */
function localDir(fit: Fit, bearing: number): P2 {
  const b = (bearing * Math.PI) / 180
  const ex = Math.sin(b), nz = Math.cos(b)
  if (!fit.toLocal) return { x: ex, z: nz }
  const o = fit.toLocal(0, 0), p = fit.toLocal(ex * 100, nz * 100)
  const dx = p.x - o.x, dz = p.z - o.z, L = Math.hypot(dx, dz) || 1
  return { x: dx / L, z: dz / L }
}

/** edges of an anticlockwise ring whose outward normal is within acos(cosMin) of `d` */
function edgesFacing(ring: P2[], d: P2, cosMin: number): number[] {
  const out: number[] = []
  ring.forEach((a, i) => {
    const b = ring[(i + 1) % ring.length]
    const L = Math.hypot(b.x - a.x, b.z - a.z) || 1
    if (((b.z - a.z) * d.x - (b.x - a.x) * d.z) / L >= cosMin) out.push(i)
  })
  return out
}

/** the longest edge facing within acos(cosMin) of d (or the longest edge at all) */
function frontEdge(ring: P2[], d: P2, cosMin = 0.5): number {
  const len = (i: number): number => { const a = ring[i], b = ring[(i + 1) % ring.length]; return Math.hypot(b.x - a.x, b.z - a.z) }
  const c = edgesFacing(ring, d, cosMin)
  const pool = c.length ? c : ring.map((_, i) => i)
  return pool.reduce((m, i) => (len(i) > len(m) ? i : m), pool[0])
}

/** the ring clipped to the half-plane p·d <= cut (Sutherland–Hodgman) */
function clipHalf(ring: P2[], d: P2, cut: number): P2[] {
  const s = (p: P2): number => cut - (p.x * d.x + p.z * d.z)
  const out: P2[] = []
  ring.forEach((a, i) => {
    const b = ring[(i + 1) % ring.length], sa = s(a), sb = s(b)
    if (sa >= 0) out.push(a)
    if (sa >= 0 !== sb >= 0) { const t = sa / (sa - sb); out.push({ x: a.x + (b.x - a.x) * t, z: a.z + (b.z - a.z) * t }) }
  })
  return out
}

const F = (kind: Face['kind'], wall: string, glass: string, pitch: number, solid: number, floor: number, depth: number, material: Face['material']): Face =>
  ({ kind, wall: hex(wall), glass: hex(glass), pitch, solid, floor, depth, material })

// ---------------------------------------------------------------- Super-Montparnasse
export const SUPERMONT = {
  top: 88, wing: 76, base: 4,
  /** the tall part is the half of the cross away from this bearing (lidar: the wing is to the north-east) */
  wingBearing: 45, wingCut: 2,
  /** the navy panel's face, a world bearing (the photo does not say which way it looks: a guess, tune) */
  navyBearing: 225,
  floor: 2.95, slot: 4.6, slotSolid: 0.3, slotDepth: 1.3,
  white: '#f3f2ee', slotDark: '#262a2e', navy: '#1c2740', navyGlass: '#24324f',
  lip: { depth: 1.2, height: 1.1 },
}
export function superMontparnasse(out: MeshBuilder, fit: Fit): void {
  const S = SUPERMONT
  const ring = towerRing(fit)
  const wall = F('punched', S.white, S.slotDark, S.slot, S.slotSolid, S.floor, S.slotDepth, 'stucco')
  const navy = F('curtain', S.navy, S.navyGlass, 1.6, 0.2, S.floor, 0.1, 'metal')
  const wd = localDir(fit, S.wingBearing)
  // the whole cross to the wing's height, then the tall half above it
  tower(out, { ...fit, ring, height: S.wing }, {
    height: S.wing, roof: hex('#9a978f'), base: { height: S.base, face: { kind: 'blank', wall: hex('#8b877d'), material: 'concrete' } },
    tiers: [{ to: S.wing, face: wall }],
    cornices: [{ at: S.wing, depth: S.lip.depth * 0.6, height: S.lip.height, colour: hex(S.white) }],
    crown: { kind: 'flat' },
  })
  const hi = clipHalf(ring, wd, S.wingCut)
  if (hi.length < 3) return
  const navyEdges = edgesFacing(hi, localDir(fit, S.navyBearing), 0.6)
  // the high part from the wing's roof up, drawn band by band so nothing doubles the wing's own walls
  const front = navyEdges.length ? [frontEdge(hi, localDir(fit, S.navyBearing), 0.6)] : []
  const rest = hi.map((_, i) => i).filter((i) => !front.includes(i))
  faceBand(out, hi, S.wing, S.top, wall, rest)
  if (front.length) faceBand(out, hi, S.wing, S.top, navy, front)
  // the navy panel runs down the wing's face too, where the tall half's front edge lies on the wing's outline
  const low = frontEdge(ring, localDir(fit, S.navyBearing), 0.6)
  faceBand(out, insetRing(ring, -0.06), S.base, S.wing, navy, [low])
  const lip = insetRing(hi, -S.lip.depth), white = hex(S.white)
  faceBand(out, lip, S.top - S.lip.height, S.top, { kind: 'blank', wall: white, material: 'stucco' })
  capPolygon(out, lip, S.top, hex('#9a978f'), 0)
  faceBand(out, hi, S.top, S.top + 1.0, { kind: 'blank', wall: white, material: 'stucco' })
  const c = hi.reduce((m, p) => ({ x: m.x + p.x / hi.length, z: m.z + p.z / hi.length }), { x: 0, z: 0 })
  box(out, c.x, S.top + 1.5, c.z, 3, 1.5, 3, hex('#9b9a96'), 0)
}

// ---------------------------------------------------------------- Haut Mesnil
export const MESNIL = {
  height: 58, floor: 2.85, mullion: 3.3, band: 0.58,
  cream: '#efe6cf', glass: '#5a5f62', podium: 3,
  pergola: { height: 3, post: 0.6, every: 4.5, beam: 0.6, colour: '#d8cfb8' },
  /** the scattered orange/red balcony panels: share of bays, colours */
  panels: { share: 0.05, colours: ['#c8562c', '#b23a2a', '#d9772f'], h: 1.1 },
}
export function hautMesnil(out: MeshBuilder, fit: Fit): void {
  const M = MESNIL
  const ring = towerRing(fit)
  const H = fit.height > 0.6 * M.height && fit.height < 1.6 * M.height ? fit.height : M.height
  tower(out, fit, {
    height: M.height, roof: hex('#8a877f'), base: { height: M.podium, face: { kind: 'blank', wall: hex('#77746c'), material: 'concrete' } },
    tiers: [{ to: 1, face: F('bands', M.cream, M.glass, M.mullion, M.band, M.floor, 0.35, 'concrete') }],
    crown: { kind: 'flat' },
  })
  // pergola: posts round the roof edge and a beam ring over them, set in from the edge
  const P = M.pergola, top = H + P.height
  const col: Rgb = hex(P.colour)
  ring.forEach((a, i) => {
    const b = ring[(i + 1) % ring.length], L = Math.hypot(b.x - a.x, b.z - a.z)
    if (L < 2) return
    const tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx, inset = 0.6
    const n = Math.max(1, Math.round(L / P.every))
    for (let k = 0; k <= n; k++) {
      const u = (k / n) * L
      box(out, a.x + tx * u - nx * inset, H + P.height / 2, a.z + tz * u - nz * inset, P.post / 2, P.height / 2, P.post / 2, col, 0)
    }
    const mx = (a.x + b.x) / 2 - nx * inset, mz = (a.z + b.z) / 2 - nz * inset
    boxAlong(out, mx, top - P.beam / 2, mz, L / 2, P.beam / 2, P.beam / 2, Math.atan2(-tz, tx), col, 0)
  })
  // a few coloured panels on balcony fronts, seeded by the outline so each slab keeps its own scatter
  let seed = Math.abs(Math.round(ring.reduce((s, p) => s + p.x * 7.1 + p.z * 3.3, 0) * 100)) + 1
  const rnd = (): number => { seed = (seed * 16807) % 2147483647; return seed / 2147483647 }
  ring.forEach((a, i) => {
    const b = ring[(i + 1) % ring.length], L = Math.hypot(b.x - a.x, b.z - a.z)
    if (L < 8) return
    const tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx
    const bays = Math.floor(L / M.mullion), floors = Math.floor((H - M.podium) / M.floor)
    for (let f = 1; f < floors; f++) for (let k = 0; k < bays; k++) {
      if (rnd() > M.panels.share) continue
      const u = (k + 0.5) * (L / bays), y = M.podium + f * M.floor + M.panels.h / 2
      boxAlong(out, a.x + tx * u + nx * 0.4, y, a.z + tz * u + nz * 0.4, (L / bays) * 0.45, M.panels.h / 2, 0.1, Math.atan2(-tz, tx),
        hex(M.panels.colours[Math.floor(rnd() * M.panels.colours.length)]), 0)
    }
  })
}

// ---------------------------------------------------------------- Tour Mirabeau
export const MIRABEAU = {
  wings: 66, core: 74, coreInset: 6, floor: 3.3,
  spandrel: '#c9ccce', glass: '#4d5f6c', band: 0.36, mullion: 1.6,
}
export function tourMirabeau(out: MeshBuilder, fit: Fit): void {
  const M = MIRABEAU
  const ring = fit.ring ? simplifyRing(fit.ring, 1.2, 0.04) : undefined
  const face = F('bands', M.spandrel, M.glass, M.mullion, M.band, M.floor, 0.3, 'metal')
  tower(out, { ...fit, ring }, {
    height: M.wings, roof: hex('#7d7f80'), base: { height: 4.5, face: F('curtain', '#5d6266', '#2d3439', 2, 0.15, 4.5, 0.1, 'metal') },
    tiers: [{ to: M.wings, face }, { to: M.core, inset: M.coreInset, face: { kind: 'blank', wall: hex('#b9bcbe'), material: 'metal' } }],
    crown: { kind: 'parapet', height: 1.0, colour: hex('#d4d6d8'), material: 'metal' },
  })
}

// ---------------------------------------------------------------- Tour Mattéi
export const MATTEI = {
  height: 59, podium: 7.5, floor: 3.2,
  black: '#121417', glass: '#0d1114', stone: '#d8d2c2',
  /** the lettered front faces this world bearing (Rue de Bercy, south-west) */
  frontBearing: 225,
  sign: { text: 'MATTEI', h: 2.6, below: 3.6, along: 0.22 },
}
export function tourMattei(out: MeshBuilder, fit: Fit): void {
  const M = MATTEI
  const ring = towerRing(fit)
  const H = fit.height > 0.6 * M.height && fit.height < 1.6 * M.height ? fit.height : M.height
  tower(out, { ...fit, ring }, {
    height: M.height, roof: hex('#4d4f52'),
    base: { height: M.podium, face: F('bands', M.stone, '#2a2f33', 2.4, 0.55, M.podium / 2, 0.2, 'concrete') },
    tiers: [{ to: 1, face: F('curtain', M.black, M.glass, 1.5, 0.1, M.floor, 0.08, 'metal') }],
    cornices: [{ at: M.podium, depth: 0.4, height: 0.6, colour: hex(M.stone) }],
    crown: { kind: 'parapet', height: 1.2, colour: hex(M.black), material: 'metal' },
  })
  const e = frontEdge(ring, localDir(fit, M.frontBearing))
  sign(out, { type: 'flat', text: M.sign.text, h: M.sign.h, face: 'grotesque', weight: 'bold', colour: [0.96, 0.96, 0.95], tracking: 0.08, lit: 'self' },
    { ring, edge: e, y: H - M.sign.below, along: M.sign.along })
}
