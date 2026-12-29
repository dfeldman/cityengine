/**
 * Lays the lidar of single zones, and the grounds the region levels by hand. Changes the fine ground.
 *
 * Takes: proj, streetRegion, fx0, fz0, fcols, frows, inRing, fineWet, fineGround.
 */
import { existsSync, readFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { zonesAt } from '../../../../src/map/zones.ts'
import { loadZones } from '../hand-files.ts'
import { sampleGridF } from '../relief.ts'
import { ROOT } from '../root.ts'
import { FINE_STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec, less } = given
  /*
   * …and where a zone says `lidar: true`, the LIDAR bare earth (tools/lidar/dtm.py → tools/cache/lidar/dtm-<city>.json):
   * the zoom-15 tiles top out at ~37° at Lands End however little they are smoothed, the data itself being blurred,
   * and the cliffs "look wrong when smoothed over" (owner, 2026-10-06). The lidar has them at up to 81°. Sampled
   * bilinearly at each fine post; shifted by the median difference between the two over the zone, so the datums
   * (NAVD88 and the tiles') agree; a post with no lidar ground under it, or in the water, keeps the tile's height.
   */
  {
    const dtmFile = resolve(ROOT, 'tools', 'cache', 'lidar', `dtm-${spec.id}.json`)
    const lidarZones = loadZones(spec, (lat, lon) => s.proj.toLocal({ lat, lon })).filter((zn) => zn.props.lidar)
    if (lidarZones.length && !existsSync(dtmFile)) less('usgs-lidar', new Error(`no download tools/cache/lidar/dtm-${spec.id}.json: ${lidarZones.length} zone(s) ask for lidar ground (made by hand: tools/lidar/dtm.py)`))
    if (lidarZones.length && existsSync(dtmFile)) {
      const dtm = JSON.parse(readFileSync(dtmFile, 'utf8')) as { zones: { name: string; x0: number; z0: number; step: number; cols: number; rows: number; h: (number | null)[] }[] }
      for (const g of dtm.zones) {
        const zn = lidarZones.find((q) => q.name === g.name)
        if (!zn) continue
        const at = (x: number, z: number): number | null => {
          const fc = (x - g.x0) / g.step, fr = (z - g.z0) / g.step
          const c = Math.floor(fc), r = Math.floor(fr)
          if (c < 0 || r < 0 || c + 1 >= g.cols || r + 1 >= g.rows) return null
          const v = [g.h[r * g.cols + c], g.h[r * g.cols + c + 1], g.h[(r + 1) * g.cols + c], g.h[(r + 1) * g.cols + c + 1]]
          if (v.some((q) => q === null)) return null
          const tx = fc - c, tz = fr - r
          return ((v[0]! * (1 - tx) + v[1]! * tx) * (1 - tz) + (v[2]! * (1 - tx) + v[3]! * tx) * tz)
        }
        const posts: [number, number][] = []
        const diffs: number[] = []
        const [x0, z0, x1, z1] = zn.bbox
        for (let r = Math.max(0, Math.floor((z0 - s.fz0) / FINE_STEP)); r < Math.min(s.frows, Math.ceil((z1 - s.fz0) / FINE_STEP)); r++) {
          for (let c = Math.max(0, Math.floor((x0 - s.fx0) / FINE_STEP)); c < Math.min(s.fcols, Math.ceil((x1 - s.fx0) / FINE_STEP)); c++) {
            const i = r * s.fcols + c
            if (s.fineWet[i] || !zonesAt([zn], s.fx0 + c * FINE_STEP, s.fz0 + r * FINE_STEP).length) continue
            const v = at(s.fx0 + c * FINE_STEP, s.fz0 + r * FINE_STEP)
            if (v === null) continue
            posts.push([i, v])
            diffs.push(s.fineGround[i] - v)
          }
        }
        if (!posts.length) continue
        diffs.sort((p, q) => p - q)
        const shift = diffs[diffs.length >> 1]
        for (const [i, v] of posts) s.fineGround[i] = v + shift
        console.log(`  lidar ground in ${g.name}: ${posts.length} fine posts (datum shift ${shift.toFixed(2)} m)`)
      }
    }
  }
  /*
   * THE COUR NAPOLÉON IS NOT A PIT (owner, 2026-10-30, 48.860979, 2.336218). Through the Pyramid's glass and its basins the survey read the
   * hall under the court: bare earth at −6 m, against +1 m at the court's west end, and water drawn at its lowest bank less the river's drop
   * stood in a stone pit 6 m deep, the pyramids at the bottom of it. A ring a region names (`levelGrounds`) is levelled at the median
   * height of its edge, eased back into the ground over 12 m outside it.
   */
  for (const lv of s.streetRegion.levelGrounds ?? []) {
    const r: number[] = lv.ring.flatMap(([lat, lon]) => { const q = s.proj.toLocal({ lat, lon }); return [q.x, q.z] })
    const edge: number[] = []
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    const seg = (i: number, x: number, z: number): number => {
      const j = (i + 2) % r.length, dx = r[j] - r[i], dz = r[j + 1] - r[i + 1]
      const t = Math.max(0, Math.min(1, ((x - r[i]) * dx + (z - r[i + 1]) * dz) / (dx * dx + dz * dz || 1)))
      return Math.hypot(r[i] + dx * t - x, r[i + 1] + dz * t - z)
    }
    for (let i = 0; i < r.length; i += 2) {
      x0 = Math.min(x0, r[i]); x1 = Math.max(x1, r[i]); z0 = Math.min(z0, r[i + 1]); z1 = Math.max(z1, r[i + 1])
      const j = (i + 2) % r.length, L = Math.hypot(r[j] - r[i], r[j + 1] - r[i + 1])
      for (let d = 0; d < L; d += FINE_STEP) edge.push(sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, r[i] + ((r[j] - r[i]) * d) / L, r[i + 1] + ((r[j + 1] - r[i + 1]) * d) / L))
    }
    edge.sort((a, b) => a - b)
    // (`at`: the level is the ground's height at that point, for a platform whose rim is lower than its middle — the
    // Château de Versailles' courts, whose edge median sat 9 m under the cour royale: the datum-free way to say "as high as there")
    const atP = lv.at ? s.proj.toLocal({ lat: lv.at[0], lon: lv.at[1] }) : null
    const y = lv.y ?? (atP ? sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, atP.x, atP.z) : edge[edge.length >> 1])
    const FADE = lv.fade ?? 12
    let n = 0
    for (let rr = Math.max(0, Math.floor((z0 - FADE - s.fz0) / FINE_STEP)); rr <= Math.min(s.frows - 1, Math.ceil((z1 + FADE - s.fz0) / FINE_STEP)); rr++) {
      for (let c = Math.max(0, Math.floor((x0 - FADE - s.fx0) / FINE_STEP)); c <= Math.min(s.fcols - 1, Math.ceil((x1 + FADE - s.fx0) / FINE_STEP)); c++) {
        const i = rr * s.fcols + c
        const x = s.fx0 + c * FINE_STEP, z = s.fz0 + rr * FINE_STEP
        let k = 1
        if (!s.inRing(r, x, z)) {
          let d = Infinity
          for (let q = 0; q < r.length; q += 2) d = Math.min(d, seg(q, x, z))
          if (d >= FADE) continue
          k = 1 - d / FADE
        }
        s.fineGround[i] += (y - s.fineGround[i]) * k
        n++
      }
    }
    console.log(`  ${lv.name}: ${n} fine posts levelled at ${y.toFixed(2)} m`)
  }
}
