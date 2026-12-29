import type { AbstractMesh, Plane, Scene } from '@babylonjs/core'

/*
 * STATIC MESHES OUT OF VIEW NEVER REACH BABYLON'S PER-MESH WALK (2026-12-09, perf phase 5b). `_evaluateActiveMeshes` was ~28% of
 * the CPU on a Paris ride: for each of ~7,300 meshes a camera-keyed Map lookup, isReady, isEnabled (up the parents), getLOD,
 * _preActivate and only then the frustum test — and ~3,400 of them are static ground chunks (`ground:occluder:*`, three per chunk,
 * and `ground:distant:*`) of which ~80 are drawn. The candidate list now leaves out every mesh whose world matrix is frozen and
 * whose world bounding sphere lies outside the frustum: Babylon's own BoundingInfo.isInFrustum starts with exactly this sphere
 * test, so nothing it would have drawn is dropped. Unfrozen meshes all pass (their spheres may be a frame old).
 * Runtime A/B (ab-headful, ground-cands phase): ~5 ms of JS a frame, +3 fps. `?staticcull=0` turns it off.
 */
export const STATIC_CULL = new URLSearchParams(typeof location === 'undefined' ? '' : location.search).get('staticcull') !== '0'

export function installStaticCull(scene: Scene): void {
  if (!STATIC_CULL) return
  const list: AbstractMesh[] = []
  const out = { data: list, length: 0 }
  // (the default candidates are scene.meshes as a SmartArray-like {data, length}; the octree component, if ever created, replaces this)
  const s = scene as unknown as { _frustumPlanes: Plane[]; getActiveMeshCandidates: () => { data: AbstractMesh[]; length: number } }
  let skipped = 0
  s.getActiveMeshCandidates = () => {
    const meshes = scene.meshes, fp = s._frustumPlanes
    let n = 0
    skipped = 0
    for (let i = 0; i < meshes.length; i++) {
      const m = meshes[i]
      if (fp && m.isWorldMatrixFrozen && !m.alwaysSelectAsActiveMesh) {
        const bs = m.getBoundingInfo().boundingSphere, c = bs.centerWorld, r = bs.radiusWorld
        if (fp[0].dotCoordinate(c) <= -r || fp[1].dotCoordinate(c) <= -r || fp[2].dotCoordinate(c) <= -r ||
            fp[3].dotCoordinate(c) <= -r || fp[4].dotCoordinate(c) <= -r || fp[5].dotCoordinate(c) <= -r) { skipped++; continue }
      }
      list[n++] = m
    }
    list.length = n
    out.length = n
    return out
  }
  ;(window as unknown as { __staticCull: () => { skipped: number; candidates: number } }).__staticCull = () => ({ skipped, candidates: out.length })
}
