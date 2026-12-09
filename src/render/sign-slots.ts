/*
 * WHERE A SHOP SIGN FITS on the wall the builder actually drew (buildings.ts `DrawnWall`): the fascia board on the ground storey
 * under its top, clear of every balcony, cornice, canopy, bay, awning and arch the wall wears, and the hanging blade beside it
 * clear of the same. Owner, 2026-12-06: "poi signs on businesses are often intersecting building elements including the awning
 * or balcony or colonnade … it happens almost every time." The signs had planned the building again from fewer inputs than the
 * builder and never looked at what stuck out; now they read the drawn wall and slide, drop or give up.
 *
 * All the numbers are here to tune.
 */
import type { DrawnWall, WallObstacle } from './buildings.ts'

export const SLOT = {
  /** the board's half-height (signs.ts `board`) and how far it stands off the wall */
  boardHalf: 0.42,
  standoff: 0.45,
  /** an obstacle shallower than standoff − this is behind the board (a pier, a reveal) and does not block it */
  behind: 0.06,
  /** the board's top this far under the ground storey's top, and its centre ideally `ideal` under it */
  topGap: 0.12,
  ideal: 0.62,
  /** the board's bottom never lower than this over the wall's foot (head room on the pavement) */
  minBottom: 2.0,
  /** clear space round a board, along the wall and up/down */
  clearT: 0.1,
  clearY: 0.05,
  /** how far a board may slide along the wall from its shop, and the step it tries */
  maxSlide: 6,
  stepT: 0.25,
  stepY: 0.1,
  /** a ground storey too low for a board under its top may have one across the storey line, up to this far over it, where nothing sticks out there */
  over: 0.9,
  /** a board narrows to this share of its width before it gives up a wall */
  minShrink: 0.6,
  /** keep this far in from the wall's ends */
  endGap: 0.15,
  /** least gap between two boards on one wall */
  boardGap: 0.3,
  blade: {
    /** beyond the board's end along the wall */
    gap: 0.5,
    /** out from the wall (signs.ts `projectingSigns`: 1.02 for a blade, 1.2 for the pharmacy cross) */
    reach: 1.25,
    /** a blade's height with its iron and bracket, and its bottom over the board's top */
    height: 1.8,
    lift: 0.18,
    /** an obstacle shallower than this is flat on the wall (a sill, a string course, a pilaster): the blade, 0.14 m out, clears it
     *  and its bracket is fixed over it; these kinds stop a blade whatever their depth */
    flat: 0.3,
    always: ['balcony', 'awning', 'canopy', 'bay', 'turret', 'fireEscape', 'arch', 'gable'],
    halfT: 0.08,
    clearY: 0.08,
  },
} as const

/** the wall frame: along, out and the outward normal */
export function wallFrame(w: DrawnWall): { ux: number; uz: number; nx: number; nz: number } {
  const ux = (w.bx - w.ax) / w.len
  const uz = (w.bz - w.az) / w.len
  return { ux, uz, nx: uz, nz: -ux }
}

/** The wall of `walls` nearest (px, pz) that has a ground storey at street level, and how far along it the point projects. */
export function nearestWall(walls: DrawnWall[], px: number, pz: number, maxD = 14, minLen = 2.4): { w: DrawnWall; t: number } | null {
  let best: { w: DrawnWall; t: number } | null = null
  let bestD = maxD
  for (const w of walls) {
    if (w.groundTop === null || w.len < minLen) continue
    const { ux, uz } = wallFrame(w)
    const t = Math.max(0, Math.min(w.len, (px - w.ax) * ux + (pz - w.az) * uz))
    const d = Math.hypot(px - (w.ax + ux * t), pz - (w.az + uz * t))
    if (d < bestD) { bestD = d; best = { w, t } }
  }
  return best
}

const overlaps = (a0: number, a1: number, b0: number, b1: number): boolean => a0 < b1 && b0 < a1

export interface BoardSlot { t: number; y: number; width: number }

/**
 * A free patch for a board `width` wide near `t` along `w`: centred as near `t` as it can be, as near the ideal height as it can
 * be, narrower if it must. `extra`: boards already on this wall. Null where the wall has no room.
 */
export function boardSlot(w: DrawnWall, t: number, width: number, extra: WallObstacle[] = [],
                          /** the pavement's height in front of the wall at t (on a slope above the wall's foot) */
                          groundAt: (t: number) => number = () => w.base): BoardSlot | null {
  if (w.groundTop === null) return null
  const S = SLOT
  const hi = w.groundTop - S.topGap - S.boardHalf
  // heights to try at one place along: the ideal first, then out from it; never lower than head room over the pavement there
  const heights = (tc: number, half: number): number[] => {
    const g = Math.max(w.base, groundAt(tc - half), groundAt(tc + half))
    const lo = g + S.minBottom + S.boardHalf
    if (hi < lo) {
      // across the storey line, lowest first (the obstacle test keeps it off a string course or a balcony there)
      const ys: number[] = []
      for (let y = lo; y <= w.groundTop! + S.over - S.boardHalf + 1e-6; y += S.stepY) ys.push(y)
      return ys
    }
    const ideal = Math.max(lo, Math.min(hi, w.groundTop! - S.ideal))
    const ys: number[] = [ideal]
    for (let k = 1; ideal - k * S.stepY >= lo - 1e-6 || ideal + k * S.stepY <= hi + 1e-6; k++) {
      if (ideal - k * S.stepY >= lo - 1e-6) ys.push(ideal - k * S.stepY)
      if (ideal + k * S.stepY <= hi + 1e-6) ys.push(ideal + k * S.stepY)
    }
    return ys
  }
  const blocks = [...w.obstacles, ...extra].filter((o) => o.kind === 'board' || o.d > S.standoff - S.behind)
  for (let shrink = 1; shrink >= S.minShrink - 1e-6; shrink -= 0.2) {
    const wd = Math.min(width * shrink, w.len - 2 * S.endGap)
    if (wd < width * S.minShrink) return null
    const half = wd / 2
    const tMin = S.endGap + half
    const tMax = w.len - S.endGap - half
    if (tMax < tMin) continue
    const t0 = Math.max(tMin, Math.min(tMax, t))
    for (let k = 0; k * S.stepT <= S.maxSlide; k++) {
      for (const dir of k === 0 ? [0] : [1, -1]) {
        const tc = t0 + dir * k * S.stepT
        if (tc < tMin - 1e-6 || tc > tMax + 1e-6) continue
        for (const y of heights(tc, half)) {
          const hit = blocks.some((o) => overlaps(tc - half - S.clearT, tc + half + S.clearT, o.t0, o.t1)
            && overlaps(y - S.boardHalf - S.clearY, y + S.boardHalf + S.clearY, o.y0, o.y1))
          if (!hit) return { t: tc, y, width: wd }
        }
      }
    }
  }
  return null
}

/** the board just placed, as an obstacle for the next one on its wall */
export function boardObstacle(s: BoardSlot): WallObstacle {
  const g = SLOT.boardGap
  return { t0: s.t - s.width / 2 - g, t1: s.t + s.width / 2 + g, y0: s.y - SLOT.boardHalf, y1: s.y + SLOT.boardHalf, d: SLOT.standoff, kind: 'board' }
}

/**
 * Where a hanging sign goes beside board `s`: off its right-hand end (ahead along the wall), else its left, at the usual lift
 * over the board or lower, never over the wall's top. `side` is +1 for ahead; null where neither side is clear.
 */
export function bladeSlot(w: DrawnWall, s: BoardSlot): { t: number; y0: number; side: 1 | -1 } | null {
  const B = SLOT.blade
  const blocks = w.obstacles.filter((o) => o.d > B.flat || (B.always as readonly string[]).includes(o.kind))
  const yTop = w.top
  const yBest = s.y + SLOT.boardHalf + B.lift
  const yLow = s.y + SLOT.boardHalf + 0.04
  for (const side of [1, -1] as const) {
    const t = s.t + side * (s.width / 2 + B.gap)
    if (t < SLOT.endGap || t > w.len - SLOT.endGap) continue
    for (let y0 = yBest; y0 >= yLow - 1e-6; y0 -= SLOT.stepY) {
      if (y0 + B.height > yTop) continue
      const hit = blocks.some((o) => overlaps(t - B.halfT, t + B.halfT, o.t0, o.t1) && overlaps(y0 - B.clearY, y0 + B.height + B.clearY, o.y0, o.y1))
      if (!hit) return { t, y0, side }
    }
  }
  return null
}
