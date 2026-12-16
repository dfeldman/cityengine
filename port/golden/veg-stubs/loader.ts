// Golden-harness stand-in for @babylonjs/core/Loading/sceneLoader: every GLB "imports" as three one-triangle meshes
// (LOD0..2) named f:<file>:LOD<i>_primitive0, so render/vegetation.ts and render/plants.ts run their REAL load()
// (pools, ordering, tops) without a loader. Port note: the native side reads the library index, never the GLBs.
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { VertexData } from '@babylonjs/core/Meshes/mesh.vertexData'
import { StandardMaterial } from '@babylonjs/core/Materials/standardMaterial'
import type { Scene } from '@babylonjs/core/scene'

const make = (file: string, scene: Scene): { meshes: Mesh[] } => {
  const meshes: Mesh[] = []
  for (let i = 0; i < 3; i++) {
    const m = new Mesh(`f:${file}:LOD${i}_primitive0`, scene)
    const vd = new VertexData()
    vd.positions = [0, 0, 0, 1, 0, 0, 0, 1, 0]; vd.indices = [0, 1, 2]; vd.normals = [0, 0, 1, 0, 0, 1, 0, 0, 1]
    vd.applyToMesh(m)
    m.material = new StandardMaterial('leaves_broad', scene)
    meshes.push(m)
  }
  return { meshes }
}
export const SceneLoader = { ImportMeshAsync: async (_n: string, _root: string, file: string, scene: Scene) => make(file, scene) }
export const ImportMeshAsync = async (file: string, scene: Scene, _o?: unknown) => make(file, scene)
export const LoadAssetContainerAsync = async () => { throw new Error('stub') }
export const AppendSceneAsync = async () => { throw new Error('stub') }
