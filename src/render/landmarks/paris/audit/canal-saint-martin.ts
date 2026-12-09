/**
 * The Canal Saint-Martin (10e), its iron footbridges and locks (audit, 2026-12-07).
 *
 * FOOTBRIDGES (Commons: "Passerelle Alibert, Canal Saint-Martin, Paris 13 August 2016 001.jpg", "Paris 10e Canal Saint-Martin
 * Passerelle Arletty 690.jpg", "Passerelle de la Grange-aux-Belles … September 2015.jpg"): a pair of curved, dark-green
 * plate girders springing low off the quays, the deck humped over them, a straight stair flight at each end (stone where
 * it stands on the quay, a cast-iron candelabra at its foot), and an iron railing of crossed diagonals along the whole.
 * OSM names them for actresses (Jane Birkin, Maria Schneider, Emmanuelle Riva, Arletty, Michèle Morgan); each builder is
 * placed between the foot of its two flights, read off the OSM ways (world x,z), so the frame's rotation cannot misplace it.
 *
 * Every footbridge draws its own deck (`coversRaised`): OSM's footway and steps on it are dropped.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import { box, prism, strut, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import type { Fit } from '../../fit.ts'
import { CANAL_REACHES, type Reach } from './canal-saint-martin-reaches.ts'

type V3 = [number, number, number]

// ---- tunables -------------------------------------------------------------------------------------------------------
/** the stair flights: horizontal run and rise (m), and one step's rise */
const STAIR_RUN = 6.5, STAIR_RISE = 3.3, STEP_H = 0.165
/** the deck's crown over the higher quay (m) */
const CROWN = 4.4
/** deck: half its width, thickness */
const DECK_HW = 1.35, DECK_T = 0.18
/** the girders: their foot this far into the flight from its top (share of the run), how deep at the crown (m) */
const GIRDER_FOOT = 0.55, GIRDER_CROWN_D = 0.7, GIRDER_T = 0.12
/** railing: height, crossed-diagonal cell length, bar size */
const RAIL_H = 1.05, RAIL_CELL = 0.75, RAIL_BAR = 0.035
/** the candelabra at each flight's foot: height, and how far out from the deck's edge */
const LAMP_H = 4.2, LAMP_OUT = 0.35
const SEGS = 28

const STONE: Rgb = [0.74, 0.7, 0.62]
const TREAD: Rgb = [0.6, 0.56, 0.5]
const DECK_TOP: Rgb = [0.42, 0.4, 0.37]
const LAMP: Rgb = [0.16, 0.18, 0.17]
const GLASS: Rgb = [0.95, 0.9, 0.7]

interface Passerelle {
  /** the foot of each flight, world x,z (paris-centre local metres) */
  a: [number, number]
  b: [number, number]
  /** girder paint, railing paint */
  iron: Rgb
  rail?: Rgb
  /** the flights' run where it differs */
  run?: number
}

const GREEN: Rgb = [0.13, 0.25, 0.2]
const BLUE_GREEN: Rgb = [0.16, 0.3, 0.33]

/** world → the model's frame; the frame's own y is over the model's base */
function frame(fit: Fit, p: Passerelle) {
  const A = fit.toLocal ? fit.toLocal(p.a[0], p.a[1]) : { x: -fit.hx, z: 0 }
  const B = fit.toLocal ? fit.toLocal(p.b[0], p.b[1]) : { x: fit.hx, z: 0 }
  const mx = (A.x + B.x) / 2, mz = (A.z + B.z) / 2
  const L = Math.hypot(B.x - A.x, B.z - A.z)
  const ux = (B.x - A.x) / L, uz = (B.z - A.z) / L
  // across, right of the axis
  const nx = -uz, nz = ux
  const at = (s: number, o: number, y: number): V3 => [mx + ux * s + nx * o, y, mz + uz * s + nz * o]
  const g = (s: number, o = 0): number => fit.groundAt?.(mx + ux * s + nx * o, mz + uz * s + nz * o) ?? 0.5
  return { at, g, half: L / 2, ux, uz }
}

function quad(out: MeshBuilder, p: V3[], c: Rgb, tag: number): void {
  const d1 = [p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]]
  const d2 = [p[3][0] - p[1][0], p[3][1] - p[1][1], p[3][2] - p[1][2]]
  let n: V3 = [d1[1] * d2[2] - d1[2] * d2[1], d1[2] * d2[0] - d1[0] * d2[2], d1[0] * d2[1] - d1[1] * d2[0]]
  const l = Math.hypot(n[0], n[1], n[2])
  if (l < 1e-9) return
  n = [n[0] / l, n[1] / l, n[2] / l]
  const uv: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
  out.quad(p, n, uv, c, tag)
  out.quad([p[3], p[2], p[1], p[0]], [-n[0], -n[1], -n[2]], uv, c, tag)
}

/** a footbridge between the feet of its two flights */
function passerelle(out: MeshBuilder, fit: Fit, p: Passerelle): void {
  const met = surfaceTag('metal'), ash = surfaceTag('ashlar')
  const { at, g, half } = frame(fit, p)
  const run = Math.min(p.run ?? STAIR_RUN, half * 0.42)
  const gA = g(-half), gB = g(half)
  const top = Math.max(gA, gB)
  const yTopA = gA + STAIR_RISE + (top - gA), yTopB = gB + STAIR_RISE + (top - gB)
  const yTop = Math.max(yTopA, yTopB)
  const crown = top + CROWN
  const a = half - run
  // the walking line: flight, parabolic hump, flight
  const deck = (s: number): number => {
    if (s <= -a) return gA + ((s + half) / run) * (yTop - gA)
    if (s >= a) return gB + ((half - s) / run) * (yTop - gB)
    return yTop + (crown - yTop) * (1 - (s / a) ** 2)
  }
  // the girders' soffit: springs off the quay GIRDER_FOOT up each flight, rises to the crown
  const sp = a + run * GIRDER_FOOT
  const soffit = (s: number): number => {
    const f = Math.max(0, 1 - (s / sp) ** 2)
    const foot = s < 0 ? g(-sp) : g(sp)
    return foot + (crown - GIRDER_CROWN_D - foot) * Math.pow(f, 0.55)
  }
  const iron = p.iron, rail = p.rail ?? p.iron

  // ---- the hump: deck slab and the two plate girders
  for (let i = 0; i < SEGS; i++) {
    const s0 = -a + (2 * a * i) / SEGS, s1 = -a + (2 * a * (i + 1)) / SEGS
    const y0 = deck(s0), y1 = deck(s1)
    quad(out, [at(s0, -DECK_HW, y0), at(s1, -DECK_HW, y1), at(s1, DECK_HW, y1), at(s0, DECK_HW, y0)], DECK_TOP, surfaceTag('planks'))
    quad(out, [at(s0, -DECK_HW, y0 - DECK_T), at(s1, -DECK_HW, y1 - DECK_T), at(s1, DECK_HW, y1 - DECK_T), at(s0, DECK_HW, y0 - DECK_T)], iron, met)
  }
  const GS = SEGS + 8
  for (let i = 0; i < GS; i++) {
    const s0 = -sp + (2 * sp * i) / GS, s1 = -sp + (2 * sp * (i + 1)) / GS
    const t0 = deck(s0) - 0.05, t1 = deck(s1) - 0.05
    const b0 = Math.min(soffit(s0), t0 - 0.25), b1 = Math.min(soffit(s1), t1 - 0.25)
    for (const o of [-DECK_HW - 0.02, DECK_HW + 0.02]) {
      for (const d of [-GIRDER_T / 2, GIRDER_T / 2]) quad(out, [at(s0, o + d, b0), at(s1, o + d, b1), at(s1, o + d, t1), at(s0, o + d, t0)], iron, met)
      quad(out, [at(s0, o - GIRDER_T / 2, b0), at(s1, o - GIRDER_T / 2, b1), at(s1, o + GIRDER_T / 2, b1), at(s0, o + GIRDER_T / 2, b0)], iron, met)
    }
    // cross-frames under the deck every few segments
    if (i % 6 === 3) strut(out, at(s0, -DECK_HW, b0 + 0.15), at(s0, DECK_HW, b0 + 0.15), 0.1, 0.1, iron, met)
  }

  // ---- the flights: steps, stone-filled where they stand clear of the girders, iron treads on them
  for (const side of [-1, 1]) {
    const gEnd = side < 0 ? gA : gB
    const n = Math.max(4, Math.round((yTop - gEnd) / STEP_H))
    for (let k = 0; k < n; k++) {
      const sOut = side * (half - (run * k) / n), sIn = side * (half - (run * (k + 1)) / n)
      const sm = (sOut + sIn) / 2
      const yT = gEnd + ((k + 1) * (yTop - gEnd)) / n
      const onGirder = Math.abs(sm) < sp
      const y0 = onGirder ? yT - 0.12 : g(sm) - 0.3
      // a box along the axis: build it from its corners
      const pts = (o: number, y: number, s: number) => at(s, o, y)
      const faces: [V3, V3, V3, V3][] = [
        [pts(-DECK_HW, yT, sOut), pts(DECK_HW, yT, sOut), pts(DECK_HW, yT, sIn), pts(-DECK_HW, yT, sIn)],
        [pts(-DECK_HW, y0, sOut), pts(DECK_HW, y0, sOut), pts(DECK_HW, yT, sOut), pts(-DECK_HW, yT, sOut)],
      ]
      if (!onGirder) faces.push(
        [pts(-DECK_HW - 0.15, y0, sOut), pts(-DECK_HW - 0.15, y0, sIn), pts(-DECK_HW - 0.15, yT + 0.25, sIn), pts(-DECK_HW - 0.15, yT + 0.25, sOut)],
        [pts(DECK_HW + 0.15, y0, sOut), pts(DECK_HW + 0.15, y0, sIn), pts(DECK_HW + 0.15, yT + 0.25, sIn), pts(DECK_HW + 0.15, yT + 0.25, sOut)],
      )
      for (const f of faces) quad(out, f, onGirder ? TREAD : STONE, onGirder ? met : ash)
    }
    // the plinth and candelabra at the flight's foot, each side
    for (const o of [-1, 1]) {
      const s = side * (half - 0.3)
      const base = at(s, o * (DECK_HW + LAMP_OUT), g(s, o * (DECK_HW + LAMP_OUT)))
      box(out, base[0], base[1] + 0.45, base[2], 0.35, 0.55, 0.35, STONE, ash)
      prism(out, base[0], base[2], base[1] + 1.0, base[1] + LAMP_H, 0.09, 6, LAMP, met, 0.06)
      prism(out, base[0], base[2], base[1] + 1.0, base[1] + 1.6, 0.16, 8, LAMP, met, 0.1)
      prism(out, base[0], base[2], base[1] + LAMP_H, base[1] + LAMP_H + 0.5, 0.17, 6, GLASS, surfaceTag('glass'), 0.22)
      prism(out, base[0], base[2], base[1] + LAMP_H + 0.5, base[1] + LAMP_H + 0.7, 0.24, 6, LAMP, met, 0.04)
    }
  }

  // ---- the railings: top rail, bottom rail, posts and crossed diagonals, following the walking line
  const total = 2 * half
  const cells = Math.max(8, Math.round(total / RAIL_CELL))
  for (const o of [-DECK_HW + 0.03, DECK_HW - 0.03]) {
    let prevB: V3 | null = null, prevT: V3 | null = null
    for (let i = 0; i <= cells; i++) {
      const s = -half + (total * i) / cells
      const y = deck(s)
      const b = at(s, o, y + 0.1), t = at(s, o, y + RAIL_H)
      if (prevB && prevT) {
        strut(out, prevT, t, 0.06, 0.05, rail, met, false)
        strut(out, prevB, b, RAIL_BAR, RAIL_BAR, rail, met, false)
        strut(out, prevB, t, RAIL_BAR, RAIL_BAR, rail, met, false)
        strut(out, prevT, b, RAIL_BAR, RAIL_BAR, rail, met, false)
      }
      if (i % 3 === 0) strut(out, at(s, o, y), t, 0.05, 0.05, rail, met, false)
      prevB = b; prevT = t
    }
  }
}

// ---- the footbridges, by OSM name (ways' ends read off the local pbf, 2026-12-07) ------------------------------------
const PASSERELLES: Record<string, Passerelle> = {
  birkin: { a: [2516.5, 1027.3], b: [2545.3, 1041.7], iron: GREEN },
  schneider: { a: [2458.6, 1141.7], b: [2486.6, 1156.4], iron: GREEN },
  riva: { a: [2403.8, 1247.2], b: [2432.9, 1261.1], iron: GREEN },
  arletty: { a: [2324.3, 1403.4], b: [2352.0, 1417.0], iron: BLUE_GREEN, rail: [0.82, 0.84, 0.82] },
  morgan: { a: [2285.9, 1487.7], b: [2305.5, 1497.9], iron: GREEN, run: 5.6 },
  villette: { a: [2843.3, 2580.9], b: [2865.5, 2568.7], iron: GREEN },
}

export const canalPasserelleBirkin = (out: MeshBuilder, fit: Fit): void => passerelle(out, fit, PASSERELLES.birkin)
export const canalPasserelleSchneider = (out: MeshBuilder, fit: Fit): void => passerelle(out, fit, PASSERELLES.schneider)
export const canalPasserelleRiva = (out: MeshBuilder, fit: Fit): void => passerelle(out, fit, PASSERELLES.riva)
export const canalPasserelleArletty = (out: MeshBuilder, fit: Fit): void => passerelle(out, fit, PASSERELLES.arletty)
export const canalPasserelleMorgan = (out: MeshBuilder, fit: Fit): void => passerelle(out, fit, PASSERELLES.morgan)
export const canalPasserelleVillette = (out: MeshBuilder, fit: Fit): void => passerelle(out, fit, PASSERELLES.villette)

// ---- QUAY WALLS AND LOCK GATES ----------------------------------------------------------------------------------------
/*
 * The bake drew the canal's water at its baked levels (the Marais -1.69, the Récollets 3.13, the Combat 9.55) but the lidar's bed
 * stood above it, so the canal showed as grass; regions.json terrainTweaks sink each outline's bed a metre under its water, and
 * these walls stand on the outline's edge from under the water up to the quay, thick enough to hide the step in the ground.
 * Where an edge is shared with the next outline (a lock head) it is a pair of mitre gates instead: dark-green timber leaves with a
 * plank walkway and railing on top (Commons: "Canal Saint-Martin, écluse du Temple, vers l'amont.jpg"). Lock chambers get green
 * railings along their copings.
 */
/** wall: below the water, thickness out from the edge, coping height over the quay, longest piece */
const QW_SINK = 0.8, QW_THICK = 1.8, QW_COPE = 0.12, QW_PIECE = 4
/** the coping's smoothing run along the edge, and how far it may stray from the reach's median quay (m) */
const QW_SMOOTH = 10, QW_CLAMP = 0.7
/** a gate edge: both ends within this of another outline's vertex */
const GATE_SNAP = 2.5
/** gate leaves: thickness, walkway width; lock railing height */
const GATE_T = 0.45, GATE_WALK = 0.7, LOCK_RAIL_H = 1.0
const QW_STONE: Rgb = [0.66, 0.62, 0.55]
const QW_COPING: Rgb = [0.5, 0.48, 0.44]
const GATE_WOOD: Rgb = [0.15, 0.2, 0.17]
const LOCK_GREEN: Rgb = [0.18, 0.36, 0.26]

function canalQuays(out: MeshBuilder, fit: Fit, reaches: Reach[]): void {
  // (without the loader's toLocal — the landmark test, the model showcase — the reach is drawn about its first vertex)
  const x0 = reaches[0]?.ring[0] ?? 0, z0 = reaches[0]?.ring[1] ?? 0
  const base = fit.baseY ?? 0
  const ash = surfaceTag('ashlar'), met = surfaceTag('metal')
  const toL = (x: number, z: number) => (fit.toLocal ? fit.toLocal(x, z) : { x: x - x0, z: z - z0 })
  // (no terrain — the test, the showcase: the bank stands DRY_BANK over the reach's water)
  let dry = 0
  const gl = (x: number, z: number): number => { const q = toL(x, z); return fit.groundAt?.(q.x, q.z) ?? dry }
  const all = Object.values(CANAL_REACHES).flat()
  const P = (x: number, y: number, z: number): V3 => { const q = toL(x, z); return [q.x, y, q.z] }
  for (const r of reaches) {
    const n = r.ring.length / 2
    let area = 0
    for (let i = 0; i < n; i++) { const j = (i + 1) % n; area += r.ring[2 * i] * r.ring[2 * j + 1] - r.ring[2 * j] * r.ring[2 * i + 1] }
    const sgn = area > 0 ? 1 : -1
    const wy = r.level - base
    dry = r.level + 3
    // the quay's height: the lidar's bank, averaged along the edge over QW_SMOOTH m and held within QW_CLAMP of the reach's median
    // (sampled point by point the coping sawed up and down a metre)
    const meds: number[] = []
    for (let i = 0; i < n; i++) {
      const j = (i + 1) % n, mx = (r.ring[2 * i] + r.ring[2 * j]) / 2, mz = (r.ring[2 * i + 1] + r.ring[2 * j + 1]) / 2
      meds.push(gl(mx, mz))
    }
    meds.sort((p, q) => p - q)
    const med = meds[meds.length >> 1] - base
    const bank = (x: number, z: number, ux: number, uz: number, ox: number, oz: number): number => {
      let h = 0
      for (let k = -2; k <= 2; k++) h += gl(x + ux * k * QW_SMOOTH / 4 + ox * QW_THICK, z + uz * k * QW_SMOOTH / 4 + oz * QW_THICK)
      return Math.min(med + QW_CLAMP, Math.max(med - QW_CLAMP, h / 5 - base)) + QW_COPE
    }
    const nearOther = (x: number, z: number): Reach | undefined => all.find((o) => {
      if (o === r) return false
      for (let k = 0; k < o.ring.length; k += 2) if (Math.hypot(o.ring[k] - x, o.ring[k + 1] - z) < GATE_SNAP) return true
      return false
    })
    for (let i = 0; i < n; i++) {
      const j = (i + 1) % n
      const ax = r.ring[2 * i], az = r.ring[2 * i + 1], bx = r.ring[2 * j], bz = r.ring[2 * j + 1]
      const len = Math.hypot(bx - ax, bz - az)
      if (len < 0.2) continue
      const ux = (bx - ax) / len, uz = (bz - az) / len
      // outward: right of the edge for an anticlockwise ring
      const ox = uz * sgn, oz = -ux * sgn
      const oa = nearOther(ax, az), ob = nearOther(bx, bz)
      if (oa && oa === ob) {
        // (drawn once, by the outline listed first)
        if (all.indexOf(oa) < all.indexOf(r)) continue
        // a lock head: two mitre leaves meeting a little upstream of the line, walkway and railing on top
        const top = Math.max(gl(ax + ox * 2, az + oz * 2), gl(bx + ox * 2, bz + oz * 2)) - base
        const low = Math.min(r.level, oa.level) - base - QW_SINK
        const mx = (ax + bx) / 2 - ox * 0.9, mz = (az + bz) / 2 - oz * 0.9
        for (const [sx, sz] of [[ax, az], [bx, bz]]) {
          const ex = mx - sx, ez = mz - sz, el = Math.hypot(ex, ez)
          const px = (-ez / el) * GATE_T / 2, pz = (ex / el) * GATE_T / 2
          for (const d of [-1, 1]) quad(out, [P(sx + px * d, low, sz + pz * d), P(mx + px * d, low, mz + pz * d), P(mx + px * d, top, mz + pz * d), P(sx + px * d, top, sz + pz * d)], GATE_WOOD, surfaceTag('planks'))
          const wx = (-ez / el) * GATE_WALK / 2, wz = (ex / el) * GATE_WALK / 2
          quad(out, [P(sx - wx, top + 0.05, sz - wz), P(mx - wx, top + 0.05, mz - wz), P(mx + wx, top + 0.05, mz + wz), P(sx + wx, top + 0.05, sz + wz)], [0.35, 0.32, 0.28], surfaceTag('planks'))
          for (const d of [-1, 1]) {
            strut(out, P(sx + wx * d, top + LOCK_RAIL_H, sz + wz * d), P(mx + wx * d, top + LOCK_RAIL_H, mz + wz * d), 0.05, 0.05, LOCK_GREEN, met, false)
            for (let t = 0; t <= 1.001; t += 0.25) strut(out, P(sx + ex * t + wx * d, top + 0.05, sz + ez * t + wz * d), P(sx + ex * t + wx * d, top + LOCK_RAIL_H, sz + ez * t + wz * d), 0.05, 0.05, LOCK_GREEN, met, false)
          }
          // the gate's rack post and balance beam stub on the quay
          const qx = sx + ox * 1.6, qz = sz + oz * 1.6
          prism(out, P(qx, 0, qz)[0], P(qx, 0, qz)[2], top, top + 1.1, 0.16, 6, LOCK_GREEN, met)
        }
        continue
      }
      const pieces = Math.max(1, Math.ceil(len / QW_PIECE))
      for (let k = 0; k < pieces; k++) {
        const t0 = k / pieces, t1 = (k + 1) / pieces
        const x0 = ax + (bx - ax) * t0, z0 = az + (bz - az) * t0, x1 = ax + (bx - ax) * t1, z1 = az + (bz - az) * t1
        const h0 = bank(x0, z0, ux, uz, ox, oz), h1 = bank(x1, z1, ux, uz, ox, oz)
        if (Math.max(h0, h1) < wy + 0.25) continue
        const b0 = wy - QW_SINK
        // the face, the coping top, and the back down into the bank
        quad(out, [P(x0, b0, z0), P(x1, b0, z1), P(x1, h1, z1), P(x0, h0, z0)], QW_STONE, ash)
        quad(out, [P(x0, h0, z0), P(x1, h1, z1), P(x1 + ox * QW_THICK, h1, z1 + oz * QW_THICK), P(x0 + ox * QW_THICK, h0, z0 + oz * QW_THICK)], QW_COPING, ash)
        quad(out, [P(x0, h0 - 0.25, z0), P(x1, h1 - 0.25, z1), P(x1, h1, z1), P(x0, h0, z0)], QW_COPING, ash)
        if (r.lock) {
          const rx = ox * 0.4, rz = oz * 0.4
          strut(out, P(x0 + rx, h0 + LOCK_RAIL_H, z0 + rz), P(x1 + rx, h1 + LOCK_RAIL_H, z1 + rz), 0.05, 0.05, LOCK_GREEN, met, false)
          strut(out, P(x0 + rx, h0 + 0.15, z0 + rz), P(x1 + rx, h1 + 0.15, z1 + rz), 0.04, 0.04, LOCK_GREEN, met, false)
          strut(out, P(x0 + rx, h0, z0 + rz), P(x0 + rx, h0 + LOCK_RAIL_H, z0 + rz), 0.06, 0.06, LOCK_GREEN, met, false)
        }
      }
    }
  }
}

export const canalQuaysMarais = (out: MeshBuilder, fit: Fit): void => canalQuays(out, fit, CANAL_REACHES.marais)
export const canalQuaysRecollets = (out: MeshBuilder, fit: Fit): void => canalQuays(out, fit, CANAL_REACHES.recollets)
export const canalQuaysCombat = (out: MeshBuilder, fit: Fit): void => canalQuays(out, fit, CANAL_REACHES.combat)
