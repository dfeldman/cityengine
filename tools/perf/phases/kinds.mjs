// GPU by kind (2026-12-09, SF is GPU-bound at ~44 ms): each phase hides one family of meshes by name, so the GPU drop is
// what that family costs (hidden meshes also stop occluding, so a big drop can partly be what was behind them)
const h = (name, re) => ({ name, on: `hide(${re})`, off: 'unhide()' })
export const phases = [
  { name: 'base', on: '', off: '' },
  { name: 'hw 2', on: `W.__abHw0 ??= e.getHardwareScalingLevel(); e.setHardwareScalingLevel(2)`, off: `e.setHardwareScalingLevel(W.__abHw0)` },
  { name: 'post off', on: 's.postProcessesEnabled = false', off: 's.postProcessesEnabled = true' },
  h('ground', '/^ground/'),
  h('buildings', '/^(b\\b|b:|building|bldg|roof|facade|fringe)/i'),
  h('landmarks', '/^landmark/'),
  h('trees', '/tree|leaf|foliage|canopy|bush|hedge|plant/i'),
  h('water', '/^(water|ocean|bay|sea)/i'),
  h('roads', '/^(road|street|corridor|markings|walks|areas|midroads|sidewalk)/i'),
  h('movers', '/^(crowd|ped|car|bus|twoWheel|fleet|life|cable|tram|critter|bird|dog)/i'),
]
