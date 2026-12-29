import type { WallGround } from './wall-ground.ts'
import { applyTweaks, type TerrainTweak } from './terrain-tweaks.ts'
/**
 * The ground is not flat, and for a training game that is not a cosmetic point.
 *
 * Everything else here could be argued as decoration; this cannot. The whole contract of the game is that
 * the trainer's resistance follows the hill the rider can see, and a city baked flat asks the machine for 0%
 * from one end of the session to the other. Brooklyn Heights climbs sixty metres from the waterfront. San
 * Francisco is a byword for it. Riding those flat is not a stylisation, it is a lie about the place.
 *
 * Two representations, because they answer different questions:
 *
 *   **A grid**, sampled every few tens of metres over the whole city, for "how high is the ground at this
 *   point" — which the renderer asks for every vertex of the road, the pavement and every shadow.
 *
 *   **A profile per street**, one height per point of its polyline, for "what is the grade here" — which the
 *   ride model asks once a frame and which has to be smooth, because a grade taken by differencing a coarse
 *   grid jumps at every cell boundary and would make the trainer chatter.
 *
 * Elevation is sampled once, offline, from the same public terrain tiles Trail Trainer uses, and is
 * normalised so that the city's own start point sits at zero — the absolute height above sea level is not
 * interesting and large coordinates cost float precision.
 */

/** how many vertices `Terrain.drapeSteps` drapes between pauses */
export const DRAPE_SLICE = 128
/** a ground block coarser than this that a terrain tweak reaches is resampled to it before the tweak is applied (metres) */
export const TWEAK_STEP = 4

export interface PackedTerrain {
  /** south-west corner of the grid, in local metres */
  x0: number
  z0: number
  /** spacing between samples, in metres */
  step: number
  cols: number
  rows: number
  /**
   * Row-major, `cols * rows` heights in metres, relative to the city's start.
   *
   * `ArrayLike`, not `number[]`, because the tiled cities ship this as a BINARY SIDECAR and hand back a
   * `Float32Array` (BUGS.md #176): 2.6 million JS numbers is 20 MB of heap held for the whole session and
   * 330 ms of `JSON.parse` before the first frame, against 10 MB and no parse at all. Everything that
   * reads it only ever indexes it, so nothing downstream had to change.
   */
  heights: ArrayLike<number>
  /** the file beside `index.json` holding the heights as `Int16` decimetres, when they are not inline */
  bin?: string
  /** where the heights came from, e.g. `terrarium z15` */
  src?: string
  /** the SOURCE's true ground resolution in metres, which is not the same as `step` (below) */
  resM?: number
}

/**
 * One tile's patch of ground, carried in the tile rather than the index (BUGS.md #176, #206c).
 *
 * The index's terrain block was 20.5 MB of a 26.2 MB city index — 78% of a file parsed on the main thread
 * before anything renders — and it is the one thing in there that is purely spatial. At `step` 20 the whole
 * city is 20 MB; at `step` 4 it would be 511 MB, which no browser will parse. Per tile the SAME resolution
 * is about 19 KB, and a 15x15 ring holds 4.3 MB. Disk is cheap; the heap is not (#177: a hard ~3 GB ceiling,
 * fatal and silent).
 *
 * **The grid OVERLAPS its neighbours by one sample row and column**, so `cols` is `tile / step + 1` and the
 * last row is the first row of the tile to the north. Two independently-sampled grids that merely abut do
 * not agree to the last bit, and the ground cracks visibly along every tile border; sharing the sample makes
 * them agree by construction.
 *
 * **`step` is per tile, deliberately, and is NOT dead generality.** Terrarium's pyramid bottoms out at zoom
 * 15 — 3.78 m per pixel here, and zoom 16 is a 404 — so a uniform `step` 4 already matches the best source
 * we fetch, and nothing finer would be data rather than interpolation (BUGS.md #206e). But USGS 3DEP has
 * 1 m lidar over San Francisco that is simply not in this pyramid, so when a better source is wired up for
 * an area (#206f/#206g: the parks and the coastal cliffs), a per-tile step lets it be taken WHERE it exists
 * without re-architecting anything. Do not collapse this to a constant.
 *
 * `src`/`resM` record where a tile's heights came from and what the source's TRUE resolution was, so that a
 * tile can never quietly overstate its data: a step-1 grid resampled from a 10 m model is worse than an
 * honest step-4 one, because everything downstream believes it.
 */
export interface TileTerrain {
  /** spacing between samples, in metres */
  step: number
  /** samples per side; `cols * cols` of them, row-major, the row at z = tz * tile first */
  cols: number
  /** DECIMETRES, relative to the city's start — integers, so the tile's JSON stays small */
  dm: number[]
  /** where the heights came from, e.g. `terrarium z15` */
  src?: string
  /** the SOURCE's true ground resolution in metres (`step` is only how finely we store it) */
  resM?: number
}

/** A tile block as the sampler holds it: the heights as an `Int16Array`, which is 4x the JSON array's heap. */
interface Block { step: number; cols: number; dm: Int16Array; /** the shipped step, when a tweak resampled it (TWEAK_STEP) */ src?: number }

/**
 * Height lookup by bilinear interpolation.
 *
 * Bilinear rather than nearest because a city is covered in long straight things — a kerb, a lane line, a
 * row of shopfronts — and nearest-neighbour sampling turns every one of them into a staircase.
 */
/**
 * NO STREET LIFTS THE GROUND OVER A WALL'S FOOT (owner, 2026-11-16, Quai Branly at 48.856433, 2.28932: pale spikes up a quay wall's
 * face). A footway along the wall's top had a corridor reaching past the line, and the ground on the low side, inside it, took the
 * footway's level up to the stone's face: its edge zigzagged through the face. On a quay wall's low side (terrain.walls `side`) a
 * street's level or cut may lower the ground but never lift it. false: the old rule.
 */
export const WALL_LOW_NO_LIFT = true

/** each height cache's size, log2 of its entries (Terrain.cacheBits): 2^16 entries, 1.75 MB a table */
export const HEIGHT_CACHE_BITS = 16

/** a direct-mapped table of heights by exact (x, z) and generation (Terrain's height cache) */
class HeightCache {
  readonly x: Float64Array; readonly z: Float64Array; readonly v: Float64Array; readonly g: Int32Array
  private readonly shift: number
  private static readonly f = new Float64Array(2)
  private static readonly u = new Uint32Array(HeightCache.f.buffer)
  constructor(bits: number) {
    const n = bits > 0 ? 1 << bits : 0
    this.x = new Float64Array(n); this.z = new Float64Array(n); this.v = new Float64Array(n); this.g = new Int32Array(n)
    this.shift = 32 - bits
  }
  /** ~slot on a hit (read v[~i]), the slot to fill on a miss (≥ v.length: no cache) */
  find(x: number, z: number, gen: number): number {
    const n = this.v.length
    if (n === 0) return 0
    const f = HeightCache.f, u = HeightCache.u
    f[0] = x; f[1] = z
    const h = (Math.imul(u[0] ^ Math.imul(u[1], 0x9e3779b1), 0x85ebca77) ^ Math.imul(u[2] ^ Math.imul(u[3], 0xc2b2ae3d), 0x27d4eb2f)) >>> this.shift
    return this.g[h] === gen && this.x[h] === x && this.z[h] === z ? ~h : h
  }
  put(i: number, x: number, z: number, gen: number, v: number): void { this.x[i] = x; this.z[i] = z; this.g[i] = gen; this.v[i] = v }
}

export class Terrain {
  /**
   * The COARSE grid, from the index: the whole city's footprint, out past the box to the skyline objects.
   * It is what answers for everywhere the rider is not — a landmark base twenty kilometres out, the ride
   * graph beyond the loaded ring, the distant ground mesh and the depth occluder — and it stays coarse on
   * purpose: those two meshes walk it cell by cell at build time, and a finer grid would multiply their
   * quad counts by `(20 / step)^2` and undo the load-time fix of BUGS.md #179.
   */
  private readonly t: PackedTerrain | null
  /** the FINE per-tile blocks, by tile, added as tiles stream in (BUGS.md #206c) */
  private readonly blocks = new Map<number, Block>()
  private readonly tile: number

  constructor(packed: PackedTerrain | null | undefined, tile = 200) {
    this.t = packed && packed.heights.length > 0 ? packed : null
    this.tile = tile
  }

  /** True when the city was baked without elevation, in which case everything here returns zero. */
  get flat(): boolean { return this.t === null && this.blocks.size === 0 }

  /** The coarse grid itself, for the two meshes that must walk it (render/city.ts). */
  get coarse(): PackedTerrain | null { return this.t }

  /*
   * Tiles are keyed by one packed integer rather than a `${tx},${tz}` string. `rawHeightAt` runs once per
   * VERTEX of every draped mesh in the city — the road surface, every pavement, every marking, every shadow
   * — so this lookup is on the hottest path there is here, and building a string per call would allocate
   * millions of them per tile build.
   */
  // (15 bits each, so the key is a small integer: past 2^30 every Map lookup boxed a double, 2026-11-06)
  private static at(tx: number, tz: number): number { return ((tx & 0x7fff) << 15) | (tz & 0x7fff) }

  /*
   * THE HEIGHT CACHE (perf audit, 2026-11-30): riding into the Seine band asked `heightAt` ~310k times a second and only a third were new
   * points — the drape, the wall refinement, the steep-edge scan and the occluder each read the same vertices again, and every read walks
   * the quay walls, the river mask and the street grade. One direct-mapped table per function, keyed by the exact (x, z): a hit is the
   * same answer bit for bit. Everything the heights depend on — a block landing or dropping, a street filed into the grade
   * (`invalidateHeights`), any of the hooks assigned — starts a new generation, and older entries are misses.
   */
  /** log2 of each table's entries; 0 turns the cache off (`?hcache=0` in game.ts) */
  static cacheBits = HEIGHT_CACHE_BITS
  private gen = 1
  private readonly hc = new HeightCache(Terrain.cacheBits)
  private readonly rc = new HeightCache(Terrain.cacheBits)
  /** the heights changed (a street filed into the grade, render/city.ts): every cached height is forgotten */
  invalidateHeights(): void { this.gen++ }

  /** regions.json `terrainTweaks`, in local metres (city/terrain-tweaks.ts): applied to each fine block as it lands */
  get tweaks(): TerrainTweak[] { return this._tweaks }
  set tweaks(v: TerrainTweak[]) { this._tweaks = v; this.invalidateHeights() }
  private _tweaks: TerrainTweak[] = []

  /** A tile's ground, as its data lands (render/city.ts `ingest`, which runs before anything is built). */
  addTile(tx: number, tz: number, b: TileTerrain | undefined): void {
    if (!b || b.cols < 2 || b.dm.length !== b.cols * b.cols) return
    const k = Terrain.at(tx, tz)
    // game.ts registers every fetched tile and `City.ingest` registers the full ones again; copying the
    // heights twice is pure waste, and `City` is also used without game.ts, so neither call can go
    const had = this.blocks.get(k)
    if (had && (had.src ?? had.step) === b.step && (had.src !== undefined || had.cols === b.cols)) return
    let dm = Int16Array.from(b.dm), step = b.step, cols = b.cols
    if (this.tweaks.length) {
      // a coarse block a tweak reaches is resampled first: on 20 m posts a pit's one deep post pulled the ground down for
      // 20 m all round it (the Canyoneaustrate's rim, 2026-11-22)
      const ox = tx * this.tile, oz = tz * this.tile, span = (cols - 1) * step
      if (step > TWEAK_STEP && this.tweaks.some((t) => t.x1 >= ox && t.x0 <= ox + span && t.z1 >= oz && t.z0 <= oz + span)) {
        const n = Math.round(span / TWEAK_STEP) + 1, f = new Int16Array(n * n)
        for (let r = 0; r < n; r++) {
          const gz = Math.min(cols - 1.000001, (r * TWEAK_STEP) / step), r0 = Math.floor(gz), fz = gz - r0
          for (let c = 0; c < n; c++) {
            const gx = Math.min(cols - 1.000001, (c * TWEAK_STEP) / step), c0 = Math.floor(gx), fx = gx - c0
            const a = dm[r0 * cols + c0], bb = dm[r0 * cols + c0 + 1], cc = dm[(r0 + 1) * cols + c0], d = dm[(r0 + 1) * cols + c0 + 1]
            f[r * n + c] = Math.round((a * (1 - fx) + bb * fx) * (1 - fz) + (cc * (1 - fx) + d * fx) * fz)
          }
        }
        dm = f; step = span / (n - 1); cols = n
      }
      applyTweaks(this.tweaks, dm, cols, step, ox, oz)
    }
    this.blocks.set(k, step !== b.step ? { step, cols, dm, src: b.step } : { step, cols, dm })
    this.invalidateHeights()
    this.onTile?.(tx, tz)
  }

  /** Forget a tile's ground (game.ts, as the tile leaves the ring). */
  dropTile(tx: number, tz: number): void { if (this.blocks.delete(Terrain.at(tx, tz))) { this.invalidateHeights(); this.onTile?.(tx, tz) } }

  /** told when a tile's fine ground arrives or goes (render/city.ts: the depth occluder follows it, BUGS.md #240) */
  onTile: ((tx: number, tz: number) => void) | null = null

  /** How many tiles have their own fine ground right now (for the heap report). */
  get blockCount(): number { return this.blocks.size }

  /** The grid step a tile's ground is stored at, or null when it has none: how finely to subdivide over it. */
  stepIn(key: string): number | null {
    const [tx, tz] = key.split(',').map(Number)
    return this.blocks.get(Terrain.at(tx, tz))?.step ?? null
  }

  /**
   * The streets' own level, where a street is (BUGS.md #38): the bake gives each street the highest ground
   * across its corridor, and inside the corridor everything draped — the road, the pavement, the furniture,
   * a street tree — stands at that level, not tipped with the hill. Null elsewhere.
   */
  get grade(): ((x: number, z: number) => number | null) | null { return this._grade }
  set grade(v: ((x: number, z: number) => number | null) | null) { this._grade = v; this.invalidateHeights() }
  private _grade: ((x: number, z: number) => number | null) | null = null

  /** the level of a street in a cut here (render/city.ts: StreetGrade `cutAt`), which wins over the ground */
  get cut(): ((x: number, z: number) => number | null) | null { return this._cut }
  set cut(v: ((x: number, z: number) => number | null) | null) { this._cut = v; this.invalidateHeights() }
  private _cut: ((x: number, z: number) => number | null) | null = null

  heightAt(x: number, z: number): number {
    const c = this.hc, i = c.find(x, z, this.gen)
    if (i < 0) return c.v[~i]
    const h = this.heightNow(x, z)
    if (i < c.v.length) c.put(i, x, z, this.gen, h)
    return h
  }

  private heightNow(x: number, z: number): number {
    // in a street's cut (into a tunnel mouth) what is drawn follows the street, below the ground
    const c = this.cut?.(x, z)
    if (c !== null && c !== undefined) {
      if (!WALL_LOW_NO_LIFT || !this.walls) return c
      const raw = this.rawHeightAt(x, z)
      return c > raw && this.lowOfWall(x, z) ? raw : c
    }
    const raw = this.rawHeightAt(x, z)
    const g = this.grade?.(x, z)
    if (g === null || g === undefined || g <= raw) return raw
    return WALL_LOW_NO_LIFT && this.lowOfWall(x, z) ? raw : g
  }

  /** on a quay wall's low side, within its reach (WALL_LOW_NO_LIFT) */
  private lowOfWall(x: number, z: number): boolean {
    return !!this.walls && this.walls.side(x, z, this.stepAt(x, z)) < 0
  }

  /**
   * The elevation data itself, without the streets' levelling.
   *
   * The tile's own fine block when there is one, the coarse index grid otherwise. The two agree at the
   * coarse grid's own posts by construction — the bake DECIMATES the coarse grid out of the fine one rather
   * than sampling the source twice — so crossing from a loaded tile to an unloaded one steps by at most the
   * sub-20 m detail the coarse grid cannot carry, and that boundary is only ever at the edge of the ring,
   * more than a kilometre from the rider.
   */
  /**
   * A beach's own slope (render/beach-surf.ts `shoreRamp`): the elevation data has no beach face — Ocean Beach stands
   * 3 m over the sea at the waterline — so near a sandy shore the ground is lowered onto a beach that runs down into the
   * water. Given the data's height, returns the ground's.
   */
  get shore(): ((x: number, z: number, h: number) => number) | null { return this._shore }
  set shore(v: ((x: number, z: number, h: number) => number) | null) { this._shore = v; this.invalidateHeights() }
  private _shore: ((x: number, z: number, h: number) => number) | null = null

  /** a park's grass kept under the streets beside it (city/grade.ts `grassAt`); null: the raw ground */
  grass: ((x: number, z: number, raw: number) => number) | null = null

  /** the raw ground as a park's grass is draped on it: below any street beside it */
  grassHeightAt(x: number, z: number): number {
    const raw = this.rawHeightAt(x, z)
    return this.grass ? this.grass(x, z, raw) : raw
  }

  /** the quay walls (city/wall-ground.ts): near one, the ground is read on the point's own side of it, clear of the post cell it cuts */
  get walls(): WallGround | null { return this._walls }
  set walls(v: WallGround | null) { this._walls = v; this.invalidateHeights() }
  private _walls: WallGround | null = null

  /** the post spacing of the ground shipped at a point (the tile's block, else the coarse grid's) */
  stepAt(x: number, z: number): number {
    const b = this.blocks.size > 0 ? this.blocks.get(Terrain.at(Math.floor(x / this.tile), Math.floor(z / this.tile))) : undefined
    return b ? b.step : this.t?.step ?? Infinity
  }

  /** inside a river: the ground held under the water's sheet (render/city.ts RIVER_CLAMP) */
  get river(): ((x: number, z: number, h: number) => number) | null { return this._river }
  set river(v: ((x: number, z: number, h: number) => number) | null) { this._river = v; this.invalidateHeights() }
  private _river: ((x: number, z: number, h: number) => number) | null = null

  rawHeightAt(x: number, z: number): number {
    const c = this.rc, i = c.find(x, z, this.gen)
    if (i < 0) return c.v[~i]
    const h = this.rawHeightNow(x, z)
    if (i < c.v.length) c.put(i, x, z, this.gen, h)
    return h
  }

  private rawHeightNow(x: number, z: number): number {
    const q = this.walls ? this.walls.readAt(x, z, this.stepAt(x, z)) : null
    let h = q ? this.dataHeightAt(q[0], q[1]) : this.dataHeightAt(x, z)
    if (this.river) h = this.river(x, z, h)
    return this.shore ? this.shore(x, z, h) : h
  }

  private dataHeightAt(x: number, z: number): number {
    if (this.blocks.size > 0) {
      const b = this.blocks.get(Terrain.at(Math.floor(x / this.tile), Math.floor(z / this.tile)))
      if (b) {
        const fx = (x - Math.floor(x / this.tile) * this.tile) / b.step
        const fz = (z - Math.floor(z / this.tile) * this.tile) / b.step
        const ix = Math.max(0, Math.min(b.cols - 2, Math.floor(fx)))
        const iz = Math.max(0, Math.min(b.cols - 2, Math.floor(fz)))
        const tx = fx - ix
        const tz = fz - iz
        const d = b.dm
        const c = b.cols
        const a0 = d[iz * c + ix] * (1 - tx) + d[iz * c + ix + 1] * tx
        const b0 = d[(iz + 1) * c + ix] * (1 - tx) + d[(iz + 1) * c + ix + 1] * tx
        return (a0 * (1 - tz) + b0 * tz) / 10
      }
    }
    const t = this.t
    if (!t) return 0
    const fx = (x - t.x0) / t.step
    const fz = (z - t.z0) / t.step
    const ix = Math.floor(fx)
    const iz = Math.floor(fz)
    const tx = fx - ix
    const tz = fz - iz
    const h = (cx: number, cz: number): number => {
      const ax = Math.max(0, Math.min(t.cols - 1, cx))
      const az = Math.max(0, Math.min(t.rows - 1, cz))
      return t.heights[az * t.cols + ax]
    }
    const a = h(ix, iz) * (1 - tx) + h(ix + 1, iz) * tx
    const b = h(ix, iz + 1) * (1 - tx) + h(ix + 1, iz + 1) * tx
    return a * (1 - tz) + b * tz
  }

  /**
   * Lift a mesh's vertices onto the ground.
   *
   * The single hook everything flat goes through — the road surface, the pavement, the markings, the
   * shadows. Each keeps the small height it was built at (a kerb is 15 cm above the carriageway) and gains
   * the ground underneath it, so the whole ground stack drapes over the terrain without any of the code that
   * builds it needing to know the terrain exists.
   */
  drape(positions: number[]): void {
    if (this.flat) return
    for (let i = 0; i < positions.length; i += 3) {
      positions[i + 1] += this.heightAt(positions[i], positions[i + 2])
    }
  }

  /** `drape` (or, `raw`, `drapeRaw`) in steps, pausing every DRAPE_SLICE vertices: render/city.ts builds a tile across frames */
  *drapeSteps(positions: number[], raw = false): Generator<void, void, void> {
    if (this.flat) return
    for (let i = 0, t = 0; i < positions.length; i += 3) {
      positions[i + 1] += raw ? this.grassHeightAt(positions[i], positions[i + 2]) : this.heightAt(positions[i], positions[i + 2])
      if (++t % DRAPE_SLICE === 0) yield
    }
  }

  /** Draped on the raw ground, ignoring the streets' levelling: a park's or a square's few, far-apart vertices
   *  lifted to a street's level where they fall in its corridor made steep planes across the ground. */
  drapeRaw(positions: number[]): void {
    if (this.flat) return
    for (let i = 0; i < positions.length; i += 3) {
      positions[i + 1] += this.grassHeightAt(positions[i], positions[i + 2])
    }
  }
}

/**
 * The height and the grade a street has at a point along it, from that street's own profile.
 *
 * `heights` runs parallel to the polyline's points. The grade is taken over a window rather than between
 * neighbouring points: OSM vertices can be a metre apart, and a two-metre baseline through data quantised to
 * the nearest tenth of a metre produces grades of ±5% on flat ground, which the trainer would faithfully
 * reproduce as chatter.
 */
export function profileAt(points: { x: number; z: number }[], heights: number[] | undefined, s: number):
  { y: number; grade: number } {
  if (!heights || heights.length !== points.length || points.length < 2) return { y: 0, grade: 0 }

  let acc = 0
  let i = 1
  for (; i < points.length; i++) {
    const d = Math.hypot(points[i].x - points[i - 1].x, points[i].z - points[i - 1].z)
    if (acc + d >= s) break
    acc += d
  }
  i = Math.min(i, points.length - 1)
  const seg = Math.hypot(points[i].x - points[i - 1].x, points[i].z - points[i - 1].z)
  const t = seg === 0 ? 0 : Math.max(0, Math.min(1, (s - acc) / seg))
  const y = heights[i - 1] + (heights[i] - heights[i - 1]) * t

  // the grade over a window of about twenty metres either side, which is the scale a rider feels
  const WINDOW = 20
  const { y: back, at: backS } = walk(points, heights, s - WINDOW)
  const { y: fwd, at: fwdS } = walk(points, heights, s + WINDOW)
  const run = fwdS - backS
  return { y, grade: run > 1 ? (fwd - back) / run : 0 }
}

/** Height at a distance along the polyline, clamped to its ends, with the distance actually reached. */
function walk(points: { x: number; z: number }[], heights: number[], s: number): { y: number; at: number } {
  let total = 0
  for (let i = 1; i < points.length; i++) {
    total += Math.hypot(points[i].x - points[i - 1].x, points[i].z - points[i - 1].z)
  }
  const clamped = Math.max(0, Math.min(total, s))
  let acc = 0
  for (let i = 1; i < points.length; i++) {
    const d = Math.hypot(points[i].x - points[i - 1].x, points[i].z - points[i - 1].z)
    if (acc + d >= clamped) {
      const t = d === 0 ? 0 : (clamped - acc) / d
      return { y: heights[i - 1] + (heights[i] - heights[i - 1]) * t, at: clamped }
    }
    acc += d
  }
  return { y: heights[heights.length - 1], at: clamped }
}

/**
 * The ground under something that moves along a street, given the street's own level there (`level`, its profile).
 * Normally the ground — so a car's four tyres follow the camber and a walker the pavement. But where the two
 * disagree by metres the street's level wins: the ground lookup answers a tunnel's CUT (the street descending to the
 * mouth) for everything inside the cut's corridor, including a street that crosses OVER the mouth, and cars and
 * people on Bush Street dropped into the Stockton Tunnel's portal and popped out again (owner, 2026-10-01).
 */
export function nearLevel(ground: number, level: number | undefined, tolerance = 1.5): number {
  return level !== undefined && Math.abs(ground - level) > tolerance ? level : ground
}

