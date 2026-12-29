/**
 * Finds avenues that cross a road in a cutting without being called a bridge, cuts them there and makes the middle piece a bridge.
 * Changes the list of streets.
 *
 * Takes: kept, groundFine.
 */
import type { PackedEdge } from '../../../../src/city/package.ts'
import { DEBUG } from '../sizes.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec } = given
  /*
   * UNMARKED OVERPASSES (owner, 2026-11-06: "highway overpasses aren't modeled at all"; Porte Maillot, where the avenues cross the
   * périphérique's cut on ways OSM does not call bridges). Levelled from the ground like any street, such a way stood on a fill,
   * and the fill's retaining walls ran down to the trench floor as stone fins. Where a surface road crosses over another at
   * OVER_CLEAR or more, the stretch of it with the ground OVER_GAP or more under it (to OVER_SPAN at most, OVER_PAD beyond) is
   * cut out of its way and made a bridge: the deck code below lays it straight from end to end, and the renderer draws a deck.
   */
  if (spec.region === 'paris') {
    const OVER_CLEAR = 4.5, OVER_GAP = 2.5, OVER_SPAN = 90, OVER_PAD = 1, OVER_STEP = 1
    const roadKind = /^(motorway|trunk|primary|secondary|tertiary|unclassified|residential|living_street|service)(_link)?$/
    const surf = s.kept.filter((e) => !e.foot && !e.bridge && !e.tunnel && !e.authored && e.heights && e.heights.length * 2 === e.points.length && roadKind.test(e.kind ?? ''))
    type Sg = { e: PackedEdge; i: number; ax: number; az: number; bx: number; bz: number; s0: number }
    const B = new Map<string, Sg[]>(), C = 40
    const along = new Map<PackedEdge, number[]>()
    for (const e of surf) {
      const p = e.points, cum = [0]
      for (let i = 2; i < p.length; i += 2) cum.push(cum[cum.length - 1] + Math.hypot(p[i] - p[i - 2], p[i + 1] - p[i - 1]))
      along.set(e, cum)
      for (let i = 1; i < cum.length; i++) {
        const g = { e, i, ax: p[2 * i - 2], az: p[2 * i - 1], bx: p[2 * i], bz: p[2 * i + 1], s0: cum[i - 1] }
        for (let cx = Math.floor(Math.min(g.ax, g.bx) / C); cx <= Math.floor(Math.max(g.ax, g.bx) / C); cx++)
          for (let cz = Math.floor(Math.min(g.az, g.bz) / C); cz <= Math.floor(Math.max(g.az, g.bz) / C); cz++) { const k = `${cx},${cz}`; (B.get(k) ?? B.set(k, []).get(k)!).push(g) }
      }
    }
    const hAt = (e: PackedEdge, s: number): number => {
      const cum = along.get(e)!, h = e.heights!
      let i = 1
      while (i < cum.length - 1 && cum[i] < s) i++
      const t = Math.max(0, Math.min(1, (s - cum[i - 1]) / ((cum[i] - cum[i - 1]) || 1)))
      return h[i - 1] + (h[i] - h[i - 1]) * t
    }
    const xzAt = (e: PackedEdge, s: number): { x: number; z: number } => {
      const cum = along.get(e)!, p = e.points
      let i = 1
      while (i < cum.length - 1 && cum[i] < s) i++
      const t = Math.max(0, Math.min(1, (s - cum[i - 1]) / ((cum[i] - cum[i - 1]) || 1)))
      return { x: p[2 * i - 2] + (p[2 * i] - p[2 * i - 2]) * t, z: p[2 * i - 1] + (p[2 * i + 1] - p[2 * i - 1]) * t }
    }
    // the spans to cut out, per upper way
    const spans = new Map<PackedEdge, [number, number][]>()
    const dbg: [number, string][] = []
    const done = new Set<string>()
    for (const segs of B.values()) for (const u of segs) for (const l of segs) {
      if (u.e === l.e || u.e.a === l.e.a || u.e.a === l.e.b || u.e.b === l.e.a || u.e.b === l.e.b) continue
      const key = `${u.e.id}:${u.i}:${l.e.id}:${l.i}`
      if (done.has(key)) continue
      done.add(key)
      const rx = u.bx - u.ax, rz = u.bz - u.az, sx = l.bx - l.ax, sz = l.bz - l.az, den = rx * sz - rz * sx
      if (Math.abs(den) < 1e-9) continue
      const t = ((l.ax - u.ax) * sz - (l.az - u.az) * sx) / den, w = ((l.ax - u.ax) * rz - (l.az - u.az) * rx) / den
      if (t < 0 || t > 1 || w < 0 || w > 1) continue
      const su = u.s0 + t * Math.hypot(rx, rz), sl = l.s0 + w * Math.hypot(sx, sz)
      const hu = hAt(u.e, su)
      if (DEBUG) dbg.push([hu - hAt(l.e, sl), `${u.e.name ?? u.e.kind} over ${l.e.name ?? l.e.kind}`])
      if (hu - hAt(l.e, sl) < OVER_CLEAR) continue
      const L = along.get(u.e)!.at(-1)!
      const deep = (sh: number): boolean => { const q = xzAt(u.e, sh); return hAt(u.e, sh) - s.groundFine(q.x, q.z) >= OVER_GAP }
      let s0 = su, s1 = su
      while (s0 - OVER_STEP > 0 && su - s0 < OVER_SPAN / 2 && deep(s0 - OVER_STEP)) s0 -= OVER_STEP
      while (s1 + OVER_STEP < L && s1 - su < OVER_SPAN / 2 && deep(s1 + OVER_STEP)) s1 += OVER_STEP
      s0 = Math.max(0, s0 - OVER_PAD - l.e.width / 2); s1 = Math.min(L, s1 + OVER_PAD + l.e.width / 2)
      ;(spans.get(u.e) ?? spans.set(u.e, []).get(u.e)!).push([s0, s1])
    }
    if (DEBUG) console.log(`  overpass debug: ${surf.length} surface roads of ${s.kept.length}; bridges ${s.kept.filter((e) => e.bridge).length}, tunnels ${s.kept.filter((e) => e.tunnel).length}; with heights ${s.kept.filter((e) => e.heights).length}, aligned ${s.kept.filter((e) => e.heights && e.heights.length * 2 === e.points.length).length}`)
    if (DEBUG) { dbg.sort((x, y) => y[0] - x[0]); console.log(`  overpass debug: ${dbg.length} crossings; ${dbg.slice(0, 8).map(([d, n]) => `${d.toFixed(1)} ${n}`).join('; ')}`) }
    let nextNode = 8e14, nextId = s.kept.reduce((m, e) => Math.max(m, e.id), 0) + 1, made = 0
    const named: string[] = []
    for (const [e, list] of spans) {
      list.sort((a, b) => a[0] - b[0])
      const merged: [number, number][] = []
      for (const sp of list) { const m = merged.at(-1); if (m && sp[0] <= m[1] + 2) m[1] = Math.max(m[1], sp[1]); else merged.push([...sp]) }
      const L = along.get(e)!.at(-1)!
      // the cuts: 0 … s0 (ground), s0 … s1 (bridge), … L; a cut within 2 m of an end takes the end itself
      const cuts: { s: number; bridge: boolean }[] = []
      for (const [s0, s1] of merged) cuts.push({ s: s0 < 2 ? 0 : s0, bridge: true }, { s: s1 > L - 2 ? L : s1, bridge: false })
      const pieces: { from: number; to: number; bridge: boolean }[] = []
      let at = 0, br = false
      for (const c of cuts) { if (c.s > at + 0.01) pieces.push({ from: at, to: c.s, bridge: br }); at = c.s; br = c.bridge }
      if (L > at + 0.01) pieces.push({ from: at, to: L, bridge: br })
      const cum = along.get(e)!
      const out: PackedEdge[] = []
      let nodeA = e.a
      for (let k = 0; k < pieces.length; k++) {
        const { from, to, bridge } = pieces[k]
        const pts: number[] = [], hs: number[] = []
        const add = (s: number): void => { const q = xzAt(e, s); pts.push(q.x, q.z); hs.push(hAt(e, s)) }
        add(from)
        for (let i = 0; i < cum.length; i++) if (cum[i] > from + 0.01 && cum[i] < to - 0.01) { pts.push(e.points[2 * i], e.points[2 * i + 1]); hs.push(e.heights![i]) }
        add(to)
        const nodeB = k === pieces.length - 1 ? e.b : nextNode++
        const piece: PackedEdge = { ...e, id: k === 0 ? e.id : nextId++, a: nodeA, b: nodeB, points: pts, heights: hs }
        if (bridge) { piece.bridge = true; piece.layer = Math.max(1, e.layer ?? 0); made++ }
        out.push(piece)
        nodeA = nodeB
      }
      if (out.length > 1 || out[0]?.bridge) {
        s.kept.splice(s.kept.indexOf(e), 1, ...out)
        if (e.name && !named.includes(e.name)) named.push(e.name)
      }
    }
    if (made) console.log(`  overpasses OSM does not call bridges: ${made} decks cut out of ${spans.size} ways (${named.slice(0, 8).join(', ')}${named.length > 8 ? '…' : ''})`)
  }
}
