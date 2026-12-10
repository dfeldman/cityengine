/**
 * Statues from real models (the user's own GLBs, `public/models/<region>/`, packed by tools/glb/pack.ts).
 *
 * A GLB holds its textures and a full-resolution mesh, so it costs real memory. Each distinct file (with its `shader`)
 * is loaded ONCE into an AssetContainer, shared by every entry that uses it — Latona's 26 frogs are one frog — and each
 * entry places its own copy (a clone: the geometry and materials are the container's). The pool keeps
 * AT MOST `MAX_LOADED` distinct files in memory (24 since 2026-10-26; it began at 3, user 2026-09-22) and `MAX_PLACED`
 * copies, the nearest within each one's range; files are loaded one at a time, copies of a loaded one are placed several a
 * tick, and a copy goes only when it is well out of range or a nearer one needs its place (the file when its last copy
 * goes). The pedestals are procedural and there whenever the statue is near (PLINTH_RANGE) — cheap, and a plinth without
 * its statue for a moment reads as a plinth, not as a hole.
 *
 * Where a statue goes: its own lat/lon, standing on its pedestal and facing `bearing` (compass degrees); or
 * ATTACHED to a procedural landmark (`attach.to`), at a point in that landmark's own frame once it is placed —
 * the Génie de la Liberté on the Colonne de Juillet, the Cirque d'Hiver's two horsemen, Marianne on her
 * monument. Models face along `front`, one of their own axes (as the loader leaves them: tools/glb/preview.ts
 * shows which), and are scaled to `height` metres.
 *
 * Or an ASSETKIT MODEL (`asset`: an id in assetkit's assetkit-models-sf index, made by tools/modelpack, or assetkit-models-paris,
 * made by tools/img2glb — guided pieces for procedural monuments): the
 * model's own facts — real size, front axis, waterline — come from the index (assets.ts `modelInfo`), so the entry only
 * says where it goes. It has one file per LOD (`models/sf/<id>.lod<N>.glb`) and the pool loads the one its distance
 * asks for (`lodRanges`, with a margin so it doesn't flicker at the boundary), swapping without a gap. A ship `float`s:
 * its waterline on the sea (a float keeps its own private copy of its file: it is clipped as it is drawn). And while it is
 * loaded, the procedural landmark it `replaces` (the cheap far stand-in, always built) is hidden.
 */
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { TransformNode } from '@babylonjs/core/Meshes/transformNode'
import { SceneLoader } from '@babylonjs/core/Loading/sceneLoader'
import type { AssetContainer, InstantiatedEntries } from '@babylonjs/core/assetContainer'
import '@babylonjs/loaders/glTF/2.0'
// KTX2 textures (assetkit's image-to-GLB models) decode with the game's own transcoder, not Babylon's CDN
import './ktx2.ts'
import type { Scene } from '@babylonjs/core/scene'
import type { Vector3 } from '@babylonjs/core/Maths/math.vector'
import { Plane } from '@babylonjs/core/Maths/math.plane'
import { MeshBuilder, capPolygonWithHoles } from './buildings.ts'
import { cartoonMaterial, surfaceTag } from './cartoon-material.ts'
import { VertexBuffer } from '@babylonjs/core/Buffers/buffer'
import type { AbstractMesh } from '@babylonjs/core/Meshes/abstractMesh'
import type { Material } from '@babylonjs/core/Materials/material'
import { PBRMetallicRoughnessMaterial } from '@babylonjs/core/Materials/PBR/pbrMetallicRoughnessMaterial'
import { Color3 } from '@babylonjs/core/Maths/math.color'
import { block, hex, shade } from './landmarks/kit.ts'
import { Projection } from '../city/geo.ts'
import type { Terrain } from '../city/terrain.ts'
import { assetRootAndFile, modelInfo } from '../assets.ts'

export interface StatueEntry {
  id: string
  name: string
  /** under `models/`, e.g. "paris/henri-iv.glb" (an `asset` names its own files) */
  model?: string
  /** an assetkit-models-sf or assetkit-models-paris model id: its files, size, front and draft come from the index */
  asset?: string
  /** which of the model's axes it faces, as loaded (an `asset` has its own) */
  front?: '+z' | '-z' | '+x' | '-x'
  /** the statue's own height in metres (its bounding box is scaled to it; over an `asset`'s own scale when given) */
  height?: number
  /** an `asset`'s LOD n is loaded within lodRanges[n] metres; beyond the last, none (the `replaces` stand-in shows) */
  lodRanges?: number[]
  /** stands on the sea: its waterline (the model's `draft`) at sea level — a ship */
  float?: boolean
  /** the procedural landmark (its manifest `name`) hidden while this is loaded */
  replaces?: string
  /** the procedural monument it deliberately stands beside (the audit's 15 m duplicate check lets the pair be) */
  beside?: string
  /** placed at a point… */
  lat?: number
  lon?: number
  /** …facing this compass bearing (degrees) */
  bearing?: number
  /** its pedestal: width across its face, depth, height (m); the statue stands on top */
  plinth?: [number, number, number]
  plinthColour?: string
  /** a tall shaft under the pedestal (or the statue), in stages from the foot up: each `h` high, its plan `base`
   *  [across, deep] tapering to `top`, with a prow (a pointed edge `prow` [at its foot, at its top] metres out of its
   *  face, towards `bearing`) — Sainte Geneviève's pier cutwater and 15 m pylon on the Pont de la Tournelle, 2026-12-06.
   *  Plinth colour. */
  pylon?: PedestalStage[]
  /** more pedestal pieces that are not stacked under the statue: each a stage (as `pylon`'s) with its foot at `at`
   *  [across, up, forward] metres in the pedestal's frame (+z is `bearing`) — Churchill's sloping slab in front of his
   *  feet, Sainte Geneviève's buttress arch, pillar and brackets (2026-12-09) */
  parts?: (PedestalStage & { at: [number, number, number] })[]
  /** a ring of bollards round the pedestal, on the ground: `across` [w, d] the ring's size, `n` [along w, along d]
   *  posts on each side counting the corners, `size` [width, height]; `chain` the height of a dark bar strung
   *  between them (Mangin's square, 2026-12-09) */
  posts?: { across: [number, number]; n: [number, number]; size: [number, number]; colour?: string; chain?: number }
  /** the pedestal's own compass bearing, when the figure on it is turned from its square (`bearing` turns both) */
  pedestalBearing?: number
  /** draw it in one of SHADERS' materials instead of its own texture: `gilt` for Versailles' gilded lead, `marble` for a
   *  white marble that Modly painted near-black from its photo (2026-12-04: Latona, the Saisons gods came back brown) */
  shader?: string
  /** stands on a deck this many metres above sea level (the landmarks' `deckAbove`): a plaza on piles, which the ground
   *  under it — the flattened sea bed — knows nothing of (Gandhi on the Ferry Plaza deck, 2026-10-18) */
  deckAbove?: number
  /** stands this many metres over the ground: on top of the structure the city draws under it from OSM (a bridge pylon,
   *  a column — the Renommées on the Pont Alexandre III's 17 m pylons, tools/img2glb-statues.ts) */
  raise?: number
  /** its foot at this world height (m), whatever the ground under it: on a bridge's pier or deck, which the terrain (the
   *  river bed) knows nothing of — Bir-Hakeim's groups and reliefs, read off the structure's probe (render/bridge-structures.ts,
   *  look-at --bridges). Tuned to the bake, like `attach.at`; over `deckAbove` and the terrain, under `raise` */
  y?: number
  /** …or on a procedural landmark: at [x, y, z] in its frame (−z is its front), facing `bearing` in that frame */
  attach?: { to: string; at: [number, number, number]; bearing: number; draped?: boolean }
  /** how far away it is loaded (m); a tall one is seen from further */
  range?: number
  /** more [lat, lon] points whose generic street figure gives way to it: a duplicate OSM node of the same work */
  clear?: [number, number][]
  note?: string
}

/** One piece of a procedural pedestal: `h` high, its plan `base` [across, deep] tapering to `top`. Optional:
 *  `prow` (a pointed front edge, metres out of the face at [foot, top]; four-sided only); `sides` (a regular n-gon
 *  with a flat to the front, [across, deep] measured across the flats: 8 for an octagonal die, 24+ for a round
 *  drum); `tilt` [across, forward] (the top's +x / +z edge this much lower than the opposite one: a sloping slab);
 *  `colour` (its own, else the plinth colour); `opening` [x0, x1, spring] (four-sided, untapered only: a round-headed
 *  arch cut through it along z, from x0 to x1 across, its springing `spring` over the foot) — 2026-12-09 */
export interface PedestalStage {
  h: number; base: [number, number]; top: [number, number]
  prow?: [number, number]; sides?: number; tilt?: [number, number]; colour?: string; opening?: [number, number, number]
  /** four-sided: each corner cut back this fraction of the side (a chamfered square: Ney's octagon, 0.21) */
  chamfer?: number
}
/** semicircle segments of a stage's `opening` */
const ARCH_SEGMENTS = 10

type Rgb3 = [number, number, number]
/** Draw a pedestal stage with its foot at y0, centred at (ox, oz) in the pedestal's frame. */
function pedestalStage(pb: MeshBuilder, g: PedestalStage, y0: number, ox: number, oz: number, stone: Rgb3, under = false): void {
  const { h, base, top: tp, prow = [0, 0], tilt = [0, 0] } = g
  const col = g.colour ? hex(g.colour) : stone
  const P = (x: number, y: number, z: number): Rgb3 => [x + ox, y, z + oz]
  if (g.opening) { archStage(pb, g, y0, P, col); return }
  const n = g.sides && g.sides >= 3 ? Math.round(g.sides) : 0
  const ring = ([w, d]: [number, number], k: number) => {
    if (!n && g.chamfer) {
      const cx = g.chamfer * w, cz = g.chamfer * d
      return [{ x: -w / 2, z: -d / 2 + cz }, { x: -w / 2, z: d / 2 - cz }, { x: -w / 2 + cx, z: d / 2 }, { x: w / 2 - cx, z: d / 2 },
        { x: w / 2, z: d / 2 - cz }, { x: w / 2, z: -d / 2 + cz }, { x: w / 2 - cx, z: -d / 2 }, { x: -w / 2 + cx, z: -d / 2 }]
    }
    if (!n) return [{ x: -w / 2, z: -d / 2 }, { x: -w / 2, z: d / 2 }, { x: 0, z: d / 2 + k }, { x: w / 2, z: d / 2 }, { x: w / 2, z: -d / 2 }]
    // (φ from +z, increasing towards +x — the order of the four-sided ring; a flat centred on +z)
    const c = 1 / Math.cos(Math.PI / n)
    return Array.from({ length: n }, (_, i) => {
      const f = -Math.PI + Math.PI / n + (2 * Math.PI * i) / n
      return { x: (w / 2) * c * Math.sin(f), z: (d / 2) * c * Math.cos(f) }
    })
  }
  const r0 = ring(base, prow[0]), r1 = ring(tp, prow[1]), m = r0.length
  // (one held up off the ground — a bracket, a pillar on a deck — is seen from below: its underside)
  if (under) for (let i = 0; i < m; i++) {
    const j = (i + 1) % m
    pb.quad([P(0, y0, 0), P(r0[i].x, y0, r0[i].z), P(r0[j].x, y0, r0[j].z), P(r0[j].x, y0, r0[j].z)], [0, -1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], shade(col, 0.8), 0)
  }
  // the top's height over a point: tilted down towards +x by tilt[0] and towards +z by tilt[1]
  const yt = (q: { x: number; z: number }) => y0 + h - tilt[0] * (q.x / (tp[0] || 1) + 0.5) - tilt[1] * (q.z / (tp[1] || 1) + 0.5)
  for (let i = 0; i < m; i++) {
    const j = (i + 1) % m, dx = r0[j].x - r0[i].x, dz = r0[j].z - r0[i].z, l = Math.hypot(dx, dz) || 1
    let nn: Rgb3 = [dz / l, 0, -dx / l]
    if (nn[0] * (r0[i].x + r0[j].x) + nn[2] * (r0[i].z + r0[j].z) < 0) nn = [-nn[0], 0, -nn[2]] // (away from the axis)
    pb.quad([P(r0[i].x, y0, r0[i].z), P(r0[j].x, y0, r0[j].z), P(r1[j].x, yt(r1[j]), r1[j].z), P(r1[i].x, yt(r1[i]), r1[i].z)],
      nn, [[0, 0], [1, 0], [1, 1], [0, 1]], col, 0)
  }
  if (!tilt[0] && !tilt[1]) {
    capPolygonWithHoles(pb, [[...r1].reverse().map((q) => ({ x: q.x + ox, z: q.z + oz }))], y0 + h, shade(col, 0.95), 0)
    return
  }
  // a tilted top: a fan of the (convex) ring about its centre
  const tn = [tilt[0] / (tp[0] || 1), 1, tilt[1] / (tp[1] || 1)], tl = Math.hypot(tn[0], tn[1], tn[2])
  const nUp: Rgb3 = [tn[0] / tl, tn[1] / tl, tn[2] / tl]
  const cx = r1.reduce((a, q) => a + q.x, 0) / m, cz = r1.reduce((a, q) => a + q.z, 0) / m
  const cy = yt({ x: cx, z: cz })
  for (let i = 0; i < m; i++) {
    const j = (i + 1) % m
    pb.quad([P(cx, cy, cz), P(r1[i].x, yt(r1[i]), r1[i].z), P(r1[j].x, yt(r1[j]), r1[j].z), P(r1[j].x, yt(r1[j]), r1[j].z)],
      nUp, [[0, 0], [1, 0], [1, 1], [0, 1]], shade(col, 0.95), 0)
  }
}

/** A box stage (its `base` plan, `tilt`ed top) with a round-headed arch through it along z, in vertical strips. */
function archStage(pb: MeshBuilder, g: PedestalStage, y0: number, P: (x: number, y: number, z: number) => Rgb3, col: Rgb3): void {
  const [w, d] = g.base, [a0, a1, spring] = g.opening!, tilt = g.tilt ?? [0, 0]
  const x0 = Math.max(-w / 2, Math.min(a0, a1)), x1 = Math.min(w / 2, Math.max(a0, a1)), r = (x1 - x0) / 2, c = (x0 + x1) / 2
  const top = (x: number) => y0 + g.h - tilt[0] * (x / w + 0.5) - tilt[1] / 2
  const arc = (x: number) => y0 + spring + Math.sqrt(Math.max(0, r * r - (x - c) * (x - c)))
  // strips: [xa, xb, bottom(x)]
  const strips: [number, number, (x: number) => number][] = []
  if (x0 > -w / 2) strips.push([-w / 2, x0, () => y0])
  for (let i = 0; i < ARCH_SEGMENTS; i++) strips.push([x0 + (2 * r * i) / ARCH_SEGMENTS, x0 + (2 * r * (i + 1)) / ARCH_SEGMENTS, arc])
  if (x1 < w / 2) strips.push([x1, w / 2, () => y0])
  const uv: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
  const zf = d / 2, zb = -d / 2
  for (const [xa, xb, bot] of strips) {
    const ba = bot(xa), bb = bot(xb), ta = top(xa), tb = top(xb)
    pb.quad([P(xa, ba, zf), P(xb, bb, zf), P(xb, tb, zf), P(xa, ta, zf)], [0, 0, 1], uv, col, 0)
    pb.quad([P(xa, ba, zb), P(xb, bb, zb), P(xb, tb, zb), P(xa, ta, zb)], [0, 0, -1], uv, col, 0)
    pb.quad([P(xa, ta, zb), P(xb, tb, zb), P(xb, tb, zf), P(xa, ta, zf)], [0, 1, 0], uv, shade(col, 0.95), 0)
    const s = (bb - ba) / (xb - xa || 1), sl = Math.hypot(s, 1)
    if (bot !== arc) continue
    pb.quad([P(xa, ba, zb), P(xb, bb, zb), P(xb, bb, zf), P(xa, ba, zf)], [s / sl, -1 / sl, 0], uv, shade(col, 0.85), 0)
  }
  // the ends, and the jambs of the opening up to its springing
  pb.quad([P(-w / 2, y0, zb), P(-w / 2, y0, zf), P(-w / 2, top(-w / 2), zf), P(-w / 2, top(-w / 2), zb)], [-1, 0, 0], uv, col, 0)
  pb.quad([P(w / 2, y0, zb), P(w / 2, y0, zf), P(w / 2, top(w / 2), zf), P(w / 2, top(w / 2), zb)], [1, 0, 0], uv, col, 0)
  if (spring > 0) {
    if (x0 > -w / 2) pb.quad([P(x0, y0, zb), P(x0, y0, zf), P(x0, y0 + spring, zf), P(x0, y0 + spring, zb)], [1, 0, 0], uv, col, 0)
    if (x1 < w / 2) pb.quad([P(x1, y0, zb), P(x1, y0, zf), P(x1, y0 + spring, zf), P(x1, y0 + spring, zb)], [-1, 0, 0], uv, col, 0)
  }
}

/** distinct model FILES in memory at once (each with its `shader`: one container each; a float's private copy counts as one).
 *  (3 for the Paris statues, owner 2026-09-22; 4 since Hyde Street Pier's four ships stand within 200 m of each other,
 *  2026-10-18 — a ship's LOD 0 is ~1 MB of file and one 1024 px texture; 24 since the Japanese Tea Garden's twenty
 *  GLBs — its pagoda, gates, tea house, ten lanterns, the stone pagoda, the tsukubai, the cranes — stand within 100 m of
 *  each other and the four nearest were all lanterns, so the pagoda showed its stand-in "unless I get extremely close"
 *  (owner, 2026-10-26). A lantern's LOD 0 is ~250 kB; the ships keep their own short ranges. 40 since the Parterre d'Eau
 *  alone took 21 distinct ~0.5 MB guided files, 2026-12-05.) */
export const MAX_LOADED = 40
/** copies placed at once: a copy shares its file's geometry and materials, so it costs a node and a draw, not memory.
 *  (Since 2026-12-04: Versailles' 26 Latona frogs, 22 marmousets… one per entry under MAX_LOADED crowded out the Parterre
 *  d'Eau 120 m away.) */
export const MAX_PLACED = 200
/** copies of already-loaded files placed per 250 ms tick (a file load stays one at a time) */
export const PLACE_PER_TICK = 8
/** pedestals are drawn within this many metres (or the statue's own range, if longer): with the ~700 img2glb statues
 *  (public/landmarks/paris-statues-img2glb.json, 2026-11) a few hundred stone blocks across the city were draw calls
 *  from everywhere */
export const PLINTH_RANGE = 350

interface Placement { x: number; y: number; z: number; rotation: number }

interface Slot {
  e: StatueEntry
  at: Placement | null
  holder: TransformNode | null
  /** the LOD in `holder` (an asset's), or 0 */
  lod: number
  /** (a float's private load) */
  loading: boolean
  failed: boolean
  /** the shared model `holder` is a copy of (its key in Statues.models); null for a float's private copy */
  key: string | null
  /** that copy's nodes, as instantiateModelsToScene made them */
  copy: InstantiatedEntries | null
  /** the shared model it waits for (holding a reference on it, so it isn't let go before the copy is placed) */
  pending: string | null
  /** its procedural pedestal, drawn only within PLINTH_RANGE */
  plinth?: Mesh
}

/** One model file, loaded once and shared by every slot that places a copy of it (or waits to). */
interface Model {
  key: string
  container: AssetContainer | null
  /** slots holding a copy or waiting on one */
  refs: number
  /** its bounding box at the identity, measured once on its first copy */
  bounds?: { min: Vector3; max: Vector3 }
}
/**
 * An UNTEXTURED model's metal (assetkit `extra.model.material`, assetmgr's SHADER_PRESETS): most AI statues are bare
 * geometry, and a bronze texture would only say "bronze". One shared material per shader, kept with the scene, never
 * disposed with a model. Real outdoor bronze and verdigris are nearly black (owner, 2026-10-18: "both close to black … they
 * should be closer"): dark, with a little sheen so the form still reads.
 */
/**
 * PBR, as the trees and the GLB statues are lit (render/vegetation.ts `foliageLights`): a StandardMaterial under those
 * lights came out three times too bright — a dark bronze shone orange (owner, 2026-10-18: "too light").
 */
const SHADERS: Record<string, { colour: [number, number, number]; metallic: number; roughness: number }> = {
  bronze: { colour: [0.2, 0.14, 0.09], metallic: 0.85, roughness: 0.5 },
  copper: { colour: [0.6, 0.38, 0.28], metallic: 0.9, roughness: 0.4 },
  copperoxide: { colour: [0.09, 0.16, 0.13], metallic: 0.2, roughness: 0.75 },
  marble: { colour: [0.78, 0.76, 0.72], metallic: 0, roughness: 0.35 },
  plaster: { colour: [0.75, 0.73, 0.68], metallic: 0, roughness: 0.9 },
  concrete: { colour: [0.5, 0.49, 0.46], metallic: 0, roughness: 0.95 },
  whitestone: { colour: [0.75, 0.73, 0.68], metallic: 0, roughness: 0.85 },
  silver: { colour: [0.7, 0.72, 0.74], metallic: 1, roughness: 0.3 },
  // gilded lead in sun (Versailles' basins): warm gold, polished but not mirror-like, so the form still reads
  gilt: { colour: [0.86, 0.64, 0.26], metallic: 0.85, roughness: 0.32 },
}
/**
 * Shaders drawn in the LANDMARK material itself (cartoon-material.ts, as stucco) rather than PBR: a sculpture cut in the same stone
 * as the building it is set in must shade like that building, and PBR under the foliage lights keeps a face in shadow at twice the
 * brightness the cartoon shading gives the wall round it (owner, 2026-12-10: the Arc de Triomphe's groups "in pure white against
 * the gray arch"). The colour is painted into the model's vertices.
 */
const CARTOON_SHADERS: Record<string, [number, number, number]> = {
  // the Arc de Triomphe's STONE (#e4dccb) a shade down, as its own reliefs come out
  limestone: [0.84, 0.81, 0.75],
}
/** Paint a loaded mesh for the landmark material: its colour and the stucco tag in the vertex colours, a uv if it has none. */
function paintCartoon(mesh: AbstractMesh, rgb: [number, number, number]): void {
  const n = mesh.getTotalVertices()
  if (!(mesh instanceof Mesh) || n <= 0) return
  const c = new Float32Array(n * 4)
  for (let i = 0; i < n; i++) c.set([rgb[0], rgb[1], rgb[2], surfaceTag('stucco')], i * 4)
  mesh.setVerticesData(VertexBuffer.ColorKind, c, false, 4)
  if (!mesh.isVerticesDataPresent(VertexBuffer.UVKind)) mesh.setVerticesData(VertexBuffer.UVKind, new Float32Array(n * 2), false, 2)
}
const shaderMats = new Map<string, PBRMetallicRoughnessMaterial>()
function shaderMaterial(scene: Scene, name: string): PBRMetallicRoughnessMaterial {
  const key = name in SHADERS ? name : 'bronze'
  let m = shaderMats.get(key)
  if (!m || m.getScene() !== scene) {
    const p = SHADERS[key]
    m = new PBRMetallicRoughnessMaterial(`statue-shader:${key}`, scene)
    m.baseColor = new Color3(...p.colour)
    m.metallic = p.metallic
    m.roughness = p.roughness
    m.doNotSerialize = true
    shaderMats.set(key, m)
  }
  return m
}

/** the margin a LOD boundary is crossed by before the other file is loaded: no flicker at the line */
const LOD_HYSTERESIS = 0.12

/** the model's facing axis turned to a compass bearing: Babylon's rotation.y θ sends +z to (sin θ, cos θ) */
function rotationFor(front: NonNullable<StatueEntry['front']>, bearing: number): number {
  const b = (bearing * Math.PI) / 180
  return front === '+z' ? b : front === '+x' ? b - Math.PI / 2 : front === '-x' ? b + Math.PI / 2 : b + Math.PI
}

export class Statues {
  private readonly scene: Scene
  private readonly base: string
  private readonly slots: Slot[]
  /** a duplicate OSM node of a placed work: its generic figure gives way too (StatueEntry.clear) */
  private readonly extraClear: { x: number; z: number }[]
  /** the procedural landmarks a model here stands in for (landmarks.ts keeps their shadows as named meshes, hidden below) */
  get replacedNames(): string[] { return this.slots.flatMap((s) => (s.e.replaces ? [s.e.replaces] : [])) }
  private readonly terrain: Terrain
  private readonly placed: () => { name: string; x: number; y?: number; z: number; rotation?: number }[]
  private last = 0

  constructor(scene: Scene, entries: StatueEntry[], origin: { lat: number; lon: number }, terrain: Terrain, base: string,
    placed: () => { name: string; x: number; y?: number; z: number; rotation?: number }[], seaLevel: number | null = null) {
    this.scene = scene
    this.base = base
    this.terrain = terrain
    this.placed = placed
    const proj = new Projection(origin)
    this.slots = entries.map((e) => ({ e, at: null, holder: null, lod: 0, loading: false, failed: false, key: null, copy: null, pending: null }))
    this.extraClear = entries.flatMap((e) => (e.clear ?? []).map(([lat, lon]) => proj.toLocal({ lat, lon }))).map((p) => ({ x: p.x, z: p.z }))
    const mat = cartoonMaterial(scene, 'cartoonLandmark', false)
    for (const s of this.slots) {
      const e = s.e
      if (e.lat === undefined || e.lon === undefined) continue
      const p = proj.toLocal({ lat: e.lat, lon: e.lon })
      const ground = (e.y ?? (seaLevel !== null && (e.float || e.deckAbove !== undefined) ? seaLevel + (e.deckAbove ?? 0) : terrain.heightAt(p.x, p.z))) + (e.raise ?? 0)
      // its pedestal: the entry's, or (an img2glb model) the one its index says it needs — `img2glb sizes`, the owner's
      // review page: the index is the one source. (modelpack's [w, d, h] in the index is not read: SF's entries say theirs.)
      const ip = e.asset ? modelInfo(e.asset)?.plinth : undefined
      // (not for one `raise`d onto a structure: that is its pedestal)
      if (!e.plinth && !e.raise && ip && !Array.isArray(ip) && ip.state === 'needed' && ip.size) {
        e.plinth = ip.size
        e.plinthColour ??= ip.colour
      }
      const py = (e.pylon ?? []).reduce((a, g) => a + g.h, 0)
      const top = py + (e.plinth ? e.plinth[2] : 0)
      // (an asset's front is its index's, read when it loads: the rotation is finished then)
      s.at = { x: p.x, y: ground + top, z: p.z, rotation: e.front ? rotationFor(e.front, e.bearing ?? 0) : (((e.bearing ?? 0) * Math.PI) / 180) }
      if (e.plinth || e.pylon || e.parts || e.posts) {
        // the pedestal: a step, the die, a cornice — turned square to the statue (local +z is `bearing`)
        const stone = hex(e.plinthColour ?? '#bdb6a8')
        const pb = new MeshBuilder()
        let y0 = 0
        for (const g of e.pylon ?? []) {
          pedestalStage(pb, g, y0, 0, 0, stone)
          y0 += g.h
        }
        for (const g of e.parts ?? []) pedestalStage(pb, g, g.at[1], g.at[0], g.at[2], stone, g.at[1] > 0.3)
        if (e.posts) {
          const { across: [pw, pd], n: [nx, nz], size: [ps, ph], chain } = e.posts
          const pc = e.posts.colour ? hex(e.posts.colour) : shade(stone, 0.8), iron: Rgb3 = [0.12, 0.12, 0.13]
          // round the ring: corner to corner, each side's posts evenly spaced
          const pts: [number, number][] = []
          const side = (ax: number, az: number, bx: number, bz: number, k: number) => {
            for (let i = 0; i < Math.max(2, k) - 1; i++) { const t = i / (Math.max(2, k) - 1); pts.push([ax + (bx - ax) * t, az + (bz - az) * t]) }
          }
          side(-pw / 2, -pd / 2, -pw / 2, pd / 2, nz); side(-pw / 2, pd / 2, pw / 2, pd / 2, nx)
          side(pw / 2, pd / 2, pw / 2, -pd / 2, nz); side(pw / 2, -pd / 2, -pw / 2, -pd / 2, nx)
          pts.forEach(([x, z], i) => {
            block(pb, x - ps / 2, x + ps / 2, z - ps / 2, z + ps / 2, 0, ph, pc)
            if (!chain) return
            const [x2, z2] = pts[(i + 1) % pts.length], t = 0.025
            block(pb, Math.min(x, x2) - t, Math.max(x, x2) + t, Math.min(z, z2) - t, Math.max(z, z2) + t, chain - t, chain + t, iron)
          })
        }
        if (e.plinth) {
          const [w, d, h] = e.plinth
          const b = py === 0 ? 0.35 : 0 // (on a pylon: no step out over its edge)
          block(pb, -w / 2 - b, w / 2 + b, -d / 2 - b, d / 2 + b, py, py + Math.min(0.4, h * 0.15), shade(stone, 0.92))
          block(pb, -w / 2, w / 2, -d / 2, d / 2, py + Math.min(0.4, h * 0.15), py + h - 0.35, stone)
          block(pb, -w / 2 - 0.18, w / 2 + 0.18, -d / 2 - 0.18, d / 2 + 0.18, py + h - 0.35, py + h, shade(stone, 0.95))
        }
        const m = new Mesh(`plinth:${e.id}`, scene)
        pb.toVertexData().applyToMesh(m)
        m.material = mat
        m.position.set(p.x, ground - 0.1, p.z)
        m.rotation.y = (((e.pedestalBearing ?? e.bearing ?? 0) * Math.PI) / 180)
        m.renderingGroupId = 3
        m.isPickable = false
        m.freezeWorldMatrix()
        m.setEnabled(false)
        s.plinth = m
      }
    }
  }

  /** world positions of the statues that have their own lat/lon, for the city to keep its generic street figures off */
  get positions(): { x: number; z: number }[] {
    return [...this.slots.filter((s) => s.at).map((s) => ({ x: s.at!.x, z: s.at!.z })), ...this.extraClear]
  }
  /** How many copies are in the scene now (for the HUD and the tests of the cap). */
  get loaded(): number { return this.slots.filter((s) => s.holder).length }

  /** distinct model files in memory (shared containers, loading or loaded, and the floats' private copies) */
  get containers(): number { return this.models.size + this.slots.filter((s) => s.holder && !s.key).length }

  /** Four times a second: resolve attachments, pick the nearest, place copies of what is loaded, load one file, let go of the far. */
  update(eye: Vector3): void {
    const now = performance.now()
    if (now - this.last < 250) return
    this.last = now
    for (const s of this.slots) {
      if (s.at || !s.e.attach) continue
      const host = this.placed().find((q) => q.name === s.e.attach!.to)
      if (!host || host.rotation === undefined) continue
      const [ax, ay, az] = s.e.attach.at
      const c = Math.cos(host.rotation)
      const sn = Math.sin(host.rotation)
      // the host's frame to the world: rotation.y θ sends local (x, z) to (x cos θ + z sin θ, −x sin θ + z cos θ)
      const wx = host.x + ax * c + az * sn, wz = host.z - ax * sn + az * c
      // (a DRAPED host — `drape: true` in its manifest, Union Square — has its heights over the ground under each point, not
      //  over its own base: the Dewey Victory stood 3 m down inside her column)
      const base = s.e.attach.draped ? this.terrain.heightAt(wx, wz) : host.y ?? this.terrain.heightAt(host.x, host.z)
      s.at = { x: wx, y: base + ay, z: wz,
        rotation: host.rotation + rotationFor(s.e.front ?? '+z', s.e.attach.bearing) }
    }
    const dist = (s: Slot): number => (s.at ? Math.hypot(s.at.x - eye.x, s.at.z - eye.z) : Infinity)
    const range = (s: Slot): number => s.e.lodRanges?.at(-1) ?? s.e.range ?? 300
    for (const s of this.slots) if (s.plinth) s.plinth.setEnabled(dist(s) < Math.max(PLINTH_RANGE, range(s)))
    const ranked = this.slots.filter((s) => s.at && !s.failed && dist(s) < range(s)).sort((a, b) => dist(a) - dist(b))
    // the nearest, as far as the caps go: a slot whose file is already among them costs a copy, not another file
    const wanted = new Set<Slot>()
    const wantKey = new Map<Slot, string>()
    const keys = new Set<string>()
    for (const s of ranked) {
      if (wanted.size >= MAX_PLACED) break
      const k = this.keyFor(s, this.lodFor(s, dist(s)))
      if (k === null || (!keys.has(k) && keys.size >= MAX_LOADED)) continue
      keys.add(k)
      wanted.add(s)
      wantKey.set(s, k)
    }
    // let go first: out of range (with a margin), or not among the nearest while one of those waits for room
    const waiting = [...wanted].some((w) => !w.holder)
    for (const s of this.slots) {
      // (a wait it no longer needs: its reference goes)
      if (s.pending !== null && (!wanted.has(s) || wantKey.get(s) !== s.pending)) this.release(s, s.pending)
      if (!s.holder) continue
      const far = dist(s) > range(s) * (1 + LOD_HYSTERESIS)
      const crowded = !wanted.has(s) && waiting && (this.containers >= MAX_LOADED || this.loaded >= MAX_PLACED)
      if (far || crowded) this.unload(s)
    }
    // the procedural stand-ins: hidden while the model is in, shown again when it goes (re-applied every tick: the
    // landmarks of a tile are rebuilt when it comes back into range). With its moving water (render/water.ts): the Yoda
    // Fountain's sheets stood on in the air round the model's pedestal
    for (const s of this.slots) {
      if (!s.e.replaces) continue
      const names = new Set([`landmark:${s.e.replaces}`, `landmark:shadow:${s.e.replaces}`, ...['pool', 'splash', 'flow'].map((k) => `water:${k}:${s.e.replaces}`)])
      for (const m of this.scene.meshes) if (names.has(m.name)) m.isVisible = !s.holder
    }
    // copies of loaded files go in at once (a few a tick); a missing file is loaded, one at a time. A loaded asset whose
    // distance now asks for another LOD waits on that file and is swapped when it is in.
    let budget = PLACE_PER_TICK
    for (const s of ranked) {
      const k = wantKey.get(s)
      if (k === undefined || s.e.float) continue
      const lod = this.lodFor(s, dist(s))
      if (s.holder && s.key === k) continue
      let m = this.models.get(k)
      if (!m) {
        // (a LOD swap may go one over the cap for a moment: its old file goes when the new copy is in)
        if (this.fileLoading || (this.containers >= MAX_LOADED && !s.holder)) continue
        m = this.loadModel(s, k, lod)
      }
      if (s.pending !== k) { m.refs++; s.pending = k }
      if (!m.container || budget <= 0) continue
      budget--
      this.place(s, m, lod)
    }
    // a float: its own private copy, as before (clipped at the waterline as it is drawn)
    if (this.fileLoading) return
    const float = ranked.find((s) => wanted.has(s) && s.e.float && (!s.holder || this.lodFor(s, dist(s)) !== s.lod))
    if (float && (float.holder || this.containers < MAX_LOADED)) void this.loadFloat(float, this.lodFor(float, dist(float)))
  }

  /** the LOD an asset's distance asks for, sticking with the one it has inside the margin */
  private lodFor(s: Slot, d: number): number {
    const r = s.e.lodRanges
    if (!s.e.asset || !r) return 0
    let want = r.findIndex((x) => d < x)
    if (want < 0) want = r.length - 1
    if (s.holder && want !== s.lod) {
      const edge = r[Math.min(want, s.lod)]
      if (Math.abs(d - edge) < edge * LOD_HYSTERESIS) return s.lod
    }
    return want
  }

  private readonly models = new Map<string, Model>()
  /** a file is on its way (shared or a float's): one at a time */
  private fileLoading = false

  /** the file a slot's LOD is, under `models/` (null, and the slot failed, for an asset the index doesn't have) */
  private fileFor(s: Slot, lod: number): string | null {
    if (!s.e.asset) return s.e.model ?? null
    const info = modelInfo(s.e.asset)
    if (!info) {
      s.failed = true
      console.warn(`statue ${s.e.name}: ${s.e.asset} is not in the asset bucket`)
      return null
    }
    return `${info.region ?? 'sf'}/${s.e.asset}.lod${Math.min(lod, info.lods.length - 1)}.glb`
  }

  /** what a slot's copy is shared by: its file and its shader (a float shares nothing: its own key) */
  private keyFor(s: Slot, lod: number): string | null {
    const file = this.fileFor(s, lod)
    if (file === null) return null
    return s.e.float ? `float:${s.e.id}` : `${file}|${s.e.shader ?? ''}`
  }

  /** the metal a model is drawn in, if not its own texture: the entry's shader, or an untextured asset's own */
  private metalFor(s: Slot): Material | null {
    if (s.e.shader && s.e.shader in CARTOON_SHADERS) return cartoonMaterial(this.scene, 'cartoonLandmark', false)
    const info = s.e.asset ? modelInfo(s.e.asset) : null
    return s.e.shader ? shaderMaterial(this.scene, s.e.shader) : info && info.material !== 'textured' ? shaderMaterial(this.scene, info.material) : null
  }

  /** Load one file into a shared container (its shader applied there, once). */
  private loadModel(s: Slot, key: string, lod: number): Model {
    const m: Model = { key, container: null, refs: 0 }
    this.models.set(key, m)
    this.fileLoading = true
    const file = this.fileFor(s, lod)!
    const metal = this.metalFor(s)
    SceneLoader.LoadAssetContainerAsync(...assetRootAndFile(`${this.base}models/`, file), this.scene).then((c) => {
      for (const mesh of c.meshes) {
        // (a copy shares its source's material — which is why the shader is part of the key. The loader's own material
        //  stays in the container and goes with it.)
        mesh.renderingGroupId = 3
        mesh.isPickable = false
        if (metal && mesh.getTotalVertices() > 0) {
          if (s.e.shader && s.e.shader in CARTOON_SHADERS) paintCartoon(mesh, CARTOON_SHADERS[s.e.shader])
          mesh.material = metal
        }
      }
      if (this.models.get(key) !== m) { c.dispose(); return }
      m.container = c
      // (everyone who wanted it has gone while it loaded)
      if (m.refs <= 0) this.dropModel(m)
    }, (err: unknown) => {
      console.warn(`statue ${s.e.name}: ${file} did not load`, err)
      for (const t of this.slots) if (t.pending === key) { t.pending = null; t.failed = true }
      if (this.models.get(key) === m) this.models.delete(key)
    }).finally(() => { this.fileLoading = false })
    return m
  }

  /** a slot's own copy of a loaded model, in its holder `statue:<id>`; a LOD swap's old copy goes once the new one is in */
  private place(s: Slot, m: Model, lod: number): void {
    const info = s.e.asset ? modelInfo(s.e.asset) : null
    // (the nodes keep the file's own names: only the holder is `statue:…`, which tools count)
    let copy: InstantiatedEntries | null = null
    const holder = new TransformNode(`statue:${s.e.id}`, this.scene)
    try {
      // CLONES sharing the container's geometry and materials, not InstancedMeshes: an instance's source here never enters
      // the scene, and Babylon (9.26) left the source's `_isActive` flag stale — every instance then deferred to a source
      // that was never drawn, so no statue appeared at all (2026-12-04, France triomphante: node, bbox, material all fine)
      copy = m.container!.instantiateModelsToScene((n) => n, false, { doNotInstantiate: true })
      for (const r of copy.rootNodes) r.parent = holder
      if (!m.bounds) {
        const { min, max } = holder.getHierarchyBoundingVectors(true)
        m.bounds = { min: min.clone(), max: max.clone() }
      }
      for (const c of holder.getChildMeshes()) { c.renderingGroupId = 3; c.isPickable = false }
      this.position(s, holder, m.bounds.min, m.bounds.max, info)
    } catch (err) {
      // (this runs in the frame loop: a copy that can't be made fails its slot once, not every tick)
      console.warn(`statue ${s.e.name}: no copy of ${m.key}`, err)
      copy?.dispose()
      holder.dispose(false, false)
      s.failed = true
      this.release(s, m.key)
      return
    }
    // the reference it waited on is now its copy's
    s.pending = null
    if (s.holder) this.unload(s)
    s.holder = holder
    s.copy = copy
    s.key = m.key
    s.lod = lod
  }

  /** place, turn and scale a holder from its contents' bounds at the identity */
  private position(s: Slot, holder: TransformNode, min: Vector3, max: Vector3, info: ReturnType<typeof modelInfo> | null): void {
    const k = info ? { x: 0, y: 1, z: 2 }[info.scale.axis] : 1
    const along = info ? [max.x - min.x, max.y - min.y, max.z - min.z][k] : max.y - min.y
    // (an entry's own height wins over its asset's: a sizing guess found wrong in game, without republishing the model)
    const scale = (s.e.height ?? info?.scale.metres ?? 3) / Math.max(0.01, along)
    const at = s.at!
    holder.scaling.setAll(scale)
    holder.rotation.y = info ? at.rotation + rotationFor(info.front, 0) : at.rotation
    // its foot on the ground (or plinth); a floating one with its waterline (`draft` up from its lowest point) on the sea
    holder.position.set(at.x, at.y - min.y * scale - (s.e.float ? info?.draft ?? 0 : 0), at.z)
  }

  /** A float's own copy of its file (ImportMesh, not shared): it is clipped at the waterline as it is drawn. */
  private async loadFloat(s: Slot, lod = 0): Promise<void> {
    const file = this.fileFor(s, lod)
    if (file === null) return
    s.loading = true
    this.fileLoading = true
    const info = s.e.asset ? modelInfo(s.e.asset) : null
    try {
      const r = await SceneLoader.ImportMeshAsync('', ...assetRootAndFile(`${this.base}models/`, file), this.scene)
      const root = r.meshes.find((m) => m.name === '__root__') ?? r.meshes[0]
      // the loader's root converts glTF's handedness; our holder places, turns and scales everything under it
      const holder = new TransformNode(`statue:${s.e.id}`, this.scene)
      root.parent = holder
      const { min, max } = root.getHierarchyBoundingVectors(true)
      this.position(s, holder, min, max, info)
      // CUT at the waterline as it is drawn: the sea is drawn in an earlier rendering group, whose depth is cleared before
      // this one, so the hull under the water would otherwise be drawn over it (2026-10-18, the Balclutha's red bottom
      // stood out of the bay). The model itself stays whole.
      const cut = new Plane(0, -1, 0, s.at!.y)
      // (an untextured one: its shared metal, in place of the loader's default grey)
      const metal = this.metalFor(s)
      for (const m of r.meshes) {
        m.renderingGroupId = 3
        m.isPickable = false
        if (metal && m.getTotalVertices() > 0) {
          m.material?.dispose()
          if (s.e.shader && s.e.shader in CARTOON_SHADERS) paintCartoon(m, CARTOON_SHADERS[s.e.shader])
          m.material = metal
        }
        if (m instanceof Mesh) {
          m.onBeforeRenderObservable.add(() => { this.scene.clipPlane = cut })
          m.onAfterRenderObservable.add(() => { this.scene.clipPlane = null })
        }
      }
      // a swap of LODs: the new one is in before the old one goes, so there is never a gap
      if (s.holder) this.unload(s)
      s.holder = holder
      s.lod = lod
    } catch (err) {
      s.failed = true
      console.warn(`statue ${s.e.name}: ${file} did not load`, err)
    } finally {
      s.loading = false
      this.fileLoading = false
    }
  }

  /** a slot lets go of its reference on a shared model; the last one out disposes it (once loaded: else on arrival) */
  private release(s: Slot, key: string): void {
    if (s.pending === key) s.pending = null
    const m = this.models.get(key)
    if (!m) return
    m.refs--
    if (m.refs <= 0 && m.container) this.dropModel(m)
  }

  private dropModel(m: Model): void {
    // (its geometry, materials and textures: the container's own; a shared metal is the scene's, never in the container)
    m.container?.dispose()
    if (this.models.get(m.key) === m) this.models.delete(m.key)
  }

  private unload(s: Slot): void {
    if (!s.holder) return
    if (s.key !== null) {
      // a shared model's copy: only its own nodes go — never the container's materials, textures or geometry
      s.copy?.dispose()
      s.holder.dispose(false, false)
      const key = s.key
      s.holder = null
      s.copy = null
      s.key = null
      this.release(s, key)
      return
    }
    // a float's private copy: meshes, their materials and textures are its own
    // (a shared metal is not this model's to dispose: let go of it first)
    for (const m of s.holder.getChildMeshes()) if (m.material && ([...shaderMats.values()].includes(m.material as PBRMetallicRoughnessMaterial) || m.material.name === 'cartoonLandmark')) m.material = null
    s.holder.dispose(false, true)
    s.holder = null
  }
}
/** The statues for a city or its region: `landmarks/<name>-statues.json`, or none — and beside it, the generated
 *  `landmarks/<name>-statues-img2glb.json` (tools/img2glb-statues.ts: assetkit's photo-made statues, placed by script). */
export async function statueManifest(base: string, city: string, region?: string): Promise<StatueEntry[]> {
  const read = async (file: string): Promise<StatueEntry[] | null> => {
    try {
      const r = await fetch(new URL(`landmarks/${file}`, base).href)
      const text = await r.text()
      // (the dev server answers a missing file with index.html)
      if (r.ok && text.trimStart().startsWith('[')) return JSON.parse(text) as StatueEntry[]
    } catch {
      // none
    }
    return null
  }
  for (const name of region ? [city, region] : [city]) {
    const own = await read(`${name}-statues.json`)
    if (own) return [...own, ...((await read(`${name}-statues-img2glb.json`)) ?? [])]
  }
  return []
}
