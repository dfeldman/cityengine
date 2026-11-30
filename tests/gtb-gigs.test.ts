import { describe, expect, it } from 'vitest'
import type { DialogueLine, GtbUi, GtbWorld, Markers, XZ } from '../src/gtb/api.ts'
import { GIG_KINDS, GIGS, createGigs, type GigKind } from '../src/gtb/core/gigs.ts'

/** a straight east-west street; randomStreetPoint puts everything min+10 m east of `near` */
function fx(answer = 0) {
  const w = { pos: { x: 0, z: 0 } as XZ, speed: 8, wp: null as XZ | null, held: 0 }
  const live = new Set<number>(); let n = 0
  const handles: { moved: XZ[] }[] = []
  const mk = () => { const id = n++; live.add(id); const m = { moved: [] as XZ[] }; handles.push(m); return { move: (p: XZ) => { m.moved.push(p) }, setVisible() {}, remove: () => { live.delete(id) } } }
  const world = {
    pos: () => w.pos, speed: () => w.speed, snap: (p: XZ) => p, hold: (on: boolean) => { if (on) w.held++ },
    routeLength: (a: XZ, b: XZ) => Math.hypot(a.x - b.x, a.z - b.z),
    routePath: (a: XZ, b: XZ, step = 5) => { const d = Math.hypot(b.x - a.x, b.z - a.z), k = Math.max(2, Math.ceil(d / step)); return Array.from({ length: k + 1 }, (_, i) => ({ x: a.x + (b.x - a.x) * i / k, z: a.z + (b.z - a.z) * i / k })) },
    randomStreetPoint: (nr: XZ, min: number) => ({ x: nr.x + min + 10, z: nr.z }),
    setWaypoint: (p: XZ | null) => { w.wp = p },
  } as unknown as GtbWorld
  const lines: DialogueLine[] = [], toasts: string[] = [], rewards: [number, number | undefined][] = []
  const ui = { line: (l: DialogueLine) => { lines.push(l); return Promise.resolve(l.choices ? answer : -1) }, toast: (t: string) => { toasts.push(t) }, busy: () => false } as unknown as GtbUi
  const markers = { beacon: mk, npc: mk, bike: mk, rider: mk, scooter: mk } as unknown as Markers
  const g = createGigs(world, ui, markers, { reward: (m, r) => { rewards.push([m, r]) }, rand: () => 0.3 })
  const run = (s: number, dt = 0.5): void => { for (let i = 0; i < s / dt; i++) g.tick(dt, 'free') }
  /** make `kind` the next offer, walk to the giver, accept */
  async function begin(kind: GigKind): Promise<void> {
    g.cancel(); g.offer(kind)
    expect(g.current()).toBe(kind)
    w.pos = { x: GIGS.spawnMinM + 10, z: 0 }; w.speed = 1   // the fake puts the giver at spawnMin+10
    const a = g.action(); expect(a).not.toBeNull()
    await a!.run()
    expect(g.engaged).toBe(true)
  }
  return { w, g, lines, toasts, rewards, run, live, begin }
}
const cleared = (f: ReturnType<typeof fx>): void => { expect(f.live.size).toBe(0); expect(f.w.wp).toBeNull(); expect(f.g.current()).toBeNull() }

describe('GTB gigs', () => {
  it('exports six kinds', () => { expect(GIG_KINDS.length).toBeGreaterThanOrEqual(6) })
  it('offers only in free mode; busy cancels an un-engaged offer', () => {
    const f = fx(); expect(f.g.offer()).toBe(true); expect(f.g.current()).not.toBeNull()
    f.g.tick(0.5, 'busy'); cleared(f)
    f.g.tick(0.5, 'travel'); expect(f.g.current()).toBeNull()
  })
  it('offer lapses after expireS; far away or fast riders get no action; Not now cancels', async () => {
    const f = fx(1); f.g.offer(); f.w.speed = 9; f.w.pos = { x: GIGS.spawnMinM + 10, z: 0 }; expect(f.g.action()).toBeNull()
    f.w.speed = 1; await f.g.action()!.run(); cleared(f)
    const g = fx(); g.g.offer(); g.run(GIGS.expireS + 2); cleared(g)
  })
  it('parcel: win pays by time left, fail on timeout', async () => {
    const f = await fx(); await f.begin('parcel'); f.run(5)
    f.w.pos = { x: f.w.wp!.x, z: 0 }; f.run(1)
    expect(f.rewards.length).toBe(1); expect(f.rewards[0][0]).toBeGreaterThan(30); cleared(f)
    const g = fx(); await g.begin('parcel'); g.run(GIGS.parcel.maxS + 2)
    expect(g.rewards).toEqual([]); cleared(g)
  })
  it('pickpocket: catching up wins, a slow rider loses him', async () => {
    const f = fx(); await f.begin('pickpocket'); f.w.pos = { x: f.w.pos.x + GIGS.pickpocket.headM - 3, z: 0 }; f.run(0.5)
    expect(f.rewards.length).toBe(1); cleared(f)
    const g = fx(); await g.begin('pickpocket'); g.run(120)
    expect(g.rewards).toEqual([]); cleared(g)
  })
  it('lost: find it, bring it back to the giver; timeout fails', async () => {
    const f = fx(); await f.begin('lost')
    const giverAt = { ...f.w.wp! }   // waypoint is the spot; the giver is where we stood
    const home = { ...f.w.pos }
    void giverAt
    f.w.pos = { ...f.w.wp! }; f.run(1)
    expect(f.rewards).toEqual([]); expect(f.g.engaged).toBe(true)
    f.w.pos = home; f.run(1)
    expect(f.rewards.length).toBe(1); cleared(f)
    const g = fx(); await g.begin('lost'); g.run(GIGS.lost.limitS + 2)
    expect(g.rewards).toEqual([]); cleared(g)
  })
  it('photo: stop at the viewpoint for the hold time; riding through fails', async () => {
    const f = fx(); await f.begin('photo'); f.w.pos = { ...f.w.wp! }; f.w.speed = 5; f.run(10)
    expect(f.rewards).toEqual([]); f.w.speed = 0.2; f.run(GIGS.photo.holdS - 1)
    expect(f.rewards).toEqual([]); f.run(2)
    expect(f.rewards.length).toBe(1); cleared(f)
    const g = fx(); await g.begin('photo'); g.w.speed = 8; g.run(GIGS.photo.limitS + 2)
    expect(g.rewards).toEqual([]); cleared(g)
  })
  it('slipstream: holding the band for 30 s wins; sitting still loses him', async () => {
    const f = fx(); await f.begin('slipstream')
    // follow a rider that moves mps along +x from the giver at x0
    const x0 = f.w.pos.x, c = GIGS.slipstream; let t = 0
    for (let i = 0; i < 400 && f.g.engaged; i++) { f.g.tick(0.25, 'free'); t += 0.25; f.w.pos = { x: x0 + c.mps * t - 10, z: 0 } }
    expect(f.rewards.length).toBe(1); cleared(f)
    const g = fx(); await g.begin('slipstream'); g.run(30)
    expect(g.rewards).toEqual([]); cleared(g)
  })
  it('sprint: reaching the target first wins; waiting loses', async () => {
    const f = fx(); await f.begin('sprint'); f.w.pos = { x: f.w.pos.x + GIGS.sprint.targetMin + 10, z: 0 }; f.run(0.5)
    expect(f.rewards.length).toBe(1); cleared(f)
    const g = fx(); await g.begin('sprint'); g.run(GIGS.sprint.limitS)
    expect(g.rewards).toEqual([]); cleared(g)
  })
  it('cake: a gentle ride wins; hard braking ruins it; timeout fails', async () => {
    const f = fx(); await f.begin('cake'); f.w.speed = 6; f.run(3)
    f.w.pos = { ...f.w.wp! }; f.run(0.5)
    expect(f.rewards.length).toBe(1); cleared(f)
    const g = fx(); await g.begin('cake'); g.w.speed = 8; g.run(2); g.w.speed = 0; g.run(1)
    expect(g.rewards).toEqual([]); cleared(g)
    const h = fx(); await h.begin('cake'); h.w.speed = 3; h.run(GIGS.cake.maxS + 2)
    expect(h.rewards).toEqual([]); cleared(h)
  })
  it('scooter: arriving first wins; waiting lets it win', async () => {
    const f = fx(); await f.begin('scooter'); f.w.pos = { x: f.w.pos.x + GIGS.scooter.minM + 10, z: 0 }; f.run(0.5)
    expect(f.rewards.length).toBe(1); cleared(f)
    const g = fx(); await g.begin('scooter'); g.run(GIGS.scooter.limitS)
    expect(g.rewards).toEqual([]); cleared(g)
  })
  it('tour: three slow arrivals win; riding through fast does not count; timeout fails', async () => {
    const f = fx(); await f.begin('tour')
    f.w.speed = 8; f.w.pos = { ...f.w.wp! }; f.run(2)
    expect(f.g.hud!()).toContain('stop 1/3'); f.w.speed = 2
    for (let i = 0; i < 3; i++) { f.w.pos = { ...f.w.wp! }; f.run(0.5) }
    expect(f.rewards.length).toBe(1); cleared(f)
    const g = fx(); await g.begin('tour'); g.w.speed = 8; g.w.pos = { ...g.w.wp! }; g.run(GIGS.tour.maxS + 2)
    expect(g.rewards).toEqual([]); cleared(g)
  })
})
