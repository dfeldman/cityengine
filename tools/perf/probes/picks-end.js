(() => {
  const P = window.__pk, f = P.frames.slice().sort((a, b) => b - a)
  const top = (o, k, n) => Object.entries(o).sort((a, b) => b[1][k] - a[1][k]).slice(0, n).map(([name, v]) => [name, Math.round(v.t), v.n, Math.round(v.max ?? v.tris)])
  return { totalMs: Math.round(P.t), picks: P.n, maxPickMs: Math.round(P.max), framesWithPicks: f.length, worstFrames: f.slice(0, 10).map(Math.round), framesOver50: f.filter((v) => v > 50).length, framesOver100: f.filter((v) => v > 100).length,
    callers: top(P.callers, 't', 6), meshes: top(P.by, 't', 12) }
})()
