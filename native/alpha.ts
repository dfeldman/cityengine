// Babylon Native alpha: ride a real city with the HUD basics. No DOM.
// Endless junction walk: at every node take the exit closest to the steer input
// (straightest with no input), so it runs forever hands-off. Steer: touch the left/right
// third of the screen, or arrow keys / A-D where the host forwards keys.
// Globals (set in a prelude): __assetBase __city __speed __view __mid __omit __bench(seconds)
import './shim.ts'
import './fetch-poly.ts'
import { openCity, loadRide } from '../src/city/tilestore.ts'
import { makeLife } from './life.ts'
import { MemoryTiles, TILE, tileKey } from '../src/city/tiles.ts'
import { tilePreparer } from '../src/render/prepare.ts'
import { ParkMap } from '../src/city/park-area.ts'
import { region } from '../src/city/region.ts'
import { City, setRings, setBuildBudget, setGroundStride } from '../src/render/city.ts'
import { setSignPlates } from '../src/render/sign-plates.ts'
import { setTextScale } from '../src/render/signs.ts'
import { setFacadeTier } from '../src/render/facade-ktx2.ts'
import { setAnisotropyForTier } from '../src/render/aniso.ts'
import { setTimeOfDay, setWeather, setWeathering, setFacadeDetail, DAYLIGHT } from '../src/render/facade-material.ts'
import { applyCityLook } from '../src/render/city-looks.ts'
import { setRoadDetail } from '../src/render/road-material.ts'
import { setGrassDetail } from '../src/render/grass-glsl.ts'
import { setLitter } from '../src/render/litter-glsl.ts'
import { makeHud, loadFonts } from './hud.ts'
import { TIERS } from '../src/tier.ts'

declare const BABYLON: any
declare const engine: any
const G = globalThis as any
const BASE: string = G.__assetBase ?? 'app:///public/'
const ASSETS = BASE + 'facades/'
const CITY: string = G.__city ?? 'sausalito-mini'
const TIER = (TIERS as any)[G.__tier ?? 'desktop']   // the game's own tier presets
const T = {                          // tunables
  speed: G.__speed ?? 6,             // m/s riding speed
  view: G.__view ?? TIER.view, mid: G.__mid ?? Math.min(TIER.mid, 3),
  eye: 1.8,                          // m camera height above terrain
  look: 10,                          // m look-ahead along the path
  buildMs: G.__buildMs ?? TIER.buildMs,         // per-frame mesh build budget
  wantEvery: 250,                    // ms between tile-ring checks
  omit: new Set<string>([...(G.__omit ?? ['grade', 'ivy', 'shadows', 'fineocc', 'courts']), ...TIER.without]),
}
const log = (...a: any[]) => console.log('[alpha]', ...a)

G.createScene = async function createScene() {
  try { return await build() } catch (e: any) { log('FATAL', String(e?.message ?? e), e?.stack ?? ''); throw e }
}

async function build() {
  const t0 = Date.now()
  // The Playground host turns console.error into a symbolicated callstack dump (seconds, blocks the
  // frame); a real app host wouldn't. Route errors to log, counted, first few shown.
  { const ol = console.log.bind(console); let n = 0
    console.error = (...a: any[]) => { if (n++ < 5) ol('[err]', ...a.map((x) => String(x?.message ?? x).slice(0, 200))) } }
  if (G.__t0) log('script load+eval', t0 - G.__t0, 'ms')
  // Native rejects zero-length index buffers; some tile meshes are empty
  { const cib = engine.createIndexBuffer.bind(engine)
    engine.createIndexBuffer = (d: any, u: any, l: any) => cib((ArrayBuffer.isView(d) ? d.byteLength : d.length) ? d : new Uint16Array(3), u, l) }
  { const L = BABYLON.Logger, ol = console.log.bind(console); let n = 0   // Logger.Error bypasses console.error
    L.Error = (m: any) => { if (n++ < 40) ol('[bjs-err]', String(m?.message ?? m).replace(/\s+/g, ' ').slice(0, 300)) } }
  { const L = BABYLON.Logger, w = L.Warn.bind(L)  // Native has no polygon offset; say so once
    let z = 0; L.Warn = (m: any, ...r: any[]) => { if (String(m).includes('zOffset') && z++) return; w(m, ...r) } }
  const { Scene, Vector3, Color4, HemisphericLight, DirectionalLight, FreeCamera } = BABYLON
  setFacadeTier('desktop' as any); setAnisotropyForTier('desktop')
  setRings(T.view, T.mid); setBuildBudget(T.buildMs); setGroundStride(TIER.groundStride); setSignPlates(false); setTextScale(TIER.textScale)
  setTimeOfDay('day' as any); applyCityLook(CITY, 'day' as any); setWeather('clear' as any)
  setWeathering(1); setRoadDetail(2); setFacadeDetail(2); setGrassDetail(2); setLitter(0)
  const [src, atlas] = await Promise.all([openCity(BASE, CITY), fetch(ASSETS + 'atlas.json').then((r: any) => r.json()), loadFonts()])
  const rides = await loadRide(BASE, CITY, 'bike', src.stamp)
  if (!rides?.edges.size) throw new Error('no ride graph for ' + CITY)
  log('opened', CITY, 'tiles', src.index.tiles?.length, 'edges', rides.edges.size, (Date.now() - t0) + 'ms')
  const index = src.index
  const scene = new Scene(engine)
  scene.skipPointerMovePicking = true
  scene.clearColor = new Color4(DAYLIGHT.fogColour.r, DAYLIGHT.fogColour.g, DAYLIGHT.fogColour.b, 1)
  scene.fogMode = Scene.FOGMODE_EXP; scene.fogColor = DAYLIGHT.fogColour; scene.fogDensity = DAYLIGHT.fogDensity * 0.25
  new HemisphericLight('h', new Vector3(0, 1, 0), scene).intensity = 0.6
  new DirectionalLight('s', DAYLIGHT.sun, scene).intensity = 0.8
  const pkg: any = { name: index.name, origin: index.origin, ground: index.ground, region: index.region, terrain: index.terrain,
    sea: index.sea, water: [], box: index.box, walls: index.walls, garden: index.garden }
  if (G.__freeze) {  // static tile meshes: skip per-frame world-matrix and bounds work (JS-heavy without JIT)
    scene.onNewMeshAddedObservable.add((m: any) => setTimeout(() => {
      if (m.isDisposed?.() || m.skeleton || m.parent) return
      m.freezeWorldMatrix(); m.doNotSyncBoundingInfo = true
    }, 0))
  }
  const city: any = new City(scene, pkg, atlas, ASSETS).omit(T.omit)
  const prepared = new MemoryTiles(new Map())
  city.source = prepared
  city.exists = (k: string) => src.has(k)
  const prepare = tilePreparer([], index, new ParkMap(region(index.region).park.minPieceM2))
  const lifeSys = G.__life ? makeLife({ scene, city, pkg, index, base: ASSETS.replace(/facades\/$/, ''), parts: new Set(String(G.__life).split(',')), log }) : null

  // ---- streaming
  const have = new Set<string>(), busy = new Set<string>()
  const bring = async (k: string) => {
    if (have.has(k) || busy.has(k) || !src.has(k)) return
    busy.add(k)
    try {
      const raw = await src.load(k); if (!raw) return
      const ready = prepare(raw)
      prepared.tiles.set(k, ready)
      city.terrain.addTile(...(k.split(',').map(Number) as [number, number]), raw.terrain)
      city.ingest(ready)
      lifeSys?.onTile(ready)
      have.add(k)
    } catch (e: any) { log('TILE FAIL', k, e?.message ?? e) } finally { busy.delete(k) }
  }
  const want = (x: number, z: number) => {
    const cx = Math.floor(x / TILE), cz = Math.floor(z / TILE), R = T.view + 2
    for (let r = 0; r <= R; r++) for (let dx = -r; dx <= r; dx++) for (let dz = -r; dz <= r; dz++)
      if (Math.max(Math.abs(dx), Math.abs(dz)) === r) void bring(tileKey(cx + dx, cz + dz))
    for (const k of [...have]) {
      const [tx, tz] = k.split(',').map(Number)
      if (Math.max(Math.abs(tx - cx), Math.abs(tz - cz)) > R + 2) {
        have.delete(k); src.forget(k); city.forget(k); city.terrain.dropTile(tx, tz); prepared.tiles.delete(k)
      }
    }
  }

  // ---- endless route over the ride graph
  type Pt = { x: number; z: number }
  const byNode = new Map<number, any[]>()
  for (const e of rides.edges.values()) for (const n of [e.a, e.b]) { if (!byNode.has(n)) byNode.set(n, []); byNode.get(n)!.push(e) }
  // start on the edge nearest the city's middle, in the larger component
  const mid = { x: (index.box?.[0] + index.box?.[2]) / 2 || 0, z: (index.box?.[1] + index.box?.[3]) / 2 || 0 }
  let edge: any = null, best = Infinity
  for (const e of rides.edges.values()) {
    if ((byNode.get(e.a)?.length ?? 0) < 2 || (byNode.get(e.b)?.length ?? 0) < 2) continue
    const p = e.points[0], d = Math.hypot(p.x - mid.x, p.z - mid.z)
    if (d < best) { best = d; edge = e }
  }
  edge ??= rides.edges.values().next().value
  let pts: Pt[] = edge.points, along = 0, seg = 1, endNode = edge.b
  const heading = (a: Pt, b: Pt) => Math.atan2(b.x - a.x, b.z - a.z)
  const turnTo = (steer: number) => {
    const inH = heading(pts[pts.length - 2], pts[pts.length - 1])
    const outs = (byNode.get(endNode) ?? []).filter((e: any) => e.id !== edge.id || (byNode.get(endNode)!.length === 1))
    let pick: any = null, score = Infinity
    for (const e of outs) {
      const fwd = e.a === endNode, p = fwd ? e.points : [...e.points].reverse()
      if (p.length < 2) continue
      let d = heading(p[0], p[Math.min(3, p.length - 1)]) - inH
      d = Math.atan2(Math.sin(d), Math.cos(d))       // -pi..pi, + = right turn
      const s = steer ? -steer * d : Math.abs(d)     // steer: most-left/most-right; else straightest
      if (s < score) { score = s; pick = { e, p, fwd } }
    }
    if (!pick) { pts = [...pts].reverse(); return }  // dead end: u-turn
    edge = pick.e; pts = pick.p; endNode = pick.fwd ? edge.b : edge.a
  }
  const pos = (): Pt => { const a = pts[seg - 1], b = pts[seg], L = Math.hypot(b.x - a.x, b.z - a.z) || 1e-6, t = Math.min(1, along / L)
    return { x: a.x + (b.x - a.x) * t, z: a.z + (b.z - a.z) * t } }
  const advance = (m: number, steer: number) => {
    along += m
    for (;;) {
      const a = pts[seg - 1], b = pts[seg], L = Math.hypot(b.x - a.x, b.z - a.z)
      if (along < L) return
      along -= L; seg++
      if (seg >= pts.length) { turnTo(steer); seg = 1 }
    }
  }

  // ---- camera, HUD, input
  const start = pos()
  const cam = new FreeCamera('cam', new Vector3(start.x, 30, start.z), scene)
  cam.minZ = 0.3; cam.maxZ = 2500; scene.activeCamera = cam
  want(start.x, start.z)
  const hud = makeHud(scene)
  let keySteer = 0
  scene.onKeyboardObservable?.add((k: any) => {
    const down = k.type === BABYLON.KeyboardEventTypes.KEYDOWN, key = k.event?.key ?? ''
    const dir = /ArrowLeft|^a$/i.test(key) ? -1 : /ArrowRight|^d$/i.test(key) ? 1 : 0
    if (dir) keySteer = down ? dir : 0
  })
  let look = { x: start.x, z: start.z }

  // ---- stats (the measurement half of the alpha)
  const BENCH = G.__bench ?? 0
  const ft: number[] = []
  let lastFx = 0, lastMeshes = 0
  let frameNo = 0
  let km = 0, last = Date.now(), firstTiles = 0, lastLog = Date.now(), lastWant = 0
  scene.onBeforeRenderObservable.add(() => {
    const now = Date.now(), raw = now - last, dt = Math.min(0.1, raw / 1000); last = now
    ft.push(raw); frameNo++
    { const ne = Object.keys(engine._compiledEffects ?? {}).length, nm = scene.meshes.length   // hitch log
      if (raw > 300) log(`hitch ${raw}ms effects+${ne - lastFx} meshes+${nm - lastMeshes} tiles=${have.size}`)
      lastFx = ne; lastMeshes = nm }
    const steer = hud.steer() || keySteer
    advance(T.speed * dt, steer); km += T.speed * dt / 1000
    const p = pos()
    // look-ahead point, smoothed so junction turns don't snap the view
    const sp = seg, sa = along, se = edge, spts = pts, sn = endNode
    advance(T.look, steer); const q = pos(); seg = sp; along = sa; edge = se; pts = spts; endNode = sn
    look = { x: look.x + (q.x - look.x) * Math.min(1, dt * 4), z: look.z + (q.z - look.z) * Math.min(1, dt * 4) }
    const y = city.terrain.heightAt(p.x, p.z) + T.eye
    cam.position.set(p.x, y, p.z)
    cam.setTarget(new Vector3(look.x, city.terrain.heightAt(look.x, look.z) + T.eye - 0.3, look.z))
    city.update(p.x, p.z)
    lifeSys?.update(dt, cam, p, Math.atan2(q.x - p.x, q.z - p.z), T.speed)
    if (now - lastWant > T.wantEvery) { lastWant = now; want(p.x, p.z) }
    if (!firstTiles && have.size >= 20) { firstTiles = now - t0; log('first 20 tiles at', firstTiles, 'ms') }
    hud.update({ kmh: T.speed * 3.6, km, fps: engine.getFps(), note: steer ? (steer < 0 ? '◀ left at next junction' : 'right at next junction ▶') : (G.__phaseNote ?? '') })
    if (now - lastLog > 5000) {
      lastLog = now
      const s = [...ft].sort((a, b) => a - b), n = s.length || 1
      const avg = s.reduce((a, b) => a + b, 0) / n
      log(`t=${((now - t0) / 1000).toFixed(0)}s fps=${(1000 / avg).toFixed(1)} p50=${s[n >> 1]?.toFixed(1)}ms p95=${s[Math.floor(n * 0.95)]?.toFixed(1)}ms max=${s[n - 1]?.toFixed(0)}ms tiles=${have.size} meshes=${scene.meshes.length} km=${km.toFixed(2)} ${lifeSys?.stats() ?? ''} frames=${frameNo} at=${Date.now()}`)
      if (lifeSys && !G.__ab) G.__phaseNote = `avg ${(1000 / avg).toFixed(1)} fps · ${lifeSys.stats()}`
      ft.length = 0
      if (BENCH && now - t0 > BENCH * 1000) log('BENCH DONE')
    }
  })
  // ---- draw-cost A/B (G.__ab = phase seconds): base -> freeze -> merge -> merge+freeze, in one run so load noise is shared
  let rMs = 0, rN = 0
  { const r0 = scene.render.bind(scene); scene.render = (...a: any[]) => { const s = Date.now(); r0(...a); rMs += Date.now() - s; rN++ } }
  const stat = () => { let sub = 0; for (const m of scene.getActiveMeshes().data.slice(0, scene.getActiveMeshes().length)) sub += m.subMeshes?.length ?? 1
    return `active=${scene.getActiveMeshes().length} sub=${sub} meshes=${scene.meshes.length} mats=${scene.materials.length}` }
  const freezeOn = () => { for (const m of scene.materials) m.freeze?.(); for (const m of scene.meshes) if (!m.skeleton) m.freezeWorldMatrix(); scene.freezeActiveMeshes() }
  const freezeOff = () => { scene.unfreezeActiveMeshes(); for (const m of scene.materials) m.unfreeze?.() }
  const merge = () => {   // per cell and material, as a tile-level merge would
    const groups = new Map<string, any[]>(), cell = G.__cell ?? 250
    for (const m of scene.meshes) {
      if (!(m instanceof BABYLON.Mesh) || !m.material || m.skeleton || m.hasInstances || m.hasThinInstances || m.parent || m.getChildren().length
        || !m.isEnabled() || !m.isVisible || !m.getTotalVertices() || m.material.getClassName?.() === 'MultiMaterial') continue
      const c = m.getBoundingInfo().boundingBox.centerWorld
      const k = [m.material.uniqueId, m.renderingGroupId, m.layerMask, m.getVerticesDataKinds().sort().join(), Math.floor(c.x / cell), Math.floor(c.z / cell)].join('|')
      ;(groups.get(k) ?? groups.set(k, []).get(k)!).push(m)
    }
    { const parts = [...groups.keys()].map(k => k.split('|')); log('merge key distinct per field', parts[0]?.map((_, i) => new Set(parts.map(p => p[i])).size).join(' '))
      const byMat = new Map<string, number>(); for (const m of scene.meshes) if (m.material) byMat.set(m.material.name, (byMat.get(m.material.name) ?? 0) + 1)
      log('meshes per material', [...byMat].sort((a, b) => b[1] - a[1]).slice(0, 8).map(([n, c]) => n + ':' + c).join(' ')) }
    let before = 0, after = 0, fail = 0
    for (const list of groups.values()) { before += list.length
      if (list.length < 2) { after++; continue }
      try { const out = BABYLON.Mesh.MergeMeshes(list, true, true); if (out) after++; else { fail++; after += list.length } } catch { fail++; after += list.length } }
    log(`merged ${before} -> ${after} groups=${groups.size} fail=${fail}`)
  }
  if (G.__ab || G.__refreeze || G.__missCheck) {
    const P = G.__ab * 1000, W = (G.__abWarm ?? 90) * 1000, tR = Date.now()
    // phases: base | mat (material.freeze) | active (freezeActiveMeshes) | both | refreeze (mat + active list rebuilt every
    // REFREEZE ms with the fov widened by REFOV, so a moving camera stays covered) | merge (per cell+material)
    const REFREEZE = G.__refreezeMs ?? 1000, REFOV = G.__refov ?? 1.4
    let refreezeT: any = 0
    let frozenAt = new Set<any>()
    const fov0 = cam.fov, wideFreeze = () => {   // rebuild the frozen list under a wider fov; skip executeWhenReady (walks every mesh)
      const p0 = cam.position.clone(), back = cam.getDirection(Vector3.Forward()).scale(-(G.__reback ?? 20))   // pull back: ground beside/below the rider
      const z0 = cam.maxZ; cam.maxZ = z0 + 2 * (G.__reback ?? 20); cam.position.addInPlace(back); cam.fov = fov0 * REFOV; scene.updateTransformMatrix(true)
      scene._activeMeshesFrozen = false; scene._evaluateActiveMeshes(); scene._activeMeshesFrozen = true
      scene._activeMeshesFrozenButKeepClipping = true; cam.fov = fov0; cam.position.copyFrom(p0); cam.maxZ = z0; scene.updateTransformMatrix(true); frozenAt = new Set(scene.meshes) }
    let newT: any = 0   // new tile meshes: refreeze soon after a burst instead of waiting for the next tick (G.__newRefreeze ms, 0 = off)
    const soon = () => { if (!refreezeT || newT) return; newT = setTimeout(() => { newT = 0; if (refreezeT) wideFreeze() }, G.__newRefreeze ?? 150) }
    if (G.__newRefreeze ?? 150) {   // also when the city's rings switch a mesh on
      for (const m of scene.meshes) m.onEnabledStateChangedObservable.add((on: boolean) => on && soon())
      scene.onNewMeshAddedObservable.add((m: any) => { soon(); m.onEnabledStateChangedObservable.add((on: boolean) => on && soon()) }) }
    const reset = () => { clearInterval(refreezeT); freezeOff(); cam.fov = fov0 }
    const acts: Record<string, () => void> = {
      base: reset, mat: () => { reset(); for (const m of scene.materials) m.freeze?.() },
      active: () => { reset(); scene.freezeActiveMeshes() }, both: () => { reset(); freezeOn() },
      refreeze: () => { reset(); for (const m of scene.materials) m.freeze?.(); wideFreeze(); refreezeT = setInterval(wideFreeze, REFREEZE) },
      merge: () => { reset(); merge() }, end: reset }
    const plan: string[] = (G.__abPlan ?? 'base,mat,active,both,refreeze').split(',').concat('end')
    const phases: [number, string, () => void][] = plan.map((n, j) => [W + j * P, n, acts[n]])
    if (G.__refreeze) { setTimeout(acts.refreeze, (G.__refreezeAfter ?? 5) * 1000); plan.length = 0; phases.length = 0 }
    if (G.__missCheck) {   // pop-in probe: meshes in the real frustum but missing from the frozen list
      let miss = 0, inF = 0, worst = 0, checks = 0, fresh = 0
      const names = new Map<string, number>()
      setInterval(() => { if (!scene._activeMeshesFrozen && !G.__missAlways) return
        const act = new Set(scene.getActiveMeshes().data.slice(0, scene.getActiveMeshes().length)); let m0 = 0
        for (const m of scene.meshes) if (m.isEnabled() && m.isVisible && m.subMeshes?.length && m.isInFrustum(scene._frustumPlanes)) { inF++; if (!act.has(m)) { m0++; const nm = String(m.name).replace(/[\d.-]+/g, '#'); names.set(nm, (names.get(nm) ?? 0) + 1); if (!frozenAt.has(m)) fresh++ } }
        miss += m0; worst = Math.max(worst, m0); checks++ }, 250)
      setInterval(() => { log(`miss avg=${(miss / Math.max(1, checks)).toFixed(2)} fromNew=${(fresh / Math.max(1, checks)).toFixed(2)} worst=${worst} inFrustum avg=${(inF / Math.max(1, checks)).toFixed(0)} checks=${checks} top=${[...names].sort((a, b) => b[1] - a[1]).slice(0, 4).map(([n, c]) => n.slice(0, 24) + ':' + c).join(',')}`); names.clear(); miss = inF = worst = checks = fresh = 0 }, 10000)
    }
    let i = 0
    scene.onAfterRenderObservable.add(() => {
      if (i < phases.length && Date.now() - tR > phases[i][0]) { const [, name, fn] = phases[i++]; fn()
        { const now = Date.now(), pf = G.__pf ?? { t: now, f: frameNo, n: 'warm-up' }, fps = (frameNo - pf.f) * 1000 / Math.max(1, now - pf.t)
          G.__phaseLog = (G.__phaseLog ?? '') + `${pf.n} ${fps.toFixed(1)}  `; G.__pf = { t: now, f: frameNo, n: name }
          G.__phaseNote = `now: ${name} | ${G.__phaseLog.split('  ').slice(-4).join('  ')}` } log(`phase ${name} at=${Date.now()} ${stat()}`) }
    })
    setInterval(() => { log(`rstat rms=${(rMs / Math.max(1, rN)).toFixed(1)} n=${rN} ${stat()} at=${Date.now()}`); rMs = rN = 0 }, 10000)
  }
  hud.toast(`${CITY} — tap left/right to turn`, 4000)
  log('scene ready', Date.now() - t0, 'ms')
  return scene
}
