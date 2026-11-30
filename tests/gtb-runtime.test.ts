import { describe, expect, it } from 'vitest'
import type { BikeTheft, DialogueLine, GtbUi, GtbWorld, Markers, MissionDef, NpcDef, WantedSystem, XZ } from '../src/gtb/api.ts'
import { createRuntimeWith, ZOE_BIKE, ZOE_LOOK, type GtbContent } from '../src/gtb/core/engine.ts'
import { defaultState } from '../src/gtb/core/state.ts'

const settle = (): Promise<void> => new Promise(r => setTimeout(r, 0))

function fakes(missions: MissionDef[], npcs: Record<string, NpcDef> = {}, answers: number[] = [], over: { line?: GtbUi['line']; bikes?: Partial<BikeTheft>; world?: Record<string, unknown>; markers?: Partial<Markers>; storage?: Storage } = {}) {
  const w = { pos: { x: 0, z: 0 } as XZ, t: 0, held: false }
  const world = {
    scene: null as never,
    pos: () => w.pos, heading: () => 0, speed: () => 5, time: () => w.t, travelled: () => 0,
    toLocal: (ll: { lat: number; lon: number }) => ({ x: (ll.lon - 2.332) * 73000, z: (ll.lat - 48.8605) * 111000 }), toLatLon: () => ({ lat: 0, lon: 0 }), snap: (p: XZ) => p,
    routeLength: () => null, routePath: () => null, randomStreetPoint: () => null, placeName: () => 'somewhere', groundY: () => 0,
    setWaypoint() {}, waypointDistance: () => null, setSpeedFactor() {}, halt() {}, hold(on: boolean) { w.held = on }, teleport() {},
    setBikeColour() {}, walkers: () => [], cars: () => [], setBlips() {}, banner() {}, note() {}, action() {}, paused: () => false,
  } satisfies GtbWorld
  Object.assign(world, over.world ?? {})
  const splashes: string[] = []
  const lines: string[] = []
  const subs: string[] = []
  const ui: GtbUi = {
    hud() {}, closeDialogue() {}, toast() {}, closePhone() {}, phone() {}, phoneOpen: () => false, busy: () => false,
    line(l: DialogueLine) { lines.push(l.text); return over.line ? over.line(l) : Promise.resolve(l.choices ? (answers.shift() ?? 0) : -1) },
    splash(kind, title, sub) { splashes.push(`${kind}:${title}`); subs.push(sub ?? ''); return Promise.resolve() },
    menu: () => Promise.resolve(-1), stats: () => Promise.resolve(),
  }
  const h = { move() {}, setVisible() {}, remove() {} }
  const markers: Markers = { beacon: () => h, npc: () => h, bike: () => h, croissant: () => h, police: () => h, rider: () => h, scooter: () => h, tick() {}, ...over.markers }
  const wanted: WantedSystem = { stars: 0, set() {}, add() {}, clear() {}, tick() {}, onBusted: null, fading: () => 0 }
  const bikes: BikeTheft = { tick() {}, nearest: () => null, steal: () => null, spawnTarget: () => 't', remove() {}, leave() {}, ...over.bikes }
  const content: GtbContent = {
    missions, npcs, bikes: [{ id: 'starter', name: 'Starter', blurb: '', speed: 1, frame: '#fff', accent: '#000', value: 0, rarity: 0, heat: 0 }],
    starterBike: 'starter', shop: [], radio: [], cheats: [], croissants: [], busted: ['b'], stranger: [], quips: ['q'],
  }
  const state = defaultState('starter')
  const rt = createRuntimeWith(world as GtbWorld, { ui, markers, wanted, bikes, state, fresh: false, content, rand: () => 0.5, storage: over.storage })
  const step = async (n = 1, dt = 0.5): Promise<void> => { for (let i = 0; i < n; i++) { w.t += dt; rt.tick(dt); await settle() } }
  return { w, rt, state, splashes, subs, lines, step, ui }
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
    await f.step(40)   // 10 s × TIME_SLACK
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

  it('a fire-and-forget ctx.radio rejected by an abort is not an unhandled rejection; the reason is capitalised', async () => {
    const unhandled: unknown[] = []
    const on = (e: unknown): void => { unhandled.push(e) }
    process.on('unhandledRejection', on)
    try {
      const f = fakes([mission('void', async ctx => { void ctx.radio('jm', 'never ends'); await ctx.goTo({ x: 500, z: 0 }) })], {}, [],
        { line: () => new Promise<number>(() => {}) })
      const done = f.rt.start('void')
      await f.step(3)
      f.rt.fail('the courier spotted you!')
      await done
      await f.step(2)
      await new Promise(r => setTimeout(r, 10))
      expect(unhandled).toEqual([])
      expect(f.subs).toContain('The courier spotted you!')
    } finally { process.off('unhandledRejection', on) }
  })

  it('a mission that sets flags.__noReward is not paid the runner reward again, and the flag is cleared', async () => {
    const f = fakes([mission('self', async ctx => { ctx.reward(40); ctx.state.flags.__noReward = true })])
    const done = f.rt.start('self')
    await f.step(3)
    await done
    expect(f.state.done).toContain('self')
    expect(f.state.money).toBe(50 + 40)
    expect(f.state.flags.__noReward).toBeUndefined()
  })

  it('NaN money changes are ignored', async () => {
    const f = fakes([mission('nan', async ctx => { ctx.reward(NaN, NaN) })])
    const done = f.rt.start('nan')
    await f.step(3)
    await done
    expect(f.state.money).toBe(150)
    expect(f.state.respect).toBe(5)
  })

  it('does not offer the bike just left behind straight back', async () => {
    const parked = new Map<string, { id: string; bike: { id: string; name: string; blurb: string; speed: number; frame: string; accent: string; value: number; rarity: number; heat: number }; at: XZ }>()
    const def = { id: 'starter', name: 'Starter', blurb: '', speed: 1, frame: '#fff', accent: '#000', value: 0, rarity: 1, heat: 0 }
    parked.set('p1', { id: 'p1', bike: { ...def, id: 'starter', name: 'The Golden Thing' }, at: { x: 1001, z: 0 } })
    const f = fakes([], {}, [], { bikes: {
      nearest: () => { const b = [...parked.values()][0]; return b ? { ...b } : null },
      steal: id => { const b = parked.get(id); parked.delete(id); return b ? { ...b } : null },
      leave: ((p: XZ) => { parked.set('left', { id: 'left', bike: def, at: p }); return 'left' }) as BikeTheft['leave'],
    } })
    f.w.pos = { x: 1000, z: 0 }   // away from the fake shops (every place resolves to 0,0)
    await f.step(3)   // past the title screen
    expect(f.rt.actionText()).toBe('L — Steal The Golden Thing')
    expect(f.rt.interact()).toBe(true)
    await f.step(1)
    expect(f.rt.actionText()).toBeNull()
    await f.step(8)   // 4 s later, but still beside it
    expect(f.rt.actionText()).toBeNull()
    f.w.pos = { x: 1020, z: 0 }
    await f.step(1)
    expect(f.rt.actionText()).toBe('L — Steal Starter')
  })

  it('a lead:zoe mission dresses the rider as Zoé on her fixie, and gives JM back at the end', async () => {
    const dressed: unknown[] = [], colours: string[] = [], speeds: number[] = []
    const world = { dressRider: (l: unknown) => dressed.push(l), setBikeColour: (f: string) => colours.push(f), setSpeedFactor: (f: number) => speeds.push(f) }
    const zoe = { ...mission('zoe1', ctx => ctx.wait(1)), lead: 'zoe' as const }
    const f = fakes([zoe], {}, [], { world })
    const done = f.rt.start('zoe1')
    await f.step(1)
    expect(dressed).toEqual([ZOE_LOOK])
    expect(speeds.at(-1)).toBeCloseTo(ZOE_BIKE.speed)
    expect(colours.at(-1)).toBe(ZOE_BIKE.frame)
    await f.step(4)
    await done
    expect(f.state.done).toContain('zoe1')
    expect(dressed).toEqual([ZOE_LOOK, null])
    expect(speeds.at(-1)).toBe(1)
    expect(colours.at(-1)).toBe('#fff')
    expect(f.state.bike).toBe('starter')
    expect(f.splashes.slice(0, 2)).toEqual(['zoe:ZOÉ', 'title:zoe1'])
  })

  it('ctx.setLead switches mid-mission and a failed mission still restores JM', async () => {
    const dressed: unknown[] = []
    const f = fakes([mission('swap', async ctx => { ctx.setLead('zoe'); await ctx.wait(1); ctx.fail('nope') })], {}, [], { world: { dressRider: (l: unknown) => dressed.push(l) } })
    const done = f.rt.start('swap')
    await f.step(5)
    await done
    expect(dressed).toEqual([ZOE_LOOK, null])
    expect(f.state.done).not.toContain('swap')
  })

  it('free-roam character switch: the lead and dress persist through a story mission; side missions follow the lead', async () => {
    const dressed: unknown[] = []
    const js = mission('js', ctx => ctx.wait(1))
    const zs = { ...mission('zs', ctx => ctx.wait(1)), lead: 'zoe' as const }
    const st = { ...mission('st', ctx => ctx.wait(1)), kind: 'story' as const, at: { x: 5000, z: 0 } }
    const f = fakes([st, js, zs], {}, [], { world: { dressRider: (l: unknown) => dressed.push(l) } })
    expect(await f.rt.switchLead('zoe')).toBe(false)   // not before story6
    f.state.done.push('story6')
    await f.step(4)
    expect(f.rt.actionText()).toBe('L — Start: js')
    expect(await f.rt.switchLead('zoe')).toBe(true)
    expect(f.state.flags.roam_lead).toBe('zoe')
    expect(dressed.at(-1)).toEqual(ZOE_LOOK)
    await f.step(4)
    expect(f.rt.actionText()).toBe('L — Start: ZOÉ — zs')   // JM's side mission hidden as Zoé
    const done = f.rt.start('st')   // a JM story mission rides as JM, then Zoé again
    await f.step(1)
    expect(dressed.at(-1)).toBeNull()
    await f.step(4)
    await done
    expect(f.rt.lead()).toBe('zoe')
    expect(dressed.at(-1)).toEqual(ZOE_LOOK)
    expect(await f.rt.switchLead('jm')).toBe(true)
    expect(f.state.flags.roam_lead).toBe('jm')
    expect(dressed.at(-1)).toBeNull()
    f.state.done.push('story8')   // the break: no switching
    expect(await f.rt.switchLead('zoe')).toBe(false)
  })

  it('offers a retry after a story mission fails, and keeps a Next objective between missions', async () => {
    let tries = 0
    const m: MissionDef = { ...mission('s1', ctx => { tries++; if (tries === 1) ctx.fail('nope'); return ctx.goTo({ x: 100, z: 0 }) }), kind: 'story' }
    const f = fakes([m, { ...mission('s2', ctx => ctx.goTo({ x: 0, z: 500 })), kind: 'story', requires: ['s1'] }])
    const menus: string[] = []
    let hud: { objective: string | null } = { objective: null }
    f.ui.menu = (title) => { menus.push(title); return Promise.resolve(0) }
    f.ui.hud = (s) => { hud = s }
    const done = f.rt.start('s1')
    await f.step(2)
    await done
    await f.step(2)
    expect(menus).toContain('MISSION FAILED')
    expect(tries).toBe(2)
    expect(f.rt.running()).toBe('s1')
    f.w.pos = { x: 99, z: 0 }
    await f.step(3)
    expect(f.rt.running()).toBeNull()
    expect(f.state.done).toContain('s1')
    expect(hud.objective).toContain('Next: {s2}')
  })

  it('a companion rides along behind the player and is removed at mission end', async () => {
    const made: { who?: string; removed: boolean; at: XZ }[] = []
    const rider = (p: XZ, _c: string, who?: string) => {
      const r = { who, removed: false, at: { ...p } }
      made.push(r)
      return { move(q: XZ) { r.at = { ...q } }, setVisible() {}, remove() { r.removed = true } }
    }
    const f = fakes([mission('ride', async ctx => { ctx.companion('zoe'); await ctx.goTo({ x: 0, z: 100 }) })], {}, [], { markers: { rider } })
    const done = f.rt.start('ride')
    await f.step(2)
    expect(made.filter(m => m.who === 'zoe')).toHaveLength(1)
    for (let z = 0; z <= 60; z += 2) { f.w.pos = { x: 0, z }; await f.step(1, 0.4) }
    const zoe = made.find(m => m.who === 'zoe')!
    expect(zoe.removed).toBe(false)
    expect(zoe.at.z).toBeLessThan(60)
    expect(zoe.at.z).toBeGreaterThan(50)
    expect(Math.abs(zoe.at.x)).toBeGreaterThan(0.5)
    f.w.pos = { x: 0, z: 100 }
    await f.step(3)
    await done
    expect(zoe.removed).toBe(true)
  })

  it('a story NPC speaking in a mission gets a temporary scene partner the two-shot frames', async () => {
    const figs: { name: string; at: XZ; removed: boolean }[] = []
    const npc = (p: XZ, look: { name: string }) => {
      const r = { name: look.name, at: { ...p }, removed: false }
      figs.push(r)
      return { move() {}, setVisible() {}, remove() { r.removed = true } }
    }
    const shots: { mode: string; t: XZ | null }[] = []
    const brigitte = { id: 'brigitte', name: 'Brigitte', role: '', colour: '#f0f', emoji: '🧀', voice: '', home: { x: 900, z: 900 }, hub: () => ({ start: 'a', nodes: [] }), texts: [] } as unknown as NpcDef
    const f = fakes([mission('talk', async ctx => {
      await ctx.say('brigitte', 'Bonjour.')
      await ctx.say('jm', 'Salut.')
      await ctx.radio('brigitte', 'On the phone.')
      await ctx.goTo({ x: 0, z: 100 })
    })], { brigitte }, [], { markers: { npc }, world: { cinema: (mode: string, t: XZ | null) => shots.push({ mode, t }) } })
    const done = f.rt.start('talk')
    await f.step(2)
    expect(figs.filter(g => g.name === 'Brigitte')).toHaveLength(1)
    const g = figs[0]
    expect(Math.hypot(g.at.x, g.at.z)).toBeGreaterThan(2.4)
    expect(Math.hypot(g.at.x, g.at.z)).toBeLessThan(3.1)
    expect(g.at.x).toBeGreaterThan(0)   // front-right (heading 0 = +z, right = +x)
    expect(shots.some(s => s.mode === 'two-shot' && s.t && Math.hypot(s.t.x - g.at.x, s.t.z - g.at.z) < 0.01)).toBe(true)
    await f.step(12)
    expect(g.removed).toBe(true)
    f.w.pos = { x: 0, z: 100 }
    await f.step(3)
    await done
    expect(figs).toHaveLength(1)
  })

  it('a replayed mission changes no progress (done/money/flags)', async () => {
    const f = fakes([mission('rp', async ctx => { ctx.state.flags.rp_flag = true; ctx.state.rel.zoe = 3; await ctx.goTo({ x: 0, z: 100 }) })])
    f.state.done.push('rp')
    f.state.money = 50
    const before = JSON.stringify({ d: f.state.done, m: f.state.money, f: f.state.flags, r: f.state.rel })
    const done = f.rt.replay('rp')
    await f.step(2)
    f.w.pos = { x: 0, z: 100 }
    await f.step(4)
    await done
    // (challenges_day is the daily-challenge draw's own bookkeeping, made on the first free tick after the replay)
    const { challenges_day: _cd, ...flags } = f.state.flags; void _cd
    expect(JSON.stringify({ d: f.state.done, m: f.state.money, f: flags, r: f.state.rel })).toBe(before)
    expect(f.splashes).toContain('passed:REPLAY COMPLETE')
    expect(f.splashes).not.toContain('passed:MISSION PASSED')
  })

  it('busted during the title cards fails the mission with that reason and never starts its script', async () => {
    let ran = false
    const f = fakes([mission('tc', async ctx => { ran = true; await ctx.wait(1) })])
    let endSplash: () => void = () => {}
    f.ui.splash = (kind, title, sub) => { f.splashes.push(`${kind}:${title}`); f.subs.push(sub ?? ''); return kind === 'title' ? new Promise<void>(r => { endSplash = r }) : Promise.resolve() }
    const done = f.rt.start('tc')
    await f.step(1)
    f.rt.fail('VERBALISÉ.')
    endSplash()
    await done
    await f.step(1)
    expect(ran).toBe(false)
    expect(f.subs.at(f.splashes.indexOf('failed:MISSION FAILED'))).toBe('VERBALISÉ.')
  })

  it('a replay restores roam_lead before picking the lead, keeps earned achievements, and autosaves the restored state', async () => {
    const mem = new Map<string, string>()
    const storage = { getItem: (k: string) => mem.get(k) ?? null, setItem: (k: string, v: string) => { mem.set(k, v) } } as unknown as Storage
    const st = { ...mission('st', async ctx => {
      ctx.state.flags.roam_lead = 'jm'; ctx.state.stats.bikesStolen = 1; ctx.state.money += 999
      await ctx.goTo({ x: 0, z: 100 })
    }), kind: 'story' as const }
    const f = fakes([st], {}, [], { storage })
    f.state.done.push('st', 'story6')
    expect(await f.rt.switchLead('zoe')).toBe(true)
    const done = f.rt.replay('st')
    await f.step(130)   // past an autosave (60 s) and an achievement check
    expect(f.state.flags.ach_gtb).toBe(true)
    const saved = JSON.parse(mem.get('gtb.save.v1')!)
    expect(saved.money).toBe(50)
    expect(saved.flags.roam_lead).toBe('zoe')
    f.w.pos = { x: 0, z: 100 }
    await f.step(3)
    await done
    expect(f.state.flags.roam_lead).toBe('zoe')
    expect(f.rt.lead()).toBe('zoe')
    expect(f.state.money).toBe(50)
    expect(f.state.stats.bikesStolen).toBe(0)
    expect(f.state.flags.ach_gtb).toBe(true)   // not re-earned (a second toast) later
  })
})
