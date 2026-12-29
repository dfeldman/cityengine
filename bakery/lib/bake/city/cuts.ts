/**
 * Carves cuttings and tunnel mouths into both grids, fills the ground over bores, and puts bridges over a cutting back at grade.
 * Changes the ground, the streets and the tiles with fine ground.
 *
 * Takes: kept, tx0, tz0, cols, rows, fx0, fz0, fcols, frows, ground, fineGround, terrain, terrainFine, blockTiles, fineTiles,
 *   quayDetail, shipped, preBridge.
 */
import { StreetGrade } from '../../../../src/city/grade.ts'
import { unpackPoints } from '../../../../src/city/package.ts'
import { TILE } from '../../../../src/city/tiles.ts'
import { GroundModel } from '../../../../src/map/ground.ts'
import { lidDeckIds, lidRoadIds } from '../../../../tools/tunnels.ts'
import { sampleGridF } from '../relief.ts'
import { FINE_STEP, STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

/** carving the cuts: the ground under a cut road is not raised to it where another way runs under it lower than this (m) — a stacked deck */
const CARVE_UNDER_CLEAR = 2

export function pass(s: State, _given: Given): void {
  /*
   * CARVE THE CUTS into the ground (2026-09-29): a street running down into a tunnel mouth is in a cutting the
   * elevation data does not have — the coarse ground stood over lower Stockton and over the approach to the
   * Stockton Tunnel's north mouth, and the ground occluder hid the whole street beyond it from inside the tunnel.
   * Each cut street's corridor, and 8 m either side, is lowered to the street's own level, rising at 2:1 beyond
   * that; only alongside the street — never past its ends, which would dig a hole in the hill over the mouth.
   * The tiles it touches ship fine ground (4 m), so the cutting has sides.
   */
  {
    const cuts = s.kept.filter((e) => e.cut && e.heights?.length)
    /*
     * …and FILL THE HILL BACK OVER THE BORES (2026-10-14, owner: the Stockton Tunnel's north portal seen from behind,
     * "should be occluded and I think is in the wrong place"; Broadway's entrance "open top"). Behind a portal the
     * real ground is a sheer wall up to the street over it, and the elevation data smears that wall into a slope a
     * few metres deep — so the ground just inside a mouth stood BELOW the tube's crown, a pit where the back of the
     * portal and the bore's own top stood in the open (surface Stockton dead-ends 10 m short of the north mouth,
     * and from it the whole arch showed). Over each bore, mouth to mouth and never past a mouth (the cut in front
     * stays open), the ground is at least the crown and a little cover, falling away at 2:1 beside it. Never lower.
     */
    const boreEdges = s.kept.filter((e) => e.bore && !e.foot && e.heights?.length)
    if (cuts.length || boreEdges.length) {
      const MARGIN = 8
      const PAST_MOUTH = 5
      const mouthNodes = new Set<number>()
      for (const e of boreEdges) { mouthNodes.add(e.a); mouthNodes.add(e.b) }
      /*
       * …never under another street standing above the cut (2026-10-14, the same junction): the 8 m margin and the 2:1
       * banks dug out the ground under Broadway's frontage roads, which then stood on decks over a hole. Beside a
       * street a cutting is a wall. (Built when the carving runs: after the bridges over cuts are back at grade.)
       */
      let banks: StreetGrade | null = null
      const streetsAtGrade = (): StreetGrade => {
        if (!banks) {
          banks = new StreetGrade()
          for (const o of s.kept) if (!o.cut && !o.bore && !o.tunnel && !o.bridge && !o.foot && o.heights?.length) banks.add(o)
        }
        return banks
      }
      /*
       * …nor is the ground lifted to a cut road where another way runs UNDER it (2026-11-16, the Bay Bridge at Yerba Buena:
       * the two roadways are stacked, the upper one is in a cut out of the hill, and the ground raised to it there buried
       * the lower deck, the final lift then stood the lower deck on that ground — three spikes 3.5–12 m tall, `classify`
       * dropped them as walls, and the lower deck, cut off, was pruned back to the Bikeway: nobody could ride out to the
       * islands). Every surface way that is not itself a cut, bridges included, by its segments in 10 m cells.
       */
      let underIdx: Map<string, { ax: number; az: number; bx: number; bz: number; ha: number; hb: number; half: number }[]> | null = null
      const wayUnder = (x: number, z: number, level: number): boolean => {
        if (!underIdx) {
          underIdx = new Map()
          for (const o of s.kept) {
            if (o.cut || o.tunnel || o.bore || (o.layer ?? 0) < 0 || !o.heights || o.heights.length * 2 !== o.points.length) continue
            const half = o.width / 2 + 0.3
            for (let i = 2; i < o.points.length; i += 2) {
              const s = { ax: o.points[i - 2], az: o.points[i - 1], bx: o.points[i], bz: o.points[i + 1], ha: o.heights[i / 2 - 1], hb: o.heights[i / 2], half }
              for (let cx = Math.floor((Math.min(s.ax, s.bx) - half) / 10); cx <= Math.floor((Math.max(s.ax, s.bx) + half) / 10); cx++)
                for (let cz = Math.floor((Math.min(s.az, s.bz) - half) / 10); cz <= Math.floor((Math.max(s.az, s.bz) + half) / 10); cz++) {
                  const k = `${cx},${cz}`; (underIdx.get(k) ?? underIdx.set(k, []).get(k)!).push(s)
                }
            }
          }
        }
        for (const s of underIdx.get(`${Math.floor(x / 10)},${Math.floor(z / 10)}`) ?? []) {
          const dx = s.bx - s.ax, dz = s.bz - s.az, l2 = dx * dx + dz * dz || 1e-9
          const t = Math.max(0, Math.min(1, ((x - s.ax) * dx + (z - s.az) * dz) / l2))
          if (Math.hypot(x - s.ax - dx * t, z - s.az - dz * t) > s.half) continue
          if (s.ha + (s.hb - s.ha) * t < level - CARVE_UNDER_CLEAR) return true
        }
        return false
      }
      const carve = (h: ArrayLike<number> & { [i: number]: number }, x0: number, z0: number, step: number, ncols: number, nrows: number): number => {
        streetsAtGrade()
        let lowered = 0
        for (const e of cuts) {
          const pts = unpackPoints(e.points)
          const lid = lidRoadIds.has(e.id)
          const half = (e.foot ? e.width / 2 : e.width / 2 + Math.max(e.walk, 0.6)) + 0.3
          const reach = half + MARGIN
          for (let i = 1; i < pts.length; i++) {
            const a = pts[i - 1]
            const b = pts[i]
            const dx = b.x - a.x
            const dz = b.z - a.z
            const l2 = dx * dx + dz * dz
            if (l2 < 1e-6) continue
            const c0 = Math.max(0, Math.floor((Math.min(a.x, b.x) - reach - x0) / step))
            const c1 = Math.min(ncols - 1, Math.ceil((Math.max(a.x, b.x) + reach - x0) / step))
            const r0 = Math.max(0, Math.floor((Math.min(a.z, b.z) - reach - z0) / step))
            const r1 = Math.min(nrows - 1, Math.ceil((Math.max(a.z, b.z) + reach - z0) / step))
            for (let r = r0; r <= r1; r++) for (let c = c0; c <= c1; c++) {
              const x = x0 + c * step
              const z = z0 + r * step
              const t = ((x - a.x) * dx + (z - a.z) * dz) / l2
              // alongside this piece only (the street's own ends included, never beyond them)…
              const endA = i === 1 ? 0 : -0.05
              const endB = i === pts.length - 1 ? 1 : 1.05
              // …but for PAST_MOUTH metres on into a tunnel mouth, as wide as a portal's face (the street and 4 m:
              // render/landmarks/sf/tunnels.ts faces reach the bore's half + 7): on the 4 m grid the step from the cut
              // up to the hill otherwise straddled the face, and the raw hill stood in front of its lower corners
              // (2026-10-14, the Stockton Tunnel's south face) — behind the face, the face hides it
              const len = Math.sqrt(l2)
              const extA = i === 1 && mouthNodes.has(e.a) ? PAST_MOUTH / len : 0
              const extB = i === pts.length - 1 && mouthNodes.has(e.b) ? PAST_MOUTH / len : 0
              if (t < endA - extA || t > endB + extB) continue
              const tt = Math.max(0, Math.min(1, t))
              const past = t < endA || t > endB
              const d = past ? Math.abs((x - a.x) * dz - (z - a.z) * dx) / len : Math.hypot(x - (a.x + dx * tt), z - (a.z + dz * tt))
              if (past && d > half + 4) continue
              if (d > reach + 12) continue
              const level = e.heights![i - 1] + (e.heights![i] - e.heights![i - 1]) * tt
              const want = level + Math.max(0, d - reach) * 2
              const k = r * ncols + c
              const street = d > half ? banks!.at(x, z) : null
              if (street !== null && street > level + 0.5) continue
              if (want < h[k]) { h[k] = want; lowered++ }
              // (and under the road itself the ground IS the road: a dip in the lidar under a cut road left it 1.5 m
              //  over a hole — Broadway's trench, 2026-10-15, tools/air-paths.ts)
              else if (d <= half && h[k] < level - 0.3 && !wayUnder(x, z, level)) { h[k] = level - 0.3; lowered++ }
              // (an open lid's road and ramps: the ground beside them, out to the margin, IS their level — lidar's trench
              //  is deeper than the ramp laid into it, and the posts left below it stood as spikes and made the ramp a deck)
              else if (lid && d <= reach && h[k] < level) { h[k] = level; lowered++ }
            }
          }
        }
        return lowered
      }
      // the tube is 5.4 m high (tools/tunnels.ts CLEAR); 0.6 m of cover over its crown
      const OVER = 6
      /*
       * …starting this far in from a mouth (the cut is carved on 5 m past it: PAST_MOUTH). On the 4 m grid the step
       * from the cut's level up to the fill is one cell wide, and centred on the portal's face it stood in front of the
       * face's lower corners — and the portals are
       * drawn after the ground's occluder (render/city.ts `rank`), which then hid them.
       */
      const INSET = 7
      const boreEnds = new Map<number, number>()
      for (const e of boreEdges) for (const n of [e.a, e.b]) boreEnds.set(n, (boreEnds.get(n) ?? 0) + 1)
      const fill = (h: ArrayLike<number> & { [i: number]: number }, x0: number, z0: number, step: number, ncols: number, nrows: number): number => {
        let raised = 0
        for (const e of boreEdges) {
          const pts = unpackPoints(e.points)
          const half = e.width / 2 + Math.max(e.walk ?? 0, 0.6) + 1
          const cum = [0]
          for (let i = 1; i < pts.length; i++) cum.push(cum[i - 1] + Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z))
          const L = cum[cum.length - 1]
          const mouthA = (boreEnds.get(e.a) ?? 0) === 1
          const mouthB = (boreEnds.get(e.b) ?? 0) === 1
          for (let i = 1; i < pts.length; i++) {
            const a = pts[i - 1]
            const b = pts[i]
            const dx = b.x - a.x
            const dz = b.z - a.z
            const l2 = dx * dx + dz * dz
            if (l2 < 1e-6) continue
            const reach = half + 8
            const c0 = Math.max(0, Math.floor((Math.min(a.x, b.x) - reach - x0) / step))
            const c1 = Math.min(ncols - 1, Math.ceil((Math.max(a.x, b.x) + reach - x0) / step))
            const r0 = Math.max(0, Math.floor((Math.min(a.z, b.z) - reach - z0) / step))
            const r1 = Math.min(nrows - 1, Math.ceil((Math.max(a.z, b.z) + reach - z0) / step))
            for (let r = r0; r <= r1; r++) for (let c = c0; c <= c1; c++) {
              const x = x0 + c * step
              const z = z0 + r * step
              const t = ((x - a.x) * dx + (z - a.z) * dz) / l2
              // within the bore's own length: an edge's end is exact (a mouth), a bend between pieces overlaps a little
              if (t < (i === 1 ? 0 : -0.05) || t > (i === pts.length - 1 ? 1 : 1.05)) continue
              const tt = Math.max(0, Math.min(1, t))
              // not right at a mouth: the fill's slope down to the cut would stand in front of the portal's foot
              const s = cum[i - 1] + (cum[i] - cum[i - 1]) * tt
              if ((mouthA && s < INSET) || (mouthB && L - s < INSET)) continue
              const d = Math.hypot(x - (a.x + dx * tt), z - (a.z + dz * tt))
              if (d > reach) continue
              const level = e.heights![i - 1] + (e.heights![i] - e.heights![i - 1]) * tt
              let want = level + (e.lid ?? OVER) - Math.max(0, d - half) * 2
              /*
               * …never over a street standing on the cover (owner, 2026-10-29, Broadway at Mason: "cars all get
               * submerged here"). The streets were levelled before the fill, so where one runs over a shallow bore (surface
               * Broadway beside the Broadway Tunnel, Mason over it: 4–6 m above the tunnel's road, not the 6 m the fill
               * assumes) the fill rose a metre and more over their profiles, and the road drawn on it stood over the cars
               * driving the profile. Inside a street's corridor the ground stops at the street. (The tube is only drawn
               * from inside it, render/tunnels.ts, so its crown under the street shows nowhere.)
               */
              const street = streetsAtGrade().at(x, z)
              if (street !== null) want = Math.min(want, street)
              const k = r * ncols + c
              if (want > h[k]) { h[k] = want; raised++ }
            }
          }
        }
        return raised
      }
      const ff = fill(s.fineGround, s.fx0, s.fz0, FINE_STEP, s.fcols, s.frows)
      const fc = fill(s.ground, s.tx0, s.tz0, STEP, s.cols, s.rows)
      console.log(`  bores filled over: ${boreEdges.length} ways, ${ff} fine and ${fc} coarse samples raised to their crown`)
      /*
       * A BRIDGE OVER A CUT IS AT GRADE (2026-10-14, owner at 37.796299 −122.418596: "a somewhat broken underpass").
       * Bridges are lifted before the tunnels are found (bridgeHeights, above), and then the street under the bridge
       * had its level as "the highest ground across its corridor" — the bank, not the trench. So Hyde Street's short
       * bridge over Broadway's trench stood 4.5 m over the BANKS, every street meeting it became a ramp on a deck, and
       * the decks roofed the junction in a grey slab — while the trench was dug as well. Now: a bridge of a street
       * (not a freeway) under 80 m that crosses a CUT goes back to its heights before the lifting, with the ramps that
       * lead onto it, when the cut gives it the clearance itself (its ends at least CUT_CLEARS over the cut road).
       */
      {
        const CUT_CLEARS = 3.5
        const cutEdges = s.kept.filter((e) => e.cut && e.heights?.length)
        const crossesAt = (e: typeof s.kept[number], o: typeof s.kept[number]): number | null => {
          const p = unpackPoints(e.points), q = unpackPoints(o.points)
          for (let i = 1; i < p.length; i++) for (let j = 1; j < q.length; j++) {
            const r = { x: p[i].x - p[i - 1].x, z: p[i].z - p[i - 1].z }, s2 = { x: q[j].x - q[j - 1].x, z: q[j].z - q[j - 1].z }
            const den = r.x * s2.z - r.z * s2.x
            if (Math.abs(den) < 1e-9) continue
            const t = ((q[j - 1].x - p[i - 1].x) * s2.z - (q[j - 1].z - p[i - 1].z) * s2.x) / den
            const u = ((q[j - 1].x - p[i - 1].x) * r.z - (q[j - 1].z - p[i - 1].z) * r.x) / den
            if (t >= 0 && t <= 1 && u >= 0 && u <= 1) return o.heights![j - 1] + (o.heights![j] - o.heights![j - 1]) * u
          }
          return null
        }
        const byNode = new Map<number, (typeof s.kept)[number][]>()
        for (const e of s.kept) for (const n of [e.a, e.b]) (byNode.get(n) ?? byNode.set(n, []).get(n)!).push(e)
        // back to the heights before the lifting: the same points if it kept them, else (densified by the lifting) a
        // straight line between its two ends' former heights
        const restore = (e: (typeof s.kept)[number], pre: number[]): number[] => {
          if (pre.length === e.heights!.length && pre.length > 2) return [...pre]
          const p = unpackPoints(e.points)
          const c = [0]
          for (let i = 1; i < p.length; i++) c.push(c[i - 1] + Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z))
          const L = c[c.length - 1] || 1
          return c.map((d) => Math.round((pre[0] + (pre[pre.length - 1] - pre[0]) * (d / L)) * 100) / 100)
        }
        let lowered = 0, unramped = 0
        for (const b of s.kept) {
          if (!b.bridge || b.tunnel || !b.heights || lidDeckIds.has(b.id) || ['motorway', 'trunk', 'motorway_link', 'trunk_link'].includes(b.kind ?? '')) continue
          const pts = unpackPoints(b.points)
          // (a bridge had no heights of its own before the lifting: then the ground at its two ends, the fine ground,
          //  which inside a lidar zone has the banks as they are)
          const fineAt = (q: { x: number; z: number }): number => sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, q.x, q.z)
          const had = s.preBridge.get(b.id)
          const pre = had && had.length >= 2 ? had : [fineAt(pts[0]), fineAt(pts[pts.length - 1])]
          let L = 0
          for (let i = 1; i < pts.length; i++) L += Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z)
          if (L >= 80) continue
          let under = Infinity
          for (const c of cutEdges) { const h = crossesAt(b, c); if (h !== null) under = Math.min(under, h) }
          if (under === Infinity) continue
          // (a span's ends are on the banks; one sampled on the trench's slope is not the bank)
          const clears = Math.max(pre[0], pre[pre.length - 1]) - under
          console.log(`  bridge ${b.id} ${b.name ?? b.kind} over a cut: ends ${pre[0].toFixed(1)}/${pre[pre.length - 1].toFixed(1)}, cut road ${under.toFixed(1)}, ${clears >= CUT_CLEARS ? 'at grade' : 'stays lifted'}`)
          if (clears < CUT_CLEARS) continue
          // a deck at grade runs straight from bank to bank (its old heights followed the ground down into the trench)
          b.heights = restore(b, [pre[0], pre[pre.length - 1]])
          lowered++
          // …and the ramps that led onto it, back to theirs, chain by chain away from its ends
          const todo = [b.a, b.b]
          const seen = new Set<number>(todo)
          while (todo.length) {
            const n = todo.pop()!
            for (const r of byNode.get(n) ?? []) {
              if (!r.ramp || r.bridge) continue
              const rp = s.preBridge.get(r.id)
              if (!rp || !r.heights || rp.length < 2) continue
              r.heights = restore(r, rp)
              delete r.ramp
              unramped++
              for (const m of [r.a, r.b]) if (!seen.has(m)) { seen.add(m); todo.push(m) }
            }
          }
        }
        if (lowered) console.log(`  bridges over a cut at grade: ${lowered}, their ${unramped} ramp ways back on the ground`)
      }
      const nf = carve(s.fineGround, s.fx0, s.fz0, FINE_STEP, s.fcols, s.frows)
      const nc = carve(s.ground, s.tx0, s.tz0, STEP, s.cols, s.rows)
      // the tiles the cuts touch ship the fine ground, so the cutting keeps its sides
      for (const e of [...cuts, ...boreEdges]) for (const q of unpackPoints(e.points)) {
        for (const [dx, dz] of [[0, 0], [30, 0], [-30, 0], [0, 30], [0, -30]]) {
          const k = `${Math.floor((q.x + dx) / TILE)},${Math.floor((q.z + dz) / TILE)}`
          if (s.blockTiles.some(([tx, tz]) => `${tx},${tz}` === k)) s.fineTiles.add(k)
        }
      }
      s.shipped = new GroundModel({
        coarse: { x0: s.tx0, z0: s.tz0, step: STEP, cols: s.cols, rows: s.rows, h: s.ground },
        fine: { x0: s.fx0, z0: s.fz0, step: FINE_STEP, cols: s.fcols, rows: s.frows, h: s.fineGround },
        fineTiles: s.fineTiles, tiles: s.blockTiles, fineStep: FINE_STEP, tile: TILE, detail: s.quayDetail,
      })
      for (const [k, b] of s.shipped.blocks) {
        if (s.shipped.fineTiles.has(k)) { b.src = s.terrainFine.src; b.resM = s.terrainFine.resM } else { b.src = s.terrain.src; b.resM = s.terrain.resM }
      }
      console.log(`  cuts carved into the ground: ${cuts.length} streets into tunnel mouths, ${nf} fine and ${nc} coarse samples lowered`)
    }
  }
}
