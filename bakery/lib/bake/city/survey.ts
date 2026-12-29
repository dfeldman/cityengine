/**
 * Samples the elevation tiles on two grids, a coarse one that reaches far beyond the map and a fine one over the detail, and fills the
 * holes in them.
 *
 * Takes: proj.
 * Leaves: ext, elevation, fineBox, tx0, tz0, cols, rows, fx0, fz0, fcols, frows, inFineGrid, heights, fine.
 */
import { TILE } from '../../../../src/city/tiles.ts'
import { extentOf } from '../../../../tools/cities.ts'
import { Elevation } from '../../../../tools/terrarium.ts'
import { bbox } from '../osm-fetch.ts'
import { sampleGrid } from '../relief.ts'
import { COARSE_ZOOM, FINE_STEP, FINE_ZOOM, STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

/**
 * The coarse ground's reach beyond the box, metres, at most: the box's largest half-width, capped. the river city's box grew to
 * 19 km west to hold Versailles, which uncapped would have made its coarse grid four times the size. 9800 is the bay
 * city's own, so it is unchanged.
 */
const COARSE_PAD_MAX = 9800

export async function pass(s: State, given: Given): Promise<void> {
  const { spec } = given
  /*
   * ---- the ground
   *
   * Sampled once, offline, and normalised so the city's own start point is zero. Streets get a height per
   * point of their polyline, which is what the ride model differentiates for the grade; the rest of the
   * world gets a grid, which is what the renderer drapes everything else over.
   */
  // the whole grid, which reaches a box's largest half-width beyond it (below)
  const box = bbox(spec, Math.min(COARSE_PAD_MAX, Math.max(...Object.values(extentOf(spec)))))
  s.elevation = new Elevation(COARSE_ZOOM)
  s.elevation.require({ minLat: box.south, maxLat: box.north, minLon: box.west, maxLon: box.east })
  // and the ground under each far landmark on the skyline, kilometres outside the box
  for (const sh of spec.skyline ?? []) {
    s.elevation.require({ minLat: sh.lat - 0.001, maxLat: sh.lat + 0.001, minLon: sh.lon - 0.001, maxLon: sh.lon + 0.001 })
  }
  /*
   * The fine grid reaches a ring's width beyond the rideable box, not the whole footprint: the rider cannot
   * leave the box, and tiles stream 1.5 km round them. Everything further away is the coarse grid's job.
   */
  const FINE_MARGIN = 1500
  s.fineBox = bbox(spec, FINE_MARGIN)
  const fineElev = new Elevation(FINE_ZOOM)
  fineElev.require({ minLat: s.fineBox.south, maxLat: s.fineBox.north, minLon: s.fineBox.west, maxLon: s.fineBox.east })
  await s.elevation.load()
  await fineElev.load()
  /*
   * Sampled well beyond the city itself. The grid is what the distant ground is built from, and anything
   * outside it has no ground under it — on Nob Hill that left the trees on the far crest standing in open
   * sky. Twice the radius costs a few thousand more samples and gives the city a horizon.
   */
  // (a box that is not square: its own extent each side, padded by its largest half-width)
  s.ext = extentOf(spec)
  const tpad = Math.min(COARSE_PAD_MAX, Math.max(s.ext.west, s.ext.east, s.ext.south, s.ext.north))
  s.tx0 = Math.floor((-s.ext.west - tpad) / STEP) * STEP
  s.tz0 = Math.floor((-s.ext.south - tpad) / STEP) * STEP
  s.cols = Math.ceil((s.ext.east + tpad - s.tx0) / STEP) + 1
  s.rows = Math.ceil((s.ext.north + tpad - s.tz0) / STEP) + 1
  s.heights = []
  for (let r = 0; r < s.rows; r++) {
    for (let c = 0; c < s.cols; c++) {
      const x = s.tx0 + c * STEP
      const z = s.tz0 + r * STEP
      s.heights.push(s.elevation.at(s.proj.toLatLon({ x, z })))
    }
  }
  /*
   * The fine grid, snapped so its posts fall on the TILE lattice: `city/tiles.ts` cuts a block per tile
   * whose samples are `tx * TILE + c * FINE_STEP`, so the origin must be a whole number of tiles and
   * `FINE_STEP` must divide `TILE`, or the block would be resampled and the tiles would no longer share
   * their edge posts exactly — which is what keeps the ground from cracking along every border.
   */
  /*
   * …and CLAMPED INSIDE the coarse grid, which is not the formality it looks like. The coarse grid reaches
   * the box's own largest half-width beyond it, so in the bay city (9.8 km) it dwarfs box + 1.5 km — but in
   * a small city (Brooklyn Heights: a 700 m radius, so a 700 m pad) the fine box is the LARGER of the two.
   * Where the fine grid poked out, every check against the coarse grid below was comparing against its
   * clamped edge value: the NODATA guard replaced thousands of perfectly good samples with one repeated
   * number, and the agreement check would have compared a real surface with a constant.
   */
  const cx1 = s.tx0 + (s.cols - 1) * STEP
  const cz1 = s.tz0 + (s.rows - 1) * STEP
  s.fx0 = Math.max(Math.ceil(s.tx0 / TILE) * TILE, Math.floor((-s.ext.west - FINE_MARGIN) / TILE) * TILE)
  s.fz0 = Math.max(Math.ceil(s.tz0 / TILE) * TILE, Math.floor((-s.ext.south - FINE_MARGIN) / TILE) * TILE)
  const fx1 = Math.min(cx1, s.ext.east + FINE_MARGIN)
  const fz1 = Math.min(cz1, s.ext.north + FINE_MARGIN)
  s.fcols = Math.floor((fx1 - s.fx0) / FINE_STEP) + 1
  s.frows = Math.floor((fz1 - s.fz0) / FINE_STEP) + 1
  // typed, not `number[]`: 14 million JS numbers is 115 MB per array and `bareEarth` makes several
  s.fine = new Float64Array(s.fcols * s.frows)
  for (let r = 0; r < s.frows; r++) {
    for (let c = 0; c < s.fcols; c++) {
      s.fine[r * s.fcols + c] = fineElev.at(s.proj.toLatLon({ x: s.fx0 + c * FINE_STEP, z: s.fz0 + r * FINE_STEP }))
    }
  }
  /*
   * ---- NODATA, which zoom 12 hid and zoom 15 does not.
   *
   * The terrarium pyramid has holes, and the coarser levels average them away. Measured over a 4.4 km box
   * on Brooklyn Heights, 4 449 of 1.2 M zoom-15 samples differ from zoom 12 by more than 100 m and the
   * minimum reads **-22 626 m** — a NODATA pixel, not bathymetry. One of those is not a cosmetic problem:
   * `bareEarth` is an OPENING, which removes peaks and PRESERVES pits, so a single bad pixel survives as a
   * 20 m crater in the ground with a street running into it.
   *
   * The coarse grid is the trusted large-scale surface, so a fine sample that disagrees with it by more
   * than `NODATA_GAP` is replaced by it. The threshold is taken from measurement, not taste: over the bay
   * city (9.0 M samples) the largest GENUINE disagreement between the two zooms is 9.7 m and the
   * 99.9th percentile is 6.3 m, so 30 m is three times the worst real difference and still catches every
   * Brooklyn hole. This fires zero times in the bay city — it is here so that the grid city, which #176 names
   * as where this is all going, does not bake a cratered city in silence.
   */
  s.inFineGrid = (x: number, z: number): boolean =>
    x >= s.fx0 && z >= s.fz0 && x <= s.fx0 + (s.fcols - 1) * FINE_STEP && z <= s.fz0 + (s.frows - 1) * FINE_STEP
  const NODATA_GAP = 30
  {
    let fixed = 0
    for (let r = 0; r < s.frows; r++) {
      for (let c = 0; c < s.fcols; c++) {
        const i = r * s.fcols + c
        const ref = sampleGrid(s.heights, s.cols, s.rows, s.tx0, s.tz0, STEP, s.fx0 + c * FINE_STEP, s.fz0 + r * FINE_STEP)
        if (Math.abs(s.fine[i] - ref) > NODATA_GAP) { s.fine[i] = ref; fixed++ }
      }
    }
    if (fixed > 0) {
      console.log(`  WARNING: ${fixed} of ${s.fcols * s.frows} fine samples (${(100 * fixed / (s.fcols * s.frows)).toFixed(2)}%) disagreed with zoom ${COARSE_ZOOM} by over ${NODATA_GAP} m and were replaced by it — NODATA in the zoom ${FINE_ZOOM} tiles`)
    }
  }
  console.log(`  fine ground sampled: ${s.fcols}x${s.frows} at ${FINE_STEP} m from zoom ${FINE_ZOOM} (${(s.fcols * s.frows / 1e6).toFixed(1)} M samples)`)
}
