/**
 * A baked city package into a scene.
 *
 * The organising idea is **build near, not all**. Le Marais is 7 600 street edges and 2 700 buildings; drawing
 * every one of them would be both slow and pointless, since a rider on a street sees the two hundred metres
 * they are in. So the city is diced into 200 m tiles and only the tiles near the rider are built, with the
 * rest constructed as they come into range and disposed as they go out. That is the same streaming Trail
 * Trainer does along a route, generalised from a line to a plane.
 *
 * Buildings are merged per (tile, style), which is what keeps a street to a few dozen draw calls rather than
 * two thousand. Trail Trainer's expensive lesson was that a triangle budget goes not on detail but on things
 * drawn separately, and a city is the case where that bites hardest.
 */
import { Projection } from '../city/geo.ts'
import { LAMP_RULES, type LampRule } from './lamp-rules.ts'
import { squareBenches } from './paris/square-benches.ts'
import { inRing, levelPlanTweaks, prepareTweaks } from '../city/terrain-tweaks.ts'
import { modelLevelAt } from '../city/model-walks.ts'
/** the street figures a landmark or pooled statue may already draw (see `City.figureFree`) */
/** metres round a landmark's footprint where its own figure/pedestal stands (the Molière statue's point is 6 m out, in front) */
const FIGURE_PAD = 6
const FIGURE_KINDS = new Set(['statue', 'bust', 'sculpture'])
import { parisStreetModel, PARIS_STREET } from './paris/street.ts'
import { CUSTOMER_CHANCE, HAND_MARKETS, marketStall, ROW_GAP, ROW_PITCH, SELLER_YAW, STALL_CUSTOMERS, STALL_SELLER, type StallStyle } from './market-stalls.ts'
import type { CafeDiners, Seat } from './cafe-diners.ts'
import { afficheMeshes } from './affiches.ts'
import { WILD, WILD_MODELS, WILD_STYLES } from './wild-posting.ts'
import { horodateur, jardiniere, laPosteBox, parisBench, parisBusStop, parisLamp, parisLampConsole, parisLampTaped, TAPED, parisWallLamp, parisPanel, sucette, treePit } from './paris/furniture.ts'
import { WallaceFountains } from './paris/wallace.ts'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { VertexBuffer } from '@babylonjs/core/Buffers/buffer'
import { Constants } from '@babylonjs/core/Engines/constants'
import { RenderingGroup } from '@babylonjs/core/Rendering/renderingGroup'
import type { SubMesh } from '@babylonjs/core/Meshes/subMesh'
import type { Material } from '@babylonjs/core/Materials/material'
import { VertexData } from '@babylonjs/core/Meshes/mesh.vertexData'
import type { Scene } from '@babylonjs/core/scene'
import { StandardMaterial } from '@babylonjs/core/Materials/standardMaterial'
import { Color3 } from '@babylonjs/core/Maths/math.color'
import { stopSign, uspsBox, sfFireAlarmBox, nycFireAlarmBox, billboard, muniStop, plainStop, newsRacks, parkingMeter, utilityPole, pathOfGold, bikeRack, tripleBin, posterBoard, mapKiosk, cafeSet, planterBox } from './us-furniture.ts'
import { streetClockPost } from './street-clock.ts'
import { clockFace } from './landmarks/parts.ts'
import { Clocks } from './clocks.ts'
import { GRASS_TYPE, grassCode, getGrassDetail } from './grass-glsl.ts'
import { PLAZA_TYPE, plazaCode } from './plaza-glsl.ts'
import { GardenTiles, GARDEN_TINT, insideRing as inGardenRing } from './garden.ts'
import { MeshBuilder, buildBuilding, capPolygon, fronts, recordWalls, setWallGround, type DrawnWall, type StreetFacing, type Arch, type AtlasManifest, type Ring, capPolygonWithHolesSteps } from './buildings.ts'
import { archSize, passageArches } from './passages.ts'
import { capUnderDecks } from './deck-cap.ts'
import { LID_SLAB_T, LID_TOP_SINK, LID_TOP_GROUND, inOutline } from './bridge-structures.ts'
/** the chase camera keeps under a lid's slab this far past its outline (the camera trails the rider into the mouth) */
const LID_CAM_PAD = 3
import { straightOutline } from '../city/bridge-axis.ts'
import { facadeMaterial, FACADE_DETAIL } from './facade-material.ts'
import { cartoonMaterial } from './cartoon-material.ts'
import { court } from './sports.ts'
import { surfaceTag } from './cartoon-material.ts'
import { groundLayerMaterial, roadMaterial, setPavementStyle, CLIFF_SURFACES, CLIFF_GRADE_FROM, CLIFF_GRADE_TO, CLIFF_GRADE_RUN, trailPad, trailDetail } from './road-material.ts'
import { addShadow, shadowMaterial, shadowOffset, softShadowMaterial, SHADOW_Y } from './shadows.ts'
import { DAYLIGHT } from './facade-material.ts'
import {
  bench, bikeDocks, bollard, box, motoParking, hydrant, ctaEntrance, drinkingTap, genericEntrance, guimardEntrance, parisEntrance, kiosk, lampPost,
  morrisColumn, parisBarrier, velibStation, bikeParking, metroTotem, nycSubwayEntrance, parisNewsstand, trafficLight,
  wallLamp, strut, prism, FIXED, LAMP_LIGHTS,
} from './models.ts'
import { glowWanted, lampGlowMesh, type LampLight } from './lamp-glow.ts'
import { cobraHeadArm, COBRA_ON_POLE_LIGHT, sfConcreteLight, sfSteelLight } from './sf/street-lights.ts'
import { centreDistance, facesStreet, pavementDepth, streetIndex, type StreetIndex } from '../city/frontage.ts'
import { region, type Region } from '../city/region.ts'
import { pointAlong } from '../sim/navigate.ts'
import { waterMaterial } from './water-material.ts'
import { clipMeshToRect } from './clip-mesh.ts'
import { LOOKS_ON, lookFor } from '../city/appearance.ts'
import { specialFor, specialLook } from '../city/specials.ts'
import { areaPalettes, handLook } from '../city/hand-looks.ts'
import { buildingIvy, hasIvy } from './building-ivy.ts'
import { flatSignMesh } from './sign-plates.ts'
import { planFacade, type StyleId } from '../city/facade.ts'
import { sliverTamed, snappedMinHeight } from './sliver.ts'
import { Terrain, type PackedTerrain } from '../city/terrain.ts'
import { WallGround, WG_ON, refineAtWallsSteps } from '../city/wall-ground.ts'
import { wallsFirst } from './depth-copies.ts'
import { Carriageways } from '../city/carriageways.ts'
import { STATION_PANEL, TRAM_SHELTER, bartEntrancePanel, hasStationPanel, parisEntrancePanel, parisTramShelter, sfTramShelter, tramShelterSpots, type TramSeg } from './station-panels.ts'
import { bartEntrance, sfTrashCan, chainBollard, streetBanners } from './sf/furniture.ts'
import { waterLookup } from './watermask.ts'
import { beachTint, buildShore, revetmentBand, shoreDistance, type ShoreIndex } from './shore.ts'
import { plog } from '../profile.ts'
import { unpackPoints, type CityPackage, type PackedArea, type PackedCourt, type PackedBuilding, type PackedEdge, type PackedFurniture, type PackedRail } from '../city/package.ts'
import { BRIDGE_STYLES, deck, isRaised, PARIS_DECK, railDeck } from './bridges.ts'
import { addRailDecks } from '../city/paris/rail-decks.ts'
import { FLARED_OUTLINES, RAIL_ARCHES, freewayKind } from './bridge-structures.ts'
import { TILE, nearOf, tileKey, tileOf, tilesOfLine, type Near, type TileData, type TileSource } from '../city/tiles.ts'
import { layoutLot, type Stall } from '../city/parking.ts'

/** A subsystem drawn per tile: `build` returns the tile's meshes (disposed with the tile). */
/** every drawn building's walls, by building id, as buildings.ts recorded them (render/signs.ts places shop signs from them) */
export const DRAWN_WALLS = new Map<number, DrawnWall[]>()
/** the street corridors leave the terrain's grade with the last tile that carries them (City.fileTileGrade) */
export const GRADE_FORGETS = true

export interface TileLayer {
  name: string
  build(near: Near, rect: { x0: number; z0: number; x1: number; z1: number }): Mesh[]
  /** `build` in steps, each `yield` a pause: the city carries it on across frames within the layers' slice (2026-12-09). The same
   *  meshes as `build`, made only after the last pause (a half-built one is dropped with `return`, nothing to dispose) */
  buildSteps?(near: Near, rect: { x0: number; z0: number; x1: number; z1: number }): Generator<void, Mesh[], void>
  /** how far from the rider's tile it is built, in tiles (Chebyshev); every built tile when absent */
  range?: number
  /** a built tile's layer is out of date and should be built again (signs: a shop's building was drawn after it, by a neighbour tile) */
  stale?(key: string): boolean
  /** a tile's meshes were dropped: give back anything held for it (atlas cells) */
  release?(key: string): void
}

/** Milliseconds a frame may spend building tiles and layers once the city has loaded. */
/**
 * How long a frame may spend building tiles, in milliseconds.
 *
 * This is an ALLOCATION RATE, which is what it turned out to matter as. Owner, 2026-10-20: *"Still
 * always crashes on iOS. It's fine at the beginning but if I go a few blocks down the hill (even slowly)
 * it always crashes."* Measured at an iPhone viewport while riding: the heap retains a perfectly healthy
 * 229 MB, and the LIVE heap sawtooths to 737 MB — over 384 on 46% of samples. The city is not holding
 * too much; it is making garbage faster than the collector takes it away, and desktop V8 hides that by
 * letting rubbish pile up to gigabytes while a phone is killed at 384 MB.
 *
 * Seven milliseconds a frame is 42% of every second spent allocating geometry. Spending less does not
 * build less in total, it builds it more slowly — which is the whole point, because the collector is
 * rate-limited and the peak is what kills the tab. A phone pays for it in tiles arriving a little later.
 */
let BUILD_MS = 7

/** Per device (tier.ts `buildMs`). Lower where the collector cannot keep up. */
export function setBuildBudget(ms: number): void { BUILD_MS = Math.max(0.5, ms) }
/** a tile build is spread across frames (CityRenderer.stepJob); the layers and the mid ring still get this much of a frame it ran in */
const LAYER_RESERVE_MS = 2
/** the ground occluder's own slice of a frame (its chunks rebuilt as fine ground lands), before the tile jobs' */
const OCCLUDER_MS = 3
/** …and a tile within this many of the rider's is built at up to JOB_NEAR_MS a frame, the rider's own (missing only when the builds
 *  fall behind) at up to JOB_OWN_MS: ground missing under the wheels is worse than a hitch, but not than a freeze of seconds */
const JOB_NEAR_RING = 1, JOB_NEAR_MS = 20, JOB_OWN_MS = 60
/** tiles in hand at once, the nearest carried on first: a nearer tile ready starts while farther ones wait, up to this many */
const MAX_JOBS = 3
/** a tile being built across frames (CityRenderer.stepJob) */
type Job = {
  k: string; gen: Generator<string | void, void, void>; meshes: Mesh[]; hidden: Mesh[]; seen: number; spent: number; at: string; t0: number
  ctx: { streets: StreetIndex | undefined; mainStreets: StreetIndex | undefined; awningStreets: StreetIndex | undefined; nearEdges: PackedEdge[] }
}
/** The mid ring's reach in tiles (PARIS_EXPAND §2: massing out to ~1200 m). Per device: `setRings`. */
export let MID = 6
import { onSurface, steeperThanWall, waterLevels, wholeWater } from '../city/package.ts'
import { buildingFooting, simplifyRing } from '../map/footing.ts'
import { isParisHouse } from './paris-houses.ts'
import { gradePalette, gradeRoof } from './paris-grade.ts'
import { signalLamps, type SignalHead } from './lamps.ts'
import { islandSpot } from './traffic-islands.ts'
import { signalFor } from './signal-models.ts'
import { StreetGrade } from '../city/grade.ts'

/** Tile size in metres: the ONE grid, shared with the bake (city/tiles.ts). */
export { TILE }
/** How far from the rider tiles are kept built. Per device: `setRings`. */
export let VIEW = 3
/**
 * The grid the DISTANT GROUND and the coarse DEPTH OCCLUDER are built on, as a multiple of the terrain's own step
 * (src/tier.ts; iOS's ultra tier: 2, a quarter of their ~100 MB of vertex buffers). Both are built from the SAME
 * decimated grid, so they agree with each other; near the rider the occluder is rebuilt from the fine ground anyway.
 */
let GROUND_STRIDE = 1
export function setGroundStride(n: number): void { GROUND_STRIDE = Math.max(1, Math.round(n)) }
/** The see-through glass and mesh of a padel court's walls (render/sports.ts `padel`): its vertex colours, mostly clear. */
function courtGlassMaterial(scene: Scene): StandardMaterial {
  const name = 'courtGlass'
  const had = scene.getMaterialByName(name)
  if (had) return had as StandardMaterial
  const m = new StandardMaterial(name, scene)
  m.diffuseColor = new Color3(1, 1, 1)
  m.specularColor = new Color3(0.35, 0.38, 0.4)
  m.alpha = 0.32
  m.backFaceCulling = false
  return m
}

/** a point in a ring of flat x, z pairs */
function pointInFlatRing(r: number[], x: number, z: number): boolean {
  let o = false
  for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) {
    if ((r[i + 1] > z) !== (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o
  }
  return o
}

/** ground shipped finer than this (a deck zone's) is draped in triangles AREA_FINE_EDGE m on a side */
const AREA_FINE_BELOW = 2, AREA_FINE_EDGE = 1.5

/** how many of a builder's own triangles `subdivideSteps` splits between pauses (a tile is built across frames) */
const SUBDIVIDE_SLICE = 64
/** vertices of the base ground's cliff grade (four heights each), or triangles of its drop occluder, between pauses of a tile build:
 *  each pass ran whole in one step, 100–300 ms of a frame on the Seine band (2026-12-09) */
const GROUND_PASS_SLICE = 256

/**
 * Split every triangle of `out` whose longest edge exceeds `maxEdge` (longest-edge bisection), every attribute interpolated: a
 * pavement strip 10 m wide has a vertex only at each kerb, and draped across a deck zone's quai wall it was one slope from the lower
 * quai to the upper (Pont National, 2026-11-07). Before draping, so the new vertices take the ground's own height. In steps, pausing every SUBDIVIDE_SLICE triangles.
 */
function* subdivideSteps(out: MeshBuilder, maxEdge: number): Generator<void, void, void> {
  const P = out.positions, N = out.normals, U = out.uvs, C = out.colors, I = out.indices.splice(0)
  const mid = (a: number, b: number): number => {
    const k = P.length / 3
    for (let d = 0; d < 3; d++) { P.push((P[a * 3 + d] + P[b * 3 + d]) / 2); N.push((N[a * 3 + d] + N[b * 3 + d]) / 2) }
    for (let d = 0; d < 2; d++) U.push((U[a * 2 + d] + U[b * 2 + d]) / 2)
    for (let d = 0; d < 4; d++) C.push((C[a * 4 + d] + C[b * 4 + d]) / 2)
    return k
  }
  const len = (a: number, b: number): number => { const dx = P[a * 3] - P[b * 3], dz = P[a * 3 + 2] - P[b * 3 + 2]; return Math.sqrt(dx * dx + dz * dz) }
  const split = (a: number, b: number, c: number, depth: number): void => {
    const ab = len(a, b), bc = len(b, c), ca = len(c, a), m = Math.max(ab, bc, ca)
    if (m <= maxEdge || depth > 10) { out.indices.push(a, b, c); return }
    if (m === ab) { const q = mid(a, b); split(a, q, c, depth + 1); split(q, b, c, depth + 1) }
    else if (m === bc) { const q = mid(b, c); split(b, q, a, depth + 1); split(q, c, a, depth + 1) }
    else { const q = mid(c, a); split(c, q, b, depth + 1); split(q, a, b, depth + 1) }
  }
  for (let i = 0, t = 0; i < I.length; i += 3) { split(I[i], I[i + 1], I[i + 2], 0); if (++t % SUBDIVIDE_SLICE === 0) yield }
}

// (refineAtWalls, wallTrianglesAdded: city/wall-ground.ts)

/**
 * A DRAPED OVERLAY NEVER STANDS UP (owner, 2026-11-12, Quai Branly by Pont d'Iéna: "a trench wall rendering on top of the ground"). The
 * pavements are laid in 2D round every street, then draped each vertex on its nearest street's level: where the upper quai's and the
 * lower port's pavements run together the piece between them stood as a vertical sheet of paving over the bank. After draping, a
 * triangle of a pavement, path or area steeper than OVERLAY_MAX_GRADE is dropped: the ground under it shows.
 */
const OVERLAY_MAX_GRADE = 1.5
/**
 * …and the STREETS' OWN LAYERS lower still (owner, 2026-11-16, Pont de Neuilly and La Défense: "jagged, poorly tessellated" pale
 * shards on every bank between two street levels). The corridor's concrete runs 4.5 m wider than the street and the pavements lie
 * round it, so at a level step they spill onto the bank. A bank of about 1.2 kept most of its triangles under 1.5 and lost the rest:
 * shards that the ground showed between. Paving belongs to its street's level, and no street is steeper than SF's 31.5 %: a
 * triangle of the corridor or the pavements steeper than STREET_LAYER_MAX_GRADE is dropped, and the bank shows its own ground.
 */
const STREET_LAYER_MAX_GRADE = 0.6
/** a carriageway's triangle steeper than this is dropped (no road is: SF's steepest is 0.315) */
const ROAD_MAX_GRADE = 1.0
function dropSteep(out: MeshBuilder, maxGrade = OVERLAY_MAX_GRADE): number {
  const P = out.positions, I = out.indices, keep: number[] = []
  let n = 0
  for (let t = 0; t < I.length; t += 3) {
    let steep = false
    for (let q = 0; q < 3 && !steep; q++) {
      const a = I[t + q], b = I[t + (q + 1) % 3], ex = P[a * 3] - P[b * 3], ez = P[a * 3 + 2] - P[b * 3 + 2], l = Math.sqrt(ex * ex + ez * ez)
      if (Math.abs(P[a * 3 + 1] - P[b * 3 + 1]) > maxGrade * Math.max(l, 1e-3)) steep = true
    }
    if (steep) { n++; continue }
    keep.push(I[t], I[t + 1], I[t + 2])
  }
  if (n) { I.length = 0; for (const v of keep) I.push(v) }
  return n
}

/**
 * STEEP-SLOPE LIFT for park trails (owner: "on very steep hills, terrain pokes through the path"). A trail is draped on the raw
 * ground at its own vertices, TRAIL_BASE_LIFT over it, in the same depth-tested group as the park's grass, whose triangles are up
 * to 8 m and chord across the hill: where the hill is concave or steep, the chord stands above the trail's surface by far more than
 * the fixed lift, and the grass shows through the path. Each vertex is lifted by the chord's worst bow at the grass's span
 * (TRAIL_BOW_SPAN m either way, four directions) times TRAIL_BOW_GAIN, plus TRAIL_SLOPE_GAIN m per unit of grade, up to TRAIL_LIFT_MAX.
 */
export const TRAIL_BOW_SPAN = 4, TRAIL_BOW_GAIN = 1.25, TRAIL_SLOPE_GAIN = 0.12, TRAIL_LIFT_MAX = 0.6
function liftTrailsOnSlopes(P: number[], terrain: Terrain): void {
  const g = (x: number, z: number): number => terrain.grassHeightAt(x, z)
  const s = TRAIL_BOW_SPAN, d = s * Math.SQRT1_2
  const dirs = [[s, 0], [0, s], [d, d], [d, -d]]
  for (let i = 0; i < P.length; i += 3) {
    const x = P[i], z = P[i + 2], h = g(x, z)
    let bow = 0, slope = 0
    for (const [dx, dz] of dirs) {
      const a = g(x + dx, z + dz), b = g(x - dx, z - dz)
      bow = Math.max(bow, (a + b) / 2 - h)
      slope = Math.max(slope, Math.abs(a - b) / (2 * Math.hypot(dx, dz)))
    }
    P[i + 1] += Math.min(TRAIL_LIFT_MAX, bow * TRAIL_BOW_GAIN + slope * TRAIL_SLOPE_GAIN)
  }
}

function groundGrid(t: PackedTerrain | undefined | null): PackedTerrain | undefined {
  if (!t || GROUND_STRIDE === 1) return t ?? undefined
  const k = GROUND_STRIDE
  const cols = Math.floor((t.cols - 1) / k) + 1
  const rows = Math.floor((t.rows - 1) / k) + 1
  const heights = new Float32Array(cols * rows)
  for (let r = 0; r < rows; r++) for (let c = 0; c < cols; c++) heights[r * cols + c] = t.heights[r * k * t.cols + c * k]
  return { ...t, step: t.step * k, cols, rows, heights }
}

/** The rings for this device (src/tier.ts), before the City is made: a phone holds less city round the rider. */
export function setRings(view: number, mid: number): void { VIEW = view; MID = mid }

/**
 * The ground is four near-coplanar layers — the base plane, mapped areas, the carriageway and the pavement —
 * a few centimetres apart. At a grazing angle, which is how a rider sees the street thirty metres ahead, a
 * few centimetres is below what the depth buffer can resolve and the layers tear into each other.
 *
 * Separating them in RENDERING ORDER rather than in height fixes it: Babylon clears the depth buffer between
 * rendering groups, so each layer is drawn over the one below it and the depth buffer never has to resolve
 * two surfaces three centimetres apart. This is the same trick Trail Trainer uses for its two ground rings.
 * Buildings go last, which is safe because nothing in the city is below the ground.
 *
 * That still leaves roads fighting *each other*. At a junction three to six ribbons overlap at exactly the
 * same height, and no amount of layering separates surfaces that are precisely coplanar — which is why the
 * city still shimmered at every corner when it was only the layers that had been fixed. Each edge is given a
 * few tenths of a millimetre of its own from its id: far too little to see, and enough to break every tie
 * the same way on every frame, so nothing flickers. Junction polygons (see the roadmap) are the real answer.
 */
// Babylon has exactly four rendering groups, 0–3. Asking for a fifth silently drops the mesh — which is
// what made every building in the city vanish the moment the ground was split into four layers. The
// pavement and the buildings share the last group, which is safe: they are not coplanar with each other.
// Four groups, 0–3, and Babylon clears depth between them, which is what makes the ground layers stack.
// Asking for a fifth silently drops the mesh — that is how every building in the city once vanished.
/** the through routes: where the cafés and the bigger shops are, and their awnings deep */
const MAIN_STREETS = new Set(['primary', 'secondary', 'tertiary'])

const GROUP = { base: 0, areas: 1, corridor: 1, road: 2, walk: 3, building: 3 } as const

/** A place where streets meet, and which way each of them leaves. */
interface Junction {
  at: { x: number; z: number }
  radius: number
  walk: number
  edges: number
  /** every way meeting here runs through open country (city/park-area.ts), so it gets no concrete apron */
  park: boolean
  /** one per street leaving here; `foot` arms shape the pavement but never the carriageway */
  arms: { ux: number; uz: number; half: number; foot: boolean; surface: string; raised?: boolean; edgeId?: number }[]
}

/** What the city needs up front: the index's global part (city/tiles.ts `CityIndex`). */
export type CityMeta = Pick<CityPackage, 'name' | 'ground' | 'region' | 'terrain' | 'water' | 'box' | 'walls' | 'garden'> & { origin?: CityPackage['origin'] }
  & {
    /**
     * Where the city's CONTENT actually is, in local metres, from the index's own tile list (BUGS.md #225,
     * #230): the bbox of every tile that holds a building or an edge, at 200 m granularity, which is far finer
     * than a ground occluder needs. `game.ts` computes it; absent, the ground falls back to the box and its
     * margin exactly as it always did.
     */
    contentBox?: { x0: number; x1: number; z0: number; z1: number }
    /** the sea's surface, datum metres (the index's `sea`), for `distantSea`; absent, there is no open sea drawn */
    sea?: number | null
  }

const key = tileKey

/**
 * The grass type a polygon is drawn as (render/grass-glsl.ts, in the colour alpha's fraction; 0 = not grass, or the grass shader is off):
 * a pitch or a kept garden is manicured, a park is lawn (unkempt above GR.parkBigArea m2: the Bois's great parks), a mapped grass polygon lawn
 * (meadow above GR.meadowArea m2). A forest floor, sand, dirt and paving stay what they were.
 */
/** ?grasstype=1..4 draws every grass polygon as that type (a look-development knob) */
const GRASS_FORCE = typeof location !== 'undefined' ? Number(new URLSearchParams(location.search).get('grasstype')) || 0 : 0
/** a court's triangles lying flat this close to its ground (m, before the drape) are its surface and lines: render/sports.ts */
const COURT_FLAT_Y = 0.2

/** A builder's triangles in two: those whose three corners all lie below `y` (built heights, before any drape), and the rest. */
function splitFlat(b: MeshBuilder, y: number): [MeshBuilder, MeshBuilder] {
  const lo = new MeshBuilder()
  const hi = new MeshBuilder()
  for (let t = 0; t < b.indices.length; t += 3) {
    const tri = [b.indices[t], b.indices[t + 1], b.indices[t + 2]]
    const to = tri.every((i) => b.positions[i * 3 + 1] < y) ? lo : hi
    for (const i of tri) {
      to.indices.push(to.positions.length / 3)
      to.positions.push(b.positions[i * 3], b.positions[i * 3 + 1], b.positions[i * 3 + 2])
      to.normals.push(b.normals[i * 3], b.normals[i * 3 + 1], b.normals[i * 3 + 2])
      to.uvs.push(b.uvs[i * 2], b.uvs[i * 2 + 1])
      to.colors.push(b.colors[i * 4], b.colors[i * 4 + 1], b.colors[i * 4 + 2], b.colors[i * 4 + 3])
    }
  }
  return [lo, hi]
}

function grassKind(a: PackedArea, tint: readonly number[]): number {
  if (getGrassDetail() === 0 || (a.kind !== 'grass' && a.kind !== 'park' && a.kind !== 'pitch') || a.beds || a.surface || a.brick || tint !== AREA_TINT[a.kind]) return 0
  if (GRASS_FORCE) return grassCode(GRASS_FORCE)
  if (a.kind === 'pitch' || (a.kind === 'park' && a.garden)) return grassCode(GRASS_TYPE.manicured)
  // the same rules as render/grass-mask.ts: a mapped grass polygon and a park's own ground are mown lawn however big. Meadow
  // is the dry zones' alone (below): a tile holds clipped pieces, so "a big park" cannot be told here, and the Champ de Mars'
  // parade lawns went to wheat when a big piece meant meadow
  // (a city park's ground is mown too — the Champ de Mars, Dolores — so lawn; unkempt is the base ground's, the verges and the lots)
  // (…but a BIG park's own open ground is meadow, baked as `meadow`: its mapped lawns inside it are still lawns)
  return grassCode(a.kind === 'park' && a.meadow ? GRASS_TYPE.meadow : GRASS_TYPE.lawn)
}

/**
 * A PAVED SQUARE'S PAVING (render/plaza-glsl.ts). Without a bake tag for it (PackedArea carries no OSM `surface` for plain paving)
 * the type is chosen here: San Francisco's plazas are scored concrete; a Paris piece over PLAZA_SLAB_M2 is coursed slabs (the
 * parvis, the Hôtel de Ville), a smaller one setts at PLAZA_SETT_ODDS, keyed to a PLAZA_SEED_CELL m cell so a square cut by a
 * tile edge mostly agrees with itself.
 */
const PLAZA_SLAB_M2 = 1500, PLAZA_SETT_ODDS = 0.45, PLAZA_SEED_CELL = 150
/** ?plazatype=1..3 draws every paved square as that type, -1 as before this paving (look-development knobs) */
const PLAZA_FORCE = typeof location !== 'undefined' ? Number(new URLSearchParams(location.search).get('plazatype')) || 0 : 0
function plazaType(paris: boolean, ring: { x: number; z: number }[]): number {
  // (no paving without facade detail: the ground shader draws it only then, and its metre uvs would tile the page)
  if (FACADE_DETAIL === 0) return 0
  if (PLAZA_FORCE) return Math.max(0, PLAZA_FORCE)
  if (!paris) return PLAZA_TYPE.concrete
  let area = 0, cx = 0, cz = 0
  for (let i = 0, j = ring.length - 1; i < ring.length; j = i++) { area += ring[j].x * ring[i].z - ring[i].x * ring[j].z; cx += ring[i].x; cz += ring[i].z }
  if (Math.abs(area) / 2 >= PLAZA_SLAB_M2) return PLAZA_TYPE.slabs
  const h = hashName(`${Math.floor(cx / ring.length / PLAZA_SEED_CELL)},${Math.floor(cz / ring.length / PLAZA_SEED_CELL)}`)
  return (h % 1000) / 1000 < PLAZA_SETT_ODDS ? PLAZA_TYPE.setts : PLAZA_TYPE.slabs
}
/** …and its uvs, from `base` on: metres along / across the ring's dominant direction (length-weighted, mod 90°; a tile's clip
 *  edges, exactly on the axes, left out), so the courses run with the square and agree across tiles */
function layPlazaUvs(out: MeshBuilder, base: number, ring: { x: number; z: number }[]): void {
  let sx = 0, sy = 0
  for (let i = 0, j = ring.length - 1; i < ring.length; j = i++) {
    const dx = ring[i].x - ring[j].x, dz = ring[i].z - ring[j].z
    if (Math.abs(dx) < 1e-6 || Math.abs(dz) < 1e-6) continue
    const l = Math.hypot(dx, dz), t = Math.atan2(dz, dx) * 4
    sx += l * Math.cos(t); sy += l * Math.sin(t)
  }
  const th = sx === 0 && sy === 0 ? 0 : Math.atan2(sy, sx) / 4, c = Math.cos(th), s = Math.sin(th)
  for (let v = base, n = out.positions.length / 3; v < n; v++) {
    const x = out.positions[v * 3], z = out.positions[v * 3 + 2]
    out.uvs[v * 2] = x * c + z * s
    out.uvs[v * 2 + 1] = -x * s + z * c
  }
}

/** the double-yellow centre line and the Paris bus-stop zigzag: a dusty amber (lit by the cartoon shader it renders ~sRGB 225,180,40), not a neon (visual plan item 8) */
const YELLOW: [number, number, number] = [0.72, 0.52, 0.10]

/** The colours of the ground, which are not part of any building's palette. The carriageway is not here:
 * its colour comes from its own painted surface page, through `src/render/road-material.ts`. */
const AREA_TINT: Record<PackedArea['kind'], [number, number, number]> = {
  park: [0.33, 0.44, 0.26], grass: [0.36, 0.47, 0.28],
  /*
   * A FOREST FLOOR IS NOT A LAWN. `wood` was the darkest of the greens, which is what a wood looks like
   * from the air and not at all what it looks like from inside one. Under the cypress and eucalyptus in
   * Golden Gate Park the ground is bare brown duff — needles, bark and fallen leaves — and the owner's
   * complaint that the park *"needs a lot of dirt"* and that the ground is a uniform mown lawn everywhere
   * is largely this one colour. Olive-brown rather than brown: there is still growth in it.
   */
  wood: [0.27, 0.25, 0.17],
  // the beach (BUGS.md #200): pale dry sand above the tide line, not the wet strip, which is what is seen
  sand: [0.80, 0.75, 0.62],
  // bare earth and duff mapped as such: the same ground the wood has, where OSM says so outright
  dirt: [0.34, 0.29, 0.21],
  pitch: [0.32, 0.45, 0.30], water: [0.20, 0.30, 0.38],
  // a paved square: warm stone setts and stabilised sand, paler than a pavement (BUGS.md #22)
  paved: [0.62, 0.58, 0.51],
  // a car park or a pier deck on fill: worn asphalt — pale-stone 'paved' turned Treasure Island's lots white (2026-10-03)
  lot: [0.36, 0.36, 0.35],
}
/**
 * Sand is capped finer than the rest of the ground (BUGS.md #200). The bands are a per-VERTEX colour, and
 * a vertex colour is interpolated across its triangle: at the general area step (two terrain cells, 8 m at
 * best) a nine-metre wet band would be a gradient over the whole beach rather than a tide line. Four metres
 * is enough to put two or three vertices across the band, and beaches are a rounding error in the city's
 * triangle budget — there is one strip of sand in San Francisco, not a network of them.
 */
const SAND_MAX_EDGE = 4
/** metres from a path's edge that a car park stall's centre must keep: half a car's length and some room to ride */
const PATH_STALL_CLEAR = 3.4
/** a kerb bay's car stands at least this far (m, centre past kerb) out of any other street's carriageway */
const BAY_JUNCTION_CLEAR = 2.5
/** planted beds' ground: pale grey-brown bark mulch between low shrubs (the Tunnel Tops, Commons aerial) */
const BEDS: [number, number, number] = [0.47, 0.44, 0.37]
/** …and a Japanese garden's: deep moss green between clipped shrubs and stones, not mown grass (PackedArea `moss`) */
const MOSS: [number, number, number] = [0.27, 0.36, 0.18]
/** bare rock at the waterline: dark, wet */
const WET_ROCK: [number, number, number] = [0.22, 0.21, 0.2]
// Paving is grey, not white. The brighter value washed out every street it was laid in.
const PAVEMENT: [number, number, number] = [0.52, 0.51, 0.485]
const PARIS_SQUARE: [number, number, number] = [0.545, 0.53, 0.495]
const hashName = (n: string): number => { let h = 7; for (let i = 0; i < n.length; i++) h = (Math.imul(h, 31) + n.charCodeAt(i)) >>> 0; return h ^ (h >>> 13) }
/** sand's tint on the road shader's sand page (which is already sand-coloured): Ocean Beach's pale grey-tan, not gold */
const SAND_ON_PAGE: [number, number, number] = [0.64, 0.65, 0.72]
/** a paged square's tint on its page (PackedArea `surface`): weathered grey-brown boards, grey granite setts, red brick —
 *  the brick and plank pages are orange, and the colour grade saturates them further: the tints pull red DOWN against
 *  green and blue, or Ghirardelli's courts and Pier 39's deck came out bright orange (2026-10-17) */
const SURFACE_ON_PAGE: Record<'wood' | 'cobblestone' | 'brick', [number, number, number]> = {
  wood: [0.6, 0.76, 1.0], cobblestone: [0.82, 0.8, 0.78], brick: [0.5, 0.72, 0.88],
}
/** a park's foot way's surface page (public/roads/; #201's park has no concrete): asphalt, earth, gravel, boards */
const TRAIL_PAGE: Record<string, string> = {
  asphalt: 'asphalt', concrete: 'asphalt', dirt: 'dirt', ground: 'dirt', earth: 'dirt', compacted: 'dirt', grass: 'dirt',
  gravel: 'gravel', fine_gravel: 'gravel', pebblestone: 'gravel', sand: 'sand', wood: 'wood', woodchips: 'dirt',
  unpaved: 'dirt', paved: 'asphalt',
  paving_stones: 'cobblestone', sett: 'cobblestone', cobblestone: 'cobblestone', brick: 'brick',
}



/**
 * How wide the pavement is beside a street of this width.
 *
 * A fixed two metres a side is wrong at both ends. OSM's `width` is the carriageway, and on the Marais's
 * service alleys that is three metres — a single lane between two walls, with a kerb if it has one at all.
 * Giving it four metres of pavement anyway produced a street with half a lane of road down the middle of a
 * plaza, which is not what any of those streets look like.
 *
 *   under 4 m   a lane between buildings; no pavement, no kerb
 *   4 – 6 m     one lane and a step at the side
 *   6 – 9 m     two narrow lanes and a proper pavement
 *   over 9 m    a street with room for everything
 *
 * Markings agree with this by construction: the road shader only paints a centre line above a half-width of
 * 2.6 m, so exactly the streets that get two lanes here are the ones that get a line down the middle.
 */
export function pavementFor(width: number): number {
  if (width < 4.0) return 0
  if (width < 6.0) return 1.1
  if (width < 9.0) return 1.8
  return 2.4
}

/**
 * A slice of a polyline, `fromStart` metres in from one end and `fromEnd` in from the other.
 *
 * This is how a junction gets made. Every street is cut back from the node it meets, leaving a hole that the
 * junction pad fills. Without it the ribbons simply overlap: the pavement of one street runs straight across
 * the carriageway of the next, and every corner in the city has a kerb ploughing through the middle of it.
 */
function slice(points: { x: number; z: number }[], fromStart: number, fromEnd: number):
    { x: number; z: number }[] {
  const total = polyLength(points)
  const a = Math.min(fromStart, total * 0.45)
  const b = total - Math.min(fromEnd, total * 0.45)
  if (b <= a) return []
  const out: { x: number; z: number }[] = [pointOn(points, a)]
  let acc = 0
  for (let i = 1; i < points.length; i++) {
    const d = Math.hypot(points[i].x - points[i - 1].x, points[i].z - points[i - 1].z)
    if (acc + d > a && acc + d < b) out.push(points[i])
    acc += d
  }
  out.push(pointOn(points, b))
  return out
}

function polyLength(points: { x: number; z: number }[]): number {
  let t = 0
  for (let i = 1; i < points.length; i++) {
    t += Math.hypot(points[i].x - points[i - 1].x, points[i].z - points[i - 1].z)
  }
  return t
}

function pointOn(points: { x: number; z: number }[], s: number): { x: number; z: number } {
  if (s <= 0) return points[0]
  let acc = 0
  for (let i = 1; i < points.length; i++) {
    const dx = points[i].x - points[i - 1].x
    const dz = points[i].z - points[i - 1].z
    const d = Math.hypot(dx, dz)
    if (acc + d >= s) {
      const t = d === 0 ? 0 : (s - acc) / d
      return { x: points[i - 1].x + dx * t, z: points[i - 1].z + dz * t }
    }
    acc += d
  }
  return points[points.length - 1]
}


/**
 * Stamp a model into a static mesh at a position and a heading.
 *
 * Street furniture does not move, so it is baked into the tile's own mesh rather than instanced: a lamp post
 * is forty triangles and merging them costs less than a second draw call per tile would.
 */
/** how far either side of a viaduct-top walk the streets beside it keep their furniture off (the Viaduc des Arts is 12.2 m wide) */
const VIADUCT_CLEAR = 6.5
/** set while a tile's furniture is placed: points on a viaduct-top walk, where nothing of the streets' may stand */
let offDeck: ((x: number, z: number) => boolean) | null = null
/**
 * Whether a street carries wooden utility poles (SF's residential streets, the `clutter` pass) — decided in one place,
 * because the lamp loop must know it too: on those streets the light is a cobra head bolted to the poles, and a lamp post
 * of its own as well would be a second row of lights (owner, 2026-11-26, the street lamps).
 */
const poleHash = (a: number, b: number): number => ((Math.imul(a ^ Math.imul(b, 0x27d4eb2d), 0x9e3779b1) >>> 0) % 1000) / 1000
const streetHasPoles = (e: { id: number; kind?: string }, total: number): boolean => e.kind === 'residential' && total > 40 && poleHash(e.id, 11) < 0.7
/** the pavement a Paris street with `sidewalk=separate` is furnished as if it had (m) */
const SEPARATE_WALK = 2.4
/** Paris's wall consoles: the plate's height up the facade, and one per this many metres of a street-facing wall */
const WALL_LAMP_Y = 5.0
const WALL_LAMP_PITCH = 22
/** SF: a street this wide (m) or wider is an arterial and gets the taller galvanised pole (render/sf/street-lights.ts) */
const SF_ARTERIAL_WIDTH = 13

/** a tile's furniture builder, after dark → the lamp heads placed into it, for their pools of light (render/lamp-glow.ts) */
const LAMP_SINK = new WeakMap<MeshBuilder, LampLight[]>()
/** wild-posting walls placed ([x, z, heading, variant]), for finding one to photograph */
const WILD_PLACED: number[][] = []
/** the station panels placed (render/station-panels.ts), [x, z, heading], for shots */
const STATION_PANELS: number[][] = []
/**
 * A METRO ENTRANCE ON ITS OWN STAIR (owner, 2026-12-10, the Étoile, 48.874563, 2.295882: two entrances turned along the street
 * stood across the stairwell OSM maps as a ring of retaining walls). Where OSM's `highway=steps` passes within this many metres of the
 * node, the entrance is set on the stair's nearest flight, turned down it, its open end at the end nearer the node (the top, where
 * mappers put the entrance); a second node on the same flight is the same opening and is not drawn twice. 0: off.
 */
const METRO_STAIR_SNAP = 6
/** …and only onto a flight about the length of a station stair (m): a long public staircase passing by is not the entrance's. */
const METRO_STAIR_LEN: [number, number] = [2.5, 12]
if (typeof window !== 'undefined') (window as unknown as Record<string, unknown>).__stationPanels = STATION_PANELS
if (typeof window !== 'undefined') (window as unknown as Record<string, unknown>).__wildPlaced = WILD_PLACED
/** lamps placed after dark, by model, for tools/perf/lamp-count.mjs */
const LAMPS_PLACED: Record<string, number | string> = {}
if (typeof window !== 'undefined') (window as unknown as Record<string, unknown>).__lampsPlaced = LAMPS_PLACED

const MODEL_MEMO = new WeakMap<(b: MeshBuilder) => void, MeshBuilder>()
function placeModel(out: MeshBuilder, model: (b: MeshBuilder) => void, x: number, y: number, z: number,
                    heading: number): void {
  if (offDeck?.(x, z)) return
  // built once per model and copied after (a lamp post is the same lamp post every time); a closure made for one
  // placement simply misses, and the WeakMap lets it go
  let tmp = MODEL_MEMO.get(model)
  if (!tmp) { tmp = new MeshBuilder(); model(tmp); MODEL_MEMO.set(model, tmp) }
  const base = out.positions.length / 3
  const cos = Math.cos(heading)
  const sin = Math.sin(heading)
  for (let i = 0; i < tmp.positions.length; i += 3) {
    const px = tmp.positions[i]
    const py = tmp.positions[i + 1]
    const pz = tmp.positions[i + 2]
    out.positions.push(x + px * cos + pz * sin, y + py, z - px * sin + pz * cos)
    const nx = tmp.normals[i]
    const nz = tmp.normals[i + 2]
    out.normals.push(nx * cos + nz * sin, tmp.normals[i + 1], -nx * sin + nz * cos)
  }
  for (let i = 0; i < tmp.uvs.length; i++) out.uvs.push(tmp.uvs[i])
  for (let i = 0; i < tmp.colors.length; i++) out.colors.push(tmp.colors[i])
  for (const idx of tmp.indices) out.indices.push(base + idx)
  RIGID.get(out)?.push([base, tmp.positions.length / 3, x, z])
  // the ads it carries, turned with it, each picked by where the model stands (render/affiches.ts)
  if (tmp.affiches.length) {
    const here = Math.imul(Math.round(x * 7) ^ Math.imul(Math.round(z * 13), 0x9e3779b1), 0x85ebca6b) >>> 0
    for (const f of tmp.affiches) {
      out.affiches.push({ ...f, x: x + f.x * cos + f.z * sin, y: y + f.y, z: z - f.x * sin + f.z * cos,
        nx: f.nx * cos + f.nz * sin, nz: -f.nx * sin + f.nz * cos, seed: (f.seed ^ here) >>> 0, ax: x, az: z })
    }
  }
  const sink = LAMP_SINK.get(out)
  const lights = sink && LAMP_LIGHTS.get(model)
  // (a count by model, and the last one's x, z, heading as a place to photograph one)
  if (lights) { LAMPS_PLACED[model.name] = Number(LAMPS_PLACED[model.name] ?? 0) + 1; LAMPS_PLACED[`${model.name}@`] = `${Math.round(x)},${Math.round(z)},${heading.toFixed(2)}` }
  if (lights) for (const l of lights) {
    sink!.push({ x: x + l.at[0] * cos + l.at[2] * sin, z: z - l.at[0] * sin + l.at[2] * cos, h: y + l.at[1], r: l.r, warm: l.warm })
  }
}

/**
 * Models placed RIGIDLY: a builder registered here has each `placeModel` remembered (its vertices, its anchor), and
 * `drapeRigid` lifts those vertices by the ground under the ANCHOR, not each by the ground under itself. Draped vertex
 * by vertex, a stop sign standing at a kerb — where the levelled street meets the pavement and the ground steps —
 * came out sheared, its plate rolled and its letters torn (owner, 2026-10-15, Minna at Mary: "stop sign is deformed").
 */
const RIGID = new WeakMap<MeshBuilder, [number, number, number, number][]>()
function drapeRigid(out: MeshBuilder, terrain: Terrain): void {
  if (terrain.flat) return
  const pos = out.positions
  const own = new Float64Array(pos.length / 3).fill(NaN)
  for (const [start, count, x, z] of RIGID.get(out) ?? []) {
    const g = terrain.heightAt(x, z)
    for (let v = start; v < start + count; v++) own[v] = g
  }
  for (let v = 0; v < own.length; v++) pos[v * 3 + 1] += Number.isNaN(own[v]) ? terrain.heightAt(pos[v * 3], pos[v * 3 + 2]) : own[v]
}

/** retaining walls (PackedWall railing 'retaining'): how far across the wall the two grounds are read (m), the parapet over the high
 *  side, the wall's half-thickness, its buff rubble and pale coping (Montmartre's meulière, owner 2026-12-07) */
const RETAIN_PROBE = 2.2, RETAIN_PARAPET = 0.9, RETAIN_HALF = 0.3
/** a retaining wall's piece this near a bake quay wall (m) is that quay wall, drawn already (render/quays.ts); 0 draws it anyway. Paris:
 *  23 of 108 km lie within 2 m of one and barely more within 5 m, the rest (Montmartre, gardens) far off */
const RETAIN_QUAY_SKIP = 3
const RETAIN_RUBBLE: [number, number, number] = [0.66, 0.6, 0.5], RETAIN_COPING: [number, number, number] = [0.8, 0.77, 0.7]

/** A flat ribbon of the given width along a polyline: one street, one layer. */
/**
 * A polyline with no segment longer than `step`. Draped geometry is flat between its vertices, and across a
 * long segment on a hill that flat chord runs under the ground (or floats over a hollow) — which the terrain
 * occluder then hides, or which the markings, laid in short dashes that DO follow the ground, cover.
 */
export function densify(pts: { x: number; z: number }[], step = 4): { x: number; z: number }[] {
  const out = [pts[0]]
  for (let i = 1; i < pts.length; i++) {
    const L = Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z)
    const n = Math.max(1, Math.ceil(L / step))
    for (let k = 1; k <= n; k++) {
      out.push({ x: pts[i - 1].x + ((pts[i].x - pts[i - 1].x) * k) / n, z: pts[i - 1].z + ((pts[i].z - pts[i - 1].z) * k) / n })
    }
  }
  return out
}

function quadStrip(out: MeshBuilder, pts0: { x: number; z: number }[], width: number, y: number,
                   tint: [number, number, number], ground?: (x: number, z: number) => number, carriage = false, pave?: number,
                   kerb?: (x: number, z: number, ox: number, oz: number, s: number) => boolean): void {
  const pts = densify(pts0)
  const h = width / 2
  /*
   * uv.y is metres along the WHOLE way, not along each 4 m piece: restarting it every piece made the page jump at every
   * overlap, and the road shader's patches, cracks and manholes (render/road-material.ts RD) are laid in cells along it.
   * A CARRIAGEWAY also carries its half-width in the colour's alpha, for the shader's lanes.
   */
  let s = 0
  // (a PAVEMENT strip: −1 − the carriageway's half-width, for the corridor's pavement shader, render/road-material.ts PV)
  const kind = carriage ? h : pave !== undefined ? -1 - pave : 0
  for (let i = 1; i < pts.length; i++, s += Math.hypot(pts[i - 1].x - pts[i - 2].x, pts[i - 1].z - pts[i - 2].z)) {
    const a = pts[i - 1]
    const b = pts[i]
    const dx = b.x - a.x
    const dz = b.z - a.z
    const len = Math.hypot(dx, dz)
    if (len < 0.02) continue
    const nx = (-dz / len) * h
    const nz = (dx / len) * h
    // a little past each end, so consecutive segments overlap at a bend instead of leaving a notch; the
    // layer is painted rather than unioned, so overlap costs nothing
    const ex = (dx / len) * h * 0.55
    const ez = (dz / len) * h * 0.55
    /*
     * SPLIT ACROSS where the ground is not a plane under it (BUGS.md #234). Draped at its two long edges only, a
     * ~20 m wide pavement strip is a straight chord across the street; on a hillside that bows, the chord stood
     * half a metre off the ground at Green and Taylor, and everything draped on the true ground — the trees'
     * shadows — showed through it as grey lumps. Only where the middle is 0.15 m off the chord: flat streets
     * keep one quad.
     */
    let cols = 1
    if (ground) {
      const mx = (a.x + b.x) / 2
      const mz = (a.z + b.z) / 2
      const bow = Math.max(...[-0.5, 0, 0.5].map((f) => Math.abs(ground(mx + nx * f * 2 * 0.5, mz + nz * f * 2 * 0.5)
        - (ground(mx + nx, mz + nz) * (0.5 + f * 0.5) + ground(mx - nx, mz - nz) * (0.5 - f * 0.5)))))
      if (bow > 0.15) cols = Math.max(2, Math.ceil(width / 2.5))
    }
    for (let c = 0; c < cols; c++) {
      const s0 = 1 - (2 * c) / cols
      const s1 = 1 - (2 * (c + 1)) / cols
      out.quad(
        [[a.x + nx * s0 - ex, y, a.z + nz * s0 - ez], [a.x + nx * s1 - ex, y, a.z + nz * s1 - ez],
         [b.x + nx * s1 + ex, y, b.z + nz * s1 + ez], [b.x + nx * s0 + ex, y, b.z + nz * s0 + ez]],
        [0, 1, 0],
        [[h * s0, s - h * 0.55], [h * s1, s - h * 0.55], [h * s1, s + len + h * 0.55], [h * s0, s + len + h * 0.55]],
        tint, kind,
      )
      // (a carriageway's kerb flag per corner, in the green: render/road-material.ts KERB; one column, corners +h, −h, −h, +h)
      if (kerb && cols === 1) {
        const v = out.positions.length / 3 - 4
        const ux = nx / h, uz = nz / h
        const flags = [kerb(a.x, a.z, ux, uz, s), kerb(a.x, a.z, -ux, -uz, s), kerb(b.x, b.z, -ux, -uz, s + len), kerb(b.x, b.z, ux, uz, s + len)]
        for (let q = 0; q < 4; q++) if (flags[q]) out.colors[(v + q) * 4 + 1] = tint[0] + KERB_FLAG
      }
    }
  }
}

/** what a carriageway's green gains where its edge is a real kerb (render/road-material.ts reads (g − r) × 4) */
const KERB_FLAG = 0.25
/**
 * THE SHADER KERB's test (owner, 2026-12-04: "a lot of the edges of sidewalks in paris are not real edges, since the streets
 * are tangled and poorly mapped, and we don't want to draw a curb in the middle of another sidewalk"). A carriageway's edge is
 * a kerb where the street has a pavement, away from the junctions at its ends (cut back as the physical kerb is), and where
 * KERB_PROBE m beyond the edge is not some other carriageway — a street mapped beside or across it, a slip road, a tangle.
 */
const KERB_PROBE = 0.7
/** how much of a probe's distance from another carriageway's edge it must be inside to count as on it (m) */
const KERB_INSIDE = 0.2

/**
 * The kerb: a vertical face either side of the carriageway, from the road up to the pavement.
 *
 * Fifteen centimetres of geometry that does more for a street than any texture, because it gives the road an
 * edge that catches the sun on one side and falls into shadow on the other.
 */
function kerbStrip(out: MeshBuilder, pts0: { x: number; z: number }[], width: number,
                   bottom: number, top: number): void {
  const pts = densify(pts0)
  const h = width / 2
  for (let i = 1; i < pts.length; i++) {
    const a = pts[i - 1]
    const b = pts[i]
    const dx = b.x - a.x
    const dz = b.z - a.z
    const len = Math.hypot(dx, dz)
    if (len < 0.02) continue
    const ux = dx / len
    const uz = dz / len
    for (const side of [1, -1]) {
      const ox = -uz * h * side
      const oz = ux * h * side
      const p0: [number, number, number] = [a.x + ox, bottom, a.z + oz]
      const p1: [number, number, number] = [b.x + ox, bottom, b.z + oz]
      const q1: [number, number, number] = [b.x + ox, top, b.z + oz]
      const q0: [number, number, number] = [a.x + ox, top, a.z + oz]
      const order: [number, number, number][] = side > 0 ? [p0, p1, q1, q0] : [q0, q1, p1, p0]
      out.quad(order, [-uz * side, 0, ux * side],
        [[0, 0], [len / 2.4, 0], [len / 2.4, (top - bottom) / 2.4], [0, (top - bottom) / 2.4]],
        PAVEMENT, 0)
    }
  }
}

/**
 * The paved area where several streets meet: the convex hull of their mouths.
 *
 * A disc was the obvious first thing and it is wrong in a way that is very visible — streets meeting at a
 * seven-way junction splay out at angles and the wedges of ground BETWEEN them are covered by no street and
 * by no disc, so they came out as triangles of grass sitting in the middle of the road. The hull is the
 * smallest convex shape containing every street mouth, so there is nothing left between them.
 */
function junctionHull(arms: Junction['arms'], at: { x: number; z: number },
                      widen: number): { x: number; z: number }[] {
  const pts: { x: number; z: number }[] = []
  let reach = 0
  for (const a of arms) reach = Math.max(reach, a.half)
  reach = reach * 1.35 + widen + 0.4
  for (const a of arms) {
    const h = a.half + widen
    const cx = at.x + a.ux * reach
    const cz = at.z + a.uz * reach
    pts.push({ x: cx - a.uz * h, z: cz + a.ux * h })
    pts.push({ x: cx + a.uz * h, z: cz - a.ux * h })
  }
  return convexHull(pts)
}

/**
 * Is the point inside this footprint, allowing a margin so the camera stops short of the wall rather than
 * touching it? The bounding box rejects almost every building before the ray test runs.
 */
function withinRing(ring: number[], x: number, z: number, margin: number): boolean {
  let minx = Infinity; let maxx = -Infinity; let minz = Infinity; let maxz = -Infinity
  for (let i = 0; i < ring.length; i += 2) {
    if (ring[i] < minx) minx = ring[i]
    if (ring[i] > maxx) maxx = ring[i]
    if (ring[i + 1] < minz) minz = ring[i + 1]
    if (ring[i + 1] > maxz) maxz = ring[i + 1]
  }
  if (x < minx - margin || x > maxx + margin || z < minz - margin || z > maxz + margin) return false

  let hit = false
  const n = ring.length / 2
  for (let i = 0, j = n - 1; i < n; j = i++) {
    const xi = ring[2 * i]
    const zi = ring[2 * i + 1]
    const xj = ring[2 * j]
    const zj = ring[2 * j + 1]
    if ((zi > z) !== (zj > z) && x < ((xj - xi) * (z - zi)) / (zj - zi) + xi) hit = !hit
  }
  return hit
}

export { onSurface }

/** Distance from a point to a segment, for deciding which street a crossing crosses. */
function pointToSegment(p: { x: number; z: number }, a: { x: number; z: number },
                        b: { x: number; z: number }): number {
  const dx = b.x - a.x
  const dz = b.z - a.z
  const len2 = dx * dx + dz * dz
  const t = len2 === 0 ? 0 : Math.max(0, Math.min(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / len2))
  return Math.hypot(p.x - (a.x + dx * t), p.z - (a.z + dz * t))
}

const lengthOf = (pts: { x: number; z: number }[]): number => {
  let t = 0
  for (let i = 1; i < pts.length; i++) t += Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z)
  return t
}

/** Andrew's monotone chain. */
function convexHull(pts: { x: number; z: number }[]): { x: number; z: number }[] {
  const p = [...pts].sort((a, b) => (a.x - b.x) || (a.z - b.z))
  const cross = (o: { x: number; z: number }, a: { x: number; z: number }, b: { x: number; z: number }): number =>
    (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x)
  const half = (src: { x: number; z: number }[]): { x: number; z: number }[] => {
    const out: { x: number; z: number }[] = []
    for (const q of src) {
      while (out.length >= 2 && cross(out[out.length - 2], out[out.length - 1], q) <= 0) out.pop()
      out.push(q)
    }
    out.pop()
    return out
  }
  return [...half(p), ...half([...p].reverse())]
}

/** The thick white line traffic stops at, painted across a junction arm. */
function stopBar(out: MeshBuilder, x: number, z: number, ux: number, uz: number, width: number): void {
  const white: [number, number, number] = [0.88, 0.87, 0.82]
  const hx = (-uz * width) / 2
  const hz = (ux * width) / 2
  const t = 0.3                       // how thick the bar is, along the street
  out.quad(
    [[x + hx - ux * t, 0.064, z + hz - uz * t], [x - hx - ux * t, 0.064, z - hz - uz * t],
     [x - hx + ux * t, 0.064, z - hz + uz * t], [x + hx + ux * t, 0.064, z + hz + uz * t]],
    [0, 1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], white, 0,
  )
}

/**
 * A zebra crossing: bars ACROSS the direction of walking, which is along the direction of driving.
 *
 * Drawn from the footway OSM marks as a crossing, so it lands exactly where a crossing really is rather than
 * wherever two ways happen to overlap.
 */
/** The nearest carriageway to a crossing: how wide it is, and where its centre line runs. */
type Point = { x: number; z: number }
type Carriageway = { span: number; on: { a: Point; b: Point } | null }

/**
 * The part of a crossing that is actually ON the road.
 *
 * OSM draws a crossing way from pavement to pavement — sometimes from building line to building line — so
 * painting the whole thing ran zebra bars up over the kerb and out across the footway on both sides.
 *
 * Trimming an equal amount off each end is not enough, which is what was here before. A crossing is very
 * rarely centred on the carriageway it crosses: at a junction it starts at a corner, and the road's centre
 * line can sit well off the middle of the way. Trimming symmetrically then leaves bars on the pavement at
 * one end and stops short of the far kerb at the other.
 *
 * So it is clipped geometrically instead: walk the way, keep the longest run of it that lies within half a
 * carriageway of the road's centre line, and paint only that. Where no road was found, fall back to the
 * old symmetric trim, which is at least bounded.
 */
function onCarriageway(pts: Point[], road: Carriageway): Point[] {
  const len = lengthOf(pts)
  if (!road.on) {
    const trim = Math.max(0, (len - Math.min(len, road.span)) / 2)
    return slice(pts, trim, trim)
  }
  const { a, b } = road.on
  const dx = b.x - a.x
  const dz = b.z - a.z
  const d = Math.hypot(dx, dz)
  if (d < 1e-3) return slice(pts, 0, 0)
  /*
   * Across the road, or not at all. OSM maps some crossings diagonally through the middle of a junction
   * — a scramble, or a mapper's shortcut — and drawn as zebras they laid an X of stripes over the junction
   * box, overlapping the proper crossings on each arm. A zebra is painted square to the traffic; anything
   * within thirty degrees of running along the road is not one.
   */
  const cx = pts[pts.length - 1].x - pts[0].x
  const cz = pts[pts.length - 1].z - pts[0].z
  const cl = Math.hypot(cx, cz)
  if (cl < 1e-3 || Math.abs((cx * dx + cz * dz) / (cl * d)) > 0.5) return []
  // unit normal of the road: distance along it is what says which side of the kerb a point is on
  const nx = -dz / d
  const nz = dx / d
  /*
   * Then painted SQUARE across the road, kerb to kerb, through the point where the footway crosses the
   * road's centre line — not along the footway. OSM's crossings are drawn at whatever angle the mapper
   * clicked, often from a corner, and painted along the way the bars came out slanted and ran up over the
   * kerb at one end while stopping short of the other. A painted crossing is square to the traffic.
   */
  let best = Infinity
  let cx0 = pts[0].x
  let cz0 = pts[0].z
  for (let i = 1; i < pts.length; i++) {
    const p = pts[i - 1]
    const q = pts[i]
    const op = (p.x - a.x) * nx + (p.z - a.z) * nz
    const oq = (q.x - a.x) * nx + (q.z - a.z) * nz
    if (op === oq) continue
    const f = Math.max(0, Math.min(1, op / (op - oq)))
    const x = p.x + (q.x - p.x) * f
    const z = p.z + (q.z - p.z) * f
    const off = Math.abs((x - a.x) * nx + (z - a.z) * nz)
    if (off < best) { best = off; cx0 = x; cz0 = z }
  }
  if (best > road.span) return []
  // onto the centre line itself, then out to each kerb, a little short of it
  const along = ((cx0 - a.x) * dx + (cz0 - a.z) * dz) / d
  const ox = a.x + (dx / d) * along
  const oz = a.z + (dz / d) * along
  const half = Math.max(0.8, road.span / 2 - 0.5)
  return [{ x: ox - nx * half, z: oz - nz * half }, { x: ox + nx * half, z: oz + nz * half }]
}

function zebra(out: MeshBuilder, pts: { x: number; z: number }[], width: number, bar = 0.52, gap = 0.48): void {
  const white: [number, number, number] = [0.88, 0.87, 0.82]
  let travelled = 0
  for (let i = 1; i < pts.length; i++) {
    const a = pts[i - 1]
    const b = pts[i]
    const dx = b.x - a.x
    const dz = b.z - a.z
    const len = Math.hypot(dx, dz)
    if (len < 0.05) continue
    const ux = dx / len
    const uz = dz / len
    const hx = (-uz * width) / 2
    const hz = (ux * width) / 2
    let t = 0
    while (t < len) {
      const phase = (travelled + t) % (bar + gap)
      if (phase < bar) {
        const seg = Math.max(1e-3, Math.min(bar - phase, len - t))
        const x0 = a.x + ux * t
        const z0 = a.z + uz * t
        const x1 = a.x + ux * (t + seg)
        const z1 = a.z + uz * (t + seg)
        out.quad(
          [[x0 + hx, 0.064, z0 + hz], [x0 - hx, 0.064, z0 - hz],
           [x1 - hx, 0.064, z1 - hz], [x1 + hx, 0.064, z1 + hz]],
          [0, 1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], white, 0,
        )
        t += seg
      } else {
        // never zero: a phase that lands exactly on the boundary makes this loop stop advancing, which
        // hangs the tab rather than drawing anything
        t += Math.max(1e-3, bar + gap - phase)
      }
    }
    travelled += len
  }
}

/**
 * Painted road markings, as their own thin quads offset from a street's centre line.
 *
 * `on`/`period` give the dash: 3 m of paint every 9 m for a centre line, or on = period for a solid edge
 * line. Drawn as geometry rather than in the asphalt shader because the road surface is now a single unioned
 * polygon with no notion of which street any given square metre belongs to.
 */
/** San Francisco's transit-only red */
const BUS_RED: [number, number, number] = [0.46, 0.14, 0.12]
const BIKE_GREEN: [number, number, number] = [0.27, 0.52, 0.3]
const RAINBOW: [number, number, number][] = [[0.82, 0.12, 0.12], [0.92, 0.48, 0.1], [0.95, 0.85, 0.15], [0.15, 0.6, 0.25], [0.15, 0.35, 0.8], [0.45, 0.2, 0.6]]

/**
 * The page a CARRIAGEWAY is drawn with. A concrete street (OSM `surface=concrete`: some 1600 of San Francisco's ways —
 * Mason on Nob Hill, many service lanes) is drawn as road, not on the concrete page: that page is the pavement's,
 * and the street vanished into its own sidewalks (owner, 2026-10-15: "Mason street … displays as sidewalk texture").
 * Only the drawing: the ride still reads the surface OSM gives (rolling resistance, graph.ts).
 */
function drawnSurface(e: { surface: string; foot?: boolean }): string {
  return !e.foot && e.surface === 'concrete' ? 'asphalt' : e.surface
}

/** A street's own height (its baked profile) at the point of it nearest (x, z). */
function heightOnEdge(e: { points: number[]; heights?: number[] }, x: number, z: number): number | null {
  const h = e.heights
  if (!h) return null
  const p = e.points
  let best = Infinity, y: number | null = null
  for (let i = 1; i < p.length / 2; i++) {
    const ax = p[2 * i - 2], az = p[2 * i - 1], bx = p[2 * i], bz = p[2 * i + 1]
    const dx = bx - ax, dz = bz - az, l2 = dx * dx + dz * dz || 1e-9
    const t = Math.max(0, Math.min(1, ((x - ax) * dx + (z - az) * dz) / l2))
    const d = Math.hypot(ax + dx * t - x, az + dz * t - z)
    if (d < best) { best = d; y = h[i - 1] + (h[i] - h[i - 1]) * t }
  }
  return y
}

/** A point `s` metres along a polyline, and the unit direction there. */
function alongLine(pts: { x: number; z: number }[], s: number): { x: number; z: number; ux: number; uz: number } {
  let left = Math.max(0, s)
  for (let i = 1; i < pts.length; i++) {
    const a = pts[i - 1], b = pts[i], L = Math.hypot(b.x - a.x, b.z - a.z) || 1e-6
    if (left <= L || i === pts.length - 1) {
      const t = Math.min(1, left / L)
      return { x: a.x + (b.x - a.x) * t, z: a.z + (b.z - a.z) * t, ux: (b.x - a.x) / L, uz: (b.z - a.z) / L }
    }
    left -= L
  }
  return { x: pts[0].x, z: pts[0].z, ux: 1, uz: 0 }
}

/**
 * Paris's yellow ZIGZAG along the kerb at a bus stop (Region.roadPaint): from `s0` to `s1` metres along the line, `offset`
 * metres to its left (negative: right), peaks `amp` either side, a stroke every `step` metres.
 */
function zigzag(out: MeshBuilder, pts: { x: number; z: number }[], s0: number, s1: number, offset: number, y: number,
                amp: number, step: number, colour: [number, number, number]): void {
  const w = 0.07
  for (let s = s0, k = 0; s < s1 - 1e-6; s += step, k++) {
    const a = alongLine(pts, s), b = alongLine(pts, Math.min(s1, s + step))
    const oa = offset + (k % 2 === 0 ? -amp : amp), ob = offset + (k % 2 === 0 ? amp : -amp)
    const pa = { x: a.x - a.uz * oa, z: a.z + a.ux * oa }, pb = { x: b.x - b.uz * ob, z: b.z + b.ux * ob }
    const dx = pb.x - pa.x, dz = pb.z - pa.z, L = Math.hypot(dx, dz) || 1e-6, nx = -dz / L * w, nz = dx / L * w
    out.quad([[pa.x - nx, y, pa.z - nz], [pb.x - nx, y, pb.z - nz], [pb.x + nx, y, pb.z + nz], [pa.x + nx, y, pa.z + nz]],
      [0, 1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], colour, 0)
  }
}

/**
 * BUS painted across a Paris bus lane: three letters side by side across the lane, stretched 2.4 m along it so a driver
 * reads them foreshortened, in strokes (a glyph is lines in a unit box: x across to the driver's right, y ahead).
 */
const BUS_GLYPHS: [number, number, number, number][][] = [
  [[0, 0, 0, 1], [0, 1, 0.7, 1], [0.7, 1, 0.9, 0.85], [0.9, 0.85, 0.9, 0.65], [0.9, 0.65, 0.7, 0.5], [0, 0.5, 0.7, 0.5],
    [0.7, 0.5, 1, 0.35], [1, 0.35, 1, 0.15], [1, 0.15, 0.8, 0], [0.8, 0, 0, 0]],
  [[0, 1, 0, 0.2], [0, 0.2, 0.2, 0], [0.2, 0, 0.8, 0], [0.8, 0, 1, 0.2], [1, 0.2, 1, 1]],
  [[1, 0.9, 0.8, 1], [0.8, 1, 0.2, 1], [0.2, 1, 0, 0.85], [0, 0.85, 0, 0.62], [0, 0.62, 0.2, 0.5], [0.2, 0.5, 0.8, 0.5],
    [0.8, 0.5, 1, 0.38], [1, 0.38, 1, 0.15], [1, 0.15, 0.8, 0], [0.8, 0, 0.2, 0], [0.2, 0, 0, 0.1]],
]
function busWord(out: MeshBuilder, pts: { x: number; z: number }[], s: number, offset: number, ahead: boolean): void {
  const m = alongLine(pts, s)
  const dir = ahead ? 1 : -1
  // forward, and the driver's right (the left normal of the line is (−uz, ux))
  const fx = m.ux * dir, fz = m.uz * dir
  const rx = fz, rz = -fx
  const cx = m.x - m.uz * offset, cz = m.z + m.ux * offset
  const at = (letter: number, gx: number, gy: number): [number, number] => {
    const a = (letter - 1) * 0.95 + (gx - 0.5) * 0.7
    const f = gy * 2.4 - 1.2
    return [cx + rx * a + fx * f, cz + rz * a + fz * f]
  }
  const w = 0.07
  BUS_GLYPHS.forEach((g, letter) => {
    for (const [x0, y0, x1, y1] of g) {
      const [ax, az] = at(letter, x0, y0), [bx, bz] = at(letter, x1, y1)
      const dx = bx - ax, dz = bz - az, L = Math.hypot(dx, dz) || 1e-6, nx = -dz / L * w, nz = dx / L * w
      out.quad([[ax - nx, 0.065, az - nz], [bx - nx, 0.065, bz - nz], [bx + nx, 0.065, bz + nz], [ax + nx, 0.065, az + nz]],
        [0, 1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], [0.86, 0.85, 0.79], 0)
    }
  })
}

function dashedLine(out: MeshBuilder, pts: { x: number; z: number }[], offset: number, y: number,
                    width: number, on: number, period: number,
                    white: [number, number, number] = [0.86, 0.85, 0.79]): void {
  let travelled = 0
  for (let i = 1; i < pts.length; i++) {
    const a = pts[i - 1]
    const b = pts[i]
    const dx = b.x - a.x
    const dz = b.z - a.z
    const len = Math.hypot(dx, dz)
    if (len < 0.02) continue
    const ux = dx / len
    const uz = dz / len
    const ox = (-dz / len) * offset
    const oz = (dx / len) * offset
    let t = 0
    while (t < len) {
      const phase = (travelled + t) % period
      if (phase < on) {
        const seg = Math.max(1e-3, Math.min(on - phase, len - t))
        const x0 = a.x + ux * t + ox
        const z0 = a.z + uz * t + oz
        const x1 = a.x + ux * (t + seg) + ox
        const z1 = a.z + uz * (t + seg) + oz
        /*
         * A wide band (Market's red centre lanes, 6.6 m; a painted busway) is cut ACROSS into strips of at most 1.2 m:
         * the marking is draped vertex by vertex, and across 6 m with only its two edges sampled it hung flat as a chord
         * under the crown of the road between them — the road showed through it in torn patches (owner, 2026-10-06,
         * Market at 6th: "red pavement looks bad here").
         */
        const strips = Math.max(1, Math.ceil(width / 1.2))
        for (let k = 0; k < strips; k++) {
          const f0 = -0.5 + k / strips, f1 = -0.5 + (k + 1) / strips
          const a0x = -uz * width * f0, a0z = ux * width * f0, a1x = -uz * width * f1, a1z = ux * width * f1
          out.quad(
            [[x0 + a1x, y, z0 + a1z], [x0 + a0x, y, z0 + a0z], [x1 + a0x, y, z1 + a0z], [x1 + a1x, y, z1 + a1z]],
            [0, 1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], white, 0,
          )
        }
        t += seg
      } else {
        t += Math.max(1e-3, period - phase)   // see the note in `zebra`: a zero step hangs the tab
      }
    }
    travelled += len
  }
}

interface Tile {
  meshes: Mesh[]
  /** each layer's meshes, built and dropped by the layer's own range */
  layers: Map<string, Mesh[]>
}

/**
 * The stencil bit the group-0 ground (distant grid, skirt, sea, the base surface) writes wherever it draws. The
 * skyline stand-ins (landmarks.ts) are drawn last in group 0 at a fake depth of SKYLINE_R, nearer than most of
 * that ground, so the depth test alone let their sunk feet show through it below the horizon; they draw only
 * where this bit is still clear — over sky, never over ground.
 */
export const GROUND_STENCIL = 1

/** Make a ground material in group 0 mark GROUND_STENCIL wherever it draws. */
export function markGroundStencil(mat: Material): void {
  const st = mat.stencil
  st.enabled = true
  st.func = Constants.ALWAYS
  st.funcRef = GROUND_STENCIL
  st.funcMask = 0xff
  st.mask = 0xff
  st.opStencilFail = Constants.KEEP
  st.opDepthFail = Constants.KEEP
  st.opStencilDepthPass = Constants.REPLACE
}

/**
 * Babylon clears depth between rendering groups by default, but the whole ground scheme depends on it, so it
 * is stated here rather than assumed — a future change to the default would otherwise bring the shimmer back
 * with nothing to point at.
 */
export function setupGroundLayers(scene: Scene): void {
  for (const g of [GROUP.areas, GROUP.road, GROUP.walk]) {
    scene.setRenderingAutoClearDepthStencil(g, true, true, false)
  }
}

/**
 * The whole city's ground, once, as a coarse mesh.
 *
 * The streamed tiles cover about six hundred metres around the rider, which is plenty for the street they
 * are on and not nearly enough for the horizon: on a hill, everything further out — the trees, the distant
 * buildings — stood in mid-air with the sky behind it, because the ground they were standing on had not
 * been built. This is the ground under all of it, at half the grid's resolution, drawn behind everything.
 *
 * It costs one mesh of a few thousand triangles and it is what gives a hilly city a skyline.
 */
/*
 * WHERE THE GROUND HAS TO BE DRAWN: the bbox of everything that is actually built, not the rideable box.
 *
 * BUGS.md #225 (owner, 2026-09-24: "I can see at least 20 buildings THROUGH the hill... on the other side of
 * the hill", at 37.850150,-122.480760 — Sausalito, which he then asked for detail in, because that is where
 * the Golden Gate Bridge lands: "we'll need detail there so people can bike over the bridge").
 *
 * Both ground passes below used `pkg.box` plus a flat 1500 m. That is the RIDEABLE box, and in San Francisco
 * it is a different rectangle from the one the bake fills: the detail box reaches 1000 m further north, and
 * Overpass returns whole ways, so content spills further still. Measured on the baked package:
 *
 *            occluder reached      content reaches
 *   north        6100                  7491     1391 m of built ground with NO occluder over it
 *   south       -5100                 -6043      943 m the same, over Daly City
 *   east         9300                  4661     4639 m of occluder over empty bay
 *
 * Buildings draw in GROUP.building = 3 and the ground in GROUP.base = 0, and Babylon CLEARS THE DEPTH BUFFER
 * BETWEEN RENDERING GROUPS, so terrain cannot hide a building on its own — this occluder mesh is the only
 * thing that does. Past its edge every building behind a hill shows through it. Sausalito's buildings sit at
 * z 6366, 266 m outside it.
 *
 * The bounds are the UNION of the old box + 1500 and the content + 400, never just the content: the baked
 * terrain grid runs east to 17620, so dropping the east strip to where the buildings stop would leave the
 * ground undrawn from 5061 out to the grid's edge — and the skirt below only starts BEYOND the grid, so
 * nothing would cover it. Oakland's shoreline is in that strip and is visible from the Bay Bridge deck, a
 * tier-1 route. The union costs about 29% more ground than the constant did and strictly grows coverage, so
 * it cannot take anything away that was drawing before.
 *
 * Self-maintaining: no city's ground bounds can drift from its content again, and no re-bake is needed to
 * pick it up, because it is measured from the package that is already loaded.
 */
function contentBounds(pkg: CityPackage): { x0: number; x1: number; z0: number; z1: number } | null {
  const B = pkg.box
  const BOX = 1500
  const box = B ? { x0: B.x0 - BOX, x1: B.x1 + BOX, z0: B.z0 - BOX, z1: B.z1 + BOX } : null
  const c = (pkg as CityPackage & CityMeta).contentBox
  if (!c) return box
  // a hill just BEHIND the last building still has to occlude it, so carry on a little past the content
  const PAD = 400
  const grown = { x0: c.x0 - PAD, x1: c.x1 + PAD, z0: c.z0 - PAD, z1: c.z1 + PAD }
  return box === null ? grown : {
    x0: Math.min(grown.x0, box.x0), x1: Math.max(grown.x1, box.x1),
    z0: Math.min(grown.z0, box.z0), z1: Math.max(grown.z1, box.z1),
  }
}


/**
 * THE SEA BEYOND THE TILES (appearance audit, 2026-10-02): water is drawn by the tiles, so past the ring of built
 * tiles the ocean and the bay were the distant GROUND — grass-coloured — and the Pacific off Ocean Beach read as a
 * green field with a strip of water along the shore. One flat plane at the package's sea level, a little under it so
 * the tiles' own water wins where both are drawn, in the distant ground's group: the land stands above it and hides
 * it by depth, and everywhere the ground is below the sea — the bed the bake flattened — the sea shows.
 */
function distantSea(scene: Scene, pkg: CityPackage): Mesh | null {
  const t = pkg.terrain
  const sea = (pkg as CityPackage & CityMeta).sea ?? pkg.seaLevel
  if (!t || sea === null || sea === undefined) return null
  const PAD = 3000
  const SIZE = 2000
  const x0 = t.x0 - PAD, z0 = t.z0 - PAD
  const x1 = t.x0 + (t.cols - 1) * t.step + PAD, z1 = t.z0 + (t.rows - 1) * t.step + PAD
  const y = sea - 0.3
  const pos: number[] = [], nrm: number[] = [], idx: number[] = []
  for (let z = z0; z < z1; z += SIZE) {
    for (let x = x0; x < x1; x += SIZE) {
      const n = pos.length / 3
      const xa = Math.min(x + SIZE, x1), za = Math.min(z + SIZE, z1)
      pos.push(x, y, z, xa, y, z, xa, y, za, x, y, za)
      nrm.push(0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0)
      idx.push(n, n + 1, n + 2, n, n + 2, n + 3)
    }
  }
  const vd = new VertexData()
  vd.positions = pos
  vd.normals = nrm
  vd.indices = idx
  const m = new Mesh('ground:sea', scene)
  vd.applyToMesh(m)
  m.material = waterMaterial(scene)
  markGroundStencil(m.material)
  m.renderingGroupId = GROUP.base
  m.isPickable = false
  return m
}

/** a coarse post beside a river post stands this far over the river's clamp (m): just under the water's sheet, never through it */
export const DISTANT_BANK_LIFT = 0
/** the distant ground's posts round a way in a cut go under it: on/off, how far under the coarse surface a way must run, how far out
 *  its posts go down, and how far under the way's level (m) — distantGround, UNDER A CUT */
export const DISTANT_CUT = true, DISTANT_CUT_MIN = 0.5, DISTANT_CUT_REACH = 8, DISTANT_CUT_SINK = 0.5
/** the distant ground's chunks, for sinkDistantUnder: the grid, chunk size in posts, and each chunk's vertex per post */
let distantChunks: { t: PackedTerrain; per: number; chunks: Map<string, { m: Mesh; c0: number; r0: number; W: number; id: Int32Array; pos: Float32Array }> } | null = null
/**
 * UNDER A CUT (2026-11-27, owner: grass banks and holes in the Avenue de New York's trench by the Place de Varsovie). The distant
 * ground is drawn under the tiles' own ground, and a 20 m cell spanning a trench's 4–5 m step stood over the trench's floor and drew
 * across it as a broad grass bank in front of the trench's walls. As each tile's ways arrive, every way that runs DISTANT_CUT_MIN m or
 * more under the coarse surface (a trench, a cut down to a tunnel's mouth, a sunken port) takes the distant posts within
 * DISTANT_CUT_REACH m of it down to DISTANT_CUT_SINK m under its own level, so no cell crosses it above its floor (the river's rule,
 * distantGround UNDER THE RIVER). Not tunnels (under the ground, not in it) or bridges.
 */
function sinkDistantUnder(edges: readonly PackedEdge[]): void {
  const D = distantChunks
  if (!DISTANT_CUT || !D) return
  const { t, per } = D, H = t.heights
  const coarse = (x: number, z: number): number => {
    const fc = Math.max(0, Math.min(t.cols - 1.001, (x - t.x0) / t.step)), fr = Math.max(0, Math.min(t.rows - 1.001, (z - t.z0) / t.step))
    const c = Math.floor(fc), r = Math.floor(fr), u = fc - c, v = fr - r, i = r * t.cols + c
    return (H[i] * (1 - u) + H[i + 1] * u) * (1 - v) + (H[i + t.cols] * (1 - u) + H[i + t.cols + 1] * u) * v
  }
  const R = Math.ceil(DISTANT_CUT_REACH / t.step), dirty = new Set<{ m: Mesh; pos: Float32Array }>()
  for (const e of edges) {
    if (!e.heights?.length || e.bridge || (e.tunnel && !e.cut)) continue
    const pts = unpackPoints(e.points)
    for (let i = 1; i < pts.length; i++) {
      const a = pts[i - 1], b = pts[i], n = Math.max(1, Math.ceil(Math.hypot(b.x - a.x, b.z - a.z) / (t.step / 2)))
      for (let j = 0; j <= n; j++) {
        const f = j / n, x = a.x + (b.x - a.x) * f, z = a.z + (b.z - a.z) * f, h = e.heights[i - 1] + (e.heights[i] - e.heights[i - 1]) * f
        if (h > coarse(x, z) - DISTANT_CUT_MIN) continue
        const c0 = Math.floor((x - t.x0) / t.step), r0 = Math.floor((z - t.z0) / t.step)
        for (let r = r0 - R + 1; r <= r0 + R; r++) for (let c = c0 - R + 1; c <= c0 + R; c++) {
          // (a post on a chunk's edge is a vertex of each chunk it bounds)
          for (const [kc, kr] of [[Math.floor(c / per), Math.floor(r / per)], [Math.floor(c / per) - 1, Math.floor(r / per)], [Math.floor(c / per), Math.floor(r / per) - 1], [Math.floor(c / per) - 1, Math.floor(r / per) - 1]]) {
            const ch = D.chunks.get(`${kc},${kr}`)
            if (!ch || c < ch.c0 || r < ch.r0 || c - ch.c0 >= ch.W || r > ch.r0 + per) continue
            const vi = ch.id[(r - ch.r0) * ch.W + (c - ch.c0)]
            if (vi === undefined || vi < 0 || ch.pos[vi * 3 + 1] <= h - DISTANT_CUT_SINK) continue
            ch.pos[vi * 3 + 1] = h - DISTANT_CUT_SINK
            dirty.add(ch)
          }
        }
      }
    }
  }
  for (const ch of dirty) ch.m.setVerticesData(VertexBuffer.PositionKind, ch.pos, false)
}
function distantGround(scene: Scene, terrain: Terrain, pkg: CityPackage, assets: string): Mesh | null {
  const t = groundGrid(pkg.terrain)
  if (!t) return null
  const out = new MeshBuilder()
  // full resolution, the same grid as the depth occluder: at half resolution the drawn ground ran lower than
  // the occluder on slopes, and buildings beyond the box stood on nothing, their bases hidden (user report)
  const stride = 1
  const step = t.step * stride
  /*
   * BUGS.md #164/#169/#179: bounded to the rideable box + margin, exactly like `groundOccluder` below is
   * already bounded — the occluder was never the expensive one. This loop had NO such bound, so it walked
   * the WHOLE baked terrain grid (San Francisco: 2 588 651 samples) at full resolution on every load, one
   * `quad()` per cell. Measured: `new City(...)` — almost entirely this call — took 86 s and grew the heap by
   * 2.5 GB on its own (`window.__marks`, `city` stage), dwarfing every other load stage combined (a few
   * hundred ms each) and the per-tile `bring()` chain that was the original suspect (93 ms total over 121
   * tiles, see `window.__bringStats()`). The margin matches the occluder's so the two keep meeting past the
   * box edge; the skirt below still carries the ground on out to the horizon beyond that.
   */
  const box = contentBounds(pkg)
  const boxMargin = 0
  /*
   * In 800 m chunks, one vertex per grid point (BUGS.md #242, the iPhone's memory). It was one mesh of four
   * vertices a cell — 3.8 million in San Francisco, 198 MB of vertex buffers, drawn whole every frame — built
   * in one set of JS number arrays. The normal and colour are the same everywhere, so a point shared by four
   * cells is the same vertex; the uvs are world metres from the grid's corner rather than each cell's own
   * 0..step, which is the same page wherever `ROAD_PAGE_METRES` divides the step and seamless where it does not.
   */
  const mat = roadMaterial(scene, pkg.ground, assets)
  const CHUNK = 800
  const per = Math.max(1, Math.round(CHUNK / step))
  const inBox = (c: number, r: number): boolean => {
    const x = t.x0 + c * t.step
    const z = t.z0 + r * t.step
    return !(box && (x + step < box.x0 - boxMargin || x > box.x1 + boxMargin
      || z + step < box.z0 - boxMargin || z > box.z1 + boxMargin))
  }
  /*
   * UNDER THE RIVER (2026-11-15, owner: "ground still peeks out over the seine", "on both sides of the island"): this coarse mesh is
   * drawn under the tiles' own ground everywhere, and a 20 m cell spanning a bank sloped from the bank down to the riverbed through
   * the water's sheet — straight-edged green patches standing out of the Seine. A post in the river takes the river's clamp
   * (Terrain.river), and a post beside one goes down to it too, so no cell crosses the water above its sheet.
   */
  const rc = terrain.river
  const clampAt = (c: number, r: number): number => {
    const h = t.heights[r * t.cols + c]
    return rc ? rc(t.x0 + c * t.step, t.z0 + r * t.step, h) : h
  }
  /*
   * UNDER A CUT (2026-11-27, owner: grass banks and holes in the Avenue de New York's trench by the Place de Varsovie). The same rule
   * as the river's: a 20 m cell spanning a trench's 4–5 m step stood over the trench's floor and drew across it, over the tiles' own
   * ground, as a broad grass bank in front of the trench's walls. Every way that runs DISTANT_CUT_MIN m or more under the coarse
   * surface (a trench, a cut down to a tunnel's mouth, a sunken port) takes the posts within DISTANT_CUT_REACH m of it down to
   * DISTANT_CUT_SINK m under its own level, so no cell crosses it above its floor. Not tunnels (under the ground, not in it) or bridges.
   */
  const distantY = (c: number, r: number): number => distantY0(c, r)
  const distantY0 = (c: number, r: number): number => {
    const own = clampAt(c, r)
    if (!rc) return own
    let y = own
    for (let dr = -1; dr <= 1; dr++) for (let dc = -1; dc <= 1; dc++) {
      if ((!dr && !dc) || c + dc < 0 || r + dr < 0 || c + dc >= t.cols || r + dr >= t.rows) continue
      const raw = t.heights[(r + dr) * t.cols + c + dc], cl = clampAt(c + dc, r + dr)
      if (cl < raw - 0.01) y = Math.min(y, cl + DISTANT_BANK_LIFT)
    }
    return y
  }
  let cells = 0
  distantChunks = { t, per, chunks: new Map() }
  for (let r0 = 0; r0 + stride < t.rows; r0 += per * stride) {
    for (let c0 = 0; c0 + stride < t.cols; c0 += per * stride) {
      const r1 = Math.min(r0 + per * stride, t.rows - 1)
      const c1 = Math.min(c0 + per * stride, t.cols - 1)
      const W = c1 - c0 + 1
      const id = new Int32Array(W * (r1 - r0 + 1)).fill(-1)
      const pos: number[] = []
      const idx: number[] = []
      const v = (c: number, r: number): number => {
        const k = (r - r0) * W + (c - c0)
        if (id[k] < 0) {
          id[k] = pos.length / 3
          pos.push(t.x0 + c * t.step, distantY(c, r), t.z0 + r * t.step)
        }
        return id[k]
      }
      for (let r = r0; r < r1; r += stride) {
        for (let c = c0; c < c1; c += stride) {
          if (!inBox(c, r)) continue
          // MeshBuilder.quad's winding for these corners facing up
          const a = v(c, r), b = v(c + stride, r), cc = v(c + stride, r + stride), d = v(c, r + stride)
          idx.push(a, b, cc, a, cc, d)
          cells++
        }
      }
      if (idx.length === 0) continue
      const n = pos.length / 3
      const vd = new VertexData()
      vd.positions = new Float32Array(pos)
      vd.normals = new Float32Array(n * 3)
      vd.uvs = new Float32Array(n * 2)
      vd.colors = new Float32Array(n * 4)
      for (let i = 0; i < n; i++) {
        vd.normals[i * 3 + 1] = 1
        vd.uvs[i * 2] = pos[i * 3] - t.x0
        vd.uvs[i * 2 + 1] = pos[i * 3 + 2] - t.z0
        vd.colors.set([0.5, 0.5, 0.5, 0], i * 4)
      }
      vd.indices = n > 65535 ? new Uint32Array(idx) : new Uint16Array(idx)
      const m = new Mesh(`ground:distant:${c0},${r0}`, scene)
      vd.applyToMesh(m)
      distantChunks.chunks.set(`${c0 / per},${r0 / per}`, { m, c0, r0, W, id, pos: vd.positions as Float32Array })
      m.geometry?.clearCachedData()
      m.material = mat
      markGroundStencil(mat)
      m.renderingGroupId = GROUP.base
      m.isPickable = false
      // (static: frozen, so render/static-cull.ts can leave it out of Babylon's per-mesh walk when out of view, 2026-12-09)
      m.freezeWorldMatrix()
    }
  }
  plog('distantGround cells', cells)
  /*
   * And a skirt beyond the grid's edge: 3 km out, flat at the edge's own height. The terrain stops where the
   * bake stopped sampling it, and where the edge is on a hill (Belleville to the north, the Montagne
   * Sainte-Geneviève to the south) the ground ended as a green slab against the sky, seen down every street
   * that points that way (user report). Carried out level, it runs on into the haze.
   */
  const far = 3000
  const x1 = t.x0 + (t.cols - 1) * t.step
  const z1 = t.z0 + (t.rows - 1) * t.step
  const hAt = (c: number, r: number): number => t.heights[r * t.cols + c]
  const skirt = (a: [number, number, number], b: [number, number, number], ox: number, oz: number): void => {
    out.quad([a, b, [b[0] + ox, b[1], b[2] + oz], [a[0] + ox, a[1], a[2] + oz]], [0, 1, 0],
      [[0, 0], [step, 0], [step, far], [0, far]], [0.5, 0.5, 0.5], 0)
  }
  for (let c = 0; c + 1 < t.cols; c++) {
    const xa = t.x0 + c * t.step
    const xb = xa + t.step
    skirt([xa, hAt(c, 0), t.z0], [xb, hAt(c + 1, 0), t.z0], 0, -far)
    skirt([xa, hAt(c, t.rows - 1), z1], [xb, hAt(c + 1, t.rows - 1), z1], 0, far)
  }
  for (let r = 0; r + 1 < t.rows; r++) {
    const za = t.z0 + r * t.step
    const zb = za + t.step
    skirt([t.x0, hAt(0, r), za], [t.x0, hAt(0, r + 1), zb], -far, 0)
    skirt([x1, hAt(t.cols - 1, r), za], [x1, hAt(t.cols - 1, r + 1), zb], far, 0)
  }
  // the four corners
  for (const [cx, cz, c, r, sx, sz] of [[t.x0, t.z0, 0, 0, -1, -1], [x1, t.z0, t.cols - 1, 0, 1, -1],
    [t.x0, z1, 0, t.rows - 1, -1, 1], [x1, z1, t.cols - 1, t.rows - 1, 1, 1]] as const) {
    const h = hAt(c, r)
    out.quad([[cx, h, cz], [cx + sx * far, h, cz], [cx + sx * far, h, cz + sz * far], [cx, h, cz + sz * far]], [0, 1, 0],
      [[0, 0], [far, 0], [far, far], [0, far]], [0.5, 0.5, 0.5], 0)
  }
  void terrain
  const m = new Mesh('ground:distant:skirt', scene)
  out.toVertexData().applyToMesh(m)
  m.geometry?.clearCachedData()
  m.material = mat
  markGroundStencil(mat)
  m.renderingGroupId = GROUP.base
  m.isPickable = false
  m.alwaysSelectAsActiveMesh = true
  return m
}

/**
 * The ground again, as DEPTH ONLY, drawn first among the buildings.
 *
 * The ground is painted in ordered layers and the depth buffer is cleared before the buildings draw —
 * which is what ends the z-fighting, and also means nothing solid can ever be hidden BY the ground. On a
 * flat city that never shows. With real terrain it does: a building beyond the crest of a hill, the lock
 * house down in the Bassin de l'Arsenal below the quay, a tree on the far side of a rise — each drew on top
 * of the ground that stands in front of it.
 *
 * So the terrain is drawn once more into the depth buffer, and no colour, at the start of the buildings'
 * group. It is sunk 0.6 m below the real surface, so it never clips anything standing ON the ground — a
 * kerb, a foot, a car's wheel — but it still hides whatever is behind a rise or below the lip of a quay.
 */
/** the occluder's chunks, rebuilt from the fine ground as tiles bring it and back to coarse as they drop it */
export interface GroundOccluder {
  /** a tile's fine ground came or went: its chunk is rebuilt */
  mark(tx: number, tz: number): void
  /** rebuild what was marked, for at most `ms` (at least one chunk) */
  update(ms: number): void
}

/** the ground occluder's depth below the drawn ground (see groundOccluder) */
const OCC_SINK = 0.6
/** at a crest the sink shrinks by convexity x gain, never below the minimum */
const OCC_CREST_PROBE = 8
const OCC_CREST_GAIN = 4
const OCC_CREST_MIN_SINK = 0.05
/**
 * The finest lattice the occluder takes over a fine tile, metres. The quays' 1 m detail ground (tools/bake.ts QD_STEP)
 * made the occluder 16x denser there — 1.8M triangles a copy, three copies, 5.4M of the frame along the Seine (2026-11-06).
 * Under a coarser lattice each post sinks to the LOWEST ground within one cell of it (sampled at the tile's own step), so
 * a chord across a quay wall stays under the lower quay instead of hiding it.
 */
const OCC_MIN_STEP = 4

function groundOccluder(scene: Scene, pkg: CityPackage, drop = 0, fine?: Terrain): GroundOccluder | null {
  const t = groundGrid(pkg.terrain)
  if (!t) return null
  /*
   * Over water the occluder goes down to just under the river's surface (its lowest bank less the region's
   * drop, as the water is drawn), and nowhere else. It used to sink ten metres at every grid point within a
   * cell of any water — a 20 m band all along the Seine where nothing was hidden, so buildings down on the
   * quay drew over the slope in front of them ("floating" buildings) and the river showed through paving
   * (user reports). Cells that straddle a bank are subdivided to 2 m, so the step at the bank is sharp.
   */
  const water = wholeWater(pkg).map((a) => {
    const ring = unpackPoints(a.ring)
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    // the islands are holes in the river: land, not water (the Île de la Cité counted as river without them)
    return { ring, holes: (a.holes ?? []).map(unpackPoints), x0, x1, z0, z1, level: 0 }
  })
  const terrain = new Terrain(t)
  // one level per river, as the bake gave its pieces (city/package.ts waterLevels)
  const levels = waterLevels(wholeWater(pkg), (x, z) => terrain.heightAt(x, z), drop)
  const lifts = wholeWater(pkg).map((a) => (a.river ? RIVER_LIFT : 0))
  water.forEach((w, k) => { w.level = levels[k] + lifts[k] })
  // the LOWEST level of every body at a point: OSM maps the Seine twice over in places (a riverbank and a
  // natural=water polygon, with different lowest banks), and taking the first put the occluder above the lower
  // water along their boundary — shards of ground across the river (BUGS.md #36)
  const wetAt = (x: number, z: number): number | null => {
    const here = wetOnly(x, z)
    if (here !== null) return here
    // a thin dry seam between two water polygons that do not quite meet is river, not a bank: water on two
    // opposite sides within 5 m (BUGS.md #36 — the occluder rose along the seam and cut shards out of the Seine)
    for (const [dx, dz] of [[5, 0], [0, 5], [3.5, 3.5], [3.5, -3.5]]) {
      const a = wetOnly(x + dx, z + dz)
      const b = wetOnly(x - dx, z - dz)
      if (a !== null && b !== null) return Math.min(a, b)
    }
    return null
  }
  /*
   * BUGS.md #179: the same lookup, indexed rather than linear (render/watermask.ts). This used to walk every
   * one of the 49 bodies' rings point by point, and San Francisco's bay ring is 2 648 points with a bounding
   * box over the whole city, so nothing rejected it — 4 million probes x ~2 700 edge tests, and this loop was
   * about two minutes of the cold load. The index is EXACT (a +x ray only meets edges straddling the query's
   * z, and a 200 m broad phase answers points away from water outright), so the geometry below is unchanged:
   * measured over all 578 391 cells, 4 005 327 probes, zero differing answers, 81x faster.
   */
  const wetOnly = waterLookup(water)
  const OCC_CUT_PROBES: [number, number][] = [[0, 0], [4, 0], [-4, 0], [0, 4], [0, -4]]
  /*
   * The ground it stands for (BUGS.md #240). Built first from the coarse 20 m grid, and that was all it ever was —
   * but near the rider the ground DRAWN is each tile's fine block (4 m in the zones), and on Marin's and Yerba
   * Buena's steep hills the two part by metres: within 200 m of the owner's reports the fine ground stood 3.8 m
   * above the coarse grid at a crest (so the occluder, 0.6 m under the coarse, let the road and the cars behind
   * the crest show through the hill) and 5.2 m below it in a hollow (where it hid what should show). A chunk
   * holding tiles with fine ground is rebuilt from it, at its resolution, as the tiles arrive; and from the
   * coarse grid again when they go.
   */
  let heightOf = (x: number, z: number): number => terrain.heightAt(x, z)
  const occ = (x: number, z: number, lv: number | null): number => {
    const h = heightOf(x, z)
    /*
     * A crest gives the sink back. Sunk 0.6 m everywhere, the occluder's crest sat 0.6 m under the drawn crest,
     * and a sightline grazing up a steep SF street passed between the two — the road, markings and buildings
     * beyond showed in a band through the hill (start of the SF world). Convexity is how far the point stands
     * above the mean of its neighbours OCC_CREST_PROBE away; at a crest the sink shrinks by that much (scaled),
     * down to OCC_CREST_MIN_SINK. Flat ground and slopes (zero convexity) keep the full sink.
     */
    const d = OCC_CREST_PROBE
    const mean = (heightOf(x + d, z) + heightOf(x - d, z) + heightOf(x, z + d) + heightOf(x, z - d)) / 4
    const convex = Math.max(0, h - mean)
    const sink = Math.max(OCC_CREST_MIN_SINK, OCC_SINK - convex * OCC_CREST_GAIN)
    // (down into a street's cut — a road ramping into a sunk tunnel mouth, tools/tunnels.ts — and a lattice step round
    //  it, or the raw ground the fine block gives hides the road and the portal's face: Place de l'Alma, 2026-11-05)
    let c = Infinity
    const cutAt = fine?.cut
    if (cutAt) for (const [ox, oz] of OCC_CUT_PROBES) { const v = cutAt(x + ox, z + oz); if (v !== null && v !== undefined) c = Math.min(c, v) }
    const g = Math.min(h - sink, c - OCC_SINK)
    return lv === null ? g : Math.min(g, lv - 0.4)
  }
  /*
   * In chunks of 800 m, so what is off screen is culled (PARIS_EXPAND §6 item 7: the whole grid drawn three
   * times was the biggest single cost in the frame, 4.8 million triangles at the Concorde), and only over the
   * ground that has something standing on it (see `contentBounds`: the box and margin, unioned with the
   * content's own bbox, because in San Francisco the bake fills a different rectangle from the ride box).
   */
  const CHUNK = 800
  const box = contentBounds(pkg)
  const margin = 0
  const mat = new StandardMaterial('occluder', scene)
  mat.disableColorWrite = true
  mat.disableLighting = true
  mat.backFaceCulling = false
  /*
   * Positions and indices ONLY, built and uploaded one chunk at a time (BUGS.md #242, the iPhone's memory).
   *
   * It draws depth and no colour, unlit, so the normals, uvs and colours a `MeshBuilder` carries were three
   * quarters of its buffers for nothing — 326 MB of San Francisco's 1.3 GB of vertex buffers. And every chunk's
   * builder was open at once as JS number arrays (the grid is walked row by row, which touches every chunk
   * across), the largest part of the 730 MB the heap grew by while the City was built. The corners of plain
   * cells are shared (a corner's height depends on the corner alone: a cell is all wet or all dry, so a wet
   * corner is never in a dry cell); a bank's 2 m lattice keeps its own. Same cells, same heights, same
   * winding as before: the SHAPE is #169's and #240's to change, not this.
   */
  let built = 0
  let shared = 0
  const keys: [number, number][] = []
  {
    const seen = new Set<string>()
    for (let r = 0; r + 1 < t.rows; r++) {
      const z = t.z0 + r * t.step
      if (box && (z < box.z0 - margin || z > box.z1 + margin)) continue
      for (let c = 0; c + 1 < t.cols; c++) {
        const x = t.x0 + c * t.step
        if (box && (x < box.x0 - margin || x > box.x1 + margin)) continue
        const kx = Math.floor(x / CHUNK)
        const kz = Math.floor(z / CHUNK)
        const k = `${kx},${kz}`
        if (!seen.has(k)) { seen.add(k); keys.push([kx, kz]) }
      }
    }
  }
  /*
   * The bank probes above, remembered per lattice point (perf audit 2026-11-30): a cell's four corners are its
   * neighbours' corners too, and every chunk rebuild — one per tile arriving — asked them all again; the water never
   * moves. NaN = not asked yet, -Infinity = dry. `half` = the cell's centre.
   */
  // (in WET_BLOCK² blocks made on first ask, not two whole-grid arrays: only the lattice the rebuilds reach is ever asked, and the
  //  whole grid was 7.4 MB of Paris's heap — docs/MAP-MEMORY.md)
  const WET_BLOCK = 64
  const wetBlocks = new Map<number, Float32Array>()
  const bankMemo = new Map<number, Float32Array>()
  const wetLat = (c: number, r: number, half: 0 | 1): number | null => {
    const bk = (Math.floor(r / WET_BLOCK) * 4096 + Math.floor(c / WET_BLOCK)) * 2 + half
    let m = wetBlocks.get(bk)
    if (!m) wetBlocks.set(bk, m = new Float32Array(WET_BLOCK * WET_BLOCK).fill(NaN))
    const k = (r % WET_BLOCK) * WET_BLOCK + (c % WET_BLOCK)
    let v = m[k]
    if (Number.isNaN(v)) {
      const w = wetAt(t.x0 + (c + half * 0.5) * t.step, t.z0 + (r + half * 0.5) * t.step)
      v = m[k] = w === null ? -Infinity : w
    }
    return v === -Infinity ? null : v
  }
  let pos = new Float32Array(1 << 16)
  let idx = new Uint32Array(1 << 16)
  let np = 0
  let ni = 0
  const vert = (q: [number, number, number]): number => {
    if (np + 3 > pos.length) { const g = new Float32Array(pos.length * 2); g.set(pos); pos = g }
    pos[np] = q[0]; pos[np + 1] = q[1]; pos[np + 2] = q[2]
    np += 3
    return np / 3 - 1
  }
  // MeshBuilder.quad's winding for a quad facing +y
  const quad = (p: [number, number, number][], v: number[]): void => {
    if (ni + 6 > idx.length) { const g = new Uint32Array(idx.length * 2); g.set(idx); idx = g }
    const e1x = p[1][0] - p[0][0], e1z = p[1][2] - p[0][2]
    const e2x = p[2][0] - p[0][0], e2z = p[2][2] - p[0][2]
    const facing = e1z * e2x - e1x * e2z
    const o = facing > 0 ? [0, 2, 1, 0, 3, 2] : [0, 1, 2, 0, 2, 3]
    for (const k of o) idx[ni++] = v[k]
  }
  const meshes = new Map<string, Mesh[]>()
  /*
   * A generator, yielding after every cell, so a rebuild is spread over frames within `update`'s budget (2026-11-16, the
   * performance audit: a chunk over the Seine's 1 m ground took 150 ms on average and up to 850 ms, inside one frame, each
   * time a tile arrived — the hitches while riding). The chunk's old meshes stay up until the new ones replace them. Only
   * one build runs at a time: the buffers and `heightOf` are shared, so `heightOf` is set again after every yield.
   */
  const build = function* (kx: number, kz: number, useFine: boolean): Generator<void, void, void> {
    const ck = `${kx},${kz}`
    const setH = (): void => { heightOf = useFine && fine ? (x, z) => fine.grassHeightAt(x, z) : (x, z) => terrain.heightAt(x, z) }
    setH()
    np = 0
    ni = 0
    // this chunk's cells: the same `floor(x / CHUNK)` test as ever, over a window a cell wider than the chunk
    const c0 = Math.max(0, Math.floor((kx * CHUNK - t.x0) / t.step) - 1)
    const c1 = Math.min(t.cols - 2, Math.ceil(((kx + 1) * CHUNK - t.x0) / t.step) + 1)
    const r0 = Math.max(0, Math.floor((kz * CHUNK - t.z0) / t.step) - 1)
    const r1 = Math.min(t.rows - 2, Math.ceil(((kz + 1) * CHUNK - t.z0) / t.step) + 1)
    const W = c1 - c0 + 2
    const corner = new Int32Array(W * (r1 - r0 + 2)).fill(-1)
    for (let r = r0; r <= r1; r++) {
      for (let c = c0; c <= c1; c++) {
        const x = t.x0 + c * t.step
        const z = t.z0 + r * t.step
        if (box && (x < box.x0 - margin || x > box.x1 + margin || z < box.z0 - margin || z > box.z1 + margin)) continue
        if (Math.floor(x / CHUNK) !== kx || Math.floor(z / CHUNK) !== kz) continue
        yield
        setH()
        // does the cell straddle a bank? sample its corners and centre
        const probes = [wetLat(c, r, 0), wetLat(c + 1, r, 0), wetLat(c, r + 1, 0), wetLat(c + 1, r + 1, 0), wetLat(c, r, 1)]
        const allDry = probes.every((p) => p === null)
        const allWet = probes.every((p) => p !== null)
        // a tile with fine ground: the cell at the fine ground's own resolution, its lattice shared within it
        const fs = useFine && fine ? fine.stepIn(tileKey(Math.floor((x + t.step / 2) / TILE), Math.floor((z + t.step / 2) / TILE))) : null
        if ((allDry || allWet) && fs !== null && fs < t.step) {
          const n = Math.max(1, Math.round(t.step / Math.max(fs, OCC_MIN_STEP)))
          const sub = t.step / n
          // (coarser than the ground: each post at the lowest ground within a cell of it, so no chord stands proud)
          const k = Math.round(sub / fs)
          const slow = (px: number, pz: number): number => {
            let m = Infinity
            for (let a = -k; a <= k; a++) for (let b = -k; b <= k; b++) m = Math.min(m, heightOf(px + a * fs, pz + b * fs))
            return m - OCC_SINK
          }
          /*
           * The same minimum, read off one sampling of the cell (and k posts round it) at the ground's step, min-filtered
           * along x then z: a post's (2k+1)² window overlapped its neighbours' by more than half, and every sample is a
           * grassAt walk over the streets nearby — 81 per post, the occluder's whole cost over the 1 m quays. Exact when
           * the posts fall on the sampling (sub a whole number of steps); otherwise the per-post walk.
           */
          let lowGrid: Float64Array | null = null
          const M = n * k + 2 * k + 1
          const fast = Math.abs(sub / fs - k) < 1e-6
          const low = fs < sub ? (px: number, pz: number): number => {
            if (!fast) return slow(px, pz)
            if (!lowGrid) {
              const g = new Float64Array(M * M)
              for (let j = 0; j < M; j++) for (let i = 0; i < M; i++) g[j * M + i] = heightOf(x + (i - k) * fs, z + (j - k) * fs)
              const hx = new Float64Array(M * M)
              for (let j = 0; j < M; j++) for (let i = k; i < M - k; i++) {
                let m = Infinity
                for (let a = -k; a <= k; a++) m = Math.min(m, g[j * M + i + a])
                hx[j * M + i] = m
              }
              lowGrid = new Float64Array(M * M)
              for (let j = k; j < M - k; j++) for (let i = k; i < M - k; i++) {
                let m = Infinity
                for (let b = -k; b <= k; b++) m = Math.min(m, hx[(j + b) * M + i])
                lowGrid[j * M + i] = m
              }
            }
            const i = k + Math.round((px - x) / fs), j = k + Math.round((pz - z) / fs)
            return lowGrid[j * M + i] - OCC_SINK
          } : null
          const lat = new Int32Array((n + 1) * (n + 1)).fill(-1)
          const pt = new Array<[number, number, number] | null>((n + 1) * (n + 1)).fill(null)
          const get = (i: number, j: number): [number, number, number] => {
            const k = j * (n + 1) + i
            if (pt[k]) return pt[k]!
            const px = x + i * sub
            const pz = z + j * sub
            const o = occ(px, pz, allWet ? wetAt(px, pz) : null)
            return (pt[k] = [px, low && !allWet ? Math.min(o, low(px, pz)) : o, pz])
          }
          const id = (i: number, j: number): number => {
            const k = j * (n + 1) + i
            if (lat[k] < 0) lat[k] = vert(get(i, j))
            return lat[k]
          }
          for (let i = 0; i < n; i++) for (let j = 0; j < n; j++) {
            quad([get(i, j), get(i + 1, j), get(i + 1, j + 1), get(i, j + 1)], [id(i, j), id(i + 1, j), id(i + 1, j + 1), id(i, j + 1)])
            built++
          }
          continue
        }
        if (allDry || allWet) {
          const h = (u: number, v: number): [number, number, number] => {
            const px = x + u * t.step
            const pz = z + v * t.step
            return [px, occ(px, pz, allWet ? wetAt(px, pz) : null), pz]
          }
          const p = [h(0, 0), h(1, 0), h(1, 1), h(0, 1)]
          const at = [[0, 0], [1, 0], [1, 1], [0, 1]].map(([u, v], i) => {
            const k = (r - r0 + v) * W + (c - c0 + u)
            if (corner[k] < 0) corner[k] = vert(p[i])
            else shared++
            return corner[k]
          })
          quad(p, at)
          built++
          continue
        }
        /*
         * A bank: a 2 m lattice over the cell (and one step round it), wet flags dilated by one step so the
         * occluder is already down at the river's level a couple of metres before the bank. Otherwise the
         * cells sloping from land height down to the water sliced the quay wall into a sawtooth.
         */
        const n = Math.max(1, Math.round(t.step / 2))
        const sub = t.step / n
        const L = n + 3
        // (remembered per cell: ~1 500 water lookups a bank cell, asked again at every rebuild — see wetMemo)
        let lvl = bankMemo.get(r * t.cols + c)
        if (!lvl) {
          lvl = new Float32Array(L * L)
          let q = 0
          for (let j = -1; j <= n + 1; j++) for (let i = -1; i <= n + 1; i++) lvl[q++] = wetAt(x + i * sub, z + j * sub) ?? -Infinity
          bankMemo.set(r * t.cols + c, lvl)
        }
        const lv = lvl
        const at = (i: number, j: number): number | null => { const w = lv[(j + 1) * L + (i + 1)]; return w === -Infinity ? null : w }
        const near = (i: number, j: number): number | null => {
          let best: number | null = null
          for (let dj = -1; dj <= 1; dj++) for (let di = -1; di <= 1; di++) {
            const v = at(i + di, j + dj)
            if (v !== null && (best === null || v < best)) best = v
          }
          return best
        }
        const v = (i: number, j: number): [number, number, number] => {
          const px = x + i * sub
          const pz = z + j * sub
          return [px, occ(px, pz, near(i, j)), pz]
        }
        // the lattice's points shared between its quads (a point's height is a function of the point alone)
        const lat = new Int32Array((n + 1) * (n + 1)).fill(-1)
        const pt = new Array<[number, number, number] | null>((n + 1) * (n + 1)).fill(null)
        const get = (i: number, j: number): [number, number, number] => pt[j * (n + 1) + i] ??= v(i, j)
        const id = (i: number, j: number): number => {
          const k = j * (n + 1) + i
          if (lat[k] < 0) lat[k] = vert(get(i, j))
          else shared++
          return lat[k]
        }
        for (let i = 0; i < n; i++) for (let j = 0; j < n; j++) {
          quad([get(i, j), get(i + 1, j), get(i + 1, j + 1), get(i, j + 1)], [id(i, j), id(i + 1, j), id(i + 1, j + 1), id(i, j + 1)])
          built++
        }
      }
    }
    // the chunk's old meshes go only now, as the new ones are ready
    for (const m of meshes.get(ck) ?? []) m.dispose()
    meshes.delete(ck)
    if (ni === 0) return
    const vd = new VertexData()
    vd.positions = pos.slice(0, np)
    vd.indices = np / 3 > 65535 ? idx.slice(0, ni) : Uint16Array.from(idx.subarray(0, ni))
    /*
     * Twice: at the start of the water's group, so land in front of a river hides it (the water is otherwise
     * painted over everything in its layer, and showed through every rise between the eye and the Seine),
     * and at the start of the buildings' group, so land in front of a building hides that.
     */
    // …and at the start of the carriageway's group, so land in front of a road hides it: on Nob Hill the
    // streets beyond a crest were painted over the hill in front of them
    // one geometry for all three (clones share it): three copies of the whole grid held a quarter of a gigabyte
    // in central Paris, and none of it needs a CPU copy once uploaded
    let first: Mesh | null = null
    const made: Mesh[] = []
    meshes.set(ck, made)
    for (const group of [GROUP.areas, GROUP.road, GROUP.building]) {
      let m: Mesh
      if (!first) {
        m = new Mesh(`ground:occluder:${group}:${ck}`, scene)
        vd.applyToMesh(m)
        m.geometry?.clearCachedData()
        first = m
      } else {
        m = first.clone(`ground:occluder:${group}:${ck}`)
      }
      m.material = mat
      m.renderingGroupId = group
      /*
       * Tighter for the buildings: 0.15 m under the ground, not 0.6. A building on a slope stands sunk to the
       * lowest ground under it, so uphill its wall runs on below the pavement, and the 0.6 m band between the
       * sunk occluder and the surface showed through as a second, lower ground (BUGS.md #14). Roads keep the
       * wider margin: a draped street can dip a little under the grid between its points.
       */
      if (group === GROUP.building) m.position.y = 0.45
      m.isPickable = false
      // culled by the frustum now, chunk by chunk (it was one mesh, always drawn)
      // (without Babylon's cache of every vertex as a Vector3: 60k objects a fine chunk, three times over — BUGS.md #243)
      m.refreshBoundingInfo({ updatePositionsArray: false })
      m.freezeWorldMatrix()  // (static-cull.ts, 2026-12-09)
      made.push(m)
    }
  }
  for (const [kx, kz] of keys) for (const _ of build(kx, kz, false)) { /* drained: the first build is whole */ }
  plog('groundOccluder quads', built, 'chunks', keys.length, 'shared corners', shared)
  const known = new Set(keys.map(([kx, kz]) => `${kx},${kz}`))
  // chunk → when it was last marked: rebuilt once its tiles have stopped arriving (a chunk is sixteen tiles, and was
  // rebuilt for each of them)
  const dirty = new Map<string, number>()
  const SETTLE = 500
  // what the rebuilds cost (`window.__occluderStats()`): `worst` a whole chunk's CPU, `slice` the most one frame spent on them
  const stats = { builds: 0, ms: 0, worst: 0, slice: 0 }
  // the rebuild under way, resumed frame by frame
  let job: { gen: Generator<void, void, void>; spent: number } | null = null
  ;(window as unknown as Record<string, unknown>).__occluderStats = () => ({ ...stats, pending: dirty.size + (job ? 1 : 0) })
  /*
   * The order within each group, stated rather than left to creation order: the occluder first, since
   * everything after has to test against it; then, in the ground's group, parks BEFORE the pavement and
   * paths — a footpath through a park painted first was buried under the grass, and the rider rode
   * across what looked like an unbroken lawn.
   */
  // …except a street tunnel's mouths (render/tunnels.ts), BEFORE the occluder: a mouth is below the raw ground by
  // nature — the road runs down into it in a cut — and the occluder, drawn first, hid its floor and the foot of its
  // portal, so the street outside seemed to run on up into the arch. They are only shown near and in front.
  // (A PORTAL only while the camera is in front of its face, 2026-10-14 — render/tunnels.ts sets `metadata.first`: drawn
  // first from everywhere, the Stockton Tunnel's north portal showed through the hill, standing on surface Stockton's
  // crest 220 m away. From behind it goes after the occluder like any building, and the hill hides it.)
  /*
   * (The road MARKINGS used to go before the occluder too, within 250 m of the eye — owner, 2026-10-06, Market at 6th:
   * where the occluder's coarse triangles stood a few centimetres over the street the red lanes came out in torn
   * patches. But a whole tile's paint went first by its centre's distance, so crosswalks a few hundred metres off
   * showed through the hill in front of them — "crosswalks shining through steep hills", owner, 2026-10-14. They are
   * in the carriageway's own group now, where the occluder is 0.6 m down: see where the markings are built.)
   */
  const rank = (mesh: { name: string }): number =>
    mesh.name.startsWith('tunnel:entry') || (mesh.name.startsWith('tunnel:portals') && (mesh as { metadata?: { first?: boolean } }).metadata?.first) ? -1
      : mesh.name.startsWith('ground:occluder') ? 0 : mesh.name.startsWith('areas:') ? 1 : mesh.name.startsWith('corridor:') ? 2 : 3
  // Transparent: Babylon's own back-to-front, except moving things' shadow blobs (render/shadows.ts blobMaterial) go
  // after everything else, so the static shadows have marked the stencil before a blob tests it. By distance alone the
  // blob pool (bounds at the world origin) went FIRST anywhere away from it and its quads punched lit squares in the
  // building shadows (owner, 2026-11-24).
  // (and the soft shadows in their order: hard shadows mark the stencil, leaf shade marks it too, then the penumbra
  //  skirts and the blobs only test it — see shadows.ts)
  const SHADOW_RANK: Record<string, number> = { shadowLeaf: 1, shadowSoft: 2, shadowBlob: 3 }
  const lastBlob = (s: SubMesh): number => SHADOW_RANK[s.getMaterial()?.name ?? ''] ?? 0
  const transparent = (a: SubMesh, b: SubMesh): number => lastBlob(a) - lastBlob(b) || RenderingGroup.defaultTransparentSortCompare(a, b)
  for (const group of [GROUP.areas, GROUP.road, GROUP.building]) {
    scene.setRenderingOrder(group, (a, b) => rank(a.getMesh()) - rank(b.getMesh()), undefined, transparent)
  }
  return {
    mark(tx, tz) {
      const k = `${Math.floor((tx * TILE) / CHUNK)},${Math.floor((tz * TILE) / CHUNK)}`
      if (known.has(k)) dirty.set(k, performance.now())
    },
    update(ms) {
      const t0 = performance.now()
      const end = t0 + ms
      for (;;) {
        if (!job) {
          let next: string | null = null
          for (const [k, at] of dirty) if (ms === Infinity || t0 - at >= SETTLE) { next = k; break }
          if (next === null) break
          dirty.delete(next)
          const [kx, kz] = next.split(',').map(Number)
          job = { gen: build(kx, kz, true), spent: 0 }
        }
        const t1 = performance.now()
        let done = false
        do done = !!job.gen.next().done
        while (!done && performance.now() < end)
        job.spent += performance.now() - t1
        if (done) {
          stats.builds++
          stats.ms += job.spent
          stats.worst = Math.max(stats.worst, job.spent)
          job = null
        }
        if (performance.now() >= end) break
      }
      if (ms !== Infinity) stats.slice = Math.max(stats.slice, performance.now() - t0)
    },
  }
}

/** what `Carriageways.noFurniture` kept off the road, for probes (`window.__furnitureSkipped`) */
const SKIPPED: { n: number; at: [number, number, string][] } = { n: 0, at: [] }
if (typeof window !== 'undefined') (window as unknown as Record<string, unknown>).__furnitureSkipped = SKIPPED
/** where the corner fill put a fire alarm box (Region `pointFurniture.callBoxFill`), for the shot tools: the first 500 */
const CALLBOX_FILL: [number, number][] = []
if (typeof window !== 'undefined') (window as unknown as Record<string, unknown>).__callBoxFill = CALLBOX_FILL
/** metres within which one bike-hoop / two-wheeler node is part of an already drawn row (#293) */
const STAND_GAP_BIKE = 9
const STAND_GAP_MOTO = 7
function skippedIf(why: string | null, x: number, z: number, what: string): boolean {
  if (why === null) return false
  SKIPPED.n++
  if (SKIPPED.at.length < 200) SKIPPED.at.push([Math.round(x), Math.round(z), `${what} (${why})`])
  return true
}

/** Even-odd point in polygon. */
function insideRing(ring: Point[], x: number, z: number): boolean {
  let hit = false
  for (let i = 0, j = ring.length - 1; i < ring.length; j = i++) {
    const a = ring[i]
    const b = ring[j]
    if ((a.z > z) !== (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) hit = !hit
  }
  return hit
}

/**
 * A LONG GROUND WAY IN PIECES (2026-10-05). Edges are bucketed by the tile their first point is in, and a tile draws
 * the edges bucketed in it, whole. Outside the detail box the bake does not split ways at their junctions, and 324 ways
 * run over 400 m — 33rd Avenue is one edge of 1.3 km — so the street under a rider was drawn only while the tile it
 * STARTED in was in view: five tiles on, the rider rode on grass (ride-graph samples, 33rd Avenue at Ortega). Cut into
 * pieces of about 120 m that share their cut points, each piece is drawn by its own tile; the joins are two-armed
 * nodes, so they get no junction hull and no cutback, and the pieces meet seamlessly.
 */
const PIECE = 120
function splitLong(e: PackedEdge): PackedEdge[] {
  const n = e.points.length / 2
  if (n < 3) return [e]
  let total = 0
  for (let i = 1; i < n; i++) total += Math.hypot(e.points[2 * i] - e.points[2 * i - 2], e.points[2 * i + 1] - e.points[2 * i - 1])
  if (total <= PIECE * 1.6) return [e]
  const out: PackedEdge[] = []
  let start = 0
  let acc = 0
  let k = 0
  const cut = (end: number, last: boolean): void => {
    out.push({
      ...e,
      points: e.points.slice(2 * start, 2 * end + 2),
      ...(e.heights ? { heights: e.heights.slice(start, end + 1) } : {}),
      a: start === 0 ? e.a : -(e.id * 1000 + k),
      b: last ? e.b : -(e.id * 1000 + k + 1),
    })
    k++
    start = end
    acc = 0
  }
  for (let i = 1; i < n; i++) {
    acc += Math.hypot(e.points[2 * i] - e.points[2 * i - 2], e.points[2 * i + 1] - e.points[2 * i - 1])
    if (acc >= PIECE && i < n - 1) cut(i, false)
  }
  cut(n - 1, true)
  return out
}

/** a building part whose underside is this high (m) can be a roof over the path; below, a kerb-high plinth; above, a tower's podium (#212, #283) */
const ROOF_OVER_MIN = 2.2
const ROOF_OVER_MAX = 9
/** how far past a part's outline the camera already counts as under it (m) */
const ROOF_OVER_PAD = 0.5
export class City {
  private readonly scene: Scene
  private readonly pkg: CityPackage
  private readonly atlas: AtlasManifest
  private readonly assets: string
  private readonly roadAssets: string
  readonly terrain: Terrain
  /** buildings.ts BURIED STOREYS: the ground a wall stands in */
  private readonly groundAtWall = (x: number, z: number): number => this.terrain.heightAt(x, z)
  /** the depth occluder, rebuilt from the fine ground where tiles carry it (BUGS.md #240) */
  private occluder: GroundOccluder | null = null
  private readonly tiles = new Map<string, Tile>()
  /** what falls in each tile, worked out once at load */
  private readonly edgesIn = new Map<string, PackedEdge[]>()
  /** the shops and food places by tile, for where the parking meters go (#237) */
  private readonly shopsIn = new Map<string, { x: number; z: number }[]>()
  /** OSM's point furniture (Métro entrances, fountains, columns, kiosks, bike docks) by tile */
  private readonly pointsIn = new Map<string, PackedFurniture[]>()
  /** the bake's trees by tile, five numbers each (city/plantings.ts): where Paris's tree pits go */
  private readonly plantingsIn = new Map<string, number[]>()
  /** the Wallace fountains, one model instanced at every point (render/paris/wallace.ts); made at the first one */
  private wallace: WallaceFountains | null = null
  /** which Paris métro entrances are Guimard's (render/paris/guimard-sites.ts); set by game.ts, the rest are `parisEntrance` */
  guimardAt: ((x: number, z: number) => boolean) | null = null
  /** where a Guimard édicule (a landmark) stands over the stair instead of the open railing; set by game.ts */
  ediculeAt: ((x: number, z: number) => boolean) | null = null
  /** where a landmark gate stands in a park's railing with no OSM way through it (render/paris/rail-gaps.ts); set by game.ts */
  railGapAt: ((x: number, z: number) => boolean) | null = null
  /** where each metro entrance was actually drawn (moved off the road / out of a block; absent = not drawn), by OSM node; the METROPOLITAIN boards follow it */
  readonly metroSpot = new Map<string, { x: number; z: number; heading: number }>()
  /** the red Wallace fountain (render/paris/wallace.ts RED_WALLACE), in local metres; set by game.ts */
  redWallace: { x: number; z: number } | null = null
  /** edges that are structures (bridges, ramps) rather than painted ground; see render/bridges.ts */
  readonly raisedIds = new Set<number>()
  /** walks on a model's own paved levels (region `modelWalks`, city/model-walks.ts): the model draws their surface */
  private onModelCache = new Map<number, boolean>()
  private onModelTest: ((x: number, z: number) => number | null) | null | undefined
  private onModelLevel(e: PackedEdge): boolean {
    if (!e.foot) return false
    if (this.onModelTest === undefined) this.onModelTest = this.pkg.origin ? modelLevelAt(this.region.modelWalks, new Projection(this.pkg.origin)) : null
    if (!this.onModelTest) return false
    let v = this.onModelCache.get(e.id)
    if (v === undefined) {
      const ps = unpackPoints(e.points)
      v = ps.filter((q) => this.onModelTest!(q.x, q.z) !== null).length * 2 >= ps.length
      this.onModelCache.set(e.id, v)
    }
    return v
  }
  /** raised footways that are a road bridge's own sidewalks, drawn by the road's deck — and (BUGS.md #136)
   *  raised ways a hand-modelled landmark draws itself */
  private readonly coveredDecks = new Set<number>()
  /**
   * Where a hand-built landmark or a pooled statue already draws the figure: the generic OSM artwork/memorial figure
   * (render/paris/street.ts) is skipped in these rings and discs, so it does not double the real model. Order-free,
   * like `coverAreas`: `noFigureIn` / `noFigureNear` rebuild any tile that was built before the model was placed.
   */
  private readonly figureFree: { ring?: { x: number; z: number }[]; x: number; z: number; r: number }[] = []
  /**
   * The footprints landmarks declared they draw their own raised structure over (`coversRaised`,
   * render/landmarks.ts), in world metres with the band of heights each model occupies. BUGS.md #136.
   */
  private readonly pavedGrounds: { ring: { x: number; z: number }[]; x0: number; x1: number; z0: number; z1: number }[] = []
  private readonly coverAreas: { ring: { x: number; z: number }[]; y0: number; y1: number; x0: number; x1: number; z0: number; z1: number }[] = []
  /** baked bridge outlines (`t.bridges`) inside one of those footprints: bridge-structures.ts skips them */
  private readonly coveredOutlines = new Set<number>()
  /** the viaduct's stations in local metres (region `viaductStations`), set by the game */
  viaductStations: { x: number; z: number }[] = []
  /** each loaded tile's car-park stalls (city/parking.ts), laid out once on first asking */
  private readonly stallCache = new Map<string, Stall[]>()

  /*
   * PARIS'S KERB BAYS (owner, 2026-10-29, street view: parking bays marked in dashes along the kerb). A bay is 5 m of
   * kerb, 2 m deep, laid end to end from 6 m past each junction; most hold a parked car (`stallsIn`). Only where a parked
   * car clears the moving traffic — sim/traffic.ts `laneOf` puts each direction's lane min(2.6, 0.24 w) right of the
   * centre — so on the LEFT kerb of a one-way street 5.6 m wide or more (the lane is on the right), and on both kerbs of
   * a two-way street from 11.6 m. Never at a bus stop's zigzag, a red bus lane, a Vélib' row or a scooter or bike bay
   * standing in the parking lane, on a bridge, or on a park road. Offsets are to the LEFT of the line (dashedLine's).
   */
  private readonly bayCache = new Map<number, { side: 1 | -1; s: number; pts: { x: number; z: number }[] }[]>()
  private kerbBays(e: PackedEdge): { side: 1 | -1; s: number; pts: { x: number; z: number }[] }[] {
    const got = this.bayCache.get(e.id)
    if (got) return got
    const out: { side: 1 | -1; s: number; pts: { x: number; z: number }[] }[] = []
    this.bayCache.set(e.id, out)
    if (this.region.roadPaint !== 'paris' || e.foot || e.bridge || e.park || e.walk < 0.5) return out
    if (!/^(residential|tertiary|secondary|primary|unclassified|living_street)$/.test(e.kind ?? '')) return out
    const sides: (1 | -1)[] = e.oneway ? (e.width >= 5.6 ? [1] : []) : e.width >= 11.6 ? [-1, 1] : []
    if (!sides.length) return out
    const pts = slice(unpackPoints(e.points), this.cutback(e.a) + 6, this.cutback(e.b) + 6)
    if (pts.length < 2) return out
    const total = lengthOf(pts)
    if (total < 10) return out
    // what stands in the parking lane: a bus stop (its zigzag, 9 m each side), a Vélib' row, the two-wheelers, bike hoops
    const near: { x: number; z: number; r: number }[] = []
    const [tx, tz] = tileOf(pts[0].x, pts[0].z)
    for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
      for (const f of this.pointsIn.get(key(tx + dx, tz + dz)) ?? []) {
        const r = f.kind === 'busstop' ? 12 : f.kind === 'bikeshare' ? 16 : f.kind === 'motoparking' || f.kind === 'bikeparking' ? 6 : 0
        if (r) near.push({ x: f.x, z: f.z, r })
      }
    }
    for (const side of sides) {
      // (the red bus lane on that kerb: busSide bit 1 is the right, 2 the left)
      if (e.busSide && e.busSide & (side < 0 ? 1 : 2)) continue
      for (let s = 0; s + 5 <= total; s += 5) {
        const m = alongLine(pts, s + 2.5)
        const off = side * (e.width / 2 - 1)
        const x = m.x - m.uz * off, z = m.z + m.ux * off
        if (near.some((q) => Math.hypot(q.x - x, q.z - z) < q.r)) continue
        out.push({ side, s, pts })
      }
    }
    return out
  }

  // (paths too, PATH_STALL_CLEAR off their line — owner, 2026-11-05: Rue du Général Pershing's median lot has the bike
  //  route through it, and a parked car across it every few metres)
  /** the stalls of the car parks (PackedArea `parking`) in one tile, avoiding the buildings standing on them */
  stallsIn(k: string): Stall[] {
    const got = this.stallCache.get(k)
    if (got) return got
    const lots = (this.areasIn.get(k) ?? []).filter((a) => a.parking)
    let stalls: Stall[] = []
    if (lots.length) {
      const [tx, tz] = k.split(',').map(Number)
      const near: number[][] = []
      for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) for (const b of this.buildingsIn.get(key(tx + dx, tz + dz)) ?? []) near.push(b.ring)
      // (and off the drawn carriageways: OSM maps a big lot's driving aisles as service ways, drawn as road)
      // (from this tile and its neighbours: the street beside a lot is often filed in the next tile — owner, 2026-10-17,
      //  "cars parked on side of street" on Columbus, where OSM's car park polygon runs out over the carriageway)
      const ways: { foot: boolean; pts: { x: number; z: number }[]; half: number }[] = []
      for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) for (const e of this.edgesIn.get(key(tx + dx, tz + dz)) ?? []) ways.push({ foot: !!e.foot, pts: unpackPoints(e.points), half: e.width / 2 + (e.foot ? PATH_STALL_CLEAR : Math.max(e.walk, 0.6)) })
      const onWay = (x: number, z: number): boolean => ways.some((w) => {
        for (let i = 1; i < w.pts.length; i++) {
          const a = w.pts[i - 1], b = w.pts[i], dx = b.x - a.x, dz = b.z - a.z
          const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1e-9)))
          if (Math.hypot(a.x + dx * t - x, a.z + dz * t - z) < w.half) return true
        }
        return false
      })
      const blocked = (x: number, z: number): boolean => near.some((r) => pointInFlatRing(r, x, z)) || onWay(x, z)
      // (Paris: no cars at all in a lot a path runs through — the boulevard medians, where the bike route rides down
      //  the middle and cars on both sides left no way past; owner, 2026-11-05)
      const pathed = (flat: number[]): boolean => this.region.roadPaint === 'paris' && ways.some((w) =>
        w.half > 0 && w.foot && w.pts.some((q) => pointInFlatRing(flat, q.x, q.z)))
      for (const a of lots) { const ring = unpackPoints(a.ring); if (!pathed(a.ring)) stalls = stalls.concat(layoutLot(ring, blocked)) }
    }
    // the kerb bays' cars (`kerbBays`): four bays in five taken, facing the way their side's traffic goes
    // (never one standing in ANOTHER street's carriageway — a junction, where bays ran on into the crossing road;
    //  owner, 2026-11-05, Boulogne 48.8395, 2.2625)
    const [ktx, ktz] = k.split(',').map(Number)
    const roads: { id: number; pts: { x: number; z: number }[]; half: number }[] = []
    if (this.edgesIn.has(k)) for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++)
      for (const o of this.edgesIn.get(key(ktx + dx, ktz + dz)) ?? []) if (!o.foot) roads.push({ id: o.id, pts: unpackPoints(o.points), half: o.width / 2 + BAY_JUNCTION_CLEAR })
    const inOther = (id: number, x: number, z: number): boolean => roads.some((w) => {
      if (w.id === id) return false
      for (let i = 1; i < w.pts.length; i++) {
        const a = w.pts[i - 1], c = w.pts[i], dx = c.x - a.x, dz = c.z - a.z
        const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1e-9)))
        if (Math.hypot(a.x + dx * t - x, a.z + dz * t - z) < w.half) return true
      }
      return false
    })
    for (const e of this.edgesIn.get(k) ?? []) {
      for (const b of this.kerbBays(e)) {
        const m = alongLine(b.pts, b.s + 2.5)
        const off = b.side * (e.width / 2 - 1.05)
        const id = (Math.imul(e.id, 2654435761) ^ Math.imul(Math.round(b.s) + (b.side > 0 ? 7919 : 0), 40503)) >>> 0
        const ahead = e.oneway || b.side < 0
        const x = m.x - m.uz * off, z = m.z + m.ux * off
        if (inOther(e.id, x, z)) continue
        // (on the street's own profile: its height here, and its fall along the bay)
        const y0 = e.heights ? heightOnEdge(e, m.x - m.ux * 2.5, m.z - m.uz * 2.5) : null
        const y1 = e.heights ? heightOnEdge(e, m.x + m.ux * 2.5, m.z + m.uz * 2.5) : null
        stalls.push({ x, z, heading: Math.atan2(m.ux, m.uz) + (ahead ? 0 : Math.PI),
          ux: m.ux, uz: m.uz, occupied: id % 5 !== 0, id, kerb: true, ...(y0 !== null && y1 !== null ? { y: (y0 + y1) / 2, grade: (y1 - y0) / 5 } : {}) })
      }
    }
    if (this.areasIn.has(k) || this.edgesIn.has(k)) this.stallCache.set(k, stalls)
    return stalls
  }

  /** the occupied stalls within `r` metres: the parked cars render/street-fleet.ts draws */
  parkedNear(x: number, z: number, r: number): Stall[] {
    const out: Stall[] = []
    const [cx, cz] = tileOf(x, z)
    const n = Math.ceil(r / TILE)
    for (let dz = -n; dz <= n; dz++) for (let dx = -n; dx <= n; dx++) {
      const k = key(cx + dx, cz + dz)
      if (!this.areasIn.has(k) && !this.edgesIn.has(k)) continue
      for (const s of this.stallsIn(k)) if (s.occupied && Math.hypot(s.x - x, s.z - z) < r) out.push(s)
    }
    return out
  }

  /** the region's tourist strips in local metres (Region `touristStrips`), set by the game */
  touristRings: { x: number; z: number }[][] = []
  /** the region's lantern streets in local metres (Region `lanternStreets`), set by the game */
  /** the region's rainbow crossings in local metres (Region `rainbowCrossings`), set by the game */
  rainbowSpots: { x: number; z: number; radius: number }[] = []
  /** zones whose grass is dry (ZoneProps `dry`), set by the game */
  dryZones: { ring: number[]; bbox: [number, number, number, number] }[] = []
  /** the region's striped concrete streets in local metres (Region `stripedStreets`), set by the game */
  stripedStretches: { street: string; a: { x: number; z: number }; b: { x: number; z: number }; cobbles: number }[] = []
  lanternStretches: { street: string; a: { x: number; z: number }; b: { x: number; z: number }; colour: [number, number, number] }[] = []
  /** the bridges' outlines (render/bridge-structures.ts): a way on one draws only its running surfaces */
  private readonly outlines = new Map<number, { ring: { x: number; z: number }[]; x0: number; x1: number; z0: number; z1: number; lid?: number }>()
  /** the lids' outlines alone (a few dozen in Paris), for the layers laid on their tops (LID_TOP_GROUND) */
  private readonly lidList: { id: number; ring: { x: number; z: number }[]; x0: number; x1: number; z0: number; z1: number; y: number; segs?: { ax: number; az: number; bx: number; bz: number; ha: number; hb: number }[]; surface?: string; grown?: { x: number; z: number }[] }[] = []
  /**
   * The street level on a lid at (x, z): the nearest street on it (its own profile), else the slab's. The slab lies at its LOW streets'
   * level (tools/bake.ts LID_LEVEL_Q) and the streets crossing it stand up to 2 m higher as decks: a plaza laid at the slab's level ran
   * under them in steps. The streets on it are gathered from the loaded tiles once some are found.
   */
  private lidLevel(o: City['lidList'][number], x: number, z: number): number {
    if (!o.segs || o.segs.length === 0) {
      const segs: NonNullable<typeof o.segs> = []
      const seen = new Set<number>(), surf = new Map<string, number>()
      for (let tx = Math.floor(o.x0 / TILE); tx <= Math.floor(o.x1 / TILE); tx++) for (let tz = Math.floor(o.z0 / TILE); tz <= Math.floor(o.z1 / TILE); tz++) {
        for (const e of this.edgesIn.get(key(tx, tz)) ?? []) {
          if (seen.has(e.id) || !e.heights || e.tunnel || e.trench || e.cut || steeperThanWall(e)) continue
          seen.add(e.id)
          const p = unpackPoints(e.points)
          for (let i = 1; i < p.length; i++) {
            const mx = (p[i - 1].x + p[i].x) / 2, mz = (p[i - 1].z + p[i].z) / 2
            if (!inOutline(o.ring, mx, mz, 0.5)) continue
            if (Math.abs((e.heights[i - 1] + e.heights[i]) / 2 - o.y) > LID_STREET_DH) continue
            segs.push({ ax: p[i - 1].x, az: p[i - 1].z, bx: p[i].x, bz: p[i].z, ha: e.heights[i - 1], hb: e.heights[i] })
            if (!e.foot) { const sf = drawnSurface(e); surf.set(sf, (surf.get(sf) ?? 0) + Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z)) }
          }
        }
      }
      o.segs = segs
      // (its top in the surface most of its streets are laid in: the Place de Varsovie's setts between its streets, not concrete)
      o.surface = [...surf].sort((a, b) => b[1] - a[1])[0]?.[0]
    }
    let best = Infinity, h = o.y
    for (const s of o.segs) {
      const dx = s.bx - s.ax, dz = s.bz - s.az, t = Math.max(0, Math.min(1, ((x - s.ax) * dx + (z - s.az) * dz) / (dx * dx + dz * dz || 1e-9)))
      const d = Math.hypot(s.ax + dx * t - x, s.az + dz * t - z)
      if (d < best) { best = d; h = s.ha + (s.hb - s.ha) * t }
    }
    return Math.max(o.y, h)
  }
  /**
   * PLAZA ON THE LID (owner, 2026-11-16, the Place de Varsovie: "holes" in the paving that slid about with the eye). The ground under a
   * lid is the trench's, 7–9 m down, and the paving, lawns and pavements draped on it lay in the trench under the slab; the slab's own top,
   * in the structures' group, painted over them as dark patches, and they showed round its edges. The slab's top is now ground (`lidTops`)
   * and every vertex of those layers inside a lid's outline stands at least LID_LAYER_LIFT over it.
   */
  /** the lid a way lies on (LID_ON_SHARE of its length inside the outline), or null */
  private lidUnder(e: PackedEdge): City['lidList'][number] | null {
    if (this.lidList.length === 0) return null
    const p = unpackPoints(e.points)
    for (const o of this.lidList) {
      let L = 0, inL = 0
      for (let i = 1; i < p.length; i++) {
        const l = Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z), mx = (p[i - 1].x + p[i].x) / 2, mz = (p[i - 1].z + p[i].z) / 2
        L += l
        if (mx >= o.x0 && mx <= o.x1 && mz >= o.z0 && mz <= o.z1 && inOutline(o.ring, mx, mz, 1)) inL += l
      }
      if (L > 0 && inL / L >= LID_ON_SHARE) return o
    }
    return null
  }
  /** a ramp whose every height is within LID_FLUSH_DH of the ground, and if `nearLid`, near a lid (its bbox within LID_FLUSH_PAD m of one's): see the decks loop */
  private flushRamp(e: PackedEdge, nearLid: boolean): boolean {
    if (!e.heights || (nearLid && this.lidList.length === 0)) return false
    const p = unpackPoints(e.points)
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const q of p) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    if (nearLid && !this.lidList.some((o) => x1 >= o.x0 - LID_FLUSH_PAD && x0 <= o.x1 + LID_FLUSH_PAD && z1 >= o.z0 - LID_FLUSH_PAD && z0 <= o.z1 + LID_FLUSH_PAD)) return false
    const dh = nearLid ? LID_FLUSH_DH : FLUSH_FOOT_DH
    return p.every((q, i) => Math.abs(e.heights![i] - this.terrain.heightAt(q.x, q.z)) <= dh)
  }
  private liftOnLids(P: number[]): void {
    if (!LID_TOP_GROUND || this.lidList.length === 0) return
    for (let i = 0; i < P.length; i += 3) {
      const x = P[i], z = P[i + 2]
      for (const o of this.lidList) {
        if (x < o.x0 - LID_GROW || x > o.x1 + LID_GROW || z < o.z0 - LID_GROW || z > o.z1 + LID_GROW) continue
        const inside = inOutline(o.ring, x, z, 0)
        // (…and in the band the top reaches past its outline over the trench, what lies down in it: see `growRing`)
        if (!inside && !(LID_GROW > 0 && inOutline(o.grown ??= growRing(o.ring, LID_GROW, LID_GROW_EDGE), x, z, 0))) continue
        const top = this.lidLevel(o, x, z) - LID_TOP_SINK + LID_LAYER_LIFT
        if (inside ? P[i + 1] < top : P[i + 1] < top - LID_GROW_DH) P[i + 1] = top
        break
      }
    }
  }
  /** the spans a viaduct leaps with no supports under it (render/bridge-structures.ts `RAIL_ARCHES`) */
  private readonly railLeaps = new Map<number, { x: number; z: number }[]>()
  /** told each bridge outline (padded) as it arrives: game.ts clears the trees from it */
  private onBridgeOutline?: (ring: { x: number; z: number }[]) => void
  /** every bridge outline grown by a crown's reach, those in already and each to come */
  eachBridgeOutline(fn: (ring: { x: number; z: number }[]) => void): void {
    this.onBridgeOutline = fn
    for (const o of [...this.outlines.values(), ...this.bentOutlines.values()]) fn(padRing(o.ring, BRIDGE_TREE_PAD))
  }
  private structured(e: PackedEdge): boolean {
    // (never a freeway: see bridge-structures.ts `FREEWAY`)
    if (freewayKind(e)) return false
    const n = e.points.length / 2
    const k = Math.floor(n / 2)
    const x = n % 2 ? e.points[2 * k] : (e.points[2 * k - 2] + e.points[2 * k]) / 2
    const z = n % 2 ? e.points[2 * k + 1] : (e.points[2 * k - 1] + e.points[2 * k + 1]) / 2
    for (const o of this.outlines.values()) {
      if (x < o.x0 - 2 || x > o.x1 + 2 || z < o.z0 - 2 || z > o.z1 + 2) continue
      if (inOutline(o.ring, x, z, 1.5)) return true
    }
    for (const o of this.bentOutlines.values()) {
      if (x < o.x0 - 2 || x > o.x1 + 2 || z < o.z0 - 2 || z > o.z1 + 2) continue
      if (inOutline(o.ring, x, z, 1.5) && this.bentOverTracks(o)) return true
    }
    return false
  }
  /** the outlines `straightOutline` refuses: Paris's, some of them a street's bridge over tracks */
  private readonly bentOutlines = new Map<number, { ring: { x: number; z: number }[]; x0: number; x1: number; z0: number; z1: number; tracks?: boolean }>()
  /** Tracks at the edge of it, or under it (a viaduct's own outline has its track up on it, and those are not filed: `tracksIn`). True stays true; false is asked again as the tiles come in. */
  private bentOverTracks(o: { ring: { x: number; z: number }[]; tracks?: boolean }): boolean {
    if (o.tracks) return true
    for (let i = 0, j = o.ring.length - 1; i < o.ring.length; j = i++) {
      const a = o.ring[j], b = o.ring[i], n = Math.ceil(Math.hypot(b.x - a.x, b.z - a.z) / 6) || 1
      for (let k = 0; k <= n; k++) if (this.trackNear(a.x + ((b.x - a.x) * k) / n, a.z + ((b.z - a.z) * k) / n, 8)) return (o.tracks = true)
    }
    return false
  }
  /** the width of the bridge this ramp, of the same name, comes off, or 0 */
  private bridgeWidthAt(e: PackedEdge): number {
    if (!e.name) return 0
    const [tx, tz] = [Math.floor(e.points[0] / TILE), Math.floor(e.points[1] / TILE)]
    // (through the ramps between them: OSM cuts them at every crossing)
    let best = 0
    const seen = new Set<number>([e.id])
    let nodes = new Set([e.a, e.b])
    for (let hop = 0; hop < 3; hop++) {
      const next = new Set<number>()
      for (let a = -1; a <= 1; a++) for (let b = -1; b <= 1; b++) for (const o of this.edgesIn.get(key(tx + a, tz + b)) ?? []) {
        if (seen.has(o.id) || o.name !== e.name || o.foot || !(nodes.has(o.a) || nodes.has(o.b))) continue
        seen.add(o.id)
        if (o.bridge) best = Math.max(best, o.width)
        else if (o.ramp) { next.add(o.a); next.add(o.b) }
      }
      nodes = next
    }
    return best
  }
  /** the main-line tracks on the ground, by tile, as segments: what a street's bridge stands over (Paris) */
  private readonly tracksIn = new Map<string, { ax: number; az: number; bx: number; bz: number }[]>()
  /** at-grade tram track by tile, each piece filed where its middle is (the tram stops' shelters stand by it) */
  private readonly tramsIn = new Map<string, TramSeg[]>()
  private trackNear(x: number, z: number, r: number): boolean {
    const tx = Math.floor(x / TILE), tz = Math.floor(z / TILE)
    for (let a = -1; a <= 1; a++) for (let b = -1; b <= 1; b++) for (const s of this.tracksIn.get(key(tx + a, tz + b)) ?? []) {
      const dx = s.bx - s.ax, dz = s.bz - s.az, t = Math.max(0, Math.min(1, ((x - s.ax) * dx + (z - s.az) * dz) / (dx * dx + dz * dz || 1)))
      if (Math.hypot(s.ax + dx * t - x, s.az + dz * t - z) < r) return true
    }
    return false
  }
  /** does this street's bridge stand over a track? Sampled every 3 m along its middle, across its width */
  private overTracks(e: PackedEdge): boolean {
    if (e.foot || !e.bridge) return false
    const p = e.points
    for (let i = 2; i < p.length; i += 2) {
      const n = Math.ceil(Math.hypot(p[i] - p[i - 2], p[i + 1] - p[i - 1]) / 3) || 1
      for (let k = 0; k <= n; k++) if (this.trackNear(p[i - 2] + ((p[i] - p[i - 2]) * k) / n, p[i - 1] + ((p[i + 1] - p[i - 1]) * k) / n, e.width / 2 + 1)) return true
    }
    return false
  }
  /** the street level of a lid's slab over (x, z), give or take `pad` (render/bridge-structures.ts lidSlab), or null */
  private lidOver(x: number, z: number, pad = 0): number | null {
    for (const o of this.outlines.values()) {
      if (o.lid === undefined || x < o.x0 - pad || x > o.x1 + pad || z < o.z0 - pad || z > o.z1 + pad) continue
      if (inOutline(o.ring, x, z, pad)) return o.lid
    }
    return null
  }
  /** is this point on a bridge's outline, give or take a metre? */
  private onOutline(x: number, z: number): boolean {
    for (const o of this.outlines.values()) {
      if (x < o.x0 - 2 || x > o.x1 + 2 || z < o.z0 - 2 || z > o.z1 + 2) continue
      if (inOutline(o.ring, x, z, 1)) return true
    }
    for (const o of this.bentOutlines.values()) {
      if (x < o.x0 - 2 || x > o.x1 + 2 || z < o.z0 - 2 || z > o.z1 + 2) continue
      if (inOutline(o.ring, x, z, 1) && this.bentOverTracks(o)) return true
    }
    return false
  }
  /** a road deck's pavement width, where it has been widened to take in its sidewalk footways */
  private readonly deckWalk = new Map<number, number>()
  /** elevated railways by tile */
  private readonly railsIn = new Map<string, PackedRail[]>()
  private readonly buildingsIn = new Map<string, PackedBuilding[]>()
  /** fitted sports courts by tile (BUGS.md #214, city/sports.ts) */
  private readonly courtsIn = new Map<string, PackedCourt[]>()
  /** the sports courts in the tiles that are in, within `r` of (x, z) — for the players on them (sim/players.ts) */
  courtsNear(x: number, z: number, r: number): PackedCourt[] {
    const out: PackedCourt[] = []
    for (const list of this.courtsIn.values()) for (const c of list) if (Math.abs(c.x - x) < r && Math.abs(c.z - z) < r) out.push(c)
    return out
  }
  private readonly region: Region
  /** the street clocks' hands (render/clocks.ts), set lazily: the material wants the scene */
  private clockHandsLazy?: Clocks
  private get clockHands(): Clocks {
    return this.clockHandsLazy ??= new Clocks(this.scene, cartoonMaterial(this.scene, 'cartoonStatic', false), this.region.timeZone)
  }
  private streets: StreetIndex | undefined
  /** the through streets only, where the shops have deep café awnings */
  private mainStreets: StreetIndex | undefined
  /** every carriageway, with the same generous reach, for the side-street awnings */
  private awningStreets: StreetIndex | undefined
  private readonly areasIn = new Map<string, (PackedArea & { level?: number })[]>()
  /** every node's position, and how far the streets are cut back from it */
  private readonly nodes = new Map<number, Junction>()

  /**
   * Per-tile layers (terraces, quays, signs…): each builds the meshes for one tile from that tile and its
   * neighbours, and they are disposed with the tile — so a subsystem costs only where the rider is.
   */
  private readonly layers: TileLayer[] = []
  /** the buildings whose walls each tile put in DRAWN_WALLS, to take out with it */
  private readonly drawnIn = new Map<string, number[]>()
  /** where the layers' tile data comes from (the prepared city, cut into tiles) */
  source: TileSource | null = null
  private readonly nearCache = new Map<string, Near>()

  /** the sellers and customers at the market stalls (render/cafe-diners.ts, standing), set by the game */
  marketPeople: CafeDiners | null = null
  private handMarketsLocal: { x: number; z: number; bearing?: number; n: number; style: StallStyle }[] | null = null
  private handMarkets(): { x: number; z: number; bearing?: number; n: number; style: StallStyle }[] {
    if (!this.handMarketsLocal) {
      const proj = new Projection(this.pkg.origin)
      this.handMarketsLocal = (HAND_MARKETS[this.region.id] ?? []).map((m) => ({ ...proj.toLocal(m), bearing: m.bearing, n: m.n, style: m.style }))
    }
    return this.handMarketsLocal
  }

  /** true once render/paris-houses.ts is drawing the suburban houses, so the facade grammar leaves them out */
  housesLayer = false
  addLayer(layer: TileLayer): this {
    if (layer.name === 'parisHouses') this.housesLayer = true
    this.layers.push(layer); this.layerByName.set(layer.name, layer); return this }

  /** subsystems to leave out, for isolating a visual fault */
  private off: Set<string> = new Set()

  omit(what: Set<string>): this { this.off = what; return this }
  /** `?pick=1`: keep the tiles pickable and remember which building each triangle belongs to (debugging) */
  pickable = false

  /**
   * The city from its index: only what is global and small (terrain, region, ground, the whole water
   * bodies). Everything else arrives a tile at a time through `ingest` (PARIS_EXPAND §2): the game streams
   * tiles round the rider, and a tile is built once it and its eight neighbours are in.
   */
  constructor(scene: Scene, meta: CityMeta, atlas: AtlasManifest, assets: string) {
    const pkg = { ...meta, edges: [] as PackedEdge[], areas: [] as PackedArea[] } as unknown as CityPackage
    this.scene = scene
    this.pkg = pkg
    this.atlas = atlas
    this.assets = assets
    this.roadAssets = new URL('../roads/', assets).href
    /*
     * ASK FOR THE ASPHALT NOW, not when the rider is standing on it.
     *
     * Owner, 2026-10-20, on an iPhone: *"the road texture only loads when the user is on top of the road,
     * leading to a disconcerting shift... it's just surprising when it suddenly changes."* It was: a
     * surface's page is fetched by the first material that wants it, and that material is made when the
     * first tile containing that surface is built — which, for the road you are riding on, is the moment
     * you arrive. Over a phone's connection, behind every other asset in the queue, it lands late and the
     * road changes under you.
     *
     * Asked for here it goes into the queue with everything else and is almost always there before the
     * first tile needs it. Only the carriageway: every road is asphalt, it is one 512px page, and warming
     * all ten surfaces would be 13 MB spent on cobblestones and boards that most cities never show.
     */
    setPavementStyle(region(pkg.region).roadPaint === 'paris')
    groundLayerMaterial(scene, this.roadAssets, 'asphalt', 'carriage')
    // …and the pavements' page, which is the grey the owner sees under a road that has not got its own yet
    groundLayerMaterial(scene, this.roadAssets, 'concrete', 'corridor')
    this.terrain = new Terrain(pkg.terrain, TILE)
    // the streets' own level inside their corridors (BUGS.md #38); the occluder keeps the raw ground (its own Terrain)
    this.terrain.grade = (x, z) => (this.off.has('grade') ? null : this.gradeAt(x, z))
    this.terrain.grass = (x, z, raw) => (this.off.has('grade') ? raw : this.grade.grassAt(x, z, raw))
    this.terrain.cut = (x, z) => (this.off.has('grade') ? null : this.grade.cutAt(x, z))
    this.region = region(pkg.region)
    // the runtime pits in the fine ground (city/terrain-tweaks.ts), before any tile's block lands
    if (pkg.origin) this.terrain.tweaks = prepareTweaks([...levelPlanTweaks(this.region.levelPlans), ...(this.region.terrainTweaks ?? [])], new Projection(pkg.origin), (x, z) => this.terrain.rawHeightAt(x, z))
    if (pkg.origin) {
      const proj = new Projection(pkg.origin)
      this.retypes = (this.region.retypeAreas ?? []).map((r) => ({ from: r.from, to: r.to, tint: r.tint, ring: r.ring.flatMap(([lat, lon]) => { const q = proj.toLocal({ lat, lon }); return [q.x, q.z] }) }))
    }
    // the ground at the quay walls read side by side (city/wall-ground.ts), after the tweaks have read it as shipped
    if (WG_ON && pkg.quayWalls?.length) this.terrain.walls = new WallGround(pkg.quayWalls)
    if (pkg.quayWalls?.length) this.waterWalls = new WallGround(pkg.quayWalls, WATER_WALL_LAND)
    // (RIVER_CLAMP, 2026-11-11: inside a river's outline the ground is held RIVER_CLAMP under the sheet, except on a quay wall's land side —
    //  the lidar's banks and shoals stood through the Seine wherever the dry cut opened a hole in it; owner: "grass poking above the water")
    if (RIVER_CLAMP !== null) {
      const ww = wholeWater(pkg), rivers = ww.map((a, i) => ({ a, i })).filter(({ a }) => a.river)
      if (rivers.length) {
        const lv = waterLevels(ww, (x, z) => this.terrain.heightAt(x, z), this.region.riverDrop ?? 0)
        const look = waterLookup(rivers.map(({ a, i }) => {
          const ring = unpackPoints(a.ring)
          let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
          for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
          return { ring, holes: (a.holes ?? []).map(unpackPoints), x0, x1, z0, z1, level: (a.level ?? lv[i]) + 0.03 + RIVER_LIFT - RIVER_CLAMP! }
        }))
        const W = this.waterWalls
        this.terrain.river = (x, z, h) => {
          const top = look(x, z)
          if (top === null || h <= top) return h
          if (W && (W.signed(x, z, WATER_WALL_STEP) ?? -1) > 0) return h
          return top
        }
      }
    }
    const __tg0 = performance.now()
    distantGround(scene, this.terrain, pkg, this.roadAssets)
    distantSea(scene, pkg)
    plog('distantGround total', Math.round(performance.now() - __tg0))
    const __tg1 = performance.now()
    this.occluder = groundOccluder(scene, pkg, this.region.riverDrop ?? 0, this.terrain)
    // the fine ground as tiles bring it (and the coarse again as they drop it): the occluder follows (#240)
    // (`?without=fineocc` keeps it coarse, to see what the fine one changes)
    this.terrain.onTile = (tx, tz) => { if (!this.off.has('fineocc')) this.occluder?.mark(tx, tz) }
    plog('groundOccluder total', Math.round(performance.now() - __tg1))
  }

  /** which tiles' data are in */
  private readonly ingested = new Set<string>()
  private readonly edgeSeen = new Set<number>()
  private readonly railSeen = new Set<number>()
  /** junction node ids by the tile the node stands in */
  private readonly nodesIn = new Map<string, number[]>()
  /** OSM's signal nodes, on a 30 m grid */
  private readonly signalGrid = new Map<string, Point[]>()

  has(k: string): boolean { return this.ingested.has(k) && !this.light.has(k) }

  /**
   * Take one tile's data in. Edges come whole in every tile they touch and are filed once, by their first
   * point, as they always were; only what is on or above the ground (a tunnel, or a way mapped below grade —
   * the Loop's Pedway and Lower Wacker — painted at ground level shows through as a road where there is none,
   * and is populated with traffic and walkers, too, since `edgesNear` feeds both).
   */
  /**
   * The streets' corridors for the terrain's `grade` (BUGS.md #38): each segment of each street at grade, with
   * its heights at both ends and its half-width with the pavements, filed in 10 m cells.
   */
  private readonly grade = new StreetGrade()
  private fileGrade(e: PackedEdge): void { if (this.grade.add(e)) this.terrain.invalidateHeights() }
  /**
   * The corridors forget with the tiles (GRADE_FORGETS, docs/MAP-MEMORY.md): each street counts the ingested tiles that
   * carry it, and leaves the grade when `forget` drops the last. A tile is forgotten two rings past anything that reads
   * one, and its fine ground goes at the same time, so nothing still standing reads a corridor taken out.
   */
  private readonly gradeIn = new Map<string, number[]>()
  private readonly gradeRefs = new Map<number, number>()
  private fileTileGrade(t: TileData): void {
    const ids: number[] = []
    for (const e of t.edges) {
      if (!onSurface(e) || this.onModelLevel(e)) continue
      this.fileGrade(e)
      if (!GRADE_FORGETS) continue
      ids.push(e.id)
      this.gradeRefs.set(e.id, (this.gradeRefs.get(e.id) ?? 0) + 1)
    }
    if (GRADE_FORGETS) this.gradeIn.set(t.key, ids)
  }
  private forgetTileGrade(k: string): void {
    const ids = this.gradeIn.get(k)
    if (!ids) return
    this.gradeIn.delete(k)
    let gone = false
    for (const id of ids) {
      const n = (this.gradeRefs.get(id) ?? 1) - 1
      if (n > 0) { this.gradeRefs.set(id, n); continue }
      this.gradeRefs.delete(id)
      if (this.grade.remove(id)) gone = true
    }
    if (gone) this.terrain.invalidateHeights()
  }
  /** Dry land at (x, z)? Only when its tile is in and has no water piece there — an unloaded tile is not known dry. */
  dryAt(x: number, z: number): boolean {
    const here = this.areasIn.get(key(...tileOf(x, z)))
    if (!here) {
      /*
       * A tile not loaded yet: the package's WHOLE water decides (no breakwaters then, but the shore). It answered "not dry", and a marina
       * is built when its own tile arrives, often before the land beside it — the Marina East Harbor kept its boats
       * over the Marina Green, their hulls buried at the water's level under the lawn and the roads and only their
       * masts standing out of the ground (owner, 2026-10-06).
       */
      return !this.inWholeWater(x, z)
    }
    if (this.waterLevelAt(x, z) === null) return true
    // …or a land area drawn over the water: a breakwater, a quay, a park on the fill (the marina's mole at Fort Baker)
    for (const a of here) {
      if (a.kind === 'water') continue
      const r = a.ring
      let o = false
      for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) {
        if ((r[i + 1] > z) !== (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o
      }
      if (o) return true
    }
    return false
  }
  /** The surface of the water at (x, z), from the tile's water pieces (each carries its body's level), or null. */
  waterLevelAt(x: number, z: number): number | null {
    for (const a of this.areasIn.get(key(...tileOf(x, z))) ?? []) {
      if (a.kind !== 'water' || a.level === undefined) continue
      const r = a.ring
      let o = false
      for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) {
        if ((r[i + 1] > z) !== (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o
      }
      if (o) return a.level + 0.03 + (a.river ? RIVER_LIFT : 0)
    }
    return null
  }

  /** The level of the street whose corridor (x, z) is in — the nearest, where two overlap — or null. */
  gradeAt(x: number, z: number): number | null { return this.grade.at(x, z) }
  /** the highest road surface drawn over a point (city/grade.ts `deckAt`): what a car stands on */
  deckAt(x: number, z: number): number | null { return this.grade.deckAt(x, z) }

  /*
   * LETTING A FAR TILE GO (owner, 2026-10-29: "memory is hitting 3800mb"). game.ts drops a tile's raw data beyond
   * MID + 2, but the city held its buildings, areas and courts for the session, so every tile ever visited stayed —
   * eight jumps across Paris took the heap (after a GC) from 326 MB to 1.1 GB. `forget` lets those go, the bulk of a
   * tile; its streets, junctions and furniture stay (they are filed across tiles behind seen-sets, and small). The
   * tile coming back is ingested light: just what was let go, put back.
   */
  private readonly light = new Set<string>()
  /** the quay walls with a long reach inland, for the water's cut (dropDryWater) */
  private wallsByTile: Map<string, NonNullable<CityPackage['quayWalls']>> | null = null
  private waterWalls: WallGround | null = null
  /** within a quay wall's reach (terrain.walls), in a street's cut, or where a street is levelled off the raw ground (a street's
   *  retaining wall stands at that corridor's edge): where a steep ground triangle stands in front of a wall face (WT_OCC_BANKS) */
  /** a steep ground triangle at a street's edge with a retaining stone over it: the street's FILL side, raised WT_WALL_FACE_RAISE m or
   *  more (the streets' pass builds stone only there, and not on a Paris bridge's outline). Not a cut's bank, nor a quay wall's ground:
   *  nothing stands in front of those, and the ramp is all there is */
  private underStone(v: [number, number, number][]): boolean {
    const t = this.terrain
    let raise = 0
    for (const q of v) raise = Math.max(raise, t.heightAt(q[0], q[2]) - t.rawHeightAt(q[0], q[2]))
    if (raise < WT_WALL_FACE_RAISE) return false
    return !(this.region.viaduct === 'paris' && this.onOutline((v[0][0] + v[1][0] + v[2][0]) / 3, (v[0][2] + v[1][2] + v[2][2]) / 3))
  }
  /** the bake's quay walls, filed by the tile their middle is in */
  private quayWallsByTile(): Map<string, NonNullable<CityPackage['quayWalls']>> {
    if (!this.wallsByTile) {
      this.wallsByTile = new Map()
      for (const w of this.pkg.quayWalls ?? []) { const key = tileKey(Math.floor((w.ax + w.bx) / 2 / TILE), Math.floor((w.az + w.bz) / 2 / TILE)); (this.wallsByTile.get(key) ?? this.wallsByTile.set(key, []).get(key)!).push(w) }
    }
    return this.wallsByTile
  }
  /** a bake quay wall passes within `r` m of x,z (r well under a tile) */
  private nearQuayWall(x: number, z: number, r: number): boolean {
    const by = this.quayWallsByTile(), tx = Math.floor(x / TILE), tz = Math.floor(z / TILE)
    for (let j = -1; j <= 1; j++) for (let i = -1; i <= 1; i++) for (const w of by.get(tileKey(tx + i, tz + j)) ?? []) {
      const dx = w.bx - w.ax, dz = w.bz - w.az, l = dx * dx + dz * dz || 1e-9, t = Math.max(0, Math.min(1, ((x - w.ax) * dx + (z - w.az) * dz) / l))
      if (Math.hypot(w.ax + dx * t - x, w.az + dz * t - z) < r) return true
    }
    return false
  }
  private nearWallOrCut(x: number, z: number): boolean {
    const t = this.terrain
    if (t.walls && t.walls.side(x, z, t.stepAt(x, z)) !== 0) return true
    return Math.abs(t.heightAt(x, z) - t.rawHeightAt(x, z)) > 0.05
  }
  forget(k: string): void {
    if (!this.ingested.has(k) || this.light.has(k)) return
    this.buildingsIn.delete(k)
    this.areasIn.delete(k)
    this.courtsIn.delete(k)
    this.stallCache.delete(k)
    this.forgetTileGrade(k)
    this.light.add(k)
  }

  /** regions.json `retypeAreas`, in local metres: set with the tweaks */
  private retypes: { from: string; to: PackedArea['kind']; ring: number[]; tint?: [number, number, number] }[] = []
  /** LAMP_RULES with their boxes in local metres (render/lamp-rules.ts), made on first use */
  private lampRulesLocal: { rule: LampRule; x0: number; z0: number; x1: number; z1: number }[] | null = null
  /** the famous-lamp rule a street falls under, if any: its name, and its middle point inside the rule's box */
  private lampRuleFor(e: { name?: string }, pts: { x: number; z: number }[]): LampRule | null {
    if (!e.name || !this.pkg.origin || pts.length === 0) return null
    if (!this.lampRulesLocal) {
      const proj = new Projection(this.pkg.origin)
      this.lampRulesLocal = LAMP_RULES.map((rule) => {
        const a = proj.toLocal({ lat: rule.box[0], lon: rule.box[1] }), b = proj.toLocal({ lat: rule.box[2], lon: rule.box[3] })
        return { rule, x0: Math.min(a.x, b.x), z0: Math.min(a.z, b.z), x1: Math.max(a.x, b.x), z1: Math.max(a.z, b.z) }
      })
    }
    const m = pts[pts.length >> 1]
    for (const r of this.lampRulesLocal) {
      if (r.rule.streets.includes(e.name) && m.x >= r.x0 && m.x <= r.x1 && m.z >= r.z0 && m.z <= r.z1) return r.rule
    }
    return null
  }

  ingest(t: TileData): void {
    for (const r of this.retypes) {
      for (const a of t.areas) {
        if (a.kind !== r.from) continue
        const p = unpackPoints(a.ring)
        let x = 0, z = 0
        for (const q of p) { x += q.x; z += q.z }
        if (p.length && inRing(r.ring, x / p.length, z / p.length)) { a.kind = r.to; delete (a as { level?: number }).level; if (r.tint) { (a as { tint?: [number, number, number] }).tint = r.tint; delete a.surface } }
      }
    }
    if (this.light.has(t.key)) {
      this.light.delete(t.key)
      const [tx, tz] = t.key.split(',').map(Number)
      this.terrain.addTile(tx, tz, t.terrain)
      this.buildingsIn.set(t.key, t.buildings)
      this.areasIn.set(t.key, t.areas.map((a) => ({ ...a, level: a.level })))
      if (t.courts && t.courts.length > 0) this.courtsIn.set(t.key, t.courts)
      this.fileTileGrade(t)
      return
    }
    if (this.ingested.has(t.key)) return
    this.ingested.add(t.key)
    if (t.plantings.length > 0) this.plantingsIn.set(t.key, t.plantings)
    if (this.region.viaduct === 'paris') addRailDecks(t)
    /*
     * The tile's own fine ground FIRST, before anything reads a height (BUGS.md #206c). `build()` is gated
     * on all nine neighbours having been ingested (`ready`), so by the time a tile's meshes are draped its
     * own block and its neighbours' are all registered — which is what keeps a building pad or a junction
     * apron that spills over the border off the coarse fallback and onto the same fine ground as the tile
     * it spills into.
     */
    {
      const [tx, tz] = t.key.split(',').map(Number)
      this.terrain.addTile(tx, tz, t.terrain)
    }
    // (not a walk on a model's paved level: the ground is sunk under the model there, and benched up to the walk it stood as a lawn over the paving)
    this.fileTileGrade(t)
    for (const b of t.bridges ?? []) {
      if (this.outlines.has(b.id)) continue
      const ring = unpackPoints(b.ring)
      if (b.name && RAIL_ARCHES.has(b.name) && !this.railLeaps.has(b.id)) this.railLeaps.set(b.id, ring)
      // (a bent outline gets no structure, so its ways keep their own decks: bridge-axis.ts `straightOutline`)
      const bent = !straightOutline(ring) && !FLARED_OUTLINES.has(b.name ?? '')
      // (…but a street's bridge over tracks, whatever its shape, has one: render/rail-overbridge.ts. Which those are is asked once the tracks are in: `bentOverTracks`)
      if (bent && this.region.viaduct !== 'paris') continue
      let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
      for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
      if (bent) this.bentOutlines.set(b.id, { ring, x0, x1, z0, z1 })
      else { this.outlines.set(b.id, { ring, x0, x1, z0, z1, lid: b.lid?.y }); if (b.lid && !this.lidList.some((o) => o.id === b.id)) this.lidList.push({ id: b.id, ring, x0, x1, z0, z1, y: b.lid.y }) }
      // no tree grows through it (owner, 2026-11-07, Pont National): the outline and a crown's reach round it is a clearing
      this.onBridgeOutline?.(padRing(ring, BRIDGE_TREE_PAD))
    }
    for (const p of t.pois ?? []) if (p.kind === 'shop' || p.kind === 'food') this.bucket(this.shopsIn, p.x, p.z, { x: p.x, z: p.z })
    for (const whole of t.edges) {
      if (!onSurface(whole) || this.edgeSeen.has(whole.id)) continue
      this.edgeSeen.add(whole.id)
      // (a foot ramp lying on the ground at every vertex is a footway on it, painted like any other: the Parvis Notre-Dame's paths,
      //  drawn as decks linear between vertices 5 m apart, floated up to 0.8 m over the paving's dips as grey bars — FLUSH_FOOT_RAMPS)
      const raised = isRaised(whole, this.terrain) && !(FLUSH_FOOT_RAMPS && this.region.viaduct === 'paris' && whole.foot && whole.ramp && !whole.bridge && whole.kind !== 'steps' && this.flushRamp(whole, false))
      if (raised) this.raisedIds.add(whole.id)
      // (a long ground way in pieces, each drawn by the tile it starts in: see `splitLong`)
      for (const e of raised ? [whole] : splitLong(whole)) {
        this.bucket(this.edgesIn, e.points[0], e.points[1], e)
        // Where streets meet, and how far back each one has to be cut. The radius is set by the WIDEST
        // street at the junction: a narrow lane joining a boulevard is cut back to the boulevard's kerb line.
        const pts = unpackPoints(e.points)
        // which way the street leaves each of its ends, taken over its first few metres: a curving street
        // leaves the junction in one direction and arrives somewhere else entirely
        const ends = [
          { id: e.a, from: pts[0], to: pts[Math.min(1, pts.length - 1)] },
          { id: e.b, from: pts[pts.length - 1], to: pts[Math.max(0, pts.length - 2)] },
        ]
        for (const { id, from, to } of ends) {
          const dx = to.x - from.x
          const dz = to.z - from.z
          const len = Math.hypot(dx, dz) || 1
          const arm = { ux: dx / len, uz: dz / len, half: e.width / 2, foot: e.foot, surface: e.surface, raised, edgeId: e.id }
          const r = e.width / 2 + 0.7
          const got = this.nodes.get(id)
          if (got) {
            got.radius = Math.max(got.radius, r)
            got.walk = Math.max(got.walk, e.walk)
            // a junction is in the park only if every way meeting there is: a park road meeting a city street
            // at the Stanyan Street gate still needs the city's apron on the city's side
            got.park = got.park && !!e.park
            got.edges++
            got.arms.push(arm)
          } else {
            this.nodes.set(id, { at: from, radius: r, walk: e.walk, edges: 1, arms: [arm], park: !!e.park })
            this.bucket(this.nodesIn, from.x, from.z, id)
          }
        }
      }
    }
    this.buildingsIn.set(t.key, t.buildings)
    for (const f of t.furniture) {
      if (f.kind === 'signals') {
        const g = `${Math.floor(f.x / 30)},${Math.floor(f.z / 30)}`
        ;(this.signalGrid.get(g) ?? this.signalGrid.set(g, []).get(g)!).push(f)
      } else this.bucket(this.pointsIn, f.x, f.z, f)
    }
    /*
     * And a newsstand by every métro station, where the region has them: the green kiosque stands at the top
     * of the stairs in half of Paris's squares (user request). One per station — entrances within 60 m are
     * one station — seven metres along the pavement from the first entrance; none where a kiosk is near.
     */
    if (this.region.pointFurniture.kiosk === 'paris') {
      const [tx, tz] = t.key.split(',').map(Number)
      const stands: { x: number; z: number }[] = []
      for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
        for (const f of this.pointsIn.get(key(tx + dx, tz + dz)) ?? []) if (f.kind === 'kiosk') stands.push(f)
      }
      for (const f of t.furniture) {
        if (f.kind !== 'metro') continue
        if (stands.some((q) => Math.hypot(q.x - f.x, q.z - f.z) < 60)) continue
        const h = this.streetBearing(f.x, f.z)
        const k = { x: f.x + Math.sin(h) * 7, z: f.z + Math.cos(h) * 7, kind: 'kiosk' as const }
        stands.push(k)
        this.bucket(this.pointsIn, k.x, k.z, k)
      }
    }
    {
      const [tx, tz] = t.key.split(',').map(Number)
      const mine: TramSeg[] = []
      for (const r of t.rails) {
        if (r.kind !== 'tram' || r.heights || r.disused) continue
        for (let i = 2; i < r.points.length; i += 2) {
          const mx = (r.points[i - 2] + r.points[i]) / 2, mz = (r.points[i - 1] + r.points[i + 1]) / 2
          if (Math.floor(mx / TILE) !== tx || Math.floor(mz / TILE) !== tz) continue
          mine.push({ ax: r.points[i - 2], az: r.points[i - 1], bx: r.points[i], bz: r.points[i + 1], cable: !!r.cable })
        }
      }
      this.tramsIn.set(key(tx, tz), mine)
    }
    if (this.region.viaduct === 'paris') for (const r of t.rails) {
      if (r.kind !== 'rail' || r.funicular) continue
      const [tx, tz] = t.key.split(',').map(Number)
      for (let i = 2; i < r.points.length; i += 2) {
        const mx = (r.points[i - 2] + r.points[i]) / 2, mz = (r.points[i - 1] + r.points[i + 1]) / 2
        // (a tile carries a whole way, and the tile it starts in files each piece: filed here if its middle is here, or it would be filed again by every tile it crosses)
        if (Math.floor(mx / TILE) !== tx || Math.floor(mz / TILE) !== tz) continue
        // (a track on the ground or its bed: one standing clear of it is a viaduct, and nothing stands over that)
        if (r.heights && (r.heights[i / 2 - 1] + r.heights[i / 2]) / 2 - this.terrain.rawHeightAt(mx, mz) > 2) continue
        const k = key(tx, tz)
        const list = this.tracksIn.get(k) ?? []
        list.push({ ax: r.points[i - 2], az: r.points[i - 1], bx: r.points[i], bz: r.points[i + 1] })
        this.tracksIn.set(k, list)
      }
    }
    for (const r of t.rails) {
      if (!r.bridge || !r.heights || this.railSeen.has(r.id)) continue
      this.railSeen.add(r.id)
      // in every tile it crosses: each draws its own spans of it (render/bridges.ts railDeck)
      for (const tk of tilesOfLine(r.points)) {
        const list = this.railsIn.get(tk)
        if (list) list.push(r)
        else this.railsIn.set(tk, [r])
      }
    }
    // the tile's own clipped pieces of each area (city/tiles.ts): water carries its whole body's level
    this.areasIn.set(t.key, t.areas.map((a) => ({ ...a, level: a.level })))
    // the sports courts whose CENTRE is in this tile (BUGS.md #214): fitted whole at bake, never clipped
    if (t.courts && t.courts.length > 0) this.courtsIn.set(t.key, t.courts)
  }

  /** Every tile round k has its data in (the ones the city has at all), so k can be built. */
  private ready(k: string): boolean {
    const [tx, tz] = k.split(',').map(Number)
    for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
      const n = key(tx + dx, tz + dz)
      // (a tile let go by `forget` is not in until it is ingested again: built before that, it came up with no buildings
      //  and no landmarks, its shop signs standing in the air — owner, 2026-10-30, 48.871664 2.299175)
      if ((!this.ingested.has(n) || this.light.has(n)) && (this.exists?.(n) ?? true)) return false
    }
    return true
  }

  /** which tiles the city has at all (the index's list); a missing neighbour past the edge is not waited for */
  exists: ((k: string) => boolean) | null = null

  /** every signal head drawn, by tile: which approach it controls and where its red, amber and green lamps are */
  readonly heads = new Map<string, SignalHead[]>()
  /** every junction the renderer has drawn lights at, for the traffic's signal timing (sim/signals.ts) */
  readonly lit = new Set<number>()
  private readonly litTiles = new Set<string>()
  /** has the renderer decided yet whether this junction has lights (its tile has been built)? */
  litDecided(nodeId: number): boolean {
    const n = this.nodes.get(nodeId)
    return !!n && this.litTiles.has(key(...tileOf(n.at.x, n.at.z)))
  }

  /** The junctions of tile k that carry lights: mapped signals within 15 m, or the rule (see below). */
  private lightsIn(k: string): Set<number> {
    const drive = (n: Junction): number => n.arms.filter((a) => !a.foot && a.half >= 3).length
    const [tx, tz] = k.split(',').map(Number)
    const around: [number, Junction][] = []
    for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
      for (const id of this.nodesIn.get(key(tx + dx, tz + dz)) ?? []) around.push([id, this.nodes.get(id)!])
    }
    const signalled = (n: Junction): boolean => {
      if (n.arms.filter((a) => !a.foot).length < 2) return false
      const gx = Math.floor(n.at.x / 30)
      const gz = Math.floor(n.at.z / 30)
      for (let dx = -1; dx <= 1; dx++) for (let dz = -1; dz <= 1; dz++) {
        if ((this.signalGrid.get(`${gx + dx},${gz + dz}`) ?? []).some((q) => Math.hypot(q.x - n.at.x, q.z - n.at.z) < 15)) return true
      }
      return false
    }
    const big = around.filter(([, n]) => drive(n) >= 3)
    const lit: [number, Junction][] = []
    for (const [id, n] of around) {
      const d = drive(n)
      const byRule = d >= 3 && n.walk >= 1.2
      if (!byRule && !signalled(n)) continue
      if (d < 3 && big.some(([, b]) => Math.hypot(b.at.x - n.at.x, b.at.z - n.at.z) < 25)) continue
      if (d < 2) continue
      /*
       * NO TRAFFIC LIGHTS IN THE PARK, and this is a THIRD path — the one the furniture rule and the sign
       * rule both miss. The owner, 2026-09-25: *"it has parking meters and traffic lights everywhere, which
       * don't exist in GGP."* A signal is not drawn from the furniture bucket like a post box; it is drawn
       * per ARM at a junction, from `pads`, so suppressing `signals` in the tile's furniture never touched
       * it. (The `byRule` half is already dead in a park, because the rule wants a pavement and the park has
       * none — what survives is the mapped `highway=traffic_signals` node, and GGP has plenty of those.)
       *
       * The exception is real and is the same one the widths use: where a classified THROUGH-route crosses
       * the park — Crossover Drive, the Great Highway — the lights genuinely exist and the junction is a
       * proper signalled crossroads. A park lane is capped at 6.5 m so its widest arm is 3.25 m of
       * half-width; a through-route keeps its own 13-14 m. Five metres of half-width separates them
       * cleanly, and it separates them by what the road IS rather than by its name.
       */
      if (n.park && !n.arms.some((a) => !a.foot && a.half >= 5)) continue
      lit.push([id, n])
    }
    const out = new Set<number>()
    const mine = new Set(this.nodesIn.get(k) ?? [])
    for (const [id, n] of lit) {
      if (!mine.has(id)) continue
      // of lit junctions within 18 m the one with more roads wins; a tie goes to the lower id
      const beaten = lit.some(([other, o]) => other !== id && Math.hypot(o.at.x - n.at.x, o.at.z - n.at.z) < 18
        && (drive(o) > drive(n) || (drive(o) === drive(n) && other < id)))
      if (!beaten) out.add(id)
    }
    return out
  }

  /**
   * A bridge's sidewalks, mapped as their own footway bridges beside the road bridge (the Pont Marie has
   * two): the road deck's pavements already are them. Drawn separately, each got its own slab and parapets
   * and the bridge came out as three bridges side by side. A named footbridge in its own design (bridges.ts
   * BRIDGE_STYLES) takes in the unnamed footways OSM maps along it, as a road deck takes its sidewalks — else
   * they drew the generic piers over its arch ribs. Worked out over the tile and its neighbours.
   */
  /**
   * A hand-modelled structure claims the OSM ways under it (BUGS.md #136).
   *
   * `sf/yerba-buena.ts` builds both Howard Street skybridges; OSM has them as way/940154716 and
   * way/1116462961, and every raised ride-graph edge gets a deck here and generic piers in bridges.ts — so
   * each bridge rendered twice, and the duplicate's piers were the dark column under the glazed one. A way
   * id cannot be matched (`PackedEdge` carries none: the bake discards it), so the match is GEOMETRIC: the
   * edge's midpoint inside the declared footprint, at a height inside the model's own band.
   *
   * ORDER. Landmarks and tiles arrive in either order, and both are handled, so neither can be wrong:
   *   - tile first: this scans every edge already filed, and DROPS any built tile that drew one of them, so
   *     `update()` builds it again without the duplicate. Synchronous, so a shot tool waiting on `idle`
   *     cannot catch the intermediate state.
   *   - landmark first: `coverEdges()` runs at every tile build against the areas standing then.
   * The two are the same test; only when it runs differs.
   */
  /**
   * Street-level paving a landmark asks for (MeshBuilder.grounds): drawn with the tile's areas, over them, draped like
   * them. Any tile it reaches that is already built is built again.
   */
  paveGround(ring: { x: number; z: number }[]): void {
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    this.pavedGrounds.push({ ring, x0, x1, z0, z1 })
    for (let tz = Math.floor(z0 / TILE); tz <= Math.floor(z1 / TILE); tz++) {
      for (let tx = Math.floor(x0 / TILE); tx <= Math.floor(x1 / TILE); tx++) this.rebuild(key(tx, tz))
    }
  }

  noFigureIn(ring: { x: number; z: number }[], pad = FIGURE_PAD): void {
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    this.addFigureFree({ ring, x: (x0 + x1) / 2, z: (z0 + z1) / 2, r: Math.hypot(x1 - x0, z1 - z0) / 2 + pad }, pad)
  }

  noFigureNear(x: number, z: number, r: number): void { this.addFigureFree({ x, z, r }, 0) }

  private addFigureFree(a: { ring?: { x: number; z: number }[]; x: number; z: number; r: number }, pad: number): void {
    this.figureFree.push(a)
    const stale = new Set<string>()
    // (only the points the NEW area takes: tested against every area, each landmark placed rebuilt every tile with a figure in any
    //  footprint — with landmarks placed a few a frame, tiles were torn down and their jobs aborted over and over; 2026-11-30)
    const inA = (x: number, z: number): boolean => Math.hypot(x - a.x, z - a.z) <= a.r && (!a.ring || inOutline(a.ring, x, z, FIGURE_PAD))
    for (const [k, list] of this.pointsIn) if (list.some((f) => FIGURE_KINDS.has(f.kind) && inA(f.x, f.z))) stale.add(k)
    for (const k of stale) this.rebuild(k)
  }

  private figureTaken(x: number, z: number): boolean {
    return this.figureFree.some((a) => Math.hypot(x - a.x, z - a.z) <= a.r && (!a.ring || inOutline(a.ring, x, z, FIGURE_PAD)))
  }

  coverRaised(c: { ring: { x: number; z: number }[]; y0: number; y1: number }): void {
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const q of c.ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    const a = { ...c, x0, x1, z0, z1 }
    this.coverAreas.push(a)
    const stale = new Set<string>()
    for (const [k, list] of this.edgesIn) {
      for (const e of list) if (this.takeEdge(a, e)) stale.add(k)
    }
    // …and the OSM `building:part` stacks of the structure itself, which are buildings, not raised edges
    for (const [k, list] of this.buildingsIn) {
      if (list.some((b) => this.coversBuilding(b))) stale.add(k)
    }
    // and the bake's own bridge polygon, which bridge-structures.ts builds whole from the tile its centre is
    // in: way/1116462960 is the open bridge's deck, and left alone it doubles the model on its own
    for (const [id, o] of this.outlines) {
      if (this.coveredOutlines.has(id)) continue
      let mx = 0, mz = 0
      for (const q of o.ring) { mx += q.x; mz += q.z }
      mx /= o.ring.length
      mz /= o.ring.length
      if (mx < a.x0 - 2 || mx > a.x1 + 2 || mz < a.z0 - 2 || mz > a.z1 + 2) continue
      if (!inOutline(a.ring, mx, mz, 2)) continue
      this.coveredOutlines.add(id)
      console.info(`cover: bridge outline ${id} is drawn by a hand-built landmark`)
      const [tx, tz] = tileOf(mx, mz)
      stale.add(key(tx, tz))
    }
    // …and the subway-entrance points it draws itself (the BART plazas)
    for (const [k, list] of this.pointsIn) if (list.some((f) => f.kind === 'metro' && this.inCover(f.x, f.z))) stale.add(k)
    for (const [k, list] of this.edgesIn) if (list.some((e) => e.kind === 'steps' && this.inCover(e.points[Math.floor(e.points.length / 4) * 2], e.points[Math.floor(e.points.length / 4) * 2 + 1]))) stale.add(k)
    let dropped = 0
    for (const k of stale) if (this.rebuild(k)) dropped++
    if (stale.size > 0) console.info(`cover: ${stale.size} tile(s) touched, ${dropped} already built and dropped to be built again`)
  }

  /**
   * Is this baked bridge outline drawn by a landmark instead? (render/bridge-structures.ts asks)
   *
   * Answered against the footprints standing NOW, not only against the ones `coverRaised` scanned: an
   * outline ingested after its landmark was placed — a tile that streams in later — is in neither set and
   * would otherwise be drawn. This is to outlines what `coverEdges` is to edges, so both are order-free.
   */
  coversOutline(id: number): boolean {
    if (this.coveredOutlines.has(id)) return true
    const o = this.outlines.get(id)
    if (!o || this.coverAreas.length === 0) return false
    let mx = 0, mz = 0
    for (const q of o.ring) { mx += q.x; mz += q.z }
    mx /= o.ring.length
    mz /= o.ring.length
    for (const a of this.coverAreas) {
      if (mx < a.x0 - 2 || mx > a.x1 + 2 || mz < a.z0 - 2 || mz > a.z1 + 2) continue
      if (!inOutline(a.ring, mx, mz, 2)) continue
      this.coveredOutlines.add(id)
      console.info(`cover: bridge outline ${id} is drawn by a hand-built landmark`)
      return true
    }
    return false
  }

  /**
   * Is this building part of a structure a landmark draws itself? (BUGS.md #211)
   *
   * The Golden Gate and Bay Bridge towers are mapped in OSM as stacks of `building:part=yes` steel pieces
   * — `description=leg_1`, `top_mast_3`, `bridge:support=pier` — each with its own `height` and
   * `min_height`. The classifier gives them a facade, so they stand over the water as the tallest
   * "buildings" in the city (BUGS.md #182 found 63 of them) AND the bridge's own model draws the towers a
   * second time. The owner, 2026-09-24: *"We don't really need anything from OSM except the footprint and
   * the path. The OSM having a somewhat okay representation of the structure is a pure accident, it's not
   * good enough to actually use."*
   *
   * So a building inside a `coversRaised` footprint goes — but only one that is STRUCTURE: stacked
   * (`minHeight > 0`, which every segment above the bottom of a stack is) or tall enough to be part of a
   * bridge rather than under it (> 45 m, #182's own threshold). Fort Point, the Roundhouse and the toll
   * plaza sit under the south approach at a dozen metres and are real buildings; they stay.
   */
  coversBuilding(b: Pick<PackedBuilding, 'ring' | 'height' | 'minHeight'>): boolean {
    if (this.coverAreas.length === 0) return false
    /*
     * Structure, by three signs, any one of which is enough: STACKED (`minHeight > 0` — every segment above
     * the bottom of a `building:part` stack), TALL (> 45 m, #182's own threshold, which no building under a
     * bridge reaches), or PAPER-THIN (a tagged height under half a metre: the south tower's pier and its
     * fender come through at 0.01 m, which is not a building at any threshold). A building with no tagged
     * height at all is NOT thin — it is an ordinary building the bake will give storeys to.
     */
    const tall = (b.height ?? 0) > 45
    const thin = b.height !== undefined && b.height < 0.5
    if ((b.minHeight ?? 0) <= 0 && !tall && !thin) return false
    const r = unpackPoints(b.ring)
    let mx = 0, mz = 0
    for (const q of r) { mx += q.x; mz += q.z }
    mx /= r.length
    mz /= r.length
    for (const a of this.coverAreas) {
      if (mx < a.x0 - 2 || mx > a.x1 + 2 || mz < a.z0 - 2 || mz > a.z1 + 2) continue
      if (inOutline(a.ring, mx, mz, 2)) return true
    }
    return false
  }

  /** one raised edge against one declared footprint; true when it was taken */
  /** Is this point on a roadway slab some bridge model DRAWS? (game.ts: `BridgeDecks.drawn`, src/city/bridge-decks.ts) */
  modelDeck: ((x: number, z: number) => boolean) | null = null

  /** The stretches of a way that lie outside every model's footprint, as ways of their own (for the generic deck). */
  private outsideCovers(e: PackedEdge): PackedEdge[] {
    if (!e.heights) return []
    const n = e.points.length / 2
    const inside = (i: number): boolean => {
      const x = e.points[i * 2]
      const z = e.points[i * 2 + 1]
      // (a bridge model's footprint is the box round its whole mesh — the Golden Gate's is 124 m wide, for the
      // fender round its south pier — so where the models' decks are known, those say what the model draws)
      if (this.modelDeck?.(x, z)) return true
      // …and any OTHER model's footprint counts by its outline: a cover area whose middle is on no declared deck is
      // not a bridge model (the Japanese Tea Garden's two garden bridges were drawn twice, a plank in the air, #238)
      return this.coverAreas.some((a) => x >= a.x0 - 2 && x <= a.x1 + 2 && z >= a.z0 - 2 && z <= a.z1 + 2
        && !(this.modelDeck && this.modelDeck((a.x0 + a.x1) / 2, (a.z0 + a.z1) / 2)) && inOutline(a.ring, x, z, 2))
    }
    const out: PackedEdge[] = []
    let from = -1
    for (let i = 0; i <= n; i++) {
      const outside = i < n && !inside(i)
      if (outside && from < 0) from = i
      if (!outside && from >= 0) {
        // (from the last point inside, so the stretch meets the model's deck; nothing for a scrap)
        const a = Math.max(0, from - 1)
        if (i - a >= 2) out.push({ ...e, points: e.points.slice(a * 2, i * 2), heights: e.heights.slice(a, i) })
        from = -1
      }
    }
    return out
  }

  private takeEdge(a: { ring: { x: number; z: number }[]; y0: number; y1: number; x0: number; x1: number; z0: number; z1: number }, e: PackedEdge): boolean {
    if (!this.raisedIds.has(e.id) || this.coveredDecks.has(e.id)) return false
    const mid = Math.floor(e.points.length / 4) * 2
    const mx = e.points[mid]
    const mz = e.points[mid + 1]
    if (mx < a.x0 - 2 || mx > a.x1 + 2 || mz < a.z0 - 2 || mz > a.z1 + 2) return false
    if (!inOutline(a.ring, mx, mz, 2)) return false
    // at a COMPARABLE height: a street-level way crossing under a skywalk is not the skywalk. 3 m of slack,
    // because the graph's bridge heights come from a rule in tools/bridges.ts, not from this structure.
    const my = e.heights?.[mid / 2]
    if (my !== undefined && (my < a.y0 - 3 || my > a.y1 + 3)) return false
    this.coveredDecks.add(e.id)
    console.info(`cover: raised edge ${e.id} is drawn by a hand-built landmark`)
    return true
  }

  /** inside any hand-built model's declared footprint (`coverRaised`) */
  /** OSM's point furniture within `r` metres (a kiosk, a column, a toilet): what the overhead line's poles keep clear of */
  furnitureNear(x: number, z: number, r: number): boolean {
    const tx = Math.floor(x / TILE), tz = Math.floor(z / TILE)
    for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
      for (const f of this.pointsIn.get(key(tx + dx, tz + dz)) ?? []) if (Math.hypot(f.x - x, f.z - z) < r) return true
    }
    return false
  }

  inCover(x: number, z: number): boolean {
    return this.coverAreas.some((a) => x >= a.x0 - 1 && x <= a.x1 + 1 && z >= a.z0 - 1 && z <= a.z1 + 1 && inOutline(a.ring, x, z, 1))
  }

  /** every raised edge filed in this tile against the footprints declared so far (the landmark-first order) */
  private coverEdges(k: string): void {
    if (this.coverAreas.length === 0) return
    for (const e of this.edgesIn.get(k) ?? []) {
      for (const a of this.coverAreas) if (this.takeEdge(a, e)) break
    }
  }

  /** drop a built tile so `update()` builds it again — the same disposal as going out of range */
  private rebuild(k: string): boolean {
    const job = this.jobs.find((j) => j.k === k)
    if (job) { this.abortJob(job); return true }
    const t = this.tiles.get(k)
    if (!t) return false
    this.buildStats.rebuilds++
    for (const m of t.meshes) m.dispose()
    for (const [name, ms] of t.layers) { for (const m of ms) m.dispose(); this.layerByName.get(name)?.release?.(k) }
    this.wallace?.release(k)
    this.marketPeople?.dropTile(k)
    this.tiles.delete(k)
    this.nearCache.delete(k)
    this.heads.delete(k)
    this.dropDrawn(k)
    return true
  }

  private decksNear(k: string): void {
    const [tx, tz] = k.split(',').map(Number)
    const edges: PackedEdge[] = []
    for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) edges.push(...(this.edgesIn.get(key(tx + dx, tz + dz)) ?? []))
    const raisedRoads = edges.filter((e) => this.raisedIds.has(e.id) && (!e.foot || (e.name !== undefined && BRIDGE_STYLES[e.name] !== undefined)))
    for (const e of edges) {
      if (!e.foot || !this.raisedIds.has(e.id) || this.coveredDecks.has(e.id)) continue
      if (e.name && BRIDGE_STYLES[e.name]) continue
      const mid = Math.floor(e.points.length / 4) * 2
      const mx = e.points[mid]
      const mz = e.points[mid + 1]
      for (const r of raisedRoads) {
        let d = Infinity
        for (let i = 2; i < r.points.length; i += 2) {
          const ax = r.points[i - 2], az = r.points[i - 1], bx = r.points[i], bz = r.points[i + 1]
          const sx = bx - ax, sz = bz - az
          const l2 = sx * sx + sz * sz || 1
          const t = Math.max(0, Math.min(1, ((mx - ax) * sx + (mz - az) * sz) / l2))
          d = Math.min(d, Math.hypot(mx - ax - sx * t, mz - az - sz * t))
        }
        if (d >= r.width / 2 + r.walk + 8) continue
        // the road deck's pavement is widened out to take the footway in — the real deck is that wide
        this.coveredDecks.add(e.id)
        this.deckWalk.set(r.id, Math.max(this.deckWalk.get(r.id) ?? r.walk, d + e.width / 2 - r.width / 2))
        break
      }
    }
  }

  /**
   * How wide the carriageway a crossing spans actually is.
   *
   * A crossing way runs pavement to pavement, which is wider than the road by two pavements, and OSM does
   * not say which street it crosses. The answer is the widest carriageway whose centre line passes close to
   * the crossing's own midpoint — which is the street it is a crossing of.
   */
  private waterRings: { ring: Point[]; holes: Point[][]; x0: number; x1: number; z0: number; z1: number }[] | null = null

  /**
   * The coastline, indexed, for the beach bands (render/shore.ts, BUGS.md #200). Built ONCE for the city
   * rather than per tile: a tile's clipped piece of the sea carries invented edges along the tile border,
   * and sand beside one would paint itself wet. `undefined` = not built yet, `null` = this city has no sea.
   */
  private shore: ShoreIndex | null | undefined = undefined

  /**
   * BAND 1: the revetment, filed by tile (render/shore.ts, BUGS.md #200). A mapped `barrier=retaining_wall`
   * becomes a rip-rap band ONLY where it is a sea defence, because the same tag holds up a terraced garden
   * in Noe Valley and a grey rubble strip across somebody's front steps would be worse than nothing. TWO
   * gates, both from data and neither a list of beach names: within `REVETMENT_OF_SHORE` of the coastline
   * (measured: the Ocean Beach walls sit 80-210 m from it, because the beach is wide), and — at draw time —
   * in a tile that has SAND in it. A wall between a beach and the road is a revetment; a wall 200 m from
   * the water with no sand near it is a wall.
   */
  private revetmentIn: Map<string, Point[][]> | null = null
  private railingIn: Map<string, { pts: Point[]; wall: boolean; retaining?: number }[]> | null = null

  /** the park railings and walls (PackedWall.railing) in a tile, each piece filed by the tile it starts in */
  private railingsOf(k: string): { pts: Point[]; wall: boolean; retaining?: number }[] {
    if (!this.railingIn) {
      this.railingIn = new Map()
      for (const w of this.pkg.walls ?? []) {
        if (!w.railing) continue
        const pts = unpackPoints(w.points)
        for (let i = 1; i < pts.length; i++) {
          const at = key(...tileOf(pts[i - 1].x, pts[i - 1].z))
          const list = this.railingIn.get(at) ?? []
          list.push({ pts: [pts[i - 1], pts[i]], wall: w.railing === 'wall', ...(w.railing === 'retaining' ? { retaining: w.height ?? 0 } : {}) })
          this.railingIn.set(at, list)
        }
      }
    }
    return this.railingIn.get(k) ?? []
  }

  private gardenFiled: GardenTiles | null = null
  gardenTiles(): GardenTiles | null {
    if (!this.gardenFiled && this.pkg.garden) this.gardenFiled = new GardenTiles(this.pkg.garden, TILE, this.pkg.origin ? new Projection(this.pkg.origin) : undefined)
    return this.gardenFiled
  }

  private revetments(k: string): Point[][] {
    if (!this.revetmentIn) {
      const REVETMENT_OF_SHORE = 250
      this.revetmentIn = new Map()
      const shore = this.shoreIndex()
      for (const w of this.pkg.walls ?? []) {
        if (w.railing) continue          // (a park's enclosure, not a revetment: `railingsOf`)
        const pts = unpackPoints(w.points)
        if (pts.length < 2) continue
        if (!w.sea) {
          if (!shore) continue
          // the wall's own midpoint answers for it: these ways are tens of metres long, not kilometres
          const m = pts[Math.floor(pts.length / 2)]
          if (shoreDistance(shore, m.x, m.z) >= REVETMENT_OF_SHORE) continue
        }
        // filed by the tile each PIECE falls in, so a long wall is drawn in all of them and only once each
        let run: Point[] = [pts[0]]
        let at = key(...tileOf(pts[0].x, pts[0].z))
        const flush = (): void => {
          if (run.length > 1) {
            const list = this.revetmentIn!.get(at) ?? []
            list.push(run)
            this.revetmentIn!.set(at, list)
          }
        }
        for (let i = 1; i < pts.length; i++) {
          const t = key(...tileOf(pts[i].x, pts[i].z))
          run.push(pts[i])
          if (t !== at) { flush(); at = t; run = [pts[i]] }
        }
        flush()
      }
    }
    return this.revetmentIn.get(k) ?? []
  }

  private shoreIndex(): ShoreIndex | null {
    if (this.shore === undefined) {
      const sea = wholeWater(this.pkg).filter((a) => a.sea)
      const rings: { x: number; z: number }[][] = []
      for (const a of sea) {
        rings.push(unpackPoints(a.ring))
        for (const h of a.holes ?? []) rings.push(unpackPoints(h))
      }
      this.shore = rings.length > 0 ? buildShore(rings, this.pkg.box) : null
    }
    return this.shore
  }

  /**
   * Is (x, z) in the package's water, the whole bodies (an island's hole is land)? Without any tile: the edges of every
   * ring bucketed into 8 m bands of z, so a test counts the crossings of only the edges in its own band.
   */
  private waterBands: Map<number, number[]> | null = null
  inWholeWater(x: number, z: number): boolean {
    const BAND = 8
    if (!this.waterBands) {
      const bands = new Map<number, number[]>()
      for (const a of wholeWater(this.pkg)) {
        for (const ring of [unpackPoints(a.ring), ...(a.holes ?? []).map(unpackPoints)]) {
          for (let i = 0, j = ring.length - 1; i < ring.length; j = i++) {
            const p = ring[j], q = ring[i]
            if (p.z === q.z) continue
            for (let r = Math.floor(Math.min(p.z, q.z) / BAND); r <= Math.floor(Math.max(p.z, q.z) / BAND); r++) {
              const list = bands.get(r) ?? []
              list.push(p.x, p.z, q.x, q.z)
              bands.set(r, list)
            }
          }
        }
      }
      this.waterBands = bands
    }
    const e = this.waterBands.get(Math.floor(z / BAND))
    if (!e) return false
    let o = false
    for (let k = 0; k < e.length; k += 4) {
      const ax = e[k], az = e[k + 1], bx = e[k + 2], bz = e[k + 3]
      if ((az > z) !== (bz > z) && x < ((bx - ax) * (z - az)) / (bz - az) + ax) o = !o
    }
    return o
  }

  /** Does the middle of this line lie on water (and not on an island in it)? */
  private overWater(pts: Point[]): boolean {
    if (!this.waterRings) {
      this.waterRings = wholeWater(this.pkg).map((a) => {
        const ring = unpackPoints(a.ring)
        let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
        for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
        return { ring, holes: (a.holes ?? []).map(unpackPoints), x0, x1, z0, z1 }
      })
    }
    const m = pointAlong(pts, lengthOf(pts) / 2)
    return this.waterRings.some((w) => m.x >= w.x0 && m.x <= w.x1 && m.z >= w.z0 && m.z <= w.z1
      && insideRing(w.ring, m.x, m.z) && !w.holes.some((h) => insideRing(h, m.x, m.z)))
  }

  private widestNear(pts: { x: number; z: number }[]): Carriageway {
    const mid = pts[Math.floor(pts.length / 2)]
    const [cx, cz] = tileOf(mid.x, mid.z)
    let best = 0
    let on: { a: Point; b: Point } | null = null
    /*
     * The street the crossing CROSSES first — its centre line meets the crossing's own line — and only failing that
     * the widest near it. A crossing split at the centre node of the street it crosses (the north side of Taylor at
     * California, owner 2026-10-07: "crosswalks … shining through") is two half-crossings, each a few metres from a
     * wider street; trimmed to the wider one's carriageway, each came out a single stray bar in the lane.
     */
    const meets = (a: Point, b: Point): boolean => {
      for (let j = 1; j < pts.length; j++) {
        const p = pts[j - 1], q = pts[j]
        if (pointToSegment(p, a, b) < 0.6 || pointToSegment(q, a, b) < 0.6 || pointToSegment(a, p, q) < 0.6 || pointToSegment(b, p, q) < 0.6) return true
        const d1 = (b.x - a.x) * (p.z - a.z) - (b.z - a.z) * (p.x - a.x), d2 = (b.x - a.x) * (q.z - a.z) - (b.z - a.z) * (q.x - a.x)
        const d3 = (q.x - p.x) * (a.z - p.z) - (q.z - p.z) * (a.x - p.x), d4 = (q.x - p.x) * (b.z - p.z) - (q.z - p.z) * (b.x - p.x)
        if (d1 * d2 < 0 && d3 * d4 < 0) return true
      }
      return false
    }
    for (let dz = -1; dz <= 1; dz++) {
      for (let dx = -1; dx <= 1; dx++) {
        for (const e of this.edgesIn.get(key(cx + dx, cz + dz)) ?? []) {
          if (e.foot) continue
          const line = unpackPoints(e.points)
          for (let i = 1; i < line.length; i++) {
            if (e.width > best && meets(line[i - 1], line[i])) { best = e.width; on = { a: line[i - 1], b: line[i] } }
          }
        }
      }
    }
    if (on) return { span: best + 0.4, on }
    for (let dz = -1; dz <= 1; dz++) {
      for (let dx = -1; dx <= 1; dx++) {
        for (const e of this.edgesIn.get(key(cx + dx, cz + dz)) ?? []) {
          if (e.foot) continue
          const line = unpackPoints(e.points)
          for (let i = 1; i < line.length; i++) {
            if (pointToSegment(mid, line[i - 1], line[i]) < e.width * 0.75 + 2 && e.width > best) {
              best = e.width
              // the segment itself, not just its width: where the road's centre line RUNS is what decides
              // which part of the crossing is on tarmac
              on = { a: line[i - 1], b: line[i] }
            }
          }
        }
      }
    }
    // the carriageway itself, with a whisker for the kerb; no road nearby means a modest default
    return { span: best > 0 ? best + 0.4 : 5.5, on }
  }

  /**
   * How far the camera can back away from `x,z` along `dx,dz` before it would be inside a building.
   *
   * A chase camera set a fixed distance behind the rider spends half a narrow street inside the wall behind
   * it: OSM streets bend, buildings come right up to the kerb, and the camera swings wide of the rider
   * through every corner. Walking the ray back in short steps and stopping at the first building is cheap —
   * a bounding-box test rejects almost everything — and it is the difference between riding a street and
   * watching it through a wall.
   */
  clearBehind(x: number, z: number, dx: number, dz: number, want: number, margin = 0.9): number {
    const [cx, cz] = tileOf(x, z)
    const near: PackedBuilding[] = []
    for (let tz = -1; tz <= 1; tz++) {
      for (let tx = -1; tx <= 1; tx++) {
        const got = this.buildingsIn.get(key(cx + tx, cz + tz))
        if (got) near.push(...got)
      }
    }
    if (near.length === 0) return want

    const step = 0.6
    for (let d = step; d <= want; d += step) {
      const px = x + dx * d
      const pz = z + dz * d
      // down a passage the building round it is not in the way: the camera follows through the vault
      if (this.passageAt(px, pz) !== null) continue
      for (const b of near) {
        if (!withinRing(b.ring, px, pz, margin)) continue
        // back off to just before the wall, and never closer than a usable minimum
        return Math.max(2.2, d - step - 0.3)
      }
    }
    return want
  }

  /**
   * The height of the vault over (x, z) when it is in a passage through a building (render/passages.ts), or
   * null. The chase camera keeps under it: at its usual 3.5 m it sat in the barrel ceiling of the Passage
   * Walter-Benjamin, which filled the screen as a grey curve (BUGS.md #16).
   */
  passageAt(x: number, z: number): number | null {
    // (under a lid's slab, its soffit: at 3.5 m the camera sat in the slab, owner 2026-11-08)
    const lid = this.lidOver(x, z, LID_CAM_PAD)
    if (lid !== null) return lid - LID_SLAB_T - this.terrain.heightAt(x, z)
    const [cx, cz] = tileOf(x, z)
    let top: number | null = null
    for (let dz = -1; dz <= 1; dz++) {
      for (let dx = -1; dx <= 1; dx++) {
        for (const e of this.edgesIn.get(key(cx + dx, cz + dz)) ?? []) {
          if (!e.passage) continue
          let d = Infinity
          for (let i = 2; i < e.points.length; i += 2) {
            const ax = e.points[i - 2], az = e.points[i - 1], sx = e.points[i] - ax, sz = e.points[i + 1] - az
            const t = Math.max(0, Math.min(1, ((x - ax) * sx + (z - az) * sz) / (sx * sx + sz * sz || 1)))
            d = Math.min(d, Math.hypot(x - ax - sx * t, z - az - sz * t))
          }
          const probe = archSize(e, 99)
          if (d > probe.half) continue
          for (const b of this.buildingsIn.get(key(cx, cz)) ?? []) {
            if ((b.minHeight ?? 0) > 0.5 || !withinRing(b.ring, x, z, 0)) continue
            const h = archSize(e, b.height ?? (b.levels ? b.levels * 3.2 : 12)).top
            top = top === null ? h : Math.min(top, h)
          }
        }
      }
    }
    return top
  }

  /**
   * The soffit (metres above the ground there) of a canopy, skyway or deck-level building part over (x, z), or null:
   * a stacked part that starts above head height but low enough that the chase camera's 3.5 m eye would sit in it
   * (BUGS #212 Coulee verte, #283 La Defense skyway). The caller keeps the eye under it.
   */
  roofOver(x: number, z: number): number | null {
    const [cx, cz] = tileOf(x, z)
    let low: number | null = null
    for (const b of this.buildingsIn.get(key(cx, cz)) ?? []) {
      const m = b.minHeight ?? 0
      if (m < ROOF_OVER_MIN || m > ROOF_OVER_MAX || !withinRing(b.ring, x, z, ROOF_OVER_PAD)) continue
      low = low === null ? m : Math.min(low, m)
    }
    return low
  }

  /** the near carriageways for kerbTest, per tile build: polyline, half-width, bounds */
  private kerbRoads: { edges: PackedEdge[]; roads: { id: number; pts: Point[]; h: number; x0: number; x1: number; z0: number; z1: number }[] } | null = null
  /** a carriageway's kerb test (KERB_PROBE above), or none where the street has no kerb at all */
  private kerbTest(e: PackedEdge, pts: Point[]): ((x: number, z: number, ox: number, oz: number, s: number) => boolean) | undefined {
    if (e.walk <= 0 || e.park || e.inSquare) return undefined
    if (this.kerbRoads?.edges !== this.nearEdges) {
      const roads = this.nearEdges.filter((n) => !n.foot && !this.raisedIds.has(n.id)).map((n) => {
        const p = unpackPoints(n.points), h = n.width / 2
        return { id: n.id, pts: p, h, x0: Math.min(...p.map((q) => q.x)) - h, x1: Math.max(...p.map((q) => q.x)) + h,
          z0: Math.min(...p.map((q) => q.z)) - h, z1: Math.max(...p.map((q) => q.z)) + h }
      })
      this.kerbRoads = { edges: this.nearEdges, roads }
    }
    const roads = this.kerbRoads.roads
    let L = 0
    for (let i = 1; i < pts.length; i++) L += Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z)
    const s0 = this.cutback(e.a), s1 = L - this.cutback(e.b)
    const h = e.width / 2
    return (x, z, ox, oz, s) => {
      if (s < s0 || s > s1) return false
      const q = { x: x + ox * (h + KERB_PROBE), z: z + oz * (h + KERB_PROBE) }
      for (const r of roads) {
        if (r.id === e.id || q.x < r.x0 || q.x > r.x1 || q.z < r.z0 || q.z > r.z1) continue
        for (let i = 1; i < r.pts.length; i++) if (pointToSegment(q, r.pts[i - 1], r.pts[i]) < r.h - KERB_INSIDE) return false
      }
      return true
    }
  }

  /** How far a street is cut back at this node; 0 where it simply ends or bends. */
  private cutback(nodeId: number): number {
    const n = this.nodes.get(nodeId)
    return n && n.edges >= 3 ? n.radius : 0
  }

  private bucket<T>(into: Map<string, T[]>, x: number, z: number, item: T): void {
    const k = key(...tileOf(x, z))
    const list = into.get(k)
    if (list) list.push(item)
    else into.set(k, [item])
  }

  /** Build what is near `x,z` and drop what is not. Cheap when nothing has changed. */
  /**
   * Stream round (x, z). The first call builds everything in view at once (the load); after that tiles and
   * layers are built nearest first within a time budget each frame, so riding into a new area never stalls a
   * frame, and dropped with hysteresis (built within VIEW, kept to VIEW + 1) so a rider on a tile border does
   * not rebuild the same tile back and forth. `idle` says nothing is waiting — the shot tools wait for it.
   */
  /** where the rings were last centred (`update`), for the far massing's hole (render/far-massing.ts) */
  ringAt = { x: 0, z: 0 }
  update(x: number, z: number): void {
    this.ringAt = { x, z }
    this.clockHandsLazy?.update()
    const [cx, cz] = tileOf(x, z)
    const dist = (k: string): number => {
      const [tx, tz] = k.split(',').map(Number)
      return Math.max(Math.abs(tx - cx), Math.abs(tz - cz))
    }
    const first = this.tiles.size === 0
    const t0 = performance.now()
    this.occluder?.update(first ? Infinity : OCCLUDER_MS)
    // (the tile jobs' budget counts from here: measured from t0 the occluder's slice came out of it, and a tile two rings out was left
    //  ~1 ms a frame — 30 s and more a tile, the view taking minutes to fill; perf audit, 2026-11-30)
    const tj = performance.now()
    const spent = (): boolean => !first && performance.now() - t0 > BUILD_MS
    const todo: string[] = []
    for (let dz = -VIEW; dz <= VIEW; dz++) {
      for (let dx = -VIEW; dx <= VIEW; dx++) {
        const k = key(cx + dx, cz + dz)
        if (!this.tiles.has(k)) todo.push(k)
      }
    }
    todo.sort((a, b) => dist(a) - dist(b))
    let waiting = 0
    // the tiles being built across frames: dropped if the rider has left them behind; the nearest, in hand or ready, carried on first
    for (const job of [...this.jobs]) if (dist(job.k) > VIEW + 1) this.abortJob(job)
    const limit = (k: string): number => first ? Infinity : dist(k) === 0 ? Math.max(BUILD_MS, JOB_OWN_MS) : dist(k) <= JOB_NEAR_RING ? Math.max(BUILD_MS, JOB_NEAR_MS) : BUILD_MS
    const ready: string[] = []
    for (const k of todo) {
      if (this.tiles.has(k) || this.jobs.some((job) => job.k === k)) continue
      if (this.ready(k)) ready.push(k)
      else if (this.exists?.(k) ?? true) waiting++
    }
    for (;;) {
      let job = this.jobs.reduce<Job | null>((a, b) => !a || dist(b.k) < dist(a.k) ? b : a, null)
      if (ready.length && (!job || (dist(ready[0]) < dist(job.k) && this.jobs.length < MAX_JOBS))) job = this.startJob(ready.shift()!)
      if (!job) break
      const lim = limit(job.k)
      if (performance.now() - tj > lim) break
      this.stepJob(job, lim === Infinity, () => performance.now() - tj > lim)
    }
    waiting += this.jobs.length + ready.length
    // (a tile still in hand has had the frame; the layers and the mid ring get LAYER_RESERVE_MS of their own)
    const tl = performance.now()
    const layerSpent = this.jobs.length ? (): boolean => !first && performance.now() - tl > LAYER_RESERVE_MS : spent
    for (const [k, t] of this.tiles) {
      if (dist(k) > VIEW + 1) {
        for (const m of t.meshes) m.dispose()
        for (const [name, ms] of t.layers) { for (const m of ms) m.dispose(); this.layerByName.get(name)?.release?.(k) }
        this.wallace?.release(k)
        this.marketPeople?.dropTile(k)
        this.tiles.delete(k)
        this.nearCache.delete(k)
        this.heads.delete(k)
        this.dropDrawn(k)
      }
    }
    // the layers, each out to its own range
    const built = [...this.tiles.keys()].sort((a, b) => dist(a) - dist(b))
    // (a layer built in steps whose tile was dropped or rebuilt, or that is out of its range or turned off, is dropped half done)
    for (const [id, lj] of this.layerJobs) {
      const range = lj.layer.range ?? VIEW
      if (this.tiles.get(lj.k) !== lj.tile || dist(lj.k) > range + 1 || this.off.has(lj.layer.name)) { lj.gen.return([]); this.layerJobs.delete(id) }
    }
    for (const layer of this.layers) {
      if (this.off.has(layer.name)) continue
      const range = layer.range ?? VIEW
      for (const k of built) {
        const t = this.tiles.get(k)!
        const d = dist(k)
        const have = t.layers.get(layer.name)
        if (!have && d <= range) {
          if (layerSpent()) { waiting++; continue }
          if (!layer.buildSteps) t.layers.set(layer.name, this.buildLayer(k, layer))
          else {
            const ms = this.stepLayer(k, t, layer, layerSpent)
            if (ms) t.layers.set(layer.name, ms); else waiting++
          }
        } else if (have && d <= range && layer.stale?.(k)) {
          if (layerSpent()) { waiting++; continue }
          for (const m of have) m.dispose()
          layer.release?.(k)
          t.layers.set(layer.name, this.buildLayer(k, layer))
        } else if (have && d > range + 1) {
          for (const m of have) m.dispose()
          t.layers.delete(layer.name)
          layer.release?.(k)
        }
      }
    }
    // the mid ring: massing only, in the tiles beyond the fully built ones, out to MID
    if (this.midBuild && this.source) {
      const want = new Set<string>()
      for (let dz = -MID; dz <= MID; dz++) {
        for (let dx = -MID; dx <= MID; dx++) {
          const k = key(cx + dx, cz + dz)
          if (!this.tiles.has(k)) want.add(k)
        }
      }
      for (const [k, ms] of this.mid) {
        // dropped past MID + 1, or once the tile itself is built in full
        if (this.tiles.has(k) || dist(k) > MID + 1) { for (const m of ms) m.dispose(); this.mid.delete(k) }
      }
      for (const k of [...want].sort((a, b) => dist(a) - dist(b))) {
        if (this.mid.has(k)) continue
        const t = this.source.get(k)
        if (!t) continue
        if (layerSpent()) { waiting++; continue }
        this.mid.set(k, this.midBuild(t))
      }
    }
    this.idle = waiting === 0
  }

  /** massing for a mid-ring tile (game.ts supplies it: every building, city and fringe, as plain walls) */
  midBuild: ((t: TileData) => Mesh[]) | null = null
  private readonly mid = new Map<string, Mesh[]>()

  /** nothing left to build round the last position given to `update` */
  idle = false
  private readonly layerByName = new Map<string, TileLayer>()

  private dropDrawn(k: string): void {
    for (const id of this.drawnIn.get(k) ?? []) DRAWN_WALLS.delete(id)
    this.drawnIn.delete(k)
  }

  private buildLayer(k: string, layer: TileLayer): Mesh[] {
    if (!this.source) return []
    const near = this.nearCache.get(k) ?? nearOf(this.source, k)
    if (!near) return []
    this.nearCache.set(k, near)
    const [tx, tz] = k.split(',').map(Number)
    return this.layerMeshes(layer.build(near, { x0: tx * TILE, z0: tz * TILE, x1: (tx + 1) * TILE, z1: (tz + 1) * TILE }))
  }

  private layerMeshes(meshes: Mesh[]): Mesh[] {
    for (const m of meshes) {
      m.isPickable = this.pickable
      if (!this.pickable) m.geometry?.clearCachedData()
    }
    return meshes
  }

  /** layers being built in steps (`TileLayer.buildSteps`), by tile and layer, with the tile record they are for (2026-12-09) */
  private readonly layerJobs = new Map<string, { k: string; tile: unknown; layer: TileLayer; gen: Generator<void, Mesh[], void> }>()

  /** carry a layer's step build for a tile on until it is done (its meshes) or `spent` (null) */
  private stepLayer(k: string, tile: unknown, layer: TileLayer, spent: () => boolean): Mesh[] | null {
    const id = `${k}|${layer.name}`
    let lj = this.layerJobs.get(id)
    if (!lj) {
      if (!this.source) return []
      const near = this.nearCache.get(k) ?? nearOf(this.source, k)
      if (!near) return []
      this.nearCache.set(k, near)
      const [tx, tz] = k.split(',').map(Number)
      lj = { k, tile, layer, gen: layer.buildSteps!(near, { x0: tx * TILE, z0: tz * TILE, x1: (tx + 1) * TILE, z1: (tz + 1) * TILE }) }
      this.layerJobs.set(id, lj)
    }
    for (;;) {
      const s0 = performance.now()
      const r = lj.gen.next()
      // (the longest stretch between two pauses, as the tile jobs' `buildStats.slow`)
      const ds = performance.now() - s0
      if (ds > this.buildStats.step) { this.buildStats.step = ds; this.buildStats.stepAt = `layer ${layer.name}` }
      if (ds > 30) { const at = `layer ${layer.name}`; this.buildStats.slow[at] = (this.buildStats.slow[at] ?? 0) + 1 }
      if (r.done) { this.layerJobs.delete(id); return this.layerMeshes(r.value) }
      if (spent()) return null
    }
  }

  /**
   * how many tiles were built, and how many of those had been dropped to be built again (tools/fly-soak.ts); `ms`/`worst` are build
   * time, all of it and the longest tile; `slice` the longest a build held one frame; `wait` the longest from start to whole, in wall time;
   * `aborted` builds dropped half done; `step`/`stepAt`/`slow` the longest stretches between two pauses and where (a pause missing)
   */
  readonly buildStats = { builds: 0, rebuilds: 0, keys: new Map<string, number>(), ms: 0, worst: 0, slice: 0, aborted: 0, wait: 0, step: 0, stepAt: '', slow: {} as Record<string, number> }

  /*
   * A TILE IS BUILT ACROSS FRAMES (2026-11-16). On the Seine band's metre ground one tile's build — most of it the wall refinement —
   * ran 1–5 s in a single frame. `buildSteps` pauses between its phases, buildings and slices of refinement, and `update` carries the
   * tiles in hand on, the nearest first, within BUILD_MS a frame (more near the rider: JOB_NEAR_MS). A tile's meshes are hidden until it
   * is whole, so the mid ring's massing stands in for it till then. The build keeps per-tile state on `this` (streets, nearEdges),
   * swapped in and out with each tile's turn (`tileCtx`).
   */
  private readonly jobs: Job[] = []

  private startJob(k: string): Job {
    this.buildStats.builds++
    this.buildStats.keys.set(k, (this.buildStats.keys.get(k) ?? 0) + 1)
    const meshes: Mesh[] = []
    const job: Job = { k, gen: this.buildSteps(k, meshes), meshes, hidden: [], seen: 0, spent: 0, at: 'start', t0: performance.now(), ctx: this.tileCtx() }
    this.jobs.push(job)
    return job
  }

  /** the per-tile state a build keeps on `this`, swapped in and out as the tiles in hand take turns */
  private tileCtx(): Job['ctx'] { return { streets: this.streets, mainStreets: this.mainStreets, awningStreets: this.awningStreets, nearEdges: this.nearEdges } }

  /** carry a tile in hand on until it is done or `spent` (`whole`: built outright) */
  private stepJob(j: Job, whole: boolean, spent: () => boolean): void {
    ;({ streets: this.streets, mainStreets: this.mainStreets, awningStreets: this.awningStreets, nearEdges: this.nearEdges } = j.ctx)
    const t1 = performance.now()
    let done = false
    do {
      const s0 = performance.now()
      const r = j.gen.next()
      done = !!r.done
      // (the longest stretch between two pauses, named by the pause it ran from: where a pause is missing)
      const ds = performance.now() - s0
      if (ds > this.buildStats.step) { this.buildStats.step = ds; this.buildStats.stepAt = `${j.at} → ${r.value ?? (done ? 'end' : 'pause')}` }
      if (ds > 30) { const at = `${j.at} → ${r.value ?? (done ? 'end' : 'pause')}`; this.buildStats.slow[at] = (this.buildStats.slow[at] ?? 0) + 1 }
      if (typeof r.value === 'string') j.at = r.value
    } while (!done && (whole || !spent()))
    j.ctx = this.tileCtx()
    const dt = performance.now() - t1
    j.spent += dt
    if (!whole) this.buildStats.slice = Math.max(this.buildStats.slice, dt)
    if (done) {
      for (const m of j.hidden) m.setEnabled(true)
      this.buildStats.ms += j.spent
      this.buildStats.worst = Math.max(this.buildStats.worst, j.spent)
      this.buildStats.wait = Math.max(this.buildStats.wait, performance.now() - j.t0)
      this.jobs.splice(this.jobs.indexOf(j), 1)
      return
    }
    for (; j.seen < j.meshes.length; j.seen++) {
      const m = j.meshes[j.seen]
      if (m.isEnabled(false)) { m.setEnabled(false); j.hidden.push(m) }
    }
  }

  /** drop a tile in hand half built — the same disposal as `rebuild` */
  private abortJob(j: Job): void {
    this.jobs.splice(this.jobs.indexOf(j), 1)
    this.buildStats.aborted++
    j.gen.return()
    // (and the mesh made but not yet handed over — a ground layer is made, then refined and draped over several pauses)
    const keep = new Set<unknown>(this.mid.get(j.k) ?? []), tail = `:${j.k}`
    for (const m of [...j.meshes, ...this.scene.meshes.filter((m) => m.name.endsWith(tail) && !keep.has(m))]) if (!m.isDisposed()) m.dispose()
    this.wallace?.release(j.k)
    this.nearCache.delete(j.k)
    this.heads.delete(j.k)
  }

  private *buildSteps(k: string, meshes: Mesh[]): Generator<string | void, void, void> {
    this.coverEdges(k)
    this.decksNear(k)
    const lights = this.lightsIn(k)
    // published for the traffic (sim/signals.ts): what is drawn with lights is what is timed
    for (const id of lights) this.lit.add(id)
    this.litTiles.add(k)
    // the junctions to pave: a node where two or more streets meet on the ground (a node with only raised
    // edges is in mid-air, the middle of a bridge); bends get one too, closing the seam between segments
    const pads = (this.nodesIn.get(k) ?? []).filter((id) => {
      const n = this.nodes.get(id)!
      return n.edges >= 2 && n.arms.length >= 2 && n.arms.some((a) => !a.raised)
    })
    // the streets round this tile, for which way walls and shopfronts face
    const [ktx, ktz] = k.split(',').map(Number)
    const aroundEdges: PackedEdge[] = []
    for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) aroundEdges.push(...(this.edgesIn.get(key(ktx + dx, ktz + dz)) ?? []))
    this.streets = streetIndex(aroundEdges)
    this.awningStreets = undefined
    this.nearEdges = aroundEdges
    // raised edges — bridges and the ramps onto them — are structures, built below, not painted
    // (and walks on a model's own paved levels — the Trocadéro's parvis — are its paving's, city/model-walks.ts)
    const groundEdges = (this.edgesIn.get(k) ?? []).filter((e) => !this.raisedIds.has(e.id) && !this.onModelLevel(e))
    sinkDistantUnder(this.edgesIn.get(k) ?? [])
    /*
     * A WAY'S STRIP STOPS ONLY AT A SEAM ITS NEIGHBOUR ALSO DRAWS IT UP TO (owner, 2026-11-16, Pine and Mason, 37.7894, −122.4121:
     * "grassy strips in the road"). A tile holds a way when the way's centre line passes through it (city/tiles.ts tilesOfLine), so a
     * street running just inside a seam spills its far half into a tile that never draws it; clipping every strip to the tile's square
     * cut that half off and the ground showed along the seam. Each strip is cut only on the sides whose neighbour holds the same way.
     */
    /*
     * …AND ONLY IF ITS NEIGHBOUR'S PIECE REACHES THAT SEAM (owner, 2026-11-25, Quai Anatole France, 48.861595,2.322681: "holes in the road
     * where it's just grass"). `splitLong` files a long way's ~120 m pieces under one id, each in the tile it starts in, so "the neighbour
     * holds this way" was also true of a piece that only began 97 m past the seam: the near piece was cut at the seam, the far one started
     * well beyond it, and the carriageway between was drawn by nobody — parked cars on lawn. A side is cut only where a neighbour's piece
     * of the same way crosses the seam line, i.e. draws up to it.
     */
    const seamSides = [[-1, 0], [1, 0], [0, -1], [0, 1]] as const
    const seamLine = [ktx * TILE, (ktx + 1) * TILE, ktz * TILE, (ktz + 1) * TILE]
    const seamIds = seamSides.map(([dx, dz], side) => {
      const reach = new Set<number>(), at = seamLine[side], onX = dx !== 0, sign = dx + dz
      for (const o of this.edgesIn.get(key(ktx + dx, ktz + dz)) ?? []) {
        // (reaches: some vertex of the neighbour's piece on the seam or over it into this tile — west neighbour x ≥ seam, east x ≤ seam…)
        for (let i = onX ? 0 : 1; i < o.points.length; i += 2) if ((o.points[i] - at) * sign <= 0) { reach.add(o.id); break }
      }
      return reach
    })
    const seamClip = (b: MeshBuilder, from: number, id: number): void => {
      if (!TILE_CLIP || b.indices.length <= from) return
      const [w, e2, s, n] = seamIds.map((ids) => ids.has(id))
      if (!w && !e2 && !s && !n) return
      clipMeshToRect(b, w ? ktx * TILE : -Infinity, s ? ktz * TILE : -Infinity, e2 ? (ktx + 1) * TILE : Infinity, n ? (ktz + 1) * TILE : Infinity, from)
    }
    /*
     * …and the streets of this tile AND its neighbours, for every "not in a road" test the furniture makes (BUGS.md #320,
     * owner 2026-10-17: "fire extinguishers in road", "lamp post in street" — "actually at least 4"). Mission Street by
     * Yerba Buena is two one-way carriageways filed in two tiles; a hydrant set on one's inner kerb stood in the other's
     * lanes, which the tile's own list did not have.
     */
    const kerbEdges = aroundEdges.filter((e) => !this.raisedIds.has(e.id))
    const areas = new MeshBuilder()
    const sandOut = new MeshBuilder()
    const pagedOut = new Map<string, MeshBuilder>()
    const walks = new MeshBuilder()
    const markings = new MeshBuilder()
    // Paris's road paint (Region.roadPaint): its bus stops, for the zigzags, and its junction damiers (below)
    const parisPaint = this.region.roadPaint === 'paris'
    const busStops = parisPaint ? (this.pointsIn.get(k) ?? []).filter((f) => f.kind === 'busstop') : []
    const corridor = new MeshBuilder()
    const trails = new Map<string, MeshBuilder>()
    const shadows = new MeshBuilder()
    // (their penumbras, drawn after every hard shadow: see shadows.ts softShadowMaterial)
    const shadowSkirts = new MeshBuilder()
    const roads = new Map<string, MeshBuilder>()
    const water = new MeshBuilder()

    // A base plane under the whole tile. Streets and parks only cover what OSM mapped; the courtyards and
    // block interiors between them are not mapped at all, and without this the city is a set of buildings
    // standing in mid-air with sky where the ground should be.
    const [tx, tz] = k.split(',').map(Number)
    const base = roads.get(this.pkg.ground) ?? new MeshBuilder()
    roads.set(this.pkg.ground, base)
    // uv here is metres, as everywhere in the road shader; a half-width of 0 means "no markings on this".
    // the near ground, at full resolution and draped; the distant mesh covers everything beyond
    // flat at 0: the road meshes are all draped below, the base with them — given its height here as well,
    // it stood at TWICE the ground's height (BUGS.md #4)
    const h = (_x: number, _z: number): number => 0
    const N = 4
    /*
     * …in finer cells where the ground under a 50 m cell is not a plane (Alcatraz, 2026-10-05): draped only at its
     * corners, the cell's chord stood 5 m over a cove in the island's cliffs, a lawn in the air with the rock hanging
     * over it. The base is the only ground drawn where no area covers it; flat cells keep one quad.
     */
    const raw = (x: number, z: number): number => this.terrain.rawHeightAt(x, z)
    yield
    for (let r = 0; r < N; r++) {
      yield
      for (let c = 0; c < N; c++) {
        const x0 = tx * TILE + (c * TILE) / N
        const z0 = tz * TILE + (r * TILE) / N
        const W = TILE / N
        const c00 = raw(x0, z0), c10 = raw(x0 + W, z0), c01 = raw(x0, z0 + W), c11 = raw(x0 + W, z0 + W)
        let err = 0
        for (const [u, v] of [[0.5, 0.5], [0.25, 0.25], [0.75, 0.25], [0.25, 0.75], [0.75, 0.75], [0.5, 0], [0, 0.5], [1, 0.5], [0.5, 1]]) {
          const lin = c00 * (1 - u) * (1 - v) + c10 * u * (1 - v) + c01 * (1 - u) * v + c11 * u * v
          err = Math.max(err, Math.abs(raw(x0 + u * W, z0 + v * W) - lin))
        }
        const sub = err > 2.5 ? 8 : err > 0.8 ? 4 : 1
        const w = W / sub
        for (let j = 0; j < sub; j++) for (let i = 0; i < sub; i++) {
          const x = x0 + i * w
          const z = z0 + j * w
          base.quad(
            [[x, h(x, z), z], [x + w, h(x + w, z), z],
             [x + w, h(x + w, z + w), z + w], [x, h(x, z + w), z + w]],
            [0, 1, 0], [[x - x0, z - z0], [x - x0 + w, z - z0], [x - x0 + w, z - z0 + w], [x - x0, z - z0 + w]], [0.5, 0.5, 0.5], 0,
          )
        }
      }
    }

    // the paved squares first: the lawns and pools mapped inside them are painted over them
    // …and a square paved by hand last, over the park OSM spreads across it
    /*
     * Paved squares first, the lawns and pools mapped inside them over the top; then the BARE ground, which
     * is painted over the greens because it is the more specific statement about the same piece of land —
     * Ocean Beach is mapped as `natural=beach` inside the park polygon, so without this the park wins by
     * arriving first and the beach is a lawn again at the last moment (BUGS.md #200); then a square paved
     * by hand over the park OSM spreads across it, under what is mapped inside it.
     */
    const rank = (a: { kind: string; top?: boolean; beds?: boolean }): number =>
      // (planted beds over the parks they lie in — the Presidio's own park polygon covers the Tunnel Tops — and the lawns
      //  over the beds)
      // (a square paved by hand goes over the park, but under the lawns, beds and pitches mapped inside it — owner,
      //  2026-10-06: the bowling lawn at the east end of Embarcadero Plaza was brick)
      a.top ? 1.2 : a.kind === 'paved' || a.kind === 'lot' ? 0 : a.kind === 'sand' || a.kind === 'dirt' ? 2 : a.beds ? 1.5 : a.kind === 'grass' ? 1.6 : a.kind === 'pitch' ? 1.7 : 1
    const areasHere = this.areasIn.get(k) ?? []
    const ordered = [...areasHere].sort((p, q) => rank(p) - rank(q))
    /*
     * Shore vs. open water (BUGS.md #154, owner: "you can't go out on the water so much of it CAN be huge
     * triangles. but close to shore, it has to be small triangles"). A tile is "shore" — worth the cost of
     * fine subdivision — if there is anything in it a rider could be near: buildings, roads, or another kind
     * of area (park, paving) sharing the tile with the water. A tile that is pure water and nothing else is
     * open ocean/bay as far as this test is concerned, however big the polygon: nobody reaches it and there
     * is nothing there to occlude. This is a static, build-time classification, not a per-frame LOD.
     */
    const isShoreTile = (this.buildingsIn.get(k) ?? []).length > 0 || groundEdges.length > 0 ||
      areasHere.some((a) => a.kind !== 'water')
    const WATER_SHORE_MAX_EDGE = 16
    /*
     * Twice the ground grid's step, so a park surface can follow the terrain instead of chording across it,
     * and no finer: the drape cannot show detail the grid does not carry, and every halving quadruples the
     * triangles. Taken from the tile's own block, which is where the step now lives (city/terrain.ts).
     */
    // (a deck zone's tiles ship 1 m ground, tools/deck-zones.ts DZ_GROUND_STEP: there the drape follows it, or a quai's wall foot is an 8 m slope)
    const stepK = this.terrain.stepIn(k) ?? 20
    const AREA_MAX_EDGE = stepK < AREA_FINE_BELOW ? AREA_FINE_EDGE : Math.max(8, stepK * 2)
    yield
    for (const a of ordered) {
      yield
      if (a.kind === 'water') {
        /*
         * Flat, at the level of its lowest bank. Draped like the ground, a river followed every bump in
         * the elevation data and came out as a rumpled sheet — water is the one surface in a city that is
         * certainly level. The level was taken from the whole ring when the area was cut into tiles, so a
         * river cut into many tiles is the same height in all of them.
         */
        const i0 = water.indices.length
        yield* capPolygonWithHolesSteps(water, [unpackPoints(a.ring), ...(a.holes ?? []).map(unpackPoints)],
          0.03 + (a.level ?? 0) + (a.river ? RIVER_LIFT : 0), [0, 0, 0], 0, 2.4, isShoreTile ? WATER_SHORE_MAX_EDGE : undefined)
        if (isShoreTile) yield* dropDryWaterSteps(water, i0, 0.03 + (a.level ?? 0) + (a.river ? RIVER_LIFT : 0), (x, z) => this.terrain.heightAt(x, z), this.waterWalls ? (x, z) => this.waterWalls!.signed(x, z, Math.max(WATER_WALL_STEP, this.terrain.stepAt(x, z))) : undefined)
      }
      else {
        /*
         * Subdivided to about two grid cells (BUGS.md #206c). Earcut gives the MINIMAL triangulation, so a
         * park's piece of a tile was a handful of triangles up to 200 m on a side, draped only at their
         * corners. That was defensible while the ground grid was 20 m and could not represent a hill 30 m
         * across anyway — `subdivideLastTriangles`' own note that parks "do not need it" was written for
         * that world. With a 4 m grid it is the difference between having the fine terrain and being able
         * to SEE it: Golden Gate Park's hollows are tens of metres across, and a flat triangle over the
         * top of one hides exactly the thing this whole change is for.
         */
        /*
         * A BEACH IS BANDS (docs/PARKS.md, BUGS.md #200). Sand is capped FINELY — the wet band is about
         * nine metres wide and a vertex colour interpolated across an 8 m triangle would turn it into a
         * gradient across the whole beach — and then every vertex just laid down is retinted by its
         * distance from the coastline: wet at the surf, pale dry sand above the tide line, dune grass at
         * the landward edge. Nothing else about the polygon changes, which is the point: the shoreline's
         * apparent shape is drawn by the WET BAND, not by geometry, so it costs one pass over the colours.
         */
        const beach = a.kind === 'sand' ? this.shoreIndex() : null
        /*
         * SAND IN ITS OWN MESH, on the road shader's grainy sand page (owner, 2026-10-06: "better sand"). The ground
         * material's page drew sand as long pale stripes, like decking. The bands below still tint it vertex by vertex;
         * its uvs are metres, as the road shader wants.
         */
        // (a square in a material of its own — Pier 39's planks, the Wharf's cobbles — on the road shader's page for it, like sand)
        const into = a.kind === 'sand' ? sandOut : a.surface ? (pagedOut.get(a.surface) ?? pagedOut.set(a.surface, new MeshBuilder()).get(a.surface)!) : areas
        const base = into.positions.length / 3
        // (a square opening off a brick street is laid in its brick: PackedArea `brick`, tools/street-paint.ts)
        // (a park of planted beds is mulch, its lawns drawn over it: PackedArea `beds`, the Tunnel Tops)
        // (bare rock out in the sea — the stacks off Lands End, mapped as natural=bare_rock round their models — is wet
        //  dark rock at the waterline, not a raft of brown earth: views audit 2026-10-04)
        const seaLevel = (this.pkg as CityPackage & CityMeta).sea ?? this.pkg.seaLevel
        // (only a stack's outline — under 60 m across: Point Bonita's whole headland is mapped as bare rock on ground
        //  the bake has too low, #260, and came out a black slab)
        const wet = a.kind === 'dirt' && seaLevel !== null && seaLevel !== undefined && (() => {
          const r = unpackPoints(a.ring)
          const xs = r.map((p) => p.x), zs = r.map((p) => p.z)
          if (Math.max(...xs) - Math.min(...xs) > 60 || Math.max(...zs) - Math.min(...zs) > 60) return false
          const c = r.reduce((q, p) => ({ x: q.x + p.x / r.length, z: q.z + p.z / r.length }), { x: 0, z: 0 })
          return this.terrain.heightAt(c.x, c.z) <= seaLevel + 0.5
        })()
        // (the paved walks of a Paris square are its raked stabilisé, not a street's flagstones)
        const walkInGarden = a.kind === 'paved' && !a.surface && !a.brick && this.pkg.region === 'paris'
          // (by most of its corners, not its first: a walk mapped as an area often starts at the gate, just outside, and stayed grey. Batch 7, 2026-10-31)
          && (() => { const r = unpackPoints(a.ring), ps = areasHere.filter((p) => p.kind === 'park').map((p) => unpackPoints(p.ring)); return r.filter((q) => ps.some((p) => inGardenRing(p, q.x, q.z))).length * 2 >= r.length })()
        // (a Paris square is grey-gold limestone and setts, not the sandy tan of a Californian plaza: the Concorde, the Vendôme and the parvis read as sand in patches, their outlines stepped by the pavements round them. Near a pavement's colour, the steps go; owner, "the Concorde's paving")
        const tint = (a as { tint?: [number, number, number] }).tint ?? (walkInGarden ? GARDEN_TINT.gravel : a.kind === 'paved' && !a.surface && !a.brick && this.pkg.region === 'paris' ? PARIS_SQUARE : a.surface ? SURFACE_ON_PAGE[a.surface] : a.kind === 'sand' ? SAND_ON_PAGE : a.brick && this.region.brickStreets ? this.region.brickStreets.colour : a.beds ? (a.moss ? MOSS : BEDS) : wet ? WET_ROCK : AREA_TINT[a.kind])
        // (a paved square's paving, drawn by the ground shader: render/plaza-glsl.ts)
        // (a square given its own tint by regions.json retypeAreas is one stone throughout: slabs, not the small pieces' setts that came out brown)
        const pz = a.kind === 'paved' && !a.surface && !a.brick && !walkInGarden ? ((a as { tint?: unknown }).tint && FACADE_DETAIL !== 0 ? PLAZA_TYPE.slabs : plazaType(this.pkg.region === 'paris', unpackPoints(a.ring))) : 0
        yield* capPolygonWithHolesSteps(into, [unpackPoints(a.ring), ...(a.holes ?? []).map(unpackPoints)],
          // (a Paris square's plain paving: the concrete page at 2.4 m read as tan planks across the Concorde and the parvis of Notre-Dame)
          0.02, tint, grassKind(a, tint) || (pz ? plazaCode(pz) : 0), a.kind === 'sand' || a.surface ? 1 : a.kind === 'paved' && this.pkg.region === 'paris' ? 24 : 2.4, a.kind === 'sand' ? Math.min(AREA_MAX_EDGE, SAND_MAX_EDGE) : AREA_MAX_EDGE)
        if (pz) layPlazaUvs(into, base, unpackPoints(a.ring))
        /*
         * DRY GROUND (ZoneProps `dry`; owner, 2026-10-06: the Marin Headlands are "very dry and covered in low shrubs", and
         * a green lawn over them read as a golf course): grass, park and wood inside such a zone take the colours of
         * summer scrub — olive, sage and straw, mixed vertex by vertex on a slow noise so the hills are patched, not
         * one flat sheet.
         */
        if ((a.kind === 'grass' || a.kind === 'park' || a.kind === 'wood') && this.dryZones.length) {
          const n = into.positions.length / 3
          for (let v = base; v < n; v++) {
            const x = into.positions[v * 3], z = into.positions[v * 3 + 2]
            if (!this.dryZones.some((d) => x >= d.bbox[0] && x <= d.bbox[2] && z >= d.bbox[1] && z <= d.bbox[3] && pointInFlatRing(d.ring, x, z))) continue
            const t = 0.5 + 0.5 * Math.sin(x * 0.013 + Math.sin(z * 0.009) * 2.1) * Math.cos(z * 0.011 - x * 0.004)
            const c: [number, number, number] = t < 0.5
              ? [0.42 + 0.1 * t, 0.45 + 0.02 * t, 0.27 + 0.04 * t]     // olive scrub to sage
              : [0.47 + 0.16 * (t - 0.5), 0.46 + 0.06 * (t - 0.5), 0.29 + 0.02 * (t - 0.5)]  // to dry straw
            into.colors[v * 4] = c[0]; into.colors[v * 4 + 1] = c[1]; into.colors[v * 4 + 2] = c[2]
            // (and meadow, to the grass shader: render/grass-glsl.ts. A wood stays forest duff)
            if (a.kind !== 'wood' && getGrassDetail() > 0) into.colors[v * 4 + 3] = grassCode(GRASS_TYPE.meadow)
          }
        }
        if (beach) {
          const n = into.positions.length / 3
          for (let v = base; v < n; v++) {
            const x = into.positions[v * 3], z = into.positions[v * 3 + 2]
            const t = beachTint(SAND_ON_PAGE, shoreDistance(beach, x, z), x, z)
            into.colors[v * 4] = t[0]; into.colors[v * 4 + 1] = t[1]; into.colors[v * 4 + 2] = t[2]
          }
        }
      }
    }
    // a formal garden's gravel, lawns and beds (render/garden.ts), over the park they lie in and under what a landmark paves
    {
      const bx0 = ktx * TILE, bz0 = ktz * TILE
      for (const f of this.gardenTiles()?.flatsIn(ktx, ktz) ?? []) {
        const piece = clipToBox(f.ring, bx0, bz0, bx0 + TILE, bz0 + TILE)
        if (piece.length >= 3) yield* capPolygonWithHolesSteps(areas, [piece], f.kind === 'gravel' ? 0.03 : f.kind === 'lawn' ? 0.045 : 0.06, GARDEN_TINT[f.kind], f.kind === 'lawn' && getGrassDetail() > 0 ? grassCode(GRASS_TYPE.manicured) : 0, 30, AREA_MAX_EDGE)
      }
    }
    // the paving landmarks asked for (`paveGround`), clipped to this tile, over every area
    yield
    for (const g of this.pavedGrounds) {
      yield
      const bx0 = ktx * TILE, bz0 = ktz * TILE
      if (g.x1 < bx0 || g.x0 > bx0 + TILE || g.z1 < bz0 || g.z0 > bz0 + TILE) continue
      const piece = clipToBox(g.ring, bx0, bz0, bx0 + TILE, bz0 + TILE)
      if (piece.length < 3) continue
      const pb = areas.positions.length / 3, pz = plazaType(this.pkg.region === 'paris', g.ring)
      yield* capPolygonWithHolesSteps(areas, [piece], 0.035, AREA_TINT.paved, pz ? plazaCode(pz) : 0, 2.4, AREA_MAX_EDGE)
      if (pz) layPlazaUvs(areas, pb, g.ring)
    }
    /*
     * BAND 1, over the areas: the rip-rap revetment along the mapped seawall (docs/PARKS.md). Drawn LAST of
     * the ground areas so it sits over the sand and the scrub it armours, and into the same builder so it is
     * draped with them. NOT scattered boulders — a revetment is a continuous armoured slope, and the
     * deferred rock system (docs/SCOPE-GOLDEN-GATE.md) is for natural outcrops, which is a different thing.
     */
    const armoured = areasHere.some((a) => a.kind === 'sand')
    yield
    for (const wall of armoured ? this.revetments(k) : []) {
      yield
      revetmentBand(wall, 0.025,
        (x, y, z, c) => {
          const i = areas.positions.length / 3
          areas.positions.push(x, y, z)
          areas.normals.push(0, 1, 0)
          areas.uvs.push(x / 2.4, z / 2.4)
          areas.colors.push(c[0], c[1], c[2], 0)
          return i
        },
        (a, b, c) => { areas.indices.push(a, b, c) })
    }

    /**
     * The ground, as **ordered layers** rather than as a boolean union.
     *
     * The union was the right idea and the wrong tool. Computing (roads ∪ junctions) and then
     * (corridor − road) gives exactly the right shapes, but a polygon clipper fed thousands of overlapping
     * quads built from messy OSM geometry fails on a tile in six — "unable to find segment in SweepLine
     * tree" — and a failed tile is a hole in the city with no road in it at all. Robustness matters more
     * here than exactness, because nobody can see the difference and everybody can see a missing street.
     *
     * So the same result is painted instead of computed:
     *
     *     group 1   the CORRIDOR: every street at its full building-to-building width, in pavement grey
     *     group 2   the CARRIAGEWAY: every street at its road width, over the top
     *     group 3   kerbs, markings, and everything else
     *
     * Babylon clears the depth buffer between rendering groups, so each layer simply covers the one below
     * it, and what is left showing of the corridor layer IS the pavement — the difference, without ever
     * computing one. Overlapping quads within a layer would z-fight, so those two materials test depth with
     * ALWAYS: within a layer the last quad drawn wins, which is exactly what a painter would do.
     *
     * Junctions are the convex hull of their street mouths, in both layers. That is what fills the wedges
     * between streets meeting at an angle — the gaps that showed up as grass islands in the middle of a
     * seven-way junction.
     */
    const brick = this.region.brickStreets
    // the painted transit busways of this tile, for `buswayBeside`
    const zebras: { x: number; z: number; a: { x: number; z: number }; b: { x: number; z: number } }[] = []
    const busways = groundEdges.filter((o) => o.kind === 'busway' && o.paint && o.paint & 1).map((o) => ({ name: o.name, pts: unpackPoints(o.points) }))
    /*
     * …nor a red band that lies on a WIDER painted carriageway of the same street (2026-10-15, owner: "z fighting in red
     * pavement on market street", at 3rd: OSM's one-way side carriageway runs 5 m from the centre one, its red band lay
     * on the centre one's, both at 5.8 cm, and the two fought in patches). The wider one's band is the one kept.
     */
    const reds = groundEdges.filter((o) => o.paint && o.paint & 1 && o.width >= 5 && !o.foot).map((o) => ({ id: o.id, name: o.name, width: o.width, pts: unpackPoints(o.points) }))
    const redUnderWider = (e: PackedEdge, pts: { x: number; z: number }[]): boolean => {
      const m = pts[Math.floor(pts.length / 2)]
      return reds.some((r) => {
        if (r.id === e.id || r.name !== e.name || r.width < e.width) return false
        if (r.width === e.width && r.id < e.id) return false
        for (let i = 1; i < r.pts.length; i++) {
          const a = r.pts[i - 1], b = r.pts[i], dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz || 1e-9
          const t = Math.max(0, Math.min(1, ((m.x - a.x) * dx + (m.z - a.z) * dz) / l2))
          if (Math.hypot(a.x + dx * t - m.x, a.z + dz * t - m.z) < r.width / 2) return true
        }
        return false
      })
    }
    const buswayBeside = (e: PackedEdge, pts: { x: number; z: number }[]): boolean => {
      if (busways.length === 0) return false
      const m = pts[Math.floor(pts.length / 2)]
      return busways.some((b) => b.name === e.name && b.pts.some((q) => Math.hypot(q.x - m.x, q.z - m.z) < e.width / 2 + 12))
    }
    yield 'ground edges'
    for (const e of groundEdges) {
      yield 'ground edge'
      const pts = unpackPoints(e.points)
      if (pts.length < 2) continue
      // A little wider than the corridor strictly is, so that two parallel ways — a service road beside a
      // boulevard, a slip road, a square drawn as three ways — have their pavements meet instead of leaving
      // a ribbon of bare ground between them. It is a painted layer, so the overlap costs nothing.
      // Generously wider than the corridor strictly is. Two streets meeting at a shallow angle leave a long
      // thin wedge of ground between them that no junction hull reaches, and a wedge of grass in the middle
      // of a square is far worse than pavement spilling a couple of metres into a courtyard. The layer is
      // painted, so the overlap costs nothing.
      // Wider than the corridor strictly is, so two parallel ways do not leave a ribbon of bare ground
      // between them — but only a little. At seven metres of slop every square in the city became an ocean
      // of pale concrete, which is what made the whole place look washed out and flat.
      /*
       * NOT IN A PARK (`e.park`, city/park-area.ts). The 4.5 m of slop above is a city fix — it keeps a
       * wedge of grass from showing between two ways that meet at a shallow angle — and in a park it is the
       * single most un-park-like thing in the frame: eleven metres of pale concrete beside a road that in
       * the reference photographs (`~/Downloads/ggp-rural-road.png`) has no kerb at all and gives way
       * straight from worn asphalt to a dirt-and-leaf shoulder. There is no wedge of grass to hide out here
       * because grass is what the park IS, so the layer has nothing to do and everything to spoil.
       */
      // (a FOOT way takes a metre of slop, not 4.5: the slop is for streets meeting at shallow angles, and on an open
      //  hillside outside any mapped park — Twin Peaks' slopes — each 3 m trail became a 7.5 m concrete stripe, 2026-10-04)
      // (a foot way across a paved square is the square's own stone: not painted, city/park-area.ts squareWalks)
      if (!e.park && !e.inSquare) { const i0 = corridor.indices.length; quadStrip(corridor, pts, e.width + 2 * e.walk + (e.foot ? 1 : 4.5), 0.15, PAVEMENT, (x, z) => this.terrain.heightAt(x, z), false, e.foot ? 0 : e.width / 2); seamClip(corridor, i0, e.id) }
      /*
       * …but a park's FOOT way is still drawn, at its own width and in its own surface (Golden Gate Park audit,
       * 2026-10-05). A foot way is only ever drawn in this layer, so taking the park's concrete out (#201) took every
       * trail with it — and the John F. Kennedy Promenade, Music Concourse Drive, Overlook Drive and 8th Avenue in the
       * park, `highway=pedestrian` roads 6.5–12 m wide, were lawn with zebra crossings painted on it, the rider riding
       * across the grass. Asphalt, dirt or gravel, no slop and no kerb: what the park's references show. Each surface
       * its own mesh in the corridor's group, so a drive that crosses a trail paints over it.
       */
      // (and not on a trail page either: a square's walk drawn as setts laid a tan band over the Cour Napoléon's grey granite, 2026-12-07)
      else if (e.foot && e.kind !== 'steps' && !e.inSquare) {
        // (a Paris garden's walks are the pale raked stabilisé. The bake calls an untagged way asphalt, and nearly all of them are untagged)
        const stabilise = this.pkg.region === 'paris' && (e.kind === 'footway' || e.kind === 'path' || e.kind === 'pedestrian') && (e.surface === 'gravel' || e.surface === 'asphalt' || e.surface === 'concrete')
        const page = stabilise ? 'sand' : TRAIL_PAGE[e.surface] ?? 'asphalt'
        const out = trails.get(page) ?? new MeshBuilder()
        trails.set(page, out)
        // (a footway or a path is drawn no wider than 2.2 m: the bake's 3 m default laid the Botanical Garden's web of
        //  paths as a maze of broad dark bands; a car-free road keeps its width)
        const w = e.kind === 'footway' || e.kind === 'path' ? Math.min(e.width, 2.2) : e.width
        // (and a path's asphalt sun-bleached paler than a drive's: the road page at full depth made the web of paths
        //  the darkest thing in the park)
        const tint: [number, number, number] = page === 'asphalt' && w < e.width + 0.01 && e.kind !== 'pedestrian' ? [0.68, 0.68, 0.66] : [0.5, 0.5, 0.5]
        // (widened for the trail shader's ragged edge, and carrying its half-width for it: render/road-material.ts TR)
        quadStrip(out, pts, w + 2 * trailPad(page), 0.15, tint, (x, z) => this.terrain.rawHeightAt(x, z), trailDetail())
      }
      // a brick street's pavements (San Francisco's Market Street), drawn over the concrete a hair higher so
      // it wins every overlap the same way each frame — the kerb-to-wall width only, the carriageway is over it
      // (and Paris's red-tinted pavements, the owner's from street view: one street in a dozen or so, the whole of it)
      if (brick && !e.foot && e.walk > 0 && (brick.names.includes(e.name ?? '') || (e.name && brick.share && hashName(e.name) % 100 < brick.share * 100))) {
        const i0 = corridor.indices.length
        quadStrip(corridor, pts, e.width + 2 * e.walk + 1.5, 0.1505, brick.colour)
        seamClip(corridor, i0, e.id)
      }

      if (e.foot) {
        /**
         * A footway lives in the CORRIDOR layer, never the carriageway layer.
         *
         * OSM draws footways straight across roads at every junction, and painting them as their own paved
         * surface laid pale slabs over the asphalt in a jumble — pavement in the middle of the road, which
         * is the one thing a city cannot have. In the corridor layer they show where no road covers them,
         * which is exactly where a pavement belongs, and are painted over where they cross a street.
         *
         * And where OSM says the footway is a marked crossing, it gets a zebra instead: the artifact
         * becomes the feature.
         */
        /*
         * A footway over water is a bridge's own pavement — OSM maps Pont Marie's two sidewalks as
         * separate footways beside its carriageway. Painted in the corridor layer, under the water, they
         * vanished, and the people walking along them stood on the river. So they are raised into the
         * pavement layer, which is drawn after the water.
         */
        if (this.overWater(pts)) quadStrip(walks, pts, e.width, 0.15, PAVEMENT)
        if (e.crossing) {
          /*
           * Trimmed to the carriageway it actually crosses. OSM draws a crossing way from pavement to
           * pavement, so painting the whole thing put zebra stripes up over the kerb and across the footway
           * on both sides — which is not where a crossing is. The nearest street's width is what the bars
           * should span, and the ends are pulled in by a pavement's worth either side.
           */
          // some regions do not paint zebras at all (Paris: see regions.json)
          if (this.region.crossings === 'none') continue
          const road = this.widestNear(pts)
          const inner = onCarriageway(pts, road)
          // Paris's passages piétons: the same bars, wider apart, across a broader crossing
          /*
           * ONE zebra per crossing (owner, 2026-10-05: "sometimes there are two crosswalks on top of each other"). A crossing
           * split at the road's centre node, or mapped twice (a footway and a cycle crossing side by side), gave each piece
           * its own kerb-to-kerb zebra, a metre or two apart. A second one whose middle is within 3.5 m of one already
           * painted in this tile is the same crossing.
           */
          if (inner.length >= 2) {
            const cm = { x: (inner[0].x + inner[inner.length - 1].x) / 2, z: (inner[0].z + inner[inner.length - 1].z) / 2 }
            // (and drawn by the tile its middle is in: a crossing split at the centre line has a piece in each of two
            //  tiles, and each painted the whole zebra)
            if (key(Math.floor(cm.x / TILE), Math.floor(cm.z / TILE)) !== k) continue
            const a0 = inner[0], a1 = inner[inner.length - 1]
            const segD = (p: { x: number; z: number }, s0: { x: number; z: number }, s1: { x: number; z: number }): number => {
              const dx = s1.x - s0.x, dz = s1.z - s0.z
              const t = Math.max(0, Math.min(1, ((p.x - s0.x) * dx + (p.z - s0.z) * dz) / (dx * dx + dz * dz || 1e-9)))
              return Math.hypot(s0.x + dx * t - p.x, s0.z + dz * t - p.z)
            }
            // …or one lying across it at a skew: within 2 m of one already painted and within 45° of parallel
            const same = (q: { x: number; z: number; a: { x: number; z: number }; b: { x: number; z: number } }): boolean => {
              if (Math.hypot(q.x - cm.x, q.z - cm.z) < 3.5) return true
              const ux = a1.x - a0.x, uz = a1.z - a0.z, vx = q.b.x - q.a.x, vz = q.b.z - q.a.z
              const cos = Math.abs(ux * vx + uz * vz) / ((Math.hypot(ux, uz) * Math.hypot(vx, vz)) || 1)
              return cos > 0.7 && Math.min(segD(a0, q.a, q.b), segD(a1, q.a, q.b), segD(cm, q.a, q.b), segD(q, a0, a1)) < 2
            }
            if (zebras.some(same)) continue
            zebras.push({ ...cm, a: a0, b: a1 })
          }
          if (inner.length >= 2) {
            // the Castro's rainbow crossings: six solid bands along the crossing, not white bars (Region `rainbowCrossings`)
            const mid = inner[Math.floor(inner.length / 2)]
            if (this.rainbowSpots.some((r) => Math.hypot(mid.x - r.x, mid.z - r.z) < r.radius)) {
              const W = Math.max(3, Math.min(4.5, e.width))
              RAINBOW.forEach((c, k) => dashedLine(markings, inner, (k - 2.5) * (W / 6), 0.064, W / 6 + 0.01, 1, 1, c))
              continue
            }
            if (this.region.crossings === 'bands') zebra(markings, inner, Math.max(3, Math.min(5, e.width + 1)), 0.5, 0.8)
            // North America's continental crossing: broad bars, as wide as the gaps, the full width of the road
            else if (this.region.crossings === 'continental') zebra(markings, inner, Math.max(3, Math.min(4.5, e.width)), 0.6, 0.6)
            else zebra(markings, inner, Math.max(2.2, Math.min(4, e.width)))
          }
        }
        continue
      }

      /*
       * A striped street (Region `stripedStreets`, Jefferson between Jones and Taylor): the carriageway is laid in cobbles,
       * and the concrete is painted over it as transverse light and dark bands on either side, leaving the cobbles
       * showing only down the middle, round the streetcar tracks.
       */
      const stripe = this.stripedStretches.find((ls) => {
        if (e.name !== ls.street) return false
        const m = pts[Math.floor(pts.length / 2)], dx = ls.b.x - ls.a.x, dz = ls.b.z - ls.a.z, LL = Math.hypot(dx, dz) || 1
        const t = ((m.x - ls.a.x) * dx + (m.z - ls.a.z) * dz) / (LL * LL)
        return t >= 0 && t <= 1 && Math.abs((m.x - ls.a.x) * dz - (m.z - ls.a.z) * dx) / LL < 15
      })
      const drawn = stripe ? 'cobblestone' : drawnSurface(e)
      const out = roads.get(drawn) ?? new MeshBuilder()
      roads.set(drawn, out)
      const i0 = out.indices.length
      quadStrip(out, pts, e.width, 0.05, [0.5, 0.5, 0.5], undefined, true, undefined, this.kerbTest(e, pts))
      seamClip(out, i0, e.id)
      if (stripe && e.width > stripe.cobbles + 2) {
        const side = (e.width - stripe.cobbles) / 2, off = stripe.cobbles / 2 + side / 2
        for (const o of [-off, off]) {
          dashedLine(markings, pts, o, 0.056, side, 1, 1, [0.33, 0.325, 0.31])
          dashedLine(markings, pts, o, 0.057, side, 1.5, 3, [0.23, 0.225, 0.215])
        }
      }

      // the kerb, cut back from each junction so it stops at the corner rather than crossing the mouth of
      // the side street
      if (e.walk > 0) {
        const trimmed = slice(pts, this.cutback(e.a), this.cutback(e.b))
        if (trimmed.length >= 2) kerbStrip(walks, trimmed, e.width, 0.05, 0.15)
      }
    }

    yield
    for (const id of pads) {
      yield
      const n = this.nodes.get(id)
      if (!n || n.arms.length < 2) continue
      /*
       * Paris's DAMIER (Region.roadPaint; owner, 2026-10-29: "checkerboards"): white squares of a metre across the box of
       * a big signalled crossing — where the bus lanes run through and the street-view frames show it — turned to its
       * widest street, as far as the narrowest street meeting it allows.
       */
      const driving = n.arms.filter((a) => !a.foot && a.half >= 3)
      if (parisPaint && lights.has(id) && driving.length >= 4) {
        const main = driving.reduce((p, q) => (q.half > p.half ? q : p))
        const R = Math.max(2.5, Math.min(6, Math.min(...driving.map((a) => a.half)) * 0.9))
        const ux = main.ux, uz = main.uz, vx = -uz, vz = ux
        const N = Math.floor(R)
        for (let i = -N; i < N; i++) for (let j = -N; j < N; j++) {
          if ((i + j) % 2 !== 0) continue
          const c = (a: number, b: number): [number, number, number] => [n.at.x + ux * a + vx * b, 0.064, n.at.z + uz * a + vz * b]
          markings.quad([c(i, j), c(i + 1, j), c(i + 1, j + 1), c(i, j + 1)], [0, 1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], [0.86, 0.85, 0.79], 0)
        }
      }

      // Generously wider than the carriageway hull: the corridor layer's job is to leave no bare ground
      // anywhere near a junction, and being painted rather than unioned it can overlap as much as it likes.
      // no concrete apron where a park's ways meet (see `e.park` above) — in the park the ways simply cross
      if (!n.park) capPolygon(corridor, junctionHull(n.arms, n.at, n.walk + 3), 0.15, PAVEMENT, -0.75, 2.4)

      /**
       * A carriageway hull is only drawn where one is actually needed, and in the surface the streets that
       * meet there are actually made of.
       *
       * Drawing one at every node in every case laid dark asphalt blobs all over pedestrianised squares —
       * random patches of road with no street attached to them, which is exactly what they looked like.
       * Three rules between them remove almost all of it: footways shape the pavement but never the
       * carriageway; a node where a street merely bends does not need a hull at all, because the two strips
       * already overlap; and the hull takes the surface of the streets meeting there rather than assuming
       * asphalt.
       */
      const drive = n.arms.filter((a) => !a.foot)
      if (drive.length < 2) continue
      if (drive.length === 2 && n.edges <= 2) {
        // a bend: only worth a hull if it actually turns
        const dot = drive[0].ux * -drive[1].ux + drive[0].uz * -drive[1].uz
        if (dot > 0.9) continue      // within about 25° of straight on
      }
      const tally = new Map<string, number>()
      for (const a of drive) { const sf = a.surface === 'concrete' ? 'asphalt' : a.surface; tally.set(sf, (tally.get(sf) ?? 0) + 1) }
      const surface = [...tally].sort((x, y) => y[1] - x[1])[0][0]
      const out = roads.get(surface) ?? new MeshBuilder()
      roads.set(surface, out)
      capPolygon(out, junctionHull(drive, n.at, 0), 0.05, [0.5, 0.5, 0.5], 0, 1)
    }

    // Markings are their own geometry: the road surface is one painted layer with no notion of which street
    // any given square metre belongs to.
    yield 'ground edges 2'
    for (const e of groundEdges) {
      yield 'ground edge 2'
      // (a painted busway is narrower than any marked road: it is let through for its paint, and only that)
      if (e.foot || (e.width < 5.4 && !(e.paint && e.kind === 'busway'))) continue
      const full = unpackPoints(e.points)
      const pts = slice(full, this.cutback(e.a) + 2.5, this.cutback(e.b) + 2.5)
      /*
       * The region's own lane paint (PackedEdge `paint`, tools/street-paint.ts; owner on Market Street: "the centre lanes
       * with the streetcars is red between Gough St and 3rd St … distinctive green bike lanes between Gough and 8th St").
       * Lane colour runs block to block, so it takes the WHOLE line less 3 m at each end — not the centre line's cutback,
       * which on Market's short blocks between close junctions left nothing at all (views audit, 2026-10-04).
       * On a one-way carriageway the middle of the street is its left side; on a two-way one, the centre.
       */
      const paintPts = e.paint ? slice(full, 3, 3) : []
      if (e.paint && e.paint & 1 && e.kind === 'busway' && paintPts.length >= 2) dashedLine(markings, paintPts, 0, 0.058, e.width + 0.2, 1, 1, BUS_RED)
      if (e.paint && e.width >= 5 && paintPts.length >= 2) {
        if (e.paint & 1 && !buswayBeside(e, paintPts) && !redUnderWider(e, paintPts)) {
          const W = Math.min(3.4, e.width / 2 - 0.5)
          if (e.oneway) dashedLine(markings, paintPts, e.width / 2 - 0.4 - W / 2, 0.058, W, 1, 1, BUS_RED)
          else dashedLine(markings, paintPts, 0, 0.058, Math.min(6.6, e.width - 4), 1, 1, BUS_RED)
        }
        if (e.paint & 2) {
          const W = 1.7
          for (const side of e.oneway ? [-1] : [-1, 1]) dashedLine(markings, paintPts, side * (e.width / 2 - 0.3 - W / 2), 0.0585, W, 1, 1, BIKE_GREEN)
        }
      }
      if (e.width < 5.4) continue
      // a connector a few metres long inside a junction gets no centre line: its stubs were left lying in
      // the junction box as stray bits of double yellow
      if (pts.length < 2 || lengthOf(pts) < 6) continue
      /*
       * The centre line is regional: a dashed white line in Europe, a solid double yellow in North America —
       * which is none at all on a one-way street, and that absence is as much a signal as the line.
       */
      /*
       * NOT IN A PARK, except on a road wide enough to be a real through-route (BUGS.md #213e).
       *
       * A park drive is marked the way a country lane is: nothing, or at most a worn centre line. The owner's
       * own references show it — Middle Drive and the Presidio's roads carry no paint at all, and a double
       * yellow with white edge lines is the single loudest thing that says CITY on a road through a wood.
       * The width test keeps the genuine arterials that cross the parks — the Great Highway, Crossover Drive —
       * which really are marked, and which the park rule already exempts elsewhere.
       */
      const parkLane = e.park && e.width < 9
      if (!parkLane) {
        if (this.region.centreLine === 'doubleYellow') {
          // (not down the F-line's streets, whose middle is the streetcar tracks and their islands: Market, the Embarcadero)
          const trackStreet = e.name === 'Market Street' || e.name === 'The Embarcadero'
          if (!e.oneway && !trackStreet) for (const side of [-1, 1]) dashedLine(markings, pts, side * 0.1, 0.063, 0.1, 1, 1, YELLOW)
        } else {
          dashedLine(markings, pts, 0, 0.063, 0.12, 3, 9)
        }
        // (Paris: the axis line alone — no edge lines; a bus stop's yellow zigzag along its kerb instead, below)
        if (!parisPaint) for (const side of [-1, 1]) dashedLine(markings, pts, side * (e.width / 2 - 0.5), 0.063, 0.10, 1, 1)
      }
      if (parisPaint) {
        for (const f of busStops) {
          // nearest point on this street's line, and which side the stop stands
          let best = { d: Infinity, s: 0, side: 1 }
          let run = 0
          for (let i = 1; i < pts.length; i++) {
            const a = pts[i - 1], b = pts[i], dx = b.x - a.x, dz = b.z - a.z, L2 = dx * dx + dz * dz || 1e-6, L = Math.sqrt(L2)
            const t = Math.max(0, Math.min(1, ((f.x - a.x) * dx + (f.z - a.z) * dz) / L2))
            const d = Math.hypot(f.x - a.x - dx * t, f.z - a.z - dz * t)
            if (d < best.d) best = { d, s: run + t * L, side: (dx * (f.z - a.z) - dz * (f.x - a.x)) >= 0 ? 1 : -1 }
            run += L
          }
          if (best.d > e.width / 2 + e.walk + 5) continue
          const total = lengthOf(pts)
          zigzag(markings, pts, Math.max(0.5, best.s - 9), Math.min(total - 0.5, best.s + 9), best.side * (e.width / 2 - 0.55), 0.064, 0.32, 1.1, YELLOW)
        }
        // the kerb bays (`kerbBays`): a dashed line 2 m out from the kerb along each bay, a short stroke at each end
        for (const b of this.kerbBays(e)) {
          const inner = b.side * (e.width / 2 - 2)
          const run = slice(b.pts, b.s, Math.max(0, lengthOf(b.pts) - b.s - 5))
          if (run.length >= 2) dashedLine(markings, run, inner, 0.064, 0.1, 0.5, 1)
          for (const at of [b.s + 0.05, b.s + 4.95]) {
            const m = alongLine(b.pts, at)
            const w = 0.05
            const p0 = { x: m.x - m.uz * inner, z: m.z + m.ux * inner }
            const p1 = { x: m.x - m.uz * (inner + b.side * 0.7), z: m.z + m.ux * (inner + b.side * 0.7) }
            // (wound to face up whichever kerb it is on)
            const q: [number, number, number][] = [[p0.x - m.ux * w, 0.064, p0.z - m.uz * w], [p0.x + m.ux * w, 0.064, p0.z + m.uz * w],
              [p1.x + m.ux * w, 0.064, p1.z + m.uz * w], [p1.x - m.ux * w, 0.064, p1.z - m.uz * w]]
            markings.quad(b.side > 0 ? q : [q[3], q[2], q[1], q[0]], [0, 1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], [0.86, 0.85, 0.79], 0)
          }
        }
      }
      // the red bus lanes along their curbs (PackedEdge `busSide`; owner: "render bus lanes as red"), just under the paint
      // — San Francisco's. Paris's are not red (owner, 2026-10-30, Boulevard de Magenta: "They just have a solid white
      // line and say BUS periodically"): the line along the lane's inner edge, and BUS across the lane every 45 m.
      if (e.busSide && e.width >= 7) {
        const W = Math.min(3.3, e.width / 2 - 0.8)
        for (const [bit, side] of [[1, -1], [2, 1]] as const) {
          if (!(e.busSide & bit)) continue
          if (!parisPaint) { dashedLine(markings, pts, side * (e.width / 2 - 0.55 - W / 2), 0.058, W, 1, 1, BUS_RED); continue }
          dashedLine(markings, pts, side * (e.width / 2 - 0.55 - W), 0.064, 0.15, 1, 1)
          const total = lengthOf(pts)
          // the lane's traffic goes along the line on its right-hand kerb, against it on the left — on a one-way street, along
          const ahead = side < 0 || !!e.oneway
          // (the first 10 m in, or mid-way along a piece shorter than that: a boulevard is cut into short pieces at its junctions)
          for (let s = Math.min(10, total / 2); s + 1.3 < total && total > 6; s += 45) busWord(markings, pts, s, side * (e.width / 2 - 0.55 - W / 2), ahead)
        }
      }
    }

    // PAVED TO THE WALL'S FOOT (owner, 2026-11-16, the Pont d'Iéna's right bank: a strip of grass rose between the lower quai's pavement
    // and its retaining wall): a lower quai is paved up to the stone. A strip WALL_FOOT_PAVE m wide along each quay wall's low side (the
    // left of a → b, tools/deck-zones.ts), in the pavement layer — on a river wall it lies under the water.
    yield 'quay walls'
    if (WALL_FOOT_PAVE > 0 && this.pkg.quayWalls?.length) {
      for (const w of this.quayWallsByTile().get(k) ?? []) {
        const dx = w.bx - w.ax, dz = w.bz - w.az, L = Math.hypot(dx, dz)
        if (L < 0.2 || w.top - w.low < 1) continue
        const nx = -dz / L * WALL_FOOT_PAVE / 2, nz = dx / L * WALL_FOOT_PAVE / 2
        quadStrip(corridor, [{ x: w.ax + nx, z: w.az + nz }, { x: w.bx + nx, z: w.bz + nz }], WALL_FOOT_PAVE, 0.15, PAVEMENT, undefined, false, 0)
      }
    }
    // (each way's overlays clipped at the tile's seams: render/clip-mesh.ts)
    // (and only a way's strip, at the seams its neighbours also draw it to: seamClip above; a junction's hull is one tile's alone)
    // the lids' tops, as ground (LID_TOP_GROUND): each lid whose middle is in this tile, at its slab's top, and again as depth only a hair
    // under it at the start of the later ground groups and the structures', so the trench under it stays hidden
    yield 'lid tops'
    if (LID_TOP_GROUND && this.lidList.length && !this.off.has('walks')) {
      const [lkx, lkz] = k.split(',').map(Number)
      const topsBy = new Map<string, MeshBuilder>()
      for (const o of this.lidList) {
        let cx = 0, cz = 0
        for (const q of o.ring) { cx += q.x; cz += q.z }
        cx /= o.ring.length; cz /= o.ring.length
        if (Math.floor(cx / TILE) !== lkx || Math.floor(cz / TILE) !== lkz) continue
        this.lidLevel(o, cx, cz)
        const sf = o.surface ?? 'concrete', tops = topsBy.get(sf) ?? topsBy.set(sf, new MeshBuilder()).get(sf)!
        const i0 = tops.positions.length, t0 = tops.indices.length
        /*
         * OUT TO THE TRENCH'S WALLS (the Place de l'Alma, sheet cell 2: a dark band across the place). The bake's outline stopped 4 m
         * short of the trench's north wall, and between the slab and the Avenue de New York the eye looked down 3.6 m into the trench.
         * The top is laid over the outline grown LID_GROW m across its long sides (LID_GROW_EDGE m or longer: the short ends are the
         * portals, where the trench is open) and keeps, outside the outline, only triangles over ground LID_GROW_DH m or more under it.
         */
        capPolygon(tops, LID_GROW > 0 ? growRing(o.ring, LID_GROW, LID_GROW_EDGE) : o.ring, 0, PAVEMENT, 0)
        // (in triangles LID_TOP_EDGE m on a side, each corner at the street level there: lidLevel)
        yield* subdivideSteps(tops, LID_TOP_EDGE)
        for (let i = i0; i < tops.positions.length; i += 3) tops.positions[i + 1] = this.lidLevel(o, tops.positions[i], tops.positions[i + 2]) - LID_TOP_SINK
        if (LID_GROW > 0) {
          const P = tops.positions, keep: number[] = []
          for (let t = t0; t < tops.indices.length; t += 3) {
            const [a, b2, c2] = [tops.indices[t], tops.indices[t + 1], tops.indices[t + 2]]
            const mx = (P[a * 3] + P[b2 * 3] + P[c2 * 3]) / 3, mz = (P[a * 3 + 2] + P[b2 * 3 + 2] + P[c2 * 3 + 2]) / 3
            const low = [a, b2, c2].every((v) => this.terrain.heightAt(P[v * 3], P[v * 3 + 2]) < P[v * 3 + 1] - LID_GROW_DH)
            if (inOutline(o.ring, mx, mz, 0) || low) keep.push(a, b2, c2)
          }
          tops.indices.length = t0
          tops.indices.push(...keep)
        }
      }
      for (const [sf, tops] of topsBy) {
        if (tops.triangles === 0) continue
        const m = new Mesh(`lidtop:${sf}:${k}`, this.scene)
        tops.toVertexData().applyToMesh(m)
        // (its own material: written into depth and pulled LID_TOP_ZOFFSET toward the eye, so the ground meeting it at the slab's edges, in
        //  the same group, yields to it; the painted layers' material writes no depth, and the ground drawn after it tore it in patches —
        //  the "torn crater" in the Place de Varsovie's sheet)
        const lm = roadMaterial(this.scene, sf, this.roadAssets, `lidtop:${sf}`)
        lm.zOffset = LID_TOP_ZOFFSET
        m.material = lm
        m.renderingGroupId = GROUP.base
        m.isPickable = false
        meshes.push(m)
        const occM = (this.scene.getMaterialByName('occluder') as StandardMaterial | null) ?? (() => { const mm = new StandardMaterial('occluder', this.scene); mm.disableColorWrite = true; mm.disableLighting = true; mm.backFaceCulling = false; return mm })()
        for (const g of [GROUP.areas, GROUP.road, GROUP.building]) {
          const c = m.clone(`ground:occluder:lidtop:${g}:${sf}:${k}`)
          if (!c) continue
          c.material = occM
          c.renderingGroupId = g
          // (in the structures' group just OVER the top: the lid's own slab there, render/bridge-structures.ts, has its top 0–2 cm under
          //  it, over a copy sunk LID_OCC_SINK, and drew through the place's paving with its markings — the Place de l'Alma's blue line)
          c.position.y = g === GROUP.building ? LID_OCC_G3_LIFT : -LID_OCC_SINK
          c.isPickable = false
          meshes.push(c)
        }
      }
    }
    yield 'corridor'
    if (corridor.triangles > 0 && !this.off.has('walks')) {
      const m = new Mesh(`corridor:${k}`, this.scene)
      if (stepK < AREA_FINE_BELOW) yield* subdivideSteps(corridor, AREA_FINE_EDGE)
      yield 'subdivided'
      yield* refineAtWallsSteps(corridor, this.terrain)
      yield 'refined'
      yield* this.terrain.drapeSteps(corridor.positions)
      yield 'corridor draped'
      this.liftOnLids(corridor.positions)
      yield 'corridor lifted'
      dropSteep(corridor, STREET_LAYER_MAX_GRADE)
      yield 'corridor trimmed'
      corridor.toVertexData().applyToMesh(m)
      m.material = groundLayerMaterial(this.scene, this.roadAssets, 'concrete', 'corridor')
      m.renderingGroupId = GROUP.corridor
      meshes.push(m)
    }
    yield 'trails'
    for (const [page, out] of trails) {
      yield
      if (out.triangles === 0 || this.off.has('walks')) continue
      const m = new Mesh(`trail:${page}:${k}`, this.scene)
      // (on the park's own ground, as the park's grass is: on the streets' levelled ground a trail over a hill in Golden Gate
      //  Park stood up to 1.5 m in the air, its walkers with it — owner, 2026-10-06, at 37.767296, −122.4729)
      yield* refineAtWallsSteps(out, this.terrain)
      yield 'refined'
      yield* this.terrain.drapeSteps(out.positions, true)
      liftTrailsOnSlopes(out.positions, this.terrain)
      this.liftOnLids(out.positions)
      out.toVertexData().applyToMesh(m)
      m.material = groundLayerMaterial(this.scene, this.roadAssets, page, 'trail')
      m.renderingGroupId = GROUP.corridor
      meshes.push(m)
    }

    yield
    for (const [builder, group, name] of [[areas, GROUP.areas, 'areas'], [walks, GROUP.walk, 'walks']] as const) {
      yield
      if (builder.triangles === 0 || this.off.has(name)) continue
      const m = new Mesh(`${name}:${k}`, this.scene)
      // the parks and squares on the raw ground, the pavements at their streets' level (BUGS.md #38)
      yield* refineAtWallsSteps(builder, this.terrain)
      yield 'refined'
      if (name === 'areas') yield* this.terrain.drapeSteps(builder.positions, true)
      else yield* this.terrain.drapeSteps(builder.positions)
      this.liftOnLids(builder.positions)
      dropSteep(builder, name === 'walks' ? STREET_LAYER_MAX_GRADE : OVERLAY_MAX_GRADE)
      builder.toVertexData().applyToMesh(m)
      // the concrete page is a neutral grain; the vertex tint does the rest. Its own material instance, not
      // the buildings' one, so that culling can be turned off for flat ground without affecting walls.
      const groundMat = facadeMaterial(this.scene, 'brutalist', this.assets, name === 'walks' ? 'pavement' : 'ground')
      groundMat.backFaceCulling = false
      // flat ground at grade hides nothing — the terrain occluder does that — and a park lapping over the
      // river must not hide the river, which is depth-tested after it. Nor the pavement: written into depth,
      // its long quads stood above the ground on a slope and hid the rider's wheels (BUGS.md #26); the walls
      // running on under it are hidden by the buildings' occluder, 0.15 m under the ground (#14).
      groundMat.disableDepthWrite = true
      m.material = groundMat
      m.renderingGroupId = group
      meshes.push(m)
    }
    // (the beaches after the plain areas too: the Presidio's park outline takes in Baker Beach and China Beach, and
    //  drawn first their sand was painted over by its lawn — owner, 2026-10-17)
    if (sandOut.triangles > 0 && !this.off.has('areas')) {
      // (named under `areas:` so the ground group draws it with the areas, before the corridor and the paths on it)
      const m = new Mesh(`areas:sand:${k}`, this.scene)
      yield* refineAtWallsSteps(sandOut, this.terrain)
      yield 'refined'
      yield* this.terrain.drapeSteps(sandOut.positions, true)
      dropSteep(sandOut)
      sandOut.toVertexData().applyToMesh(m)
      m.material = groundLayerMaterial(this.scene, this.roadAssets, 'sand', 'beach')
      m.renderingGroupId = GROUP.areas
      meshes.push(m)
    }
    /*
     * …and the squares in a material of their own AFTER them (2026-10-17): no layer writes depth, so the order they are
     * made is the order they are drawn, and OSM often maps plain paving on the very outline a square re-lays in setts or
     * brick — made first, the square would be painted over by it.
     */
    yield
    for (const [surface, b] of pagedOut) {
      yield
      if (b.triangles === 0 || this.off.has('areas')) continue
      const m = new Mesh(`areas:${surface}:${k}`, this.scene)
      yield* refineAtWallsSteps(b, this.terrain)
      yield 'refined'
      yield* this.terrain.drapeSteps(b.positions, true)
      dropSteep(b)
      b.toVertexData().applyToMesh(m)
      m.material = groundLayerMaterial(this.scene, this.roadAssets, surface, `square-${surface}`)
      m.renderingGroupId = GROUP.areas
      meshes.push(m)
    }
    /*
     * THE SPORTS COURTS (BUGS.md #214). Its own mesh in the `walk` rendering group, for the same reason the
     * road markings are: Babylon clears the depth buffer between groups, so the court sits cleanly over the
     * `pitch` area in the `areas` group instead of z-fighting it — a 1 cm offset does not survive at the
     * distance a park is seen from. Draped RAW, like the area it stands on and unlike the road markings:
     * a court is on the ground the park is on, not at a street's level (BUGS.md #38).
     */
    const courts = new MeshBuilder()
    // (a padel court's glass and mesh walls, drawn see-through: the court and its players show through them)
    const courtGlass = new MeshBuilder()
    if (!this.off.has('courts')) for (const c of this.courtsIn.get(k) ?? []) court(courts, c, courtGlass)
    /*
     * …but the FLAT part (the surface and its lines) in the carriageway's group: in the walk group the ground occluder stands
     * only 0.15 m under the ground (0.05 at a crest — see groundOccluder, `GROUP.building`), and a court surface draped 5 cm
     * over it vanished, the nets left standing on the turf (the Henry de Montherlant courts, 16e, owner 2026-12-11: "the
     * tennis courts seem to be below ground and invisible"). The road group's occluder is the full OCC_SINK down, and its
     * depth is cleared over the areas all the same. The nets and posts stay in the walk group, so a building behind a
     * court does not paint over them.
     */
    const [courtFlat, courtUp] = splitFlat(courts, COURT_FLAT_Y)
    for (const [b, group, name] of [[courtFlat, GROUP.road, 'courts'], [courtUp, GROUP.walk, 'courtsUp']] as const) {
      if (b.triangles === 0) continue
      const m = new Mesh(`${name}:${k}`, this.scene)
      yield* this.terrain.drapeSteps(b.positions, true)
      b.toVertexData().applyToMesh(m)
      m.material = cartoonMaterial(this.scene, 'cartoonStatic', false)
      m.renderingGroupId = group
      meshes.push(m)
    }
    if (courtGlass.triangles > 0) {
      const m = new Mesh(`courtGlass:${k}`, this.scene)
      yield* this.terrain.drapeSteps(courtGlass.positions, true)
      courtGlass.toVertexData().applyToMesh(m)
      m.material = courtGlassMaterial(this.scene)
      m.renderingGroupId = GROUP.walk
      m.isPickable = false
      meshes.push(m)
    }
    // a car park's stall lines: white, down each side of every stall (city/parking.ts)
    this.stallCache.delete(k)
    yield
    for (const st of this.stallsIn(k)) {
      yield
      if (st.kerb) continue
      const vx = -st.uz, vz = st.ux
      for (const side of [-1.3, 1.3]) {
        const cx = st.x + st.ux * side, cz = st.z + st.uz * side
        dashedLine(markings, [{ x: cx - vx * 2.4, z: cz - vz * 2.4 }, { x: cx + vx * 2.4, z: cz + vz * 2.4 }], 0, 0.058, 0.1, 1, 1, [0.78, 0.78, 0.74])
      }
    }
    if (markings.triangles > 0 && !this.off.has('roads')) {
      const m = new Mesh(`markings:${k}`, this.scene)
      yield* this.terrain.drapeSteps(markings.positions)
      markings.toVertexData().applyToMesh(m)
      m.material = cartoonMaterial(this.scene, 'cartoonStatic', false)
      /*
       * In the carriageway's own group (2026-10-14; it was the buildings' group): there the ground's occluder is 0.6 m
       * down, the margin the streets themselves need, so the paint is never torn by it — and a crest that hides the
       * street hides its paint. In the buildings' group the occluder is only 0.15 m down, and the paint either tore
       * (Market at 6th) or, drawn before it to stop that, showed through hills ("crosswalks shining through steep
       * hills", owner, 2026-10-14).
       * (6 cm clear of the graded carriageway: it runs straight between the edge's points while the paint is draped
       * point by point, and where they parted the street came through the red lanes in patches)
       */
      m.renderingGroupId = GROUP.road
      m.position.y = 0.06
      meshes.push(m)
    }

    yield
    for (const [surface, out] of roads) {
      yield
      if (this.off.has('roads')) break
      const m = new Mesh(`road:${surface}:${k}`, this.scene)
      if (stepK < AREA_FINE_BELOW) yield* subdivideSteps(out, AREA_FINE_EDGE)
      yield 'subdivided'
      const marked: number[] | undefined = surface === this.pkg.ground && WT_OCCLUDE ? [] : undefined
      yield* refineAtWallsSteps(out, this.terrain, marked)
      yield 'refined'
      yield* this.terrain.drapeSteps(out.positions)
      // (A CARRIAGEWAY NEVER STANDS UP either, owner 2026-11-16 at the Avenue de New York's mouth by the Place de Varsovie: a short ramp
      //  piece's asphalt, draped over the trench's step, stood across the trench as a dark wall in front of the portal. ROAD_MAX_GRADE)
      if (surface !== this.pkg.ground) dropSteep(out, ROAD_MAX_GRADE)
      // (the base ground's steepness per vertex, for its stone: render/road-material.ts, colour alpha −1..−2)
      if (surface === this.pkg.ground && CLIFF_SURFACES.has(surface) && this.region.viaduct === 'paris') {
        const P = out.positions, C = out.colors, d = CLIFF_GRADE_RUN, t = this.terrain
        for (let v = 0; v * 3 < P.length; v++) {
          if (v % GROUND_PASS_SLICE === GROUND_PASS_SLICE - 1) yield
          const x = P[v * 3], z = P[v * 3 + 2]
          const gx = (t.heightAt(x + d, z) - t.heightAt(x - d, z)) / (2 * d), gz = (t.heightAt(x, z + d) - t.heightAt(x, z - d)) / (2 * d)
          C[v * 4 + 3] = -1 - Math.max(0, Math.min(1, (Math.hypot(gx, gz) - CLIFF_GRADE_FROM) / (CLIFF_GRADE_TO - CLIFF_GRADE_FROM)))
        }
      }
      // (the base ground's triangles at a wall or a drop again, depth only, WT_OCC_SINK under it, in the building group: the depth is
      //  cleared before that group, the coarse ground occluder sinks to the bottom of a drop, and a trench's far face drew over the near
      //  ground — owner, 2026-11-10, the Quai de Bercy underpass)
      // (steep ground at a wall's face, not occluded above: its colour showed through the stone's face in a zigzag and flickered as the
      //  depths tied, Sausalito 2026-12-06. Drawn no more; the stone is the face, and the depth copies stay)
      const wallSteep = new Set<number>()
      if (marked?.length) {
        const occ = new MeshBuilder()
        let mi = 0
        for (const t of marked) {
          if (++mi % GROUND_PASS_SLICE === 0) yield
          // (no higher than the grass ground there, less the sink: the base ground stands at a street's level across its corridor, and at
          //  the corridor's edge on a hill — a "drop" — its copy stood up to 2.5 m over the trails and parks draped on the grass, which
          //  it hid in the areas' group: the paths over Twin Peaks broken by grass, owner, 2026-11-27, 37.7544,−122.4477)
          const v = [out.indices[t], out.indices[t + 1], out.indices[t + 2]].map((i) => [out.positions[i * 3], out.positions[i * 3 + 1] - WT_OCC_SINK, out.positions[i * 3 + 2]] as [number, number, number])
          // (not the drop's own ramp: a triangle steeper than WT_OCC_GRADE is the step between two posts, standing in front of the
          //  trench wall's face; as depth it hid the face and left the bare ramp — owner, 2026-11-10, 48.829999,2.386548)
          let steep = false
          for (let q = 0; q < 3 && !steep; q++) { const a0 = v[q], b0 = v[(q + 1) % 3], l = Math.hypot(a0[0] - b0[0], a0[2] - b0[2]) || 1e-6; if (Math.abs(a0[1] - b0[1]) > WT_OCC_GRADE * l) steep = true }
          if (steep && (!WT_OCC_BANKS || v.some((q) => this.nearWallOrCut(q[0], q[2])) || this.nearWallOrCut((v[0][0] + v[1][0] + v[2][0]) / 3, (v[0][2] + v[1][2] + v[2][2]) / 3))) { if (this.underStone(v)) wallSteep.add(t); continue }
          const b0 = occ.positions.length / 3
          for (const q of v) { occ.positions.push(q[0], Math.min(q[1], this.terrain.grassHeightAt(q[0], q[2]) - WT_OCC_SINK), q[2]); occ.normals.push(0, 1, 0); occ.uvs.push(0, 0); occ.colors.push(0.5, 0.5, 0.5, 0) }
          occ.indices.push(b0, b0 + 1, b0 + 2)
        }
        if (occ.indices.length) {
        const om = new Mesh(`ground:occluder:drop:${k}`, this.scene)
        occ.toVertexData().applyToMesh(om)
        om.material = (this.scene.getMaterialByName('occluder') as StandardMaterial | null) ?? (() => { const mm = new StandardMaterial('occluder', this.scene); mm.disableColorWrite = true; mm.disableLighting = true; mm.backFaceCulling = false; return mm })()
        om.renderingGroupId = GROUP.building
        om.isPickable = false
        meshes.push(om)
        // (and at the start of the areas' and the carriageway's groups, as the coarse occluder is: the depth is cleared before each, and
        //  the trench road below the near quai drew over the ground strip in front of it, its dashes showing through — owner, 2026-11-10)
        for (const g of [GROUP.areas, GROUP.road]) { const c = om.clone(`ground:occluder:drop:${g}:${k}`); if (c) { c.renderingGroupId = g; c.isPickable = false; meshes.push(c) } }
        }
      }
      if (WT_WALL_FACE_HIDE && surface === this.pkg.ground && wallSteep.size) {
        const I = out.indices.slice(), keep: number[] = []
        for (let t = 0; t < I.length; t += 3) if (!wallSteep.has(t)) keep.push(I[t], I[t + 1], I[t + 2])
        out.indices.length = 0
        for (const i of keep) out.indices.push(i)
      }
      out.toVertexData().applyToMesh(m)
      m.material = surface === this.pkg.ground
        ? roadMaterial(this.scene, surface, this.roadAssets)
        : groundLayerMaterial(this.scene, this.roadAssets, surface, 'carriage')
      m.renderingGroupId = surface === this.pkg.ground ? GROUP.base : GROUP.road
      if (surface === this.pkg.ground) markGroundStencil(m.material)
      meshes.push(m)
      /*
       * …and the carriageway again as DEPTH ONLY, first in the buildings' group, like the ground occluder (owner,
       * 2026-10-01, at 37.796428 −122.468589: "the retaining wall is visible THROUGH the road"). The depth buffer is
       * cleared between groups, so a road drawn in its own group hid nothing in the last one: on a steep slope the
       * retaining wall of a street raised on fill, which runs down under the next street's edge, drew right over
       * that street. 12 cm down, so a car's tyres and a kerb on the road are never clipped. (Named as an occluder,
       * so it is drawn before everything it hides: `rank` above.)
       */
      if (surface !== this.pkg.ground) {
        const occ = this.scene.getMaterialByName('occluder')
        if (occ) {
          const d = m.clone(`ground:occluder:road:${k}`)
          d.material = occ
          d.renderingGroupId = GROUP.building
          d.position.y = -0.12
          d.isPickable = false
          meshes.push(d)
        }
      }
    }
    if (water.triangles > 0 && !this.off.has('water')) {
      const m = new Mesh(`water:${k}`, this.scene)
      // not draped: each body of water was given its own single level above
      water.toVertexData().applyToMesh(m)
      m.material = waterMaterial(this.scene)
      m.renderingGroupId = GROUP.areas
      meshes.push(m)
    }

    // Street furniture. Lamp posts every twenty-odd metres down a street with a pavement, and a bench here
    // and there. Both are cheap boxes, and a street without them reads as a rendering of a street: they are
    // the small evidence that somebody maintains the place.
    const furniture = new MeshBuilder()
    RIGID.set(furniture, [])
    if (glowWanted()) LAMP_SINK.set(furniture, [])
    // never in a road, nor in the median of one mapped as two ways (Carriageways.noFurniture)
    const kerbside = new Carriageways(kerbEdges)
    /*
     * THE PARK'S OWN LAMPPOSTS (BUGS.md #202, docs/PARKS.md). The owner: *"Almost [no] sidewalks or street
     * furniture except a few classic lampposts."* — an exception written into a list of removals, and the
     * park lost it by accident: every lamppost in the city is planted by the loop below, which is gated on
     * `e.walk >= 1.2`, and the park rule sets `walk` to zero. Taking the pavements away took the lampposts
     * with them, along with the meters and the newsracks that were the point.
     *
     * So the park plants its own, and the planting says what the references say rather than what a city
     * kerb says: ONE side of the road, not alternating; every seventy-odd metres rather than every twenty;
     * out on the verge past where the kerb would be, because in `~/Downloads/ggp-mlk-dr.png` the one
     * lamppost in the frame stands in the grass between the carriageway and the detached trail. Roads only
     * — nobody lights a dirt trail through a wood.
     */
    yield
    for (const e of groundEdges) {
      yield 'ground edge 3'
      if (!e.park || e.foot || this.off.has('furniture')) continue
      if (!this.region.furniture.lampPosts) continue
      const pts = unpackPoints(e.points)
      const side = e.id % 2 === 0 ? 1 : -1
      const off = e.width / 2 + 1.4
      let acc = 20 + (e.id % 31)
      let n = 0
      for (let i = 1; i < pts.length; i++) {
        const dx = pts[i].x - pts[i - 1].x
        const dz = pts[i].z - pts[i - 1].z
        const seg = Math.hypot(dx, dz)
        while (acc < seg) {
          const t = acc / seg
          const px = pts[i - 1].x + dx * t + (-dz / seg) * off * side
          const pz = pts[i - 1].z + dz * t + (dx / seg) * off * side
          if (!(skippedIf(kerbside.whyNoFurniture(px, pz), px, pz, 'park lamp'))) placeModel(furniture, lampPost, px, 0.15, pz, Math.atan2(dx, dz) + (side > 0 ? Math.PI : 0))
          acc += 70 + ((e.id + n) % 23)
          n++
        }
        acc -= seg
      }
    }
    /*
     * NOT IN A STAIRWAY'S MOUTH (BUGS.md #213d). The Lyon Street Steps' own view up the flight from Vallejo
     * had a lamppost planted dead centre in the approach, splitting the one thing the landmark exists to be
     * looked at. A stairway meets the pavement head-on, so the street's regular spacing will sooner or later
     * put a post right in front of it, on any named stairway in the city. The steps' own ends are the thing
     * to keep clear — not the whole flight, which climbs away from the street anyway.
     */
    const stairMouths: { x: number; z: number }[] = []
    yield
    for (const e of groundEdges) {
      yield 'ground edge 4'
      if (e.kind !== 'steps') continue
      const q = unpackPoints(e.points)
      if (q.length > 0) stairMouths.push(q[0], q[q.length - 1])
    }
    /*
     * …nor ON a flight anywhere along it (owner, 2026-10-16, Taylor Street at 37.790831 −122.412358: "bench inside some
     * stairs"): a stairway that runs along a sidewalk takes the pavement the furniture is spaced over. Kept clear by its
     * half-width and a metre, from this tile's flights and the neighbours' (a flight crosses tile edges).
     */
    const flights: { a: { x: number; z: number }; b: { x: number; z: number }; clear: number }[] = []
    const elevated = new Set((this.region.elevatedWalks ?? []).map((w) => w.name))
    const deckSegs: typeof flights = []
    yield
    for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
      yield
      for (const e of this.edgesIn.get(key(ktx + dx, ktz + dz)) ?? []) {
        // (and a walk on a viaduct's roof, its whole width: the street beside it put its jardinières and lamps on the Coulée
        // Verte's path, 8 m up, as the ground there is the deck — 2026-11-05)
        const raised = e.name !== undefined && elevated.has(e.name)
        if (e.kind !== 'steps' && !raised) continue
        const q = unpackPoints(e.points)
        for (let i = 1; i < q.length; i++) (raised ? deckSegs : flights).push({ a: q[i - 1], b: q[i], clear: raised ? VIADUCT_CLEAR : (e.width || 2) / 2 + 1 })
      }
    }
    const onFlight = (x: number, z: number): boolean => flights.some(({ a, b, clear }) => {
      const dx = b.x - a.x, dz = b.z - a.z
      const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1)))
      return Math.hypot(a.x + dx * t - x, a.z + dz * t - z) < clear
    })
    // (every placeModel below refuses a point on a viaduct-top walk: the street's lamps, jardinières, the shops' café sets in the arches beneath)
    offDeck = deckSegs.length ? (x, z) => deckSegs.some(({ a, b, clear }) => {
      const dx = b.x - a.x, dz = b.z - a.z
      const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1)))
      return Math.hypot(a.x + dx * t - x, a.z + dz * t - z) < clear
    }) : null
    const nearStairMouth = (x: number, z: number): boolean =>
      stairMouths.some((m) => Math.abs(m.x - x) < 6 && Math.abs(m.z - z) < 6) || onFlight(x, z)

    /*
     * A street mapped as TWO ways, one each way (Market at Van Ness, 10th, 8th …): each way's pavement on the inside is
     * the median — tracks, islands, the other carriageway — and its lamps stood in the road there (owner's Market
     * survey, 2026-10-03). A point is on the inside when another way of the same name runs nearer to it than its own.
     */
    const twins = new Map<string, { id: number; pts: { x: number; z: number }[] }[]>()
    // (from this tile and its neighbours: the other way of the pair is often in the next tile)
    const around: typeof groundEdges = []
    for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) around.push(...(this.edgesIn.get(key(ktx + dx, ktz + dz)) ?? []))
    yield
    for (const o of around) {
      yield
      // (a cycle track of the same name beside the carriageway is not its twin: on the Champs-Élysées they took every lamp)
      if (o.foot || !o.name || o.kind === 'cycleway') continue
      const l = twins.get(o.name) ?? []
      l.push({ id: o.id, pts: unpackPoints(o.points) })
      twins.set(o.name, l)
    }
    const segDist = (pts: { x: number; z: number }[], x: number, z: number): number => {
      let d = Infinity
      for (let i = 1; i < pts.length; i++) {
        const a = pts[i - 1], dx = pts[i].x - a.x, dz = pts[i].z - a.z
        const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1e-9)))
        d = Math.min(d, Math.hypot(a.x + dx * t - x, a.z + dz * t - z))
      }
      return d
    }
    const insideTwin = (e: { id: number; name?: string }, own: { x: number; z: number }[], x: number, z: number): boolean => {
      if (!e.name) return false
      const mine = segDist(own, x, z)
      return (twins.get(e.name) ?? []).some((o) => o.id !== e.id && segDist(o.pts, x, z) < mine + 1)
    }
    yield 'ground edges 3'
    for (const e of groundEdges) {
      yield 'ground edge 5'
      if (e.foot) continue
      /*
       * A Paris street whose pavements OSM maps as ways of their own (`sidewalk=separate`: the bake gives it walk 0.6 —
       * tools/bake.ts) still HAS its pavements, and its candelabras on them: the Rue de Rennes and most of the big avenues
       * had no lamps at all (owner, 2026-11-26, the street lamps). Its furniture is placed as if the pavement were
       * SEPARATE_WALK wide, which puts the lamps a metre and a bit behind the kerb.
       */
      const separate = !!this.region.furniture.boulevardLamps && e.walk > 0.5 && e.walk < 0.7 && e.width >= 7
      if (e.walk < 1.2 && !separate) continue
      const walk = separate ? SEPARATE_WALK : e.walk
      const pts = unpackPoints(e.points)
      // a famous street's own lamps (render/lamp-rules.ts) take the lamp slots, at their own pitch and setback
      const rule = this.lampRuleFor(e, pts)
      const off = rule?.inset !== undefined ? e.width / 2 + rule.inset : rule?.at === 'kerb' ? e.width / 2 + 0.45 : e.width / 2 + walk * 0.55
      const market = this.region.pointFurniture.american && e.name === 'Market Street'
      // (SF: the poled streets light from their poles, below; the others stand a concrete or steel light at the kerb)
      const sfLights = !!this.region.furniture.clutter
      const poled = sfLights && onSurface(e) && streetHasPoles(e, lengthOf(pts)) && !rule?.noPoles
      const sfLight = e.width >= SF_ARTERIAL_WIDTH ? sfSteelLight : sfConcreteLight
      let acc = 8 + (e.id % 11)
      let n = 0
      for (let i = 1; i < pts.length; i++) {
        const dx = pts[i].x - pts[i - 1].x
        const dz = pts[i].z - pts[i - 1].z
        const seg = Math.hypot(dx, dz)
        while (acc < seg) {
          const t = acc / seg
          const side = n % 2 === 0 ? 1 : -1
          let px = pts[i - 1].x + dx * t + (-dz / seg) * off * side
          let pz = pts[i - 1].z + dz * t + (dx / seg) * off * side
          const heading = Math.atan2(dx, dz) + (side > 0 ? Math.PI : 0)
          // (a lamp beside a traffic island stands on it, as the signal posts do)
          const isle = islandSpot(px, pz)
          if (isle) { px = isle.x; pz = isle.z }
          if (!isle && (skippedIf(kerbside.whyNoFurniture(px, pz, market ? 7 : 4), px, pz, rule ? rule.label : 'lamp/bench') || (!rule && insideTwin(e, pts, px, pz)))) { acc += rule ? rule.pitch : market ? 15 : 22 + ((e.id + n) % 9); n++; continue }
          // what stands on the pavement is regional: Paris hangs its lamps on the buildings
          // a bench only where the pavement has room to sit on it, and not at every other lamp post
          // (Paris sits more often: a Davioud bench one slot in ten, render/paris/furniture.ts)
          const parisSeats = this.region.roadPaint === 'paris'
          if ((e.id + n) % (parisSeats ? 10 : 14) === 0 && walk >= 2.5) {
            /*
             * Along the kerb, not across the pavement (owner, 2026-10-06: "benches on the street are almost always
             * parallel to the street … all of ours are [perpendicular]"), facing the road, in the slot a lamp post
             * would take (the building side has the racks and bins). `heading` turns a model's +z ALONG the street; a
             * bench is long in x and faces +z, so it takes the normal towards the road.
             */
            if (this.region.furniture.benches && !nearStairMouth(px, pz)) placeModel(furniture, parisSeats ? parisBench : bench, px, 0.15, pz, Math.atan2(dz * side, -dx * side))
          } else if (rule && (this.region.furniture.lampPosts || this.region.furniture.boulevardLamps) && !nearStairMouth(px, pz)) {
            placeModel(furniture, rule.model, px, 0.15, pz, heading)
            // (the opposite one too, if that side's spot is clear)
            const ox = pts[i - 1].x + dx * t + (dz / seg) * off * side, oz = pts[i - 1].z + dz * t - (dx / seg) * off * side
            if (rule.paired && !skippedIf(kerbside.whyNoFurniture(ox, oz), ox, oz, rule.label)) placeModel(furniture, rule.model, ox, 0.15, oz, heading + Math.PI)
          } else if (this.region.furniture.lampPosts && !nearStairMouth(px, pz)) {
            if (market) placeModel(furniture, pathOfGold, px, 0.15, pz, heading)
            else if (!sfLights) placeModel(furniture, lampPost, px, 0.15, pz, heading)
            else if (!poled) {
              // at the kerb, its arm out over the road (local −x)
              const kx = pts[i - 1].x + dx * t + (-dz / seg) * (e.width / 2 + 0.45) * side
              const kz = pts[i - 1].z + dz * t + (dx / seg) * (e.width / 2 + 0.45) * side
              placeModel(furniture, sfLight, kx, 0.15, kz, heading)
            }
          } else if (this.region.furniture.boulevardLamps && walk >= 1.8 && !nearStairMouth(px, pz)) {
            // Paris: the dark lanterns on their posts along every street with the pavement for them, staggered side to side
            // every 22–31 m (owner, 2026-10-30: "we also don't have any lampposts in paris. They are a key part of the
            // city's look" — they had stood on the boulevards only, every other slot; the narrow rues keep their wall lamps)
            // (the avenue's two-armed candelabra on the wide streets, the single lantern elsewhere; one pattern per street)
            placeModel(furniture, e.width >= 10 && walk >= 3.5 && e.id % 2 === 0 ? parisLampConsole : (e.id + n) % TAPED.every === 1 ? parisLampTaped : parisLamp, px, 0.15, pz, heading)
          }
          const pitch = rule ? rule.pitch : market ? 15 : 22 + ((e.id + n) % 9)
          /*
           * PARIS'S PAVEMENT between the lamps (owner, 2026-11-03: "put some cycles into Paris street furniture… make it more
           * paris-y"): halfway to the next slot, on the lamps' own line (mid-pavement, clear of the kerb's bollards), a horodateur
           * where the street has a parking lane, a sucette where the pavement is wide enough to pass one, a jardinière on the
           * widest; nothing in about half the slots.
           */
          if (this.region.furniture.boulevardLamps && acc + pitch / 2 < seg) {
            const tm = (acc + pitch / 2) / seg
            const mx = pts[i - 1].x + dx * tm + (-dz / seg) * off * side
            const mz = pts[i - 1].z + dz * tm + (dx / seg) * off * side
            const h = ((Math.imul((e.id * 31 + n) ^ 0x9e3779b9, 0x85ebca6b) >>> 0) % 1000) / 1000
            const model = h < 0.3 && e.width >= 5 && walk >= 1.8 ? horodateur
              : h < 0.42 && walk >= 2.8 ? (o: MeshBuilder) => sucette(o, e.id * 7 + n)
              : h < 0.54 && walk >= 3.2 ? (o: MeshBuilder) => jardiniere(o, e.id * 13 + n)
              : null
            if (model && !skippedIf(kerbside.whyNoFurniture(mx, mz, 4), mx, mz, 'paris pavement') && !insideTwin(e, pts, mx, mz) && !nearStairMouth(mx, mz)) {
              placeModel(furniture, model, mx, 0.15, mz, heading)
            }
          }
          acc += pitch
          n++
        }
        acc -= seg
      }
    }
    /*
     * PARIS'S TREE PITS (owner, 2026-11-03: "plants on sidewalks"): the cast-iron grate round every street tree that stands
     * on a pavement, and the corset of bars round a third of them, as round the young ones. The bake's street trees are in
     * the tile's plantings as they stand (only the park scatter is thickened at render time, render/infill.ts).
     */
    if (this.region.pointFurniture.parisStreet && !this.off.has('furniture')) {
      const pl = this.plantingsIn.get(k) ?? []
      for (let i = 0; i + 4 < pl.length; i += 5) {
        if (pl[i + 4]) continue
        const x = pl[i], z = pl[i + 1]
        if (!kerbside.onPavement(x, z)) continue
        const h = ((Math.imul(Math.round(x * 7 + z * 13) ^ 0x9e3779b9, 0x85ebca6b) >>> 0) % 1000) / 1000
        placeModel(furniture, treePit(h < 0.33), x, 0.15, z, this.streetBearing(x, z))
      }
    }
    /*
     * THE SQUARES' BENCHES (render/paris/square-benches.ts): OSM's where it maps them, a pattern where it maps few, and
     * only on the squares OSM gives reason to think have any; none in a road, a building, a hole or on a tree.
     */
    if (this.region.pointFurniture.parisStreet && !this.off.has('furniture') && this.pkg.origin) {
      const houses = (this.buildingsIn.get(k) ?? []).map((b) => unpackPoints(b.ring))
      const trees = this.plantingsIn.get(k) ?? []
      const onTree = (x: number, z: number): boolean => {
        for (let i = 0; i + 4 < trees.length; i += 5) if (Math.abs(trees[i] - x) < 1.6 && Math.abs(trees[i + 1] - z) < 1.6) return true
        return false
      }
      const paved = areasHere.filter((a) => a.kind === 'paved')
      const holes = paved.flatMap((a) => (a.holes ?? []).map((hl) => unpackPoints(hl)))
      squareBenches(paved.map((a) => ({ ring: unpackPoints(a.ring) })), this.pkg.origin,
        (x, z) => !kerbside.inside(x, z, 1) && !houses.some((r) => insideRing(r, x, z)) && !holes.some((r) => insideRing(r, x, z)) && !onTree(x, z),
        (model, x, z, heading) => placeModel(furniture, model, x, 0.15, z, heading))
    }
    /*
     * Fire hydrants, where the region has them (North America): one every sixty metres of pavement wide
     * enough for one, 0.3 m in from the kerb. Small, red, and nowhere in Europe — a cheap, strong signal.
     */
    if (this.region.hydrants) {
      // (not in the road: a street mapped as two parallel ways has one way's kerb in the other's lanes, and a
      // hydrant near a junction was in the cross street — BUGS.md #45)
      const roads = new Carriageways(kerbEdges)
      // the paint, by the hydrant's own position in the street: the same every time the tile is built
      const paint = this.region.hydrantPaint
      const body = paint ? hexRgb(paint.body) : undefined
      const tops = paint?.tops.map(([c, w]) => [hexRgb(c), w] as const) ?? []
      const weight = tops.reduce((t, [, w]) => t + w, 0)
      const paintHydrant = (k: number) => (b: MeshBuilder): void => {
        if (!body) { hydrant(b); return }
        let r = ((Math.imul(k ^ 0x9e3779b9, 0x85ebca6b) >>> 0) / 4294967296) * weight
        let top = tops[0]?.[0] ?? body
        for (const [c, w] of tops) { if (r < w) { top = c; break } r -= w }
        hydrant(b, body, top)
      }
      for (const e of groundEdges) {
        if (e.foot || e.walk < 1.5) continue
        const pts = unpackPoints(e.points)
        const off = e.width / 2 + 0.3
        let total = 0
        for (let i = 1; i < pts.length; i++) total += Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z)
        let acc = 20 + (e.id % 23)
        let run = 0
        let n = 0
        for (let i = 1; i < pts.length; i++) {
          const dx = pts[i].x - pts[i - 1].x
          const dz = pts[i].z - pts[i - 1].z
          const seg = Math.hypot(dx, dz)
          while (acc < seg) {
            if (run + acc > total - 12) break
            const t = acc / seg
            const side = (e.id + n) % 2 === 0 ? 1 : -1
            const hx = pts[i - 1].x + dx * t + (-dz / seg) * off * side
            const hz = pts[i - 1].z + dz * t + (dx / seg) * off * side
            if (!(skippedIf(roads.whyNoFurniture(hx, hz), hx, hz, 'hydrant'))) placeModel(furniture, paintHydrant(e.id * 7 + n), hx, 0.15, hz, Math.atan2(dx, dz))
            acc += 60
            n++
          }
          acc -= seg
          run += seg
        }
      }
    }

    /*
     * THE FIRE ALARM BOXES OSM HAS NOT MAPPED (owner, 2026-10-27: the corner fill). San Francisco has a box at ~2,000
     * corners and OSM maps 188 of them (the bake's `callbox`, drawn with the point furniture): so a share of the street
     * junctions (Region `pointFurniture.callBoxFill`) get one too, on a corner of one of their streets, just past the
     * kerb's curve, facing the road. Chosen by the junction's own position, so the same corners every time; none within
     * 60 m of a mapped box, none in a park, none at a junction of fewer than three streets.
     */
    const fill = this.region.pointFurniture.callBox ? this.region.pointFurniture.callBoxFill ?? 0 : 0
    if (fill > 0) {
      const boxModel = this.region.pointFurniture.callBox === 'nyc' ? nycFireAlarmBox : sfFireAlarmBox
      const roads = new Carriageways(kerbEdges)
      const mapped: { x: number; z: number }[] = []
      for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
        for (const f of this.pointsIn.get(key(ktx + dx, ktz + dz)) ?? []) if (f.kind === 'callbox') mapped.push(f)
      }
      const hash = (a: number, b: number): number => ((Math.imul(a ^ Math.imul(b, 0x27d4eb2d), 0x9e3779b1) >>> 0) % 10000) / 10000
      const pick = (j: Junction): number | null => {
        if (j.park || j.arms.filter((a) => !a.foot && !a.raised).length < 3) return null
        const h = hash(Math.round(j.at.x), Math.round(j.at.z))
        return h < fill ? h : null
      }
      // (and one box to a crossing: a street mapped as two ways meets its cross street at two junctions 15–25 m apart, and
      //  both were picked. Of picked junctions within 50 m of each other, the lowest hash keeps the box)
      const picked: { x: number; z: number; h: number }[] = []
      for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
        for (const id of this.nodesIn.get(key(ktx + dx, ktz + dz)) ?? []) {
          const j = this.nodes.get(id)!
          const h = pick(j)
          if (h !== null) picked.push({ x: j.at.x, z: j.at.z, h })
        }
      }
      for (const id of this.nodesIn.get(k) ?? []) {
        const j = this.nodes.get(id)!
        const h = pick(j)
        if (h === null) continue
        if (picked.some((q) => q.h < h && Math.hypot(q.x - j.at.x, q.z - j.at.z) < 50)) continue
        if (mapped.some((m) => Math.hypot(m.x - j.at.x, m.z - j.at.z) < 60)) continue
        const streets = j.arms.filter((a) => !a.foot && !a.raised).sort((a, b) => (a.edgeId ?? 0) - (b.edgeId ?? 0))
        const hx = Math.round(j.at.x), hz = Math.round(j.at.z)
        // which street and which side of it, by the same hash: the first that has a pavement to stand on
        const h2 = hash(hz + 7, hx - 3)
        for (let t = 0; t < streets.length * 2; t++) {
          const arm = streets[(Math.floor(h2 * streets.length * 2) + t) % streets.length]
          const side = (Math.floor(h2 * 1000) + t) % 2 ? 1 : -1
          const e = kerbEdges.find((q) => q.id === arm.edgeId)
          if (!e || e.foot || e.walk < 1.5) continue
          const s = j.radius + 2.5
          const off = arm.half + 0.45
          const px = j.at.x + arm.ux * s - arm.uz * off * side
          const pz = j.at.z + arm.uz * s + arm.ux * off * side
          if (roads.whyNoFurniture(px, pz) !== null || insideTwin(e, unpackPoints(e.points), px, pz) || nearStairMouth(px, pz)) continue
          // facing the road: the model's +z toward the street's centre line
          placeModel(furniture, boxModel, px, 0.15, pz, Math.atan2(arm.uz * side, -arm.ux * side))
          if (CALLBOX_FILL.length < 500) CALLBOX_FILL.push([Math.round(px * 10) / 10, Math.round(pz * 10) / 10])
          break
        }
      }
    }

    /*
     * The busy American pavement (region `furniture.clutter`; user, 2026-09-22: "there is SO MUCH street furniture…
     * some places the sidewalk is quite cluttered with benches, newspaper boxes, ads, utility poles, and trees").
     * Near each corner of a main street a bank of newspaper racks or a green can; parking meters down the kerbs of
     * the commercial streets; wooden utility poles and their wires down the residential ones; and on a brick
     * street (Market) the chain kerb and the bannered standards. Nothing where it would stand in a road.
     */
    /*
     * LANTERN STRINGS across a street (Region `lanternStreets`: Grant Avenue in Chinatown): a wire from wall to wall at
     * about seven metres, sagging a little, every nine metres, with red paper lanterns hung along it.
     */
    yield 'lanterns'
    for (const ls of this.lanternStretches) {
      yield
      const dx = ls.b.x - ls.a.x, dz = ls.b.z - ls.a.z, LL = Math.hypot(dx, dz) || 1
      for (const e of groundEdges) {
        if (e.foot || e.name !== ls.street) continue
        const pts = unpackPoints(e.points)
        let acc = 0
        for (let i = 1; i < pts.length; i++) {
          const p0 = pts[i - 1], p1 = pts[i]
          const L = Math.hypot(p1.x - p0.x, p1.z - p0.z)
          if (L < 0.1) continue
          const ux = (p1.x - p0.x) / L, uz = (p1.z - p0.z) / L
          for (let s = (9 - (acc % 9)) % 9; s < L; s += 9) {
            const x = p0.x + ux * s, z = p0.z + uz * s
            const t = ((x - ls.a.x) * dx + (z - ls.a.z) * dz) / (LL * LL)
            const off = Math.abs((x - ls.a.x) * dz - (z - ls.a.z) * dx) / LL
            if (t < 0 || t > 1 || off > 40) continue
            const half = e.width / 2 + e.walk
            const nx = -uz, nz = ux
            const y = 7   // (over the ground: the furniture mesh is draped)
            strut(furniture, [x - nx * half, y, z - nz * half], [x + nx * half, y, z + nz * half], 0.02, 0.02, [0.1, 0.1, 0.1], 0, false)
            const n = Math.max(3, Math.round((half * 2) / 1.6))
            for (let k = 1; k < n; k++) {
              const f = k / n - 0.5, sag = 0.5 * (1 - 4 * f * f)
              const lx = x + nx * f * half * 2, lz = z + nz * f * half * 2
              // a paper lantern's belly: narrow, full, narrow
              prism(furniture, lx, lz, y - sag - 0.78, y - sag - 0.66, 0.13, 10, ls.colour, 0, 0.23)
              prism(furniture, lx, lz, y - sag - 0.66, y - sag - 0.46, 0.23, 10, ls.colour, 0, 0.23)
              prism(furniture, lx, lz, y - sag - 0.46, y - sag - 0.35, 0.23, 10, ls.colour, 0, 0.13)
              prism(furniture, lx, lz, y - sag - 0.35, y - sag - 0.3, 0.12, 8, [0.85, 0.7, 0.2], 0, 0.12)
            }
          }
          acc += L
        }
      }
    }

    if (this.region.furniture.clutter) {
      const carriage = new Carriageways(kerbEdges)
      const brickNames = this.region.brickStreets?.names ?? []
      const hash = (a: number, b: number): number => ((Math.imul(a ^ Math.imul(b, 0x27d4eb2d), 0x9e3779b1) >>> 0) % 1000) / 1000
      for (const e of groundEdges) {
        if (e.foot || e.walk < 1.2 || !onSurface(e)) continue
        const pts = unpackPoints(e.points)
        let total = 0
        for (let i = 1; i < pts.length; i++) total += Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z)
        const at = (s: number): { x: number; z: number; tx: number; tz: number } => {
          let acc = 0
          for (let i = 1; i < pts.length; i++) {
            const dx = pts[i].x - pts[i - 1].x
            const dz = pts[i].z - pts[i - 1].z
            const L = Math.hypot(dx, dz)
            if (acc + L >= s || i === pts.length - 1) {
              const t = L > 0 ? Math.min(1, (s - acc) / L) : 0
              return { x: pts[i - 1].x + dx * t, z: pts[i - 1].z + dz * t, tx: dx / (L || 1), tz: dz / (L || 1) }
            }
            acc += L
          }
          return { x: pts[0].x, z: pts[0].z, tx: 1, tz: 0 }
        }
        const put = (s: number, side: number, off: number, model: (o: MeshBuilder) => void, turn = 0): { x: number; z: number } | null => {
          const p = at(s)
          const x = p.x - p.tz * off * side
          const z = p.z + p.tx * off * side
          // (not in a road, nor in the median of one mapped as two ways: Carriageways.noFurniture)
          if (skippedIf(carriage.whyNoFurniture(x, z), x, z, 'clutter') || insideTwin(e, pts, x, z)) return null
          placeModel(furniture, model, x, 0.15, z, Math.atan2(p.tx, p.tz) + (side > 0 ? Math.PI : 0) + turn)
          return { x, z }
        }
        const main = MAIN_STREETS.has(e.kind ?? '')
        const brick = brickNames.includes(e.name ?? '')
        // the corners: 9 m back from each end, a bank of racks or a can
        if (main && total > 30 && e.walk >= 1.8) {
          for (const [end, s] of [[0, 9], [1, total - 9]] as const) {
            const h = hash(e.id, end + 7)
            const side = h < 0.5 ? 1 : -1
            if (h < 0.35 || (h > 0.5 && h < 0.8)) put(s, side, e.width / 2 + e.walk - 0.45, (o) => newsRacks(o, e.id * 3 + end), Math.PI / 2)
            else put(s + 2, -side, e.width / 2 + 0.55, sfTrashCan)
          }
        }
        // parking meters down the commercial kerbs (not Market, where nobody parks) — and only COMMERCIAL ones: a street
        // lined with shops and places to eat, at least three within 20 m of it and one per 40 m of its length (owner,
        // 2026-10-03: "WAY too many parking meters … most of the city has no parking meters"; every main street had them)
        const shopsAlong = (): number => {
          const [tx0, tz0] = tileOf(pts[0].x, pts[0].z)
          let n = 0
          for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
            for (const q of this.shopsIn.get(key(tx0 + dx, tz0 + dz)) ?? []) {
              for (let i = 1; i < pts.length; i++) {
                const a = pts[i - 1], b = pts[i]
                const vx = b.x - a.x, vz = b.z - a.z, L2 = vx * vx + vz * vz || 1
                const t = Math.max(0, Math.min(1, ((q.x - a.x) * vx + (q.z - a.z) * vz) / L2))
                if (Math.hypot(a.x + vx * t - q.x, a.z + vz * t - q.z) < 20) { n++; break }
              }
            }
          }
          return n
        }
        if (main && !brick && total > 30 && shopsAlong() >= Math.max(3, total / 40)) {
          for (const side of [-1, 1]) {
            if (hash(e.id, side + 3) < 0.35) continue
            for (let s = 12; s < total - 12; s += 6.5) put(s, side, e.width / 2 + 0.35, parkingMeter)
          }
        }
        // utility poles and their wires down a residential street, one side
        if (streetHasPoles(e, total) && !this.lampRuleFor(e, pts)?.noPoles) {
          const side = hash(e.id, 12) < 0.5 ? 1 : -1
          let last: { x: number; z: number } | null = null
          for (let s = 10; s < total - 6; s += 34) {
            // (the crossarm ACROSS the street — the model's local x — with the wires running along it from arm to arm;
            //  a quarter turn here laid every arm along the kerb, owner 2026-10-17: "our electrical poles are oriented the
            //  wrong way - parallel to the street instead of perpendicular")
            // (and the street's light on it: a cobra head on its arm out over the road, local −x, below the wires)
            const here = put(s, side, e.width / 2 + 0.4, (o) => { utilityPole(o, e.id + Math.round(s)); cobraHeadArm(o) })
            const sink = here && LAMP_SINK.get(furniture)
            if (sink) {
              const p = at(s)
              const reach = -COBRA_ON_POLE_LIGHT[0]
              sink.push({ x: here.x + p.tz * reach * side, z: here.z - p.tx * reach * side, h: 0.15 + COBRA_ON_POLE_LIGHT[1] })
            }
            if (here && last) {
              const ga = this.terrain.heightAt(last.x, last.z)
              const gb = this.terrain.heightAt(here.x, here.z)
              const span = Math.hypot(here.x - last.x, here.z - last.z) || 1
              const ox = -(here.z - last.z) / span, oz = (here.x - last.x) / span
              for (const k of [-1.05, 0.4, 1.05]) {
                // the wires along the street, one per insulator, sagging 0.35 m between poles
                const a3: [number, number, number] = [last.x + ox * k, ga + 10.4 + 0.15, last.z + oz * k]
                const b3: [number, number, number] = [here.x + ox * k, gb + 10.4 + 0.15, here.z + oz * k]
                const seg = 4
                for (let q = 0; q < seg; q++) {
                  const u0 = q / seg
                  const u1 = (q + 1) / seg
                  const P = (u: number): [number, number, number] => [a3[0] + (b3[0] - a3[0]) * u, a3[1] + (b3[1] - a3[1]) * u - 0.35 * Math.sin(Math.PI * u), a3[2] + (b3[2] - a3[2]) * u]
                  strut(furniture, P(u0), P(u1), 0.012, 0.012, [0.08, 0.08, 0.08], FIXED, false)
                }
              }
            }
            last = here ?? last
          }
        }
        // Market: the chain kerb, and a bannered standard every 40 m each side
        if (brick && total > 20) {
          for (const side of [-1, 1]) {
            let prev: { x: number; z: number } | null = null
            for (let s = 10; s < total - 10; s += 2.6) {
              const here = put(s, side, e.width / 2 + 0.3, chainBollard)
              if (here && prev) {
                const g0 = this.terrain.heightAt(prev.x, prev.z) + 0.15
                const g1 = this.terrain.heightAt(here.x, here.z) + 0.15
                const mid: [number, number, number] = [(prev.x + here.x) / 2, (g0 + g1) / 2 + 0.55, (prev.z + here.z) / 2]
                strut(furniture, [prev.x, g0 + 0.72, prev.z], mid, 0.015, 0.015, [0.1, 0.1, 0.1], FIXED, false)
                strut(furniture, mid, [here.x, g1 + 0.72, here.z], 0.015, 0.015, [0.1, 0.1, 0.1], FIXED, false)
              }
              prev = here
            }
            for (let s = 20; s < total - 10; s += 40) put(s + (side > 0 ? 0 : 20), side, e.width / 2 + 0.8, (o) => streetBanners(o, e.id + Math.round(s)), Math.PI / 2)
          }
        }
      }
    }

    /*
     * THE TOURIST STRIP (Region `touristStrips`, Fisherman's Wharf; owner 2026-10-17: "a LOT of street furniture… in some
     * parts it is impossible to walk in a straight line on the sidewalk"; "bike racks everywhere"). Down both sides of
     * every street with a real pavement inside the strip, about every 5 m, staggered: on the kerb line bike racks (most
     * often), triple bins with their posters, poster boards, the map kiosks and planters; on a wide pavement, by the
     * shopfronts, tables and parasols. Clear of the junctions' last 7 m, never in a road or a median.
     */
    if (this.touristRings.length) {
      const strip = new Carriageways(kerbEdges)
      const inside = (x: number, z: number): boolean => this.touristRings.some((r) => {
        let k = false
        for (let i = 0, j = r.length - 1; i < r.length; j = i++) if ((r[i].z > z) !== (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) k = !k
        return k
      })
      const hash = (a: number, b: number): number => ((Math.imul(a ^ Math.imul(b, 0x27d4eb2d), 0x9e3779b1) >>> 0) % 1000) / 1000
      // (nothing in a building: where a frontage stands out over the pavement a café table ran into its wall — owner,
      //  2026-10-17, Zea Gallery; tested with a 0.9 m margin all round)
      const [ktx, ktz] = k.split(',').map(Number)
      const near9: number[][] = []
      for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) for (const b of this.buildingsIn.get(key(ktx + dx, ktz + dz)) ?? []) near9.push(b.ring)
      const walled = (x: number, z: number): boolean => near9.some((r) =>
        [[0, 0], [0.9, 0], [-0.9, 0], [0, 0.9], [0, -0.9]].some(([ox, oz]) => pointInFlatRing(r, x + ox, z + oz)))
      for (const e of groundEdges) {
        if (e.foot || e.walk < 1.8 || !onSurface(e)) continue
        const pts = unpackPoints(e.points)
        const total = lengthOf(pts)
        if (total < 12) continue
        let acc = 0, n = 0
        for (let i = 1; i < pts.length; i++) {
          const dx = pts[i].x - pts[i - 1].x, dz = pts[i].z - pts[i - 1].z, seg = Math.hypot(dx, dz)
          if (seg < 0.1) continue
          const ux = dx / seg, uz = dz / seg
          for (let s = (3.5 - (acc % 3.5)) % 3.5; s < seg; s += 3.5, n++) {
            const along = acc + s
            if (along < 5 || along > total - 5) continue
            const cx = pts[i - 1].x + ux * s, cz = pts[i - 1].z + uz * s
            if (!inside(cx, cz)) continue
            for (const side of [-1, 1]) {
              // the kerb line every slot but a few, and on a wide pavement the shop side too, staggered against it
              const lines: boolean[] = [false]
              if (e.walk >= 3 && (n + (side > 0 ? 1 : 0)) % 2 === 0) lines.push(true)
              for (const shopSide of lines) {
                const h = hash(e.id * 31 + n, side + 5 + (shopSide ? 17 : 0))
                if (h < 0.12) continue
                const off = shopSide ? e.width / 2 + e.walk - 0.9 : e.width / 2 + 0.7
                const x = cx - uz * off * side, z = cz + ux * off * side
                if (strip.whyNoFurniture(x, z) || walled(x, z)) continue
                const rot = Math.atan2(ux, uz) + (side > 0 ? Math.PI : 0) + Math.PI / 2
                const seed = e.id * 7 + n * 13 + (side > 0 ? 1 : 0) + (shopSide ? 5 : 0)
                let model: (o: MeshBuilder) => void
                if (shopSide) model = h < 0.75 ? (o) => cafeSet(o, seed) : (o) => planterBox(o, seed)
                else model = h < 0.55 ? (o) => bikeRack(o, seed) : h < 0.7 ? (o) => tripleBin(o, seed) : h < 0.82 ? (o) => posterBoard(o, seed) : h < 0.9 ? mapKiosk : (o) => planterBox(o, seed)
                placeModel(furniture, model, x, 0.15, z, rot)
              }
            }
          }
          acc += seg
        }
      }
    }

    /*
     * Bollards along the kerb, where the region has them (Paris). Kept clear of the last few metres before each
     * junction, which is where the crossings and the corners are. A narrow pavement has them all the way along; a
     * wider one (to `BROAD_PAVEMENT`) at its corners and in runs along a stretch in three (owner, 2026-10-29: "we are
     * missing the characteristic french bollards on the sidewalk" — "well there are some, but paris has them very
     * commonly"): where a car could get up onto it, which on a street of shops is most of the way.
     */
    const bol = this.region.furniture.bollards
    if (bol) {
      const post = bollard(hexRgb(bol.colour), bol.height)
      const BROAD_PAVEMENT = 7
      const CORNER_RUN = 9
      const STRETCH = 28
      // clear of the point furniture — a bus shelter's length, a kiosk, a column (their mapped points, before any
      // of them is moved to the kerb)
      const clear = (x: number, z: number): boolean => {
        const tx = Math.floor(x / TILE), tz = Math.floor(z / TILE)
        for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
          for (const f of this.pointsIn.get(key(tx + dx, tz + dz)) ?? []) {
            if (Math.hypot(f.x - x, f.z - z) < (f.kind === 'busstop' ? 5 : 1.4)) return false
          }
        }
        return true
      }
      /*
       * …but not on a DIVIDED street (owner, 2026-10-30, the Boulevard de Port-Royal, 48.838123, 2.343070: "FIVE rows of bollards on
       * colored paveement. reality is there are no bollards, it's a complicated divided street with a sidewalk and bike path"). OSM
       * maps it as a carriageway with a service road and a living street down its sides, all under the one name, each of which took a
       * kerb and a row on either hand. A way with a way of the same name and another class running along it, within a contre-allée's
       * reach, has none; and no post stands in the strip between two carriageways, whatever they are called.
       */
      const MEDIAN_REACH = 8
      const CONTRE_ALLEE = 18
      const strip = new Carriageways(kerbEdges)
      const contreAllee = (e: (typeof groundEdges)[number]): boolean => {
        if (!e.name) return false
        const p = unpackPoints(e.points)
        const i = p.length >> 1
        const a = p[i - 1], b = p[i]
        const L = Math.hypot(b.x - a.x, b.z - a.z) || 1
        const mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2
        return aroundEdges.some((o) => {
          if (o.id === e.id || o.foot || o.name !== e.name || o.kind === e.kind || o.tunnel) return false
          const q = unpackPoints(o.points)
          for (let j = 1; j < q.length; j++) {
            const dx = q[j].x - q[j - 1].x, dz = q[j].z - q[j - 1].z, l2 = dx * dx + dz * dz
            if (l2 < 1e-4) continue
            const t = ((mx - q[j - 1].x) * dx + (mz - q[j - 1].z) * dz) / l2
            if (t < 0 || t > 1) continue
            if (Math.hypot(mx - q[j - 1].x - dx * t, mz - q[j - 1].z - dz * t) < CONTRE_ALLEE
              && Math.abs(((b.x - a.x) * dx + (b.z - a.z) * dz) / (L * Math.sqrt(l2))) > 0.9) return true
          }
          return false
        })
      }
      for (const e of groundEdges) {
        if (e.foot || e.walk < 0.5 || e.walk > BROAD_PAVEMENT || contreAllee(e)) continue
        const narrow = e.walk <= bol.maxPavement
        const pts = unpackPoints(e.points)
        const total = lengthOf(pts)
        const off = e.width / 2 + 0.28
        // on a broad pavement: by the corners, and a run in some stretches (each side its own pick)
        const wanted = (s: number, side: number): boolean => {
          if (narrow || s < 7 + CORNER_RUN || s > total - 7 - CORNER_RUN) return true
          const k = Math.floor(s / STRETCH)
          if (s - k * STRETCH > STRETCH * 0.55) return false
          return (Math.imul(e.id * 31 + k * 2 + (side > 0 ? 1 : 0), 2654435761) >>> 0) % 3 === 0
        }
        let travelled = 0
        let acc = 7
        for (let i = 1; i < pts.length; i++) {
          const dx = pts[i].x - pts[i - 1].x
          const dz = pts[i].z - pts[i - 1].z
          const seg = Math.hypot(dx, dz)
          while (acc < seg) {
            if (travelled + acc > total - 7) break
            const t = acc / seg
            for (const side of [-1, 1]) {
              if (!wanted(travelled + acc, side)) continue
              const px = pts[i - 1].x + dx * t + (-dz / seg) * off * side
              const pz = pts[i - 1].z + dz * t + (dx / seg) * off * side
              if (!clear(px, pz) || strip.whyNoFurniture(px, pz, MEDIAN_REACH) !== null) continue
              placeModel(furniture, post, px, 0.15, pz, 0)
            }
            acc += bol.spacing
          }
          acc -= seg
          travelled += seg
        }
      }
    }

    /*
     * PARIS'S PARK RAILINGS (PackedWall.railing; owner, 2026-10-30: "parks are often surrounded by tall fences or even
     * walls"): tall black bars with gilded tips on a stone plinth, or a plain stone wall, along what the bake kept — with a
     * gap wherever a way passes through (a gate, a path), so nothing is ridden through iron.
     */
    {
      const list = this.railingsOf(k)
      if (list.length) {
        const ways = aroundEdges.map((e) => unpackPoints(e.points))
        // (a way that CROSSES this piece of fence, not one running beside it: a railing's pavement runs right along it)
        const side = (ax: number, az: number, bx: number, bz: number, x: number, z: number): number => (bx - ax) * (z - az) - (bz - az) * (x - ax)
        const crossed = (x0: number, z0: number, x1: number, z1: number): boolean => ways.some((w) => {
          for (let i = 1; i < w.length; i++) {
            const a = w[i - 1], b = w[i]
            if (Math.max(a.x, b.x) < Math.min(x0, x1) || Math.min(a.x, b.x) > Math.max(x0, x1) || Math.max(a.z, b.z) < Math.min(z0, z1) || Math.min(a.z, b.z) > Math.max(z0, z1)) continue
            if (side(x0, z0, x1, z1, a.x, a.z) * side(x0, z0, x1, z1, b.x, b.z) <= 0 && side(a.x, a.z, b.x, b.z, x0, z0) * side(a.x, a.z, b.x, b.z, x1, z1) <= 0) return true
          }
          return false
        })
        const iron: [number, number, number] = [0.07, 0.08, 0.09]
        const gilt: [number, number, number] = [0.78, 0.62, 0.26]
        const stone: [number, number, number] = [0.7, 0.67, 0.6]
        const terrain = this.terrain
        for (const { pts, wall, retaining } of list) {
          for (let i = 1; i < pts.length; i++) {
            const a = pts[i - 1], b = pts[i]
            const L = Math.hypot(b.x - a.x, b.z - a.z)
            if (L < 0.2) continue
            const ux = (b.x - a.x) / L, uz = (b.z - a.z) / L
            const heading = Math.atan2(ux, uz)
            // in pieces of up to 3 m, so a piece follows the ground and a gap is a piece left out
            const n = Math.max(1, Math.ceil(L / 3)), step = L / n
            for (let p = 0; p < n; p++) {
              const mx = a.x + ux * step * (p + 0.5), mz = a.z + uz * step * (p + 0.5)
              if (crossed(a.x + ux * step * p, a.z + uz * step * p, a.x + ux * step * (p + 1), a.z + uz * step * (p + 1))) continue
              if (retaining === undefined && this.railGapAt?.(mx, mz)) continue
              /*
               * A RETAINING WALL (bake: every Paris `barrier=retaining_wall`): a buff rubble face from below the low ground up to a
               * parapet over the high, measured across the wall at this piece, and a coping — or, where the terrain shows no such
               * drop, the wall's tagged height over the low side. Rigid on its anchor, so its top stays level.
               */
              if (retaining !== undefined) {
                // (not where the bake already stands a quay wall: along the Seine OSM's retaining walls ARE the quay walls, and this second
                //  wall, drawn as furniture in the buildings' group after the depth clear, painted its buried face over the quai paths —
                //  owner, 2026-12-10, Quai François-Mitterrand 48.858943,2.339622 and Pont Royal 48.860599,2.330737)
                if (RETAIN_QUAY_SKIP > 0 && this.nearQuayWall(mx, mz, RETAIN_QUAY_SKIP)) continue
                const nx = -uz, nz = ux, g0 = terrain.heightAt(mx, mz)
                const ga = terrain.heightAt(mx + nx * RETAIN_PROBE, mz + nz * RETAIN_PROBE), gb = terrain.heightAt(mx - nx * RETAIN_PROBE, mz - nz * RETAIN_PROBE)
                const lo = Math.min(ga, gb), drop = Math.abs(ga - gb)
                const top = (retaining > 0 && drop < retaining * 0.5 ? lo + retaining : Math.max(ga, gb) + RETAIN_PARAPET) - g0
                const bot = lo - g0 - 0.4
                if (top - bot < 0.8) continue
                placeModel(furniture, (o) => {
                  box(o, 0, (top + bot) / 2, 0, RETAIN_HALF, (top - bot) / 2, step / 2 + 0.02, RETAIN_RUBBLE, surfaceTag('ashlar'))
                  box(o, 0, top + 0.06, 0, RETAIN_HALF + 0.06, 0.06, step / 2 + 0.03, RETAIN_COPING, surfaceTag('ashlar'))
                }, mx, 0, mz, heading)
                continue
              }
              placeModel(furniture, (o) => {
                if (wall) { box(o, 0, 1.3, 0, 0.18, 1.3, step / 2 + 0.02, stone, 0); box(o, 0, 2.65, 0, 0.24, 0.06, step / 2 + 0.02, [0.63, 0.6, 0.54], 0); return }
                box(o, 0, 0.25, 0, 0.16, 0.25, step / 2 + 0.02, stone, 0)                   // the plinth
                box(o, 0, 0.72, 0, 0.025, 0.03, step / 2, iron, 0)                          // the lower rail
                box(o, 0, 2.3, 0, 0.025, 0.03, step / 2, iron, 0)                           // the upper rail
                if (p % 2 === 0) box(o, 0, 1.5, -step / 2 + 0.05, 0.05, 1.1, 0.05, iron, 0)  // a post
                const bars = Math.max(2, Math.round(step / 0.4))
                for (let q = 0; q < bars; q++) {
                  const z = -step / 2 + (q + 0.5) * (step / bars)
                  o.quad([[0, 0.5, z - 0.015], [0, 0.5, z + 0.015], [0, 2.55, z + 0.015], [0, 2.55, z - 0.015]], [1, 0, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], iron, 0)
                  o.quad([[0, 0.5, z + 0.015], [0, 0.5, z - 0.015], [0, 2.55, z - 0.015], [0, 2.55, z + 0.015]], [-1, 0, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], iron, 0)
                  // its gilded spear
                  o.quad([[0, 2.55, z - 0.03], [0, 2.55, z + 0.03], [0, 2.72, z], [0, 2.72, z]], [1, 0, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], gilt, 0)
                  o.quad([[0, 2.55, z + 0.03], [0, 2.55, z - 0.03], [0, 2.72, z], [0, 2.72, z]], [-1, 0, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], gilt, 0)
                }
              }, mx, 0.15, mz, heading)
            }
          }
        }
      }
    }

    this.gardenTiles()?.plant(furniture, ktx, ktz)
    // (the lawns of a square, inside a park: a lawn mapped on its own in a housing estate or on a verge has no gardener's edge)
    {
      const g = this.gardenTiles()
      // (not a park on a viaduct's roof: the Coulée Verte's box and hoops stood across its path, draped onto the deck — its planting is its landmark's)
      const onDeck = (r: { x: number; z: number }[]): boolean => deckSegs.some((q) => inGardenRing(r, q.a.x, q.a.z))
      const parkAreas = areasHere.filter((a) => a.kind === 'park' && !onDeck(unpackPoints(a.ring)))
      const parks = parkAreas.map((a) => unpackPoints(a.ring))
      if (g && parks.length) {
        // (…and not in a great park's inside, where it fenced every meadow of the Bois de Boulogne in hoops and box: Batch 7, 2026-10-31)
        const greatPark = parks.some((r) => { let m = 0; for (let i = 0, j = r.length - 1; i < r.length; j = i++) m += r[j].x * r[i].z - r[i].x * r[j].z; return Math.abs(m) / 2 > TILE * TILE * 0.75 })
        for (const a of greatPark ? [] : areasHere) {
          if (a.kind !== 'grass') continue
          const lawn = unpackPoints(a.ring)
          if (parks.some((r) => inGardenRing(r, lawn[0].x, lawn[0].z))) g.lawnEdge(furniture, lawn, ktx, ktz)
        }
        // (the square's walks and edges: render/garden.ts. Paris's gardeners, Paris's only)
        if (this.pkg.region === 'paris') {
          g.squarePlanting(furniture, {
            parks: parkAreas.map((a) => ({ ring: unpackPoints(a.ring), holes: (a.holes ?? []).map(unpackPoints) })),
            closed: [
              ...areasHere.filter((a) => a.kind !== 'park' && a.kind !== 'grass').map((a) => ({ ring: unpackPoints(a.ring) })),
              ...(this.buildingsIn.get(k) ?? []).map((b) => ({ ring: unpackPoints(b.ring) })),
              ...this.pavedGrounds.map((p) => ({ ring: p.ring })),
            ],
            paved: areasHere.filter((a) => a.kind === 'paved').map((a) => unpackPoints(a.ring)),
            ways: [...(this.tracksIn.get(k) ?? []).map((r) => ({ pts: [{ x: r.ax, z: r.az }, { x: r.bx, z: r.bz }], half: 3, walk: false })), ...kerbEdges.filter((e) => onSurface(e)).map((e) => {
              const narrow = e.foot && e.kind !== 'pedestrian' && e.kind !== 'steps'
              return {
                pts: unpackPoints(e.points),
                half: narrow ? Math.min(e.width, 2.2) / 2 + 0.2 : e.foot ? e.width / 2 + 0.3 : e.width / 2 + e.walk + 0.5,
                walk: e.foot && !e.crossing && (e.kind === 'footway' || e.kind === 'path' || e.kind === 'pedestrian'),
              }
            })],
            lawns: areasHere.some((a) => { if (a.kind !== 'grass') return false; const r = unpackPoints(a.ring); return parks.some((q) => inGardenRing(q, r[0].x, r[0].z)) }),
            statues: (this.pointsIn.get(k) ?? []).filter((f) => f.kind === 'statue' || f.kind === 'bust' || f.kind === 'sculpture'),
          }, ktx, ktz)
        }
      }
    }

    const signalKerb = new Carriageways(kerbEdges)
    /*
     * PARIS'S KERB BARRIERS (owner, 2026-10-29: "a lot of inexplicable low black fences, probably to stop people from
     * crossing outside crosswalks"): from each corner, just past the crossing, a run of the black X-panels along the kerb
     * of every street leaving a signalled junction, and of four junctions in ten of the rest, where the pavement has room.
     */
    if (this.region.furniture.bollards && this.region.roadPaint === 'paris') {
      for (const id of pads) {
        const n = this.nodes.get(id)
        if (!n) continue
        const drive = n.arms.filter((a) => !a.foot && a.half >= 3)
        if (drive.length < 3 || (!lights.has(id) && (id * 2654435761 >>> 0) % 10 >= 4) || n.walk < 2) continue
        for (const a of drive) {
          for (const side of [-1, 1] as const) {
            const kerb = (a.half + 0.4) * side
            for (let i = 0; i < 7; i++) {
              const s0 = n.radius + 4.8 + i * 1.27
              const px = n.at.x + a.ux * s0 - a.uz * kerb, pz = n.at.z + a.uz * s0 + a.ux * kerb
              if (signalKerb.whyNoFurniture(px, pz, 0.6) !== null) break
              placeModel(furniture, parisBarrier, px, 0.15, pz, Math.atan2(a.ux, a.uz))
            }
          }
        }
      }
    }

    /**
     * Traffic lights, on the approach to a junction big enough to warrant them.
     *
     * One per arm, set back at the kerb on the near side, facing back down the street at the traffic it
     * stops. With the stop bar painted across the carriageway below it, a junction stops being a place where
     * roads merely cross and starts being a place that is controlled — which is most of what separates a
     * city street from a road through a field.
     */
    yield 'pads'
    for (const id of pads) {
      yield
      const n = this.nodes.get(id)
      if (!n) continue
      const drive = n.arms.filter((a) => !a.foot && a.half >= 3)
      if (!lights.has(id)) continue
      for (const a of drive) {
        const set = n.radius + 1.4
        // on the near-side kerb: to the right of somebody arriving down this arm
        const kerb = a.half + n.walk * 0.55
        let px = n.at.x + a.ux * set - a.uz * kerb
        let pz = n.at.z + a.uz * set + a.ux * kerb
        // a post that lands in the road beside a traffic island stands on the island (render/traffic-islands.ts)
        const isle = islandSpot(px, pz)
        if (isle) { px = isle.x; pz = isle.z }
        /*
         * …but never a post standing in another carriageway or its median (owner, 2026-10-06, Market at 4th and at 5th:
         * "traffic light poles in the middle of the street … we could just remove some as there are a lot"). On
         * Market, mapped as several parallel ways, an arm's "kerb" is the next carriageway over. Such a post is left out,
         * with its lamps; its arm's traffic still keeps its timed light (sim/signals.ts), and the other arms' posts
         * still show it.
         */
        if (!isle && signalKerb.whyNoFurniture(px, pz, 1.2) !== null) continue
        // the region's own signal: a Paris post, or a North American mast arm out over this arm's lanes
        // (SF: a corner post on a narrow street, a mast arm on a wide one — render/signal-models.ts)
        const reach = a.half * 1.1 + n.walk * 0.55
        const signal = signalFor(this.region.signals, a.half, reach)?.model ?? trafficLight
        const facing = Math.atan2(-a.ux, -a.uz)
        placeModel(furniture, signal, px, 0.15, pz, facing)
        // where this head's lamps are, for the live lamps (render/lamps.ts): the traffic it stops arrives along
        // this arm, so its light is that arm's
        if (a.edgeId !== undefined) {
          const lamps = signalLamps(this.region.signals, a.half, reach)
          const cos = Math.cos(facing)
          const sin = Math.sin(facing)
          const list = this.heads.get(k) ?? this.heads.set(k, []).get(k)!
          for (const l of lamps) {
            // each lens at the ground under the POST: the furniture is placed RIGIDLY (`drapeRigid`, the whole model at
            // its anchor's ground), so the head out over a sloping street is at the post's height. (When the mesh was
            // draped vertex by vertex this took the ground under each lens; after the change it put the lit lamp up on
            // the mast arm or down below the head — owner, 2026-10-16, 37.796241 −122.405121, BUGS.md #300.)
            const g = this.terrain.heightAt(px, pz)
            const at = l.at.map(([lx, ly, lz]) => [px + lx * cos + lz * sin, g + 0.15 + ly, pz - lx * sin + lz * cos]) as SignalHead['at']
            list.push({ nodeId: id, edgeId: a.edgeId, facing: facing + l.facing, scale: l.scale, at, ped: l.ped })
          }
        }
        // the stop bar across this arm's carriageway
        const bx = n.at.x + a.ux * (n.radius + 1.0)
        const bz = n.at.z + a.uz * (n.radius + 1.0)
        stopBar(markings, bx, bz, a.ux, a.uz, a.half * 1.9)
      }
    }

    /*
     * Retaining walls (BUGS.md #38): a street is level across its width at the highest ground under it, so on
     * a hillside its downhill side stands above the slope. Where it stands more than 0.6 m above the ground
     * just outside its corridor — and no other street's corridor is there — a dressed stone wall runs down
     * from its edge to the ground, with a low parapet where the drop is more than a metre and a half.
     */
    if (!this.off.has('roads')) {
      const pavedRings = (this.areasIn.get(k) ?? []).filter((a) => a.kind === 'paved').map((a) => a.ring)
      const pavedHere = (x: number, z: number): boolean => pavedRings.some((r) => {
        let o = false
        for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) {
          if ((r[i + 1] > z) !== (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o
        }
        return o
      })
      const walls = new MeshBuilder()
      const stone: [number, number, number] = [0.6, 0.57, 0.51]
      const cap: [number, number, number] = [0.7, 0.67, 0.61]
      // (a little darker than the park's ground tint: the wall's lit landmark material brightens what it is given)
      const TURF: [number, number, number] = [0.17, 0.25, 0.12]
      /*
       * A FLAT CARRIAGEWAY over the draped one, where the street is not on the ground (BUGS.md #221c/#221d).
       *
       * The road surface is pooled by surface and draped in one call — `heightAt` added at EVERY vertex,
       * including the kerb edges. On a road benched into a hillside that tilts the asphalt by the whole
       * cross-slope: measured 6.2 m across 24 m at Marine Drive, a 26% fall, while the markings, kerbs,
       * pavements and retaining wall all ride the street's own levelled height (BUGS.md #38). The paint
       * floats clear of the tarmac it is painted on, which is what the owner photographed.
       *
       * Rather than unpick the pooled drape — the most-used path in the renderer — this draws the
       * carriageway a second time, flat, at the street's own heights, in the WALK group. Babylon clears the
       * depth buffer between rendering groups, so a later group covers an earlier one whatever their depths:
       * the same trick the sports courts use to sit over their pitch. So the flat ribbon hides the draped
       * one on both sides, the uphill half included, where a depth test would have let it through.
       *
       * Only segments that are genuinely off the ground get one, by the same measure the wall uses — and
       * BOTH WAYS, unlike the wall: `ha - ga` is a fill (an embankment, which is what the wall marks) and
       * `ga - ha` is a cut (a bench into the slope, which nothing marked before).
       */
      const flat = new Map<string, MeshBuilder>()
      const FLAT_MIN = 0.6
      for (const e of groundEdges) {
        if (!e.heights || e.tunnel) continue
        const pts = unpackPoints(e.points)
        const half = (e.foot ? e.width / 2 : e.width / 2 + Math.max(e.walk, 0.6)) + 0.3
        /*
         * The wall is decided ONCE PER SIDE of the street, not per segment (owner, 2026-09-29, Taylor at Green on
         * Russian Hill: "the ground is very messed up… a very bumpy ground mesh"; "odd rendering glitches on steep
         * terrain changes"). Per segment, a wall came and went wherever the drop wavered round 0.6 m, and its
         * parapet jumped between 0.12 m and 0.9 m wherever it wavered round 1.5 m: a sawtooth along the kerb.
         * Now a side with a drop of 0.6 m anywhere is walled wherever it stands 0.3 m clear, and its parapet is
         * set by its worst drop.
         */
        const sideDrop = { [-1]: 0, [1]: 0 } as Record<number, number>
        for (let i = 1; i < pts.length; i++) {
          const l = Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z)
          if (l < 0.2) continue
          const ux = (pts[i].x - pts[i - 1].x) / l
          const uz = (pts[i].z - pts[i - 1].z) / l
          for (const side of [-1, 1]) {
            const nx = -uz * side
            const nz = ux * side
            const r = half + 0.6
            sideDrop[side] = Math.max(sideDrop[side],
              e.heights[i - 1] - this.terrain.rawHeightAt(pts[i - 1].x + nx * r, pts[i - 1].z + nz * r),
              e.heights[i] - this.terrain.rawHeightAt(pts[i].x + nx * r, pts[i].z + nz * r))
          }
        }
        for (let i = 1; i < pts.length; i++) {
          const a = pts[i - 1]
          const b = pts[i]
          const l = Math.hypot(b.x - a.x, b.z - a.z)
          if (l < 0.2) continue
          const ux = (b.x - a.x) / l
          const uz = (b.z - a.z) / l
          if (!e.foot && e.width > 0) {
            const ha = e.heights[i - 1]
            const hb = e.heights[i]
            const hw = e.width / 2
            const px = -uz
            const pz = ux
            let off = 0
            for (const sd of [-1, 1]) {
              const gx = a.x + px * hw * sd
              const gz = a.z + pz * hw * sd
              const g = this.terrain.rawHeightAt(gx, gz)
              off = Math.max(off, Math.abs(ha - g))
            }
            if (off >= FLAT_MIN) {
              const out = flat.get(drawnSurface(e)) ?? new MeshBuilder()
              flat.set(drawnSurface(e), out)
              /*
               * TESSELLATED, and lifted a hair (BUGS.md #221d). One quad the full width of the carriageway
               * z-fought with the markings, which share this rendering group — the owner: *"it often has z
               * culling issues. maybe it needs more tesselation"*. A big quad interpolates depth across its
               * whole span, so at distance it trades pixels with anything within a few centimetres; cutting
               * it into ~2 m cells keeps the interpolated depth close to the real surface everywhere. The
               * 4 cm lift puts it clear of the draped carriageway beneath without reaching the markings,
               * which sit 6.3 cm up.
               */
              const LIFT = 0.04
              const nu = Math.max(1, Math.round((hw * 2) / 2))
              const nv = Math.max(1, Math.round(l / 2))
              const at = (u: number, v: number): [number, number, number] => {
                const t = v / nv
                const y = ha + (hb - ha) * t + LIFT
                const sd = -1 + (2 * u) / nu
                return [a.x + (b.x - a.x) * t + px * hw * sd, y, a.z + (b.z - a.z) * t + pz * hw * sd]
              }
              for (let u = 0; u < nu; u++) {
                for (let v = 0; v < nv; v++) {
                  out.quad([at(u, v), at(u, v + 1), at(u + 1, v + 1), at(u + 1, v)], [0, 1, 0],
                    [[0, 0], [0, 1], [1, 1], [1, 0]], [0.5, 0.5, 0.5], 0)
                }
              }
            }
          }
          for (const side of [-1, 1]) {
            const nx = -uz * side
            const nz = ux * side
            const ea = { x: a.x + nx * half, z: a.z + nz * half }
            const eb = { x: b.x + nx * half, z: b.z + nz * half }
            const ha = e.heights[i - 1]
            const hb = e.heights[i]
            const ga = this.terrain.rawHeightAt(ea.x + nx * 0.6, ea.z + nz * 0.6)
            const gb = this.terrain.rawHeightAt(eb.x + nx * 0.6, eb.z + nz * 0.6)
            const drop = Math.max(ha - ga, hb - gb)
            if (sideDrop[side] < 0.6 || drop < 0.3) continue
            // (a street on a bridge's outline is on its deck, not on fill, and the bridge draws the edge: the Place de l'Europe's ring stood in stone blocks along a drop render/rail-overbridge.ts has girders on. Paris's; San Francisco's outlines are drawn from their ways)
            if (this.region.viaduct === 'paris' && this.onOutline((ea.x + eb.x) / 2, (ea.z + eb.z) / 2)) continue
            const n: [number, number, number] = [nx, 0, nz]
            const UV: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
            const q = (p0: { x: number; z: number }, p1: { x: number; z: number }, y00: number, y10: number, y11: number, y01: number, c: [number, number, number], nn = n): void => {
              walls.quad([[p0.x, y00, p0.z], [p1.x, y10, p1.z], [p1.x, y11, p1.z], [p0.x, y01, p0.z]], nn, UV, c, c === TURF ? 0 : surfaceTag('ashlar'))
            }
            /*
             * A FOOT WAY gets no wall (Golden Gate Park audit, 2026-10-04: Strawberry Hill's trails, benched across its
             * slopes, stood in cream stone walls with parapets). A ground foot way is drawn DRAPED on the terrain (the
             * corridor layer), so a wall — or the earth bank tried first — from its levelled height stood as a ridge
             * beside a path lying on the ground.
             */
            // (any ground FOOT way: all are draped; stairs are drawn at their own heights, and keep theirs)
            if (e.foot && e.kind !== 'steps') continue
            // …nor a stairway in a park: its treads follow the hill (render/stairs.ts), and walls from the steps' levelled
            // heights stood as dark slabs up Strawberry Hill (2026-10-04); a city stair street keeps its walls
            if (e.kind === 'steps' && e.park) continue
            /*
             * A ROAD IN A PARK gets no parapet short of a real embankment, and its face is turf, not stone (Golden Gate
             * Park ride samples, 2026-10-05: JFK Drive by 36th Avenue, 1.5 m over a dip in the meadow by the terrain,
             * ran between a 0.9 m stone parapet like a viaduct's). A drive across a lawn sits on a grassy bank.
             */
            const parkBank = !!e.park && sideDrop[side] <= 3
            const parapet = !parkBank && sideDrop[side] > 1.5 ? 0.9 : 0.12
            const face = parkBank ? TURF : stone
            /*
             * In pieces of about 1.5 m, each built only where the ground beside it is OPEN (owner, 2026-10-01: walls
             * sticking into the crossing street at a junction). One test at the middle of a segment decided the whole
             * of it, so a segment ending in a junction carried its wall and parapet on across the other street's
             * carriageway. Now a piece whose outside is in another street's corridor, or on a paved square, is left
             * out, and the wall stops at the street it meets. The ground is sampled per piece, too, so the foot of a
             * long wall follows the slope instead of a straight line between its ends.
             */
            const span = Math.hypot(eb.x - ea.x, eb.z - ea.z)
            const pieces = Math.max(1, Math.ceil(span / 1.5))
            const P = (t: number): { x: number; z: number } => ({ x: ea.x + (eb.x - ea.x) * t, z: ea.z + (eb.z - ea.z) * t })
            const H = (t: number): number => ha + (hb - ha) * t
            const Gr = (t: number): number => { const p = P(t); return this.terrain.rawHeightAt(p.x + nx * 0.6, p.z + nz * 0.6) }
            /*
             * THE WALL AT THE GROUND'S STEP (owner, 2026-11-16, La Défense: "jagged, poorly tessellated" walls between two street
             * levels, ground teeth poking through them). The wall stood at a fixed line beside the street, made for ground shipped at
             * 20 m, which slopes away over a whole cell. Ground shipped at RW_SEEK_STEP m or finer (the Seine band's) already steps at
             * the street's edge, in one cell, and the wall's plane cut through that step: its cells stood in front of the face in a
             * sawtooth that moved with the eye. There each end of a piece goes out to the step's foot, the first point where the ground
             * is within RW_FOOT_DH of the ground RW_SEEK m out (at most RW_SEEK_CELLS posts, RW_SEEK_MAX m), and a strip at the
             * street's level covers the gap behind the wall's top.
             */
            const seekStep = this.terrain.stepAt(ea.x, ea.z)
            const seek = RW_SEEK && seekStep <= RW_SEEK_STEP ? Math.min(RW_SEEK_MAX, seekStep * RW_SEEK_CELLS) : 0
            const footD = (t: number): number => {
              if (seek <= 0) return 0
              const p = P(t), far = this.terrain.rawHeightAt(p.x + nx * (seek + 0.6), p.z + nz * (seek + 0.6))
              const top = H(t)
              for (let d = 0.25; d < seek; d += 0.25) if (this.terrain.rawHeightAt(p.x + nx * d, p.z + nz * d) - far < RW_FOOT_DH) {
                // (a STEP only: a hillside sloping away reaches the low ground too, metres out, and its wall stood on a terrace)
                return (top - far) / d >= RW_STEP_GRADE ? Math.min(seek, d + RW_FOOT_PAD) : 0
              }
              // (a bank still falling at the reach's end: out the whole reach if it falls that steeply all the way)
              return (top - this.terrain.rawHeightAt(p.x + nx * seek, p.z + nz * seek)) / seek >= RW_STEP_GRADE ? seek : 0
            }
            for (let j = 0; j < pieces; j++) {
              const t0 = j / pieces
              const t1 = (j + 1) / pieces
              const pm = P((t0 + t1) / 2)
              const ox = pm.x + nx * 0.6
              const oz = pm.z + nz * 0.6
              // (nor, for a foot way, inside a hand-built model's footprint, which draws its own edges: the ferry floats,
              //  2026-10-04 — a STREET keeps its walls there: the bridges' footprints take in Doyle Drive and the Embarcadero)
              if (this.gradeAt(ox, oz) !== null || pavedHere(ox, oz) || (e.foot && this.inCover(ox, oz))) continue
              /*
               * …nor on a narrow ISLAND between two roads at the same level (Marin Headlands audit, 2026-10-05: wall
               * pieces stood like boards on the islands of Conzelman Road's junctions and round its roundabout). The
               * 0.6 m sample lands on the island's bare ground, which the coarse terrain leaves up to 3 m under the
               * levelled roads either side (measured there: island 91.3, the roads 91.3 and 94.7). Another street's
               * corridor within 4 m further out says the drop is an island between two roads, not an embankment.
               */
              let island = false
              for (const k of [1.5, 3, 4]) {
                if (this.gradeAt(ox + nx * k, oz + nz * k) !== null) { island = true; break }
              }
              if (island) continue
              const h0 = H(t0)
              const h1 = H(t1)
              // (on fine ground, out to the foot of the ground's own step: RW_SEEK)
              const d0 = parkBank ? 0 : footD(t0), d1 = parkBank ? 0 : footD(t1)
              const p0 = { x: P(t0).x + nx * d0, z: P(t0).z + nz * d0 }
              const p1 = { x: P(t1).x + nx * d1, z: P(t1).z + nz * d1 }
              if (d0 > 0 || d1 > 0) {
                const k0 = P(t0), k1 = P(t1)
                walls.quad([[k0.x, h0 + 0.02, k0.z], [k1.x, h1 + 0.02, k1.z], [p1.x, h1 + 0.02, p1.z], [p0.x, h0 + 0.02, p0.z]], [0, 1, 0], UV, cap, cap === TURF ? 0 : surfaceTag('ashlar'))
              }
              /*
               * A park's bank SLOPES: from the road's edge out to the ground at about 1 in 2, not a vertical turf face
               * (Golden Gate Park views, 2026-10-05: on Transverse Drive the face stood across the meadow like a clipped
               * hedge). Its foot is found on the raw ground where it lands.
               */
              if (parkBank) {
                const run0 = Math.max(0.5, 2 * (h0 - Gr(t0))), run1 = Math.max(0.5, 2 * (h1 - Gr(t1)))
                const f0 = { x: p0.x + nx * run0, z: p0.z + nz * run0 }, f1 = { x: p1.x + nx * run1, z: p1.z + nz * run1 }
                const g0 = this.terrain.rawHeightAt(f0.x, f0.z) - 0.15, g1 = this.terrain.rawHeightAt(f1.x, f1.z) - 0.15
                const slope: [number, number, number] = [nx * 0.45, 0.9, nz * 0.45]
                walls.quad([[f0.x, g0, f0.z], [f1.x, g1, f1.z], [p1.x, h1 + 0.02, p1.z], [p0.x, h0 + 0.02, p0.z]], slope, UV, face, face === TURF ? 0 : surfaceTag('ashlar'))
                continue
              }
              // the face, down to just under the ground, and the parapet's outer face above the street
              q(p0, p1, this.terrain.rawHeightAt(p0.x + nx * 0.6, p0.z + nz * 0.6) - 0.3, this.terrain.rawHeightAt(p1.x + nx * 0.6, p1.z + nz * 0.6) - 0.3, h1 + parapet, h0 + parapet, face)
              if (parapet > 0.2) {
                const i0 = { x: p0.x - nx * 0.3, z: p0.z - nz * 0.3 }
                const i1 = { x: p1.x - nx * 0.3, z: p1.z - nz * 0.3 }
                q(i1, i0, h1, h0, h0 + parapet, h1 + parapet, stone, [-nx, 0, -nz])
                walls.quad([[p0.x, h0 + parapet, p0.z], [p1.x, h1 + parapet, p1.z], [i1.x, h1 + parapet, i1.z], [i0.x, h0 + parapet, i0.z]], [0, 1, 0], UV, cap, cap === TURF ? 0 : surfaceTag('ashlar'))
              }
            }
          }
        }
      }
      /*
       * TRENCH WALLS (owner, 2026-11-08: "concrete walls" for the open lid's trench, tools/tunnels.ts `lidTunnels`).
       * The bake carves a cut flat for 8 m past the corridor and then banks it at 2:1 on a 4 m grid, so beside the
       * trench road the ground was a wide grassy pit and a slope. Along a `trench` way, on each side, a concrete face
       * rises from the corridor's edge to the ground beyond the bank (the highest raw ground within TRENCH_SCAN m,
       * at most TRENCH_MAX over the road), a coping strip runs flat from its top out to where the ground meets it
       * (covering the pit), and a parapet stands on the edge. Sampled at piece ENDS, so the top is continuous.
       */
      const TRENCH_MIN = 0.4
      const TRENCH_SCAN = 14
      const TRENCH_STEP = 0.5
      // (the street's level over the trench: tools/tunnels.ts LID_CLEAR. Taller, to the top of a bank, stood 6 m over the road)
      const TRENCH_MAX = 4.6
      // a low concrete curb on the edge and a thin railing on it (owner, 2026-11-08: lower; the 1 m solid parapet was too heavy)
      const TRENCH_PARAPET = 0.4
      const TRENCH_RAIL = 1.1
      const TRENCH_RAIL_T = 0.05
      const TRENCH_POST_EVERY = 2
      const RAIL: [number, number, number] = [0.16, 0.17, 0.18]
      const TRENCH_PARAPET_MIN = 1.2
      const TRENCH_T = 0.3
      const TRENCH_PIECE = 2
      const TRENCH_SMOOTH = 3
      const CONCRETE: [number, number, number] = [0.5, 0.49, 0.47]
      const COPING: [number, number, number] = [0.32, 0.3, 0.275]
      // the gutter strip from the road's edge (TRENCH_VERGE_IN m under it) to the wall's foot, TRENCH_VERGE_LIFT m over the road's line
      const TRENCH_VERGE = true
      const TRENCH_VERGE_IN = 0.15
      const TRENCH_VERGE_LIFT = 0.04
      const VERGE: [number, number, number] = [0.42, 0.41, 0.4]
      // the face hugs the bake's floor: at where the ground first rises TRENCH_HUG_RISE over the road (scanned every
      // TRENCH_HUG_STEP m out from the carriageway's edge), TRENCH_HUG_BACK m short of it, at least TRENCH_HUG_MIN m past the edge
      const TRENCH_HUG = true
      const TRENCH_HUG_RISE = 0.3
      const TRENCH_HUG_STEP = 0.25
      const TRENCH_HUG_BACK = 0.25
      const TRENCH_HUG_MIN = 0.3
      // (how far out the floor's edge is looked for, and how far past the carriageway's edge its own cut corridor reaches)
      const TRENCH_HUG_REACH = 8
      const TRENCH_HUG_OWN = 1.2
      for (const e of groundEdges) {
        if (!e.trench || !e.heights) continue
        const pts = unpackPoints(e.points)
        const half = e.width / 2 + Math.max(e.walk, 0.6) + 0.3
        type S = { x: number; z: number; nx: number; nz: number; h: number; top: number; w: number; brk: boolean; s: number; off: number; hug: boolean }
        for (const side of [-1, 1]) {
          /*
           * Out from the corridor's edge in TRENCH_STEP steps: the wall's top is where the bank ends — where the next
           * street's corridor begins (its level), or where the ground stops rising — and the coping runs out to there.
           * Another cut (the twin trench) ends the scan where it is: its floor is no bank.
           */
          const ss: S[] = []
          let s0 = 0
          for (let i = 1; i < pts.length; i++) {
            const a = pts[i - 1], b = pts[i]
            const l = Math.hypot(b.x - a.x, b.z - a.z)
            s0 += l
            if (l < 0.2) continue
            const nx = (-(b.z - a.z) / l) * side, nz = ((b.x - a.x) / l) * side
            const pieces = Math.max(1, Math.ceil(l / TRENCH_PIECE))
            for (let j = 0; j <= pieces; j++) {
              const t = j / pieces
              const cx = a.x + (b.x - a.x) * t, cz = a.z + (b.z - a.z) * t
              const h = e.heights[i - 1] + (e.heights[i] - e.heights[i - 1]) * t
              // (2026-11-27, owner: grass banks inside the Avenue de New York's trench) the bake's floor can end short of `half`: the
              // face stands at the floor's edge, where the ground first rises TRENCH_HUG_RISE over the road, not buried behind its bank
              let off = half, hug = false
              if (TRENCH_HUG) for (let d = e.width / 2; d < TRENCH_HUG_REACH; d += TRENCH_HUG_STEP) {
                const qx = cx + nx * d, qz = cz + nz * d
                if (this.terrain.rawHeightAt(qx, qz) > h + TRENCH_HUG_RISE) { off = Math.max(e.width / 2 + TRENCH_HUG_MIN, d - TRENCH_HUG_BACK); hug = true; break }
                // (the twin carriageway's corridor across a flat floor: the median, no wall)
                if (d > e.width / 2 + TRENCH_HUG_OWN && this.terrain.cut?.(qx, qz) != null) break
              }
              const x = cx + nx * off, z = cz + nz * off
              let top = h, w = 0
              // under a slab the wall is its abutment, up to the slab (the deck way over it is no street's bank)
              const lid = this.lidOver(x + nx, z + nz)
              if (lid !== null) top = lid
              else for (let d = TRENCH_STEP; d <= TRENCH_SCAN; d += TRENCH_STEP) {
                const qx = x + nx * d, qz = z + nz * d
                const st = this.gradeAt(qx, qz)
                if (st !== null) {
                  if (this.terrain.cut?.(qx, qz) == null && st > top) { top = st; w = d }
                  break
                }
                const g = this.terrain.rawHeightAt(qx, qz)
                if (g > top + 0.05) { top = g; w = d } else if (top - h >= TRENCH_MIN) break
              }
              ss.push({ x, z, nx, nz, h, top: Math.min(top, h + TRENCH_MAX), w, brk: j === 0 && ss.length > 0, s: s0 - l + l * t, off, hug })
            }
          }
          /*
           * SMOOTHED along the side (the first try, sampled per piece, stood in a sawtooth wherever the bank's top
           * wavered): each sample's rise is the most within TRENCH_SMOOTH samples, then the mean of those, so the
           * top runs level and the wall ends taper rather than step.
           */
          // (only as far along it as the bake walls it, `trenchTo`: tools/bake.ts LID_WALL_REACH)
          const L = ss.length ? ss[ss.length - 1].s : 0, to = e.trenchTo
          const rise0 = ss.map((q) => (to !== undefined && (to >= 0 ? q.s > to : L - q.s > -to) ? 0 : Math.max(0, q.top - q.h)))
          const mx = rise0.map((_, k) => Math.max(...rise0.slice(Math.max(0, k - TRENCH_SMOOTH), k + TRENCH_SMOOTH + 1)))
          const rise = mx.map((_, k) => { const sl = mx.slice(Math.max(0, k - TRENCH_SMOOTH), k + TRENCH_SMOOTH + 1); return sl.reduce((u, v) => u + v, 0) / sl.length })
          const wd = ss.map((_, k) => Math.max(...ss.slice(Math.max(0, k - TRENCH_SMOOTH), k + TRENCH_SMOOTH + 1).map((q) => q.w)))
          const UV: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
          // (2026-11-27, owner: grass strips inside the Avenue de New York's trench) the trench's floor between the carriageway's edge and
          // its wall's foot (this face's, or a shipped wall's in front of it) is a concrete gutter a hair over the road, not the ground's
          // grass: wherever the floor's edge was found, walled or not, as far along as the bake walls the trench (`trenchTo`)
          if (TRENCH_VERGE) for (let k = 1; k < ss.length; k++) {
            const p0 = ss[k - 1], p1 = ss[k]
            if (p1.brk || !p0.hug || !p1.hug || (to !== undefined && (to >= 0 ? p1.s > to : L - p1.s > -to))) continue
            const g0 = p0.off - e.width / 2 + TRENCH_VERGE_IN, g1 = p1.off - e.width / 2 + TRENCH_VERGE_IN
            const v0 = { x: p0.x - p0.nx * g0, z: p0.z - p0.nz * g0 }, v1 = { x: p1.x - p1.nx * g1, z: p1.z - p1.nz * g1 }
            walls.quad([[v0.x, p0.h + TRENCH_VERGE_LIFT, v0.z], [v1.x, p1.h + TRENCH_VERGE_LIFT, v1.z], [p1.x, p1.h + TRENCH_VERGE_LIFT, p1.z], [p0.x, p0.h + TRENCH_VERGE_LIFT, p0.z]], [0, 1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], VERGE, surfaceTag('concrete'))
          }
          for (let k = 1; k < ss.length; k++) {
            const p0 = ss[k - 1], p1 = ss[k]
            if (p1.brk || Math.max(rise[k - 1], rise[k]) < TRENCH_MIN) continue
            const nx = p1.nx, nz = p1.nz
            const t0 = p0.h + rise[k - 1], t1 = p1.h + rise[k]
            const inN: [number, number, number] = [-nx, 0, -nz]
            // the face, seen from the road
            walls.quad([[p1.x, p1.h - 0.3, p1.z], [p0.x, p0.h - 0.3, p0.z], [p0.x, t0, p0.z], [p1.x, t1, p1.z]], inN, UV, CONCRETE, surfaceTag('concrete'))
            // (under a slab the face is its abutment, and the slab is the top: no coping or parapet through it)
            if (this.region.viaduct === 'paris' && this.onOutline((p0.x + p1.x) / 2 + nx, (p0.z + p1.z) / 2 + nz)) continue
            // the coping strip, over the carve's pit to where the ground comes up to it
            const w0 = Math.max(TRENCH_T, wd[k - 1]), w1 = Math.max(TRENCH_T, wd[k])
            const f0 = { x: p0.x + p0.nx * w0, z: p0.z + p0.nz * w0 }, f1 = { x: p1.x + nx * w1, z: p1.z + nz * w1 }
            walls.quad([[p0.x, t0, p0.z], [p1.x, t1, p1.z], [f1.x, t1, f1.z], [f0.x, t0, f0.z]], [0, 1, 0], UV, COPING, surfaceTag('concrete'))
            if (Math.min(rise[k - 1], rise[k]) >= TRENCH_PARAPET_MIN) {
              const P = TRENCH_PARAPET
              const o0 = { x: p0.x + nx * TRENCH_T, z: p0.z + nz * TRENCH_T }, o1 = { x: p1.x + nx * TRENCH_T, z: p1.z + nz * TRENCH_T }
              walls.quad([[p1.x, t1, p1.z], [p0.x, t0, p0.z], [p0.x, t0 + P, p0.z], [p1.x, t1 + P, p1.z]], inN, UV, CONCRETE, surfaceTag('concrete'))
              walls.quad([[o0.x, t0, o0.z], [o1.x, t1, o1.z], [o1.x, t1 + P, o1.z], [o0.x, t0 + P, o0.z]], [nx, 0, nz], UV, CONCRETE, surfaceTag('concrete'))
              walls.quad([[p0.x, t0 + P, p0.z], [p1.x, t1 + P, p1.z], [o1.x, t1 + P, o1.z], [o0.x, t0 + P, o0.z]], [0, 1, 0], UV, CONCRETE, surfaceTag('concrete'))
              // the railing over the curb's middle: a top rail, and a post at each TRENCH_POST_EVERY m of the run
              const R = TRENCH_RAIL, rt = TRENCH_RAIL_T, c = TRENCH_T / 2
              const m0 = { x: p0.x + nx * c, z: p0.z + nz * c }, m1 = { x: p1.x + nx * c, z: p1.z + nz * c }
              const ux = p1.x - p0.x, uz = p1.z - p0.z, ul = Math.hypot(ux, uz) || 1
              const box = (ax: number, az: number, bx: number, bz: number, y0a: number, y0b: number, y1a: number, y1b: number, half: number): void => {
                const ex = -(bz - az), ez = bx - ax, el = Math.hypot(ex, ez) || 1, sx = (ex / el) * half, sz = (ez / el) * half
                walls.quad([[ax + sx, y0a, az + sz], [bx + sx, y0b, bz + sz], [bx + sx, y1b, bz + sz], [ax + sx, y1a, az + sz]], [ex / el, 0, ez / el], UV, RAIL, surfaceTag('metal'))
                walls.quad([[bx - sx, y0b, bz - sz], [ax - sx, y0a, az - sz], [ax - sx, y1a, az - sz], [bx - sx, y1b, bz - sz]], [-ex / el, 0, -ez / el], UV, RAIL, surfaceTag('metal'))
                walls.quad([[ax - sx, y1a, az - sz], [ax + sx, y1a, az + sz], [bx + sx, y1b, bz + sz], [bx - sx, y1b, bz - sz]], [0, 1, 0], UV, RAIL, surfaceTag('metal'))
              }
              box(m0.x, m0.z, m1.x, m1.z, t0 + R - rt, t1 + R - rt, t0 + R, t1 + R, rt)
              if (Math.floor(p0.s / TRENCH_POST_EVERY) !== Math.floor(p1.s / TRENCH_POST_EVERY)) {
                const qx = m1.x - (ux / ul) * rt, qz = m1.z - (uz / ul) * rt
                box(qx, qz, qx + (ux / ul) * rt * 2, qz + (uz / ul) * rt * 2, t1 + P, t1 + P, t1 + R, t1 + R, rt)
              }
            }
          }
        }
      }
      for (const [surface, out] of flat) {
        if (out.triangles === 0) continue
        const m = new Mesh(`flatroad:${surface}:${k}`, this.scene)
        out.toVertexData().applyToMesh(m)
        m.material = surface === this.pkg.ground
          ? roadMaterial(this.scene, surface, this.roadAssets)
          : groundLayerMaterial(this.scene, this.roadAssets, surface, 'carriage')
        // the WALK group, not the road group: the depth buffer is cleared between groups, so this covers the
        // draped carriageway whatever their relative heights — including the uphill half of a cut
        m.renderingGroupId = GROUP.walk
        m.isPickable = false
        meshes.push(m)
      }
      if (walls.triangles > 0) {
        const m = new Mesh(`retaining:${k}`, this.scene)
        walls.toVertexData().applyToMesh(m)
        m.material = cartoonMaterial(this.scene, 'cartoonLandmark', false)
        m.renderingGroupId = GROUP.building
        m.isPickable = false
        meshes.push(m)
        // (in the base group with the ground, and depth copies after each clear: render/depth-copies.ts)
        meshes.push(...wallsFirst(this.scene, m, `retaining:${k}`))
      }
    }

    /*
     * Bridges and ramps: solid decks at their own heights, in the building group, never draped — the one
     * part of the street network that is a structure rather than a painted surface (render/bridges.ts).
     */
    if (!this.off.has('bridges')) {
      const decks = new MeshBuilder()
      /*
       * What passes under a deck, for its piers (render/bridges.ts): the carriageways of this tile and the ones
       * round it, below the deck — a pier is not stood across a road.
       */
      let lower: { pts: { x: number; z: number }[]; h: number[]; half: number; id: number }[] | null = null
      const [dtx, dtz] = k.split(',').map(Number)
      const underDeck = (self: number) => (x: number, z: number, r: number, y: number): boolean => {
        if (!lower) {
          lower = []
          for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) for (const o of this.edgesIn.get(key(dtx + dx, dtz + dz)) ?? []) {
            if (o.foot || !o.heights || (o.tunnel && !o.bore)) continue
            lower.push({ pts: unpackPoints(o.points), h: o.heights, half: o.width / 2 + 0.5, id: o.id })
          }
        }
        for (const o of lower) {
          if (o.id === self) continue
          for (let i = 1; i < o.pts.length; i++) {
            const a = o.pts[i - 1]
            const dx = o.pts[i].x - a.x
            const dz = o.pts[i].z - a.z
            const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1e-9)))
            if (Math.hypot(a.x + dx * t - x, a.z + dz * t - z) > o.half + r) continue
            if (o.h[i - 1] + (o.h[i] - o.h[i - 1]) * t < y - 2.5) return true
          }
        }
        return false
      }
      /*
       * Another raised walk or deck at (x, z), within 1.5 m of height y (and not the edge itself): a deck's parapet is
       * left out where one stands beside it (bridges.ts `openRuns`) — the walks of a podium mapped side by side.
       */
      const raisedHere = [...(this.edgesIn.get(k) ?? []), ...[-1, 0, 1].flatMap((dz) => [-1, 0, 1].flatMap((dx) => (dx || dz) ? (this.edgesIn.get(key(Number(k.split(',')[0]) + dx, Number(k.split(',')[1]) + dz)) ?? []) : []))]
        .filter((o) => this.raisedIds.has(o.id) && o.heights)
        .map((o) => ({ id: o.id, pts: unpackPoints(o.points), h: o.heights!, half: (o.foot ? o.width / 2 : o.width / 2 + Math.max(0.6, o.walk)) + 0.3, road: o.foot ? 0 : o.width / 2 }))
      const besideOf = (self: number) => (x: number, z: number, y: number): boolean => {
        for (const o of raisedHere) {
          if (o.id === self) continue
          for (let i = 1; i < o.pts.length; i++) {
            const a = o.pts[i - 1]
            const dx = o.pts[i].x - a.x
            const dz = o.pts[i].z - a.z
            const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1e-9)))
            if (Math.hypot(a.x + dx * t - x, a.z + dz * t - z) > o.half) continue
            if (Math.abs(o.h[i - 1] + (o.h[i] - o.h[i - 1]) * t - y) < 1.5) return true
          }
        }
        return false
      }
      // another raised ROAD's carriageway at (x, z), within 1.5 m of height y (and not the edge itself): a deck's
      // pavement is left off it (bridges.ts `deck`)
      const carriageOf = (self: number) => (x: number, z: number, y: number): boolean => {
        for (const o of raisedHere) {
          if (o.id === self || o.road <= 0) continue
          for (let i = 1; i < o.pts.length; i++) {
            const a = o.pts[i - 1]
            const dx = o.pts[i].x - a.x
            const dz = o.pts[i].z - a.z
            const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1e-9)))
            if (Math.hypot(a.x + dx * t - x, a.z + dz * t - z) > o.road) continue
            if (Math.abs(o.h[i - 1] + (o.h[i] - o.h[i - 1]) * t - y) < 1.5) return true
          }
        }
        return false
      }
      const paris = this.region.viaduct === 'paris'
      const trackAt = (x: number, z: number, r: number): boolean => this.trackNear(x, z, r)
      // a street on the ground under this point, at about this height: on its carriageway or its pavement, and not just past its end (the street a bridge runs straight on into is not in its way)
      const groundHere = paris ? [...(this.edgesIn.get(k) ?? []), ...[-1, 0, 1].flatMap((dz) => [-1, 0, 1].flatMap((dx) => (dx || dz) ? (this.edgesIn.get(key(Number(k.split(',')[0]) + dx, Number(k.split(',')[1]) + dz)) ?? []) : []))]
        .filter((o) => !o.foot && !o.tunnel && o.heights && !this.raisedIds.has(o.id))
        .map((o) => ({ pts: unpackPoints(o.points), h: o.heights!, half: o.width / 2 + Math.max(0.6, o.walk) })) : []
      const onGroundStreet = (x: number, z: number, y: number): boolean => {
        for (const o of groundHere) {
          for (let i = 1; i < o.pts.length; i++) {
            const a = o.pts[i - 1]
            const dx = o.pts[i].x - a.x
            const dz = o.pts[i].z - a.z
            const t = ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1e-9)
            if (t < 0 || t > 1 || Math.hypot(a.x + dx * t - x, a.z + dz * t - z) > o.half) continue
            if (Math.abs(o.h[i - 1] + (o.h[i] - o.h[i - 1]) * t - y) < 1.5) return true
          }
        }
        return false
      }
      // (…and a pavement or a crossing mapped as a foot way of its own stops at a raised road's carriageway as well: on the Pont de Bercy's head, 48.8439, 2.3736, one lay across the road as a kerb)
      const footClear = (self: number) => { const on = carriageOf(self); return (x: number, z: number, y: number): boolean => on(x, z, y) || onGroundStreet(x, z, y) }
      const lidRoads = new Map<string, MeshBuilder>()
      for (const e of this.edgesIn.get(k) ?? []) {
        // (a way the region authored is drawn by the model it belongs to — the Bay Bridge Bikeway's helix)
        if (!this.raisedIds.has(e.id) || e.authored) continue
        /*
         * A STREET ON A LID IS A STREET (owner, 2026-11-16, the Place de Varsovie's dark patches): drawn as a deck it was a flat
         * deck-coloured slab in the middle of the place's cobbles. Its carriageway is laid like any other, in its own surface, at its
         * own level (lidLevel), in the carriageways' group; the slab's top (lidTops) and the place's layers meet it there.
         */
        const lid = LID_TOP_GROUND && e.heights && e.kind !== 'steps' ? this.lidUnder(e) : null
        /*
         * A RAMP LYING ON THE GROUND BESIDE A LID IS A STREET TOO (the Place de Varsovie's pieces either side of the slab: 364441, 192676,
         * 192683 are flagged ramps with every height on the ground, and drawn as decks they were flat deck-grey slabs in the setts). A
         * carriage way's ramp near a lid (LID_FLUSH_PAD) whose heights are all within LID_FLUSH_DH of the ground is laid like a street on a
         * lid, at its own heights.
         */
        // (a foot ramp on the ground is not raised at all: FLUSH_FOOT_RAMPS where raisedIds is filled)
        const flush = !lid && paris && LID_TOP_GROUND && e.ramp && !e.bridge && !e.foot && e.heights && e.kind !== 'steps' && LID_FLUSH_RAMPS && this.flushRamp(e, true)
        if (lid || flush) {
          const pts = unpackPoints(e.points)
          const drawn = drawnSurface(e)
          const b = new MeshBuilder()
          quadStrip(b, pts, e.width, 0, [0.5, 0.5, 0.5], undefined, true)
          yield* subdivideSteps(b, LID_TOP_EDGE)
          for (let i = 0; i < b.positions.length; i += 3) b.positions[i + 1] = (lid ? this.lidLevel(lid, b.positions[i], b.positions[i + 2]) : lineLevel(pts, e.heights!, b.positions[i], b.positions[i + 2])) + LID_ROAD_LIFT
          const out = lidRoads.get(drawn) ?? new MeshBuilder()
          lidRoads.set(drawn, out)
          const n0 = out.positions.length / 3
          out.positions.push(...b.positions); out.normals.push(...b.normals); out.uvs.push(...b.uvs); out.colors.push(...b.colors)
          for (const ix of b.indices) out.indices.push(ix + n0)
          continue
        }
        /*
         * A way a hand-built model draws (`coveredDecks`) is still drawn HERE where it runs on outside the model's
         * footprint: the Golden Gate's carriageways are one way each from mid-span to the toll plaza, the model's
         * deck is straight, and the last 60 m of road swing east off it — where the cars drove on nothing.
         */
        // (a way rising more than it runs is a lift or a stair core OSM drew as a bridge — 78924 at Embarcadero Center
        // climbs 8 m in 4: drawn, it is a slab standing across the walk beneath; not a deck anyone rides)
        if (steeperThanWall(e)) continue
        // (a ramp between a wide bridge and the street it comes down to is the bridge's width: the Pont du Carrousel's last 17 m were a lane and a half, and the deck stopped short of the quay)
        const wide = paris && e.ramp ? this.bridgeWidthAt(e) : 0
        for (const part0 of this.coveredDecks.has(e.id) ? this.outsideCovers(e) : [e]) {
          const part = wide > part0.width ? { ...part0, width: wide } : part0
          deck(decks, part, this.terrain, this.deckWalk.get(e.id), this.region.riverDrop ?? 0, e.bridge === true && this.structured(e),
            e.name !== undefined && (this.region.elevatedWalks ?? []).some((w) => w.name === e.name), underDeck(e.id), besideOf(e.id),
            carriageOf(e.id), paris && this.overTracks(e) ? trackAt : undefined, paris ? PARIS_DECK : undefined, !paris ? undefined : e.foot ? footClear(e.id) : onGroundStreet)
        }
      }
      const railColour = hexRgb(this.region.elevatedRailColour)
      const [rtx, rtz] = k.split(',').map(Number)
      const railRect = { x0: rtx * TILE, z0: rtz * TILE, x1: (rtx + 1) * TILE, z1: (rtz + 1) * TILE }
      // (a track inside a bridge's own outline rides that bridge's deck — the tram and the Petite Ceinture on Pont National: the bridge holds it up, and a viaduct's columns stood beside both quais under it)
      const parisViaduct = this.region.viaduct === 'paris' ? { stations: this.viaductStations, leaps: [...this.railLeaps.values(), ...[...this.outlines.values()].map((o) => o.ring)] } : undefined
      // (the métro's two tracks are two OSM ways 3.4 m apart: each draws its half of the one viaduct, given the other — render/bridges.ts metroViaduct)
      const tileRails = this.railsIn.get(k) ?? []
      for (const r of tileRails) railDeck(decks, r, this.terrain, railColour, railRect, parisViaduct && { ...parisViaduct, twins: tileRails })
      for (const [surface, out] of lidRoads) {
        if (out.triangles === 0) continue
        const m = new Mesh(`lidroad:${surface}:${k}`, this.scene)
        out.toVertexData().applyToMesh(m)
        m.material = surface === this.pkg.ground ? roadMaterial(this.scene, surface, this.roadAssets) : groundLayerMaterial(this.scene, this.roadAssets, surface, 'carriage')
        m.renderingGroupId = GROUP.road
        m.isPickable = false
        meshes.push(m)
      }
      if (decks.triangles > 0) {
        const m = new Mesh(`decks:${k}`, this.scene)
        decks.toVertexData().applyToMesh(m)
        const mat = cartoonMaterial(this.scene, 'cartoonDeck', false)
        mat.backFaceCulling = false
        m.material = mat
        m.renderingGroupId = GROUP.building
        m.isPickable = false
        meshes.push(m)
      }
    }

    /*
     * The furniture OSM mapped at points, in the region's own designs: a Guimard entrance and a Wallace
     * fountain in Paris, globe lamps over a New York stair. Each is turned to run along the nearest street.
     */
    const pf = this.region.pointFurniture
    const bikes = bikeDocks(hexRgb(pf.bikeColour))
    // (the kinds that belong on a pavement, never in a road or its median, whatever OSM says — Carriageways.noFurniture;
    // signals, tram and bus stops and métro entrances do stand in the middle of a road)
    // (from this tile and its neighbours: a stop near the edge of the tile stands by a street that may be in the next one)
    const pointKerb = new Carriageways(around.filter((e) => !this.raisedIds.has(e.id)))
    // (a stop sign or bus stop also keeps off a PEDESTRIAN street — Golden Gate Park's car-free drives, JFK Promenade and
    //  Music Concourse Drive, are highway=pedestrian, so pointKerb never saw them and OSM's stop nodes stood on their centre
    //  lines: owner, 2026-12-04, 37.772576 −122.466507. Their trails stay out: a footway is not a street)
    const signKerb = new Carriageways(around.filter((e) => !this.raisedIds.has(e.id)).map((e) => (e.foot && e.kind === 'pedestrian' ? { ...e, foot: false } : e)))
    const kerbOnly = new Set(['column', 'kiosk', 'billboard', 'postbox', 'hydrant', 'callbox', 'bikeshare', 'bikeparking', 'motoparking', 'fountain', 'litter', 'recycling', 'sanisette', 'crepes', 'glaces', 'souvenirs'])
    // (one billboard where OSM maps two a few metres apart — the two faces of one sign, or one sign twice: 14.6 m boards
    //  2-8 m apart stood through each other and fought — owner, 2026-10-06, "billboards have z fighting")
    const boards: { x: number; z: number }[] = []
    const standRows: { kind: string; x: number; z: number }[] = []
    const tramShelters: { x: number; z: number }[] = []
    const metroStairs = new Set<string>()
    let metroRings: { x: number; z: number }[][] | null = null
    const blockRings = (): { x: number; z: number }[][] => metroRings ??= (() => {
      const rs: { x: number; z: number }[][] = []
      for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
        for (const b of this.buildingsIn.get(key(ktx + dx, ktz + dz)) ?? []) if ((b.minHeight ?? 0) < 3) rs.push(unpackPoints(b.ring))
      }
      return rs
    })()
    // the Sanisettes round this tile, whose own taps OSM often maps as a drinking fountain beside them
    const sanisettesNear = (x: number, z: number): boolean => {
      const [tx, tz] = tileOf(x, z)
      for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
        for (const q of this.pointsIn.get(key(tx + dx, tz + dz)) ?? []) if (q.kind === 'sanisette' && Math.hypot(q.x - x, q.z - z) < 4) return true
      }
      return false
    }
    /*
     * MARKETS (render/market-stalls.ts): two rows of stalls facing each other across an aisle along `h`, wherever each
     * stall finds room, its seller behind the table and a customer or two in front (the standing bodies, `marketPeople`).
     */
    const stallPeople: Seat[] = []
    const stallFree = (x: number, z: number): boolean => !pointKerb.inside(x, z, 0.4) && !blockRings().some((r) => insideRing(r, x, z))
    const layStalls = (cx: number, cz: number, h: number, n: number, style: StallStyle, seed: number): void => {
      const ax = Math.sin(h), az = Math.cos(h)
      for (let i = 0; i < n; i++) {
        for (const side of [0, 1]) {
          const d = (i - (n - 1) / 2) * ROW_PITCH
          const off = (side - 0.5) * ROW_GAP
          const x = cx + ax * d + az * off, z = cz + az * d - ax * off
          if (!stallFree(x, z) || !stallFree(x + ax * 1.5, z + az * 1.5) || !stallFree(x - ax * 1.5, z - az * 1.5)) continue
          // (row 0 faces +x of the aisle, row 1 turned round to face it)
          const sh = side === 0 ? h : h + Math.PI
          const st = seed + i * 7 + side
          placeModel(furniture, marketStall(st, style), x, 0.15, z, sh)
          const fx = Math.cos(sh), fz = -Math.sin(sh), lx = Math.sin(sh), lz = Math.cos(sh)
          const at = (p: { x: number; z: number }, yaw: number): void => {
            const px = x + fx * p.x + lx * p.z, pz = z + fz * p.x + lz * p.z
            stallPeople.push({ x: px, y: this.terrain.heightAt(px, pz) + 0.15, z: pz, yaw })
          }
          const face = Math.atan2(fx, fz)                      // the way the stall's front looks
          at(STALL_SELLER, face + SELLER_YAW)
          STALL_CUSTOMERS.forEach((c, j) => { if (((st * 31 + j * 17) % 100) / 100 < CUSTOMER_CHANCE) at(c, face + Math.PI + SELLER_YAW + ((j - 1) * 0.3)) })
        }
      }
    }
    for (const m of this.handMarkets()) {
      if (key(...tileOf(m.x, m.z)) !== k) continue
      layStalls(m.x, m.z, m.bearing ?? this.streetBearing(m.x, m.z), m.n, m.style, Math.abs(Math.round(m.x * 13 + m.z * 29)))
    }
    yield 'points'
    for (const f of this.pointsIn.get(k) ?? []) {
      yield
      if (f.kind === 'market') {
        layStalls(f.x, f.z, this.streetBearing(f.x, f.z), 8 + Math.abs(Math.round(f.x * 13 + f.z * 29)) % 9, this.region.pointFurniture.parisStreet ? 'paris' : 'sf', Math.abs(Math.round(f.x * 13 + f.z * 29)))
        continue
      }
      /*
       * Paris's street (render/paris/street.ts): nothing in a building (OSM's sculptures are many in courtyards, some indoors
       * untagged) nor in a lane. A street market is a row of stalls along its street, wherever each stall finds room.
       */
      if (pf.parisStreet && PARIS_STREET.has(f.kind)) {
        const standsFree = (x: number, z: number): boolean => !pointKerb.inside(x, z, 0.4) && !blockRings().some((r) => insideRing(r, x, z))
        const seed = Math.abs(Math.round(f.x * 13 + f.z * 29))
        if (!standsFree(f.x, f.z)) continue
        if (FIGURE_KINDS.has(f.kind) && this.figureTaken(f.x, f.z)) continue
        const model = parisStreetModel(f.kind, seed)
        let bearing = this.streetBearing(f.x, f.z)
        /*
         * A SANISETTE's door, in its long side (local +x), opens onto the pavement, its back to the traffic: turned so +x points
         * away from the nearest carriageway (local +z stays along the street).
         */
        if (f.kind === 'sanisette') {
          const nr = pointKerb.near(f.x, f.z).sort((a, b) => a.d - b.d)[0]
          if (nr && nr.d < 25) {
            const sx = nr.s.bx - nr.s.ax, sz = nr.s.bz - nr.s.az
            const t = Math.max(0, Math.min(1, ((f.x - nr.s.ax) * sx + (f.z - nr.s.az) * sz) / (sx * sx + sz * sz || 1)))
            const ux = f.x - (nr.s.ax + sx * t), uz = f.z - (nr.s.az + sz * t)
            if (Math.hypot(ux, uz) > 0.1) bearing = Math.atan2(-uz, ux)
          }
        }
        if (model) placeModel(furniture, model, f.x, 0.15, f.z, bearing)
        continue
      }
      /*
       * A TRAM STOP: the region's shelter each side of its track, open to it (render/station-panels.ts); none at a cable
       * car's stop, none where the street leaves no room.
       */
      if (f.kind === 'tramstop') {
        const shelter = pf.busStop === 'paris' ? parisTramShelter : pf.busStop === 'muni' || pf.american ? sfTramShelter : null
        if (!shelter || !TRAM_SHELTER.on || this.off.has('furniture')) continue
        const [tx, tz] = tileOf(f.x, f.z)
        const segs: TramSeg[] = []
        for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) segs.push(...(this.tramsIn.get(key(tx + dx, tz + dz)) ?? []))
        const free = (x: number, z: number): boolean => !pointKerb.inside(x, z, TRAM_SHELTER.kerb) && !blockRings().some((r) => insideRing(r, x, z))
        const spots = tramShelterSpots(f.x, f.z, segs, free)
        // (a stop that got none, for the shots: [x, z, how many track pieces round it, 0])
        if (!spots.length && STATION_PANELS.length < 200) STATION_PANELS.push([Math.round(f.x), Math.round(f.z), segs.filter((q) => Math.hypot((q.ax + q.bx) / 2 - f.x, (q.az + q.bz) / 2 - f.z) < 30).length, 0])
        for (const [x, z, h] of spots) {
          if (tramShelters.some((q) => Math.hypot(q.x - x, q.z - z) < TRAM_SHELTER.apart)) continue
          tramShelters.push({ x, z })
          placeModel(furniture, shelter, x, 0.15, z, h)
          if (STATION_PANELS.length < 200) STATION_PANELS.push([Math.round(x * 10) / 10, Math.round(z * 10) / 10, Math.round(h * 100) / 100, 1])
        }
        continue
      }
      if (kerbOnly.has(f.kind) && skippedIf(pointKerb.whyNoFurniture(f.x, f.z), f.x, f.z, `osm ${f.kind}`)) continue
      if (f.kind === 'billboard') {
        if (boards.some((q) => Math.hypot(q.x - f.x, q.z - f.z) < 16)) continue
        boards.push({ x: f.x, z: f.z })
      }
      // a subway entrance a model draws itself (its `coversRaised` footprint): the open BART plazas on Mission Street
      if (f.kind === 'metro' && this.inCover(f.x, f.z)) continue
      const heading = this.streetBearing(f.x, f.z, f.kind === 'bikeshare' || f.kind === 'bikeparking' || f.kind === 'motoparking' || f.kind === 'column')
      /*
       * A ROW is long, and only its middle was asked about: at the corner of the Rue Malar and the Rue Saint-Dominique a row
       * of racks along one street stood out across the other (owner, 2026-10-30, 48.859468, 2.306296). As long as its
       * pavement lets it be, and none at all where even the shortest would reach a lane.
       */
      const rowOf = (n: number, pitch: number, least: number): number => {
        const ax = Math.sin(heading), az = Math.cos(heading)
        const fits = (m: number): boolean => [1, -1].every((s) => {
          const half = ((m - 1) * pitch) / 2 + 1
          return pointKerb.whyNoFurniture(f.x + s * ax * half, f.z + s * az * half) === null
        })
        for (let m = n; m >= least; m--) if (fits(m)) return m
        return 0
      }
      const row = f.kind === 'bikeparking' ? rowOf(5 + (Math.abs(Math.round(f.x * 11 + f.z * 7)) % 6), 0.9, 2)
        : f.kind === 'motoparking' ? rowOf(4 + (Math.abs(Math.round(f.x * 17 + f.z * 5)) % 7), 1, 2)
        : f.kind === 'bikeshare' && pf.bikeShare === 'velib' ? rowOf(18 + (Math.abs(Math.round(f.x * 7 + f.z * 13)) % 13), 0.8, 6) : 1
      if (!row) continue
      /*
       * OSM maps Paris's bike hoops and two-wheeler bays one node each — ~25,000 bike nodes in the centre, up to 30 in a
       * 50 m cell — and each node here draws a ROW of 5–10 hoops: rows stacked on rows, the kerb all bikes (owner, #293).
       * A node within a row's length of one already drawn is part of that same stand.
       */
      if (f.kind === 'bikeparking' || f.kind === 'motoparking') {
        const gap = f.kind === 'bikeparking' ? STAND_GAP_BIKE : STAND_GAP_MOTO
        if (standRows.some((q) => q.kind === f.kind && Math.hypot(q.x - f.x, q.z - f.z) < gap)) continue
        standRows.push({ kind: f.kind, x: f.x, z: f.z })
      }
      /*
       * NOT EVERY DRINKING FOUNTAIN (owner, 2026-11-03: "most of the drinking fountains and toilets are likely not on the street
       * - in a playground or park, or even inside a building"; "many of these are in fact on the side of a gray public toilet"):
       * none inside a building, and none within 4 m of a Sanisette — that is the toilet's own tap, which the Sanisette draws.
       */
      if (f.kind === 'fountain' && pf.parisStreet) {
        if (blockRings().some((r) => insideRing(r, f.x, f.z))) continue
        if (!f.wallace && sanisettesNear(f.x, f.z)) continue
      }
      // a Wallace fountain is the owner's model, one for all of them (render/paris/wallace.ts): the tile hands it its point.
      // Only the ones OSM tags as Wallace — 119 of the paris-centre bake's 1,273 drinking fountains; the rest are other
      // kinds of fountain and keep the tap (owner, 2026-11-03: "stick with the 119 wallace fountains")
      if (f.kind === 'fountain' && f.wallace && pf.fountain === 'wallace' && !this.off.has('furniture')) {
        this.wallace ??= new WallaceFountains(this.scene)
        const red = this.redWallace !== null && Math.hypot(this.redWallace.x - f.x, this.redWallace.z - f.z) < 6
        this.wallace.add(k, f.x, this.terrain.heightAt(f.x, f.z) + 0.15, f.z, heading, red)
        continue
      }
      const model = f.kind === 'metro'
        ? (pf.metro === 'guimard' && this.guimardAt && !this.guimardAt(f.x, f.z)
          // (a plain one now and then with RATP's lit panel at its closed end, a BART one with its poster: render/station-panels.ts)
          ? (hasStationPanel(f.x, f.z, STATION_PANEL.every.paris) ? parisEntrancePanel : parisEntrance)
          : pf.metro === 'bart' && hasStationPanel(f.x, f.z, STATION_PANEL.every.sf) ? bartEntrancePanel
          : ({ guimard: guimardEntrance, nyc: nycSubwayEntrance, cta: ctaEntrance, generic: genericEntrance, bart: bartEntrance })[pf.metro])
        : f.kind === 'fountain' ? drinkingTap
        : f.kind === 'column' ? morrisColumn
        : f.kind === 'kiosk' ? (pf.kiosk === 'paris' ? parisNewsstand : kiosk)
        // (Paris's Vélib': a long row, 18 to 30 docks, its length by the station's own place)
        : f.kind === 'bikeparking' ? (pf.bikeParking ? bikeParking(row, Math.round(f.x * 13 + f.z * 29)) : null)
        : f.kind === 'motoparking' ? (pf.motoParking ? motoParking(row, Math.round(f.x * 19 + f.z * 23)) : null)
        : f.kind === 'bikeshare' ? (pf.bikeShare === 'velib' ? velibStation(row, Math.round(f.x * 31 + f.z * 17)) : bikes)
        // the American street's (render/us-furniture.ts), in the regions that have one
        : pf.american && f.kind === 'stop' ? stopSign
        : pf.american && f.kind === 'postbox' ? uspsBox
        : f.kind === 'callbox' && pf.callBox ? (pf.callBox === 'nyc' ? nycFireAlarmBox : sfFireAlarmBox)
        : pf.american && f.kind === 'billboard' ? (o: MeshBuilder) => billboard(o, Math.round(f.x * 7 + f.z * 13))
        // Paris's own (render/paris/furniture.ts): the yellow La Poste box, the 8 m² panel for a billboard on the ground or a pole
        : pf.parisStreet && f.kind === 'postbox' ? laPosteBox
        : pf.parisStreet && f.kind === 'billboard' ? (o: MeshBuilder) => parisPanel(o, Math.round(f.x * 7 + f.z * 13))
        : f.kind === 'busstop' && pf.busStop ? (pf.busStop === 'muni' ? muniStop : pf.busStop === 'paris' ? (o: MeshBuilder) => parisBusStop(o, f.shelter ?? false, Math.round(f.x * 7 + f.z * 13)) : plainStop)
        : null          // (drawn elsewhere: tram stops' shelters above, hydrants along every pavement)
      /*
       * A street clock on its post (OSM amenity=clock, support=pole): the dark iron column, the drum head and its four
       * dials, which tell the real time (render/clocks.ts; owner, 2026-10-04 — Union Square's sidewalk clock).
       */
      if (f.kind === 'clock') {
        placeModel(furniture, streetClockPost, f.x, 0.15, f.z, heading)
        for (let q = 0; q < 4; q++) {
          const a = heading + (q * Math.PI) / 2
          clockFace(furniture, f.x + Math.sin(a) * 0.42, 0.15 + 4.1, f.z + Math.cos(a) * 0.42, Math.sin(a), Math.cos(a), 0.36,
            { rim: [0.12, 0.16, 0.13], out: 0.01 })
        }
        continue
      }
      if (!model) continue
      /*
       * A stop sign and a bus stop stand ON THE PAVEMENT, not in the road where OSM often puts the node. They were
       * pushed a fixed 5 m to one side, which on a wide street was still the traffic lane (owner, 2026-10-14: Muni's
       * flag pole "in the lane"); now the push is only for a node in a carriageway, and then onto the nearest pavement
       * (city/carriageways.ts `toPavement`).
       */
      const kerb = f.kind === 'stop' || f.kind === 'busstop' ? 5 : 0
      let px = f.x
      let pz = f.z
      if (kerb) {
        if (signKerb.inside(px, pz, 0.3)) { px += Math.cos(heading) * kerb; pz -= Math.sin(heading) * kerb }
        ;({ x: px, z: pz } = signKerb.toRoadside(px, pz))
      }
      /*
       * A billboard turned to run along the street is a thin edge to anyone riding up it, and only glimpsed at a
       * grazing angle riding past (owner, 2026-10-02: "billboards look really bad"). Real bulletins are angled to the
       * traffic: turned 35° off the street line, half toward each direction, the face reads from a block away and the
       * board overhangs the kerb by no more than its catwalk.
       */
      let turn = f.kind === 'billboard' ? (Math.round(f.x * 7 + f.z * 13) % 2 ? 1 : -1) * 0.61 : 0
      /*
       * A PARIS SHELTER runs along the kerb, its open side to the road (owner, 2026-10-30: "bus shelters are often perpendicular
       * to the road"): the model is long in x, and everything here is placed with local z along the street, so every one of them
       * stood across the pavement. Turned so local +z points at the nearest carriageway.
       */
      if (f.kind === 'postbox' && pf.parisStreet) {
        const nr = pointKerb.near(px, pz).sort((a, b) => a.d - b.d)[0]
        if (nr && nr.d < 25) {
          const sx = nr.s.bx - nr.s.ax, sz = nr.s.bz - nr.s.az
          const t = Math.max(0, Math.min(1, ((px - nr.s.ax) * sx + (pz - nr.s.az) * sz) / (sx * sx + sz * sz || 1)))
          const ux = px - (nr.s.ax + sx * t), uz = pz - (nr.s.az + sz * t)
          // (local +x to (ux, uz): the box's front, with its slot, to the pavement and the people on it)
          if (Math.hypot(ux, uz) > 0.1) turn = Math.atan2(-uz, ux) - heading
        }
      }
      if (f.kind === 'busstop' && pf.busStop === 'paris' && f.shelter) {
        const nr = pointKerb.near(px, pz).sort((a, b) => a.d - b.d)[0]
        if (nr) {
          const sx = nr.s.bx - nr.s.ax, sz = nr.s.bz - nr.s.az
          const t = Math.max(0, Math.min(1, ((px - nr.s.ax) * sx + (pz - nr.s.az) * sz) / (sx * sx + sz * sz || 1)))
          turn = Math.atan2(nr.s.ax + sx * t - px, nr.s.az + sz * t - pz) - heading
        } else turn = Math.PI / 2
      }
      /*
       * A SUBWAY ENTRANCE is big — BART's is 4.4 m wide and 13 m long, laid along the street — and OSM's node is its
       * middle: a node 3 m from the kerb put its outer half in the traffic lane (owner, 2026-10-15, Market at New
       * Montgomery: "metro station partially in road"). Moved away from the nearest carriageway until its whole outline
       * (its long side along the street, `heading`) is clear of every one.
       */
      // (Paris's open stairs only: a BART or Muni headhouse is a building of its own, placed by the clearances below)
      let stair = f.kind === 'metro' && pf.metro === 'guimard' ? this.metroStair(f.x, f.z) : null
      if (stair && blockRings().some((r) => insideRing(r, stair!.x, stair!.z))) stair = null
      if (stair) {
        if (metroStairs.has(stair.key)) continue
        metroStairs.add(stair.key)
        px = stair.x
        pz = stair.z
        turn = stair.heading - heading
      } else if (f.kind === 'metro') {
        const along = { x: Math.sin(heading), z: Math.cos(heading) }
        const across = { x: Math.cos(heading), z: -Math.sin(heading) }
        const corners = (cx: number, cz: number): { x: number; z: number }[] => [-1, 1].flatMap((a) => [-1, 1].map((c) =>
          ({ x: cx + along.x * a * 6.9 + across.x * c * 2.3, z: cz + along.z * a * 6.9 + across.z * c * 2.3 })))
        const inLane = (cx: number, cz: number): boolean => corners(cx, cz).some((q) => pointKerb.inside(q.x, q.z, 0.2))
        if (inLane(px, pz)) {
          // which way is away from the road: the side of the nearest carriageway the node is on
          const nr = pointKerb.near(px, pz).sort((a, b) => a.d - b.d)[0]
          const sgn = nr ? Math.sign((px - nr.s.ax) * across.x + (pz - nr.s.az) * across.z) || 1 : 1
          let moved = false
          for (let k = 1; k <= 20 && !moved; k++) {
            const cx = px + across.x * sgn * 0.5 * k, cz = pz + across.z * sgn * 0.5 * k
            if (!inLane(cx, cz)) { px = cx; pz = cz; moved = true }
          }
          if (!moved && skippedIf('road', px, pz, 'metro entrance')) continue
        }
        /*
         * …nor into a building (owner, 2026-10-16, Stockton at Washington: "a muni metro station halfway inside a
         * building", twice): the push off the road, or OSM's node on a narrow pavement, left half the headhouse in the
         * block. Slid along the street until it is clear of both, else not drawn — an entrance with no room for a
         * headhouse is one built into the building, which the building already is.
         */
        const inBlock = (cx: number, cz: number): boolean => [{ x: cx, z: cz }, ...corners(cx, cz)].some((q) => blockRings().some((r) => insideRing(r, q.x, q.z)))
        // OSM's node itself inside a building: the entrance is IN it (Chinatown–Rose Pak's headhouse is its own building)
        if (blockRings().some((r) => insideRing(r, f.x, f.z)) && skippedIf('building', f.x, f.z, 'metro entrance')) continue
        if (inBlock(px, pz)) {
          let found = false
          for (let k = 1; k <= 24 && !found; k++) {
            for (const sg of [1, -1]) {
              const cx = px + along.x * sg * 0.5 * k, cz = pz + along.z * sg * 0.5 * k
              if (!inBlock(cx, cz) && !inLane(cx, cz)) { px = cx; pz = cz; found = true; break }
            }
          }
          if (!found && skippedIf('building', px, pz, 'metro entrance')) continue
        }
      }
      if (f.kind === 'metro') this.metroSpot.set(`${f.x},${f.z}`, { x: px, z: pz, heading: heading + turn })
      if ((model === parisEntrancePanel || model === bartEntrancePanel) && STATION_PANELS.length < 200) STATION_PANELS.push([Math.round(px * 10) / 10, Math.round(pz * 10) / 10, Math.round((heading + turn) * 100) / 100])
      // (a Guimard ÉDICULE is a landmark of its own, drawn over the stair: render/paris/guimard-sites.ts `GUIMARD_EDICULES`)
      if (model === guimardEntrance && this.ediculeAt?.(px, pz)) continue
      placeModel(furniture, model, px, 0.15, pz, heading + turn)
      // and beside a Paris entrance, its totem: the yellow M in its ring on a post, what a rider sees from down the street
      // (not beside one of Guimard's own, which carries its METROPOLITAIN board instead)
      if (f.kind === 'metro' && pf.metro === 'guimard' && !this.guimardAt?.(f.x, f.z)) {
        // (beyond the closed end of one set on its stair, clear of the stairwell's walls)
        const th = stair ? heading + turn + Math.PI : heading, tr = stair ? 3.4 : 2.5
        const tx = px + Math.sin(th) * tr, tz = pz + Math.cos(th) * tr
        if (!pointKerb.inside(tx, tz, 0.3)) placeModel(furniture, metroTotem, tx, 0.15, tz, heading + Math.PI / 2)
      }
    }

    /*
     * Lamps on the walls, where the region hangs them there (Paris): on every street-facing wall long
     * enough to carry one, one every sixteen metres or so, at first-floor height.
     */
    if (this.region.furniture.wallLamps) {
      for (const b of this.buildingsIn.get(k) ?? []) {
        if ((b.minHeight ?? 0) > 2) continue
        // under the roofline of a low building, and none at all on a single-storey one — a lantern on a
        // bracket above a shop's parapet is a lantern standing on the roof
        const top = b.height ?? (b.levels ? b.levels * 3.3 : 12)
        if (top < 5.2) continue
        // (the console's plate ~5 m up, its lantern standing on the arm's end, under the cornice of a low building)
        const lampY = Math.min(WALL_LAMP_Y, top - 1.6)
        const ring = unpackPoints(b.ring)
        for (let i = 0; i < ring.length; i++) {
          const a = ring[i]
          const c = ring[(i + 1) % ring.length]
          const ex = c.x - a.x
          const ez = c.z - a.z
          const len = Math.hypot(ex, ez)
          if (len < 8) continue
          // the ring is anticlockwise, so the outward normal of a→c is (ez, −ex)
          const nx = ez / len
          const nz = -ex / len
          if (!facesStreet(this.streets, (a.x + c.x) / 2, (a.z + c.z) / 2, nx, nz)) continue
          const n = Math.max(1, Math.floor(len / WALL_LAMP_PITCH))
          for (let j = 0; j < n; j++) {
            const t = (j + 0.5) / n
            placeModel(furniture, this.region.roadPaint === 'paris' ? parisWallLamp : wallLamp, a.x + ex * t + nx * 0.02, lampY, a.z + ez * t + nz * 0.02, Math.atan2(nx, nz))
          }
        }
      }
    }

    /*
     * WILD POSTING (render/wild-posting.ts): bill rows and flyer patches on a few street walls of everyday buildings,
     * Paris and SF — more where the ground floor has no shop windows to keep clear.
     */
    if ((this.region.roadPaint === 'paris' || this.region.furniture.clutter) && !this.off.has('furniture')) {
      for (const b of this.buildingsIn.get(k) ?? []) {
        if ((b.minHeight ?? 0) > 0.5 || b.partOf != null || !WILD_STYLES.has(b.style)) continue
        if ((b.height ?? (b.levels ? b.levels * 3.3 : 12)) < 3) continue
        const ring = unpackPoints(b.ring)
        for (let i = 0; i < ring.length; i++) {
          const a = ring[i], c = ring[(i + 1) % ring.length]
          const ex = c.x - a.x, ez = c.z - a.z
          const len = Math.hypot(ex, ez)
          if (len < WILD.minWall) continue
          const r = ((Math.imul((b.id * 131 + i) ^ 0x5bd1e995, 0x85ebca6b) >>> 0) % 10007) / 10007
          if (r >= (b.noShops ? WILD.rateBlank : WILD.rate) * (this.region.roadPaint === 'paris' ? 1 : WILD.sfBoost)) continue
          const nx = ez / len, nz = -ex / len
          const t = WILD.margin + (r * 7919 % 1) * (1 - 2 * WILD.margin)
          const px = a.x + ex * t, pz = a.z + ez * t
          if (!facesStreet(this.streets, px, pz, nx, nz)) continue
          placeModel(furniture, WILD_MODELS[(b.id + i) % WILD_MODELS.length], px, 0, pz, Math.atan2(nx, nz))
          if (WILD_PLACED.length < 400) WILD_PLACED.push([Math.round(px * 10) / 10, Math.round(pz * 10) / 10, Math.round(Math.atan2(nx, nz) * 100) / 100, (b.id + i) % WILD_MODELS.length])
        }
      }
    }

    offDeck = null
    const tileLamps = LAMP_SINK.get(furniture)
    if (furniture.triangles > 0 && !this.off.has('furniture')) {
      const m = new Mesh(`street:${k}`, this.scene)
      drapeRigid(furniture, this.terrain)
      furniture.toVertexData().applyToMesh(m)
      // the static variant: street furniture is baked into the tile, not instanced
      m.material = cartoonMaterial(this.scene, 'cartoonStatic', false)
      m.renderingGroupId = GROUP.building
      meshes.push(m)
      // the lamps' pools of light and halos, after dark (render/lamp-glow.ts)
      const glow = tileLamps && lampGlowMesh(`lampglow:${k}`, this.scene, tileLamps, (x, z) => this.terrain.heightAt(x, z), GROUP.building)
      if (glow) meshes.push(glow)
      // the street ads, a textured mesh beside the furniture that carries them
      if (furniture.affiches.length) meshes.push(...afficheMeshes(`affiches:${k}`, this.scene, furniture.affiches, this.region.id, (x, z) => this.terrain.heightAt(x, z), GROUP.building))
      // the street clocks' hands, on the same ground as the dials they turn over
      if (furniture.clocks.length) {
        for (const c of furniture.clocks) c.y += this.terrain.heightAt(c.x, c.z)
        this.clockHands.raise(furniture.clocks, m, `street:${k}`)
      }
    }
    this.marketPeople?.setTile(k, stallPeople)

    const byStyleSpans = new Map<StyleId, [number, number][]>()
    const byStyle = new Map<StyleId, MeshBuilder>()
    // ivy over select buildings' walls (render/building-ivy.ts), in the cartoon foliage surface, at absolute heights
    const ivy = new MeshBuilder()
    const sunOff = shadowOffset(DAYLIGHT.sun)
    yield 'buildings'
    for (const b0 of this.buildingsIn.get(k) ?? []) {
      yield 'building'
      // a `building:part` of a bridge a landmark draws itself (BUGS.md #211)
      if (this.coversBuilding(b0)) continue
      // a suburban house is drawn by its own layer (render/paris-houses.ts), where the game has added it
      if (this.housesLayer && isParisHouse(b0)) continue
      // curves as chords a bay or more long: a hemicycle mapped in 3 m pieces had no wall wide enough for one
      // window (the Institut de France's wings were blank)
      const ring = simplifyRing(unpackPoints(b0.ring)) as Ring
      // (a thin footprint with a guessed height is a shed, not a tower: render/sliver.ts)
      const b = sliverTamed(b0, ring)
      /*
       * A building stands on a LEVEL pad, at the ground height under the middle of its footprint. Draping
       * its walls the way the road is draped would shear them: a terraced block on a San Francisco hill
       * would lean, and its windows with it. Real buildings on a slope are cut into it, which is what a pad
       * is — and it puts a small step at the door, which is also what happens.
       */
      /*
       * The pad's floor is a LOW PERCENTILE of the ground under the footprint, not its minimum (BUGS.md
       * #206d). A minimum is precisely the statistic that degrades as sampling gets finer: a 20 m grid puts
       * about three samples under a typical footprint and a 4 m grid about thirty, and the minimum of
       * thirty samples of a real surface — which at 4 m carries kerbs, area steps and tree mounds — sits
       * systematically lower than the minimum of three. Every building would sink and grow a taller plinth
       * on its downhill side, worse the bigger the footprint and the steeper the hill.
       *
       * MEASURED on 7 481 buildings across the steep grid from Nob Hill to the waterfront, comparing the
       * shipped 20 m grid with a zoom-15 4 m one: under a raw minimum the base sinks by a mean of 0.63 m,
       * p90 1.77 m, p99 3.34 m and worst 10.27 m. The 15th percentile of the outline takes that to a mean
       * of 0.37 m, p90 1.52 m, p99 2.92 m — it removes about 40%, which is the part that WAS sampling
       * noise. The rest is the two surfaces genuinely disagreeing about where the ground is, and no
       * statistic should remove that; the finer one is the better measurement.
       *
       * The intent is kept — the building meets the ground low, not at its average — without inheriting the
       * noise floor. A ring with under eight samples keeps the true minimum: there is no distribution to
       * take a percentile of, and those are the footprints where the minimum was never the problem.
       */
      /*
       * The walls start at the LOWEST ground the footprint touches, not at the pad. On a hill the downhill
       * side of a level pad hangs in the air, and a street of buildings on plinths with daylight under them
       * is worse than no terrain at all. Starting low buries the difference in the hillside, which is what
       * a real building cut into a slope does.
       */
      /*
       * EXPLICIT Z (map format v3): a baked city says where each building's walls start (`baseY`), and the
       * renderer takes it rather than sampling the ground. A v2 city has none and is placed exactly as before.
       * `?zcheck=1` computes the old way too and records how far the two disagree (window.__zcheck).
       */
      let foot: number
      let pad: number
      if (b.baseY === undefined) {
        ({ foot, pad } = buildingFooting(ring, (x, z) => this.terrain.heightAt(x, z)))
      } else {
        foot = b.baseY
        let cx = 0
        let cz = 0
        for (const q of ring) { cx += q.x; cz += q.z }
        pad = this.terrain.heightAt(cx / ring.length, cz / ring.length)
        if (ZCHECK) zcheck(b.id, foot, buildingFooting(ring, (x, z) => this.terrain.heightAt(x, z)).foot)
      }
      // (`?labels=1`: a building with a street-photo label is drawn as the label says — src/city/appearance.ts)
      // (…and a fuel canopy, a station shop or a car wash, which the map names outright, from its recipe — city/specials.ts)
      const special = specialFor(b.id)
      const look = handLook(b.id, special ? specialLook(special, LOOKS_ON ? lookFor(b.id, b.style) : null) : LOOKS_ON ? lookFor(b.id, b.style) : null)
      // (a region with a post-war palette of its own draws its baked modern boxes as that: Paris, facade.ts PostwarDress)
      const styleId = (look?.style ?? b.style) === 'bauhaus' && !look?.style && this.region.palettes.parismodern ? 'parismodern' : look?.style ?? b.style
      // (a label's storey count wins, and the walls are kept within what that many storeys can be: a one-storey shop the
      //  map calls 12 m — its billboard — was drawn with two rows of windows)
      const lv = look?.levels
      // (and the count holds: `stretch` keeps it however the height stretches the storeys)
      const height0 = lv && b.height ? Math.min(Math.max(b.height, lv * 2.9), lv * 3.3 + 0.8) : b.height
      // (a raised deck through the footprint: the building stands under it, render/deck-cap.ts)
      const height = height0 !== undefined ? capUnderDecks(b.ring, height0, b.minHeight ?? 0, foot, this.nearEdges) : height0
      // (a pump canopy's edge is a fascia a metre deep, whatever thin slab the map gives it)
      const minHeight = special?.part === 'canopy' && b.minHeight && b.height ? Math.min(b.minHeight, b.height - 0.9) : snappedMinHeight(b, k, this.buildingsIn)
      /*
       * THE MANSARD IS A STOREY (owner, 2026-11-05: "six floors plus an occupiable mansard roof … shows as 7 levels"): Paris
       * counts the lived-in mansard in building:levels, and the height runs to the ridge. The roof draws that storey, so the
       * walls take one storey fewer and stop at the eaves — they had all seven, a mansard on top made eight.
       */
      const attic = !lv && !b.stretch && this.region.roadPaint === 'paris' && ATTIC.roofs.includes(b.roof) && b.roofHeight >= ATTIC.minRoof &&
        (b.levels ?? 0) >= ATTIC.minLevels && ATTIC.styles.includes(styleId) && height !== undefined && height - (minHeight ?? 0) - b.roofHeight >= ATTIC.minWalls
      // (#261: ground + at most MAXWALL storeys under the mansard — ground + 4, the mansard the sixth, however tall the OSM height;
      //  a wall too tall for that many storeys of MAXSTOREY m keeps more. `stretch` holds the count against planFacade's re-fit.)
      const atticN = attic ? Math.min(b.levels! - 1, Math.max(2, 1 + Math.round((height! - (minHeight ?? 0) - b.roofHeight - ATTIC.ground) / ATTIC.storey))) : 0
      const atticCap = attic ? Math.max(ATTIC.maxWalls, Math.ceil(1 + (height! - (minHeight ?? 0) - b.roofHeight - ATTIC.ground) / ATTIC.maxStorey)) : 0
      const plan = planFacade(styleId, b.id, attic
        ? { levels: Math.min(atticN, atticCap), stretch: atticN > atticCap,
            height: height! - b.roofHeight, minHeight, noShops: b.noShops, attic: true }
        : { levels: lv ?? b.levels, height, minHeight, stretch: b.stretch || !!lv, noShops: b.noShops },
        b.palette ? [b.palette] : areaPalettes(ring[0].x, ring[0].z, styleId) ?? this.region.palettes[styleId], look ?? undefined)
      // Paris has no outside fire escapes (owner, 2026-11-16, PARIS_BUGS #169): the brick and tenement draws are San Francisco's
      if (this.region.roadPaint === 'paris') plan.noFireEscape = true
      // Paris colour grade (render/paris-grade.ts): tan walls toward cream, slate roofs lighter, whatever the colour's source
      const parisRoof = this.region.roadPaint === 'paris' ? gradeRoof(b.roofColour) : b.roofColour
      if (this.region.roadPaint === 'paris') plan.palette = gradePalette(plan.palette)
      const out = byStyle.get(styleId) ?? new MeshBuilder()
      byStyle.set(styleId, out)
      if (this.pickable) {
        const spans = (byStyleSpans.get(styleId) ?? byStyleSpans.set(styleId, []).get(styleId)!)
        spans.push([out.indices.length / 3, b.id])
      }
      const streetOf = (i: number): StreetFacing | null => {
        // the ring is anticlockwise, so the outward normal of a→c is (ez, −ex)
        const a = ring[i]
        const c = ring[(i + 1) % ring.length]
        const len = Math.hypot(c.x - a.x, c.z - a.z) || 1
        /*
         * Generous reach: a boulevard's shops stand behind a wide pavement and often a cycle track. And a
         * street is a main street by its NAME: Rue Saint-Antoine is mapped in pieces — side carriageways as
         * "residential", a cycle track — whose kinds alone would leave its cafés without their awnings.
         */
        if (!this.awningStreets) {
          const mainNames = new Set(this.nearEdges.filter((e) => MAIN_STREETS.has(e.kind) && e.name).map((e) => e.name))
          const road = this.nearEdges.filter((e) => !e.foot)
          this.awningStreets = streetIndex(road, 8)
          this.mainStreets = streetIndex(road.filter((e) => MAIN_STREETS.has(e.kind) || (e.name && mainNames.has(e.name))), 10)
        }
        const nx = (c.z - a.z) / len
        const nz = -(c.x - a.x) / len
        const rate = this.region.awnings ?? 0.3
        const rise = this.terrain.heightAt((a.x + c.x) / 2 + nx * 2, (a.z + c.z) / 2 + nz * 2) - (0.16 + foot)
        // sampled along the wall, not only at its middle: a block-long facade's midpoint can be further
        // from the street's indexed segments than the search looks
        const n = Math.max(1, Math.min(8, Math.round(len / 12)))
        const t = (k: number): [number, number] => {
          const f = (k + 0.5) / n
          return [a.x + (c.x - a.x) * f, a.z + (c.z - a.z) * f]
        }
        const pavement = (): number | null => pavementDepth(this.awningStreets!, (a.x + c.x) / 2, (a.z + c.z) / 2, nx, nz)
        // an ALLEY in front — the way's centre within 2.6 m of the wall, about five metres between the walls: no shops
        const centre = centreDistance(this.awningStreets!, (a.x + c.x) / 2, (a.z + c.z) / 2, nx, nz)
        if (centre !== null && centre < 2.6) return { rate: 0, main: false, rise, pavement: pavement(), alley: true }
        for (let k = 0; k < n; k++) if (facesStreet(this.mainStreets!, ...t(k), nx, nz)) return { rate, main: true, rise, pavement: pavement() }
        for (let k = 0; k < n; k++) if (facesStreet(this.awningStreets, ...t(k), nx, nz)) return { rate: rate * 0.35, main: false, rise, pavement: pavement() }
        return null
      }
      // (each wall as drawn, for the shop signs: signs.ts `slotFor`)
      const drawn: DrawnWall[] = []
      DRAWN_WALLS.set(b.id, drawn)
      ;(this.drawnIn.get(k) ?? this.drawnIn.set(k, []).get(k)!).push(b.id)
      recordWalls(drawn)
      setWallGround(this.off.has('bury') ? null : this.groundAtWall)
      buildBuilding(out, ring, plan, this.atlas, b.id, 0.16 + foot,
        // (a label's roof: a gable, a hip or a mansard is most of a small building's outline against the sky)
        // (a pitched roof the map calls flat has no height of its own: `||`, not `??` — the bake's 0 drew a mansard as nothing)
        look?.roof ? { shape: look.roof, height: (look.roof !== 'flat' && b.roofHeight) || Math.min(4, 1.2 + plan.height * 0.18), direction: b.roofDirection, colour: parisRoof }
          : { shape: b.roof, height: b.roofHeight, direction: b.roofDirection, colour: parisRoof, walled: this.region.roadPaint === 'paris' },
        // (a label's dormers, or none where it saw none)
        look?.dormers !== undefined && this.region.roofscape ? { ...this.region.roofscape, dormers: look.dormers }
          : look?.dormers ? { chimneys: false, dormers: true } : this.region.roofscape, streetOf, this.off.has('courts') ? [] : (b.holes ?? []).map(unpackPoints), special?.part === 'canopy' ? () => [] : this.archesFor(b, ring, plan.height))
      recordWalls(null)
      setWallGround(null)
      // a label's sign, read off the photograph, over the ground floor of its longest street wall (`?labels=1`)
      // a pump canopy's columns: a pair or a row down its long axis, from the ground to its underside
      if (special?.part === 'canopy' && minHeight && minHeight > 1.5) {
        let cx = 0, cz = 0
        for (const q of ring) { cx += q.x; cz += q.z }
        cx /= ring.length; cz /= ring.length
        // the long axis: the ring's longest edge
        let ax = 1, az = 0, long = 0
        for (let i = 0; i < ring.length; i++) {
          const a = ring[i], c = ring[(i + 1) % ring.length]
          const l = Math.hypot(c.x - a.x, c.z - a.z)
          if (l > long) { long = l; ax = (c.x - a.x) / l; az = (c.z - a.z) / l }
        }
        const n = Math.max(2, Math.min(4, Math.round(long / 7)))
        const col = planFacade('bauhaus', b.id ^ 0xc01, { levels: 1, height: minHeight, stretch: true },
          [{ wall: '#d9d8d3', trim: '#bdbcb7', roof: '#9a9994', accent: '#9a9994' }], { dress: { blank: true, cap: 'plain' } })
        for (let k = 0; k < n; k++) {
          const t = (k / (n - 1) - 0.5) * Math.max(0, long - 3)
          const px = cx + ax * t, pz = cz + az * t, r = 0.24
          buildBuilding(out, [{ x: px - r, z: pz - r }, { x: px + r, z: pz - r }, { x: px + r, z: pz + r }, { x: px - r, z: pz + r }],
            col, this.atlas, b.id ^ k, 0.16 + foot, { shape: 'flat', height: 0, colour: [0.6, 0.6, 0.58] })
        }
      }
      if (!this.off.has('ivy') && !special && (minHeight ?? 0) < 0.5 && hasIvy(b.id, styleId)) {
        buildingIvy(ivy, b.id, styleId, ring, 0.16 + foot, plan.height, !!b.noShops, (i) => streetOf(i) !== null, (x, z) => this.terrain.heightAt(x, z),
          (x, z) => !blockRings().some((r) => insideRing(r, x, z)))
      }
      if (look?.sign) {
        // on the walls the building shows the street, by the same test its shopfront and bays were drawn with (render/
        // buildings.ts `fronts`): the longest street index wall was not always the photographed one (an auto shop's sign
        // went round the side). One sign a wall, at most two.
        const roles = fronts(ring, ring.map((_, i) => streetOf(i)))
        const walls = ring.map((_, i) => i).filter((i) => roles[i].face)
          .map((i) => ({ i, len: Math.hypot(ring[(i + 1) % ring.length].x - ring[i].x, ring[(i + 1) % ring.length].z - ring[i].z) }))
          .filter((w) => w.len > 3).sort((p, q) => q.len - p.len).slice(0, 2)
        for (const { i: best, len } of walls) {
          const a = ring[best], c = ring[(best + 1) % ring.length]
          const nx = (c.z - a.z) / len, nz = -(c.x - a.x) / len
          const m = flatSignMesh(this.scene, {
            spec: { type: 'flat', text: look.sign, h: 0.42, face: 'grotesque', weight: 'bold', colour: [0.97, 0.96, 0.92], panel: [0.12, 0.12, 0.13], lit: 'none', w: Math.min(len * 0.8, 9) },
            // (just over the ground floor — on a one-storey shop that is above its roof, so on the fascia below the top)
            x: (a.x + c.x) / 2, y: 0.16 + foot + Math.min(plan.storeys[0].y1 + 0.45, plan.height - 0.55), z: (a.z + c.z) / 2, heading: Math.atan2(nx, nz),
          }, `labelsign:${b.id}:${best}`)
          if (m) { m.renderingGroupId = GROUP.building; meshes.push(m) }
        }
      }
      // the shadow this building throws across the street, as geometry; see shadows.ts
      if (!this.off.has('shadows')) {
        addShadow(shadows, ring, plan.height + b.roofHeight * 0.6 + (pad - foot), sunOff, SHADOW_Y, shadowSkirts)
      }
    }

    if (shadows.triangles > 0) {
      const m = new Mesh(`shadow:${k}`, this.scene)
      yield* this.terrain.drapeSteps(shadows.positions)
      shadows.toVertexData().applyToMesh(m)
      m.material = shadowMaterial(this.scene)
      // after the ground and its markings, before nothing: a shadow multiplies whatever it lands on
      m.renderingGroupId = GROUP.walk
      m.isPickable = false
      meshes.push(m)
    }
    if (shadowSkirts.triangles > 0) {
      const m = new Mesh(`shadow:soft:${k}`, this.scene)
      yield* this.terrain.drapeSteps(shadowSkirts.positions)
      shadowSkirts.toVertexData().applyToMesh(m)
      m.material = softShadowMaterial(this.scene)
      m.renderingGroupId = GROUP.walk
      m.isPickable = false
      meshes.push(m)
    }
    if (ivy.triangles > 0 && !this.off.has('buildings')) {
      const m = new Mesh(`ivy:${k}`, this.scene)
      ivy.toVertexData().applyToMesh(m)
      m.material = cartoonMaterial(this.scene, 'cartoonStatic', false)
      m.renderingGroupId = GROUP.building
      meshes.push(m)
    }
    yield
    for (const [style, out] of byStyle) {
      yield 'style'
      if (this.off.has('buildings')) break
      const m = new Mesh(`b:${style}:${k}`, this.scene)
      out.toVertexData().applyToMesh(m)
      if (this.pickable) m.metadata = { buildingSpans: byStyleSpans.get(style) ?? [] }
      m.material = facadeMaterial(this.scene, style, this.assets)
      m.renderingGroupId = GROUP.building
      meshes.push(m)
    }

    /*
     * Everything in a tile is static and nothing picks it, so the CPU copy of its vertex data that Babylon
     * keeps after upload is dead weight — and in the Marais it was 1.2 GB of plain JS number arrays for the
     * buildings alone (9 M vertices), enough to run the tab out of memory.
     */
    yield
    for (const m of meshes) {
      yield
      m.isPickable = this.pickable
      if (!this.pickable) m.geometry?.clearCachedData()
    }
    this.tiles.set(k, { meshes, layers: new Map() })
  }

  /**
   * The streets in and around the rider's tile — what the traffic and the crowd populate. Handing them the
   * same buckets the renderer uses keeps the two in step: a car never appears on a street that has not been
   * built, and never survives on one that has been dropped.
   */
  /**
   * One set of lights per junction. A mapped signal node is near several graph nodes — the junction itself,
   * the node where a crossing meets the road a few metres in, a dual carriageway's second node — and every
   * one of them was getting lights on every arm: a thicket of poles inside the junction. So a two-arm node
   * keeps its lights only as a mid-block crossing, well clear of any real junction, and among light-bearing
   * nodes within 18 m of each other only the one with the most roads keeps them. The same goes for the
   * three-carriageway rule, so a dual-carriageway crossroads drawn as four nodes gets one set, not four.
   */
  /** The bearing of the nearest carriageway to a point, so furniture stands along the street, not across it. */
  /** the passages, bucketed by 50 m cell, built on first use */
  private passageGrid: Map<string, PackedEdge[]> | null = null
  private passageFor: PackedEdge[] | null = null
  /** the edges round the tile being built */
  private nearEdges: PackedEdge[] = []

  /** The passages through a world footprint, as deck ways for a landmark to carve (Landmarks.passagesFor). */
  passageWaysThrough(ring: { x: number; z: number }[]): { name: string; width: number; pts: [number, number, number][] }[] {
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    const inRing = (x: number, z: number): boolean => {
      let o = false
      for (let i = 0, j = ring.length - 1; i < ring.length; j = i++) if ((ring[i].z > z) !== (ring[j].z > z) && x < ((ring[j].x - ring[i].x) * (z - ring[i].z)) / (ring[j].z - ring[i].z) + ring[i].x) o = !o
      return o
    }
    const out: { name: string; width: number; pts: [number, number, number][] }[] = []
    for (const e of this.nearEdges) {
      if (!e.passage || e.bridge || e.tunnel) continue
      const p = e.points
      let hit = false
      for (let i = 2; i < p.length && !hit; i += 2) {
        const L = Math.hypot(p[i] - p[i - 2], p[i + 1] - p[i - 1]), n = Math.max(1, Math.ceil(L / 2))
        for (let k = 0; k <= n && !hit; k++) {
          const x = p[i - 2] + ((p[i] - p[i - 2]) * k) / n, z = p[i - 1] + ((p[i + 1] - p[i - 1]) * k) / n
          if (x > x0 && x < x1 && z > z0 && z < z1 && inRing(x, z)) hit = true
        }
      }
      if (!hit) continue
      const pts: [number, number, number][] = []
      for (let i = 0; i < p.length; i += 2) pts.push([p[i], p[i + 1], e.heights?.[i / 2] ?? this.terrain.heightAt(p[i], p[i + 1])])
      out.push({ name: e.name ?? `edge ${e.id}`, width: Math.max(3, e.width + 2 * (e.walk ?? 0)), pts })
    }
    return out
  }

  /** Where passages cut arches through this building's walls (render/passages.ts), as a per-wall lookup. */
  private archesFor(b: PackedBuilding, ring: { x: number; z: number }[], height: number): ((i: number) => Arch[]) | undefined {
    if (!this.passageGrid || this.passageFor !== this.nearEdges) {
      this.passageGrid = new Map()
      this.passageFor = this.nearEdges
      for (const e of this.nearEdges) {
        if (!e.passage) continue
        const seen = new Set<string>()
        for (let i = 0; i < e.points.length; i += 2) {
          const k = `${Math.floor(e.points[i] / 50)},${Math.floor(e.points[i + 1] / 50)}`
          if (seen.has(k)) continue
          seen.add(k)
          ;(this.passageGrid.get(k) ?? this.passageGrid.set(k, []).get(k)!).push(e)
        }
      }
    }
    if ((b.minHeight ?? 0) > 0.5) return undefined
    const near = new Set<PackedEdge>()
    for (const q of ring) {
      for (let dx = -1; dx <= 1; dx++) for (let dz = -1; dz <= 1; dz++) {
        for (const e of this.passageGrid.get(`${Math.floor(q.x / 50) + dx},${Math.floor(q.z / 50) + dz}`) ?? []) near.add(e)
      }
    }
    if (near.size === 0) return undefined
    const byWall = passageArches(ring, height, [...near])
    return byWall.size === 0 ? undefined : (i) => byWall.get(i) ?? []
  }

  /** the bearing of the nearest carriageway — or, with `pedestrian`, of a pedestrian street too (a dock or
   * stand in one follows it, not the road crossing its end: BUGS.md #17, Rue Tiron) */
  /** The OSM stair flight a metro entrance at (x, z) opens onto (METRO_STAIR_SNAP): its middle, the heading down it, and a key for it. */
  private metroStair(x: number, z: number): { x: number; z: number; heading: number; key: string } | null {
    if (!(METRO_STAIR_SNAP > 0)) return null
    const [tx, tz] = tileOf(x, z)
    // only where OSM maps the stairwell itself, as retaining walls: there the street-turned entrance cuts through them (most
    // entrances have a steps way too, and stand well enough at their node — 962 of paris-centre's 1 113 would have moved)
    const R = METRO_STAIR_SNAP + 4
    let well = false
    for (let dx = -1; dx <= 1 && !well; dx++) {
      for (let dz = -1; dz <= 1 && !well; dz++) {
        for (const w of this.railingsOf(key(tx + dx, tz + dz))) {
          if (w.retaining === undefined) continue
          const [a, b] = w.pts, sx = b.x - a.x, sz = b.z - a.z
          const t = Math.max(0, Math.min(1, ((x - a.x) * sx + (z - a.z) * sz) / (sx * sx + sz * sz || 1)))
          if (Math.hypot(a.x + sx * t - x, a.z + sz * t - z) < R) { well = true; break }
        }
      }
    }
    if (!well) return null
    let best: { x: number; z: number; heading: number; key: string } | null = null
    let bd = METRO_STAIR_SNAP
    for (let dx = -1; dx <= 1; dx++) {
      for (let dz = -1; dz <= 1; dz++) {
        for (const e of this.edgesIn.get(key(tx + dx, tz + dz)) ?? []) {
          if (e.kind !== 'steps') continue
          for (let i = 2; i < e.points.length; i += 2) {
            const ax = e.points[i - 2], az = e.points[i - 1], bx = e.points[i], bz = e.points[i + 1]
            const sx = bx - ax, sz = bz - az, l2 = sx * sx + sz * sz
            if (l2 < METRO_STAIR_LEN[0] ** 2 || l2 > METRO_STAIR_LEN[1] ** 2) continue
            const t = Math.max(0, Math.min(1, ((x - ax) * sx + (z - az) * sz) / l2))
            const d = Math.hypot(ax + sx * t - x, az + sz * t - z)
            if (d >= bd) continue
            bd = d
            // local +z, the open end, toward the end nearer the node
            const toA = Math.hypot(ax - x, az - z) < Math.hypot(bx - x, bz - z)
            best = { x: (ax + bx) / 2, z: (az + bz) / 2, heading: toA ? Math.atan2(-sx, -sz) : Math.atan2(sx, sz), key: `${ax},${az},${bx},${bz}` }
          }
        }
      }
    }
    return best
  }

  streetBearing(x: number, z: number, pedestrian = false): number {
    const [tx, tz] = tileOf(x, z)
    let best = Infinity
    let heading = 0
    for (let dx = -1; dx <= 1; dx++) {
      for (let dz = -1; dz <= 1; dz++) {
        for (const e of this.edgesIn.get(key(tx + dx, tz + dz)) ?? []) {
          if (e.foot && !(pedestrian && e.kind === 'pedestrian')) continue
          for (let i = 2; i < e.points.length; i += 2) {
            const ax = e.points[i - 2], az = e.points[i - 1], bx = e.points[i], bz = e.points[i + 1]
            const sx = bx - ax, sz = bz - az
            const l2 = sx * sx + sz * sz || 1
            const t = Math.max(0, Math.min(1, ((x - ax) * sx + (z - az) * sz) / l2))
            const d = Math.hypot(x - ax - sx * t, z - az - sz * t)
            if (d < best) { best = d; heading = Math.atan2(sx, sz) }
          }
        }
      }
    }
    return heading
  }

  edgesNear(x: number, z: number): number[] {
    const [cx, cz] = tileOf(x, z)
    const out: number[] = []
    for (let dz = -1; dz <= 1; dz++) {
      for (let dx = -1; dx <= 1; dx++) {
        const got = this.edgesIn.get(key(cx + dx, cz + dz))
        if (got) for (const e of got) out.push(e.id)
      }
    }
    return out
  }

  /** the streets and paths of the tiles round (x, z), whole (render/birds.ts places its flocks on them) */
  edgeObjectsNear(x: number, z: number): PackedEdge[] {
    const [cx, cz] = tileOf(x, z)
    const out: PackedEdge[] = []
    for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) for (const e of this.edgesIn.get(key(cx + dx, cz + dz)) ?? []) out.push(e)
    return out
  }

  /** the bake's trees within r of (x, z): where they stand and how tall (render/birds.ts perches on them) */
  treesNear(x: number, z: number, r: number): { x: number; z: number; height: number }[] {
    const [cx, cz] = tileOf(x, z)
    const out: { x: number; z: number; height: number }[] = []
    for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) {
      const t = this.plantingsIn.get(key(cx + dx, cz + dz))
      if (t) for (let i = 0; i + 4 < t.length; i += 5) if (Math.hypot(t[i] - x, t[i + 1] - z) < r) out.push({ x: t[i], z: t[i + 1], height: t[i + 2] })
    }
    return out
  }

  /** the kinds of the baked areas (wood, grass, sand, dirt, park…) whose outline holds (x, z) (render/birds.ts's zones) */
  areaKindsAt(x: number, z: number): string[] {
    const out: string[] = []
    for (const a of this.areasIn.get(key(...tileOf(x, z))) ?? []) {
      const r = a.ring
      let o = false
      for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) {
        if ((r[i + 1] > z) !== (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o
      }
      if (o) out.push(a.kind)
    }
    return out
  }

  /** the buildings of the tiles round (x, z): outline and height above the ground (render/birds.ts perches on the eaves) */
  buildingsNear(x: number, z: number): readonly PackedBuilding[] {
    const [cx, cz] = tileOf(x, z)
    const out: PackedBuilding[] = []
    for (let dz = -1; dz <= 1; dz++) for (let dx = -1; dx <= 1; dx++) for (const b of this.buildingsIn.get(key(cx + dx, cz + dz)) ?? []) out.push(b)
    return out
  }

  get built(): number { return this.tiles.size }
  get name(): string { return this.pkg.name }
}

function hexRgb(hex: string): [number, number, number] {
  return [parseInt(hex.slice(1, 3), 16) / 255, parseInt(hex.slice(3, 5), 16) / 255, parseInt(hex.slice(5, 7), 16) / 255]
}

export { simplifyRing }

const ZCHECK = typeof location !== 'undefined' && new URLSearchParams(location.search).get('zcheck') === '1'
/** a Paris mansard roof counted as a storey (render: the walls take one fewer): its least rise, the least tagged levels, the least wall left */
/*
 * `ground`/`storey`: the wall storeys under it are as many as the eaves height holds at a Paris front's proportions (a 4.6 m
 * shop storey, 3.2 m above it), never more than the stated count less the mansard (owner, 2026-11-07: "many of our
 * haussmann buildings are 1 floor too tall STILL … looks 7 levels tall, PLUS a mansard"). The bake's storeys are its
 * height over 3.1 m, so a 22 m block came out seven storeys, six of them squeezed to 2.6 m in 17.8 m of wall; it holds five.
 */
const ATTIC = { minRoof: 2.5, minLevels: 3, minWalls: 6, ground: 4.6, storey: 3.2, maxWalls: 5, maxStorey: 4.4, roofs: ['mansard', 'hipped'] as string[], styles: ['haussmann', 'marais', 'classical'] as string[] }
/** `?zcheck=1`: baked building feet against the ones the renderer would have computed, for measuring map v3 */
function zcheck(id: number, baked: number, computed: number): void {
  const w = window as unknown as { __zcheck?: { n: number; sumAbs: number; max: number; worst: number; over5cm: number } }
  const s = (w.__zcheck ??= { n: 0, sumAbs: 0, max: 0, worst: 0, over5cm: 0 })
  const d = Math.abs(baked - computed)
  s.n++
  s.sumAbs += d
  if (d > 0.05) s.over5cm++
  if (d > s.max) { s.max = d; s.worst = id }
}

/** A ring clipped to an axis-aligned box (Sutherland–Hodgman, one side at a time). */
function clipToBox(ring: { x: number; z: number }[], x0: number, z0: number, x1: number, z1: number): { x: number; z: number }[] {
  type P = { x: number; z: number }
  const side = (pts: P[], inside: (p: P) => boolean, cut: (a: P, b: P) => P): P[] => {
    const out: P[] = []
    for (let i = 0; i < pts.length; i++) {
      const a = pts[i], b = pts[(i + 1) % pts.length]
      const ia = inside(a), ib = inside(b)
      if (ia) out.push(a)
      if (ia !== ib) out.push(cut(a, b))
    }
    return out
  }
  const atX = (x: number) => (a: P, b: P): P => ({ x, z: a.z + ((x - a.x) / (b.x - a.x)) * (b.z - a.z) })
  const atZ = (z: number) => (a: P, b: P): P => ({ x: a.x + ((z - a.z) / (b.z - a.z)) * (b.x - a.x), z })
  let r = ring
  r = side(r, (p) => p.x >= x0, atX(x0))
  r = side(r, (p) => p.x <= x1, atX(x1))
  r = side(r, (p) => p.z >= z0, atZ(z0))
  r = side(r, (p) => p.z <= z1, atZ(z1))
  return r
}

/** a raised way any of whose segments climbs more than it runs (see the deck loop) */

/** a crown's reach round a bridge's outline kept clear of trees (m) */
export const BRIDGE_TREE_PAD = 4
/** …and a tree whose crown (this many metres of radius per metre of height) would reach a bridge's outline goes too */
export const BRIDGE_CROWN_REACH = 0.5
/** a ring grown by `pad` metres: each vertex moved out along its two edges' outward normals (mitred, capped at 3× pad) */
export function padRing(r: { x: number; z: number }[], pad: number): { x: number; z: number }[] {
  const n = r.length
  if (n < 3) return r
  let a2 = 0
  for (let i = 0; i < n; i++) { const p = r[i], q = r[(i + 1) % n]; a2 += p.x * q.z - q.x * p.z }
  const sgn = a2 > 0 ? 1 : -1
  return r.map((p, i) => {
    const pr = r[(i + n - 1) % n], nx = r[(i + 1) % n]
    const n1 = (() => { const dx = p.x - pr.x, dz = p.z - pr.z, l = Math.hypot(dx, dz) || 1; return { x: sgn * dz / l, z: -sgn * dx / l } })()
    const n2 = (() => { const dx = nx.x - p.x, dz = nx.z - p.z, l = Math.hypot(dx, dz) || 1; return { x: sgn * dz / l, z: -sgn * dx / l } })()
    let bx = n1.x + n2.x, bz = n1.z + n2.z
    const bl = Math.hypot(bx, bz) || 1
    bx /= bl; bz /= bl
    const k = Math.min(3, 1 / Math.max(0.2, bx * n1.x + bz * n1.z))
    return { x: p.x + bx * pad * k, z: p.z + bz * pad * k }
  })
}

/** water this far under the ground is not drawn (m): the layers do not depth-test, so a river ring reaching under a lower quay painted its shelf, 3–5 m above it, as water (owner, 2026-11-08) */
export const WATER_DRY_RISE = 1.5
/** a river's sheet (PackedArea river) is drawn this far over its baked level (m): BD TOPO quais and the lidar disagree by a metre or so, and lidar ground poked up through the water along both banks (owner, 2026-11-10, a quick fix) */
export const RIVER_LIFT = 0.2
/** inside a river's outline, and not on a quay wall's land side, the ground stands no higher than this under the sheet (m; null: off) */
export const RIVER_CLAMP: number | null = 0.3
/** a quay wall's reach for the water's cut is read as over ground shipped at WATER_WALL_STEP m at least (city/wall-ground.ts) */
export const WATER_WALL_STEP = 4
/** the base ground's refined triangles drawn again as depth only in the building group, this far under it (m) */
/** the base ground's steep triangles under a street's retaining stone come out of the coloured ground: they stood ~0.2 m in front of the
 *  stone's face and z-fought it in a sawtooth (Sausalito, 2026-12-06). A depth bias on the stone was tried and is not needed: on/off */
export const WT_WALL_FACE_HIDE = true
/** …only where the street stands this far over the raw ground (m): the streets' pass gives a side stone from a 0.6 m drop */
export const WT_WALL_FACE_RAISE = 0.6
export const WT_OCCLUDE = true, WT_OCC_SINK = 0.05, WT_OCC_GRADE = 1.0
/**
 * A BARE BANK OCCLUDES (owner, 2026-11-16, Pont de Neuilly, La Défense: pavements, paving and a tunnel portal seen through the
 * embankment between two street levels, in shards that moved with the camera). The skin above skipped every triangle steeper than
 * WT_OCC_GRADE, for a trench's or a quay's wall face, which the step's own triangle stood in front of. A bank with no wall on it had
 * then no depth at all in the later groups (the coarse occluder sinks to the bottom of the drop). Steep triangles are skipped only
 * within a wall's reach (terrain.walls `side`) or in a street's cut; elsewhere they occlude. false: the old rule.
 */
export const WT_OCC_BANKS = true
/** the layers laid on a lid stand this far over its top (m), and its depth copy this far under it (m): see `liftOnLids` */
export const LID_LAYER_LIFT = 0.03, LID_OCC_SINK = 0.05
/** …but in the structures' group this far OVER it (m), hiding the lid slab's own top: see the lid tops */
export const LID_OCC_G3_LIFT = 0.015
/** the lid top's depth bias against the ground at its edges (Babylon zOffset units) */
export const LID_TOP_ZOFFSET = -2
/** a lid's top in triangles this size (m), following its streets; a street more than LID_STREET_DH m off the slab is not on it */
export const LID_TOP_EDGE = 2, LID_STREET_DH = 4
/** a way with this share of its length on a lid is drawn as a street on it, LID_ROAD_LIFT m over its level (m) */
export const LID_ON_SHARE = 0.8, LID_ROAD_LIFT = 0.05
/** a lid's top reaches LID_GROW m past the long sides (LID_GROW_EDGE m or longer) of its outline, over ground LID_GROW_DH m or more under it */
export const LID_GROW = 6, LID_GROW_EDGE = 25, LID_GROW_DH = 1
/** a ring with its edges LID_GROW_EDGE m or longer moved d m outward (each corner where its two edges' moved lines cross) */
function growRing(ring: { x: number; z: number }[], d: number, minEdge: number): { x: number; z: number }[] {
  const n = ring.length
  let a2 = 0
  for (let i = 0; i < n; i++) { const p = ring[i], q = ring[(i + 1) % n]; a2 += p.x * q.z - q.x * p.z }
  const sgn = a2 > 0 ? 1 : -1
  // each edge i (ring[i] → ring[i+1]) as a point and a direction, moved along its outward normal
  const lines = ring.map((p, i) => {
    const q = ring[(i + 1) % n], dx = q.x - p.x, dz = q.z - p.z, l = Math.hypot(dx, dz) || 1
    const off = l >= minEdge ? d : 0, nx = (sgn * dz) / l, nz = (-sgn * dx) / l
    return { x: p.x + nx * off, z: p.z + nz * off, dx: dx / l, dz: dz / l }
  })
  return ring.map((p, i) => {
    const A = lines[(i + n - 1) % n], B = lines[i], den = A.dx * B.dz - A.dz * B.dx
    if (Math.abs(den) < 0.2) return { x: B.x, z: B.z }
    const t = ((B.x - A.x) * B.dz - (B.z - A.z) * B.dx) / den
    return { x: A.x + A.dx * t, z: A.z + A.dz * t }
  })
}
/** a carriage way's ramp lying on the ground (every height within LID_FLUSH_DH m) within LID_FLUSH_PAD m of a lid is laid as a street */
export const LID_FLUSH_RAMPS = true, LID_FLUSH_PAD = 15, LID_FLUSH_DH = 0.3
/** a foot way's ramp lying on the ground (as above) anywhere in Paris is not raised: painted as a footway, not a deck */
export const FLUSH_FOOT_RAMPS = true, FLUSH_FOOT_DH = 0.4
/** the height at (x, z) of a polyline with heights: its nearest point's */
function lineLevel(pts: { x: number; z: number }[], h: number[], x: number, z: number): number {
  let best = Infinity, y = h[0]
  for (let i = 1; i < pts.length; i++) {
    const a = pts[i - 1], dx = pts[i].x - a.x, dz = pts[i].z - a.z, t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1e-9)))
    const d = Math.hypot(a.x + dx * t - x, a.z + dz * t - z)
    if (d < best) { best = d; y = h[i - 1] + (h[i] - h[i - 1]) * t }
  }
  return y
}
/** a street's retaining wall on fine ground goes out to the ground's step (see `footD` in the walls' pass): on/off, the finest ground
 *  it applies to (m), how far it may go (posts, m), the ground's tolerance to the low ground beyond (m), a margin past the foot (m), and
 *  the least drop over that distance that is a step (a hillside sloping away is not) */
export const RW_SEEK = true, RW_SEEK_STEP = 4, RW_SEEK_CELLS = 1.5, RW_SEEK_MAX = 6, RW_FOOT_DH = 0.3, RW_FOOT_PAD = 0.1, RW_STEP_GRADE = 0.6
/** …and runs this far inland of the stone (m): a river ring reaching over the quay stops at the wall, whatever the ground there */
export const WATER_WALL_LAND = 30
/** the shore cut: a water triangle is looked at in WATER_SAMPLES² points (a 16 m one missed land 4 m deep at its four), split while its
 *  points disagree down to WATER_CLIP_EDGE m, and the last ones CLIPPED along the shore (its line found by WATER_CLIP_ITERS bisections
 *  per edge), not dropped whole: the edge is a line, not 1.5 m steps (owner, 2026-11-10: a jagged silver strip over the grass) */
export const WATER_SAMPLES = 5, WATER_CLIP_EDGE = 2, WATER_CLIP_ITERS = 6
/** …but ground WATER_BED_WET m or more under the sheet is the riverbed, wet on any side of a wall: short wall pieces round the Vert-Galant's
 *  tip and the Pont d'Iéna's bank faced their high side out to the river, and their 30 m land reach cut straight-edged wedges out of the
 *  water — the bed showed as lawn (owner, 2026-11-15: "lots of grass visible in the water", "a poly over the ground… a tesselation issue") */
export const WATER_BED_WET = 0.8
/** clip each tile's pavements and carriageways to its own square (render/clip-mesh.ts) */
export const TILE_CLIP = true
/** the paved strip along a quay wall's foot on its low side (m; 0: none) */
export const WALL_FOOT_PAVE = 2.5
/**
 * Cut the water triangles from `i0` on to the wet part. Wet is: on a quay wall's water side within its reach (`wallSide`, signed
 * metres from the wall's step, + on the land side) whatever the ground — the wall is the water's edge, and a river ring reaching over
 * the quay stops there; elsewhere, ground no more than WATER_DRY_RISE over `y`.
 */
export function dropDryWater(out: MeshBuilder, i0: number, y: number, heightAt: (x: number, z: number) => number, wallSide?: (x: number, z: number) => number | null): void {
  const g = dropDryWaterSteps(out, i0, y, heightAt, wallSide)
  while (!g.next().done) { /* to the end */ }
}
/** triangles `dropDryWaterSteps` looks at between pauses: a Seine tile's shore cut was one step of ~200 ms (2026-12-09) */
const WATER_CLIP_SLICE = 64
/** `dropDryWater` in steps, the same triangles in the same order (a stack in place of the recursion) */
export function* dropDryWaterSteps(out: MeshBuilder, i0: number, y: number, heightAt: (x: number, z: number) => number, wallSide?: (x: number, z: number) => number | null): Generator<void, void, void> {
  const P = out.positions, tris = out.indices.splice(i0)
  // f < 0 wet, > 0 dry, near-linear across the shore so its zero can be found along an edge
  const f = (x: number, z: number): number => {
    const w = wallSide ? wallSide(x, z) : null, h = heightAt(x, z)
    return w !== null && h > y - WATER_BED_WET ? w : h - y - WATER_DRY_RISE
  }
  const tint = [out.colors[0] ?? 0, out.colors[1] ?? 0, out.colors[2] ?? 0, out.colors[3] ?? 0]
  const uvS = (() => { for (let v = 0; v < P.length / 3; v++) if (Math.abs(P[3 * v]) > 1e-3) return P[3 * v] / (out.uvs[2 * v] || 1); return 2.4 })()
  const vert = (x: number, z: number): number => { const v = P.length / 3; P.push(x, y, z); out.normals.push(0, 1, 0); out.uvs.push(x / uvS, z / uvS); out.colors.push(tint[0], tint[1], tint[2], tint[3]); return v }
  const zero = (ax: number, az: number, fa: number, bx: number, bz: number): [number, number] => {
    // bisection on f from a (sign of fa) to b (the other sign)
    let lo = 0, hi = 1
    for (let k = 0; k < WATER_CLIP_ITERS; k++) { const t = (lo + hi) / 2, v = f(ax + (bx - ax) * t, az + (bz - az) * t); if ((v > 0) === (fa > 0)) lo = t; else hi = t }
    const t = (lo + hi) / 2
    return [ax + (bx - ax) * t, az + (bz - az) * t]
  }
  const clip = (a: number, b: number, c: number): void => {
    const vs = [a, b, c], fs = vs.map((v) => f(P[3 * v], P[3 * v + 2]))
    if (fs.every((v) => v <= 0)) { out.indices.push(a, b, c); return }
    if (fs.every((v) => v > 0)) return
    const poly: number[] = []
    for (let i = 0; i < 3; i++) {
      const j = (i + 1) % 3, p = vs[i], q = vs[j]
      if (fs[i] <= 0) poly.push(p)
      if ((fs[i] <= 0) !== (fs[j] <= 0)) { const [x, z] = zero(P[3 * p], P[3 * p + 2], fs[i], P[3 * q], P[3 * q + 2]); poly.push(vert(x, z)) }
    }
    for (let i = 1; i + 1 < poly.length; i++) out.indices.push(poly[0], poly[i], poly[i + 1])
  }
  const stack: number[] = []
  const walk = (a: number, b: number, c: number, depth: number): void => {
    const ax = P[3 * a], az = P[3 * a + 2], bx = P[3 * b], bz = P[3 * b + 2], cx = P[3 * c], cz = P[3 * c + 2]
    const long = Math.max(Math.hypot(bx - ax, bz - az), Math.hypot(cx - bx, cz - bz), Math.hypot(ax - cx, az - cz))
    if (long <= WATER_CLIP_EDGE || depth > 9) { clip(a, b, c); return }
    // barycentric samples on a WATER_SAMPLES grid
    let wet = false, dry = false
    const n = WATER_SAMPLES
    for (let i = 0; i <= n && !(wet && dry); i++) for (let j = 0; i + j <= n; j++) {
      const u = i / n, v = j / n, x = ax + (bx - ax) * u + (cx - ax) * v, z = az + (bz - az) * u + (cz - az) * v
      if (f(x, z) > 0) dry = true; else wet = true
      if (wet && dry) break
    }
    if (!dry) { out.indices.push(a, b, c); return }
    if (!wet && long <= 4 * WATER_CLIP_EDGE) return
    const ab = vert((ax + bx) / 2, (az + bz) / 2), bc = vert((bx + cx) / 2, (bz + cz) / 2), ca = vert((cx + ax) / 2, (cz + az) / 2)
    // (pushed last first, so they are walked first to last, as the recursion did)
    stack.push(ab, bc, ca, depth + 1, ca, bc, c, depth + 1, ab, b, bc, depth + 1, a, ab, ca, depth + 1)
  }
  let n = 0
  for (let t = 0; t < tris.length; t += 3) {
    stack.push(tris[t], tris[t + 1], tris[t + 2], 0)
    while (stack.length) {
      const depth = stack.pop()!, c = stack.pop()!, b = stack.pop()!, a = stack.pop()!
      walk(a, b, c, depth)
      if (++n % WATER_CLIP_SLICE === 0) yield
    }
  }
}
