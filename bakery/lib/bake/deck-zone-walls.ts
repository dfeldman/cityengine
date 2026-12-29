/** Walls at the edges of the zones with authored levels (deck-zones.ts), and which of two for the same edge stays. */
import type { QuayWall } from '../../../src/city/package.ts'

/** wall pieces from two rings (or a river wall and a level wall) along the same line z-fight: keep the first within DZ_WALL_SAME */
const DZ_WALL_SAME = 1.0
/** (`bySegment`, the band, 2026-11-09) a piece is the same wall as a kept one when its middle lies within DZ_WALL_SAME of the kept
 *  piece's SEGMENT and it runs within DZ_WALL_SAME_DEG of it: two coincident BD TOPO lines (a Quai and a Mur on one wall) cut at
 *  different phases kept every other piece of the second by middles alone — 2 m pieces 4 m apart z-fighting along the first */
const DZ_WALL_SAME_DEG = 25
/** the pieces near a segment-wise: does a piece lie (its middle within `r` of a filed piece's segment, within DZ_WALL_SAME_DEG of it)? */
export function wallNear(ws: QuayWall[], r: number): (w: QuayWall) => boolean {
  const C = 4, grid = new Map<string, QuayWall[]>(), cos = Math.cos(DZ_WALL_SAME_DEG * Math.PI / 180)
  for (const w of ws) for (const [x, z] of [[w.ax, w.az], [(w.ax + w.bx) / 2, (w.az + w.bz) / 2], [w.bx, w.bz]]) {
    const key = `${Math.floor(x / C)},${Math.floor(z / C)}`, l = grid.get(key); if (!l) grid.set(key, [w]); else if (l[l.length - 1] !== w) l.push(w)
  }
  return (w) => {
    const mx = (w.ax + w.bx) / 2, mz = (w.az + w.bz) / 2, L = Math.hypot(w.bx - w.ax, w.bz - w.az) || 1, cx = Math.floor(mx / C), cz = Math.floor(mz / C)
    for (let i = cx - 1; i <= cx + 1; i++) for (let j = cz - 1; j <= cz + 1; j++) for (const k of grid.get(`${i},${j}`) ?? []) {
      const dx = k.bx - k.ax, dz = k.bz - k.az, kl = Math.hypot(dx, dz) || 1
      if (Math.abs((dx * (w.bx - w.ax) + dz * (w.bz - w.az)) / (kl * L)) < cos) continue
      const t = ((mx - k.ax) * dx + (mz - k.az) * dz) / (kl * kl)
      if (t < -0.25 || t > 1.25) continue
      const tc = Math.max(0, Math.min(1, t))
      if (Math.hypot(k.ax + dx * tc - mx, k.az + dz * tc - mz) < r) return true
    }
    return false
  }
}
/** (the band) a city quay wall piece this near a zone's wall, segment-wise, yields to it (bake.ts): the zone's walls are cut on the
 *  band's own ground; the old midpoint test kept every other zone piece beside a city wall (4 m and 2 m pieces), both drawn */
export const DZ_WALL_YIELD = 1.5
/** (the band) a city piece within DZ_WALL_PAIR m of a zone wall, parallel, whose top stands DZ_WALL_TOP_TOL m over the shipped ground behind it, goes too */
export const DZ_WALL_PAIR = 6, DZ_WALL_TOP_TOL = 1.0
export function dedupeWalls(ws: QuayWall[], bySegment = false): QuayWall[] {
  if (bySegment) {
    const C = 4, grid = new Map<string, QuayWall[]>(), kept: QuayWall[] = [], cos = Math.cos(DZ_WALL_SAME_DEG * Math.PI / 180)
    for (const w of ws) {
      const mx = (w.ax + w.bx) / 2, mz = (w.az + w.bz) / 2, L = Math.hypot(w.bx - w.ax, w.bz - w.az) || 1
      const cx = Math.floor(mx / C), cz = Math.floor(mz / C)
      let dup = false
      for (let i = cx - 1; i <= cx + 1 && !dup; i++) for (let j = cz - 1; j <= cz + 1 && !dup; j++) for (const k of grid.get(`${i},${j}`) ?? []) {
        const dx = k.bx - k.ax, dz = k.bz - k.az, kl = Math.hypot(dx, dz) || 1
        if (Math.abs((dx * (w.bx - w.ax) + dz * (w.bz - w.az)) / (kl * L)) < cos) continue
        const t = ((mx - k.ax) * dx + (mz - k.az) * dz) / (kl * kl)
        if (t < 0 || t > 1) continue // (the next piece along the same line: its middle projects past this one's end)
        if (Math.hypot(k.ax + dx * t - mx, k.az + dz * t - mz) < DZ_WALL_SAME) { dup = true; break }
      }
      if (dup) continue
      kept.push(w)
      // filed under every cell its segment's ends and middle touch
      for (const [x, z] of [[w.ax, w.az], [mx, mz], [w.bx, w.bz]]) { const key = `${Math.floor(x / C)},${Math.floor(z / C)}`; const l = grid.get(key); if (!l) grid.set(key, [w]); else if (l[l.length - 1] !== w) l.push(w) }
    }
    return kept
  }
  const kept: QuayWall[] = []
  for (const w of ws) {
    const mx = (w.ax + w.bx) / 2, mz = (w.az + w.bz) / 2
    if (kept.some((k) => Math.hypot((k.ax + k.bx) / 2 - mx, (k.az + k.bz) / 2 - mz) < DZ_WALL_SAME)) continue
    kept.push(w)
  }
  return kept
}
