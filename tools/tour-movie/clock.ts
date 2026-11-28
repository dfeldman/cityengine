/**
 * THE STEPPED CLOCK, injected into the page before anything else loads (Playwright addInitScript).
 *
 * Until `__movie.start()` the page runs normally — loading, streaming and the first frames all happen in real time.
 * After it, `requestAnimationFrame` callbacks are held in a queue and run only when the tool calls `__movie.step(ms)`,
 * and the page's clocks (`performance.now`, `Date.now`, the rAF timestamp) move on by EXACTLY `ms` per step. So every
 * frame of the film is the game advanced by the same slice of time, however long the machine took to draw it: no
 * dropped frames, no hitches, no slow motion.
 *
 * Inside a step the clocks still run at real speed (base + real ms since the step began), not frozen: the game has
 * per-frame work budgets that read `performance.now()`, and a frozen clock would make them unbounded (or hang a
 * spin-wait). The game reads its frame time at the top of the frame, so its dt is the step to within microseconds.
 *
 * Also stubs Vite's HMR socket (see tools/route-movie.ts: a lazily optimised dep full-reloads the page mid-ride).
 * `settings` is written to localStorage['cycledash.settings'] (src/ui/settings.ts) before the game reads it.
 */
export function clockShim(settings: Record<string, unknown>): string {
  return `(() => {
  const W = window.WebSocket
  window.WebSocket = function (url, protocols) {
    const p = Array.isArray(protocols) ? protocols : protocols ? [protocols] : []
    if (p.includes('vite-hmr')) return { addEventListener() {}, removeEventListener() {}, send() {}, close() {}, readyState: 3 }
    return new W(url, protocols)
  }
  try {
    const KEY = 'cycledash.settings'
    // replaced, not merged: the profile persists (tour-movie.ts), so a merge would carry one run's --set into the next
    localStorage.setItem(KEY, JSON.stringify(${JSON.stringify(settings)}))
  } catch (e) {}

  const realPerf = performance.now.bind(performance)
  const realDate = Date.now
  const realRaf = window.requestAnimationFrame.bind(window)
  const realCancel = window.cancelAnimationFrame.bind(window)
  let stepped = false
  let base = 0          // virtual performance.now() at the start of the current step
  let realAtStep = 0    // real performance.now() when the current step began
  let dateOffset = 0    // virtual Date.now() - virtual performance.now()
  let nextId = 1
  let queue = []        // [id, callback]
  const vnow = () => base + (realPerf() - realAtStep)

  performance.now = () => stepped ? vnow() : realPerf()
  Date.now = () => stepped ? Math.round(vnow() + dateOffset) : realDate()
  window.requestAnimationFrame = (cb) => {
    if (!stepped) return realRaf(cb)
    const id = -(nextId++)
    queue.push([id, cb])
    return id
  }
  window.cancelAnimationFrame = (id) => {
    if (id < 0) queue = queue.filter((q) => q[0] !== id)
    else realCancel(id)
  }
  window.__movie = {
    start() {
      if (stepped) return
      base = realPerf(); realAtStep = base; dateOffset = realDate() - base
      stepped = true
    },
    /** advance the virtual clock by ms and run one frame's worth of rAF callbacks; returns how many ran */
    step(ms) {
      base += ms
      realAtStep = realPerf()
      const run = queue
      queue = []
      const t = base
      for (const [, cb] of run) { try { cb(t) } catch (e) { console.error('rAF callback failed', e) } }
      return run.length
    },
    /** the frame just drawn, read in the same task it was drawn in (no DOM overlay) */
    canvas(q) {
      const c = document.querySelector('canvas')
      return c ? c.toDataURL('image/jpeg', q) : null
    },
    get stepped() { return stepped },
  }
})()`
}
