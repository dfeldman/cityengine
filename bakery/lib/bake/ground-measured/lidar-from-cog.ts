/**
 * Lays a lidar survey over both grids that is published as Cloud Optimized GeoTIFFs in a Lambert projection; which one says the
 * parameter `cog`. Changes heights and fine, and names its maker in terrainCredit.
 *
 * Takes: proj, fineBox, tx0, tz0, cols, rows, fx0, fz0, fcols, frows, heights, fine, lidarPosts, terrainCredit.
 */
import { cog, lambert } from '../cog.ts'
import { overGrids } from '../over-grids.ts'
import type { Given, State } from '../city/state.ts'

export async function pass(s: State, { params }: Given): Promise<void> {
  const { files, folder, credit, lambert: grid, squares } = params.cog, metres = lambert(grid), b = s.fineBox
  const corners = [[b.south, b.west], [b.south, b.east], [b.north, b.west], [b.north, b.east]].map(([la, lo]) => metres(la, lo))
  const xs = corners.map((c) => c[0]), ys = corners.map((c) => c[1])
  const box: [number, number, number, number] = [Math.min(...xs) - 10, Math.min(...ys) - 10, Math.max(...xs) + 10, Math.max(...ys) + 10]
  // (one square for a map: beyond its edge the elevation tiles stand)
  const square = `${Math.floor((box[0] - squares.west) / squares.metres)}_${Math.floor((box[1] - squares.south) / squares.metres)}`
  s.terrainCredit += ` ${credit}`
  const survey = await cog(files.replaceAll('{square}', square), `${folder}/${square}`, box)
  console.log(`  ${folder}: ${survey.blocks} blocks of square ${square}; ${overGrids(s, (lat, lon) => survey.at(...metres(lat, lon)))}`)
}
