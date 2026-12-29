import { GeometryService } from 'avatarkit'
import { Material } from '@babylonjs/core/Materials/material'
import type { Scene } from '@babylonjs/core/scene'
/**
 * ONE geometry worker for every crowd-like variant (perf audit, 2026-11-30): each `new GeometryService()` starts its own
 * module Worker that is never terminated and keeps its own cache. Nine kinds of figure each making one per variant left
 * ~48 workers alive, each loading the body kit again. One shared service queues the builds and shares the cache.
 * The rider keeps its own (render/rider.ts): its high-quality body should not wait behind a queue of diners.
 */
let shared: GeometryService | null = null
export function sharedGeometry(): GeometryService {
  return (shared ??= new GeometryService())
}

/**
 * Build something material-heavy (an avatar variant) without Babylon's per-property dirty marks (perf audit, 2026-11-30:
 * `_markAllSubMeshesAsDirty` walks every mesh in the scene on each property set of each new material — ~13% of the riding
 * main thread, from avatar construction). The flag is flipped with `_forceBlockMaterialDirtyMechanism`, which does not
 * re-mark the whole scene the way the public setter does; then only the materials on the meshes this build added are
 * marked once (in case it touched a material something already drawn uses). Submeshes never drawn need no mark at all.
 */
export function quietBuild<T>(scene: Scene, build: () => T): T {
  const s = scene as Scene & { _forceBlockMaterialDirtyMechanism?: (v: boolean) => void }
  if (!s._forceBlockMaterialDirtyMechanism || scene.blockMaterialDirtyMechanism) return build()
  const n0 = scene.meshes.length
  s._forceBlockMaterialDirtyMechanism(true)
  try {
    return build()
  } finally {
    s._forceBlockMaterialDirtyMechanism(false)
    const mats = new Set<Material>()
    for (let i = n0; i < scene.meshes.length; i++) { const m = scene.meshes[i].material; if (m) mats.add(m) }
    for (const m of mats) m.markAsDirty(Material.AllDirtyFlag)
  }
}
