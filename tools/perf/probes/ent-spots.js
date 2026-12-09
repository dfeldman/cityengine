/* evalend probe: act spots (shown, nearest, hotspots) with floor y and probe tops, keyed by x,z */ (() => {
  const st = window.__entertainers?.()
  if (!st) return null
  const out = {}
  for (const s of [...st.shown, ...st.nearest, ...st.hot]) out[`${Math.round(s.x * 10) / 10},${Math.round(s.z * 10) / 10}`] = { act: s.act, y: Math.round(s.y * 1000) / 1000, tops: s.tops ?? null }
  return { drawn: st.drawn, checks: st.checks ?? null, spots: out }
})()
