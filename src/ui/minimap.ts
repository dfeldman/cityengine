/**
 * The minimap.
 *
 * A rider steering through a real city needs to know what is coming, and the 3D view cannot tell them: from
 * the saddle you cannot see round the corner of a five-storey building. Without a map, choosing a turn is
 * guessing, and a game about choosing where to go reduces to pressing a button and finding out.
 *
 * So it draws the streets around the rider, heading **up** — rotated with them rather than north-up, because
 * a turn you are about to make should be a turn on the map too — with the junction ahead marked and the
 * streets that have names labelled.
 *
 * A 2D canvas rather than a second Babylon view: a top-down render of the city would cost a whole extra pass
 * of the scene for something that is thirty lines of `moveTo`/`lineTo`.
 */
import type { RideColumns } from '../city/ridebin.ts'
import type { CityGraph } from '../city/graph.ts'
import type { Point } from '../city/geo.ts'
import type { Blip } from '../gtb/api.ts'

export interface MinimapOptions {
  /** metres from the rider to the edge of the map */
  range: number
  size: number
}

export class Minimap {
  private readonly ctx: CanvasRenderingContext2D
  private readonly g: CityGraph
  private readonly opts: MinimapOptions
  /** every edge bucketed by 200 m cell, so a frame touches a handful rather than seven thousand */
  private readonly grid = new Map<string, number[]>()
  private visible = true
  private readonly canvas: HTMLCanvasElement

  /** map edges the rider can actually be steered along (the ride graph covers them); drawn brighter */
  private readonly ride: Set<number> | null
  /** named buildings, a dot each (item K) */
  landmarks: { x: number; z: number; name: string; tier: 1 | 2 }[] = []

  /** the large reference map (M): most of the screen, north up, the whole city */
  private large = false
  private dpr = 1

  constructor(canvas: HTMLCanvasElement, graph: CityGraph, opts: Partial<MinimapOptions> = {}, ride: Set<number> | null = null) {
    this.g = graph
    this.ride = ride
    this.opts = { range: 260, size: 210, ...opts }
    this.canvas = canvas
    const ctx = canvas.getContext('2d')
    if (!ctx) throw new Error('no 2d context for the minimap')
    this.ctx = ctx
    this.resize()
    addEventListener('resize', () => { if (this.large) this.resize() })
    this.listen()

    this.addEdges([...graph.edges.values()])
  }

  /** Streets arriving with a streamed tile (they are in the graph already): filed for drawing. */
  addEdges(edges: { id: number; points: { x: number; z: number }[] }[]): void {
    for (const e of edges) {
      const id = e.id
      if (this.filed.has(id)) continue
      this.filed.add(id)
      for (const p of e.points) {
        const k = `${Math.floor(p.x / 200)},${Math.floor(p.z / 200)}`
        const list = this.grid.get(k)
        if (list) { if (list[list.length - 1] !== id) list.push(id) } else this.grid.set(k, [id])
      }
    }
  }
  private readonly filed = new Set<number>()

  /** the size and range of the view in its current mode */
  private get size(): number { return this.large ? Math.floor(Math.min(innerWidth, innerHeight) * 0.86) : this.opts.size }
  private get range(): number { return this.large ? this.zoom : this.opts.range }

  private resize(): void {
    this.dpr = Math.min(3, devicePixelRatio || 1)
    const s = this.size
    this.canvas.width = s * this.dpr
    this.canvas.height = s * this.dpr
    this.canvas.style.width = `${s}px`
    this.canvas.style.height = `${s}px`
    this.canvas.classList.toggle('large', this.large)
    this.ctx.setTransform(this.dpr, 0, 0, this.dpr, 0, 0)
  }

  /**
   * M: the minimap is always there; M swaps it for a large map across most of the screen — north up, the whole
   * city, more names — for a quick look at where everything is, and M again puts the minimap back.
   */
  toggle(): void {
    this.large = !this.large
    this.panX = 0
    this.panZ = 0
    this.zoom = 760
    this.resize()
  }

  /** the large map's own view: offset from the rider, and its range (drag to pan, wheel to zoom) */
  private panX = 0
  private panZ = 0
  private zoom = 760
  /** the whole ride graph, to draw the city beyond the streamed streets when zoomed out */
  /** the whole ride graph's lines, as flat columns (city/ridebin.ts): 729k points as objects were ~60 MB in Paris */
  private rideLines: RideColumns | null = null
  setRide(lines: RideColumns): void { this.rideLines = lines }
  /**
   * The baked box (BUGS.md #163). The map used to show no boundary at all, so the edge of what had streamed
   * read as the edge of the world and the owner could not tell whether the Chase Center was even in the city.
   * Drawn from `index.json`'s `box`, which is the real extent of the bake.
   */
  box: { x0: number; x1: number; z0: number; z1: number } | null = null
  /** where the city is modelled, when that is not the whole box (CityPackage `detail`: Paris's regions to Versailles) */
  detail: { name: string; margin: number; rings?: number[][]; line?: number[] }[] | null = null
  /** a click on the large map: the world point clicked; `jump` with shift held (the game goes there),
   *  else the game sets it as the GPS destination */
  onPick: ((p: Point, jump: boolean) => void) | null = null
  /** the GPS route and its destination (PARIS_EXPAND §6 item 11), drawn over the streets */
  route: Point[] | null = null
  destination: Point | null = null
  /**
   * The delivery's two stops (src/game/delivery.ts), as numbered pins — and NO route between them (owner,
   * 2026-09-29: "show start and dest locations on the map and minimap, WITHOUT showing a shortest path route").
   * On the small round map a stop beyond its edge is held at the rim, in its true direction.
   */
  /** the delivery's stops: `next` is where to ride now (in its colour, like the beacon); the other is a small grey pin */
  jobPins: { at: Point; n: 1 | 2; next?: boolean }[] = []
  /** GTB's blips (src/gtb/api.ts Blip), replaced wholesale; `big` ones are held at the rim of the round map */
  blips: Blip[] = []

  private drawBlips(px: (p: Point) => [number, number], at: Point, rot: number): void {
    const { ctx } = this
    const [cx0, cy0] = px(at)
    const rim = Math.min(ctx.canvas.width, ctx.canvas.height) / 2 / (window.devicePixelRatio || 1) - 10
    for (const b of [...this.blips].sort((p, q) => Number(!!p.big) - Number(!!q.big))) {
      let [x, y] = px(b.at)
      if (!this.large && b.big) {
        const dx = x - cx0
        const dy = y - cy0
        const d = Math.hypot(dx, dy)
        if (d > rim) { x = cx0 + (dx / d) * rim; y = cy0 + (dy / d) * rim }
      }
      const r = (this.large ? 7 : 5) * (b.big ? 1.45 : 1)
      ctx.beginPath()
      ctx.arc(x, y, r, 0, Math.PI * 2)
      ctx.fillStyle = b.colour
      ctx.fill()
      ctx.lineWidth = 1.5
      ctx.strokeStyle = 'rgba(0,0,0,0.75)'
      ctx.stroke()
      if (b.glyph) {
        // upright whatever way the round map has turned
        ctx.save()
        ctx.translate(x, y)
        ctx.rotate(-rot)
        ctx.fillStyle = '#111'
        ctx.font = `800 ${Math.round(r * 1.3)}px -apple-system, system-ui, sans-serif`
        ctx.textAlign = 'center'
        ctx.textBaseline = 'middle'
        ctx.fillText(b.glyph, 0, 0.5)
        ctx.restore()
      }
    }
  }

  private listen(): void {
    /*
     * One finger or the mouse: drag pans, a tap or click sets the destination, and a DOUBLE tap or click goes there.
     * Two fingers: pinch zooms (owner, 2026-10-14: on a phone "jump to location on map doesn't work", "double tapping
     * the map doesn't work" — iOS sends no dblclick, and the zoom was the mouse wheel's alone). Pointer events, so
     * one code path for the mouse, a pen and fingers.
     */
    const fingers = new Map<number, { x: number; y: number }>()
    let down: { x: number; y: number; px: number; pz: number } | null = null
    let moved = false
    let pinch: { d: number; zoom: number } | null = null
    let lastTap: { t: number; x: number; y: number } | null = null
    const at = (e: { clientX: number; clientY: number }): Point => {
      const rect = this.canvas.getBoundingClientRect()
      const k = this.zoom / (this.size / 2)
      const cx = e.clientX - rect.left - rect.width / 2
      const cy = e.clientY - rect.top - rect.height / 2
      return { x: this.lastAt.x + this.panX + cx * k, z: this.lastAt.z + this.panZ - cy * k }
    }
    const spread = (): number => { const [a, b] = [...fingers.values()]; return Math.hypot(a.x - b.x, a.y - b.y) }
    this.canvas.addEventListener('pointerdown', (e) => {
      if (!this.large) return
      e.preventDefault()
      this.canvas.setPointerCapture(e.pointerId)
      fingers.set(e.pointerId, { x: e.clientX, y: e.clientY })
      if (fingers.size === 2) { pinch = { d: spread(), zoom: this.zoom }; moved = true; return }
      down = { x: e.clientX, y: e.clientY, px: this.panX, pz: this.panZ }
      moved = false
    })
    this.canvas.addEventListener('pointermove', (e) => {
      if (!fingers.has(e.pointerId)) return
      fingers.set(e.pointerId, { x: e.clientX, y: e.clientY })
      if (pinch && fingers.size === 2) {
        this.zoom = Math.max(150, Math.min(this.maxZoom, pinch.zoom * pinch.d / Math.max(10, spread())))
        return
      }
      if (!down) return
      const k = this.zoom / (this.size / 2)
      if (Math.hypot(e.clientX - down.x, e.clientY - down.y) > 6) moved = true
      this.panX = down.px - (e.clientX - down.x) * k
      this.panZ = down.pz + (e.clientY - down.y) * k
    })
    const up = (e: PointerEvent): void => {
      if (!fingers.delete(e.pointerId)) return
      if (fingers.size > 0) { down = null; return }
      pinch = null
      const tap = down && !moved && e.type === 'pointerup'
      down = null
      if (!tap || !this.onPick) return
      const now = performance.now()
      const again = lastTap && now - lastTap.t < 400 && Math.hypot(e.clientX - lastTap.x, e.clientY - lastTap.y) < 40
      lastTap = again ? null : { t: now, x: e.clientX, y: e.clientY }
      // (the second tap of a pair goes there; shift-click still does it in one)
      this.onPick(at(e), !!again || e.shiftKey)
    }
    this.canvas.addEventListener('pointerup', up)
    this.canvas.addEventListener('pointercancel', up)
    this.canvas.style.touchAction = 'none'
    /*
     * AND SAFARI'S OWN PINCH. Owner, 2026-10-21: *"Make pinch to zoom work on the map on mobile."* The
     * pointer-event path above is correct — driven with two synthetic pointers it zooms the map by a fifth
     * of the screen — but iOS Safari also raises its own non-standard `gesture*` events for two fingers,
     * and when it decides a pinch is a PAGE zoom it keeps the second pointer to itself, so the code above
     * never sees `fingers.size === 2` and nothing happens. `user-scalable=no` in the viewport meta does
     * not prevent that on its own.
     *
     * So the native path is handled too, and `preventDefault` on `gesturestart` is what actually stops
     * Safari claiming the gesture. `scale` is 1 at the start and grows as the fingers spread, and the map
     * zooms IN as its range falls, hence the division. Every other browser never fires these.
     */
    interface GestureEvent extends Event { scale: number }
    let gestureFrom: number | null = null
    this.canvas.addEventListener('gesturestart', (e) => {
      if (!this.large) return
      e.preventDefault()
      gestureFrom = this.zoom
    })
    this.canvas.addEventListener('gesturechange', (e) => {
      if (!this.large || gestureFrom === null) return
      e.preventDefault()
      const { scale } = e as GestureEvent
      if (!Number.isFinite(scale) || scale <= 0) return
      this.zoom = Math.max(150, Math.min(this.maxZoom, gestureFrom / scale))
    })
    const endGesture = (e: Event): void => { if (gestureFrom !== null) { e.preventDefault(); gestureFrom = null } }
    this.canvas.addEventListener('gestureend', endGesture)
    this.canvas.addEventListener('wheel', (e) => {
      if (!this.large) return
      e.preventDefault()
      this.zoom = Math.max(150, Math.min(this.maxZoom, this.zoom * Math.exp(e.deltaY * 0.0015)))
    }, { passive: false })
  }
  private lastAt: Point = { x: 0, z: 0 }
  /** far enough out that the WHOLE baked box fits on the large map; 5 km used to be the cap, and SF's box
   *  is 17.6 km across, so the city could not be seen whole. */
  private get maxZoom(): number {
    if (!this.box) return 5000
    return Math.max(5000, (Math.max(this.box.x1 - this.box.x0, this.box.z1 - this.box.z0) / 2) * 1.15)
  }
  get shown(): boolean { return this.visible }
  get isLarge(): boolean { return this.large }

  /** `heading` is the rider's bearing; the map is drawn rotated so that it points up. */
  draw(at: Point, heading: number, nextJunction: Point | null): void {
    const { ctx } = this
    const s = this.size
    const r = s / 2
    const scale = r / this.range
    // the minimap turns with the rider; the large map is north up, with the rider's arrow turning instead
    const rot = this.large ? 0 : heading
    const inFrame = (x: number, y: number, pad: number, cx0: number, cy0: number): boolean => this.large
      ? Math.abs(x - cx0) + pad < r - 6 && Math.abs(y - cy0) + 6 < r - 6
      : Math.hypot(x - cx0, y - cy0) + pad < r - 1

    ctx.clearRect(0, 0, s, s)
    // Nothing at all when hidden — the frame used to be drawn after this, so switching the map off left a
    // circle floating in the corner with nothing in it.
    if (!this.visible) return

    ctx.save()
    ctx.beginPath()
    if (this.large) ctx.roundRect(0, 0, s, s, 14)
    else ctx.arc(r, r, r - 1, 0, Math.PI * 2)
    ctx.clip()
    ctx.fillStyle = this.large ? 'rgba(13,17,42,0.92)' : 'rgba(13,17,42,0.8)'
    ctx.fillRect(0, 0, s, s)

    this.lastAt = at
    // the large map looks where it was panned to
    const rider = at
    if (this.large) at = { x: at.x + this.panX, z: at.z + this.panZ }
    ctx.translate(r, r)
    ctx.rotate(rot)              // heading up: +z (north) is up at heading 0, and the map turns with the rider
    ctx.translate(-at.x * scale, at.z * scale)
    // canvas y grows downward and world z grows "up" the map, so z is negated by the scale below
    const px = (p: Point): [number, number] => [p.x * scale, -p.z * scale]

    /*
     * The large map's streets: the WHOLE ride graph, at every zoom, one width for all of it (owner, 2026-09-29: the
     * core — the streets streamed so far — drew thick, and between zooms 760 and 900 nothing outside it drew at
     * all, since this layer only came in past 900). The streamed edges below add the footways and the names.
     */
    const baseWidth = Math.max(1.2, Math.min(4, 9 * scale))
    const rl = this.rideLines
    if (this.large && rl && rl.ids.length) {
      ctx.strokeStyle = 'rgba(236,234,228,0.85)'
      ctx.lineWidth = baseWidth
      ctx.lineCap = 'round'
      ctx.lineJoin = 'round'
      ctx.beginPath()
      const q = { x: 0, z: 0 }
      for (let ei = 0; ei < rl.ids.length; ei++) {
        const p0 = rl.pOff[ei], p1 = rl.pOff[ei + 1]
        if (p1 <= p0 || Math.abs(rl.px[p0] - at.x) > this.zoom * 1.5 + 400 || Math.abs(rl.pz[p0] - at.z) > this.zoom * 1.5 + 400) continue
        for (let p = p0; p < p1; p++) { q.x = rl.px[p]; q.z = rl.pz[p]; if (p === p0) ctx.moveTo(...px(q)); else ctx.lineTo(...px(q)) }
      }
      ctx.stroke()
    }
    // the baked box: the edge of the world, so a jump to somewhere outside it is plainly outside it
    if (this.large && this.box) {
      const b = this.box
      ctx.save()
      ctx.strokeStyle = 'rgba(255,154,60,0.55)'
      ctx.lineWidth = 2
      ctx.setLineDash([9, 7])
      ctx.strokeRect(b.x0 * scale, -b.z1 * scale, (b.x1 - b.x0) * scale, (b.z1 - b.z0) * scale)
      ctx.restore()
    }
    // …and inside it, what is MODELLED: the detail box and the regions, the rest of the box being ground and massing
    if (this.large && this.detail) {
      ctx.save()
      ctx.strokeStyle = 'rgba(70,200,230,0.8)'
      ctx.fillStyle = 'rgba(70,200,230,0.10)'
      ctx.lineJoin = 'round'
      ctx.lineCap = 'round'
      const trace = (f: number[], close: boolean): void => {
        ctx.beginPath()
        for (let i = 0; i + 1 < f.length; i += 2) (i === 0 ? ctx.moveTo : ctx.lineTo).call(ctx, f[i] * scale, -f[i + 1] * scale)
        if (close) ctx.closePath()
      }
      for (const d of this.detail) {
        for (const r of d.rings ?? []) {
          trace(r, true)
          ctx.fill()
          // the margin as a pale band either side of the edge, the edge itself as a thin line
          if (d.margin * scale > 1) {
            ctx.lineWidth = 2 * d.margin * scale
            ctx.strokeStyle = 'rgba(70,200,230,0.18)'
            ctx.stroke()
            ctx.strokeStyle = 'rgba(70,200,230,0.8)'
          }
          ctx.lineWidth = 1.5
          ctx.stroke()
        }
        if (d.line) {
          trace(d.line, false)
          ctx.lineWidth = Math.max(2, 2 * d.margin * scale)
          ctx.strokeStyle = 'rgba(70,200,230,0.35)'
          ctx.stroke()
          ctx.strokeStyle = 'rgba(70,200,230,0.8)'
        }
      }
      ctx.restore()
    }
    const cells: number[] = []
    const reach = Math.ceil(this.range / 200) + 1
    for (let dz = -reach; dz <= reach; dz++) {
      for (let dx = -reach; dx <= reach; dx++) {
        const got = this.grid.get(`${Math.floor(at.x / 200) + dx},${Math.floor(at.z / 200) + dz}`)
        if (got) cells.push(...got)
      }
    }

    const seen = new Set<number>()
    const named = new Map<string, { at: Point; text: string; angle: number; d: number }>()
    for (const id of cells) {
      if (seen.has(id)) continue
      seen.add(id)
      const e = this.g.edges.get(id)
      if (!e) continue
      // the streets the rider can take stand out; the rest of the map is there for orientation. On the large map
      // the rideable ones are already drawn, whole-city, above — drawing them again here made the core heavy
      const rideable = this.ride ? this.ride.has(id) : !e.foot
      if (!(this.large && rideable && this.rideLines?.ids.length)) {
        // wider streets are drawn heavier on the minimap, which is what makes it readable at a glance
        ctx.lineWidth = this.large ? Math.max(1, baseWidth * 0.6) : Math.max(1, Math.min(5, e.width * 0.42 * scale * 3))
        ctx.strokeStyle = rideable ? 'rgba(236,234,228,0.9)' : e.foot ? 'rgba(150,150,160,0.4)' : 'rgba(170,170,176,0.55)'
        ctx.beginPath()
        e.points.forEach((p, i) => (i === 0 ? ctx.moveTo(...px(p)) : ctx.lineTo(...px(p))))
        ctx.stroke()
      }

      // Only the major streets get a name. Labelling every alley in the Marais would be unreadable, and the
      // point of a name is to answer "which street is that", which only matters for ones worth turning onto.
      /*
       * ONE label per name, not one per edge. A street is split at every junction it has, so Pine Street
       * arrives as a dozen separate edges all called "Pine Street", and labelling each of them printed the
       * name over and over down the same line. The nearest piece wins, since that is the piece of it the
       * rider can actually see.
       */
      // (and none zoomed far out, where they would pile up; the landmarks carry the names there)
      if (e.name && (e.width >= 7 || (this.large && e.width >= 5)) && e.length > 45 && this.range <= 1500) {
        const mid = e.points[Math.floor(e.points.length / 2)]
        const d = Math.hypot(mid.x - at.x, mid.z - at.z)
        const held = named.get(e.name)
        if (d < this.range * 0.95 && (!held || d < held.d)) {
          const a = e.points[0]
          const b = e.points[e.points.length - 1]
          named.set(e.name, { at: mid, text: e.name, angle: Math.atan2(-(b.z - a.z), b.x - a.x), d })
        }
      }
    }

    // the GPS route, over the streets and under the names; and the destination's pin
    if (this.route && this.route.length > 1) {
      ctx.lineCap = 'round'
      ctx.lineJoin = 'round'
      ctx.strokeStyle = 'rgba(12,14,18,0.8)'
      ctx.lineWidth = this.large ? 7 : 6
      ctx.beginPath()
      this.route.forEach((p, i) => (i === 0 ? ctx.moveTo(...px(p)) : ctx.lineTo(...px(p))))
      ctx.stroke()
      ctx.strokeStyle = '#ff9a3c'
      ctx.lineWidth = this.large ? 4 : 3.5
      ctx.stroke()
    }
    if (this.destination) {
      const [x, y] = px(this.destination)
      ctx.beginPath()
      ctx.arc(x, y, this.large ? 7 : 5, 0, Math.PI * 2)
      ctx.fillStyle = '#ff5a3c'
      ctx.fill()
      ctx.lineWidth = 2
      ctx.strokeStyle = '#fff'
      ctx.stroke()
    }

    for (const pin of [...this.jobPins].sort((a, b) => Number(!!a.next) - Number(!!b.next))) {
      let [x, y] = px(pin.at)
      if (!this.large) {
        // held at the rim of the round map when it is further than the map shows
        const [cx0, cy0] = px(at)
        const rim = Math.min(ctx.canvas.width, ctx.canvas.height) / 2 / (window.devicePixelRatio || 1) - 12
        const dx = x - cx0
        const dy = y - cy0
        const d = Math.hypot(dx, dy)
        if (d > rim) { x = cx0 + (dx / d) * rim; y = cy0 + (dy / d) * rim }
      }
      const r = (this.large ? 10 : 8) * (pin.next ? 1 : 0.75)
      ctx.beginPath()
      ctx.arc(x, y, r, 0, Math.PI * 2)
      ctx.fillStyle = !pin.next ? '#9aa3ad' : pin.n === 1 ? '#ffb020' : '#34d27a'
      ctx.fill()
      ctx.lineWidth = 2
      ctx.strokeStyle = '#fff'
      ctx.stroke()
      ctx.fillStyle = '#111'
      ctx.font = `800 ${(this.large ? 12 : 10) * (pin.next ? 1 : 0.8)}px -apple-system, system-ui, sans-serif`
      ctx.textAlign = 'center'
      ctx.textBaseline = 'middle'
      ctx.fillText(String(pin.n), x, y + 0.5)
    }

    if (this.blips.length) this.drawBlips(px, at, rot)

    ctx.font = this.large ? '600 11px -apple-system, system-ui, sans-serif' : '600 9px -apple-system, system-ui, sans-serif'
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    const placed: [number, number][] = []
    const labels = [...named.values()].sort((a, b) => a.d - b.d)
    // the centre of the clip circle, in the coordinates this context is currently drawing in
    const [cx, cy] = px(at)
    for (const l of labels.slice(0, this.large ? 60 : 14)) {
      const [x, y] = px(l.at)
      // do not stack two labels on top of each other
      if (placed.some(([qx, qy]) => Math.hypot(qx - x, qy - y) < 34)) continue
      /*
       * It has to FIT, not just start inside. The map is clipped to its circle, so a name whose midpoint is
       * near the rim was sliced through the middle of a word and "California Street" appeared on the map as
       * "aliforniaStreet". Half the text's width is the worst case, whichever way the label is turned.
       */
      if (!inFrame(x, y, ctx.measureText(l.text).width / 2 + 3, cx, cy)) continue
      placed.push([x, y])
      ctx.save()
      ctx.translate(x, y)
      // Keep text upright whichever way the map is turned. The label's angle on SCREEN is its angle in the
      // map plus the map's own rotation; flip it by π until it reads left-to-right, then subtract the map
      // rotation again, because this context is already rotated and rotating by the screen angle would
      // apply the heading twice — which is what printed half the street names upside down.
      let screenAngle = l.angle + rot
      while (screenAngle > Math.PI / 2) screenAngle -= Math.PI
      while (screenAngle < -Math.PI / 2) screenAngle += Math.PI
      ctx.rotate(screenAngle - rot)
      ctx.lineWidth = 3
      ctx.strokeStyle = 'rgba(12,14,18,0.92)'
      ctx.strokeText(l.text, 0, 0)
      ctx.fillStyle = '#efece4'
      ctx.fillText(l.text, 0, 0)
      ctx.restore()
    }

    // landmarks: a dot for each, and the names of the nearest top-tier ones
    const near = this.landmarks
      .map((l) => ({ l, d: Math.hypot(l.x - at.x, l.z - at.z) }))
      .filter((q) => q.d < this.range * (this.large ? 1.4 : 0.9))
      .sort((p, q) => p.d - q.d)
    let labelled = 0
    for (const { l } of near) {
      const [x, y] = px(l)
      ctx.beginPath()
      ctx.arc(x, y, l.tier === 1 ? 2.8 : 2, 0, Math.PI * 2)
      ctx.fillStyle = l.tier === 1 ? '#f0b8ff' : 'rgba(220,190,230,0.7)'
      ctx.fill()
      if (l.tier === 1 && labelled < (this.large ? (this.range > 1500 ? 18 : 40) : 3)) {
        ctx.save()
        ctx.translate(x, y)
        ctx.rotate(-rot)
        ctx.font = this.large ? '600 10px ui-sans-serif, Helvetica, Arial, sans-serif' : '600 8px ui-sans-serif, Helvetica, Arial, sans-serif'
        const text = l.name.length > 22 ? `${l.name.slice(0, 21)}…` : l.name
        const w = ctx.measureText(text).width
        // never over another label: two names printed across each other read as neither
        const clear = !placed.some(([qx, qy]) => Math.abs(qx - x) < (w + 60) / 2 && Math.abs(qy - (y - 8)) < 13)
        if (clear && inFrame(x, y, w / 2 + 4, cx, cy)) {
          placed.push([x, y - 8])
          ctx.lineWidth = 3
          ctx.strokeStyle = 'rgba(12,14,18,0.92)'
          ctx.strokeText(text, 0, -8)
          ctx.fillStyle = '#f0d8f6'
          ctx.fillText(text, 0, -8)
          labelled++
        }
        ctx.restore()
      }
    }

    if (nextJunction) {
      const [x, y] = px(nextJunction)
      ctx.beginPath()
      ctx.arc(x, y, 3.6, 0, Math.PI * 2)
      ctx.fillStyle = '#ffd479'
      ctx.fill()
    }
    ctx.restore()

    // the rider, always at the centre: pointing up on the minimap, along their heading on the large map (where
    // the map may be panned away from them)
    ctx.save()
    ctx.translate(r + (rider.x - at.x) * scale, r - (rider.z - at.z) * scale)
    if (this.large) ctx.rotate(-heading)
    if (this.large) ctx.scale(1.5, 1.5)
    ctx.beginPath()
    ctx.moveTo(0, -7)
    ctx.lineTo(5, 6)
    ctx.lineTo(0, 3)
    ctx.lineTo(-5, 6)
    ctx.closePath()
    ctx.fillStyle = '#8ef2a0'
    ctx.fill()
    ctx.restore()

    ctx.beginPath()
    if (this.large) ctx.roundRect(0.5, 0.5, s - 1, s - 1, 14)
    else ctx.arc(r, r, r - 1, 0, Math.PI * 2)
    ctx.strokeStyle = 'rgba(255,255,255,0.22)'
    ctx.lineWidth = 1
    ctx.stroke()

    // what a click does, said on the map itself: nobody guesses shift-click
    if (this.large) {
      ctx.font = '600 11px -apple-system, system-ui, sans-serif'
      const hint = matchMedia('(pointer: coarse)').matches ? 'tap: destination · double-tap: go there'
        : 'click: set destination · double-click: go there · wheel: zoom'
      const w = ctx.measureText(hint).width
      ctx.fillStyle = 'rgba(12,14,18,0.66)'
      ctx.beginPath()
      ctx.roundRect(s / 2 - w / 2 - 10, s - 30, w + 20, 20, 10)
      ctx.fill()
      ctx.fillStyle = 'rgba(255,255,255,0.86)'
      ctx.textAlign = 'center'
      ctx.textBaseline = 'middle'
      ctx.fillText(hint, s / 2, s - 20)
      ctx.textAlign = 'start'
    }
  }
}

export const MINIMAP_CSS = `
#minimap { position: fixed; right: 18px; top: 18px; border-radius: 50%; pointer-events: none;
  box-shadow: var(--shadow, 0 4px 18px rgba(0,0,0,.45)); outline: 2px solid var(--border, transparent); outline-offset: -1px; z-index: 4; }
#minimap.large { right: auto; top: 50%; left: 50%; transform: translate(-50%, -50%); border-radius: var(--radius, 14px); z-index: 6;
  pointer-events: auto; cursor: crosshair; touch-action: none; }
`
