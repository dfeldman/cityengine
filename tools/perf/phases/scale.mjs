// render scale (2026-12-09): hardware scaling 1.25 = 0.8× pixels per axis, 1.5 = 0.67×; no recompiles, so a runtime phase is fair
const at = (k) => ({ name: `hw ${k}`, on: `W.__abHw0 ??= e.getHardwareScalingLevel(); e.setHardwareScalingLevel(${k})`, off: `e.setHardwareScalingLevel(W.__abHw0)` })
export const phases = [{ name: 'base', on: '', off: '' }, at(1.15), at(1.25), at(1.5)]
