// Phase 5b estimate (2026-12-09): the ~3.4k static ground chunks (ground:occluder / ground:distant) are evaluated by
// _evaluateActiveMeshes every frame though ~80 are drawn. freeze: freezeWorldMatrix on them. cands: they leave the
// candidate list unless they were drawn in the last refresh (an upper bound for a cheap custom cull).
const pick = `s.meshes.filter((m) => m.name.startsWith('ground:') && !m.isWorldMatrixFrozen)`
export const phases = [
  { name: 'base', on: '', off: '' },
  { name: 'freeze', on: `W.__fz = ${pick}; for (const m of W.__fz) m.freezeWorldMatrix()`, off: `for (const m of W.__fz ?? []) m.unfreezeWorldMatrix()` },
  { name: 'cands', on: `
      let n = 0, list = s.meshes
      const refresh = () => { const act = new Set(s.getActiveMeshes().data.slice(0, s.getActiveMeshes().length))
        list = s.meshes.filter((m) => !m.name.startsWith('ground:') || act.has(m) || n % 120 === 0) }
      W.__cobs = s.onBeforeRenderObservable.add(() => { if (n++ % 30 === 0) refresh() })
      W.__gc ??= s.getActiveMeshCandidates; s.getActiveMeshCandidates = () => ({ data: list, length: list.length })`,
    off: `s.onBeforeRenderObservable.remove(W.__cobs); s.getActiveMeshCandidates = W.__gc` },
]
