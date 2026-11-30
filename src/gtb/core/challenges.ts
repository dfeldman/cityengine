/**
 * TODAY'S CHALLENGES: three small goals a day, picked from a pool by the date (the same three all day, new ones tomorrow),
 * each paid when done. A reason to try the systems the night of 2026-11-29 added (gigs, combos, segments, food, the bell,
 * blending in) and something to do between missions. Progress reads the lifetime counters in state.flags against their
 * value when the day's set was drawn (saved, so a reload keeps the day's progress). Pure: state + a reward callback.
 */
import type { GtbState } from '../api.ts'

export interface ChallengeDef {
  id: string
  /** what to do, shown on the phone */
  text: string
  /** the flag counter it reads (state.flags[key], a number), or a function of the state for the odd one */
  key: string | ((s: GtbState) => number)
  /** how much it must rise since the day's draw */
  need: number
  money: number
  respect: number
}

const crowns = (s: GtbState): number => Object.keys(s.flags).filter(k => k.startsWith('seg_kom_') && s.flags[k]).length

export const CHALLENGES: ChallengeDef[] = [
  { id: 'gigs2', text: 'Finish 2 street gigs', key: 'n_gigs', need: 2, money: 60, respect: 3 },
  { id: 'combo5', text: 'Bank a style combo of ×5 or more', key: 'combo5_seq', need: 1, money: 50, respect: 3 },
  { id: 'combos3', text: 'Bank 3 style combos', key: 'combo_seq', need: 3, money: 40, respect: 2 },
  { id: 'crown', text: 'Take a segment crown', key: crowns, need: 1, money: 90, respect: 5 },
  { id: 'food2', text: 'Eat at 2 street stands', key: 'n_food', need: 2, money: 25, respect: 1 },
  { id: 'bell2', text: 'Stop 2 Brigade officers with your bell', key: 'n_startle', need: 2, money: 70, respect: 4 },
  { id: 'blend1', text: 'Lose a star by blending into a crowd', key: 'n_blend', need: 1, money: 60, respect: 3 },
  { id: 'chance1', text: 'Take an unlocked bike before its owner is back', key: 'n_chance', need: 1, money: 40, respect: 2 },
  { id: 'km5', text: 'Ride 5 km', key: (s) => Math.floor((s.stats.metres ?? 0) / 1000), need: 5, money: 35, respect: 2 },
  { id: 'steal2', text: 'Steal 2 bikes', key: (s) => s.stats.bikesStolen, need: 2, money: 40, respect: 2 },
]

export const CHALLENGES_PER_DAY = 3

const counter = (s: GtbState, d: ChallengeDef): number => typeof d.key === 'function' ? d.key(s) : Number(s.flags[d.key] ?? 0)

/** a small deterministic hash of a string to 0..1 (the day's draw) */
function hash01(str: string): number {
  let h = 2166136261
  for (let i = 0; i < str.length; i++) { h ^= str.charCodeAt(i); h = Math.imul(h, 16777619) }
  return ((h >>> 0) % 100000) / 100000
}

export interface ChallengeRow { id: string; text: string; have: number; need: number; done: boolean; money: number }

export interface Challenges {
  /** call every second or so: draws the day's set, pays what was completed */
  tick(): void
  rows(): ChallengeRow[]
}

/** `day`: the date key (YYYY-MM-DD); `paid`: the payout (money, respect, the toast text) */
export function createChallenges(state: GtbState, day: () => string, paid: (money: number, respect: number, text: string) => void): Challenges {
  type Saved = { day: string; ids: string[]; base: Record<string, number>; done: string[] }
  const load = (): Saved | null => {
    const v = state.flags.challenges_day
    if (typeof v !== 'string') return null
    try { return JSON.parse(v) as Saved } catch { return null }
  }
  const save = (s: Saved): void => { state.flags.challenges_day = JSON.stringify(s) }

  function draw(d: string): Saved {
    const pool = [...CHALLENGES]
    const ids: string[] = []
    for (let i = 0; i < CHALLENGES_PER_DAY && pool.length; i++) {
      const k = Math.floor(hash01(`${d}#${i}`) * pool.length)
      ids.push(pool.splice(k, 1)[0].id)
    }
    const base: Record<string, number> = {}
    for (const id of ids) base[id] = counter(state, CHALLENGES.find(c => c.id === id)!)
    const s = { day: d, ids, base, done: [] as string[] }
    save(s)
    return s
  }
  // (a save from another version: ids no longer in the pool, or a malformed blob, simply redraws the day)
  const valid = (s: Saved | null): s is Saved => !!s && Array.isArray(s.ids) && Array.isArray(s.done) && !!s.base && s.ids.every(id => CHALLENGES.some(c => c.id === id))
  const current = (): Saved => { const d = day(); const s = load(); return valid(s) && s.day === d ? s : draw(d) }

  function rows(): ChallengeRow[] {
    const s = current()
    return s.ids.map(id => {
      const c = CHALLENGES.find(x => x.id === id)!
      const have = Math.max(0, Math.min(c.need, counter(state, c) - (s.base[id] ?? 0)))
      return { id, text: c.text, have, need: c.need, done: s.done.includes(id), money: c.money }
    })
  }

  function tick(): void {
    const s = current()
    let changed = false
    for (const r of rows()) {
      if (r.done || r.have < r.need) continue
      const c = CHALLENGES.find(x => x.id === r.id)!
      s.done.push(r.id); changed = true
      paid(c.money, c.respect, `🎯 CHALLENGE DONE — ${c.text}: +€${c.money}`)
    }
    if (changed) save(s)
  }

  return { tick, rows }
}
