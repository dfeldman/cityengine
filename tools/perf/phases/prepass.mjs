// the pre-pass renderer (Babylon turns it on for the rider's subsurface skin): forced off each frame vs as it is
export const phases = [
  { name: 'base', on: '', off: '' },
  { name: 'prepass off', on: 'W.__ppo = s.onBeforeRenderObservable.add(() => { if (s.prePassRenderer) s.prePassRenderer._enabled = false })', off: 's.onBeforeRenderObservable.remove(W.__ppo); if (s.prePassRenderer) s.prePassRenderer.markAsDirty()' },
]
