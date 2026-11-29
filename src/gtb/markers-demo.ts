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
const cam = new ArcRotateCamera('cam', -Math.PI / 2, 1.15, parseFloat(q.get('d') ?? '30'), new Vector3(0, 1, 10), scene)
cam.attachControl(canvas, true)
new HemisphericLight('l', new Vector3(0.3, 1, 0.2), scene)
const g = CreateGround('g', { width: 120, height: 120 }, scene)
const gm = new StandardMaterial('gm', scene); gm.diffuseColor = new Color3(0.4, 0.42, 0.4); g.material = gm

const world = { scene, groundY: () => 0, pos: () => ({ x: 0, z: 0 }), heading: () => 0 } as unknown as GtbWorld
const markers = createMarkers(world)
const hs = markerDemo(markers, world)
;(window as any).hs = hs
engine.runRenderLoop(() => { markers.tick(engine.getDeltaTime() / 1000); scene.render() })
addEventListener('resize', () => engine.resize())
