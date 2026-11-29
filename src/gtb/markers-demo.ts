import { Engine } from '@babylonjs/core/Engines/engine'
import { Scene } from '@babylonjs/core/scene'
import { ArcRotateCamera } from '@babylonjs/core/Cameras/arcRotateCamera'
import { HemisphericLight } from '@babylonjs/core/Lights/hemisphericLight'
import { Vector3 } from '@babylonjs/core/Maths/math.vector'
import { Color3, Color4 } from '@babylonjs/core/Maths/math.color'
import { StandardMaterial } from '@babylonjs/core/Materials/standardMaterial'
import { CreateGround } from '@babylonjs/core/Meshes/Builders/groundBuilder'
import { createMarkers, markerDemo } from './markers.ts'
import type { GtbWorld } from './api.ts'

const canvas = document.getElementById('c') as HTMLCanvasElement
const engine = new Engine(canvas, true)
const scene = new Scene(engine)
scene.clearColor = new Color4(0.55, 0.7, 0.9, 1)
const q = new URLSearchParams(location.search)
const cam = new ArcRotateCamera('cam', parseFloat(q.get('a') ?? String(-Math.PI / 2)), parseFloat(q.get('b') ?? '1.15'), parseFloat(q.get('d') ?? '30'), new Vector3(parseFloat(q.get('x') ?? '0'), 1, 10), scene)
cam.attachControl(canvas, true)
new HemisphericLight('l', new Vector3(0.3, 1, 0.2), scene)
const g = CreateGround('g', { width: 120, height: 120 }, scene)
const gm = new StandardMaterial('gm', scene); gm.diffuseColor = new Color3(0.4, 0.42, 0.4); g.material = gm

const world = { scene, groundY: () => 0, pos: () => ({ x: 0, z: 0 }), heading: () => 0 } as unknown as GtbWorld
const markers = createMarkers(world)
const hs = markerDemo(markers, world)
const NAMES = ['Zoé','Tonton Gérard','Madame Brigitte Fromage','Inspecteur Lenteur','PAX','The Mime','Mamie Josette','Kevin from Ohio','Docteur Dopage']
if (q.has('chars')) {
  NAMES.forEach((n, i) => markers.npc({ x: (i - 4) * 3, z: 8 }, { name: n, colour: '#e0572f', emoji: '🙂' }))
  markers.rider({ x: 0, z: 4 }, '#zoe')
  ;(markers.rider as (p: { x: number; z: number }, c: string, w?: string) => unknown)({ x: 4, z: 4 }, '#2a9d8f', 'zoe')
}
;(window as any).hs = hs
engine.runRenderLoop(() => { markers.tick(engine.getDeltaTime() / 1000); scene.render() })
addEventListener('resize', () => engine.resize())
