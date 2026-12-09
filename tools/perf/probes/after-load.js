// fps in the 60 s after the loading screen goes (window.__startHold appears then), in 10 s slices, and frames over 100 ms
(async () => {
  while (!window.__startHold) await new Promise((r) => setTimeout(r, 100))
  const t0 = performance.now(), slices = [0, 0, 0, 0, 0, 0], long = [0, 0, 0, 0, 0, 0]
  let last = t0
  await new Promise((done) => { const f = (t) => { const k = Math.floor((t - t0) / 10000); if (k >= 6) return done(); slices[k]++; if (t - last > 100) long[k]++; last = t; requestAnimationFrame(f) }; requestAnimationFrame(f) })
  return { held: window.__startHold.ms, fps: slices.map((n) => +(n / 10).toFixed(1)), over100: long, avg: +(slices.reduce((a, b) => a + b) / 60).toFixed(1) }
})()
