const at = (k) => ({ name: `hw ${k}`, on: `W.__abHw0 ??= e.getHardwareScalingLevel(); e.setHardwareScalingLevel(${k})`, off: `e.setHardwareScalingLevel(W.__abHw0)` })
export const phases = [
  { name: 'base', on: '', off: '' },
  at(0.5), at(1.5), at(2),
  { name: 'post off', on: 's.postProcessesEnabled = false', off: 's.postProcessesEnabled = true' },
  { name: 'shadows off', on: 's.shadowsEnabled = false', off: 's.shadowsEnabled = true' },
  { name: 'rtts off', on: 'W.__rt = s.customRenderTargets.slice(); s.customRenderTargets.length = 0', off: 's.customRenderTargets.push(...W.__rt)' },
]
