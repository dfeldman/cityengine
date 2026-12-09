(() => {
  const anc = (m) => { let p = m; while (p) { if (/player|riderBike/i.test(p.name)) return p.name; p = p.parent } return null }
  const rm = s.meshes.filter((m) => anc(m))
  window.__rm = rm
  return { n: rm.length, prepass: !!s.prePassRenderer?.enabled, sss: s.materials.filter((m) => m.subSurface?.isScatteringEnabled).map((m) => m.name),
    meshes: rm.map((m) => [m.name, m.getTotalVertices(), m.morphTargetManager?.numTargets ?? 0, m.skeleton ? 'sk' : '', m.isEnabled() ? 1 : 0, m.material?.getClassName?.()]).slice(0, 40) }
})()
