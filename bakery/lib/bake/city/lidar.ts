/**
 * Lays the national lidar survey over both grids. Changes heights and fine.
 *
 * Takes: proj, fineBox, tx0, tz0, cols, rows, fx0, fz0, fcols, frows, heights, fine.
 * Leaves: lidarPosts, structMask.
 */
import { FINE_STEP, STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec } = given
  /*
   * PARIS'S LIDAR (owner, 2026-10-30: the Seine banks "way too wavy", "the ways are out of sync with the ground many times";
   * tools/ign-lidar.ts). The terrarium is SRTM-class over France and smears every quay wall into a slope; IGN's LiDAR HD
   * MNT is bare earth at 0.5–1 m. Where it has a value it replaces the fine sample, and the coarse posts inside it too, so
   * the far ground and the near agree; elsewhere (beyond the survey, a withheld zone) the terrarium stands.
   */
  s.lidarPosts = null
  // the structure mask (below, in the lidar's branch), kept for the street levelling
  s.structMask = null
  if (spec.region === 'paris') {
    const lidar = await (await import('../../../../tools/ign-lidar.ts')).ignLidar(s.fineBox)
    s.lidarPosts = new Uint8Array(s.fine.length)
    let taken = 0
    const diffs: number[] = []
    for (let r = 0; r < s.frows; r++) {
      for (let c = 0; c < s.fcols; c++) {
        const ll = s.proj.toLatLon({ x: s.fx0 + c * FINE_STEP, z: s.fz0 + r * FINE_STEP })
        const v = lidar.at(ll.lat, ll.lon)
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
        const v = lidar.at(ll.lat, ll.lon)
        if (v !== null) { s.heights[r * s.cols + c] = v; coarse++ }
      }
    }
    diffs.sort((a, b) => a - b)
    console.log(`  IGN LiDAR HD: ${lidar.tiles} tiles; ${taken} of ${s.fcols * s.frows} fine samples and ${coarse} coarse posts from the lidar `
      + `(lidar − terrarium: median ${diffs[diffs.length >> 1]?.toFixed(2)} m, 5–95% ${diffs[Math.floor(diffs.length * 0.05)]?.toFixed(1)}…${diffs[Math.floor(diffs.length * 0.95)]?.toFixed(1)} m)`)
  }
}
