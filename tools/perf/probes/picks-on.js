(() => {
  const W = window, P = W.__pk = { t: 0, n: 0, max: 0, cur: 0, frames: [], by: {}, callers: {}, inPick: false }
  const o = s.pickWithRay.bind(s)
  s.pickWithRay = function (...a) {
    const st = (new Error().stack.split('\n')[2] || '').trim().replace(/\?[^:]*/, '').slice(-90)
    const t0 = performance.now(); P.inPick = true
    const h = o(...a)
    P.inPick = false
    const d = performance.now() - t0
    P.t += d; P.n++; P.cur += d; if (d > P.max) P.max = d
    const c = P.callers[st] ??= { n: 0, t: 0, max: 0 }; c.n++; c.t += d; if (d > c.max) c.max = d
    return h
  }
  let pr = Object.getPrototypeOf(s.meshes.find((m) => m.getTotalVertices && m.getTotalVertices() > 0))
  while (pr && !Object.prototype.hasOwnProperty.call(pr, 'intersects')) pr = Object.getPrototypeOf(pr)
  const oi = pr.intersects
  pr.intersects = function (...a) {
    if (!P.inPick) return oi.apply(this, a)
    const t0 = performance.now(); const r = oi.apply(this, a); const d = performance.now() - t0
    const k = this.name.replace(/[0-9_.:-]+$/g, '').slice(0, 40)
    const b = P.by[k] ??= { n: 0, t: 0, tris: 0 }; b.n++; b.t += d; b.tris = Math.max(b.tris, (this.getTotalIndices?.() ?? 0) / 3)
    return r
  }
  s.onAfterRenderObservable.add(() => { if (P.cur > 0) P.frames.push(P.cur); P.cur = 0 })
  return 'installed on ' + s.meshes.length + ' meshes'
})()
