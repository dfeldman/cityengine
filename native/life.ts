// Trees, plants, pedestrians, car traffic and the player's rider for the native alpha — the game's own modules,
// set up the way src/game.ts does it (minus tunnels, courts, dogs, parking, trams). Each part is a flag so the
// cost of each can be measured on its own: G.__life = 'trees,plants,crowd,traffic,rider' (any subset).
import { Vector3, type Scene } from '@babylonjs/core'
import { Vegetation } from '../src/render/vegetation.ts'
import { Plants } from '../src/render/plants.ts'
import { updateLeafMap } from '../src/render/leaf-map.ts'
import { Crowd, crowdLook } from '../src/sim/crowd.ts'
import { Traffic } from '../src/sim/traffic.ts'
import { Signals } from '../src/sim/signals.ts'
import { Life } from '../src/render/life.ts'
import { BakedCrowd, cityClothes, wardrobeFor } from '../src/render/crowd-baked.ts'
import { Rider } from '../src/render/rider.ts'
import { SHARES_PARIS, SHARES_SF } from '../src/sim/two-wheelers.ts'
import { regionKit } from '../src/render/region-kits.ts'
import { addEdges, type CityGraph, type Edge } from '../src/city/graph.ts'
import { mapEdges } from '../src/city/ridefile.ts'
import { unpackPoints, wholeWater } from '../src/city/package.ts'
import { PlantZones } from '../src/city/zone-planting.ts'
import { Projection } from '../src/city/geo.ts'
import { initAssets } from '../src/assets.ts'
import { randomSpec } from 'avatarkit'

/** tunables */
export const LIFE = {
  canopy: 3,            // game.ts CANOPY
  crowd: 'some' as const, // pedestrian level (some 26/km, busy, crowded)
  traffic: 'some' as const, // game.ts uses 'dense' by default; 'some' is the light end
  bodies: 4,            // baked kit bodies (phone tier 4, desktop 10)
  riderAhead: 6,        // m: the rider is drawn this far ahead of the camera so it is on screen
}

export interface LifeCtx { scene: Scene; city: any; pkg: any; index: any; base: string; parts: Set<string>; log: (...a: unknown[]) => void }

export function makeLife(c: LifeCtx) {
  const { scene, city, pkg, index, parts, log } = c
  const graph: CityGraph = { nodes: new Map(), edges: new Map() }
  const onTile = (ready: any) => { if (ready?.edges?.length) addEdges(graph, mapEdges(ready.edges.filter((e: any) => !graph.edges.has(e.id)), city.terrain)) }
  const assets = initAssets().catch((e) => log('initAssets failed', e?.message ?? e))

  let trees: Vegetation | null = null, plants: Plants | null = null
  if (parts.has('trees')) {
    const flora = regionKit(pkg.region).flora
    trees = new Vegetation(scene, city.terrain, c.base + 'trees/', flora?.((x, z) => new Projection(pkg.origin).toLatLon({ x, z })), LIFE.canopy, true)
    city.addLayer(trees.layer())
    void assets.then(() => trees!.load()).then(() => log('trees loaded')).catch((e) => log('trees failed', e?.message ?? e))
  }
  if (parts.has('plants')) {
    plants = new Plants(scene, city.terrain, c.base + 'plants/')
    if (index.zones?.length) plants.zones = new PlantZones(index.zones)
    city.addLayer(plants.layer())
    void assets.then(() => plants!.load()).then(() => log('plants loaded')).catch((e) => log('plants failed', e?.message ?? e))
  }

  const wantCrowd = parts.has('crowd'), wantTraffic = parts.has('traffic')
  let crowd: Crowd | null = null, traffic: Traffic | null = null, life: Life | null = null, strangers: BakedCrowd | null = null
  if (wantCrowd || wantTraffic) {
    const signals = new Signals(graph, (id) => city.lit.has(id), (id) => city.litDecided(id))
    traffic = new Traffic(graph, wantTraffic ? LIFE.traffic : 'none', { signals, twoWheelers: pkg.region === 'paris' ? SHARES_PARIS : SHARES_SF })
    if (wantCrowd) {
      crowdLook(pkg.region); wardrobeFor(pkg.region)
      crowd = new Crowd(graph, LIFE.crowd)
      crowd.setWater(wholeWater(pkg).map((a: any) => ({ ring: unpackPoints(a.ring), holes: (a.holes ?? []).map(unpackPoints) })))
    }
    life = new Life(scene, { ...index, ...pkg, rails: pkg.rails ?? index.rails ?? [] }, undefined, regionKit(pkg.region).stock, city.viaductStations, true, regionKit(pkg.region).cars)
  }

  let rider: Rider | null = null
  const bodies = () => {
    const nb = (globalThis as any).__bodies ?? LIFE.bodies
    if (!wantCrowd || !nb) return
    const b = new BakedCrowd(scene, nb)
    void b.ready.then(() => { strangers = b; log('crowd bodies ready') }).catch((e: any) => log('crowd bodies failed', e?.message ?? e))
  }
  void assets.then(() => {
    if (parts.has('rider')) {
      const seed = 12345
      rider = Rider.create(scene, 'bike', { spec: cityClothes(randomSpec(seed), seed, -1), expressions: false })
      void rider.ready.then(() => { log('rider ready'); bodies() }).catch((e: any) => { log('rider failed', e?.message ?? e); bodies() })
    } else bodies()
  })

  let crank = 0
  const update = (dt: number, cam: any, at: { x: number; z: number }, heading: number, speed: number) => {
    const near: Edge[] = []
    if (crowd || traffic) for (const id of city.edgesNear(at.x, at.z)) { const e = graph.edges.get(id); if (e) near.push(e) }
    if (traffic) { if (life) traffic.setTransit(life.transitBodies); traffic.update(dt, at, near) }
    if (crowd) { crowd.update(dt, at, near, traffic ? traffic.footprints() : []); traffic?.setCyclists(crowd.cycleBodies()) }
    const walkers = crowd ? crowd.all : []
    strangers?.update(dt, walkers, at, city.terrain)
    life?.update(dt, traffic ? traffic.all : [], walkers, at, strangers?.drawn, city.terrain, at)
    if (trees) { trees.update(cam.position); updateLeafMap(cam.position, trees) }
    plants?.update(cam.position)
    if (rider) {
      crank += dt * speed * 0.9
      const rx = at.x + Math.sin(heading) * LIFE.riderAhead, rz = at.z + Math.cos(heading) * LIFE.riderAhead
      const gy = city.terrain.heightAt(rx, rz)
      rider.update(dt, { x: rx, z: rz }, heading, speed, crank, 0, true, gy, 0)
    }
  }
  const stats = () => `walkers=${crowd?.all.length ?? 0} cars=${traffic?.all.length ?? 0} graph=${graph.edges.size}`
  return { onTile, update, stats, at: (v: Vector3) => v }
}
