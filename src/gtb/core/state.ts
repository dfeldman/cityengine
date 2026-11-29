/** GTB save state: defaults, localStorage save/load, ?gtbreset=1 and ?gtbdone=story1,story2 debug params. */
import type { GtbState } from '../api.ts'

export const SAVE_KEY = 'gtb.save.v1'
export const START_MONEY = 50

export function defaultState(starterBike: string): GtbState {
  return {
    money: START_MONEY, respect: 0, stars: 0, bike: starterBike, garage: [], done: [], collected: [], rel: {}, flags: {}, items: [],
    stats: { bikesStolen: 0, timesBusted: 0, timesExhausted: 0, metres: 0, croissants: 0, maxStars: 0, bellsRung: 0, missionsFailed: 0, moneyEarned: 0, cheatsUsed: 0 },
    texts: [],
  }
}

/** a fresh state when there is no (valid) save or ?gtbreset=1; `fresh` = no save was found (show the welcome) */
export function loadState(storage: Storage | null, search: string, starterBike: string): { state: GtbState; fresh: boolean } {
  const q = new URLSearchParams(search)
  const base = defaultState(starterBike)
  let state = base, fresh = true
  if (q.get('gtbreset') !== '1') {
    try {
      const raw = storage?.getItem(SAVE_KEY)
      if (raw) {
        const s = JSON.parse(raw) as Partial<GtbState>
        state = { ...base, ...s, stats: { ...base.stats, ...(s.stats ?? {}) }, rel: { ...(s.rel ?? {}) }, flags: { ...(s.flags ?? {}) } }
        fresh = false
      }
    } catch (e) { console.warn('gtb: save unreadable, starting fresh', e) }
  }
  const done = q.get('gtbdone')
  if (done) for (const id of done.split(',').map(s => s.trim()).filter(Boolean)) if (!state.done.includes(id)) state.done.push(id)
  if (done) fresh = false
  // a corrupt / hand-edited save must not make money NaN or `.includes` throw every frame
  if (!Number.isFinite(state.money)) state.money = base.money
  if (!Number.isFinite(state.respect)) state.respect = 0
  for (const k of ['garage', 'done', 'collected', 'items', 'texts'] as const) if (!Array.isArray(state[k])) (state as unknown as Record<string, unknown[]>)[k] = []
  if (typeof state.bike !== 'string') state.bike = starterBike
  delete state.flags.__noReward
  state.stars = 0
  return { state, fresh }
}

export function saveState(storage: Storage | null, s: GtbState): void {
  try { storage?.setItem(SAVE_KEY, JSON.stringify({ ...s, stars: 0, texts: s.texts.slice(-60) })) } catch { /* private mode / full */ }
}
