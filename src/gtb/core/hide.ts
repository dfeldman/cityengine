/**
 * BLEND IN (owner, 2026-11-29: crashes and bikejacking are out, so mechanics "equally interesting and fun"): with the
 * Brigade after you, stop among a crowd of pedestrians with no officer in sight and pretend to be a tourist. Hold it
 * long enough and they lose you: a star off. Move, or let one come close, and the act is blown.
 * Pure: world + ui + a wanted-like system; the engine ticks it.
 */
import type { GtbUi, GtbWorld, XZ } from '../api.ts'

export const HIDE = {
  /** pedestrians within crowdM that make a crowd */
  crowd: 4, crowdM: 12,
  /** at or below this speed you are "stopped", m/s */
  stillMps: 0.6,
  /** no officer within this, m */
  clearM: 40,
  /** seconds of it per star lost */
  holdS: 6,
}

const ACTS = [
  'You study a café menu with the intensity of a man who has never seen soup.',
  'You join a walking tour. The guide is talking about Napoléon. You nod at Napoléon.',
  'You take a selfie with a pigeon. The pigeon looks more convincing than you.',
  'You pretend to queue for a boulangerie. The queue is real. The croissant will be too.',
  'You fold your arms and look at a statue as if you had opinions about bronze.',
]

export interface Hide {
  tick(dt: number): void
  /** 0–1 progress of the act now (HUD), null when not hiding */
  progress(): number | null
}

export function createHide(world: GtbWorld, ui: Pick<GtbUi, 'toast'>, w: {
  readonly stars: number
  set(n: number): void
  cops(): { at: XZ }[]
}, rand: () => number = Math.random): Hide {
  let t = 0, acting = false
  const d = (a: XZ, b: XZ): number => Math.hypot(a.x - b.x, a.z - b.z)

  function tick(dt: number): void {
    if (w.stars <= 0) { t = 0; acting = false; return }
    const me = world.pos()
    const crowd = world.walkers().filter(p => d(p.at, me) <= HIDE.crowdM).length
    const clear = w.cops().every(c => d(c.at, me) > HIDE.clearM)
    const ok = world.speed() <= HIDE.stillMps && crowd >= HIDE.crowd && clear
    if (!ok) {
      if (acting && t > 1) ui.toast(clear ? '🫥 The act is over.' : '🚨 An officer looks twice. The act is blown!', 2500)
      t = 0; acting = false
      return
    }
    if (!acting) { acting = true; ui.toast(`🫥 ${ACTS[Math.floor(rand() * ACTS.length)]}`, 4000) }
    t += dt
    if (t >= HIDE.holdS) {
      t = 0
      w.set(w.stars - 1)
      ui.toast(w.stars > 0 ? `🫥 They ride straight past. ★ −1 (${'★'.repeat(w.stars)} left — keep it up)` : '🫥 They ride straight past. Heat lost. Tourists everywhere, and you are one of them.', 4000)
      if (w.stars <= 0) acting = false
    }
  }
  return { tick, progress: () => (acting ? Math.min(1, t / HIDE.holdS) : null) }
}
