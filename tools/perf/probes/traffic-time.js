// time inside the traffic sim for 5 s: each method's inclusive ms a frame (wrapping stops V8 inlining them, so the totals run high —
// read the shares), plus the vehicle count and the per-frame update total
(async () => {
  const t = window.__traffic.traffic, P = Object.getPrototypeOf(t)
  const names = ['update', 'drive', 'mayEnter', 'move', 'populate', 'lanes', 'occupancy', 'boxOf', 'sweep', 'choose', 'setTransit', 'hidden', 'cluster', 'tailIn', 'passLane', 'riderSpan', 'otherLevel', 'levelOf', 'halfLen', 'toGo', 'endNode', 'blindAlley', 'rechoose', 'roomThrough']
  const acc = {}, calls = {}, orig = {}
  for (const n of names) if (typeof P[n] === 'function') {
    orig[n] = P[n]; acc[n] = 0; calls[n] = 0
    P[n] = function (...a) { const s = performance.now(); try { return orig[n].apply(this, a) } finally { acc[n] += performance.now() - s; calls[n]++ } }
  }
  const f0 = calls.update
  await new Promise((r) => setTimeout(r, 5000))
  for (const n in orig) P[n] = orig[n]
  const frames = calls.update - f0 || 1
  const rows = Object.keys(acc).filter((n) => calls[n]).sort((a, b) => acc[b] - acc[a]).map((n) => `${n} ${(acc[n] / frames).toFixed(2)}ms ${Math.round(calls[n] / frames)}/f`)
  return { frames, vehicles: t.vehicles.length, trams: t.trams.size, streets: t.streets?.length, rows }
})()
