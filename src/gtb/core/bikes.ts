/**
 * BIKE THEFT: ~8–12 parked bikes kept alive 60–250 m from the rider at kerbside points, chosen by rarity; those
 * further than 350 m despawn. Mission targets (spawnTarget) stay until stolen or removed.
 */
import type { BikeDef, BikeTheft, GtbWorld, GtbState, MarkerHandle, Markers, ParkedBike, XZ } from '../api.ts'
import { BIKES } from '../content/bikes.ts'

export const BIKE_TUNE = { minCount: 8, maxCount: 12, near: 60, far: 250, despawn: 350, kerb: 2.5, interval: 1 }

interface Entry extends ParkedBike { h: MarkerHandle; target: boolean }

/** the engine's standing bike (world.standingBike / swapBike) as a marker */
type EngineBike = { move(s: { x: number; z: number; heading: number }): void; remove(): void }
const asMarker = (e: EngineBike, heading: number): MarkerHandle => ({
  move: (p, h) => e.move({ x: p.x, z: p.z, heading: h ?? heading }),
  setVisible: () => {},
  remove: () => e.remove(),
})

export function createBikeTheft(world: GtbWorld, markers: Markers, _state: GtbState): BikeTheft {
  const list: Entry[] = []
  let seq = 0
  let timer = 0

  const def = (id: string): BikeDef | undefined => BIKES.find(b => b.id === id)

  function pick(): BikeDef | null {
    const pool = BIKES.filter(b => b.rarity > 0)
    const total = pool.reduce((s, b) => s + b.rarity, 0)
    if (!pool.length || total <= 0) return null
    let r = Math.random() * total
    for (const b of pool) { r -= b.rarity; if (r <= 0) return b }
    return pool[pool.length - 1]
  }

  /** kerbside position + street heading for a snapped point */
  const kerbOf = (world as GtbWorld & { kerb?(p: XZ, side: number): { at: XZ; heading: number } | null }).kerb
  function kerb(p: XZ): { at: XZ; heading: number } | null {
    if (kerbOf) {
      // the engine knows the street's width: just off the carriageway, either side; parked along the kerb
      const k = kerbOf.call(world, p, Math.random() < 0.5 ? 1 : -1)
      return k ? { at: k.at, heading: k.heading + (Math.random() < 0.5 ? 0 : Math.PI) } : null
    }
    const q = world.snap({ x: p.x + 4, z: p.z + 2 })
    const r = world.snap({ x: p.x - 4, z: p.z - 2 })
    let dx = 0, dz = 0
    // direction between two nearby snaps; fall back to a single offset probe
    if (q && r && Math.hypot(q.x - r.x, q.z - r.z) > 1) { dx = q.x - r.x; dz = q.z - r.z }
    const len = Math.hypot(dx, dz)
    if (len < 1) return { at: p, heading: Math.random() * Math.PI * 2 }
    dx /= len; dz /= len
    return { at: { x: p.x + dz * BIKE_TUNE.kerb, z: p.z - dx * BIKE_TUNE.kerb }, heading: Math.atan2(dx, dz) }
  }

  function place(b: BikeDef, p: XZ, target: boolean, exact = false): string {
    let k = exact ? { at: p, heading: Math.random() * Math.PI * 2 } : kerb(p) ?? (target ? { at: p, heading: 0 } : null)
    // a mission's target stays where its beacon and waypoint are: a kerb that snapped onto another street is refused
    if (target && k && Math.hypot(k.at.x - p.x, k.at.z - p.z) > 6) k = { at: p, heading: k.heading }
    if (!k) return ''
    const id = `bike${++seq}`
    // the engine's own bike, the model the player rides, upright and empty (render/standing-bikes.ts); the markers'
    // primitive one where there is no engine (the markers demo)
    const h = world.standingBike ? asMarker(world.standingBike({ x: k.at.x, z: k.at.z, heading: k.heading }, { frame: b.frame, accent: b.accent }), k.heading)
      : markers.bike(k.at, b.frame, b.accent, k.heading)
    list.push({ id, bike: b, at: k.at, heading: k.heading, target, h })
    return id
  }

  function remove(id: string): void {
    const i = list.findIndex(e => e.id === id)
    if (i < 0) return
    list[i].h.remove()
    list.splice(i, 1)
  }

  const sys: BikeTheft & { list(): unknown[] } = {
    tick(dt) {
      timer -= dt
      if (timer > 0) return
      timer = BIKE_TUNE.interval
      const me = world.pos()
      for (const e of list.slice()) {
        if (!e.target && Math.hypot(e.at.x - me.x, e.at.z - me.z) > BIKE_TUNE.despawn) remove(e.id)
      }
      const want = BIKE_TUNE.minCount + Math.floor(Math.random() * (BIKE_TUNE.maxCount - BIKE_TUNE.minCount + 1))
      let tries = 3   // a few per second at most
      while (list.filter(e => !e.target).length < want && tries-- > 0) {
        const b = pick()
        const p = world.randomStreetPoint(me, BIKE_TUNE.near, BIKE_TUNE.far)
        if (!b || !p) break
        place(b, p, false)   // '' when the spot is no kerb (a bridge, a footway): tried again next second
      }
    },
    nearest(p, r) {
      let best: Entry | null = null
      let bd = r
      for (const e of list) {
        const d = Math.hypot(e.at.x - p.x, e.at.z - p.z)
        if (d <= bd) { bd = d; best = e }
      }
      return best ? { id: best.id, bike: best.bike, at: best.at, heading: best.heading, target: best.target } : null
    },
    steal(id) {
      const e = list.find(x => x.id === id)
      if (!e) return null
      const out: ParkedBike = { id: e.id, bike: e.bike, at: e.at, heading: e.heading, target: e.target }
      remove(id)
      return out
    },
    spawnTarget(p, bikeId) {
      const b = def(bikeId) ?? BIKES[0]
      return place(b, p, true)
    },
    remove,
    /** debug: the parked bikes */
    list: () => list.map(e => ({ id: e.id, bike: e.bike.id, at: e.at, target: e.target })),
    /** returns the new parked bike's id ('' when none) — the engine keeps it from being offered straight back */
    leave(p, bikeId): string {
      const b = def(bikeId)
      if (!b) return ''
      return place(b, p, false) || place(b, p, false, true)   // at the kerb beside where it was left
    },
    adopt(e: EngineBike & { spot?: { x: number; z: number; heading: number } }, bikeId): string {
      const b = def(bikeId)
      if (!b) { e.remove(); return '' }
      const s = e.spot ?? { ...world.pos(), heading: 0 }
      const id = `bike${++seq}`
      list.push({ id, bike: b, at: { x: s.x, z: s.z }, heading: s.heading, target: false, h: asMarker(e, s.heading) })
      return id
    },
  }
  return sys
}
