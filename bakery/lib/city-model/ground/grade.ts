/**
 * The streets' own level (BUGS.md #38): the bake gives each street the highest ground across its corridor, and
 * inside the corridor everything — the road, the pavement, a building's foot, a street tree — stands at that
 * level rather than tipped with the hill.
 *
 * Moved out of render/city.ts (2026-09-28) because map format v3 BAKES heights (docs/MAP-FORMAT.md rule 3), and
 * a baked building foot is only right if the bake levels the ground exactly as the renderer does. One class, both
 * sides.
 *
 * Code frame: x east, z north, metres.
 */
import type { PackedEdge } from '../package.ts'

/** a 10 m cell's key, as a number (cells run to a few thousand either way of the origin) */
// (15 bits each, so the key is a small integer: past 2^30 every Map lookup boxed a double — 3 GB a flight, 2026-11-06)
const cellKey = (gx: number, gz: number): number => ((gx & 0x7fff) << 15) | (gz & 0x7fff)
const endKey = (x: number, z: number): string => `${Math.round(x * 10)},${Math.round(z * 10)}`

interface Seg {
  ax: number; az: number; bx: number; bz: number; ha: number; hb: number; half: number; cut: boolean
  /** the carriageway's own half-width (no pavement): where the road surface itself is drawn */
  road: number
  /** a ramp's first / last segment: its corridor stops SQUARE at that end (see `add`) */
  squareA?: boolean; squareB?: boolean
}

/** A carriageway covering a point sets its level over any nearer footway's (a footway lies on raw ground beside the street on a slope) */
export const FOOT_YIELDS = true

/** how far past a corridor a park's grass is still held under the street (m); a park triangle is up to 8 m */
export const GRASS_MARGIN = 8
/** how far under the street's level the grass is held inside its corridor (m) */
export const GRASS_DROP = 0.12
/** how fast the cap rises away from the corridor (m per m), back to the raw ground by the margin */
export const GRASS_SLOPE = 0.5

/** File a segment in every 10 m cell within `reach` of it: the cells its box covers, less those whose nearest point is farther (a
 *  diagonal street's box is mostly cells it never reaches) */
function file(cells: Map<number, Seg[]>, sg: Seg, reach: number, out = false): void {
  const x0 = Math.floor((Math.min(sg.ax, sg.bx) - reach) / 10)
  const x1 = Math.floor((Math.max(sg.ax, sg.bx) + reach) / 10)
  const z0 = Math.floor((Math.min(sg.az, sg.bz) - reach) / 10)
  const z1 = Math.floor((Math.max(sg.az, sg.bz) + reach) / 10)
  const dx = sg.bx - sg.ax, dz = sg.bz - sg.az, l2 = dx * dx + dz * dz || 1e-9, far = (reach + 5 * Math.SQRT2) ** 2
  for (let gx = x0; gx <= x1; gx++) for (let gz = z0; gz <= z1; gz++) {
    const cx = gx * 10 + 5, cz = gz * 10 + 5
    const t = Math.max(0, Math.min(1, ((cx - sg.ax) * dx + (cz - sg.az) * dz) / l2))
    const ex = cx - sg.ax - dx * t, ez = cz - sg.az - dz * t
    if (ex * ex + ez * ez > far) continue
    const k = cellKey(gx, gz)
    const list = cells.get(k)
    // (`out`: take it out of the same cells again — `StreetGrade.remove`)
    if (out) { const i = list ? list.indexOf(sg) : -1; if (i >= 0) { list!.splice(i, 1); if (!list!.length) cells.delete(k) } }
    else if (list) list.push(sg)
    else cells.set(k, [sg])
  }
}

export class StreetGrade {
  /** each segment of each street at grade, with its heights at both ends and its half-width, in 10 m cells */
  // (keyed by number: a string key built per query was half this class's cost, every wheel of every car every frame)
  private readonly cells = new Map<number, Seg[]>()
  /** …and filed only as far as its corridor (`at`, `cutAt`, `deckAt`): the wide cells carry GRASS_MARGIN more, which `nearest` scanned
   *  for nothing — a third of a Seine-band tile's build (2026-11-16) */
  private readonly tight = new Map<number, Seg[]>()
  /** each filed street's segments, by id: what `remove` takes out again (and the idempotence of `add`) */
  private readonly segsOf = new Map<number, Seg[]>()
  /** how many ramp edges end at each point: where ramps chain, the corridor stays round (no notch in the fill) */
  private readonly rampEnds = new Map<string, number>()

  /** File a street (idempotent by id). Bridges, tunnels and streets without heights have no corridor. */
  /** true when the street was filed (the levels changed: Terrain's height cache is forgotten) */
  add(e: Pick<PackedEdge, 'id' | 'points' | 'heights' | 'bridge' | 'tunnel' | 'foot' | 'width' | 'walk' | 'cut' | 'ramp'>): boolean {
    if (this.segsOf.has(e.id) || !e.heights || e.bridge || e.tunnel) return false
    const segs: Seg[] = []
    this.segsOf.set(e.id, segs)
    this.lastX = NaN
    const half = (e.foot ? e.width / 2 : e.width / 2 + Math.max(e.walk, 0.6)) + 0.3
    for (let i = 2; i < e.points.length; i += 2) {
      const sg: Seg = { ax: e.points[i - 2], az: e.points[i - 1], bx: e.points[i], bz: e.points[i + 1], ha: e.heights[i / 2 - 1], hb: e.heights[i / 2], half, cut: !!e.cut, road: e.foot ? 0 : e.width / 2 }
      /*
       * A ramp's corridor is its embankment's fill, and it ends SQUARE: the round cap of an ordinary street (which
       * is what joins a street to its junction) spilled off the end of the embankment where the ramp meets its
       * bridge — onto the road the bridge crosses, which rose to the deck as a wedge of ground (Lincoln Blvd under
       * the Presidio Parkway, 2026-10-03).
       */
      if (e.ramp) { sg.squareA = i === 2; sg.squareB = i === e.points.length - 2 }
      if (e.ramp && i === 2) this.rampEnds.set(endKey(sg.ax, sg.az), (this.rampEnds.get(endKey(sg.ax, sg.az)) ?? 0) + 1)
      if (e.ramp && i === e.points.length - 2) this.rampEnds.set(endKey(sg.bx, sg.bz), (this.rampEnds.get(endKey(sg.bx, sg.bz)) ?? 0) + 1)
      file(this.cells, sg, half + GRASS_MARGIN)
      file(this.tight, sg, half)
      segs.push(sg)
    }
    return true
  }

  /**
   * Take a street out again (City.forget, once no ingested tile carries it): the corridors were kept for every
   * street ever loaded, so jumping round Paris grew the cells by ~20 MB (docs/archive/MAP-MEMORY.md). True when it was filed.
   */
  remove(id: number): boolean {
    const segs = this.segsOf.get(id)
    if (!segs) return false
    this.segsOf.delete(id)
    this.lastX = NaN
    for (const sg of segs) {
      file(this.cells, sg, sg.half + GRASS_MARGIN, true)
      file(this.tight, sg, sg.half, true)
      for (const [on, x, z] of [[sg.squareA, sg.ax, sg.az], [sg.squareB, sg.bx, sg.bz]] as const) {
        if (!on) continue
        const k = endKey(x, z), n = (this.rampEnds.get(k) ?? 0) - 1
        if (n > 0) this.rampEnds.set(k, n)
        else this.rampEnds.delete(k)
      }
    }
    return true
  }

  /** The level of the street whose corridor (x, z) is in — the nearest, where two overlap — or null. */
  at(x: number, z: number): number | null { return this.nearest(x, z)?.h ?? null }

  /**
   * The level of a street in a CUT whose corridor (x, z) is in (the nearest corridor there being a cut), or null: a
   * street running down into a tunnel mouth (tools/tunnels.ts). There the street is below the ground, and what is
   * draped on it must follow the street — not stand at the ground over it, which is the rule everywhere else.
   */
  cutAt(x: number, z: number): number | null {
    const n = this.nearest(x, z)
    return n && n.cut ? n.h : null
  }

  /**
   * The HIGHEST road surface over (x, z): every carriageway that covers the point, not only the nearest street's. At a
   * junction the crossing street's flat carriageway spans the whole width of the street coming in, and where that street
   * ramps down within a few metres of the node its own profile runs under the surface drawn there (owner, 2026-10-16,
   * Sacramento at Stockton: "submerged cars"). Cars stand on this. Null off every carriageway.
   */
  deckAt(x: number, z: number): number | null {
    const list = this.tight.get(cellKey(Math.floor(x / 10), Math.floor(z / 10)))
    if (!list) return null
    let best: number | null = null
    for (const sg of list) {
      if (sg.road <= 0) continue
      const dx = sg.bx - sg.ax, dz = sg.bz - sg.az, l2 = dx * dx + dz * dz || 1e-9
      const t = Math.max(0, Math.min(1, ((x - sg.ax) * dx + (z - sg.az) * dz) / l2))
      const ex = x - sg.ax - dx * t, ez = z - sg.az - dz * t
      if (ex * ex + ez * ez > sg.road * sg.road) continue
      const h = sg.ha + (sg.hb - sg.ha) * t
      if (best === null || h > best) best = h
    }
    return best
  }

  /**
   * Raw ground for a park's grass, kept under the streets beside it (owner, 2026-11-05, Route de Versailles at
   * 48.8168, 2.1615: "the grass visually sticks out of the road"). A park's fine ground is draped raw, and its
   * bumps — and its 8 m triangles chording from the bank above a street — stood through the levelled road. Within a
   * corridor plus GRASS_MARGIN the grass is held GRASS_DROP below the street, fading back to the raw ground by the
   * margin's edge so no cliff is drawn.
   */
  grassAt(x: number, z: number, raw: number): number {
    const list = this.cells.get(cellKey(Math.floor(x / 10), Math.floor(z / 10)))
    if (!list) return raw
    let h = raw
    for (const sg of list) {
      if (sg.cut) continue
      const dx = sg.bx - sg.ax, dz = sg.bz - sg.az, l2 = dx * dx + dz * dz || 1e-9
      const t = Math.max(0, Math.min(1, ((x - sg.ax) * dx + (z - sg.az) * dz) / l2))
      const ex = x - sg.ax - dx * t, ez = z - sg.az - dz * t
      const d = Math.sqrt(ex * ex + ez * ez) - sg.half
      if (d > GRASS_MARGIN) continue
      const cap = sg.ha + (sg.hb - sg.ha) * t - GRASS_DROP + Math.max(0, d) * GRASS_SLOPE
      if (cap < h) h = cap
    }
    return h
  }

  // (the last question and its answer: Terrain.heightAt asks `cutAt` then `at` at the same point, and that pair was the hottest
  //  code of a Seine-band tile build, 2026-11-16 — `add` forgets it)
  private lastX = NaN
  private lastZ = NaN
  private last: { h: number; cut: boolean } | null = null

  private nearest(x: number, z: number): { h: number; cut: boolean } | null {
    if (x === this.lastX && z === this.lastZ) return this.last
    this.lastX = x
    this.lastZ = z
    return (this.last = this.nearestNow(x, z))
  }

  /** `nearestNow`'s answer, one object reused (a fresh one per ground height was garbage enough to count, 2026-11-30) */
  private readonly hit = { h: 0, cut: false }

  private nearestNow(x: number, z: number): { h: number; cut: boolean } | null {
    const list = this.tight.get(cellKey(Math.floor(x / 10), Math.floor(z / 10)))
    if (!list) return null
    let bestH = 0
    let bestCut = false
    let bd2 = Infinity
    // a footway's own level (raw ground beside a carriageway, on a slope) is not the street's: a carriageway covering the
    // point wins over any nearer footway (FOOT_YIELDS, Montmartre sidewalks 2–3 m below the road, 2026-12-06)
    let roadH = 0, roadCut = false, roadD2 = Infinity
    for (const sg of list) {
      const dx = sg.bx - sg.ax
      const dz = sg.bz - sg.az
      const l2 = dx * dx + dz * dz || 1e-9
      const u = ((x - sg.ax) * dx + (z - sg.az) * dz) / l2
      if (u < 0 && sg.squareA && (this.rampEnds.get(endKey(sg.ax, sg.az)) ?? 0) < 2) continue
      if (u > 1 && sg.squareB && (this.rampEnds.get(endKey(sg.bx, sg.bz)) ?? 0) < 2) continue
      const t = u < 0 ? 0 : u > 1 ? 1 : u
      const ex = x - sg.ax - dx * t, ez = z - sg.az - dz * t
      const d2 = ex * ex + ez * ez
      if (d2 > sg.half * sg.half) continue
      if (FOOT_YIELDS && sg.road > 0) {
        if (d2 < roadD2) { roadD2 = d2; roadH = sg.ha + (sg.hb - sg.ha) * t; roadCut = sg.cut }
        continue
      }
      if (d2 >= bd2) continue
      bd2 = d2
      bestH = sg.ha + (sg.hb - sg.ha) * t
      bestCut = sg.cut
    }
    if (roadD2 < Infinity) { bestH = roadH; bestCut = roadCut }
    else if (bd2 === Infinity) return null
    this.hit.h = bestH; this.hit.cut = bestCut
    return this.hit
  }
}
