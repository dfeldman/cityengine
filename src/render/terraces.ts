/**
 * Café terraces: the small round tables and woven chairs set out on the pavement in front of every Paris café
 * and bistro, all facing the street. After the awnings above them they are the most Parisian thing a street
 * has, and nothing else says "somebody lives here" so cheaply.
 *
 * One terrace per café or restaurant OSM names (`kind: 'food'`), on the front of the building it is in, as
 * deep as the pavement allows — one row of tables where it is 2.5 m, two where it is 4 m or more — and never
 * nearer the kerb than a metre and a half, so the pavement stays walkable. A region turns them on
 * (`furniture.terraces`); the chairs are the café-rattan weave of Paris, in the café's own colours.
 */
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { Vector3 } from '@babylonjs/core/Maths/math.vector'
import { VertexBuffer } from '@babylonjs/core/Buffers/buffer'
import type { Scene } from '@babylonjs/core/scene'
import { MeshBuilder } from './buildings.ts'
import { box, prism } from './models.ts'
import { boxwoodPot, cafeBoard, jardiniere } from './paris/furniture.ts'
import { cartoonMaterial } from './cartoon-material.ts'
import { pavementDepth, streetIndex } from '../city/frontage.ts'
import { unpackPoints, type CityPackage, type PackedBuilding } from '../city/package.ts'
import type { Terrain } from '../city/terrain.ts'
import type { TileLayer } from './city.ts'
import type { CafeDiners, Seat } from './cafe-diners.ts'

type Rgb = [number, number, number]
const FIXED = 0
// mostly pale marble tops; the weave mostly natural rattan, some in a café's colour
const TOP: Rgb[] = [[0.82, 0.81, 0.77], [0.82, 0.81, 0.77], [0.2, 0.2, 0.22]]
/*
 * The woven chairs of a Paris terrace come in every colour and pattern (user, BUGS.md #11): a café picks a
 * pair — the weave and the pattern woven into it — from these, so neighbouring terraces rarely match.
 */
const WEAVE: Rgb[] = [[0.5, 0.36, 0.2], [0.44, 0.3, 0.17], [0.16, 0.24, 0.36], [0.4, 0.12, 0.1], [0.16, 0.28, 0.2],
  [0.82, 0.78, 0.68], [0.12, 0.12, 0.13], [0.62, 0.16, 0.14], [0.2, 0.36, 0.52], [0.78, 0.62, 0.22], [0.3, 0.45, 0.3],
  [0.55, 0.2, 0.35], [0.9, 0.88, 0.84]]

/** the share of tables with somebody at them, and of a taken table's chairs that are sat in */
const OCCUPANCY = 0.5
/**
 * The ground a terrace stands on is whatever is DRAWN there (owner, 2026-11-28: "the chairs are floating"): the pavement
 * is laid as a strip between its street's points, a plaza or a carriageway can sit a little higher, so terrain + kerb was
 * up to 0.2 m off either way. The highest of these meshes' triangles (not the cars, not an arcade overhead) between
 * GROUND_DOWN below the kerb and GROUND_PROBE above it is the ground; where nothing answers, the kerb height stands.
 *
 * A pick per table cost 6 ms (the tile's whole pavement scanned each time), so instead the triangles round the tile's
 * cafés are bucketed into GROUND_CELL-metre cells once per build, and a table looks only at its own cell's few.
 */
const GROUND_MESHES = ['corridor:', 'road:', 'areas:', 'landmark:', 'walks:', 'plaza']
const GROUND_PROBE = 1.2
const GROUND_DOWN = 0.4
const GROUND_CELL = 2
/** how far round a café its ground is gathered (the terrace, its pots and its board) */
const GROUND_PAD = 20
let groundMs = 0
let groundPicks = 0
let groundBuilds = 0
let groundMax = 0
let groundTris = 0
/** for `window.__terraceGround`: how much time the ground picks have taken */
export const terraceGroundStats = (): { picks: number; ms: number; builds: number; maxMs: number; tris: number } =>
  ({ picks: groundPicks, ms: Math.round(groundMs), builds: groundBuilds, maxMs: Math.round(groundMax), tris: groundTris })

/** the chair seat's centre height */
const SEAT_Y = 0.49
const CHAIR_TAKEN = 0.85
/** white china, a glass of red, a café crème, a plate's food */
const CHINA: Rgb = [0.94, 0.94, 0.92]
const WINE: Rgb = [0.42, 0.06, 0.1]
const BEER: Rgb = [0.86, 0.62, 0.18]
const COFFEE: Rgb = [0.3, 0.18, 0.1]
const FOOD: Rgb[] = [[0.72, 0.5, 0.22], [0.36, 0.55, 0.22], [0.62, 0.28, 0.18], [0.85, 0.72, 0.4]]

/** What is on the table in front of a diner, at the origin on a table top 0.735 m up: a cup, a glass or a plate. */
function dish(out: MeshBuilder, h: number): void {
  const y = 0.735
  if (h < 0.35) {
    // a café crème on its saucer
    prism(out, 0, 0, y, y + 0.008, 0.07, 10, CHINA)
    prism(out, 0, 0, y + 0.008, y + 0.07, 0.04, 8, CHINA)
    prism(out, 0, 0, y + 0.07, y + 0.072, 0.034, 8, COFFEE)
  } else if (h < 0.6) {
    // a glass: wine or a demi
    const beer = h > 0.5
    prism(out, 0, 0, y, y + 0.01, 0.03, 6, CHINA)
    prism(out, 0, 0, y + 0.01, y + (beer ? 0.02 : 0.08), 0.006, 4, CHINA)
    prism(out, 0, 0, y + (beer ? 0.02 : 0.08), y + (beer ? 0.15 : 0.13), beer ? 0.035 : 0.03, 8, beer ? BEER : WINE)
  } else {
    // a plate with something on it, and a glass beside
    prism(out, 0, 0, y, y + 0.012, 0.12, 12, CHINA)
    prism(out, 0.01, -0.01, y + 0.012, y + 0.04, 0.07, 7, FOOD[Math.floor(h * 97) % FOOD.length])
    prism(out, 0.13, 0.06, y, y + 0.1, 0.028, 8, h > 0.8 ? WINE : CHINA)
  }
}

/** A bistro table: a round top on a single column and a cast foot. At the origin, 0.74 m high. */
function table(out: MeshBuilder, top: Rgb): void {
  const iron: Rgb = [0.12, 0.12, 0.13]
  prism(out, 0, 0, 0, 0.04, 0.24, 6, iron)
  prism(out, 0, 0, 0.04, 0.71, 0.03, 4, iron)
  // small and round, always: a 60 cm top
  prism(out, 0, 0, 0.71, 0.735, 0.3, 14, top)
}

/**
 * A woven bistro chair facing +z: four thin legs, a thin seat, a lower back on two uprights. The legs were
 * two crossed slabs as wide as the seat, which from a bike read as a solid block (BUGS.md #11).
 */
function chair(out: MeshBuilder, weave: Rgb, pattern: Rgb): void {
  const frame: Rgb = [weave[0] * 0.5, weave[1] * 0.5, weave[2] * 0.5]
  // the seat in the weave with a band of the pattern across it, the back striped the same way
  // the seat 49 cm up (a bistro chair's 46 was lower than the kit's sitting pose: café-diners.ts)
  const sy = SEAT_Y
  for (const [lx, lz] of [[-0.17, -0.17], [0.17, -0.17], [-0.17, 0.17], [0.17, 0.17]]) box(out, lx, (sy - 0.02) / 2, lz, 0.016, (sy - 0.02) / 2, 0.016, frame, FIXED)
  box(out, 0, sy, 0, 0.2, 0.02, 0.2, weave, FIXED)
  box(out, 0, sy + 0.022, 0, 0.2, 0.004, 0.05, pattern, FIXED)
  for (const lx of [-0.17, 0.17]) box(out, lx, sy + 0.205, -0.18, 0.016, 0.2, 0.016, frame, FIXED)
  box(out, 0, sy + 0.295, -0.19, 0.19, 0.08, 0.012, weave, FIXED)
  box(out, 0, sy + 0.185, -0.19, 0.19, 0.03, 0.014, pattern, FIXED)
}

/** A copy of `part` turned by `h` and moved to (x, y, z). */
function stamp(out: MeshBuilder, part: MeshBuilder, x: number, y: number, z: number, h: number): void {
  const c = Math.cos(h)
  const s = Math.sin(h)
  const base = out.positions.length / 3
  for (let i = 0; i < part.positions.length; i += 3) {
    const px = part.positions[i]
    const pz = part.positions[i + 2]
    out.positions.push(x + px * c + pz * s, y + part.positions[i + 1], z - px * s + pz * c)
    const nx = part.normals[i]
    const nz = part.normals[i + 2]
    out.normals.push(nx * c + nz * s, part.normals[i + 1], -nx * s + nz * c)
  }
  out.uvs.push(...part.uvs)
  out.colors.push(...part.colors)
  for (const idx of part.indices) out.indices.push(base + idx)
}

/**
 * The drawn ground round some points: (x, z) → the highest ground-mesh triangle there near the kerb height, or the kerb
 * height. Built on its first call, from the meshes already in the scene.
 */
function groundSampler(scene: Scene, terrain: Terrain, around: { x: number; z: number }[]): (x: number, z: number) => number {
  let cells: Map<number, number[]> | null = null
  const cellKey = (gx: number, gz: number): number => (gx + 32768) * 65536 + (gz + 32768)
  const build = (): Map<number, number[]> => {
    const t0 = performance.now()
    const out = new Map<number, number[]>()
    if (!around.length) return out
    let x0 = Infinity, z0 = Infinity, x1 = -Infinity, z1 = -Infinity
    for (const p of around) { x0 = Math.min(x0, p.x); z0 = Math.min(z0, p.z); x1 = Math.max(x1, p.x); z1 = Math.max(z1, p.z) }
    x0 -= GROUND_PAD; z0 -= GROUND_PAD; x1 += GROUND_PAD; z1 += GROUND_PAD
    // the GROUND_PAD cells a café is in or next to: a triangle elsewhere is not looked at
    const pads = new Set<number>()
    const padKey = (gx: number, gz: number): number => (gx + 32768) * 65536 + (gz + 32768)
    for (const p of around) {
      const gx = Math.floor(p.x / GROUND_PAD), gz = Math.floor(p.z / GROUND_PAD)
      for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) pads.add(padKey(gx + dx, gz + dz))
    }
    const v = new Vector3()
    for (const m of scene.meshes) {
      if (!m.isEnabled() || !GROUND_MESHES.some((p) => m.name.startsWith(p))) continue
      const bb = m.getBoundingInfo().boundingBox
      if (bb.maximumWorld.x < x0 || bb.minimumWorld.x > x1 || bb.maximumWorld.z < z0 || bb.minimumWorld.z > z1) continue
      if (!around.some((p) => p.x > bb.minimumWorld.x - GROUND_PAD && p.x < bb.maximumWorld.x + GROUND_PAD && p.z > bb.minimumWorld.z - GROUND_PAD && p.z < bb.maximumWorld.z + GROUND_PAD)) continue
      const pos = m.getVerticesData(VertexBuffer.PositionKind)
      const idx = m.getIndices()
      if (!pos || !idx) continue
      const w = m.computeWorldMatrix(true)
      const ident = w.isIdentity()
      // a moved mesh (a landmark): its triangles filtered in its own frame against the region's box, and only those kept moved
      let lx0 = -Infinity, lx1 = Infinity, lz0 = -Infinity, lz1 = Infinity
      const tri9 = new Float32Array(9)
      if (!ident) {
        const inv = w.clone().invert()
        lx0 = lz0 = Infinity; lx1 = lz1 = -Infinity
        for (const [cx, cz] of [[x0, z0], [x1, z0], [x0, z1], [x1, z1]]) {
          for (const cy of [bb.minimumWorld.y, bb.maximumWorld.y]) {
            Vector3.TransformCoordinatesFromFloatsToRef(cx, cy, cz, inv, v)
            lx0 = Math.min(lx0, v.x); lx1 = Math.max(lx1, v.x); lz0 = Math.min(lz0, v.z); lz1 = Math.max(lz1, v.z)
          }
        }
      }
      groundTris += idx.length / 3
      for (let t = 0; t + 2 < idx.length; t += 3) {
        let a = idx[t] * 3, b = idx[t + 1] * 3, c = idx[t + 2] * 3
        let world: ArrayLike<number> = pos
        if (!ident) {
          if (Math.max(pos[a], pos[b], pos[c]) < lx0 || Math.min(pos[a], pos[b], pos[c]) > lx1 ||
              Math.max(pos[a + 2], pos[b + 2], pos[c + 2]) < lz0 || Math.min(pos[a + 2], pos[b + 2], pos[c + 2]) > lz1) continue
          for (const [j, src] of [[0, a], [3, b], [6, c]]) {
            Vector3.TransformCoordinatesFromFloatsToRef(pos[src], pos[src + 1], pos[src + 2], w, v)
            tri9[j] = v.x; tri9[j + 1] = v.y; tri9[j + 2] = v.z
          }
          world = tri9
          a = 0; b = 3; c = 6
        }
        const tx0 = Math.min(world[a], world[b], world[c]), tx1 = Math.max(world[a], world[b], world[c])
        const tz0 = Math.min(world[a + 2], world[b + 2], world[c + 2]), tz1 = Math.max(world[a + 2], world[b + 2], world[c + 2])
        if (tx1 < x0 || tx0 > x1 || tz1 < z0 || tz0 > z1) continue
        if (tx1 - tx0 < GROUND_PAD && tz1 - tz0 < GROUND_PAD && !pads.has(padKey(Math.floor(tx0 / GROUND_PAD), Math.floor(tz0 / GROUND_PAD)))) continue
        const tri = [world[a], world[a + 1], world[a + 2], world[b], world[b + 1], world[b + 2], world[c], world[c + 1], world[c + 2]]
        for (let gz = Math.floor(tz0 / GROUND_CELL); gz <= Math.floor(tz1 / GROUND_CELL); gz++) {
          for (let gx = Math.floor(tx0 / GROUND_CELL); gx <= Math.floor(tx1 / GROUND_CELL); gx++) {
            if ((gx + 1) * GROUND_CELL < x0 || gx * GROUND_CELL > x1 || (gz + 1) * GROUND_CELL < z0 || gz * GROUND_CELL > z1) continue
            const k = cellKey(gx, gz)
            const list = out.get(k)
            if (list) list.push(...tri)
            else out.set(k, tri.slice())
          }
        }
      }
    }
    const dt = performance.now() - t0
    groundMs += dt
    groundBuilds++
    groundMax = Math.max(groundMax, dt)
    return out
  }
  return (x, z) => {
    const kerb = terrain.heightAt(x, z) + 0.15
    cells ??= build()
    groundPicks++
    const list = cells.get(cellKey(Math.floor(x / GROUND_CELL), Math.floor(z / GROUND_CELL)))
    if (!list) return kerb
    let best = -Infinity
    for (let i = 0; i < list.length; i += 9) {
      const ax = list[i], ay = list[i + 1], az = list[i + 2], bx = list[i + 3], by = list[i + 4], bz = list[i + 5], cx = list[i + 6], cy = list[i + 7], cz = list[i + 8]
      const d = (bz - cz) * (ax - cx) + (cx - bx) * (az - cz)
      if (Math.abs(d) < 1e-9) continue
      const l1 = ((bz - cz) * (x - cx) + (cx - bx) * (z - cz)) / d
      const l2 = ((cz - az) * (x - cx) + (ax - cx) * (z - cz)) / d
      const l3 = 1 - l1 - l2
      if (l1 < -1e-4 || l2 < -1e-4 || l3 < -1e-4) continue
      const y = l1 * ay + l2 * by + l3 * cy
      if (y > best && y < kerb + GROUND_PROBE && y > kerb - GROUND_DOWN) best = y
    }
    return best > -Infinity ? best : kerb
  }
}

/**
 * Terraces as a per-tile layer (render/city.ts `TileLayer`): the cafés IN the tile, with the buildings and
 * streets of the tile and its neighbours to find their fronts and pavements.
 */
export function terracesLayer(scene: Scene, terrain: Terrain, diners?: CafeDiners | null): TileLayer {
  return {
    name: 'terraces',
    build(near) {
      const seats: Seat[] | undefined = diners ? [] : undefined
      const m = buildTerraces(scene, { edges: near.around.edges, buildings: near.around.buildings, pois: near.tile.pois }, terrain, `terraces:${near.key}`, seats)
      if (diners && seats) diners.setTile(near.key, seats)
      return m ? [m] : []
    },
    release(key) { diners?.dropTile(key) },
  }
}

/** `seats`, when given, is filled with the chairs somebody sits in, and their tables get a cup, a glass or a plate. */
export function buildTerraces(scene: Scene, pkg: Pick<CityPackage, 'edges' | 'buildings' | 'pois'>, terrain: Terrain, name = 'terraces', seats?: Seat[]): Mesh | null {
  const streets = streetIndex(pkg.edges.filter((e) => !e.foot && !e.tunnel && (e.layer ?? 0) >= 0))
  const index = new Map<string, PackedBuilding[]>()
  for (const b of pkg.buildings) {
    if ((b.minHeight ?? 0) > 2) continue
    const r = b.ring
    const k = `${Math.floor(r[0] / 100)},${Math.floor(r[1] / 100)}`
    const list = index.get(k)
    if (list) list.push(b)
    else index.set(k, [b])
  }
  const out = new MeshBuilder()
  let n = 0
  const ground = groundSampler(scene, terrain, pkg.pois.filter((p) => p.kind === 'food'))
  for (const poi of pkg.pois) {
    if (poi.kind !== 'food') continue
    // the front of the building the café is in: the nearest street-facing wall within 14 m of the point
    let best: { x: number; z: number; nx: number; nz: number; len: number; depth: number; ux: number; uz: number } | null = null
    let bestD = 14
    const gx = Math.floor(poi.x / 100)
    const gz = Math.floor(poi.z / 100)
    for (let dz = -1; dz <= 1; dz++) {
      for (let dx = -1; dx <= 1; dx++) {
        for (const b of index.get(`${gx + dx},${gz + dz}`) ?? []) {
          const ring = unpackPoints(b.ring)
          for (let i = 0; i < ring.length; i++) {
            const a = ring[i]
            const c = ring[(i + 1) % ring.length]
            const ex = c.x - a.x
            const ez = c.z - a.z
            const len = Math.hypot(ex, ez)
            if (len < 4) continue
            const t = Math.max(0.15, Math.min(0.85, ((poi.x - a.x) * ex + (poi.z - a.z) * ez) / (len * len)))
            const px = a.x + ex * t
            const pz = a.z + ez * t
            const d = Math.hypot(poi.x - px, poi.z - pz)
            if (d >= bestD) continue
            const nx = ez / len
            const nz = -ex / len
            const depth = pavementDepth(streets, px, pz, nx, nz)
            if (depth === null) continue
            bestD = d
            best = { x: px, z: pz, nx, nz, len, depth, ux: ex / len, uz: ez / len }
          }
        }
      }
    }
    if (!best) continue
    // at least a metre and a half of pavement left between the tables and the kerb
    const usable = best.depth - 1.5
    if (usable < 1.1) continue
    const rows = usable >= 2.6 ? 2 : 1
    const along = Math.min(best.len * 0.7, 9)
    const per = Math.max(1, Math.floor(along / 1.6))
    let seed = Math.imul(Math.round(poi.x * 10) ^ Math.imul(Math.round(poi.z * 10), 0x27d4eb2d), 0x9e3779b1) >>> 0
    const rnd = (): number => ((seed = Math.imul(seed ^ (seed >>> 15), 0x2c1b3c6d) >>> 0) / 4294967296)
    const topColour = TOP[Math.floor(rnd() * TOP.length)]
    const weave = WEAVE[Math.floor(rnd() * WEAVE.length)]
    let pattern = WEAVE[Math.floor(rnd() * WEAVE.length)]
    if (pattern === weave) pattern = WEAVE[(WEAVE.indexOf(weave) + 5) % WEAVE.length]
    const t = new MeshBuilder()
    table(t, topColour)
    const ch = new MeshBuilder()
    chair(ch, weave, pattern)
    // the box balls in their pots that close a terrace's ends (owner, 2026-11-03: "plants on sidewalks"), most cafés
    const pot = new MeshBuilder()
    boxwoodPot(pot, Math.round(poi.x * 3 + poi.z * 5))
    const pots = rnd() < 0.75
    // chairs face the street (+normal): heading so that local +z is the wall's outward normal
    const face = Math.atan2(best.nx, best.nz)
    const along2 = Math.atan2(best.ux, best.uz)
    /*
     * Who sits at a table: its own hash (not `rnd`, so the furniture stays where it was), half the tables, mostly both
     * chairs; a taken chair's diner gets something on the table in front of them.
     */
    let tx = 0, tz = 0, taken = false
    const dishPart = new MeshBuilder()
    let ty = 0
    const place = (cx: number, cz: number, h: number): void => {
      // on the table's ground, following the slope from there
      const y = ty + terrain.heightAt(cx, cz) - terrain.heightAt(tx, tz)
      const yaw = h + (rnd() - 0.5) * 0.16
      stamp(out, ch, cx, y, cz, yaw)
      if (!seats || !taken) return
      const hh = (Math.sin(cx * 91.7 + cz * 47.3) * 43758.5453) % 1
      const u = Math.abs(hh)
      if (u > CHAIR_TAKEN) return
      seats.push({ x: cx, y, z: cz, yaw })
      dishPart.positions.length = dishPart.normals.length = dishPart.uvs.length = dishPart.colors.length = dishPart.indices.length = 0
      dish(dishPart, (u / CHAIR_TAKEN * 7.13) % 1)
      // on the table, a hand's reach in from its edge toward the chair
      const dx = cx - tx, dz = cz - tz, d = Math.hypot(dx, dz) || 1
      stamp(out, dishPart, tx + (dx / d) * 0.15, ty, tz + (dz / d) * 0.15, yaw)
    }
    /*
     * Tables in rows along the front (BUGS.md #11), set the Paris way — two chairs side by side between table
     * and wall, both looking out at the street, turned a little toward each other — and one in ten for a
     * conversation, a chair either side across the table. Level, and turned only a few degrees at random: a
     * larger turn read as chairs tipped over.
     */
    if (pots) {
      for (const sd of [-1, 1]) {
        const a = sd * (along / 2 + 0.45)
        const x = best.x + best.ux * a + best.nx * 0.75
        const z = best.z + best.uz * a + best.nz * 0.75
        stamp(out, pot, x, ground(x, z), z, 0)
      }
    }
    /*
     * The board on the pavement, chalked or printed (owner, 2026-11-03: "chalkboards in front of cafes"), at most cafés: past
     * one end of the terrace, its faces along the front so the passer-by reads it; and on a deep terrace, sometimes, the row
     * of planters along its outer edge that keeps the tables from the pavement.
     */
    const seedC = Math.round(poi.x * 7 + poi.z * 11)
    if (rnd() < 0.7) {
      const sd = rnd() < 0.5 ? -1 : 1
      const a = sd * (along / 2 + 1.1)
      const x = best.x + best.ux * a + best.nx * 1.2
      const z = best.z + best.uz * a + best.nz * 1.2
      const b = new MeshBuilder()
      cafeBoard(b, seedC)
      stamp(out, b, x, ground(x, z), z, Math.atan2(best.ux, best.uz) + (rnd() - 0.5) * 0.3)
    }
    const edge = 0.9 + (rows - 1) * 1.45 + 0.9
    if (rows === 2 && rnd() < 0.35 && edge < best.depth - 1.2) {
      const j = new MeshBuilder()
      jardiniere(j, seedC + 3)
      for (let a = -along / 2 + 0.7; a <= along / 2 - 0.6; a += 1.45) {
        const x = best.x + best.ux * a + best.nx * edge
        const z = best.z + best.uz * a + best.nz * edge
        stamp(out, j, x, ground(x, z), z, Math.atan2(best.ux, best.uz))
      }
    }
    for (let r = 0; r < rows; r++) {
      const off = 0.9 + r * 1.45
      for (let i = 0; i < per; i++) {
        const a = -along / 2 + (i + 0.5) * (along / per)
        const x = best.x + best.ux * a + best.nx * off
        const z = best.z + best.uz * a + best.nz * off
        tx = x
        tz = z
        ty = ground(x, z)
        stamp(out, t, x, ty, z, 0)
        taken = Math.abs((Math.sin(x * 12.9898 + z * 78.233) * 43758.5453) % 1) < OCCUPANCY
        if (rnd() < 0.9) {
          for (const sd of [-1, 1]) {
            place(x + best.ux * sd * 0.34 - best.nx * 0.46, z + best.uz * sd * 0.34 - best.nz * 0.46, face - sd * 0.26)
          }
        } else {
          // across the table, along the front, each turned a little toward the street
          for (const sd of [-1, 1]) {
            place(x + best.ux * sd * 0.5, z + best.uz * sd * 0.5, along2 + (sd > 0 ? Math.PI : 0) + sd * 0.35)
          }
        }
      }
    }
    n++
  }
  if (n === 0) return null
  const m = new Mesh(name, scene)
  out.toVertexData().applyToMesh(m)
  m.material = cartoonMaterial(scene, 'cartoonTerrace', false)
  m.renderingGroupId = 3
  m.isPickable = false
  m.freezeWorldMatrix()
  return m
}
