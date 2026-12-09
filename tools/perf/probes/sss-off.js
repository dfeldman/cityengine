(() => {
  const W = window; W.__sssOff = { forced: 0, frames: 0, pp: 0 }
  let list = []
  s.onBeforeRenderObservable.add(() => {
    const st = W.__sssOff; st.frames++
    if (st.frames % 60 === 1) list = s.materials.filter((m) => m.subSurface)
    for (const m of list) if (m.subSurface.isScatteringEnabled) { m.subSurface.isScatteringEnabled = false; st.forced++ }
    if (s.prePassRenderer?.enabled) st.pp++
  })
  return { prepassBefore: !!s.prePassRenderer?.enabled, sss: s.materials.filter((m) => m.subSurface?.isScatteringEnabled).map((m) => m.name) }
})()
