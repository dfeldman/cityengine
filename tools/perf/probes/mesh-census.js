/* --evalendfile: who the ~7k meshes are — by name prefix: total, enabled, active this frame, world matrix frozen,
   thin instances, always-active; scene flags that affect _evaluateActiveMeshes (2026-12-09) */
(() => {
  // `s` is the harness's scene
  const active = new Set(s.getActiveMeshes().data.slice(0, s.getActiveMeshes().length))
  const g = new Map()
  for (const m of s.meshes) {
    const k = (m.name || '?').replace(/[\d_:#.\-\s].*$/, '') || m.name.slice(0, 8)
    const r = g.get(k) ?? { n: 0, en: 0, act: 0, frozen: 0, thin: 0, always: 0, noVerts: 0, inst: 0 }
    r.n++
    if (m.isEnabled() && m.isVisible) r.en++
    if (active.has(m)) r.act++
    if (m.isWorldMatrixFrozen) r.frozen++
    if (m.thinInstanceCount) r.thin++
    if (m.alwaysSelectAsActiveMesh) r.always++
    if (!m.getTotalVertices || m.getTotalVertices() === 0) r.noVerts++
    if (m.getClassName() === 'InstancedMesh') r.inst++
    g.set(k, r)
  }
  const rows = [...g].sort((a, b) => b[1].n - a[1].n).slice(0, 40).map(([k, r]) => `${k.padEnd(22)} n${r.n} en${r.en} act${r.act} frz${r.frozen} thin${r.thin} alw${r.always} empty${r.noVerts} inst${r.inst}`)
  return `meshes ${s.meshes.length} active ${active.size} transformNodes ${s.transformNodes.length} octree ${!!s._selectionOctree} autoClear ${s.autoClear} freezeActive ${s._activeMeshesFrozen}\n` + rows.join('\n')
})()
