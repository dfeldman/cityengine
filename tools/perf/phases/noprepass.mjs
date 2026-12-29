// the rider's subsurface skin off AND the pre-pass renderer removed (2026-12-09): the pre-pass exists only for that skin
export const phases = [
  { name: 'base', on: '', off: '' },
  { name: 'post off', on: 's.postProcessesEnabled = false', off: 's.postProcessesEnabled = true' },
  { name: 'no prepass', on: `W.__ss = s.materials.filter((m) => m.subSurface?.isScatteringEnabled); W.__ss.forEach((m) => m.subSurface.isScatteringEnabled = false); s.disablePrePassRenderer()`,
    off: `W.__ss.forEach((m) => m.subSurface.isScatteringEnabled = true); s.enablePrePassRenderer()` },
]
