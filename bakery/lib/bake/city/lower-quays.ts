/**
 * Makes a shelf of the lower quays: level ground along the river under the quay wall, where the survey has a slope. Changes the
 * fine ground.
 *
 * Takes: bandAt, streetRegion, kept, fx0, fz0, fcols, frows, wetIndex, fineGround, shelfPosts.
 */
import { unpackPoints } from '../../../../src/city/package.ts'
import { named } from '../named.ts'
import { sampleGridF } from '../relief.ts'
import { FINE_STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, { params }: Given): void {
  const quay = named(params['quay-streets'])
  /*
   * THE LOWER QUAYS ARE A SHELF, NOT A SLOPE (owner, 2026-11-05, Port du Louvre 48.860476, 2.330698): the survey's ground
   * between a quay street and the river is a smooth grass bank, where the river city has a vertical wall and a wide cobbled lower
   * quay at one level. Every LQ_STEP m along every quay street (parameter `quay-streets`), stepping out to the water: a sample is a lower quay
   * where the ground falls LQ_MIN_DROP or more from the street to LQ_BANK m short of the water. OSM cuts a quay into
   * many short ways, so the samples are pooled across ALL of them: each one's shelf is the median level of the good
   * samples within LQ_LEVEL_R m (a single sample on the slope reads too high), and a majority over LQ_VOTE_R m decides
   * where the shelf is, so it neither stops and starts nor reaches a stray bank. From the slope's top to the water the
   * ground is set to the shelf; render/quays.ts finds it and draws the wall, the setts and the stairs.
   */
  // the shelf's posts, so the tiles they are in ship the 4 m ground (a 20 m post cannot hold a wall)
  {
    const LQ_STEP = 2, LQ_REACH = 80, LQ_TOP_FALL = 0.8, LQ_MIN_DROP = 2.5, LQ_BANK = 3, LQ_LEVEL_R = 250, LQ_VOTE_R = 35, LQ_VOTE = 0.5
    const G = (x: number, z: number): number => sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, x, z)
    // never at a bridge's end: the square a bridge lands on stays at the street's level (Pont d'Iéna, Place de Varsovie)
    const LQ_BRIDGE_CLEAR = 8
    const bridgeLines = s.kept.filter((b) => b.bridge).map((b) => ({ p: unpackPoints(b.points), r: b.width / 2 + LQ_BRIDGE_CLEAR }))
    const nearBridge = (x: number, z: number): boolean => bridgeLines.some(({ p, r }) => {
      for (let i = 1; i < p.length; i++) {
        const a = p[i - 1], b = p[i], dx = b.x - a.x, dz = b.z - a.z
        const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1)))
        if (Math.hypot(a.x + dx * t - x, a.z + dz * t - z) < r) return true
      }
      return false
    })
    type S = { x: number; z: number; vx: number; vz: number; l: number; top: number; edge: number; street: number; y: number; ok: boolean }
    const ss: S[] = []
    const lq = s.streetRegion.lowerQuays ? new Set(s.streetRegion.lowerQuays) : null
    for (const e of s.kept) {
      if (!e.name || !quay(e.name) || e.foot || e.bridge || e.tunnel || (lq && !lq.has(e.name))) continue
      const pts = unpackPoints(e.points)
      const d = e.width / 2 + e.walk + 0.15
      for (let i = 1; i < pts.length; i++) {
        const a = pts[i - 1], b = pts[i]
        const seg = Math.hypot(b.x - a.x, b.z - a.z)
        if (seg < 0.1) continue
        const ux = (b.x - a.x) / seg, uz = (b.z - a.z) / seg
        for (let t = 0; t < seg - 1e-6; t += LQ_STEP) {
          const l = Math.min(LQ_STEP, seg - t)
          const x = a.x + ux * (t + l / 2), z = a.z + uz * (t + l / 2)
          let side = 0, edge = Infinity
          for (const sd of [-1, 1]) for (let o = d; o <= d + LQ_REACH; o += 1) {
            if (s.wetIndex(x - uz * sd * o, z + ux * sd * o) !== null) { if (o < edge) { edge = o; side = sd } break }
          }
          if (side === 0 || nearBridge(x, z)) continue
          const st: S = { x, z, vx: -uz * side, vz: ux * side, l, top: -1, edge, street: 0, y: 0, ok: false }
          const at = (o: number): number => G(x + st.vx * o, z + st.vz * o)
          st.street = at(d)
          // (the wall's top scanned back in from the water, not the first fall out from the street: a trench between them —
          //  the Quai de Bercy's lid tunnel, 2026-11-07 — took the cycle track beyond it down to the shelf)
          for (let o = Math.floor(edge - LQ_BANK); o >= d; o -= 1) if (at(o) >= st.street - LQ_TOP_FALL) { st.top = o + 1 < edge - LQ_BANK ? o + 1 : -1; break }
          st.y = at(edge - LQ_BANK)
          st.ok = st.top > 0 && st.street - st.y >= LQ_MIN_DROP && !nearBridge(x + st.vx * st.top, z + st.vz * st.top)
          ss.push(st)
        }
      }
    }
    // a coarse bucket grid for the neighbourhood queries
    const CELL = LQ_LEVEL_R
    const buckets = new Map<string, S[]>()
    for (const q of ss) { const k = `${Math.floor(q.x / CELL)},${Math.floor(q.z / CELL)}`; (buckets.get(k) ?? buckets.set(k, []).get(k)!).push(q) }
    const near = (q: S, r: number): S[] => {
      const out: S[] = []
      const cx = Math.floor(q.x / CELL), cz = Math.floor(q.z / CELL)
      for (let i = -1; i <= 1; i++) for (let j = -1; j <= 1; j++) for (const o of buckets.get(`${cx + i},${cz + j}`) ?? []) if (Math.hypot(o.x - q.x, o.z - q.z) < r) out.push(o)
      return out
    }
    const level = ss.map((q) => {
      const ys = near(q, LQ_LEVEL_R).filter((o) => o.ok).map((o) => o.y).sort((a, b) => a - b)
      return ys.length ? ys[ys.length >> 1] : NaN
    })
    const good = ss.map((q, i) => {
      const n = near(q, LQ_VOTE_R)
      return n.filter((o) => o.ok).length >= LQ_VOTE * n.length && Number.isFinite(level[i]) && q.street - level[i] >= LQ_MIN_DROP
    })
    let posts = 0, kept2 = 0
    // (a post whose ground is still up at the street's level is not the bank: on the 4 m grid the post nearest the wall's top
    //  is often the cycle track along it — the Quai de Bercy's, 2026-11-07 — and it went down to the shelf)
    const g0 = s.fineGround.slice()
    ss.forEach((st, i) => {
      if (!good[i]) return
      kept2++
      const y = level[i]
      // the slope's top for a sample that had none: where the ground first falls under the street, else a third of the way out
      let top = st.top
      if (top <= 0) { top = st.edge / 3; for (let o = Math.floor(st.edge); o >= 1; o -= 1) if (G(st.x + st.vx * o, st.z + st.vz * o) >= st.street - LQ_TOP_FALL) { top = o + 1; break } }
      const ux = st.vz, uz = -st.vx
      for (let o = top + 1; o <= st.edge + 2; o += 1) for (let a = -st.l / 2 - 1; a <= st.l / 2 + 1; a += 1) {
        const px = st.x + st.vx * o + ux * a, pz = st.z + st.vz * o + uz * a
        const c = Math.round((px - s.fx0) / FINE_STEP), r = Math.round((pz - s.fz0) / FINE_STEP)
        if (c < 0 || r < 0 || c >= s.fcols || r >= s.frows) continue
        const k = r * s.fcols + c
        if (g0[k] >= st.street - LQ_TOP_FALL) continue
        if (s.bandAt(px, pz)) continue // (the river's band: no lower-quay shelf; BD TOPO's ground)
        if (s.fineGround[k] !== y) { s.fineGround[k] = y; posts++ }
        s.shelfPosts.push(px, pz)
      }
    })
    console.log(`  lower quays: ${kept2} of ${ss.length} quay samples levelled, ${posts} fine posts set`)
  }
}
