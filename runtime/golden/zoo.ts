/**
 * GOLDEN: runtime/geo/zoo.hpp <- src/render/zoo.ts Zoo. The tables: runtime/geo/zoo_species.hpp and places/zoo-herds.json.
 *   npx vite-node runtime/golden/zoo.ts   -> runtime/golden/out/zoo.json
 * The class itself runs under Babylon's null engine; the models are stand-ins with the real files' clip names and lengths. The rider stands at each herd in turn; water is a made-up half-plane.
 */
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs'
import { NullEngine } from '@babylonjs/core/Engines/nullEngine'
import { Scene } from '@babylonjs/core/scene'
import { HERDS, SPECIES, Zoo } from '../../src/render/zoo.ts'

const q = (s?: string): string => JSON.stringify(s ?? ''), roam = { margin: 3.5, spacing: 6, walk: [10, 45] }
const list = (a: (string | number)[]): string => `{${a.map((v) => (typeof v === 'string' ? q(v) : v)).join(', ')}}`

;(globalThis as any).window ??= globalThis
const clips: Record<string, { name: string; secs: number }[]> = {}
for (const [n, s] of Object.entries(SPECIES)) {
  const b = readFileSync(`public/models/${s.file}`), j = JSON.parse(b.subarray(20, 20 + b.readUInt32LE(12)).toString())
  clips[n] = j.animations.map((a: any) => ({ name: a.name, secs: Math.max(...a.samplers.map((x: any) => j.accessors[x.input].max[0])) }))
}
const scene = new Scene(new NullEngine()), HEIGHT = (x: number, z: number): number => 2 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
const WET = (x: number, z: number): boolean => ((x + z) * 0.02) % 2 > 0.9 || ((x + z) * 0.02) % 2 < -1.1
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const runs: any[] = []
for (const city of [{ lat: 48.8566, lon: 2.3522, name: 'vincennes-giraffes|menagerie-elephants|vincennes-lions|menagerie-flamingos|lac-inferieur-swans-s|minimes-geese-s|invalides-rabbits-w|meudon-deer|meudon-fawns|bagatelle-roseraie-peacocks|vincennes-flamingos' }, { lat: 37.7749, lon: -122.4194, name: 'ggp-bison|sfzoo-lions|sfzoo-grizzlies' }]) {
  for (const name of city.name.split('|')) {
    const i = HERDS.findIndex((h) => h.name === name)
    const z: any = new Zoo(scene, { lat: city.lat, lon: city.lon }, { heightAt: HEIGHT, rawHeightAt: HEIGHT } as any, '', HERDS, WET, (x) => (x % 3 > 1 ? 1.9 : null))
    for (const [n, cs] of Object.entries(clips)) z.containers.set(n, Promise.resolve({ instantiateModelsToScene: () => ({ rootNodes: [], animationGroups: cs.map((c) => ({ name: `x.${c.name}`, from: 0, to: c.secs * 60, start() {}, goToFrame() {}, setWeightForAllAnimatables() {}, speedRatio: 1 })) }) }))
    z.pens = z.pens.filter((_: any, k: number) => k === i)
    const pen = z.pens[0], rows: any[] = []
    z.update(0.1, pen.centre); for (let k = 0; k < 10; k++) await Promise.resolve()
    for (let f = 0; f < 1500; f++) { z.update(1 / 15, pen.centre); if (f % 50 === 0) rows.push(pen.beasts.flatMap((b: any) => [b.at.x, b.at.z, b.heading, b.sink, ['idle', 'browse', 'walk'].indexOf(b.clip), b.fade, b.node.position.y])) }
    const box: any = scene.meshes.find((m) => m.name === `zoo.${name}.fence` || m.name === `zoo.${name}.posts`)
    runs.push({ city: [city.lat, city.lon], herd: i, rows, rocks: pen.rocks.map((r: any) => [r.x, r.z, r.r]), planted: z.planting.length, fence: box ? { n: box.thinInstanceCount, sum: wsum(box._thinInstanceDataStorage.matrixData) } : null })
  }
}
mkdirSync('runtime/golden/out', { recursive: true })
writeFileSync('runtime/golden/out/zoo.json', JSON.stringify({ clips, runs }))
console.log('zoo golden:', runs.length, 'herds,', runs.reduce((s, r) => s + r.rows[0].length / 7, 0), 'animals')
process.exit(0)
