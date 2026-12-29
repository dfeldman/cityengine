/**
 * Sinks the beds of ponds, of the river and of the sea under their water. Changes both grids.
 *
 * Takes: areas, cols, rows, fx0, fz0, fcols, frows, inRing, lidarPosts, wetMask, fineWet, ground, fineGround.
 * Leaves: shoreRaw.
 */
import { sampleGridF } from '../relief.ts'
import { FINE_STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  /*
   * POND BEDS (2026-10-26). The lidar has no ground returns over water, and the tiles' height there is a smoothed
   * blur of the banks round it — so a pond came out as a MOUND under its water plane: in the garden test area the
   * Japanese Tea Garden's Main Pond's bed stood 1.7 m over its own water (a pond's level is its lowest bank,
   * city/package.ts waterLevels), and from the south bank the water plane cut across a green hill with the far
   * bank's rocks in the air over it. A small body of water — a pond, a lake; not the sea or a river, which keep #58's
   * rule below — has a bed: every fine post well inside its ring goes down to half a metre under its level, the level
   * taken as waterLevels takes it, off its ring's vertices. Posts within a grid step of the ring are left, so the
   * vertices' own samples (and so the level) do not move. The coarse grid is averaged down from the fine one later,
   * and follows.
   */
  {
    const edgeDist = (r: number[], x: number, z: number): number => {
      let best = Infinity
      for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) {
        const ax = r[j], az = r[j + 1], dx = r[i] - ax, dz = r[i + 1] - az
        const t = Math.max(0, Math.min(1, ((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz || 1)))
        best = Math.min(best, Math.hypot(ax + dx * t - x, az + dz * t - z))
      }
      return best
    }
    let beds = 0, ponds = 0
    for (const a of s.areas) {
      if (a.kind !== 'water' || a.sea) continue
      const r = a.ring
      let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
      for (let i = 0; i < r.length; i += 2) { x0 = Math.min(x0, r[i]); x1 = Math.max(x1, r[i]); z0 = Math.min(z0, r[i + 1]); z1 = Math.max(z1, r[i + 1]) }
      // (a lake at most — Stow Lake is 150 m across; the bay and the rivers are kilometres)
      if ((x1 - x0) * (z1 - z0) > 250_000) continue
      const hs: number[] = []
      for (let i = 0; i < r.length; i += 2) hs.push(sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, r[i], r[i + 1]))
      hs.sort((p, q) => p - q)
      const lv = hs[0]
      if (!Number.isFinite(lv)) continue
      /*
       * …and only where the level can be trusted: it is the LOWEST bank vertex (waterLevels), and round Stow Lake the
       * banks the tiles give run 8 m apart (median 6 m over the lowest), so the lake is drawn 6 m under most of its
       * shore. Lowering its bed to that cut 5 m cliffs round the lake and left the Golden Gate Pavilion half in the
       * ground (owner, 2026-10-26). A ring whose median bank stands more than 1.5 m over its lowest has a terrain
       * problem the bed cannot fix, and is left as it was.
       */
      if (hs[hs.length >> 1] - lv > 1.5) continue
      const bed = lv - 0.5
      let n = 0
      for (let rr = Math.max(0, Math.floor((z0 - s.fz0) / FINE_STEP)); rr <= Math.min(s.frows - 1, Math.ceil((z1 - s.fz0) / FINE_STEP)); rr++) {
        for (let c = Math.max(0, Math.floor((x0 - s.fx0) / FINE_STEP)); c <= Math.min(s.fcols - 1, Math.ceil((x1 - s.fx0) / FINE_STEP)); c++) {
          const i = rr * s.fcols + c
          if (s.fineGround[i] <= bed) continue
          const x = s.fx0 + c * FINE_STEP, z = s.fz0 + rr * FINE_STEP
          if (!s.inRing(r, x, z) || (a.holes ?? []).some((h) => s.inRing(h, x, z)) || edgeDist(r, x, z) < FINE_STEP * 0.9) continue
          s.fineGround[i] = bed
          n++
        }
      }
      if (n) { beds += n; ponds++ }
    }
    if (ponds) console.log(`  pond beds: ${beds} fine posts in ${ponds} ponds lowered to half a metre under their water`)
  }
  /*
   * THE LIDAR'S RIVER IS ITS SURFACE, not its bed: an MNT reads the water, not unevenly but a metre out here and there, and the
   * plane is drawn from the banks, so strips of "bed" stood over the water all along the Seine as flat grey-blue mudflats (Pont
   * Neuf, 2026-10-30). So every wet post not on the shore goes under. The shore keeps its height, and the quays their walls.
   */
  if (s.lidarPosts) {
    let under = 0
    for (let r = 1; r < s.frows - 1; r++) {
      for (let c = 1; c < s.fcols - 1; c++) {
        const i = r * s.fcols + c
        if (!s.lidarPosts[i] || !s.fineWet[i] || !s.fineWet[i - 1] || !s.fineWet[i + 1] || !s.fineWet[i - s.fcols] || !s.fineWet[i + s.fcols]) continue
        s.fineGround[i] -= 3
        under++
      }
    }
    console.log(`  river beds: ${under} fine posts of lidar's water surface taken 3 m down`)
  }
  /*
   * The sea bed is not the ground (BUGS.md #58). The elevation tiles carry BATHYMETRY: off the Embarcadero the
   * bay floor drops to −108 m, so the shoreline came out as a cliff, the water plane sat in a pit far out from
   * the quays, and the piers — which stand on the bed — hung over a canyon or appeared to be on dry land.
   * A bay is flat and shallow as far as a rider can tell: every wet sample well below the shore is brought up
   * to just under the level of the land round it, which is what the water plane is drawn at.
   */
  /*
   * `shore` is hoisted because the SEA'S SURFACE is the same number (BUGS.md #161). Note the frame: this runs
   * BEFORE the datum subtraction below, so `shore` and `shore − 1.5` are RAW elevations — true metres above
   * sea level, which is why `shore` reads a sensible 0.6 m on a coastline. Converting it to the datum frame
   * is done once, at the datum, and nowhere else.
   */
  s.shoreRaw = null
  {
    const shoreline: number[] = []
    for (let r = 1; r < s.rows - 1; r++) {
      for (let c = 1; c < s.cols - 1; c++) {
        const i = r * s.cols + c
        if (s.wetMask[i]) continue
        const wetBeside = s.wetMask[i - 1] || s.wetMask[i + 1] || s.wetMask[i - s.cols] || s.wetMask[i + s.cols]
        if (wetBeside) shoreline.push(s.ground[i])
      }
    }
    // (only where there IS a sea: a bake with none — jtg-mini, 450 m round the Japanese Tea Garden — took its "shore"
    //  from the ponds' own banks and raised every pond's bed to it, 3 m over the water, a mound under each water plane
    //  with the bank's rocks in the air round it, 2026-10-26)
    if (shoreline.length > 0 && s.areas.some((a) => a.kind === 'water' && a.sea)) {
      shoreline.sort((a, b) => a - b)
      const shore = shoreline[Math.floor(shoreline.length * 0.35)]
      s.shoreRaw = shore
      let raised = 0
      for (let i = 0; i < s.ground.length; i++) {
        if (s.wetMask[i] && s.ground[i] < shore - 3) { s.ground[i] = shore - 1.5; raised++ }
      }
      // the SAME shore, on the fine grid: two grids flattened to two different levels is a step at the
      // waterline and a seam between the ocean and the bay, which is exactly what BUGS.md #161 cost a day to
      for (let i = 0; i < s.fineGround.length; i++) {
        if (s.fineWet[i] && s.fineGround[i] < shore - 3) s.fineGround[i] = shore - 1.5
      }
      if (raised > 0) console.log(`  sea bed flattened: ${raised} samples brought up to ${(shore - 1.5).toFixed(1)} m (shore ${shore.toFixed(1)} m)`)
    }
  }
}
