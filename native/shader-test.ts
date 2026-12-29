// Babylon Native shader probe: builds the game's hero ShaderMaterials on simple
import './shim.ts'
// meshes and logs, per material, whether its effect compiled.
import { cartoonMaterial } from '../src/render/cartoon-material.ts'
import { roadMaterial } from '../src/render/road-material.ts'
import { facadeMaterial } from '../src/render/facade-material.ts'
import { STYLES } from '../src/city/facade.ts'

declare const BABYLON: any
declare const engine: any
const ASSETS = (globalThis as any).__assetBase ?? 'app:///public/'

;(globalThis as any).createScene = function createScene() {
  const scene = new BABYLON.Scene(engine)
  const cam = new BABYLON.ArcRotateCamera('c', -1.2, 1.1, 30, BABYLON.Vector3.Zero(), scene)
  new BABYLON.HemisphericLight('h', new BABYLON.Vector3(0, 1, 0), scene)
  const tests: Array<[string, () => any]> = [
    ['cartoon', () => cartoonMaterial(scene, 'cartoon', false)],
    ['road:asphalt', () => roadMaterial(scene, 'asphalt', ASSETS)],
    ['road:grass', () => roadMaterial(scene, 'grass', ASSETS)],
    ['facade:' + STYLES[0].id, () => facadeMaterial(scene, STYLES[0].id, ASSETS)],
  ]
  tests.forEach(([name, make], i) => {
    const box = BABYLON.MeshBuilder.CreateBox(name, { size: 4 }, scene)
    box.position.x = (i - tests.length / 2) * 6
    try {
      const mat = make()
      box.material = mat
      const t0 = Date.now()
      const poll = () => {
        const fx = mat.getEffect?.()
        if (fx?.isReady()) console.log(`[shader] OK ${name} ${Date.now() - t0}ms`)
        else if (fx?.getCompilationError?.()) console.log(`[shader] FAIL ${name}: ${fx.getCompilationError()}`)
        else if (Date.now() - t0 > 20000) console.log(`[shader] TIMEOUT ${name} ready=${mat.isReady(box)}`)
        else setTimeout(poll, 200)
      }
      setTimeout(poll, 200)
    } catch (e: any) { console.log(`[shader] THROW ${name}: ${e?.stack ?? e}`) }
  })
  return scene
}
