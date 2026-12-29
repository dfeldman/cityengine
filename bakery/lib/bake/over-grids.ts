/** Lays a survey over both grids: where it has a height, that is the ground; elsewhere the elevation tiles stand. */
import { FINE_STEP, STEP } from './sizes.ts'
import type { State } from './city/state.ts'

/** `at`: the survey's height at a point, null where it has none. Changes heights and fine, fills lidarPosts; returns what to tell. */
export function overGrids(s: State, at: (lat: number, lon: number) => number | null): string {
  s.lidarPosts = new Uint8Array(s.fine.length)
  let taken = 0
  const diffs: number[] = []
  for (let r = 0; r < s.frows; r++) {
    for (let c = 0; c < s.fcols; c++) {
      const ll = s.proj.toLatLon({ x: s.fx0 + c * FINE_STEP, z: s.fz0 + r * FINE_STEP })
      const v = at(ll.lat, ll.lon)
      if (v === null) continue
      const i = r * s.fcols + c
      if ((r * 7 + c) % 97 === 0) diffs.push(v - s.fine[i])
      s.fine[i] = v
      s.lidarPosts[i] = 1
      taken++
    }
  }
  let coarse = 0
  for (let r = 0; r < s.rows; r++) {
    for (let c = 0; c < s.cols; c++) {
      const ll = s.proj.toLatLon({ x: s.tx0 + c * STEP, z: s.tz0 + r * STEP })
      const v = at(ll.lat, ll.lon)
      if (v !== null) { s.heights[r * s.cols + c] = v; coarse++ }
    }
  }
  diffs.sort((a, b) => a - b)
  return `${taken} of ${s.fcols * s.frows} fine samples and ${coarse} coarse posts from the lidar `
    + `(lidar − terrarium: median ${diffs[diffs.length >> 1]?.toFixed(2)} m, 5–95% ${diffs[Math.floor(diffs.length * 0.05)]?.toFixed(1)}…${diffs[Math.floor(diffs.length * 0.95)]?.toFixed(1)} m)`
}
