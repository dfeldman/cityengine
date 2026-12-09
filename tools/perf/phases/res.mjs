// resolution: hardware scaling level relative to CSS pixels (the page loads at the tier's DPR, 1 on desktop)
const at = (k) => ({ name: `hw ${k} `, on: `W.__abHw0 ??= e.getHardwareScalingLevel(); e.setHardwareScalingLevel(${k})`, off: `e.setHardwareScalingLevel(W.__abHw0)` })
export const phases = [at(0.5), at(1), at(1.5), at(2), { name: 'post off', on: 's.postProcessesEnabled = false', off: 's.postProcessesEnabled = true' }]
