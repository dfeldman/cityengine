/**
 * Lays the national lidar survey over both grids. Changes heights and fine.
 *
 * Takes: proj, fineBox, tx0, tz0, cols, rows, fx0, fz0, fcols, frows, heights, fine, lidarPosts.
 */
import { overGrids } from '../over-grids.ts'
import type { Given, State } from '../city/state.ts'

export async function pass(s: State, _given: Given): Promise<void> {
  /*
   * THE RIVER CITY'S LIDAR (owner, 2026-10-30: the river banks "way too wavy", "the ways are out of sync with the ground many times";
   * tools/ign-lidar.ts). The terrarium is SRTM-class over France and smears every quay wall into a slope; IGN's LiDAR HD
   * MNT is bare earth at 0.5–1 m. Where it has a value it replaces the fine sample, and the coarse posts inside it too, so
   * the far ground and the near agree; elsewhere (beyond the survey, a withheld zone) the terrarium stands.
   */
  const lidar = await (await import('../../../../tools/ign-lidar.ts')).ignLidar(s.fineBox)
  console.log(`  IGN LiDAR HD: ${lidar.tiles} tiles; ${overGrids(s, lidar.at)}`)
}
