// what "post off" saves, piece by piece (2026-12-09: SF post off = −8 ms GPU, with only grade + fxaa on the camera and the
// pre-pass kept on by the rider's subsurface skin)
const det = (n) => ({ name: `${n} off`, on: `const c = s.activeCamera; W.__pp = c._postProcesses.find((p) => p && p.name === '${n}'); if (W.__pp) c.detachPostProcess(W.__pp)`, off: `if (W.__pp) s.activeCamera.attachPostProcess(W.__pp)` })
export const phases = [
  { name: 'base', on: '', off: '' },
  { name: 'post off', on: 's.postProcessesEnabled = false', off: 's.postProcessesEnabled = true' },
  { name: 'sss off', on: `W.__ss = s.materials.filter((m) => m.subSurface?.isScatteringEnabled); W.__ss.forEach((m) => m.subSurface.isScatteringEnabled = false)`, off: `W.__ss.forEach((m) => m.subSurface.isScatteringEnabled = true)` },
  { name: 'prepass off', on: 'W.__ppo = s.onBeforeRenderObservable.add(() => { if (s.prePassRenderer) s.prePassRenderer._enabled = false })', off: 's.onBeforeRenderObservable.remove(W.__ppo); if (s.prePassRenderer) s.prePassRenderer.markAsDirty()' },
  det('grade'), det('fxaa'),
]
