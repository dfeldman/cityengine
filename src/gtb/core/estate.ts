/** Properties (safehouses with income) and Easter eggs, wired into the runtime by a few lines in engine.ts. */
import type { Blip, GtbState, GtbUi, GtbWorld, LatLon, MenuItem, XZ } from '../api.ts'
import { INCOME_CAP_PERIODS, INCOME_PERIOD_S, PROPERTIES, propCash, propOwned, type PropertyDef } from '../content/properties.ts'
import { EGGS, EGG_MONEY, eggsFound, eggsHit } from '../content/eastereggs.ts'

const PROP_RADIUS = 10

export interface EstateDeps {
  ui: GtbUi
  state: GtbState
  resolve(p: LatLon): XZ
  addMoney(n: number): void
  save(): void
  hold(title: string, items: MenuItem[], footer?: string): Promise<number>
  sms(from: string, text: string): void
  radio(text: string): void
  clearHeat?(): void
}

/** pure: advance one property's income clock; returns the new carry and the € earned this step */
export function accrue(carry: number, dt: number, income: number, held: number): { carry: number; earned: number } {
  const cap = income * INCOME_CAP_PERIODS
  let c = carry + Math.max(0, dt), earned = 0
  while (c >= INCOME_PERIOD_S) { c -= INCOME_PERIOD_S; earned += income }
  if (held + earned > cap) earned = Math.max(0, cap - held)
  return { carry: c, earned }
}

export type BuyResult = 'ok' | 'owned' | 'locked' | 'poor'
export function buyProperty(s: GtbState, p: PropertyDef): BuyResult {
  if (propOwned(s, p.id)) return 'owned'
  if (p.unlocked && !p.unlocked(s)) return 'locked'
  if (s.money < p.price) return 'poor'
  s.money -= p.price
  s.flags[`prop_${p.id}`] = true
  s.flags[`propcash_${p.id}`] = 0
  return 'ok'
}

export function collectProperty(s: GtbState, id: string): number {
  const n = propCash(s, id)
  s.flags[`propcash_${id}`] = 0
  return n
}

export function createEstate(world: GtbWorld, d: EstateDeps) {
  const { ui, state } = d
  const carry = new Map<string, number>()
  const xz = new Map<string, XZ>()
  const at = (id: string, ll: LatLon): XZ => { let p = xz.get(id); if (!p) { p = d.resolve(ll); xz.set(id, p) } return p }
  const eggXZ = new Map<string, XZ>()
  const nearP = (p: XZ, me: XZ): number => Math.hypot(p.x - me.x, p.z - me.z)

  async function visit(p: PropertyDef): Promise<void> {
    if (!propOwned(state, p.id)) {
      const ok = !p.unlocked || p.unlocked(state)
      const i = await d.hold(`${p.emoji} ${p.name}`, [{ label: ok ? 'Buy it' : 'Not available', detail: ok ? `Income €${p.income} / ${INCOME_PERIOD_S / 60} min. Also a safehouse.` : p.lockedText, price: p.price, disabled: !ok }], p.blurb)
      if (i !== 0) return
      const r = buyProperty(state, p)
      if (r === 'poor') ui.toast(`Not enough money (€${p.price}).`)
      else if (r === 'ok') {
        ui.toast(`🏠 You now own: ${p.name}. Welcome home. It is damp.`, 5000)
        const extra = p.onBuy?.(state); if (extra) ui.toast(extra, 5000)
        d.save()
      }
      return
    }
    const cash = propCash(state, p.id)
    const i = await d.hold(`🏠 ${p.name}`, [
      { label: 'Save game', detail: 'a safehouse is a safehouse' },
      { label: 'Collect income', detail: cash ? `€${cash} waiting` : 'nothing yet', disabled: cash <= 0 },
      { label: 'Sleep', detail: 'refills your energy, clears the heat' },
    ], p.blurb)
    if (i === 0) { d.save(); ui.toast('💾 Game saved.') }
    else if (i === 1) { const n = collectProperty(state, p.id); if (n > 0) { d.addMoney(n); ui.toast(`💶 Collected €${n}`); d.save() } }
    else if (i === 2) {
      (world as unknown as { refillEnergy?(): void }).refillEnergy?.()
      d.clearHeat?.()
      d.save()
      ui.toast('😴 You sleep. The pigeons judge you. Energy full.')
    }
  }

  return {
    tick(dt: number): void {
      for (const p of PROPERTIES) {
        if (!propOwned(state, p.id)) continue
        const held = propCash(state, p.id)
        const r = accrue(carry.get(p.id) ?? 0, dt, p.income, held)
        carry.set(p.id, r.carry)
        if (r.earned > 0) {
          state.flags[`propcash_${p.id}`] = held + r.earned
          if (held === 0) d.sms('Agence Immo', p.payText)
        }
      }
    },
    /** the L action near a property, or null */
    action(me: XZ): { text: string; run: () => Promise<void> } | null {
      for (const p of PROPERTIES) {
        const owned = propOwned(state, p.id)
        if (!owned && p.unlocked && !p.unlocked(state) && !p.lockedText) continue
        if (nearP(at(p.id, p.at), me) > PROP_RADIUS) continue
        const cash = propCash(state, p.id)
        return { text: owned ? `L — ${p.name} (safehouse${cash ? `, €${cash} to collect` : ''})` : `L — ${p.name} (€${p.price})`, run: () => visit(p) }
      }
      return null
    },
    blips(): Blip[] {
      return PROPERTIES.filter(p => propOwned(state, p.id) || !p.unlocked || p.unlocked(state)).map(p => propOwned(state, p.id)
        ? { id: `prop:${p.id}`, at: at(p.id, p.at), colour: '#3ddc6a', glyph: '🏠' }
        : { id: `prop:${p.id}`, at: at(p.id, p.at), colour: '#9aa0a6', glyph: '€' })
    },
    /** Easter eggs: call every frame (a handful of distance checks) */
    tickEggs(me: XZ): void {
      if (!eggXZ.size) for (const e of EGGS) eggXZ.set(e.id, d.resolve(e.at))
      const spots = EGGS.map(e => ({ id: e.id, x: eggXZ.get(e.id)!.x, z: eggXZ.get(e.id)!.z }))
      for (const id of eggsHit(me, spots, state)) {
        const e = EGGS.find(x => x.id === id)!
        state.flags[`egg_${id}`] = true
        d.addMoney(EGG_MONEY)
        ui.toast(`${e.text}  (+€${EGG_MONEY}, ${eggsFound(state)}/${EGGS.length})`, 6000)
        if (e.jm) d.radio(e.jm)
        d.save()
      }
    },
    rows(): [string, string][] {
      return [['Easter eggs', `${eggsFound(state)}/${EGGS.length}`], ['Properties', `${PROPERTIES.filter(p => propOwned(state, p.id)).length}/${PROPERTIES.length}`]]
    },
  }
}
