/**
 * Levels the decks of piers, makes the coarse grid from the fine one where both reach, and finds the level of the sea.
 *
 * Takes: proj, tx0, tz0, cols, rows, fx0, fz0, fcols, frows, inFineGrid, ground, fineGround, datumRaw, shoreRaw.
 * Leaves: seaLevel, terrain, terrainFine.
 */
import { zonesAt } from '../../../../src/map/zones.ts'
import { metresPerPixel } from '../../../../tools/terrarium.ts'
import { loadZones } from '../hand-files.ts'
import { sampleGridF } from '../relief.ts'
import { COARSE_ZOOM, FINE_STEP, FINE_ZOOM, STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec } = given
  /*
   * DECKS (ZoneProps `deck`): a pier on fill or piles is level, and the elevation tiles smear it down toward the sea bed
   * round its edges — Pier 39 sank to 6 m under its own carousel plaza (2026-10-17). Inside the zone the fine ground is
   * set to sea level + `deck`; within 3 m outside it, blended back to the ground. The coarse grid is averaged from the
   * fine one below, so both agree.
   */
  {
    const deckZones = loadZones(spec, (lat, lon) => s.proj.toLocal({ lat, lon })).filter((zn) => typeof zn.props.deck === 'number')
    let n = 0
    const BLEND = 3
    for (const zn of deckZones) {
      const ring: { x: number; z: number }[] = []
      for (let i = 0; i < zn.ring.length; i += 2) ring.push({ x: zn.ring[i], z: zn.ring[i + 1] })
      const target = -s.datumRaw + zn.props.deck!
      const edgeDist = (x: number, z: number): number => {
        let best = Infinity
        for (let i = 0; i < ring.length; i++) {
          const a = ring[i], b = ring[(i + 1) % ring.length], dx = b.x - a.x, dz = b.z - a.z
          const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1e-9)))
          best = Math.min(best, Math.hypot(a.x + dx * t - x, a.z + dz * t - z))
        }
        return best
      }
      const [bx0, bz0, bx1, bz1] = zn.bbox
      const c0 = Math.max(0, Math.floor((bx0 - BLEND - s.fx0) / FINE_STEP)), c1 = Math.min(s.fcols - 1, Math.ceil((bx1 + BLEND - s.fx0) / FINE_STEP))
      const r0 = Math.max(0, Math.floor((bz0 - BLEND - s.fz0) / FINE_STEP)), r1 = Math.min(s.frows - 1, Math.ceil((bz1 + BLEND - s.fz0) / FINE_STEP))
      for (let r = r0; r <= r1; r++) for (let c = c0; c <= c1; c++) {
        const x = s.fx0 + c * FINE_STEP, z = s.fz0 + r * FINE_STEP
        const i = r * s.fcols + c
        if (zonesAt([zn], x, z).length) { s.fineGround[i] = Math.round(target * 100) / 100; n++; continue }
        const d = edgeDist(x, z)
        if (d < BLEND) { const k = d / BLEND; s.fineGround[i] = Math.round((target * (1 - k) + s.fineGround[i] * k) * 100) / 100; n++ }
      }
    }
    if (n) console.log(`  ${n} fine ground samples laid as decks (zones with deck)`)
  }
  /*
   * ---- and the coarse grid is DERIVED from the fine one where the fine one reaches.
   *
   * Two independent samplings of one noisy source disagree by exactly the amount of noise, and the seam
   * between them would sit at the edge of the loaded ring, all the way round the rider. Averaging the fine
   * samples in each coarse cell (rather than taking the one that lands on the post) is a low-pass before a
   * downsample — the textbook order, and the reason matters here: the roads read the coarse grid, and a
   * decimation that ALIASES the 4 m detail onto 20 m posts would put a ripple into every street in the box
   * (BUGS.md #206d). Averaged, the coarse grid stays as smooth as it is today and simply agrees with the
   * fine one about the big shape.
   */
  {
    // a WHOLE number of fine cells either side of the post: `n / 2` would be 2.5 here, and a fractional
    // index into a `Float64Array` is `undefined`, so the average came out NaN and the decimation silently
    // did nothing at all while still reporting every post done
    const half = Math.floor(Math.round(STEP / FINE_STEP) / 2)
    let done = 0
    for (let r = 0; r < s.rows; r++) {
      for (let c = 0; c < s.cols; c++) {
        const gx = Math.round((s.tx0 + c * STEP - s.fx0) / FINE_STEP)
        const gz = Math.round((s.tz0 + r * STEP - s.fz0) / FINE_STEP)
        if (gx - half < 0 || gz - half < 0 || gx + half >= s.fcols || gz + half >= s.frows) continue
        let sum = 0
        let k = 0
        for (let dz = -half; dz <= half; dz++) for (let dx = -half; dx <= half; dx++) {
          sum += s.fineGround[(gz + dz) * s.fcols + (gx + dx)]
          k++
        }
        s.ground[r * s.cols + c] = Math.round((sum / k) * 100) / 100
        done++
      }
    }
    /*
     * And CHECK it, because the failure above was invisible: the bake logged every post done, the city
     * looked plausible, and the only symptom was the coarse grid sitting a house's height away from the
     * tiles — which nothing would have noticed until a rider crossed the edge of the loaded ring.
     */
    const gaps: number[] = []
    for (let r = 0; r < s.rows; r++) {
      for (let c = 0; c < s.cols; c++) {
        const x = s.tx0 + c * STEP
        const z = s.tz0 + r * STEP
        if (!s.inFineGrid(x, z)) continue
        gaps.push(Math.abs(s.ground[r * s.cols + c] - sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, x, z)))
      }
    }
    gaps.sort((a, b) => a - b)
    const at = (q: number): number => gaps[Math.min(gaps.length - 1, Math.floor(gaps.length * q))]
    /*
     * The MEDIAN, not the maximum. What this is guarding against is the two grids being in different
     * FRAMES — the failure it was written for put a constant ~25 m between them everywhere — and a median
     * catches that outright. A maximum cannot be the test: a 20 m box average legitimately differs from a
     * point sample by metres on a cliff, and by more than that next to a NODATA hole the guard above only
     * partly cleaned up. Those are single posts; a frame error moves all of them.
     */
    console.log(`  coarse grid: ${done} of ${s.cols * s.rows} posts averaged down from the fine grid `
      + `(post-for-post gap: p50 ${at(0.5).toFixed(2)} p99 ${at(0.99).toFixed(2)} max ${at(1).toFixed(2)} m)`)
    if (!Number.isFinite(at(0.5)) || at(0.5) > 2) {
      throw new Error(`the coarse grid and the fine one are not in the same frame (median gap ${at(0.5).toFixed(2)} m) — the decimation is broken`)
    }
  }
  /*
   * The sea's surface in the DATUM frame, for `waterLevels` (BUGS.md #161). `shoreRaw − 1.5` is exactly the
   * level #58 flattened the bed to, so the water plane and the bed it covers are by construction the same
   * surface. The conversion happens here and only here, because here is where the datum exists.
   */
  /*
   * THE SEA IS AT MEAN SEA LEVEL, which in this datum frame is exactly `-datumRaw`. Nothing else is needed.
   *
   * This started as `shoreRaw - 1.5 - datumRaw`, a proxy: take the shoreline's 35th percentile and drop a
   * metre and a half. That was reasonable while the only water was ponds and a sliver of bay, and it broke
   * the moment BUGS.md #159 was properly fixed and the WHOLE coast entered `wetMask` — the shoreline sample
   * set changed underneath it and `shoreRaw` fell from +0.6 m to -1.4 m, putting the sea 2.9 m too low.
   *
   * Measured on the bake that exposed it: the Ferry Building plaza stood 5.7 m above the water where it
   * should stand about 3, the Embarcadero at Green Street 5.0 m, Pier 39 4.8 m. A render could not show this
   * — pier sheds genuinely do stand over water, so "too low" and "correct" look alike from the shore.
   */
  s.seaLevel = s.shoreRaw === null ? null : Math.round(-s.datumRaw * 100) / 100
  // a loop, not a spread: central the river city's grid is 340 000 samples, past what a call's arguments can hold
  let lo = Infinity
  let hi = -Infinity
  for (const g of s.ground) { if (g < lo) lo = g; if (g > hi) hi = g }
  const relief = hi - lo
  console.log(`  ground sampled: ${s.cols}x${s.rows} at ${STEP} m, ${relief.toFixed(0)} m of relief (bare earth)`)

  s.terrain = {
    x0: s.tx0, z0: s.tz0, step: STEP, cols: s.cols, rows: s.rows, heights: s.ground,
    src: `terrarium z${COARSE_ZOOM}+z${FINE_ZOOM}`, resM: Math.round(metresPerPixel(spec.centre.lat, COARSE_ZOOM) * 10) / 10,
  }
  /*
   * The fine grid as a package field. `splitPackage` cuts it into the tiles and it never reaches the index
   * — that is the whole point (#176: terrain was 20.5 MB of a 26.2 MB index, 78% of it, parsed on the main
   * thread before anything renders). `resM` is the SOURCE's resolution, not `step`: a tile must never
   * overstate its data, because everything downstream believes it.
   */
  s.terrainFine = {
    // only its provenance is used now (the shipped model's fine blocks carry it); the tiles are cut from `shipped`
    x0: s.fx0, z0: s.fz0, step: FINE_STEP, cols: s.fcols, rows: s.frows, heights: [],
    src: `terrarium z${FINE_ZOOM}`, resM: Math.round(metresPerPixel(spec.centre.lat, FINE_ZOOM) * 100) / 100,
  }
}
