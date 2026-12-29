/** Underpasses: a street that dips under others gets its trench, and those above it a lid to run on. */
import { unpackPoints } from '../../../src/city/package.ts'
import { GAP_NODE_BASE, SINK_STUB } from './tunnel-mouths.ts'
import { type P, type TunnelEdge, lengths, nearest, nearestPoint } from './tunnels.ts'

/** a lid's slab: an outline over its trench (the package's `bridges`, `lid` set), `dir` along the trench, `y` the street on it */
export type LidSlab = { ring: P[]; dir: P; y: number }

/** one slab over each lid trench, or over two or three side by side (a quai's two carriageways): the hull of their corridors */
function lidSlabs(decks: LidDeck[]): LidSlab[] {
  const unit = (k: LidDeck): P => { const a = k.line[0], b = k.line[k.line.length - 1], l = Math.hypot(b.x - a.x, b.z - a.z) || 1; return { x: (b.x - a.x) / l, z: (b.z - a.z) / l } }
  const mid = (k: LidDeck): P => nearestPoint(k.line, k.cum, k.L / 2)
  const group: number[] = decks.map((_, i) => i)
  const root = (i: number): number => (group[i] === i ? i : (group[i] = root(group[i])))
  for (let i = 0; i < decks.length; i++) for (let j = i + 1; j < decks.length; j++) {
    const ui = unit(decks[i]), uj = unit(decks[j])
    const mi = mid(decks[i]), mj = mid(decks[j])
    if (Math.abs(ui.x * uj.x + ui.z * uj.z) > 0.8 && Math.hypot(mi.x - mj.x, mi.z - mj.z) < decks[i].half + decks[j].half + 2 * LID_SLAB_MARGIN + 4) group[root(j)] = root(i)
  }
  const out: LidSlab[] = []
  for (const g of new Set(decks.map((_, i) => root(i)))) {
    const ks = decks.filter((_, i) => root(i) === g)
    const u0 = unit(ks[0])
    const pts: P[] = []
    let dx = 0, dz = 0
    for (const k of ks) {
      const u = unit(k), sg = u.x * u0.x + u.z * u0.z < 0 ? -1 : 1
      dx += u.x * sg; dz += u.z * sg
      const r = k.half + LID_SLAB_MARGIN
      for (let i = 0; i < k.line.length; i++) {
        const a = k.line[Math.max(0, i - 1)], b = k.line[Math.min(k.line.length - 1, i + 1)], l = Math.hypot(b.x - a.x, b.z - a.z) || 1
        const nx = -(b.z - a.z) / l, nz = (b.x - a.x) / l
        pts.push({ x: k.line[i].x + nx * r, z: k.line[i].z + nz * r }, { x: k.line[i].x - nx * r, z: k.line[i].z - nz * r })
      }
      // (out to a dipped crossing's rims: the whole chord across the trench is deck, LID_DIP_MIN)
      pts.push(...(k.rims ?? []))
    }
    const dl = Math.hypot(dx, dz) || 1
    // an oriented rectangle on the trench's axis: two long sides along it, two mouths across (a hull's corners made a
    // staircase of short edges, each taking a parapet or not)
    const ux = dx / dl, uz = dz / dl
    let a0 = Infinity, a1 = -Infinity, b0 = Infinity, b1 = -Infinity
    for (const q of pts) { const a = q.x * ux + q.z * uz, b = -q.x * uz + q.z * ux; a0 = Math.min(a0, a); a1 = Math.max(a1, a); b0 = Math.min(b0, b); b1 = Math.max(b1, b) }
    const at = (a: number, b: number): P => ({ x: Math.round((a * ux - b * uz) * 100) / 100, z: Math.round((a * uz + b * ux) * 100) / 100 })
    const y = Math.max(...ks.map((k) => k.top))
    const ring = [at(a0, b0), at(a1, b0), at(a1, b1), at(a0, b1)]
    for (const k of ks) { k.top = y; k.slab = ring }
    out.push({ ring, dir: { x: ux, z: uz }, y })
  }
  return out
}

/**
 * The ways crossing over an open lid trench become short bridges: the stretch of each on the lid's slab is cut out of
 * it as its own edge with `bridge`, flat at the slab's level, drawn as a surface on the slab (render/city.ts
 * `structured`) and never levelled into the ground, so the trench stays open beneath it.
 */
type LidDeck = { line: P[]; cum: number[]; ys: number[]; L: number; half: number; chain: Set<TunnelEdge>; top: number; slab?: P[]; rims?: P[] }
function overLids(lids: LidIds, edges: TunnelEdge[], decks: LidDeck[], drop: Set<number>): number {
  let id = edges.reduce((m, e) => Math.max(m, e.id), 0) + 1
  let node = LID_NODE0
  for (const e of edges) for (const v of [e.a, e.b]) if (v >= LID_NODE0 && v < LID_NODE0 + 1e12) node = Math.max(node, v + 1)
  let made = 0
  const mouthNodes = new Set<number>()
  for (const k of decks) { const c = new Map<number, number>(); for (const e of k.chain) for (const n of [e.a, e.b]) c.set(n, (c.get(n) ?? 0) + 1); for (const [n, m] of c) if (m === 1) mouthNodes.add(n) }
  for (const o of [...edges]) {
    if (o.tunnel || o.bore || o.bridge || drop.has(o.id) || !o.heights?.length || o.heights.length * 2 !== o.points.length) continue
    // (never a lid's own road or ramp, nor a way out of a lid's mouth: Quai de Bercy 156 left one trench's mouth inside
    //  the other's corridor, became a deck, and the bridge ramps then pulled that trench up to the deck — 1.6 m at its mouth)
    if (lids.roads.has(o.id) || mouthNodes.has(o.a) || mouthNodes.has(o.b) || decks.some((k) => k.chain.has(o))) continue
    const p = unpackPoints(o.points)
    const oc = lengths(p)
    const Lo = oc[oc.length - 1]
    const hAt0 = (s: number): number => { let i = 1; while (i < oc.length - 1 && oc[i] < s) i++; const t = Math.max(0, Math.min(1, (s - oc[i - 1]) / ((oc[i] - oc[i - 1]) || 1))); return o.heights![i - 1] + (o.heights![i] - o.heights![i - 1]) * t }
    const xzAt0 = (s: number): P => { let i = 1; while (i < oc.length - 1 && oc[i] < s) i++; const t = Math.max(0, Math.min(1, (s - oc[i - 1]) / ((oc[i] - oc[i - 1]) || 1))); return { x: p[i - 1].x + (p[i].x - p[i - 1].x) * t, z: p[i - 1].z + (p[i].z - p[i - 1].z) * t } }
    // the stretches of the way ON a lid's slab (inside its rectangle, LID_SLAB_EDGE beyond its edge) and up at the
    // street (no lower than LID_DECK_MIN under the slab's level): every way across the slab is a deck the whole way
    // over — a deck only over the trench road left the street under the slab's concrete either side of it
    const spans: [number, number][] = []
    let pin = -Infinity
    const slabs = [...new Set(decks.map((k) => k.slab).filter((r): r is P[] => !!r))]
    for (const ring of slabs) {
      const y = decks.find((k) => k.slab === ring)!.top
      const onIt = (q: P): boolean => {
        for (let i = 0; i < ring.length; i++) {
          const a = ring[i], b = ring[(i + 1) % ring.length], ex = b.x - a.x, ez = b.z - a.z, el = Math.hypot(ex, ez) || 1
          if ((ex * (q.z - a.z) - ez * (q.x - a.x)) / el < -LID_SLAB_EDGE) return false
        }
        return true
      }
      let run: number | null = null
      const close = (s: number): void => { if (run !== null && s - run > 0.5) { spans.push([run, s]); pin = Math.max(pin, y) } run = null }
      for (let s = 0; s <= Lo + 1e-6; s += LID_DECK_STEP) {
        const q = xzAt0(Math.min(s, Lo))
        if (onIt(q) && hAt0(Math.min(s, Lo)) >= y - LID_DECK_MIN) { if (run === null) run = s } else close(s)
      }
      close(Lo)
    }
    if (!spans.length) continue
    spans.sort((x, y) => x[0] - y[0])
    const merged: [number, number][] = []
    for (const sp of spans) { const m = merged.at(-1); if (m && sp[0] <= m[1] + 2) m[1] = Math.max(m[1], sp[1]); else merged.push([...sp]) }
    const cuts: { s: number; bridge: boolean }[] = []
    for (const [s0, s1] of merged) cuts.push({ s: s0 < 2 ? 0 : s0, bridge: true }, { s: s1 > Lo - 2 ? Lo : s1, bridge: false })
    const pieces: { from: number; to: number; bridge: boolean }[] = []
    let at = 0, br = false
    for (const c of cuts) { if (c.s > at + 0.01) pieces.push({ from: at, to: c.s, bridge: br }); at = c.s; br = c.bridge }
    if (Lo > at + 0.01) pieces.push({ from: at, to: Lo, bridge: br })
    const out: TunnelEdge[] = []
    let nodeA = o.a
    pieces.forEach(({ from, to, bridge }, k) => {
      const pts: number[] = [], hs: number[] = []
      const add = (s: number): void => { const q = xzAt0(s); pts.push(Math.round(q.x * 100) / 100, Math.round(q.z * 100) / 100); hs.push(Math.round(hAt0(s) * 100) / 100) }
      add(from)
      for (let i = 0; i < oc.length; i++) if (oc[i] > from + 0.01 && oc[i] < to - 0.01) { pts.push(o.points[2 * i], o.points[2 * i + 1]); hs.push(o.heights![i]) }
      add(to)
      const nodeB = k === pieces.length - 1 ? o.b : node++
      const piece: TunnelEdge = { ...o, id: k === 0 ? o.id : id++, a: nodeA, b: nodeB, points: pts, heights: hs }
      // (flat at the slab's level: the slab is drawn just under it; footway 721 had sagged to 0.5 over a −2.6 road)
      if (bridge) { piece.bridge = true; piece.layer = Math.max(1, o.layer ?? 0); delete piece.cut; piece.heights = hs.map(() => Math.round(pin * 100) / 100); lids.decks.add(piece.id); made++ }
      out.push(piece)
      nodeA = nodeB
    })
    // the way either side of a deck eases to the slab's level over LID_EASE (no step where the flat deck meets it)
    out.forEach((q, k) => {
      if (q.bridge) return
      const qc = lengths(unpackPoints(q.points)), Lq = qc[qc.length - 1] || 1
      const ease = (h: number, d: number): number => { const t = Math.min(1, d / Math.min(LID_EASE, Lq)); return pin + (h - pin) * t * t * (3 - 2 * t) }
      q.heights = q.heights!.map((h, i) => {
        let v = h
        if (out[k - 1]?.bridge) v = ease(v, qc[i])
        if (out[k + 1]?.bridge) v = ease(v, Lq - qc[i])
        return Math.round(v * 100) / 100
      })
    })
    edges.splice(edges.indexOf(o), 1, ...out)
  }
  return made
}

/** a LID TUNNEL: a road under a street in a short covered trench, not a bore through a hill (`lidTunnels`) */
const LID_KIND = /^(motorway|trunk|primary|secondary|tertiary|unclassified|residential)(_link)?$/
/** longest lid chain, mouth to mouth (the Porte de Bercy slips under the Périphérique are 60–200 m) */
export const LID_MAX = 250
/** the road under a lid is this far below the street over it (IGN: ≈ 4 m under the Quai de Bercy junction) */
const LID_CLEAR = 4.6
/** the roads out of a lid's mouth come back up to their own level over this far (≈ 9% at the steepest for 5.5 m) */
const LID_RAMP = 100
/** a cycle track or pavement this far beyond a lid road's kerb is beside its trench, up on the street */
const LID_BESIDE = 12
/** OPEN (default): the lid is an open trench and every way crossing over it a short bridge; LID_OPEN=0 → the old low bore */
const LID_OPEN = true
/** a way crossing the trench this much or more over its road is a deck over it; less, it is a way down in the trench */
const LID_DECK_MIN = 2.5
/** the street over a lid stands no more than this over the ground beside its mouths (more: an embankment, not a lid) */
const LID_EMBANK = 2
/** …and the road into it, LID_RAMP out (the mean of its two ends), no more than this under that street: it came at grade */
const LID_GRADE = 3
/** a refused lid chain this close (m, mean offset) to a same-named lid chain, of a length within LID_TWIN_LEN of it and LID_TWIN_SIDE of its points beside it (not past its ends), is its twin (lidTunnels) */
const LID_TWIN = 30, LID_TWIN_LEN = 0.35, LID_TWIN_SIDE = 0.7
/** a road out of a lid's mouth shorter than this, to no other road, is a stub and dropped */
const LID_STUB = 15
/** a road out of a lid's mouth shorter than this passes the mouth on to the same street beyond it (m) */
const LID_CHAIN = 12
/** a way on a lid's slab is a deck to this far past the slab's edge (more, and a way alongside the edge became a deck drawn with its own structure) */
const LID_SLAB_EDGE = 0.5
/** the corridor test steps along a crossing way this often, metres */
const LID_DECK_STEP = 0.5
/** a deck piece is flat at its slab's level; the way either side eases to it over this, metres */
const LID_EASE = 10
/** a lid's slab reaches this far past its trench road's kerb, each side (over the trench's banks) */
const LID_SLAB_MARGIN = 3
/**
 * DIPPED CROSSINGS (Porte Maillot, 2026-12-11): the lidar MNT takes the decks out, so a street over a wide open trench was
 * draped down into it — the Avenue de Neuilly from −0.3 on the bank to −6.0 over the Périphérique, the lid read off that
 * (`top`), the slab 6 m under the place and the trench LID_CLEAR under THAT, 3.4 m below the lidar's floor. A way crossing
 * the lid line (|cos| under LID_CROSS_COS) whose lowest rim, the most it climbs to within LID_BANK_REACH m either side,
 * stands LID_DIP_MIN m over it there is chorded rim to rim; the lid's level is that rim (its bank), and the slab reaches
 * the rims. The lid tests (embankment, at grade) still read the dipped street. LID_DIP_MIN=0 → off.
 */
const LID_DIP_MIN = 1.5
const LID_BANK_REACH = 60, LID_CROSS_COS = 0.7
/** a rim is where the way first comes within this of its side's highest point (the dip's edge, not the far crest) */
const LID_RIM_TOL = 0.3
/** the decks cut out over open lids: their heights are the street's, and nothing after re-levels them */
/** new ids for the decks cut out of the crossing ways */
const LID_NODE0 = 8.5e14

type Sample = { e: TunnelEdge; i: number; s: number; h: number; p: P }
/** a way dipped into a lid's trench: its rims either side (`s` along it from the crossing) and the vertices between */
type Chord = { rim: number; a: Sample; b: Sample; mid: Sample[] }
/** the ways crossing a lid line that dip into its trench (LID_DIP_MIN): read only, `lidTunnels` chords them later */
function dippedCrossings(lids: LidIds, edges: TunnelEdge[], byNode: Map<number, TunnelEdge[]>, line: P[], cum: number[], L: number, order: TunnelEdge[], mouths: number[]): Chord[] {
  const out: Chord[] = []
  const crosser = (e: TunnelEdge): boolean => !e.tunnel && !e.bore && !e.bridge && (e.layer ?? 0) >= 0 && !!e.heights?.length &&
    e.heights.length * 2 === e.points.length && !lids.roads.has(e.id) && !order.includes(e)
  const pad = LID_BANK_REACH + 10
  const x0 = Math.min(...line.map((q) => q.x)) - pad, x1 = Math.max(...line.map((q) => q.x)) + pad
  const z0 = Math.min(...line.map((q) => q.z)) - pad, z1 = Math.max(...line.map((q) => q.z)) + pad
  const done = new Set<number>()
  for (const o of edges) {
    if (!crosser(o) || done.has(o.id) || mouths.includes(o.a) || mouths.includes(o.b)) continue
    const op = unpackPoints(o.points)
    if (op.every((q) => q.x < x0 || q.x > x1 || q.z < z0 || q.z > z1)) continue
    const oc = lengths(op), Lo = oc[oc.length - 1]
    let best = { along: 0, off: Infinity }, bd = 0
    for (let d = 1; d < L; d += 2) { const h = nearest(op, oc, nearestPoint(line, cum, d)); if (h.off < best.off) { best = h; bd = d } }
    if (best.off > (o.width ?? 4) / 2 + 1) continue
    // (across the lid, not along it)
    const q0 = nearestPoint(op, oc, Math.max(0, best.along - 1)), q1 = nearestPoint(op, oc, Math.min(Lo, best.along + 1))
    const l0 = nearestPoint(line, cum, Math.max(0, bd - 1)), l1 = nearestPoint(line, cum, Math.min(L, bd + 1))
    const ox = q1.x - q0.x, oz = q1.z - q0.z, lx = l1.x - l0.x, lz = l1.z - l0.z
    if (Math.abs(ox * lx + oz * lz) / ((Math.hypot(ox, oz) || 1) * (Math.hypot(lx, lz) || 1)) > LID_CROSS_COS) continue
    done.add(o.id)
    // its profile LID_BANK_REACH either side of the crossing, on through the way that carries it on
    const samples: Sample[] = op.map((p, i) => ({ e: o, i, s: oc[i] - best.along, h: o.heights![i], p }))
    for (const dir of [-1, 1]) {
      let cur = o, node = dir < 0 ? o.a : o.b, run = dir < 0 ? best.along : Lo - best.along
      for (let g = 0; g < 12 && run < LID_BANK_REACH; g++) {
        const cp = unpackPoints(cur.points), atA = cur.a === node
        const end = atA ? cp[0] : cp[cp.length - 1], prev = atA ? cp[1] : cp[cp.length - 2]
        const ex = end.x - prev.x, ez = end.z - prev.z, el = Math.hypot(ex, ez) || 1
        let next: TunnelEdge | undefined, score = 0.7
        for (const n of byNode.get(node) ?? []) {
          if (n === cur || done.has(n.id) || !crosser(n)) continue
          const np = unpackPoints(n.points), fa = n.a === node, s0 = fa ? np[0] : np[np.length - 1], s1 = fa ? np[1] : np[np.length - 2]
          const c = ((s1.x - s0.x) * ex + (s1.z - s0.z) * ez) / (el * (Math.hypot(s1.x - s0.x, s1.z - s0.z) || 1))
          const sc = c + (n.name && n.name === o.name ? 0.2 : 0)
          if (c > 0.7 && sc > score) { score = sc; next = n }
        }
        if (!next) break
        const np = unpackPoints(next.points), nc = lengths(np), Ln = nc[nc.length - 1], fa = next.a === node
        np.forEach((p, i) => samples.push({ e: next!, i, s: dir * (run + (fa ? nc[i] : Ln - nc[i])), h: next!.heights![i], p }))
        done.add(next.id)
        run += Ln
        node = fa ? next.b : next.a
        cur = next
      }
    }
    let k = 1
    while (k < op.length - 1 && oc[k] < best.along) k++
    const t = Math.max(0, Math.min(1, (best.along - oc[k - 1]) / ((oc[k] - oc[k - 1]) || 1)))
    const h0 = o.heights![k - 1] + (o.heights![k] - o.heights![k - 1]) * t
    const left = samples.filter((v) => v.s < 0 && v.s >= -LID_BANK_REACH).sort((u, v) => v.s - u.s)
    const right = samples.filter((v) => v.s > 0 && v.s <= LID_BANK_REACH).sort((u, v) => u.s - v.s)
    if (!left.length || !right.length) continue
    const mL = Math.max(...left.map((v) => v.h)), mR = Math.max(...right.map((v) => v.h))
    const a = left.find((v) => v.h >= mL - LID_RIM_TOL)!, b = right.find((v) => v.h >= mR - LID_RIM_TOL)!
    const rim = Math.min(a.h, b.h)
    if (rim - h0 < LID_DIP_MIN) continue
    out.push({ rim, a, b, mid: samples.filter((v) => v.s > a.s && v.s < b.s) })
  }
  return out
}

/**
 * LID TUNNELS (owner, 2026-11-07, the Quai de Bercy under the Avenue des Terroirs de France: "not real tunnels in the
 * way the Tuileries tunnel is — more of just a lid on a normal road… ideally cyclists could go through or go over").
 * A short road tunnel no bore took (no hill over it) with a street crossing it anywhere along it was sunk CLEAR (6.5 m,
 * the SF tube) under that street and left unridden, or opened and ridden through the ground: a 4 m too-deep dip.
 * Instead it is a BORE (ridden, drawn by render/tunnels.ts, the ground filled back to the street over it) at
 * LID_CLEAR under the street, and the roads into it ramp down over LID_RAMP in a cut. Cycleways and footways beside
 * them are never ramped: they stay on the street. `skip(x, z)`: a mouth there is left alone (a deck zone grades it).
 * Run after `boreTunnels`, before `sinkRoadMouths` (which skips bores). Returns the ids of near-miss stubs to drop.
 */
/** by street id: the roads that dip under a lid, and the pieces of street that run over one; the passes after this one ask */
export interface LidIds { roads: Set<number>; decks: Set<number> }

export function lidTunnels(lids: LidIds, edges: TunnelEdge[], report?: (name: string, why: string) => void, skip?: (x: number, z: number) => boolean, slabs?: LidSlab[], ground?: (x: number, z: number) => number): Set<number> {
  const drop = new Set<number>()
  const byNode = new Map<number, TunnelEdge[]>()
  for (const e of edges) for (const n of [e.a, e.b]) (byNode.get(n) ?? byNode.set(n, []).get(n)!).push(e)
  const isT = (e: TunnelEdge): boolean => !!e.tunnel && !e.bore && !e.foot && LID_KIND.test(e.kind ?? '')
  const open = (e: TunnelEdge): boolean => !e.tunnel && !e.bore && !e.foot && (e.layer ?? 0) >= 0 && !!e.heights?.length
  const road = (e: TunnelEdge): boolean => open(e) && !/^(service|footway|cycleway|path|steps|pedestrian|track)$/.test(e.kind ?? '')
  const seen = new Set<number>()
  /** the street level beside each lid and its ramps: the cycle tracks and pavements alongside stay up on it */
  const beside: { x: number; z: number; h: number; r: number }[] = []
  const decks: LidDeck[] = []
  const chords: Chord[] = []
  const mouthY = new Map<number, number>()
  /*
   * TWIN CARRIAGEWAYS (2026-11-16, the avenue on the right bank under the Place de Varsovie): a dual carriageway's two halves are two
   * chains, and each was judged alone. In the whole city the northbound half failed the at-grade test by a hair (its road 100 m out
   * at 1.5 / 1.1 under a street over it at 4.3: mean 1.3, the limit 1.3) while the southbound half passed, so one lane ran in the
   * open trench and the other stayed a tunnel inside it, with a portal and a wall slab standing in the trench and its mouth
   * connectors stepping −0.5 → +1.4 m. A chain refused only for that test is tried again once every chain has been judged, and is a
   * lid if a same-named lid chain runs beside it (LID_TWIN m apart on average, lengths within LID_TWIN_LEN).
   */
  const graded: TunnelEdge[] = [], lidLines: { name: string; line: P[]; cum: number[]; L: number }[] = []
  const twinOf = (name: string, line: P[], L: number): boolean => lidLines.some((t) => {
    if (t.name !== name || Math.abs(t.L - L) > LID_TWIN_LEN * Math.max(t.L, L)) return false
    // (side by side, not end to end: the Périphérique's lids follow one another under one name)
    let s = 0, n = 0, inside = 0
    for (const q of line) { const h = nearest(t.line, t.cum, q); s += h.off; n++; if (h.along > 2 && h.along < t.L - 2) inside++ }
    return n > 0 && s / n < LID_TWIN && inside >= LID_TWIN_SIDE * n
  })
  for (const pass of [0, 1]) {
  if (pass === 1) { if (!graded.length) break; seen.clear() }
  for (const start of pass === 0 ? edges : graded) {
    if (!isT(start) || seen.has(start.id)) continue
    const chain: TunnelEdge[] = []
    const todo = [start]
    seen.add(start.id)
    while (todo.length) {
      const e = todo.pop()!
      chain.push(e)
      for (const n of [e.a, e.b]) for (const o of byNode.get(n) ?? []) if (isT(o) && !seen.has(o.id)) { seen.add(o.id); todo.push(o) }
    }
    const name = chain.find((e) => e.name)?.name ?? `tunnel ${start.id}`
    const count = new Map<number, number>()
    for (const e of chain) for (const n of [e.a, e.b]) count.set(n, (count.get(n) ?? 0) + 1)
    const mouths = [...count].filter(([, c]) => c === 1).map(([n]) => n)
    if (mouths.length !== 2) continue
    const line: P[] = []
    const order: TunnelEdge[] = []
    let node = mouths[0]
    const used = new Set<number>()
    for (let g = 0; g < chain.length; g++) {
      const e = chain.find((c) => !used.has(c.id) && (c.a === node || c.b === node))
      if (!e) break
      used.add(e.id)
      order.push(e)
      const p = unpackPoints(e.points)
      const pts = e.b === node ? [...p].reverse() : p
      line.push(...(line.length ? pts.slice(1) : pts))
      node = e.b === node ? e.a : e.b
    }
    if (used.size !== chain.length || node !== mouths[1]) continue
    const cum = lengths(line)
    const L = cum[cum.length - 1]
    if (L > LID_MAX) continue
    const ends = [line[0], line[line.length - 1]]
    if (skip && ends.some((q) => skip(q.x, q.z))) { report?.(name, 'lid tunnel by a deck zone: left to the zone'); continue }
    // the street over it, anywhere along it
    let top = -Infinity
    for (const o of edges) {
      if (!road(o) || o.bridge || mouths.includes(o.a) || mouths.includes(o.b)) continue
      const op = unpackPoints(o.points)
      const oc = lengths(op)
      if (op.every((q) => Math.min(...ends.map((m) => Math.hypot(q.x - m.x, q.z - m.z))) > L + 60)) continue
      for (let d = 2; d < L - 1; d += 2) {
        const hit = nearest(op, oc, nearestPoint(line, cum, d))
        if (hit.off > (o.width ?? 8) / 2 + 1) continue
        const k = Math.min(o.heights!.length - 1, Math.round((hit.along / (oc[oc.length - 1] || 1)) * (o.heights!.length - 1)))
        top = Math.max(top, o.heights![k])
      }
    }
    if (!Number.isFinite(top)) continue
    /*
     * CUT-AND-COVER only (2026-11-08): a lid is a street over a road sunk under flat ground. Where the street over it
     * already stands on an embankment — the Porte de Bercy slips under the Périphérique, `top` 6–12 m with the ground
     * beside the mouths 4–6 m lower — the trench carved a corridor through the bank and floated a slab on its crown.
     * The ground is read beside each mouth, off the road (at the mouth itself the lidar sees the trench floor).
     */
    let gBeside = NaN
    if (ground) {
      const beside: number[] = []
      for (const [m, q] of [[ends[0], line[1]], [ends[1], line[line.length - 2]]] as [P, P][]) {
        const l = Math.hypot(q.x - m.x, q.z - m.z) || 1, nx = -(q.z - m.z) / l, nz = (q.x - m.x) / l, r = (order[0].width ?? 8) / 2 + LID_BESIDE
        beside.push(ground(m.x + nx * r, m.z + nz * r), ground(m.x - nx * r, m.z - nz * r))
      }
      const g = beside.sort((a, b) => a - b)[Math.floor(beside.length / 2)]
      gBeside = g
      if (top - g > LID_EMBANK) { report?.(name, `under an embankment (street over it ${top.toFixed(1)}, ground beside ${g.toFixed(1)}): not a lid`); continue }
    }
    // the banks a dipped street over it climbs back to (LID_DIP_MIN): read now, chorded once every chain is judged
    const dips = LID_DIP_MIN > 0 ? dippedCrossings(lids, edges, byNode, line, cum, L, order, mouths) : []
    const bank = Math.max(top, ...dips.map((c) => c.rim))
    const lidY = bank - LID_CLEAR
    const heres = mouths.map((n) => {
      const into = (byNode.get(n) ?? []).filter(road)
      return into.length ? Math.min(...into.map((o) => (o.a === n ? o.heights![0] : o.heights![o.heights!.length - 1]))) : lidY
    })
    // …and the road came to it AT GRADE: a road meeting its mouths well under the street over it is already in its
    // own cut or running into a rise (the 93 m Quai de Bercy chain, 2.4 under 7.0; tunnel 389, 1.5 under 6.1) — a tunnel
    // (its level LID_RAMP out along the road, as the ramps take it: at the mouth boreTunnels' trench-following has
    //  already pulled the road down to the lidar's trench floor)
    const level = mouths.map((n, mi) => {
      const fromN = mi === 0 ? line : [...line].reverse()
      const out = { x: fromN[0].x - fromN[1].x, z: fromN[0].z - fromN[1].z }
      const ol = Math.hypot(out.x, out.z) || 1
      let best = -Infinity
      for (const o of (byNode.get(n) ?? []).filter(road)) {
        const op = unpackPoints(o.points)
        const away = o.a === n ? op : [...op].reverse()
        const dir = { x: away[1].x - away[0].x, z: away[1].z - away[0].z }
        if ((dir.x * out.x + dir.z * out.z) / (ol * (Math.hypot(dir.x, dir.z) || 1)) < 0.5) continue
        let nd = n, cur: TunnelEdge | undefined = o, run = 0, H = NaN
        for (let g = 0; cur && g < 20 && Number.isNaN(H); g++) {
          const p = unpackPoints(cur.points), c = lengths(p), Lc = c[c.length - 1], fromA = cur.a === nd
          for (let i = 0; i < p.length && Number.isNaN(H); i++) { const j = fromA ? i : p.length - 1 - i; if (run + (fromA ? c[j] : Lc - c[j]) >= LID_RAMP) H = cur.heights![j] }
          run += Lc
          nd = fromA ? cur.b : cur.a
          const prev: TunnelEdge = cur
          const next = (byNode.get(nd) ?? []).filter((x) => x !== prev && road(x) && x.name === prev.name && x.kind === prev.kind)
          cur = next.length === 1 ? next[0] : undefined
        }
        if (!Number.isNaN(H)) best = Math.max(best, H)
      }
      return best
    })
    const known = level.filter((h) => Number.isFinite(h))
    if (!known.length || known.reduce((a, b) => a + b, 0) / known.length < top - LID_GRADE) {
      if (pass === 0) { report?.(name, `its road ${LID_RAMP} m out is at ${level.map((h) => h.toFixed(1)).join(' / ')}, under the street over it at ${top.toFixed(1)}: not a lid`); if (known.length) graded.push(start); continue }
      if (!twinOf(name, line, L)) continue
      report?.(name, `its twin carriageway is a lid: a lid too`)
    }
    const ys = heres.map((here) => Math.min(here, lidY))
    let ramped = 0
    mouths.forEach((n, mi) => {
      const y = ys[mi]
      const fromN = mi === 0 ? line : [...line].reverse()
      const out = { x: fromN[0].x - fromN[1].x, z: fromN[0].z - fromN[1].z }
      const ol = Math.hypot(out.x, out.z) || 1
      for (const o of (byNode.get(n) ?? []).filter(road)) {
        const op = unpackPoints(o.points)
        const len = lengths(op)[op.length - 1]
        const far = o.a === n ? o.b : o.a
        if (len < SINK_STUB && (far >= GAP_NODE_BASE || n >= GAP_NODE_BASE)) { drop.add(o.id); continue }
        const away = o.a === n ? op : [...op].reverse()
        const dir = { x: away[1].x - away[0].x, z: away[1].z - away[0].z }
        if ((dir.x * out.x + dir.z * out.z) / (ol * (Math.hypot(dir.x, dir.z) || 1)) < 0.5) continue
        // walk the chain on from the mouth; the ramp runs from the mouth up to the height LID_RAMP out, whatever lies
        // between (boreTunnels' trench-following had already pulled the last 80 m down to the lidar's floor in steps)
        const visits: { e: TunnelEdge; i: number; d: number }[] = []
        let nd = n, cur: TunnelEdge | undefined = o, run = 0, H = NaN, Hd = Infinity
        while (cur && run < LID_RAMP) {
          const p = unpackPoints(cur.points)
          const c = lengths(p)
          const Lc = c[c.length - 1]
          const fromA = cur.a === nd
          for (let i = 0; i < p.length; i++) {
            const d = run + (fromA ? c[i] : Lc - c[i])
            if (d < LID_RAMP) visits.push({ e: cur, i, d })
            else if (d < Hd) { Hd = d; H = cur.heights![i] }
          }
          cur.cut = true
          if (LID_OPEN) lids.roads.add(cur.id)
          ramped++
          run += Lc
          nd = fromA ? cur.b : cur.a
          const prev: TunnelEdge = cur
          const next = (byNode.get(nd) ?? []).filter((x) => x !== prev && road(x) && x.name === prev.name && x.kind === prev.kind)
          cur = next.length === 1 ? next[0] : undefined
          if (Number.isFinite(H)) break
        }
        if (!visits.length) continue
        const span = Number.isFinite(H) ? LID_RAMP : Math.max(1, ...visits.map((v) => v.d))
        if (!Number.isFinite(H)) { const last = visits.reduce((a, b) => (b.d > a.d ? b : a)); H = last.e.heights![last.i] }
        for (const v of visits) {
          const s = Math.min(1, v.d / span)
          v.e.heights![v.i] = Math.round((y + (H - y) * s * s * (3 - 2 * s)) * 100) / 100
          beside.push({ x: unpackPoints(v.e.points)[v.i].x, z: unpackPoints(v.e.points)[v.i].z, h: H, r: (v.e.width ?? 8) / 2 + LID_BESIDE })
        }
      }
    })
    for (let d = 0; d <= L; d += 4) { const q = nearestPoint(line, cum, d); beside.push({ x: q.x, z: q.z, h: bank, r: (order[0].width ?? 8) / 2 + LID_BESIDE }) }
    for (const e of order) {
      const p = unpackPoints(e.points)
      e.heights = p.map((q) => { const t = L > 0 ? nearest(line, cum, q).along / L : 0; return Math.round((ys[0] + (ys[1] - ys[0]) * t) * 100) / 100 })
      if (LID_OPEN) { delete e.tunnel; if ((e.layer ?? 0) < 0) delete e.layer; e.cut = true; lids.roads.add(e.id) }
      else { e.bore = true; e.lid = LID_CLEAR }
    }
    if (LID_OPEN) decks.push({ line, cum, ys, L, half: Math.max(...order.map((e) => e.width ?? 8)) / 2, chain: new Set(order), top: bank, rims: dips.flatMap((c) => [c.a.p, c.b.p]) })
    chords.push(...dips)
    if (LID_OPEN) mouths.forEach((n, mi) => mouthY.set(n, ys[mi]))
    report?.(name, `lid tunnel, ${Math.round(L)} m: ridden ${LID_CLEAR} m under the street over it at ${top.toFixed(1)}${bank > top ? ` (its banks ${bank.toFixed(1)}: ${dips.length} dipped crossing(s))` : ''}, ground beside ${gBeside.toFixed(1)} (mouths ${ys.map((y) => y.toFixed(1)).join(' / ')}), ${ramped} way(s) ramped down to it`)
    lidLines.push({ name, line, cum, L })
  }
  }
  // the dipped crossings chorded rim to rim (after every chain is judged: a chorded street over one carriageway read as an embankment over its twin)
  let chorded = 0
  for (const c of chords) for (const v of c.mid) {
    if (lids.roads.has(v.e.id)) continue
    const want = c.a.h + (c.b.h - c.a.h) * (v.s - c.a.s) / ((c.b.s - c.a.s) || 1)
    if (want > v.e.heights![v.i] + 0.01) { v.e.heights![v.i] = Math.round(want * 100) / 100; chorded++ }
  }
  if (chorded) report?.('lid tunnels', `${chorded} vertices of ${chords.length} dipped crossings chorded up to their banks`)
  /*
   * Every other road out of a lid's mouth comes down to it as well (the Quai de Bercy's link between its two trenches'
   * mouths, 86, stood 1.8 m over both; a branch, 156, as much over one): between two mouths straight from one to the
   * other, out of one blended from the mouth's level back to its own over its length (LID_RAMP at most).
   */
  if (mouthY.size) {
    let met = 0
    /*
     * (2026-11-27, the Place de Varsovie's south-west mouth: OSM ends the westbound tunnel at a 3.6 m stub, 151936, and its carriageway
     * 151937 carried on uncut beside its cut twin 152059, 1.3 m over it 4 m away, with a grass bank and a trench wall between them.)
     * A road out of a mouth shorter than LID_CHAIN m passes the mouth's level on to its far end, so the same-named road beyond is
     * brought down and cut too.
     */
    for (let more = true; more;) {
      more = false
      for (const e of edges) {
        if (!road(e) || drop.has(e.id) || !e.heights?.length || e.bridge || /_link$/.test(e.kind ?? '')) continue
        const ya = mouthY.get(e.a), yb = mouthY.get(e.b)
        if ((ya === undefined) === (yb === undefined)) continue
        const Le = lengths(unpackPoints(e.points)).at(-1) ?? 0
        if (Le >= LID_CHAIN) continue
        const far = ya !== undefined ? e.b : e.a
        // (the same street carrying on at the same level: not a link or a deck up onto the place over the trench)
        if (!(byNode.get(far) ?? []).some((o) => o !== e && road(o) && !o.bridge && o.kind === e.kind && o.name && o.name === e.name)) continue
        mouthY.set(far, (ya ?? yb)!); more = true
      }
    }
    for (const e of edges) {
      if (!road(e) || lids.roads.has(e.id) || drop.has(e.id) || e.heights!.length * 2 !== e.points.length) continue
      const ya = mouthY.get(e.a), yb = mouthY.get(e.b)
      if (ya === undefined && yb === undefined) continue
      const c = lengths(unpackPoints(e.points))
      const Le = c[c.length - 1] || 1
      // (a stub out of a mouth to nothing but footways — Quai de Bercy 156, 6 m up 3.4 m to a crossing — is dropped)
      const far = ya !== undefined ? e.b : e.a
      if ((ya === undefined || yb === undefined) && Le < LID_STUB && !(byNode.get(far) ?? []).some((o) => o !== e && road(o) && !drop.has(o.id))) { drop.add(e.id); continue }
      const span = Math.min(Le, LID_RAMP)
      const blend = (h: number, y: number, d: number): number => { const t = Math.min(1, d / span); return y + (h - y) * t * t * (3 - 2 * t) }
      e.heights = e.heights!.map((h, i) => Math.round((ya !== undefined && yb !== undefined ? ya + (yb - ya) * (c[i] / Le)
        : ya !== undefined ? blend(h, ya, c[i]) : blend(h, yb!, Le - c[i])) * 100) / 100)
      e.cut = true
      lids.roads.add(e.id)
      met++
    }
    if (met) report?.('lid tunnels', `${met} more roads out of their mouths brought down to them`)
  }
  // the cycle tracks and pavements beside a lid's trench, which the lidar's trench pulled down with it, back up on the street
  let raised = 0
  for (const f of edges) {
    if (f.tunnel || f.bore || f.bridge || !f.heights?.length || !(f.foot || /^(cycleway|footway|path|pedestrian)$/.test(f.kind ?? ''))) continue
    const p = unpackPoints(f.points)
    let hit = false
    f.heights = f.heights.map((h, i) => {
      let want = -Infinity
      for (const b of beside) if (Math.hypot(p[i].x - b.x, p[i].z - b.z) < b.r) want = Math.max(want, b.h)
      if (want > h + 0.5) { hit = true; return Math.round(want * 100) / 100 }
      return h
    })
    if (hit) raised++
  }
  if (raised) report?.('lid tunnels', `${raised} cycle tracks and pavements beside them kept up on the street`)
  if (decks.length) { const made = lidSlabs(decks); slabs?.push(...made); report?.('lid tunnels', `${made.length} lid slabs over ${decks.length} trenches`) }
  if (decks.length) report?.('lid tunnels', `${overLids(lids, edges, decks, drop)} decks cut out of the ways crossing over their trenches`)
  return drop
}
