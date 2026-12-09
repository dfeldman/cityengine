// resolution and post on the hands-off ride (hardware scaling level vs CSS pixels; the page loads at DPR 1 on desktop)
const at = (k) => ({ name: `hw ${k}`, on: `W.__abHw0 ??= e.getHardwareScalingLevel(); e.setHardwareScalingLevel(${k})`, off: `e.setHardwareScalingLevel(W.__abHw0)` })
export const phases = [{ name: 'base (hw 1)', on: '', off: '' }, at(0.5), at(0.667), at(1.333), at(2), { name: 'post off', on: 's.postProcessesEnabled = false', off: 's.postProcessesEnabled = true' }]
