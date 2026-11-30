/**
 * GTB PACING: never too long with nothing happening (owner, 2026-11-29: "there isn't enough frequent content; in
 * particular in the first 5 minutes there is a long gap of just straight cycling. GTA solves this with many frequent
 * activities including phone calls and side quests").
 *
 * Every line and toast is a beat (the engine stamps them). After a quiet stretch with nothing on screen the director
 * fills it: a phone call from content/calls.ts, or the next street event (core/ambient.ts) brought forward. In free
 * roam anything goes; on a mission's plain ride to somewhere ('travel') only calls marked 'any' and the travel-safe
 * street events; on a timed or tricky step, or wanted ('busy'), nothing.
 */
import type { PhoneCall } from '../content/calls.ts'
import type { AmbientMode } from './ambient.ts'

export const PACING = {
  /** seconds of nothing before the director steps in, per mode */
  quietS: { free: 28, travel: 32 },
  /** no call sooner than this after the last one, s */
  callGapS: 45,
  /** share of the quiet stretches given to a call when both a call and a street event could fill it */
  callShare: 0.55,
  /** nothing could fill it: look again this much later, s */
  retryS: 8,
}

export interface PacingDeps {
  now(): number
  mode(): AmbientMode
  /** game time of the last line or toast */
  lastBeat(): number
  /** nothing on screen that a call would talk over: no dialogue, menu or phone; the player is JM */
  canTalk(): boolean
  /** `engaged`: the rider is in the middle of a street event (one waiting to be reached does not hold a call back) */
  ambient: { readonly engaged: boolean; kick(): boolean }
  calls: readonly PhoneCall[]
  /** who the player is now (a call is for JM or for Zoé) */
  lead?(): 'jm' | 'zoe'
  done(missionId: string): boolean
  /** a mission is running or passed: an offer for it is stale */
  taken(missionId: string): boolean
  /** this call was made before (the save's flag) */
  made(callId: string): boolean
  /** play it (the engine: ring, lines, reward, offer, flag) */
  call(c: PhoneCall): Promise<void>
  rand?: () => number
}

export interface Pacing {
  tick(): void
  /** the calls that could ring now (debug / tests) */
  eligible(): PhoneCall[]
  readonly calling: boolean
  /** what held the last tick back (debug) */
  readonly why: string
}

export function createPacing(d: PacingDeps): Pacing {
  const rand = d.rand ?? Math.random
  let lastCall = -Infinity, snooze = -Infinity, calling = false, why = ''

  function eligible(): PhoneCall[] {
    const mode = d.mode()
    return d.calls.filter(c =>
      (c.when !== 'free' || mode === 'free')
      && (c.to ?? 'jm') === (d.lead?.() ?? 'jm')
      && (c.repeat || !d.made(c.id))
      && (c.after ?? []).every(id => d.done(id))
      && (!c.before || !d.done(c.before))
      && (!c.offer || !d.taken(c.offer)))
  }
  /** first-time calls before repeats, and a job offer a little ahead of chatter */
  function choose(cs: PhoneCall[]): PhoneCall | null {
    if (!cs.length) return null
    const fresh = cs.filter(c => !d.made(c.id))
    const pool = fresh.length ? fresh : cs
    const offers = pool.filter(c => c.offer)
    const from = offers.length && rand() < 0.4 ? offers : pool
    return from[Math.floor(rand() * from.length)]
  }
  function ring(c: PhoneCall): void {
    calling = true; lastCall = d.now()
    d.call(c).catch(e => console.warn('gtb: call', e)).finally(() => { calling = false })
  }

  function tick(): void {
    const now = d.now(), mode = d.mode()
    why = calling ? 'calling' : mode === 'busy' ? 'busy' : now < snooze ? 'snooze' : d.ambient.engaged ? 'event' : !d.canTalk() ? 'talk' : now - d.lastBeat() < PACING.quietS[mode] ? 'quiet' : 'fire'
    if (why !== 'fire') return
    const c = now - lastCall >= PACING.callGapS ? choose(eligible()) : null
    if (c && rand() < PACING.callShare) { ring(c); return }
    if (d.ambient.kick()) return
    if (c) { ring(c); return }
    snooze = now + PACING.retryS
  }

  return { tick, eligible, get calling() { return calling }, get why() { return why } }
}
