import './shim.ts'
import { makeHud, loadFonts } from './hud.ts'
declare const BABYLON: any
declare const engine: any
;(globalThis as any).createScene = async () => {
  await loadFonts()
  const scene = new BABYLON.Scene(engine)
  new BABYLON.ArcRotateCamera('c', 1, 1, 10, BABYLON.Vector3.Zero(), scene)
  new BABYLON.HemisphericLight('h', new BABYLON.Vector3(0, 1, 0), scene)
  BABYLON.MeshBuilder.CreateBox('b', { size: 2 }, scene)
  const hud = makeHud(scene); let km = 0
  scene.onBeforeRenderObservable.add(() => { km += 0.0002; hud.update({ kmh: 21.6, km, fps: engine.getFps(), note: 'steer ' + hud.steer() }) })
  hud.toast('HUD test', 1e9)
  console.log('[hud] ok')
  return scene
}
