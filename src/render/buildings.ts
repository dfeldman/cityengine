/**
 * Footprint + facade plan → geometry.
 *
 * The plan (`src/city/facade.ts`) has already decided everything interesting; this file only has to build it,
 * and the one judgement it makes is **what gets geometry and what gets paint**. Openings are painted, because
 * a window reveal drawn in the atlas costs nothing and reads correctly at the distance a rider sees it.
 * Everything that breaks the SILHOUETTE is built:
 *
 *      cornice ────────►  a lip proud of the wall at the roofline
 *      balcony ────────►  a slab with a rail, the thing you see first on a Haussmann street
 *      string course ──►  the band that makes a ground floor read as a base
 *      slab bands ─────►  the floor edges a brutalist building leaves showing
 *
 * That split is deliberate. A city of flat extrusions with good textures still looks flat, because at a
 * grazing angle — which is how you see a street when you are on it — the only thing that says a building has
 * depth is its edge against the sky and against the building next door. Ten triangles of cornice buy more
 * than a doubling of texture resolution.
 *
 * Everything for one style is merged into one `VertexData` per tile, so a city is a handful of draw calls
 * rather than one per building. Trail Trainer learned that lesson the expensive way: a triangle budget goes
 * not on detail but on things drawn separately.
 */
import type { AfficheFace } from './affiches.ts'
import type { WaterFeature } from './water.ts'
import { VertexData } from '@babylonjs/core/Meshes/mesh.vertexData'
import earcut from 'earcut'
/** a deep (≥1 m) concrete balcony slab's thickness, m: thin ones read as a line across the front */
const BALCONY_SLAB_DEEP = 0.28
import { KIND_ATLAS, KIND_RAIL, KIND_WALL } from './facade-material.ts'
import { POSTWAR_DIM, artOf, groundArtOf, planWall, rng, type Cell, type CornerShop, type FacadePlan, type Feature } from '../city/facade.ts'
import { addRoofscape, buildRoof, buildRoofAroundCourts, insetRing, insetValid, type Roofscape } from './roofs.ts'
import type { RoofShape } from '../city/package.ts'
import type { TreeForm } from '../city/tree-forms.ts'
import type { PlacedSign } from './landmarks/signage.ts'

/** How many metres of wall one tile of the seamless wall page covers. */
export const WALL_PAGE_METRES = 2.4

export interface AtlasManifest {
  elements: Record<string, { u0: number; v0: number; u1: number; v1: number }[]>
}

/** A footprint ring in local metres, counter-clockwise, first point not repeated. */
export type Ring = { x: number; z: number }[]

/**
 * A growable set of buffers. Babylon wants flat arrays; building them by pushing is far cheaper than
 * concatenating a VertexData per building.
 */
export class MeshBuilder {
  readonly positions: number[] = []
  readonly normals: number[] = []
  readonly uvs: number[] = []
  readonly colors: number[] = []
  readonly indices: number[] = []

  /**
   * Signs the model asked for (render/landmarks/signage.ts), which are NOT geometry.
   *
   * A sign is its own mesh with its own textured, alpha-blended material, because it has to be gated by
   * distance and a landmark's geometry is one mesh that never is. So `sign()` records the request here and
   * whoever placed the model realises it: render/landmarks.ts in the city, model-showcase.ts under `?model=`.
   * Empty and untouched for everything else that builds a mesh, including the whole facade generator.
   */
  readonly signs: PlacedSign[] = []
  /** the street ads the model carries (render/affiches.ts), in its own frame; NOT geometry — one textured mesh a tile */
  readonly affiches: AfficheFace[] = []
  /**
   * The clock faces the model carries (render/landmarks/parts.ts `clockFace`), in its own frame: the centre, the
   * horizontal direction the face looks, and the dial's radius. The hands are NOT geometry — they turn with the real
   * time in the region's own time zone (render/clocks.ts), so they are raised as their own nodes when the model is
   * placed (owner, 2026-10-04: "the huge public clocks … actually show correct time … there will be public clocks
   * in every city we ever do").
   */
  readonly clocks: { x: number; y: number; z: number; nx: number; nz: number; r: number; hands?: [number, number, number] }[] = []
  /**
   * The parts of the model that TURN (render/rotors.ts): each drawn into its own builder about its hub at the origin,
   * placed at (x, y, z) in the model's frame and spun about (nx, ny, nz) at `rpm` turns a minute — a windmill's sails.
   */
  readonly rotors: { x: number; y: number; z: number; nx: number; ny?: number; nz: number; mb: MeshBuilder; rpm: number }[] = []
  /** the model's moving water — jets, sheets, pools, splashes (render/water.ts), in its own frame */
  readonly water: WaterFeature[] = []

  /**
   * A raised deck this model plants (render/plants.ts, docs/SKYPARKS.md): a ring in the model's own local
   * frame and the height its ground sits at, LOCAL to the model's own origin (before it is placed and scaled
   * into the city). A skypark's ground is not the terrain — Salesforce Park is 21 m up, on the Transit
   * Center's roof — so a builder that draws such a deck records it here, and whoever places the model
   * (render/landmarks.ts) turns it into world-space planting the same way it turns the mesh itself into a
   * placed landmark: same rotation, same translation, same scale. Empty and untouched for everything else.
   */
  // (`keepOff`: how far in from the ring's edge trees stand — 6.5 m unless a bed says; `trees`/`shrubs`: which
  // planting layers plant it, both unless false — a designed garden plants its beds, not its paths)
  /**
   * Ground the landmark PAVES at street level, in its own frame: draped on the terrain by the city's ground pass
   * (render/city.ts `paveGround`), over the grass the city's ground otherwise is. The concourse under the Transit
   * Center, which a model cannot floor itself — the terrain rises 4 m along it, and a flat floor is buried at one end.
   */
  readonly grounds: { x: number; z: number }[][] = []
  /** `spacing`: trees at this pitch, past the area density (park-planting.ts `deckRow`) — a row along a path */
  // (`form`: one tree form and its height range for the row, in place of the deck's mix of oak, cypress, olive, laurel and queen
  // palm: the Jardin des Plantes' allées are planes, and a queen palm in them would be a mistake)
  readonly decks: { ring: { x: number; z: number }[]; y: number; keepOff?: number; trees?: boolean; shrubs?: boolean; spacing?: number; form?: { form: TreeForm; h: [number, number] } }[] = []
  /**
   * Single plants from the plant library the landmark places itself, in its own frame, standing on the terrain
   * (or `dy` above it: a bed set to a road's grade rather than the raw slope) (render/plants.ts `addPlants`): Lombard Street's hydrangeas, bed by bed, where the city's lattice would scatter
   * whatever its defaults are. `species` is a library species; `h` the height wanted, metres.
   */
  readonly plants: { x: number; z: number; species: string; h: number; spin: number; dy?: number }[] = []

  /**
   * WEATHERING (facade-material.ts): per vertex, the world height of the building's foot and a 0..1 seed of the
   * building, so the shader knows how far up the wall a pixel is (grime at the base, streaks under each storey) and can
   * give each building its own slight tone. Written only by `buildBuilding`, padded with NO_FOOT for everything else.
   */
  readonly uvs2: number[] = []

  /** One quad, wound so its face points along `n`. `uv` is the four corners, in order bl, br, tr, tl. */
  quad(
    p: [number, number, number][],
    n: [number, number, number],
    uv: [number, number][],
    tint: [number, number, number],
    kind: number,
  ): void {
    const base = this.positions.length / 3
    for (let i = 0; i < 4; i++) {
      this.positions.push(p[i][0], p[i][1], p[i][2])
      this.normals.push(n[0], n[1], n[2])
      this.uvs.push(uv[i][0], uv[i][1])
      this.colors.push(tint[0], tint[1], tint[2], kind)
    }
    // Wound to face its normal, whatever order the corners came in: the drawn side is the one where
    // (p1 − p0) × (p2 − p0) points AGAINST it (see pushUpward). Every band's top — each cornice, string course
    // and balcony slab in the city — came in wound the other way, so from above the top was culled and the
    // dark soffit showed through it: a black line along every building (BUGS.md #23). A quad with no normal
    // keeps its order.
    // (scalars, not two arrays: every quad in the city passes here, and the arrays were garbage by the next line)
    const ax = p[1][0] - p[0][0], ay = p[1][1] - p[0][1], az = p[1][2] - p[0][2]
    const bx = p[2][0] - p[0][0], by = p[2][1] - p[0][1], bz = p[2][2] - p[0][2]
    const facing = (ay * bz - az * by) * n[0] + (az * bx - ax * bz) * n[1] + (ax * by - ay * bx) * n[2]
    if (facing > 0) this.indices.push(base, base + 2, base + 1, base, base + 3, base + 2)
    else this.indices.push(base, base + 1, base + 2, base, base + 2, base + 3)
  }

  get triangles(): number { return this.indices.length / 3 }

  toVertexData(): VertexData {
    // typed arrays: a quarter to a half the memory of JS number arrays while the upload is in flight
    const vd = new VertexData()
    vd.positions = new Float32Array(this.positions)
    vd.normals = new Float32Array(this.normals)
    vd.uvs = new Float32Array(this.uvs)
    vd.colors = new Float32Array(this.colors)
    if (this.uvs2.length > 0) { padFoot(this, this.positions.length / 3); vd.uvs2 = new Float32Array(this.uvs2) }
    vd.indices = this.positions.length / 3 > 65535 ? new Uint32Array(this.indices) : new Uint16Array(this.indices)
    return vd
  }
}

/** the weathering channel's "not a building": far below any foot, so the shader leaves the pixel as it was */
export const NO_FOOT = -10000
function padFoot(out: MeshBuilder, vertices: number): void {
  while (out.uvs2.length < vertices * 2) out.uvs2.push(NO_FOOT, 0)
}

const rgb = (hex: string): [number, number, number] => {
  const h = hex.replace('#', '')
  return [parseInt(h.slice(0, 2), 16) / 255, parseInt(h.slice(2, 4), 16) / 255, parseInt(h.slice(4, 6), 16) / 255]
}

/**
 * Pick which painting of an element this cell gets. The grammar hands over a 0–1 `variant`; the atlas may
 * hold one, two or three paintings of that element, and neither side should have to know the other's count.
 */
function uvFor(atlas: AtlasManifest, element: string, variant: number): { u0: number; v0: number; u1: number; v1: number } | null {
  const set = atlas.elements[element]
  if (!set || set.length === 0) return null
  return set[Math.min(set.length - 1, Math.floor(variant * set.length))]
}

/** How far the ring runs inward from the middle of edge i, along its inward normal (to the first other edge hit). */
function depthBehind(ring: { x: number; z: number }[], i: number): number {
  const a = ring[i], b = ring[(i + 1) % ring.length]
  const L = Math.hypot(b.x - a.x, b.z - a.z) || 1
  const mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2, dx = -(b.z - a.z) / L, dz = (b.x - a.x) / L   // inward, CCW ring
  let best = Infinity
  for (let j = 0; j < ring.length; j++) {
    if (j === i) continue
    const p = ring[j], q = ring[(j + 1) % ring.length]
    const ex = q.x - p.x, ez = q.z - p.z, den = dx * ez - dz * ex
    if (Math.abs(den) < 1e-9) continue
    const t = ((p.x - mx) * ez - (p.z - mz) * ex) / den, u = ((p.x - mx) * dz - (p.z - mz) * dx) / den
    if (t > 0.05 && u >= 0 && u <= 1) best = Math.min(best, t)
  }
  return best
}

/** Build one wall of a building, from corner `a` to corner `b`, at the plan's storey heights. */
function wall(
  out: MeshBuilder,
  a: { x: number; z: number },
  b: { x: number; z: number },
  plan: FacadePlan,
  atlas: AtlasManifest,
  seed: number,
  baseY: number,
  street: StreetFacing | null = null,
  /** where a passage goes through this wall: its centre `t` along it, half-width, and the arch's height */
  arches: Arch[] = [],
  /** how far the building runs back behind this wall's middle (a front gable's roof may not run further) */
  depth = Infinity,
  /** which of the building's features this wall carries (facade.ts planWall `role`; `fronts` below) */
  role: { front: boolean; face: boolean } = { front: false, face: false },
): void {
  const dx = b.x - a.x
  const dz = b.z - a.z
  const len = Math.hypot(dx, dz)
  if (len < 0.4) return
  const ux = dx / len
  const uz = dz / len
  // Outward normal for a counter-clockwise ring in a right-handed y-up frame.
  const nx = uz
  const nz = -ux

  const w = planWall(plan, len, seed, street, role)
  if (wallGround) w.cells = burySunk(w.cells, a, ux, uz, nx, nz, baseY, wallGround)
  const tint = rgb(plan.palette.wall)
  // the ground storey's own paint, where the palette gives one: its cells are the ones drawn with the style's
  // ground element (a shopfront, an arcade, a stoop, a glazed front) rather than the wall's
  const groundTint = plan.palette.ground ? rgb(plan.palette.ground) : tint
  const groundEls = new Set([`${groundArtOf(plan.style)}/${plan.ground}`, `${artOf(plan.style)}/carriage`])
  // (…and a label's ground bays, each borrowed from whichever style has the painting: facade.ts Dress.ground)
  const borrowed = plan.dress?.ground ? /\/(garage|shopfront|stoop|recessed|arcade)$/ : null
  const tintOf = (el: string): [number, number, number] => (groundEls.has(el) || borrowed?.test(el) ? groundTint : tint)
  const at = (t: number, y: number): [number, number, number] => [a.x + ux * t, baseY + y, a.z + uz * t]

  // the cells an arch passes through are left out: the opening is a real hole, and what is left of those cells
  // round the arch is filled with plain wall below
  const cut = (c: Cell): Arch | undefined => arches.find((h) => c.x1 > h.t - h.half && c.x0 < h.t + h.half && c.y0 < h.top)
  const holes = new Map<Arch, { x0: number; x1: number; y1: number }>()
  for (const c of w.cells) {
    const h = cut(c)
    if (h) {
      const got = holes.get(h) ?? { x0: Infinity, x1: -Infinity, y1: 0 }
      holes.set(h, { x0: Math.min(got.x0, c.x0), x1: Math.max(got.x1, c.x1), y1: Math.max(got.y1, c.y1) })
      continue
    }
    const uv = uvFor(atlas, c.element, c.variant)
    if (uv) {
      out.quad(
        [at(c.x0, c.y0), at(c.x1, c.y0), at(c.x1, c.y1), at(c.x0, c.y1)],
        [nx, 0, nz],
        [[uv.u0, uv.v1], [uv.u1, uv.v1], [uv.u1, uv.v0], [uv.u0, uv.v0]],
        c.tint ? rgb(c.tint) : tintOf(c.element), KIND_ATLAS,
      )
    } else {
      // No painting for this element: fall back to the seamless wall page, in metres so it tiles honestly.
      const s = WALL_PAGE_METRES
      out.quad(
        [at(c.x0, c.y0), at(c.x1, c.y0), at(c.x1, c.y1), at(c.x0, c.y1)],
        [nx, 0, nz],
        [[c.x0 / s, c.y1 / s], [c.x1 / s, c.y1 / s], [c.x1 / s, c.y0 / s], [c.x0 / s, c.y0 / s]],
        c.tint ? rgb(c.tint) : tintOf(c.element), KIND_WALL,
      )
    }
  }

  // the wall round each arch: plain wall page from the hole's edges in to the arch's curve
  const s0 = WALL_PAGE_METRES
  const wq = (p: [number, number][]): void => {
    out.quad(p.map(([t, y]) => at(t, y)) as [number, number, number][], [nx, 0, nz],
      p.map(([t, y]) => [t / s0, y / s0]) as [number, number][], tint, KIND_WALL)
  }
  for (const [h, r] of holes) {
    const l = h.t - h.half
    const rr = h.t + h.half
    const spring = h.top * 0.7
    if (l > r.x0) wq([[r.x0, 0], [l, 0], [l, r.y1], [r.x0, r.y1]])
    if (r.x1 > rr) wq([[rr, 0], [r.x1, 0], [r.x1, r.y1], [rr, r.y1]])
    const seg = 10
    for (let i = 0; i < seg; i++) {
      const a0 = Math.PI * (i / seg)
      const a1 = Math.PI * ((i + 1) / seg)
      const p0: [number, number] = [h.t - Math.cos(a0) * h.half, spring + Math.sin(a0) * h.top * 0.3]
      const p1: [number, number] = [h.t - Math.cos(a1) * h.half, spring + Math.sin(a1) * h.top * 0.3]
      wq([p0, p1, [p1[0], r.y1], [p0[0], r.y1]])
    }
  }

  for (const f of w.features) {
    // nothing that sticks out may cross the opening (a sill, a string course low enough to cut it)
    if (arches.some((h) => f.y0 < h.top && (f.x1 ?? len) > h.t - h.half && (f.x0 ?? 0) < h.t + h.half)) continue
    if (f.kind === 'bay') bay(out, f, at, ux, uz, nx, nz, plan, atlas, seed, tint)
    else if (f.kind === 'turret') turret(out, f, at, ux, uz, nx, nz, plan, atlas, seed, tint)
    else if (f.kind === 'fireEscape') fireEscape(out, f, at, nx, nz)
    else if (f.kind === 'gable') gable(out, f, at, nx, nz, len, rgb(plan.palette.trim), depth)
    else feature(out, f, a, b, ux, uz, nx, nz, len, baseY, plan)
  }
  const runs = street && arches.length === 0 ? awnings(out, w.cells, plan, seed, at, ux, uz, nx, nz, street) : []
  if (street && !street.alley && arches.length === 0) shopDoors(out, w.cells, seed, at, nx, nz)
  if (wallSink) recordWall(wallSink, a, b, len, baseY, plan, w.cells, w.features, runs, arches)
}

/*
 * WHAT A WALL WEARS, as drawn — for the shop signs (signs.ts), which have to find a free patch of the ground storey's fascia.
 * They used to plan the building again themselves, from fewer inputs than the builder had (no label style, no mansard storey,
 * no deck cap, the terrain at the sign rather than the building's foot), so a board or blade landed on a balcony, a cornice, an
 * awning or a canopy almost every time (owner, 2026-12-06). City sets `wallSink` while it draws a building; every wall reports.
 */
/** something proud of a wall: along it t0–t1 (m from its start), y0–y1 absolute, out to `d` m from the wall plane */
export interface WallObstacle { t0: number; t1: number; y0: number; y1: number; d: number; kind: string }
export interface DrawnWall {
  ax: number; az: number; bx: number; bz: number; len: number
  /** the wall's foot, absolute */
  base: number
  /** the ground storey's top, absolute; null where this wall's lowest storey is not a ground floor at street level */
  groundTop: number | null
  /** the wall's top (its eaves), absolute */
  top: number
  /** the shopfront bays along the ground storey, [t0, t1] */
  shops: [number, number][]
  obstacles: WallObstacle[]
}
let wallSink: DrawnWall[] | null = null

/**
 * BURIED STOREYS (owner, 2026-12-10: windows "in floors that are mostly underground, when a building is partially submerged due
 * to terrain"). A building stands on its lowest corner, so on a hill its uphill walls' lower storeys are in the ground. With a
 * ground sampler set (City, while it draws), a cell whose foot is more than BURY_TOL under the ground in front of it, anywhere
 * along it, is drawn as plain wall: windows, shopfronts and doors start on the first storey wholly above grade.
 */
const BURY_TOL = 0.35
/** how far out from the wall the ground is read (m): clear of the building's own flattening */
const BURY_OUT = 0.8
/** samples along a cell, at least two */
const BURY_STEP = 1.5
let wallGround: ((x: number, z: number) => number) | null = null
/** City: the terrain, while it draws its buildings; null for none (the showcase, landmarks) */
export function setWallGround(fn: ((x: number, z: number) => number) | null): void { wallGround = fn }
function burySunk(cells: Cell[], a: { x: number; z: number }, ux: number, uz: number, nx: number, nz: number, baseY: number, ground: (x: number, z: number) => number): Cell[] {
  const memo = new Map<number, number>()
  const grade = (t: number): number => {
    const k = Math.round(t * 4)
    let g = memo.get(k)
    if (g === undefined) memo.set(k, (g = ground(a.x + ux * t + nx * BURY_OUT, a.z + uz * t + nz * BURY_OUT) - baseY))
    return g
  }
  let any = false
  const out = cells.map((c) => {
    if (c.y0 > 20) return c
    const n = Math.max(2, Math.ceil((c.x1 - c.x0) / BURY_STEP) + 1)
    let top = -Infinity
    for (let i = 0; i < n; i++) top = Math.max(top, grade(c.x0 + (c.x1 - c.x0) * i / (n - 1)))
    if (c.y0 >= top - BURY_TOL) return c
    any = true
    return { ...c, element: 'buried' }
  })
  return any ? out : cells
}
/** how far over the ground storey's top a sign can reach (a hanging blade): obstacles above it are not recorded */
const SIGN_REACH = 2.5
/** City: collect the walls of the building it is about to draw into `into`, or stop (null) */
export function recordWalls(into: DrawnWall[] | null): void { wallSink = into }
function recordWall(sink: DrawnWall[], a: { x: number; z: number }, b: { x: number; z: number }, len: number, baseY: number,
                    plan: FacadePlan, cells: Cell[], features: Feature[], runs: AwningRun[], arches: Arch[]): void {
  const g = plan.storeys[0]
  const ground = g && g.kind === 'ground' && g.y0 < 0.5
  // (only what a sign can meet: nothing above the ground storey's top + SIGN_REACH, and nothing on a wall with no street-level ground storey)
  const groundTop = ground ? baseY + g.y1 : null
  if (groundTop === null) { sink.push({ ax: a.x, az: a.z, bx: b.x, bz: b.z, len, base: baseY, groundTop, top: baseY + plan.height, shops: [], obstacles: [] }); return }
  const obstacles: WallObstacle[] = []
  for (const f of features) {
    if (f.depth <= 0 || baseY + f.y0 > groundTop + SIGN_REACH) continue
    // a whole-wall band runs past both ends (feature()'s mitre)
    obstacles.push({ t0: f.x0 ?? -f.depth, t1: f.x1 ?? len + f.depth, y0: baseY + f.y0, y1: baseY + f.y1, d: f.depth, kind: f.kind })
  }
  for (const r of runs) obstacles.push({ t0: r.x0, t1: r.x1, y0: baseY + r.top - r.drop - r.valance, y1: baseY + r.top, d: r.depth, kind: 'awning' })
  for (const h of arches) obstacles.push({ t0: h.t - h.half, t1: h.t + h.half, y0: baseY, y1: baseY + h.top, d: 9, kind: 'arch' })
  const shops = cells.filter((c) => c.y0 <= 0.5 && /\/(shopfront|glazed|recessed)$/.test(c.element)).map((c) => [c.x0, c.x1] as [number, number])
  sink.push({ ax: a.x, az: a.z, bx: b.x, bz: b.z, len, base: baseY, groundTop, top: baseY + plan.height, shops, obstacles })
}

/**
 * A bay window: three small walls standing out from the facade — a front parallel to it and two cheeks at
 * 45° — each with a window from the style's own cells, and a cap on top. The one feature that needed the
 * grammar to grow (IMPROVEMENTS §2.6); it is what a San Francisco Victorian is.
 */
function bay(out: MeshBuilder, f: Feature, at: (t: number, y: number) => [number, number, number],
             ux: number, uz: number, nx: number, nz: number, plan: FacadePlan, atlas: AtlasManifest, seed: number,
             tint: [number, number, number]): void {
  const x0 = f.x0!
  const x1 = f.x1!
  const d = f.depth
  const p = (t: number, y: number, off: number): [number, number, number] => {
    const q = at(t, y)
    return [q[0] + nx * off, q[1], q[2] + nz * off]
  }
  const uv = uvFor(atlas, `${artOf(plan.style)}/window`, (seed >>> 3) % 97 / 97)
  // (a label's bays may be painted apart from the wall: red bays on a cream block)
  if (f.body) tint = rgb(f.body)
  // [t0, off0, t1, off1]: three faces at 45° (angled), a box (square), or a curve in six (rounded)
  const faces: [number, number, number, number][] = f.shape === 'square'
    ? [[x0, 0, x0, d], [x0, d, x1, d], [x1, d, x1, 0]]
    : f.shape === 'rounded'
      ? Array.from({ length: 6 }, (_, i) => {
        const a0 = Math.PI * (i / 6), a1 = Math.PI * ((i + 1) / 6)
        const c = (x0 + x1) / 2, r = (x1 - x0) / 2
        return [c - Math.cos(a0) * r, Math.sin(a0) * d, c - Math.cos(a1) * r, Math.sin(a1) * d] as [number, number, number, number]
      })
      : [[x0, 0, x0 + d, d], [x0 + d, d, x1 - d, d], [x1 - d, d, x1, 0]]
  const trim = rgb(plan.palette.trim)
  for (const [t0, o0, t1, o1] of faces) {
    // outward normal of this face: its direction along the wall turned outward
    const ex = ux * (t1 - t0) + nx * (o1 - o0)
    const ez = uz * (t1 - t0) + nz * (o1 - o0)
    const el = Math.hypot(ex, ez) || 1
    const n: [number, number, number] = [ez / el, 0, -ex / el]
    const quad: [number, number, number][] = [p(t0, f.y0, o0), p(t1, f.y0, o1), p(t1, f.y1, o1), p(t0, f.y1, o0)]
    if (uv) out.quad(quad, n, [[uv.u0, uv.v1], [uv.u1, uv.v1], [uv.u1, uv.v0], [uv.u0, uv.v0]], tint, KIND_ATLAS)
    else out.quad(quad, n, [[0, 0], [1, 0], [1, 1], [0, 1]], tint, KIND_WALL)
  }
  // the cap over it and the soffit under it, in the trim colour
  const cap = (y: number, up: boolean): void => {
    const pts: [number, number, number][] = [p(x0 - 0.05, y, 0), p(x0 + d, y, d + 0.08), p(x1 - d, y, d + 0.08), p(x1 + 0.05, y, 0)]
    out.quad(up ? pts : [...pts].reverse(), [0, up ? 1 : -1, 0], [[0, 0], [0.3, 0], [0.3, 0.1], [0, 0.1]], trim, KIND_WALL)
  }
  cap(f.y1, true)
  cap(f.y0, false)
  // a band of trim between storeys on the bay's front
  out.quad([p(x0 + d, f.y1 - 0.25, d + 0.04), p(x1 - d, f.y1 - 0.25, d + 0.04), p(x1 - d, f.y1, d + 0.04), p(x0 + d, f.y1, d + 0.04)],
    [nx, 0, nz], [[0, 0], [0.3, 0], [0.3, 0.1], [0, 0.1]], trim, KIND_WALL)
}

/**
 * A Queen Anne's corner turret (facade.ts dressVictorian): an octagon standing half out of the wall from the first floor
 * up, windowed with the style's own windows, under a steep eight-sided cap in the roof's colour.
 */
function turret(out: MeshBuilder, f: Feature, at: (t: number, y: number) => [number, number, number],
                ux: number, uz: number, nx: number, nz: number, plan: FacadePlan, atlas: AtlasManifest, seed: number,
                tint: [number, number, number]): void {
  const r = (f.x1! - f.x0!) / 2
  const c = (f.x0! + f.x1!) / 2
  const out0 = f.depth - r
  const p = (a: number, y: number, rr = r): [number, number, number] => {
    const q = at(c + Math.cos(a) * rr, y)
    const o = out0 + Math.sin(a) * rr
    return [q[0] + nx * o, q[1], q[2] + nz * o]
  }
  const uv = uvFor(atlas, `${artOf(plan.style)}/window`, (seed >>> 5) % 89 / 89)
  const roof = rgb(plan.palette.roof)
  const trim = rgb(plan.palette.trim)
  const apex: [number, number, number] = (() => { const q = at(c, f.y1 + r * 2.4); return [q[0] + nx * out0, q[1], q[2] + nz * out0] })()
  for (let i = 0; i < 8; i++) {
    const a0 = (Math.PI * 2 * i) / 8 + Math.PI / 8, a1 = (Math.PI * 2 * (i + 1)) / 8 + Math.PI / 8
    const m = (a0 + a1) / 2
    // the outward normal, in world terms: along the wall by cos, out of it by sin
    const n: [number, number, number] = [ux * Math.cos(m) + nx * Math.sin(m), 0, uz * Math.cos(m) + nz * Math.sin(m)]
    // (wound as the bay's faces are, left to right seen from outside: the angle runs the other way along the wall, and
    //  the turret drawn a0 → a1 was culled — wave 6, a Queen Anne with no turret)
    const quad: [number, number, number][] = [p(a1, f.y0), p(a0, f.y0), p(a0, f.y1), p(a1, f.y1)]
    if (uv) out.quad(quad, n, [[uv.u0, uv.v1], [uv.u1, uv.v1], [uv.u1, uv.v0], [uv.u0, uv.v0]], tint, KIND_ATLAS)
    else out.quad(quad, n, [[0, 0], [1, 0], [1, 1], [0, 1]], tint, KIND_WALL)
    // a band of trim at its top, and the cap: eight steep triangles to a point
    out.quad([p(a1, f.y1 - 0.3, r + 0.06), p(a0, f.y1 - 0.3, r + 0.06), p(a0, f.y1, r + 0.06), p(a1, f.y1, r + 0.06)], n, [[0, 0], [0.3, 0], [0.3, 0.1], [0, 0.1]], trim, KIND_WALL)
    out.quad([p(a1, f.y1, r + 0.15), p(a0, f.y1, r + 0.15), apex, apex], [n[0], 0.5, n[2]], [[0, 0], [0.3, 0], [0.3, 0.1], [0, 0.1]], roof, KIND_WALL)
  }
}

/** A fire escape storey: an iron platform, its railing, and a stair up to the platform above. */
function fireEscape(out: MeshBuilder, f: Feature, at: (t: number, y: number) => [number, number, number],
                    nx: number, nz: number): void {
  const iron: [number, number, number] = [0.12, 0.12, 0.13]
  const x0 = f.x0!
  const x1 = f.x1!
  const d = f.depth
  const p = (t: number, y: number, off: number): [number, number, number] => {
    const q = at(t, y)
    return [q[0] + nx * off, q[1], q[2] + nz * off]
  }
  const y = f.y0 + 0.05
  const flat: [number, number][] = [[0, 0], [0.1, 0], [0.1, 0.1], [0, 0.1]]
  // the platform, top and underside
  out.quad([p(x0, y, 0), p(x1, y, 0), p(x1, y, d), p(x0, y, d)].reverse(), [0, 1, 0], flat, iron, KIND_WALL)
  out.quad([p(x0, y - 0.06, 0), p(x1, y - 0.06, 0), p(x1, y - 0.06, d), p(x0, y - 0.06, d)], [0, -1, 0], flat, iron, KIND_WALL)
  // the railing: a top rail and a bottom rail on three sides, and uprights
  for (const ry of [0.95, 0.45]) {
    out.quad([p(x0, y + ry, d), p(x1, y + ry, d), p(x1, y + ry + 0.05, d), p(x0, y + ry + 0.05, d)], [nx, 0, nz], flat, iron, KIND_WALL)
    for (const t of [x0, x1]) {
      out.quad([p(t, y + ry, 0), p(t, y + ry, d), p(t, y + ry + 0.05, d), p(t, y + ry + 0.05, 0)], [0, 0, 0], flat, iron, KIND_WALL)
    }
  }
  for (let t = x0; t <= x1 + 0.01; t += 0.5) {
    out.quad([p(t - 0.02, y, d), p(t + 0.02, y, d), p(t + 0.02, y + 1.0, d), p(t - 0.02, y + 1.0, d)], [nx, 0, nz], flat, iron, KIND_WALL)
  }
  // the stair: a diagonal strip from this platform's left end to the next one's right end
  const h = f.y1 - f.y0
  const s0 = x0 + 0.2
  const s1 = x1 - 0.2
  const o = d * 0.55
  out.quad([p(s0, y, o - 0.3), p(s0, y, o + 0.3), p(s1, y + h, o + 0.3), p(s1, y + h, o - 0.3)], [0, 1, 0], flat, iron, KIND_WALL)
}

/** A gable on the street wall: a triangle above the cornice, in the wall colour, edged in the trim. */
function gable(out: MeshBuilder, f: Feature, at: (t: number, y: number) => [number, number, number],
               nx: number, nz: number, len: number, trim: [number, number, number], depth = Infinity): void {
  const off = (q: [number, number, number], o: number): [number, number, number] => [q[0] + nx * o, q[1], q[2] + nz * o]
  const apex = at(len / 2, f.y1)
  const tint = rgb(f.colour)
  const flat: [number, number][] = [[0, 0], [0.4, 0], [0.4, 0.2], [0, 0.2]]
  out.quad([off(at(0, f.y0), 0.02), off(at(len, f.y0), 0.02), off(apex, 0.02), off(apex, 0.02)], [nx, 0, nz], flat, tint, KIND_WALL)
  // the raking cornices along its two top edges
  for (const [a0, a1] of [[at(-0.15, f.y0 - 0.05), apex], [apex, at(len + 0.15, f.y0 - 0.05)]] as const) {
    out.quad([off(a0, 0.06), off(a1, 0.06), off([a1[0], a1[1] + 0.22, a1[2]], 0.06), off([a0[0], a0[1] + 0.22, a0[2]], 0.06)],
      [nx, 0, nz], flat, trim, KIND_WALL)
  }
  /*
   * …and the ROOF behind it (owner, 2026-10-02: "victorians have a facade that's one-dimensional and gabled. this looks
   * weird even from the ground"). The gable was a cut-out on the street wall with the flat roof behind: seen at any
   * angle, a triangle of card. Now two shingled slopes run back from its raking edges along a ridge, and a second gable
   * closes them at the back — a front-gabled house, as the Italianates and Stick houses are. As deep as the front is
   * wide, within 3–7 m: the street sees a roof, and it does not run out over a short lot.
   */
  // …and never past the back of the building: on a short lot it ran out over the neighbour, a roof in mid-air
  // (owner, 2026-10-16, upper Kearny: "dormer disconnected from house")
  const deep = Math.min(Math.max(3, Math.min(7, len)), Math.max(1, depth - 0.3))
  const back = (q: [number, number, number]): [number, number, number] => [q[0] - nx * deep, q[1], q[2] - nz * deep]
  const l0 = at(-0.1, f.y0 - 0.05)
  const r0 = at(len + 0.1, f.y0 - 0.05)
  const top: [number, number, number] = [apex[0], apex[1] + 0.12, apex[2]]
  const roof: [number, number, number] = [0.3, 0.29, 0.3]
  // each slope's normal: up and out to its side
  const across = [r0[0] - l0[0], 0, r0[2] - l0[2]]
  const al = Math.hypot(across[0], across[2]) || 1
  const rise = Math.max(0.1, f.y1 - f.y0)
  const run = len / 2
  const k = 1 / Math.hypot(rise, run)
  const sideN = (s: number): [number, number, number] => [(-across[0] / al) * s * rise * k, run * k, (-across[2] / al) * s * rise * k]
  out.quad([l0, top, back(top), back(l0)], sideN(1), flat, roof, KIND_WALL)
  out.quad([top, r0, back(r0), back(top)], sideN(-1), flat, roof, KIND_WALL)
  out.quad([back(at(0, f.y0)), back(at(len, f.y0)), back(apex), back(apex)], [-nx, 0, -nz], flat, tint, KIND_WALL)
}

/**
 * What a street-facing wall is on: `rate` is the share of its shop runs with an awning (the region's, lower
 * off the main streets), `main` whether it is a through street — where the awnings are deep café blinds.
 */
/** A passage through a wall (render/passages.ts draws its vault): centre along the wall, half-width, crown height. */
export interface Arch { t: number; half: number; top: number }

export interface StreetFacing {
  rate: number
  main: boolean
  /** how far the pavement in front of this wall is above the building's base (a hillside's uphill side) */
  rise?: number
  /** wall to kerb (m): an awning stops short of it, so a narrow street's blinds do not roof the road */
  pavement?: number | null
  /** the way in front is an ALLEY — a few metres between the walls: no shops, no awnings (city.ts `streetOf`) */
  alley?: boolean
  /** this wall carries part of the block's corner shop (facade.ts CornerShop; `cornerShops` below) */
  corner?: CornerShop
}

const AWNING_COLOURS: [number, number, number][] = [
  [0.62, 0.14, 0.12], [0.14, 0.34, 0.22], [0.13, 0.19, 0.36], [0.52, 0.1, 0.16], [0.66, 0.48, 0.16],
]
const CREAM: [number, number, number] = [0.92, 0.89, 0.8]
const TRICOLOUR: [number, number, number][] = [[0.16, 0.25, 0.58], [0.93, 0.92, 0.9], [0.78, 0.14, 0.17]]

/**
 * Canvas awnings — the stores bannes — over the shopfronts of a street-facing wall: a sloping cloth from
 * the wall out over the pavement, a valance off its front edge, the two triangular cheeks. The shopfront
 * bays are taken in runs of one to three, because a café's blind spans its whole front, not one window;
 * each run gets one with the street's `rate`. On a main street they are deep (up to 2.2 m, over the café
 * tables) and often striped with cream; elsewhere shallow and plain. Anchored just under the fascia board
 * where the shop's name hangs (signs.ts puts it at max(2.8, ground top − 0.85)), and never lower at the
 * front than head height.
 */
interface AwningRun { x0: number; x1: number; top: number; drop: number; valance: number; depth: number }
/**
 * SHOP DOORS (owner, 2026-12-10). The shopfront paintings are all glass, so a row of shops had no way in. Along each run of street-level
 * shopfront cells, one door every DOOR_EVERY metres (at least one a run, DOOR_RATE of the time): a frame, a leaf with a glass light
 * over a kick panel, a push bar, standing DOOR_OUT proud of the glass. Its colour from DOOR_COLOURS, by the shop.
 */
const DOOR_EVERY = 5, DOOR_RATE = 0.85, DOOR_W = 0.95, DOOR_H = 2.25, DOOR_OUT = 0.03, DOOR_FRAME = 0.07
const DOOR_COLOURS: [number, number, number][] = [[0.08, 0.08, 0.09], [0.1, 0.22, 0.16], [0.35, 0.1, 0.09], [0.32, 0.22, 0.13], [0.1, 0.14, 0.26], [0.55, 0.55, 0.53]]
const DOOR_GLASS: [number, number, number] = [0.1, 0.12, 0.14]
function shopDoors(out: MeshBuilder, cells: Cell[], seed: number, at: (t: number, y: number) => [number, number, number], nx: number, nz: number): void {
  const shop = cells.filter((c) => c.y0 <= 0.5 && c.y1 - c.y0 > DOOR_H + 0.2 && /\/(shopfront|glazed|recessed)$/.test(c.element)).sort((a, b) => a.x0 - b.x0)
  const runs: Cell[][] = []
  for (const c of shop) {
    const last = runs[runs.length - 1]
    if (last && c.x0 - last[last.length - 1].x1 < 0.1) last.push(c)
    else runs.push([c])
  }
  const r = rng(seed ^ 0x5d00a)
  const FLAT: [number, number][] = [[0.02, 0.02], [0.03, 0.02], [0.03, 0.03], [0.02, 0.03]]
  const face = (t0: number, t1: number, y0: number, y1: number, d: number, c: [number, number, number]): void => {
    const o = (p: [number, number, number]): [number, number, number] => [p[0] + nx * d, p[1], p[2] + nz * d]
    out.quad([o(at(t0, y0)), o(at(t1, y0)), o(at(t1, y1)), o(at(t0, y1))], [nx, 0, nz], FLAT, c, KIND_WALL)
  }
  for (const run of runs) {
    const len = run[run.length - 1].x1 - run[0].x0
    const n = Math.max(1, Math.round(len / DOOR_EVERY))
    for (let k = 0; k < n; k++) {
      if (r() > DOOR_RATE) continue
      // a cell in this stretch of the run, the door at its left or right edge
      const want = run[0].x0 + (k + 0.5) * len / n
      const c = run.reduce((b, x) => (Math.abs((x.x0 + x.x1) / 2 - want) < Math.abs((b.x0 + b.x1) / 2 - want) ? x : b))
      if (c.x1 - c.x0 < DOOR_W + 0.3) continue
      const t0 = r() < 0.5 ? c.x0 + 0.12 : c.x1 - 0.12 - DOOR_W, t1 = t0 + DOOR_W
      const y0 = c.y0 + 0.02, top = y0 + DOOR_H
      const col = DOOR_COLOURS[Math.floor(r() * DOOR_COLOURS.length)]
      const glass = r() < 0.75
      // the frame (sides and head), then the leaf: a kick panel, the glass or a solid panel, a rail, a push bar
      face(t0 - DOOR_FRAME, t0, y0, top + DOOR_FRAME, DOOR_OUT, col)
      face(t1, t1 + DOOR_FRAME, y0, top + DOOR_FRAME, DOOR_OUT, col)
      face(t0, t1, top, top + DOOR_FRAME, DOOR_OUT, col)
      face(t0, t1, y0, y0 + 0.4, DOOR_OUT * 0.6, col)
      face(t0, t0 + 0.09, y0 + 0.4, top, DOOR_OUT * 0.6, col)
      face(t1 - 0.09, t1, y0 + 0.4, top, DOOR_OUT * 0.6, col)
      face(t0 + 0.09, t1 - 0.09, top - 0.12, top, DOOR_OUT * 0.6, col)
      face(t0 + 0.09, t1 - 0.09, y0 + 0.4, top - 0.12, DOOR_OUT * 0.4, glass ? DOOR_GLASS : shadeRgb(col, 0.85))
      face(t0 + 0.15, t1 - 0.15, y0 + 1.0, y0 + 1.05, DOOR_OUT * 1.6, [0.6, 0.6, 0.58])
    }
  }
}

function awnings(out: MeshBuilder, cells: Cell[], plan: FacadePlan, seed: number,
                 at: (t: number, y: number) => [number, number, number],
                 ux: number, uz: number, nx: number, nz: number, street: StreetFacing): AwningRun[] {
  const drawn: AwningRun[] = []
  const ground = plan.storeys.find((s) => s.index === 0)
  if (!ground || street.rate <= 0 || street.alley) return drawn
  const fascia = Math.max(2.8, ground.y1 - 0.85)
  // no higher than 3.1 m at the wall, however tall the shop: the chase camera rides at 3.5 m and passed
  // under the cloth of a tall ground floor's blind (BUGS.md #16)
  // (…but a Paris shop's ground floor is tall, and at 3.1 m the blind crossed the middle of its window: over the window, under the board. Owner,
  //  2026-10-31: "the awning shoudl be over the window")
  const top = plan.dress?.paris ? fascia - 0.47 : Math.min(fascia - 0.47, 3.1)
  const valance = 0.25
  const off = (p: [number, number, number], d: number, dy: number): [number, number, number] =>
    [p[0] + nx * d, p[1] + dy, p[2] + nz * d]
  // a patch of the wall page small enough to read as flat canvas, not as the stone's joints
  const FLAT: [number, number][] = [[0.02, 0.02], [0.03, 0.02], [0.03, 0.03], [0.02, 0.03]]
  const shops = cells.filter((c) => c.element.endsWith('/shopfront') && c.y0 <= 0.5).sort((p, q) => p.x0 - q.x0)
  const r = rng(seed ^ 0x0a3b1e5)
  for (let i = 0; i < shops.length;) {
    // a run of adjacent shop bays
    let j = i + 1
    const want = 1 + Math.floor(r() * 3)
    while (j < shops.length && j - i < want && Math.abs(shops[j].x0 - shops[j - 1].x1) < 0.3) j++
    const run = shops.slice(i, j)
    i = j
    if (r() >= street.rate) continue
    let depth = street.main ? 1.5 + r() * 0.7 : 0.9 + r() * 0.3
    if (street.pavement != null) depth = Math.min(depth, Math.max(0.6, street.pavement - 0.3))
    // on a slope the uphill walls' shopfronts are partly buried; an awning there would lie on the pavement
    const room = top - valance - 2.3 - Math.max(0, street.rise ?? 0)
    if (room < 0.15) continue
    let drop = Math.min(depth * 0.36, room)
    if (drop < depth * 0.2) depth = drop / 0.2
    const pick = r()
    const tint: [number, number, number] = pick < 0.25 ? rgb(plan.palette.accent)
      : AWNING_COLOURS[Math.floor(r() * AWNING_COLOURS.length)]
    const stripes = street.main && r() < 0.5
    // (a Paris shop's now and then in the tricolour's three stripes, blue, white, red — owner, 2026-10-29: "the red white
    //  blue awnings are popular too")
    const tricolour = plan.style === 'haussmann' && r() < 0.07
    const x0 = run[0].x0 + 0.08
    const x1 = run[run.length - 1].x1 - 0.08
    drawn.push({ x0, x1, top, drop, valance, depth })
    const n = tricolour ? 3 : stripes ? Math.max(3, Math.round((x1 - x0) / 0.32)) : 1
    for (let k = 0; k < n; k++) {
      const a0 = x0 + ((x1 - x0) * k) / n
      const a1 = x0 + ((x1 - x0) * (k + 1)) / n
      const c = tricolour ? TRICOLOUR[Math.min(2, Math.floor((k / n) * 3))] : stripes && k % 2 === 1 ? CREAM : tint
      const wl = at(a0, top)
      const wr = at(a1, top)
      const fl = off(wl, depth, -drop)
      const fr = off(wr, depth, -drop)
      // the cloth, both faces, so it reads from the pavement below and the street beyond
      out.quad([fl, fr, wr, wl], [nx * 0.36, 0.93, nz * 0.36], FLAT, c, KIND_WALL)
      out.quad([wl, wr, fr, fl], [0, -1, 0], FLAT, [c[0] * 0.6, c[1] * 0.6, c[2] * 0.6], KIND_WALL)
      // the valance
      const vl = off(fl, 0, -valance)
      const vr = off(fr, 0, -valance)
      out.quad([vl, vr, fr, fl], [nx, 0, nz], FLAT, c, KIND_WALL)
      out.quad([fl, fr, vr, vl], [-nx, 0, -nz], FLAT, c, KIND_WALL)
    }
    // the cheeks, as degenerate quads (a triangle each), both faces
    const wl = at(x0, top)
    const wr = at(x1, top)
    const fl = off(wl, depth, -drop)
    const fr = off(wr, depth, -drop)
    out.quad([wl, fl, fl, off(wl, 0, 0)], [-ux, 0, -uz], FLAT, tint, KIND_WALL)
    out.quad([wl, off(wl, 0, 0), fl, fl], [-ux, 0, -uz], FLAT, tint, KIND_WALL)
    out.quad([fr, wr, off(wr, 0, 0), fr], [ux, 0, uz], FLAT, tint, KIND_WALL)
    out.quad([fr, fr, off(wr, 0, 0), wr], [ux, 0, uz], FLAT, tint, KIND_WALL)
  }
  return drawn
}

/**
 * The things that stick out. Each is a small box: a face proud of the wall, a soffit underneath it that
 * catches the shadow, and a top the sun lands on. The top and soffit are what make a cornice read as a
 * cornice rather than as a painted stripe.
 */
function feature(
  out: MeshBuilder,
  f: Feature,
  a: { x: number; z: number },
  _b: { x: number; z: number },
  ux: number, uz: number, nx: number, nz: number,
  len: number, baseY: number, plan: FacadePlan,
): void {
  /**
   * A band that runs the whole wall is extended past both ends by its own depth, so it MITRES at the corner.
   *
   * A cornice stands proud of the wall; where two walls meet, each one's cornice stopped exactly at the
   * corner and left a square notch the size of its own projection — a chip out of the roofline at every
   * corner of every building in the city, and very visible against the sky. Running each one a little past
   * the end lets the two overlap and close it. Features that cover only part of a wall — a sill, a balcony
   * on one bay — are left alone, because they have no neighbour to meet.
   */
  const full = f.x0 === undefined && f.x1 === undefined
  const x0 = full ? -f.depth : (f.x0 ?? 0)
  const x1 = full ? len + f.depth : (f.x1 ?? len)
  if (x1 - x0 < 0.05) return
  const d = f.depth
  const tint = rgb(f.colour)
  const s = WALL_PAGE_METRES
  // (a flat-painted feature reads one small patch of the page, too small to show the stone's joints — as the awnings do)
  const FLAT_UV: [number, number][] = [[0.02, 0.02], [0.03, 0.02], [0.03, 0.03], [0.02, 0.03]]
  const uvq: [number, number][] = f.flat ? FLAT_UV : [[0, 0], [(x1 - x0) / s, 0], [(x1 - x0) / s, d / s], [0, d / s]]

  const at = (t: number, y: number, off: number): [number, number, number] =>
    [a.x + ux * t + nx * off, baseY + y, a.z + uz * t + nz * off]

  if (f.kind === 'balcony') {
    // A balcony is a THIN slab you stand on plus an openwork rail to lean over — not a solid metre of wall.
    // Drawn as one it reads as a black stripe across the building, which is what it did on the first pass.
    const slabTop = f.y0 + (f.depth >= 1 ? BALCONY_SLAB_DEEP : 0.14)
    const railTop = f.y0 + 0.95
    const railTint = tint
    // the slab is STONE, the facade's trim — in the rail's dark iron it was a black band seen from any angle
    const slab = rgb(plan.palette.trim)
    // the slab: edge, top, soffit
    out.quad([at(x0, f.y0, d), at(x1, f.y0, d), at(x1, slabTop, d), at(x0, slabTop, d)],
      [nx, 0, nz], uvq, slab, KIND_WALL)
    out.quad([at(x0, slabTop, 0), at(x1, slabTop, 0), at(x1, slabTop, d), at(x0, slabTop, d)],
      [0, 1, 0], uvq, slab, KIND_WALL)
    out.quad([at(x0, f.y0, d), at(x1, f.y0, d), at(x1, f.y0, 0), at(x0, f.y0, 0)],
      [0, -1, 0], uvq, shadeRgb(slab, 0.8), KIND_WALL)
    // the rail, set at the slab's outer edge, with a lighter cap along the top
    out.quad([at(x0, slabTop, d), at(x1, slabTop, d), at(x1, railTop, d), at(x0, railTop, d)],
      [nx, 0, nz], f.glass ? FLAT_UV : [[x0, 0], [x1, 0], [x1, 1], [x0, 1]], railTint, f.glass ? KIND_WALL : KIND_RAIL)
    out.quad([at(x0, railTop, d - 0.05), at(x1, railTop, d - 0.05), at(x1, railTop, d), at(x0, railTop, d)],
      [0, 1, 0], uvq, rgb(plan.palette.trim), KIND_WALL)
    return
  }

  // Everything else is a band proud of the wall: a face, a top the sun lands on, and a soffit in shadow.
  out.quad([at(x0, f.y0, d), at(x1, f.y0, d), at(x1, f.y1, d), at(x0, f.y1, d)],
    [nx, 0, nz], f.flat ? FLAT_UV : [[0, 0], [(x1 - x0) / s, 0], [(x1 - x0) / s, (f.y1 - f.y0) / s], [0, (f.y1 - f.y0) / s]],
    tint, KIND_WALL)
  out.quad([at(x0, f.y1, 0), at(x1, f.y1, 0), at(x1, f.y1, d), at(x0, f.y1, d)],
    [0, 1, 0], uvq, tint, KIND_WALL)
  out.quad([at(x0, f.y0, d), at(x1, f.y0, d), at(x1, f.y0, 0), at(x0, f.y0, 0)],
    [0, -1, 0], uvq, shadeRgb(tint, f.kind === 'canopy' ? 0.7 : 1), KIND_WALL)
  /*
   * A dressed building's parts that stand free (dressWall): a pier, a bracket or a canopy is seen from along the street,
   * so it has ends; a raised parapet or a name panel stands above the roof and is seen from behind, so it has a back.
   */
  const ys = (f.y1 - f.y0) / s
  if (!full && (f.kind === 'pilaster' || f.kind === 'bracket' || f.kind === 'canopy' || f.kind === 'panel')) {
    out.quad([at(x0, f.y0, 0), at(x0, f.y0, d), at(x0, f.y1, d), at(x0, f.y1, 0)],
      [-ux, 0, -uz], [[0, 0], [d / s, 0], [d / s, ys], [0, ys]], tint, KIND_WALL)
    out.quad([at(x1, f.y0, d), at(x1, f.y0, 0), at(x1, f.y1, 0), at(x1, f.y1, d)],
      [ux, 0, uz], [[0, 0], [d / s, 0], [d / s, ys], [0, ys]], tint, KIND_WALL)
  }
  const roofline = plan.height + 0.3
  if ((f.kind === 'parapet' || f.kind === 'panel') && f.y1 > roofline) {
    const hy = (f.y1 - plan.height) / s
    out.quad([at(x1, plan.height, 0), at(x0, plan.height, 0), at(x0, f.y1, 0), at(x1, f.y1, 0)],
      [-nx, 0, -nz], [[0, 0], [(x1 - x0) / s, 0], [(x1 - x0) / s, hy], [0, hy]], shadeRgb(tint, 0.85), KIND_WALL)
  }
}

/**
 * A flat roof: the footprint, capped.
 *
 * Properly triangulated, not fanned about the centroid. A fan is only correct for a convex polygon, and city
 * blocks are anything but — an L-shaped building or a courtyard block fanned from its centre throws triangles
 * right across the block and out the other side. With relation multipolygons in the bake, which are mostly
 * courtyard blocks, that put several enormous grey slabs across the sky at roof height.
 */
/**
 * A polygon with holes, capped. The road surface of a city block is exactly this: one outline with a hole in
 * it for every block the streets go round.
 */
export function capPolygonWithHoles(out: MeshBuilder, rings: { x: number; z: number }[][], y: number,
                                    tint: [number, number, number], kind: number,
                                    uvScale = WALL_PAGE_METRES, maxEdge?: number): void {
  if (rings.length === 0 || rings[0].length < 3) return
  const flat: number[] = []
  const holes: number[] = []
  const all: { x: number; z: number }[] = []
  for (let r = 0; r < rings.length; r++) {
    if (r > 0) holes.push(all.length)
    for (const p of rings[r]) { flat.push(p.x, p.z); all.push(p) }
  }
  const tris = earcut(flat, holes)
  const base = out.positions.length / 3
  for (const p of all) {
    out.positions.push(p.x, y, p.z)
    out.normals.push(0, 1, 0)
    out.uvs.push(p.x / uvScale, p.z / uvScale)
    out.colors.push(tint[0], tint[1], tint[2], kind)
  }
  // Wound by the outer ring's own orientation. Note that the ground materials also draw with back-face
  // culling OFF, and that is not belt-and-braces: a polygon clipper's ring winding is not something worth
  // depending on, the normals here are set explicitly to point up so lighting does not care, and when the
  // winding did go the other way the entire road network and every pavement in the city became invisible
  // while remaining present, ready and in the active mesh list — which is a very expensive thing to debug.
  const indexStart = out.indices.length
  pushUpward(out, base, tris, all)
  if (maxEdge) subdivideLastTriangles(out, indexStart, y, tint, kind, uvScale, maxEdge)
}

/**
 * Earcut on a flat polygon gives the MINIMAL triangulation — a 200 m water tile becomes two triangles
 * 200 m+ on a side. That is fine far out on open water (nobody gets there, nothing occludes anything) but
 * breaks depth precision and per-vertex interpolation right at a shoreline, where the rider actually is
 * (BUGS.md #154). This is opt-in (`maxEdge` on `capPolygonWithHoles`) rather than automatic, because the
 * same function draws every park, plaza and paved area in the city, and those do not need it.
 *
 * Splits every triangle just pushed (from `base` to the end of `out.indices`) whose longest edge exceeds
 * `maxEdge`, by repeated longest-edge bisection — the standard scheme that always terminates and never
 * produces a sliver worse than its parent. The surface is flat, so this adds no silhouette detail, only
 * resolution: every new vertex is a plain interpolation of x/z (and therefore y, uv, colour) along an edge
 * that was already perfectly straight.
 */
function subdivideLastTriangles(out: MeshBuilder, indexStart: number, y: number, tint: [number, number, number],
                                kind: number, uvScale: number, maxEdge: number): void {
  const g = subdivideLastTrianglesSteps(out, indexStart, y, tint, kind, uvScale, maxEdge)
  while (!g.next().done) { /* to the end */ }
}

/** triangles `subdivideLastTrianglesSteps` lays down between pauses: a Seine tile's water and fine areas split in one step were
 *  25–50 ms of a frame (2026-12-09) */
const SUBDIVIDE_CAP_SLICE = 512

/** `subdivideLastTriangles` in steps (a tile is built across frames): the same triangles in the same order, a stack in place of the
 *  recursion (the second half pushed first, so the first is split and laid first, as the recursion did) */
export function* subdivideLastTrianglesSteps(out: MeshBuilder, indexStart: number, y: number, tint: [number, number, number],
                                             kind: number, uvScale: number, maxEdge: number): Generator<void, void, void> {
  type Q = { x: number; z: number }
  const oldIndices = out.indices.splice(indexStart, out.indices.length - indexStart)
  const get = (i: number): Q => ({ x: out.positions[i * 3], z: out.positions[i * 3 + 2] })
  const stack: [Q, Q, Q, number][] = []
  let n = 0
  for (let i = 0; i < oldIndices.length; i += 3) {
    stack.push([get(oldIndices[i]), get(oldIndices[i + 1]), get(oldIndices[i + 2]), 0])
    while (stack.length) {
      const [a, b, c, depth] = stack.pop()!
      const dAB = Math.hypot(a.x - b.x, a.z - b.z)
      const dBC = Math.hypot(b.x - c.x, b.z - c.z)
      const dCA = Math.hypot(c.x - a.x, c.z - a.z)
      const m = Math.max(dAB, dBC, dCA)
      if (m <= maxEdge || depth > 12) {
        const nbase = out.positions.length / 3
        for (const p of [a, b, c]) {
          out.positions.push(p.x, y, p.z)
          out.normals.push(0, 1, 0)
          out.uvs.push(p.x / uvScale, p.z / uvScale)
          out.colors.push(tint[0], tint[1], tint[2], kind)
        }
        out.indices.push(nbase, nbase + 1, nbase + 2)
        if (++n % SUBDIVIDE_CAP_SLICE === 0) yield
        continue
      }
      if (m === dAB) {
        const mid = { x: (a.x + b.x) / 2, z: (a.z + b.z) / 2 }
        stack.push([mid, b, c, depth + 1], [a, mid, c, depth + 1])
      } else if (m === dBC) {
        const mid = { x: (b.x + c.x) / 2, z: (b.z + c.z) / 2 }
        stack.push([mid, c, a, depth + 1], [b, mid, a, depth + 1])
      } else {
        const mid = { x: (c.x + a.x) / 2, z: (c.z + a.z) / 2 }
        stack.push([mid, a, b, depth + 1], [c, mid, b, depth + 1])
      }
    }
  }
}

/** `capPolygonWithHoles` with its `maxEdge` split done in steps (`subdivideLastTrianglesSteps`): the same triangles */
export function* capPolygonWithHolesSteps(out: MeshBuilder, rings: { x: number; z: number }[][], y: number,
                                          tint: [number, number, number], kind: number,
                                          uvScale = WALL_PAGE_METRES, maxEdge?: number): Generator<void, void, void> {
  if (rings.length === 0 || rings[0].length < 3) return
  const i0 = out.indices.length
  capPolygonWithHoles(out, rings, y, tint, kind, uvScale)
  if (maxEdge) yield* subdivideLastTrianglesSteps(out, i0, y, tint, kind, uvScale, maxEdge)
}

/**
 * Each triangle wound to face UP, decided per triangle from its own corners rather than from the ring's
 * orientation. The ring-sign rule had it backwards: EVERY flat roof in the city (and every flat top of a
 * hipped roof) was wound to face down and culled — hollow boxes, chimneys and dormers standing on nothing
 * (user: "drawn with no roof"). Measured in the renderer: the side drawn is the one where the y of
 * (b − a) × (c − a) is negative.
 */
function pushUpward(out: MeshBuilder, base: number, tris: number[], pts: { x: number; z: number }[]): void {
  for (let i = 0; i < tris.length; i += 3) {
    const a = pts[tris[i]]
    const b = pts[tris[i + 1]]
    const c = pts[tris[i + 2]]
    // the y of (b − a) × (c − a); NEGATIVE is the side the renderer draws (see above)
    const ny = (b.z - a.z) * (c.x - a.x) - (b.x - a.x) * (c.z - a.z)
    if (ny <= 0) out.indices.push(base + tris[i], base + tris[i + 1], base + tris[i + 2])
    else out.indices.push(base + tris[i], base + tris[i + 2], base + tris[i + 1])
  }
}


export function capPolygon(out: MeshBuilder, ring: Ring, y: number, tint: [number, number, number],
                           kind: number, uvScale = WALL_PAGE_METRES): void {
  if (ring.length < 3) return
  const flat: number[] = []
  for (const p of ring) flat.push(p.x, p.z)
  const tris = earcut(flat)
  const base = out.positions.length / 3
  for (const p of ring) {
    out.positions.push(p.x, y, p.z)
    out.normals.push(0, 1, 0)
    out.uvs.push(p.x / uvScale, p.z / uvScale)
    out.colors.push(tint[0], tint[1], tint[2], kind)
  }
  pushUpward(out, base, tris, ring)
}



/**
 * One building: every wall of the ring, plus its roof.
 *
 * The roof is not an afterthought here. A city of flat-topped extrusions reads as a model however good the
 * walls are, because the line a building makes against the sky is the first thing the eye picks up — and a
 * Paris mansard or a suburban gable is most of what says where you are. See `roofs.ts`.
 */
/**
 * A glass tint as a fraction under 0.5 added to every vertex alpha (the page kind, an integer): 4 bits a channel,
 * code + 1 over GLASS_SCALE, so 0 means none. facade-material.ts decodes it; tune GLASS_SCALE in both together.
 */
export const GLASS_SCALE = 8192
export function glassCode(hex: string): number {
  const v = parseInt(hex.replace('#', ''), 16)
  const r = (v >> 20) & 15, g = (v >> 12) & 15, b = (v >> 4) & 15
  return ((r << 8) | (g << 4) | b) + 1
}

/** the deepest a wall's depth behind it is told to the shader as (uv2.y's integer part, facade-material vRoomD) */
const ROOM_WIDTH_MAX = 60

/** (the recursive calls below go to buildBuildingRaw: the tint is added once, here — nested wrappers summed it past 0.5 and the shader decoded pure red) */
export function buildBuilding(...a: Parameters<typeof buildBuildingRaw>): void {
  const c0 = a[0].colors.length
  const v0 = a[0].positions.length / 3
  buildBuildingRaw(...a)
  // the weathering channel: this building's foot and seed on every vertex it just added
  const out = a[0]
  padFoot(out, v0)
  const foot = a[5] ?? 0, seed = 0.001 + 0.998 * (Math.imul(a[4] | 0, 2654435761) >>> 0) / 4294967296  // (0 means none: a mesh without the channel reads 0)
  // …and in seed's integer part, how deep the building runs behind this vertex's wall (+1; 0 = a roof or not known)
  const ring = a[1], P = out.positions, N = out.normals, memo = new Map<string, number>()
  for (let v = v0; v < P.length / 3; v++) {
    const nx = N[v * 3], ny = N[v * 3 + 1], nz = N[v * 3 + 2]
    let dq = 0
    if (Math.abs(ny) < 0.4 && ring.length > 2) {
      const h = Math.hypot(nx, nz), ux = nx / h, uz = nz / h, d0 = P[v * 3] * ux + P[v * 3 + 2] * uz
      const key = `${Math.round(ux * 50)},${Math.round(uz * 50)},${Math.round(d0)}`
      let deep = memo.get(key)
      if (deep === undefined) {
        deep = 0
        for (const r of ring) deep = Math.max(deep, Math.abs(d0 - (r.x * ux + r.z * uz)))  // (either side: the footprint lies behind its wall)
        memo.set(key, deep)
      }
      dq = 1 + Math.min(Math.floor(deep), ROOM_WIDTH_MAX)
    }
    out.uvs2.push(foot, seed + dq)
  }
  const hex = a[2].dress?.glassTint ?? a[2].glassTint
  if (!hex) return
  const f = glassCode(hex) / GLASS_SCALE, c = a[0].colors
  for (let i = c0 + 3; i < c.length; i += 4) c[i] = Math.floor(c[i] + 1e-6) + f
}

function buildBuildingRaw(
  out: MeshBuilder,
  ring: Ring,
  plan: FacadePlan,
  atlas: AtlasManifest,
  seed: number,
  baseY = 0,
  roofSpec?: { shape: RoofShape; height: number; direction?: number; colour: [number, number, number]; walled?: boolean },
  /** what the region puts on its roofs — chimneys, dormers (roofs.ts `addRoofscape`) */
  roofscape?: Roofscape,
  /** whether wall i (ring[i] → ring[i+1]) faces a street, and what kind; the shop awnings go only there */
  facesStreet?: (i: number) => StreetFacing | null,
  /** courtyards: clockwise inner rings, whose walls face into the court (PackedBuilding.holes) */
  holes: Ring[] = [],
  /** the arches cut through each outer wall i by passages (render/passages.ts `passageArches`) */
  arches?: (i: number) => Arch[],
): void {
  // a Paris post-war block's set-back top storeys (facade.ts PostwarDress): the body to the terrace, its rail a raised
  // parapet, then each storey on a ring stepped further in, plain all round
  const pw = plan.dress?.postwar
  // a set-back ground storey (PostwarDress.inset; owner, 2026-11-06: "make it a real recess"): the shops on a ring
  // stepped in, the piers out to the old line, and the storeys above on the full ring over a soffit
  if (pw?.inset && holes.length === 0 && plan.storeys.length >= 3 && plan.storeys[0].kind === 'ground') {
    const g = plan.storeys[0]
    const inner = insetRing(ring, POSTWAR_DIM.insetD) as Ring
    if (inner.length >= 3 && insetValid(ring, inner)) {
      const ground: FacadePlan = { ...plan, storeys: [g], height: g.y1, levels: 1,
        dress: { ...plan.dress!, parapet: 0, postwar: { ...pw, attic: 0, balconies: 'none', tower: false, coping: false, frame: false } } }
      buildBuildingRaw(out, inner, ground, atlas, seed, baseY, undefined, undefined, facesStreet, [], arches)
      const upper: FacadePlan = { ...plan, storeys: plan.storeys.slice(1).map((s) => ({ ...s, y0: s.y0 - g.y1, y1: s.y1 - g.y1 })),
        height: plan.height - g.y1, levels: plan.storeys.length - 1, dress: { ...plan.dress!, postwar: { ...pw, inset: false } } }
      buildBuildingRaw(out, ring, upper, atlas, seed, baseY + g.y1, roofSpec, roofscape, facesStreet, [], arches)
      // the soffit over the recess, facing down
      const base = out.positions.length / 3, i0 = out.indices.length
      capPolygonWithHoles(out, [ring], baseY + g.y1, shadeRgb(rgb(plan.palette.wall), POSTWAR_DIM.soffitShade), KIND_WALL)
      for (let v = base; v < out.positions.length / 3; v++) out.normals[v * 3 + 1] = -1
      for (let k = i0; k < out.indices.length; k += 3) { const t = out.indices[k]; out.indices[k] = out.indices[k + 1]; out.indices[k + 1] = t }
      return
    }
  }
  if (pw && pw.attic > 0 && holes.length === 0 && plan.storeys.length > pw.attic + 2) {
    const n = plan.storeys.length - pw.attic
    const bodyH = plan.storeys[n - 1].y1
    const body: FacadePlan = { ...plan, storeys: plan.storeys.slice(0, n), height: bodyH, levels: n,
      dress: { ...plan.dress!, parapet: 0.95, postwar: { ...pw, attic: 0 } } }
    buildBuildingRaw(out, ring, body, atlas, seed, baseY, undefined, undefined, facesStreet, [], arches)
    let inner: Ring = ring
    for (let k = 0; k < pw.attic; k++) {
      const next = insetRing(inner, pw.atticStep) as Ring
      if (next.length < 3 || !insetValid(inner, next)) return buildRoofOnly(out, inner, plan, baseY + plan.storeys[n + k - 1].y1)
      inner = next
      const s = plan.storeys[n + k], last = k === pw.attic - 1
      const y0 = s.y0
      const storey: FacadePlan = { ...plan, storeys: [{ ...s, y0: 0, y1: s.y1 - y0, kind: 'top', index: 0 }], height: s.y1 - y0, levels: 1,
        dress: { ...plan.dress!, parapet: last ? 0 : 0.95, postwar: { ...pw, attic: 0, balconies: 'none', frame: false } } }
      buildBuildingRaw(out, inner, storey, atlas, seed ^ (k + 1) * 0x51ed27, baseY + y0, last ? roofSpec : undefined)
    }
    return
  }
  const streets = cornerShops(ring, ring.map((_, i) => facesStreet?.(i) ?? null), plan, seed)
  const roles = fronts(ring, streets)
  for (let i = 0; i < ring.length; i++) {
    wall(out, ring[i], ring[(i + 1) % ring.length], plan, atlas, seed ^ (i * 0x9e3779b1), baseY,
      streets[i], arches?.(i) ?? [], depthBehind(ring, i), roles[i])
  }
  // a part that starts above the street (OSM min_height: a cantilever, an overhang) has an underside: the soffit, facing down (PARIS_BUGS #307)
  const y0 = plan.storeys[0]?.y0 ?? 0
  if (y0 > 0.5) {
    const b0 = out.positions.length / 3, i0 = out.indices.length
    capPolygonWithHoles(out, [ring, ...holes], baseY + y0, shadeRgb(rgb(plan.palette.wall), 0.75), KIND_WALL)
    for (let v = b0; v < out.positions.length / 3; v++) out.normals[v * 3 + 1] = -1
    for (let k = i0; k < out.indices.length; k += 3) { const t = out.indices[k]; out.indices[k] = out.indices[k + 1]; out.indices[k + 1] = t }
  }
  // the court walls: a clockwise ring's outward normal (uz, −ux) points into the court
  // (a court's walls carry no shop sign: not recorded)
  const sink = wallSink
  wallSink = null
  holes.forEach((h, k) => {
    for (let i = 0; i < h.length; i++) {
      wall(out, h[i], h[(i + 1) % h.length], plan, atlas, seed ^ ((k + 7) * 0x85ebca6b) ^ (i * 0x9e3779b1), baseY, null)
    }
  })
  wallSink = sink
  const eaves = baseY + plan.height
  // no mansard on a single storey: on a 4 m pavilion by the Châtelet it did not form, and its dormers stood
  // in the air over a flat top (BUGS.md #25) — a low building keeps a flat roof and no lucarnes
  const low = plan.height < 7 && roofSpec?.shape === 'mansard'
  const spec = {
    shape: low ? 'flat' : roofSpec?.shape ?? 'flat',
    y: eaves,
    height: low ? 0 : roofSpec?.height ?? 0,
    direction: roofSpec?.direction,
    walled: roofSpec?.walled,
    // (a FLAT stucco roof is tar and gravel: the palette's roof is the colour of its tiles, and on a flat top it painted
    //  the Sunset and the Marina as acres of orange slabs from any hill — Golden Gate Heights, 2026-10-06)
    colour: roofSpec?.colour ?? ((low || (roofSpec?.shape ?? 'flat') === 'flat') && plan.style === 'stucco'
      ? [0.5, 0.49, 0.47] as [number, number, number] : rgb(plan.palette.roof)),
  }
  const reached = holes.length > 0 ? buildRoofAroundCourts(out, ring, holes, spec) : buildRoof(out, ring, spec)
  // a pitched roof whose insets folded on an awkward outline is drawn flat (roofs.ts) — and the roofscape must know, or its
  // lucarnes stand in the air over the flat top (owner, 2026-12-09, rue Saint-Marc: "they float above the flat roof")
  const drawn = reached <= spec.y + 0.01 ? { ...spec, shape: 'flat' as const, height: 0 } : spec
  // a modern building carries no chimney pots, whatever the city's roofs do
  const modern = plan.style === 'opera' || plan.style === 'operaGlass' || plan.style === 'skyscraper'
  if (roofscape && !modern && (roofscape.chimneys || roofscape.dormers || roofscape.waterTanks)) {
    addRoofscape(out, ring, drawn, roofscape, {
      wall: rgb(plan.palette.wall), bayWidth: plan.bayWidth, seed, levels: plan.levels,
      dormerUV: uvFor(atlas, `${artOf(plan.style)}/dormer`, 0) ?? uvFor(atlas, `${artOf(plan.style)}/window`, 0),
    })
  }
}

/**
 * A Paris building's corner shop, if it has one: where two street walls meet at a real angle, or a short cut corner (a pan
 * coupé, under 8 m) joins them, six buildings in ten give the corner to one shop (facade.ts CornerShop).
 */
const CORNER_PAINT = ['#1f2a44', '#22272b', '#5a1f22', '#24382d', '#2e3f52', '#6b2232', '#141516', '#3d2f24']
function cornerShops(ring: Ring, streets: (StreetFacing | null)[], plan: FacadePlan, seed: number): (StreetFacing | null)[] {
  if (!plan.dress?.paris || plan.storeys[0]?.kind !== 'ground') return streets
  const n = ring.length
  const r = rng(seed ^ 0xc0e4)
  if (r() >= 0.6) return streets
  const on = (i: number): boolean => { const s = streets[(i + n) % n]; return !!s && !s.alley }
  const dir = (i: number): { x: number; z: number; L: number } => {
    const a = ring[(i + n) % n], b = ring[(i + 1 + n) % n]
    const L = Math.hypot(b.x - a.x, b.z - a.z) || 1
    return { x: (b.x - a.x) / L, z: (b.z - a.z) / L, L }
  }
  const paint = CORNER_PAINT[Math.floor(r() * CORNER_PAINT.length)]
  const variant = r()
  const mark = (i: number, atStart: boolean, atEnd: boolean, out: (StreetFacing | null)[]): void => {
    const k = (i + n) % n
    out[k] = { ...out[k]!, corner: { atStart, atEnd, paint, variant } }
  }
  for (let i = 0; i < n; i++) {
    const a = dir(i), b = dir(i + 1), c = dir(i + 2)
    // the cut corner: a short street wall between two street walls that turn through a real angle
    if (on(i) && on(i + 1) && on(i + 2) && b.L < 8 && a.L >= 4 && c.L >= 4 && a.x * c.x + a.z * c.z < 0.5) {
      const out = [...streets]
      mark(i, false, true, out); mark(i + 1, true, true, out); mark(i + 2, true, false, out)
      return out
    }
    // the plain corner
    if (on(i) && on(i + 1) && a.L >= 4 && b.L >= 4 && a.x * b.x + a.z * b.z < 0.5) {
      const out = [...streets]
      mark(i, false, true, out); mark(i + 1, true, false, out)
      return out
    }
  }
  return streets
}

/**
 * Which walls carry a building's front (facade.ts planWall `role`). The narrow front — a Victorian's bay window and
 * gable — is ONE wall: the longest street wall short enough to be a lot's front (≤ 9.5 m, the rule planWall keeps),
 * preferring a main street on a corner lot. The walls a street sees carry what an apartment block shows the street,
 * its fire escape and bay stacks. A building no street was found for (set back, or the street index missed it) keeps
 * one of each on its longest wall rather than losing them, or wearing them all round as before.
 */
export function fronts(ring: { x: number; z: number }[], streets: (StreetFacing | null)[]): { front: boolean; face: boolean }[] {
  const len = (i: number): number => Math.hypot(ring[(i + 1) % ring.length].x - ring[i].x, ring[(i + 1) % ring.length].z - ring[i].z)
  const idx = ring.map((_, i) => i)
  const best = (xs: number[]): number => xs.length === 0 ? -1
    : xs.reduce((a, b) => ((streets[b]?.main ? 1 : 0) - (streets[a]?.main ? 1 : 0) || len(b) - len(a)) > 0 ? b : a)
  const anyStreet = streets.some((s) => s !== null)
  const narrow = idx.filter((i) => len(i) <= 9.5 && len(i) >= 3)
  const front = anyStreet ? best(narrow.filter((i) => streets[i] !== null)) : best(narrow)
  const longest = best(idx)
  return idx.map((i) => ({ front: i === front, face: anyStreet ? streets[i] !== null : i === longest }))
}

/** A rectangular footprint, which is what the showcase uses and what most of OSM looks like anyway. */
export function rectangle(width: number, depth: number, cx = 0, cz = 0): Ring {
  const w = width / 2
  const d = depth / 2
  return [
    { x: cx - w, z: cz - d }, { x: cx + w, z: cz - d },
    { x: cx + w, z: cz + d }, { x: cx - w, z: cz + d },
  ]
}



const shadeRgb = (c: [number, number, number], k: number): [number, number, number] => [c[0] * k, c[1] * k, c[2] * k]

/** a flat roof at `y`, where a set-back storey would not fit */
function buildRoofOnly(out: MeshBuilder, ring: Ring, plan: FacadePlan, y: number): void {
  buildRoof(out, ring, { shape: 'flat', y, height: 0, colour: rgb(plan.palette.roof) })
}
