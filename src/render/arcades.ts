/**
 * ARCADES: the stone galleries under the Rue de Rivoli's blocks (owner, 2026-12-09: "we correctly draw the arcade, but not the
 * colonnade holding it up … the second floor is improbably suspended in the air. And the lamps hanging down!").
 *
 * The strips over the galleries are found by city/arcade-fronts.ts (a raised `building:part` with a covered=arcade footway
 * under it). The building mesher draws the strip from its underside up, and the soffit under it; this layer stands it on
 * its arcade, along every wall that faces the street: square piers on a plinth with an impost capital, round arches
 * springing from them (the bays fitted whole to each wall), the spandrel wall up to a balcony slab on S-consoles with a
 * black iron railing, and a lantern hanging on a rod at the crown of every arch, lit after dark. The gallery's back wall
 * is the ground building's own front, shopfronts and all (buildings.ts draws it).
 *
 * A rider may ride the gallery: no pier stands within ARC.rideClear of a ride edge's centreline (it is moved along the
 * wall, or left out and its two arches made one).
 */
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { gradePalette } from './paris-grade.ts'
import type { Scene } from '@babylonjs/core/scene'
import { MeshBuilder, capPolygonWithHoles } from './buildings.ts'
import { cartoonMaterial } from './cartoon-material.ts'
import { findArcades, type ArcadeFront } from '../city/arcade-fronts.ts'
import { unpackPoints, type PackedBuilding, type PackedEdge } from '../city/package.ts'
import type { Terrain } from '../city/terrain.ts'
import { planFacade, type StyleId } from '../city/facade.ts'
import { areaPalettes } from '../city/hand-looks.ts'
import { region } from '../city/region.ts'
import { lanternParis, LN_H } from './paris/furniture.ts'
import { tube, FIXED, type Rgb } from './models.ts'
import { glowWanted, lampGlowMesh, type LampLight } from './lamp-glow.ts'
import type { TileLayer } from './city.ts'

type V3 = [number, number, number]

/** the arcade's dimensions (m) and colours — tune here */
export const ARC = {
  /** the bay (pier centre to pier centre) aimed for; each wall takes a whole number of bays */
  bay: 4.1,
  /** pier: width along the wall, depth into the gallery */
  pierW: 1.1, pierD: 0.95,
  /** the plinth: height, and how far it stands proud of the pier all round */
  plinthH: 0.55, plinthOut: 0.05,
  /** the impost capital: height, and how far it stands proud */
  capH: 0.32, capOut: 0.09,
  /** the arch's rise over its half-span (1 = semicircle; wider openings stay at the bay's rise, segmental) */
  rise: 1,
  /** how far under the strip's underside the arch's crown stands (the spandrel and the balcony slab above it) */
  aboveCrown: 1.15,
  /** the lowest the impost may come above the ground (a low strip flattens its arches instead) */
  minImpost: 3,
  /** segments in each arch */
  archSeg: 10,
  /** the balcony slab over the arcade: thickness, how far it projects */
  slabH: 0.24, slabOut: 0.62,
  /** S-consoles under the slab: spacing, width, height, projection */
  consoleStep: 0.8, consoleW: 0.16, consoleH: 0.55, consoleOut: 0.5,
  /** the railing on the slab: height, bar spacing, bar width, rail thickness, set back from the slab's edge */
  railH: 0.95, railStep: 0.2, barW: 0.025, railT: 0.05, railIn: 0.06,
  /** the lantern: rod length under the crown, scale of the boulevard lantern (render/paris/furniture.ts) */
  rod: 0.55, lantern: 0.8,
  /** a pier keeps this clear of a footway's / cycleway's centreline (a rider's half-width and a hand); of a road's edge, roadClear */
  rideClear: 0.45, roadClear: 0.2,
  /** …and of a footway running ALONG the piers (within parallelDeg of the wall): a pavement mapped down the pier line passes
   *  close by them, as walkers do (west Rivoli and the Pyramides lost most of their piers at the full clearance) */
  parallelClear: 0.12, parallelDeg: 15,
  /** how far a pier may be slid along its wall to clear a ride edge before it is left out */
  slide: 1.0,
  /** the stone's shade on the arch's underside and the gallery-facing faces */
  shadeIn: 0.82, shadeUnder: 0.72,
  /** the gallery's ceiling: how far under the strip's (dark) soffit, and its shade of the stone */
  ceilDrop: 0.12, shadeCeil: 1.15,
  iron: [0.07, 0.075, 0.075] as Rgb,
}

/** what the layer drew, for checking (`window.__arcades`) */
/** (minClear: the least margin, metres, any drawn pier keeps over the clearance its nearest ride edge asks; ≥ 0 by construction) */
export const ARCADE_STATS = { arcades: 0, piers: 0, dropped: 0, slid: 0, lanterns: 0, triangles: 0, minClear: Infinity as number, ids: [] as number[] }

function rgb(hex: string): Rgb {
  return [parseInt(hex.slice(1, 3), 16) / 255, parseInt(hex.slice(3, 5), 16) / 255, parseInt(hex.slice(5, 7), 16) / 255]
}
const shade = (c: Rgb, k: number): Rgb => [c[0] * k, c[1] * k, c[2] * k]

/** the strip's wall colour, as the mesher picked it (city.ts: the area's palettes, else the region's, then planFacade's draw) */
function wallColour(b: PackedBuilding, regionId: string): Rgb {
  const r0 = unpackPoints(b.ring)[0]
  const style = b.style as StyleId
  const pal = b.palette ? [b.palette] : areaPalettes(r0.x, r0.z, style) ?? region(regionId).palettes[style]
  const wall = planFacade(style, b.id, { levels: b.levels, height: b.height, minHeight: b.minHeight }, pal).palette.wall
  // the same Paris grade the mesher applies (city.ts), or the arcade strip would not match its wall
  return rgb(region(regionId).roadPaint === 'paris' ? gradePalette({ wall, roof: '#000000' }).wall : wall)
}

/** distance from point (x, z) to segment a–b */
function segDist(x: number, z: number, ax: number, az: number, bx: number, bz: number): number {
  const dx = bx - ax, dz = bz - az
  const t = Math.max(0, Math.min(1, ((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz || 1)))
  return Math.hypot(ax + dx * t - x, az + dz * t - z)
}

export function buildArcades(scene: Scene, around: { buildings: PackedBuilding[]; edges: PackedEdge[] }, terrain: Terrain, regionId: string,
  rect: { x0: number; z0: number; x1: number; z1: number }, name: string): Mesh[] {
  const arcades = findArcades(around.buildings, around.edges)
  if (arcades.length === 0) return []
  for (const a of arcades) if (!ARCADE_STATS.ids.includes(a.id)) ARCADE_STATS.ids.push(a.id)
  const mine = (x: number, z: number): boolean => x >= rect.x0 && x < rect.x1 && z >= rect.z0 && z < rect.z1
  const byId = new Map(around.buildings.map((b) => [b.id, b]))
  // the ride edges near the arcades, as segments (with the clearance each asks for)
  const segs: { ax: number; az: number; bx: number; bz: number; clear: number }[] = []
  {
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const a of arcades) for (const q of a.ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    for (const e of around.edges) {
      const p = unpackPoints(e.points)
      const clear = e.foot || e.passage ? ARC.rideClear : e.width / 2 + ARC.roadClear
      for (let i = 1; i < p.length; i++) {
        const a = p[i - 1], b = p[i]
        if (Math.max(a.x, b.x) < x0 - 15 || Math.min(a.x, b.x) > x1 + 15 || Math.max(a.z, b.z) < z0 - 15 || Math.min(a.z, b.z) > z1 + 15) continue
        segs.push({ ax: a.x, az: a.z, bx: b.x, bz: b.z, clear })
      }
    }
  }
  const out = new MeshBuilder()
  const lights: LampLight[] = []
  let drew = false
  for (const arc of arcades) {
    const b = byId.get(arc.id)!
    const stone = wallColour(b, regionId)
    const inner = shade(stone, ARC.shadeIn)
    const under = shade(stone, ARC.shadeUnder)
    // the soffit the mesher drew: the strip's foot plus its raise (city.ts: b.baseY on a v3 city)
    let foot = b.baseY
    if (foot === undefined) { foot = Infinity; for (const q of arc.ring) foot = Math.min(foot, terrain.heightAt(q.x, q.z)) }
    if (arc.fronts.some((f) => mine((f.a.x + f.b.x) / 2, (f.a.z + f.b.z) / 2))) ARCADE_STATS.arcades++
    // the gallery's ceiling, in the stone, just under the strip's soffit (drawn by the tile its first corner is in)
    if (mine(arc.ring[0].x, arc.ring[0].z)) {
      const v0 = out.positions.length / 3, i0 = out.indices.length
      capPolygonWithHoles(out, [arc.ring], foot + arc.fronts[0].raise - ARC.ceilDrop, shade(stone, ARC.shadeCeil), FIXED)
      for (let v = v0; v < out.positions.length / 3; v++) out.normals[v * 3 + 1] = -1
      for (let k = i0; k < out.indices.length; k += 3) { const t = out.indices[k]; out.indices[k] = out.indices[k + 1]; out.indices[k + 1] = t }
      drew = true
    }
    for (const f of arc.fronts) drew = frontArcade(out, lights, f, foot + f.raise, stone, inner, under, terrain, segs, mine) || drew
  }
  if (!drew || out.triangles === 0) return []
  ARCADE_STATS.triangles += out.triangles
  const m = new Mesh(name, scene)
  out.toVertexData().applyToMesh(m)
  m.material = cartoonMaterial(scene, 'cartoonLandmark', false)
  m.renderingGroupId = 3
  m.isPickable = false
  m.freezeWorldMatrix()
  const meshes = [m]
  if (glowWanted() && lights.length) {
    const g = lampGlowMesh(`${name}:glow`, scene, lights, (x, z) => terrain.heightAt(x, z), 3)
    if (g) meshes.push(g)
  }
  return meshes
}

/** one street wall of a strip: its piers, arches, spandrel, balcony and lanterns. True if anything was drawn here. */
function frontArcade(out: MeshBuilder, lights: LampLight[], f: ArcadeFront, top: number, stone: Rgb, inner: Rgb, under: Rgb, terrain: Terrain,
  segs: { ax: number; az: number; bx: number; bz: number; clear: number }[], mine: (x: number, z: number) => boolean): boolean {
  const len = Math.hypot(f.b.x - f.a.x, f.b.z - f.a.z)
  const ux = (f.b.x - f.a.x) / len, uz = (f.b.z - f.a.z) / len
  const nx = f.n.x, nz = f.n.z
  /** a point on the wall: t along it, d out from it (negative: into the gallery), y absolute */
  const P = (t: number, d: number, y: number): V3 => [f.a.x + ux * t + nx * d, y, f.a.z + uz * t + nz * d]
  const XZ = (t: number, d: number): { x: number; z: number } => ({ x: f.a.x + ux * t + nx * d, z: f.a.z + uz * t + nz * d })
  const N = (su: number, sn: number, sy: number): V3 => [ux * su + nx * sn, sy, uz * su + nz * sn]
  const UV: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
  const W = ARC.pierW, D = Math.min(ARC.pierD, Math.max(0.4, f.depth - 1.2))
  // the crown, the impost, the rise every full bay's arch has
  const crown = top - ARC.aboveCrown
  const ground = (t: number): number => terrain.heightAt(XZ(t, -D / 2).x, XZ(t, -D / 2).z)
  const g0 = Math.min(ground(0), ground(len / 2), ground(len))
  const n = Math.max(1, Math.round((len - W) / ARC.bay))
  const step = (len - W) / n
  const hs0 = (step - W) / 2
  const rise0 = Math.max(0.3, Math.min(hs0 * ARC.rise, crown - (g0 + ARC.minImpost)))
  const impost = crown - rise0
  if (impost - g0 < 2.2 || hs0 < 0.6) return false
  // the piers' centres, each slid along or left out where it would stand in a ride edge's way
  const clearAt = (tc: number): number => {
    let worst = Infinity
    for (const s of segs) {
      const sl = Math.hypot(s.bx - s.ax, s.bz - s.az) || 1
      const along = Math.abs(((s.bx - s.ax) * ux + (s.bz - s.az) * uz) / sl) > Math.cos(ARC.parallelDeg * Math.PI / 180)
      const need = along && s.clear === ARC.rideClear ? ARC.parallelClear : s.clear
      // the pier's footprint, sampled at its corners and middle
      for (const [dt, dd] of [[0, -D / 2], [-W / 2, 0], [W / 2, 0], [-W / 2, -D], [W / 2, -D]]) {
        const p = XZ(tc + dt, dd)
        worst = Math.min(worst, segDist(p.x, p.z, s.ax, s.az, s.bx, s.bz) - need)
      }
    }
    return worst
  }
  const piers: number[] = []
  // (virtual piers, not drawn: a wall end standing in for a pier that had to be left out)
  const notDrawn = new Set<number>()
  for (let k = 0; k <= n; k++) {
    let tc = W / 2 + k * step
    if (clearAt(tc) < 0) {
      let found: number | null = null
      for (let s = 0.25; s <= ARC.slide && found === null; s += 0.25) {
        for (const sg of [-1, 1]) {
          const t2 = tc + sg * s
          if (t2 < W / 2 || t2 > len - W / 2) continue
          if (clearAt(t2) >= 0) { found = t2; break }
        }
      }
      const own = XZ(tc, -D / 2)
      if (found === null) {
        if (mine(own.x, own.z)) ARCADE_STATS.dropped++
        // (an end pier left out: the end arch springs from the wall's end, so the wall is not left open over a pier's width)
        if (k === 0 || k === n) { const tv = k === 0 ? -W / 2 : len + W / 2; notDrawn.add(tv); piers.push(tv) }
        continue
      }
      tc = found
      if (mine(own.x, own.z)) ARCADE_STATS.slid++
    }
    const at = XZ(tc, -D / 2)
    if (mine(at.x, at.z)) ARCADE_STATS.minClear = Math.min(ARCADE_STATS.minClear, clearAt(tc))
    piers.push(tc)
  }
  let drew = false
  const ownTop = top - ARC.slabH
  // ── the piers
  const obox = (t0: number, t1: number, d0: number, d1: number, y0: number, y1: number, c: Rgb, cIn: Rgb, bottom = false): void => {
    out.quad([P(t0, d1, y0), P(t1, d1, y0), P(t1, d1, y1), P(t0, d1, y1)], N(0, 1, 0), UV, c, FIXED)
    out.quad([P(t0, d0, y0), P(t1, d0, y0), P(t1, d0, y1), P(t0, d0, y1)], N(0, -1, 0), UV, cIn, FIXED)
    out.quad([P(t0, d0, y0), P(t0, d1, y0), P(t0, d1, y1), P(t0, d0, y1)], N(-1, 0, 0), UV, c, FIXED)
    out.quad([P(t1, d0, y0), P(t1, d1, y0), P(t1, d1, y1), P(t1, d0, y1)], N(1, 0, 0), UV, c, FIXED)
    out.quad([P(t0, d0, y1), P(t1, d0, y1), P(t1, d1, y1), P(t0, d1, y1)], [0, 1, 0], UV, c, FIXED)
    if (bottom) out.quad([P(t0, d0, y0), P(t1, d0, y0), P(t1, d1, y0), P(t0, d1, y0)], [0, -1, 0], UV, under, FIXED)
  }
  for (const tc of piers) {
    const p = XZ(tc, -D / 2)
    if (!mine(p.x, p.z) || notDrawn.has(tc)) continue
    drew = true
    ARCADE_STATS.piers++
    const g = terrain.heightAt(p.x, p.z) - 0.3
    const o = ARC.plinthOut, c = ARC.capOut
    obox(tc - W / 2 - o, tc + W / 2 + o, -D - o, o, g, g + 0.3 + ARC.plinthH, stone, inner)
    obox(tc - W / 2, tc + W / 2, -D, 0, g + 0.3 + ARC.plinthH, impost - ARC.capH, stone, inner)
    obox(tc - W / 2 - c, tc + W / 2 + c, -D - c, c, impost - ARC.capH, impost, stone, inner, true)
    // the wall over the pier, both faces, up to the slab (outside) and the soffit (inside)
    out.quad([P(tc - W / 2, 0, impost), P(tc + W / 2, 0, impost), P(tc + W / 2, 0, ownTop), P(tc - W / 2, 0, ownTop)], N(0, 1, 0), UV, stone, FIXED)
    out.quad([P(tc - W / 2, -D, impost), P(tc + W / 2, -D, impost), P(tc + W / 2, -D, top), P(tc - W / 2, -D, top)], N(0, -1, 0), UV, inner, FIXED)
  }
  // ── the openings between piers: arch, spandrel, lantern
  for (let k = 1; k < piers.length; k++) {
    const tL = piers[k - 1] + W / 2, tR = piers[k] - W / 2
    const hs = (tR - tL) / 2, tm = (tL + tR) / 2
    if (hs < 0.3) continue
    const mid = XZ(tm, -D / 2)
    if (!mine(mid.x, mid.z)) continue
    drew = true
    const rise = Math.min(hs * ARC.rise, rise0)
    const R = (hs * hs + rise * rise) / (2 * rise)
    const cy = impost + rise - R
    const th = Math.asin(Math.min(1, hs / R))
    const pts: [number, number, number, number][] = []      // t, y, sin, cos
    for (let i = 0; i <= ARC.archSeg; i++) {
      const ph = -th + (2 * th * i) / ARC.archSeg
      pts.push([tm + R * Math.sin(ph), cy + R * Math.cos(ph), Math.sin(ph), Math.cos(ph)])
    }
    pts[0][0] = tL; pts[0][1] = impost
    pts[ARC.archSeg][0] = tR; pts[ARC.archSeg][1] = impost
    for (let i = 0; i < ARC.archSeg; i++) {
      const [t0, y0, s0, c0] = pts[i], [t1, y1, s1, c1] = pts[i + 1]
      // the spandrel strips over the arch, outside up to the slab, inside up to the soffit
      out.quad([P(t0, 0, y0), P(t1, 0, y1), P(t1, 0, ownTop), P(t0, 0, ownTop)], N(0, 1, 0), UV, stone, FIXED)
      out.quad([P(t0, -D, y0), P(t1, -D, y1), P(t1, -D, top), P(t0, -D, top)], N(0, -1, 0), UV, inner, FIXED)
      // the arch's underside, facing its centre
      const sm = (s0 + s1) / 2, cm = (c0 + c1) / 2
      out.quad([P(t0, 0, y0), P(t1, 0, y1), P(t1, -D, y1), P(t0, -D, y0)], N(-sm, 0, -cm), UV, under, FIXED)
    }
    // the lantern on its rod from the crown, in the middle of the arch's thickness
    const lc = XZ(tm, -D / 2)
    const yTop = impost + rise - ARC.rod
    const yBase = yTop - LN_H * ARC.lantern
    tube(out, [[lc.x, impost + rise + 0.02, lc.z], [lc.x, yTop - 0.02, lc.z]], 0.018, 3, ARC.iron)
    lanternParis(out, lc.x, yBase, lc.z, ARC.lantern, false)
    lights.push({ x: lc.x, z: lc.z, h: yBase + 0.35 * ARC.lantern - terrain.heightAt(lc.x, lc.z), r: 3.2 })
    ARCADE_STATS.lanterns++
  }
  // ── the balcony slab, its consoles and railing, along the whole wall, in pieces each tile owns by its middle
  const pieces = Math.max(1, Math.ceil(len / 4))
  for (let k = 0; k < pieces; k++) {
    const t0 = (len * k) / pieces, t1 = (len * (k + 1)) / pieces
    const mid = XZ((t0 + t1) / 2, 0)
    if (!mine(mid.x, mid.z)) continue
    drew = true
    // (the wall's own face under the slab, between the piers' tops, is the spandrel; past the end piers it is closed here)
    obox(t0, t1, 0, ARC.slabOut, ownTop, top, stone, stone, true)
    for (let t = t0 + ARC.consoleStep / 2; t < t1; t += ARC.consoleStep) {
      // an S-console: a deep block under the slab over a shallower one (the scroll, read from the street)
      const w = ARC.consoleW / 2
      obox(t - w, t + w, 0, ARC.consoleOut, ownTop - ARC.consoleH * 0.45, ownTop, stone, stone, true)
      obox(t - w, t + w, 0, ARC.consoleOut * 0.45, ownTop - ARC.consoleH, ownTop - ARC.consoleH * 0.45, stone, stone, true)
    }
    // the railing: top and bottom rails, and bars between
    const dR = ARC.slabOut - ARC.railIn, rt = ARC.railT / 2
    obox(t0, t1, dR - rt, dR + rt, top + ARC.railH - ARC.railT, top + ARC.railH, ARC.iron, ARC.iron)
    obox(t0, t1, dR - rt, dR + rt, top + 0.06, top + 0.06 + ARC.railT, ARC.iron, ARC.iron)
    for (let t = t0 + ARC.railStep / 2; t < t1; t += ARC.railStep) {
      const w = ARC.barW / 2
      out.quad([P(t - w, dR, top), P(t + w, dR, top), P(t + w, dR, top + ARC.railH), P(t - w, dR, top + ARC.railH)], N(0, 1, 0), UV, ARC.iron, FIXED)
      out.quad([P(t - w, dR, top), P(t + w, dR, top), P(t + w, dR, top + ARC.railH), P(t - w, dR, top + ARC.railH)], N(0, -1, 0), UV, ARC.iron, FIXED)
    }
  }
  return drew
}

/** the arcades as a per-tile layer (render/city.ts `TileLayer`) */
export function arcadesLayer(scene: Scene, terrain: Terrain, regionId: string): TileLayer {
  ;(globalThis as { __arcades?: unknown }).__arcades = ARCADE_STATS
  return {
    name: 'arcades',
    build(near, rect) {
      return buildArcades(scene, near.around, terrain, regionId, rect, `arcades:${near.key}`)
    },
  }
}
