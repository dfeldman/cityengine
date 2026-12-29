const sel = (re) => `(W.__rm.filter((m) => ${re}.test(m.name)))`
export const phases = [
  { name: 'base', on: '', off: '' },
  { name: 'rider hidden', on: `W.__rh = W.__rm.filter((m) => m.isEnabled()); W.__rh.forEach((m) => m.setEnabled(false))`, off: `W.__rh.forEach((m) => m.setEnabled(true))` },
  { name: 'sss off', on: `W.__ss = s.materials.filter((m) => m.subSurface?.isScatteringEnabled); W.__ss.forEach((m) => m.subSurface.isScatteringEnabled = false)`, off: `W.__ss.forEach((m) => m.subSurface.isScatteringEnabled = true)` },
  { name: 'prepass off', on: 'W.__ppo = s.onBeforeRenderObservable.add(() => { if (s.prePassRenderer) s.prePassRenderer._enabled = false })', off: 's.onBeforeRenderObservable.remove(W.__ppo); if (s.prePassRenderer) s.prePassRenderer.markAsDirty()' },
  { name: 'face hidden', on: `W.__fh = ${sel('/eye|brow|lash|teeth|tongue|mouth/i')}.filter((m) => m.isEnabled()); W.__fh.forEach((m) => m.setEnabled(false))`, off: `W.__fh.forEach((m) => m.setEnabled(true))` },
  { name: 'morphs off', on: `W.__mo = W.__rm.filter((m) => m.morphTargetManager); W.__mo.forEach((m) => { m.__mtm = m.morphTargetManager; m.morphTargetManager = null })`, off: `W.__mo.forEach((m) => { m.morphTargetManager = m.__mtm })` },
]
