import { describe, expect, it } from 'vitest'
import type { BikeTheft, DialogueLine, GtbUi, GtbWorld, Markers, MissionDef, NpcDef, WantedSystem, XZ } from '../src/gtb/api.ts'
import { createRuntimeWith, type GtbContent } from '../src/gtb/core/engine.ts'
import { defaultState } from '../src/gtb/core/state.ts'

const settle = (): Promise<void> => new Promise(r => setTimeout(r, 0))

function fakes(missions: MissionDef[], npcs: Record<string, NpcDef> = {}, answers: number[] = []) {
  const w = { pos: { x: 0, z: 0 } as XZ, t: 0, held: false }
  const world = {
    scene: null as never,
    pos: () => w.pos, heading: () => 0, speed: () => 5, time: () => w.t, travelled: () => 0,
    toLocal: () => ({ x: 0, z: 0 }), toLatLon: () => ({ lat: 0, lon: 0 }), snap: (p: XZ) => p,
    routeLength: () => null, routePath: () => null, randomStreetPoint: () => null, placeName: () => 'somewhere', groundY: () => 0,
    setWaypoint() {}, waypointDistance: () => null, setSpeedFactor() {}, halt() {}, hold(on: boolean) { w.held = on }, teleport() {},
    setBikeColour() {}, walkers: () => [], cars: () => [], setBlips() {}, banner() {}, note() {}, action() {}, paused: () => false,
  } satisfies GtbWorld
  const splashes: string[] = []
  const lines: string[] = []
  const ui: GtbUi = {
    hud() {}, closeDialogue() {}, toast() {}, closePhone() {}, phone() {}, phoneOpen: () => false, busy: () => false,
    line(l: DialogueLine) { lines.push(l.text); return Promise.resolve(l.choices ? (answers.shift() ?? 0) : -1) },
    splash(kind, title) { splashes.push(`${kind}:${title}`); return Promise.resolve() },
    menu: () => Promise.resolve(-1), stats: () => Promise.resolve(),
  }
  const h = { move() {}, setVisible() {}, remove() {} }
  const markers: Markers = { beacon: () => h, npc: () => h, bike: () => h, croissant: () => h, police: () => h, rider: () => h, scooter: () => h, tick() {} }
  const wanted: WantedSystem = { stars: 0, set() {}, add() {}, clear() {}, tick() {}, onBusted: null, fading: () => 0 }
  const bikes: BikeTheft = { tick() {}, nearest: () => null, steal: () => null, spawnTarget: () => 't', remove() {}, leave() {} }
  const content: GtbContent = {
    missions, npcs, bikes: [{ id: 'starter', name: 'Starter', blurb: '', speed: 1, frame: '#fff', accent: '#000', value: 0, rarity: 0, heat: 0 }],
    starterBike: 'starter', shop: [], radio: [], cheats: [], croissants: [], busted: ['b'], stranger: [], quips: ['q'],
  }
  const state = defaultState('starter')
  const rt = createRuntimeWith(world as GtbWorld, { ui, markers, wanted, bikes, state, fresh: false, content, rand: () => 0.5 })
  const step = async (n = 1, dt = 0.5): Promise<void> => { for (let i = 0; i < n; i++) { w.t += dt; rt.tick(dt); await settle() } }
  return { w, rt, state, splashes, lines, step }
}

const mission = (id: string, run: MissionDef['run']): MissionDef =>
  ({ id, title: id, giver: 'stranger', kind: 'side', at: { x: 0, z: 0 }, blurb: '', reward: { money: 100, respect: 5 }, run })

describe('GTB runtime', () => {
  it('passes a goTo mission when the rider reaches the place', async () => {
    const f = fakes([mission('go', ctx => ctx.goTo({ x: 100, z: 0 }))])
    const done = f.rt.start('go')
    await f.step(3)
    expect(f.rt.running()).toBe('go')
    f.w.pos = { x: 97, z: 0 }
    await f.step(2)
    await done
    expect(f.rt.running()).toBeNull()
    expect(f.state.done).toContain('go')
    expect(f.state.money).toBe(150)
    expect(f.splashes).toContain('passed:MISSION PASSED')
  })

  it('fails a timed goTo when the time runs out, and keeps it available', async () => {
    const f = fakes([mission('timed', ctx => ctx.goTo({ x: 100, z: 0 }, { timeLimit: 10 }))])
    const done = f.rt.start('timed')
    await f.step(25)
    await done
    expect(f.state.done).not.toContain('timed')
    expect(f.state.stats.missionsFailed).toBe(1)
    await f.step(1)
    expect(f.splashes).toContain('failed:MISSION FAILED')
  })

  it('talk() follows a tree, applies set/money, refuses what you cannot afford', async () => {
    let result = ''
    const tree = {
      start: 'a',
      nodes: [
        { id: 'a', who: 'jm' as const, text: (s: { money: number }) => `I have €${s.money}`, next: 'b', set: { seen: true } },
        { id: 'b', who: 'jm' as const, text: 'Buy?', choices: [
          { text: 'Yacht', money: -1000, next: 'c' },
          { text: 'Croissant', money: -5, set: { fed: 1 }, next: 'c', result: 'fed' },
        ] },
        { id: 'c', who: 'jm' as const, text: 'Done.' },
      ],
    }
    const f = fakes([mission('chat', async ctx => { result = await ctx.talk(tree) })], {}, [0, 1])
    const done = f.rt.start('chat')
    await f.step(3)
    await done
    expect(f.lines[0]).toBe('I have €50')
    expect(f.lines.some(l => l.includes("can't afford"))).toBe(true)
    expect(f.state.flags.seen).toBe(true)
    expect(f.state.flags.fed).toBe(1)
    expect(result).toBe('fed')
    expect(f.state.money).toBe(50 - 5 + 100)
  })
})
