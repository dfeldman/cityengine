// Native port test: stream a real city slice and fly a camera along a ride route.
import './shim.ts'
import './fetch-poly.ts'
import { openCity, loadRide } from '../src/city/tilestore.ts'
import { MemoryTiles, TILE, tileKey } from '../src/city/tiles.ts'
import { tilePreparer } from '../src/render/prepare.ts'
import { ParkMap } from '../src/city/park-area.ts'
import { region } from '../src/city/region.ts'
import { bakeStamp } from '../src/map/store.ts'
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
import { Projection } from '../src/city/geo.ts'

declare const BABYLON: any
declare const engine: any
const G = globalThis as any
const BASE: string = G.__assetBase ?? 'file:///Users/dfeldman/cityengine/public/'
const ASSETS = BASE + 'facades/'
const CITY: string = G.__city ?? 'sausalito-mini'
const VIEW = G.__view ?? 1, MID = G.__mid ?? 3
const OMIT = new Set<string>(G.__omit ?? ['grade', 'ivy', 'shadows', 'fineocc', 'courts'])
const log = (...a: any[]) => console.log('[ride]', ...a)
const P: Record<string, number> = {}; const PN: Record<string, number> = {}
const now_ = () => (globalThis as any).performance?.now?.() ?? Date.now()
const timed = <T>(k: string, f: () => T): T => { const t = now_(); try { return f() } finally { P[k] = (P[k] ?? 0) + now_() - t; PN[k] = (PN[k] ?? 0) + 1 } }
const timedA = async <T>(k: string, f: () => Promise<T>): Promise<T> => { const t = now_(); try { return await f() } finally { P[k] = (P[k] ?? 0) + now_() - t; PN[k] = (PN[k] ?? 0) + 1 } }

G.createScene = async function createScene() {
  try { return await build() } catch (e: any) { log('FATAL', String(e?.message ?? e), e?.stack ?? ''); throw e }
}
async function build() {
  { const cib = engine.createIndexBuffer.bind(engine); engine.createIndexBuffer = (d: any, u: any, l: any) => { const n = ArrayBuffer.isView(d) ? d.byteLength : (d as any).length; return cib(n ? d : new Uint16Array(3), u, l) } }
  const t0 = Date.now()
  { const ol = console.log.bind(console), ow = console.warn?.bind(console), MUTE = G.__mute
    const wrap = (o: any) => (...a: any[]) => { PN.logs = (PN.logs ?? 0) + 1; if (MUTE && !(typeof a[0] === 'string' && a[0].startsWith('[ride]'))) return; o(...a) }
    console.log = wrap(ol); if (ow) console.warn = wrap(ow) }
  { const E = BABYLON.Engine.prototype, ce = engine.createEffect.bind(engine); engine.createEffect = (...a: any[]) => timed('effect', () => ce(...a)) }
  { const mod = BABYLON.Effect?.prototype; if (mod?._processShaderCode) { const o = mod._processShaderCode; mod._processShaderCode = function (...a: any[]) { return timed('shaderproc', () => o.apply(this, a)) } } }
  const { Scene, Vector3, Color3, Color4, HemisphericLight, DirectionalLight, FreeCamera } = BABYLON
  setFacadeTier('desktop' as any); setAnisotropyForTier('desktop')
  setRings(VIEW, MID); setBuildBudget(7); setGroundStride(1); setSignPlates(false); setTextScale(1)
  setTimeOfDay('day' as any); applyCityLook(CITY, 'day' as any); setWeather('clear' as any)
  setWeathering(1); setRoadDetail(2); setFacadeDetail(2); setGrassDetail(2); setLitter(0)
  { const r: any = await fetch(BASE + 'cities/' + CITY + '/v3/index.json?v=2'); log('fetch probe ok=', r.ok, 'ct=', r.headers?.get?.('content-type'), 'status', r.status) }
  const [src, atlas] = await Promise.all([openCity(BASE, CITY), fetch(ASSETS + 'atlas.json').then((r: any) => r.json())])
  log('opened', CITY, 'tiles', src.index.tiles?.length, (Date.now() - t0) + 'ms')
  const rides = await loadRide(BASE, CITY, 'bike', src.stamp)
  log('ride edges', rides?.edges.size)
  const index = src.index
  const scene = new Scene(engine)
  { const r = scene.render.bind(scene); scene.render = (...a: any[]) => timed('render', () => r(...a)) }
  { let t = 0, u = 0
    scene.onBeforeActiveMeshesEvaluationObservable.add(() => { t = now_() }); scene.onAfterActiveMeshesEvaluationObservable.add(() => { P.activeMeshes = (P.activeMeshes ?? 0) + now_() - t })
    scene.onBeforeDrawPhaseObservable.add(() => { u = now_() }); scene.onAfterDrawPhaseObservable.add(() => { P.draw = (P.draw ?? 0) + now_() - u; PN.draw = (PN.draw ?? 0) + 1 })
    let rr = 0; engine.onBeginFrameObservable.add(() => { rr = now_() }); engine.onEndFrameObservable.add(() => { P.frame = (P.frame ?? 0) + now_() - rr }) }
  const MIT: string = G.__mit ?? ''
  if (MIT.includes('aggr')) scene.performancePriority = BABYLON.ScenePerformancePriority.Aggressive
  if (MIT.includes('inter')) scene.performancePriority = BABYLON.ScenePerformancePriority.Intermediate
  if (MIT.includes('nopick')) scene.skipPointerMovePicking = true
  if (MIT.includes('noclear')) { scene.autoClear = false }
  scene.clearColor = new Color4(DAYLIGHT.fogColour.r, DAYLIGHT.fogColour.g, DAYLIGHT.fogColour.b, 1)
  scene.fogMode = Scene.FOGMODE_EXP; scene.fogColor = DAYLIGHT.fogColour; scene.fogDensity = DAYLIGHT.fogDensity * 0.25
  const hemi = new HemisphericLight('h', new Vector3(0, 1, 0), scene); hemi.intensity = 0.6
  const sun = new DirectionalLight('s', DAYLIGHT.sun, scene); sun.intensity = 0.8
  // (setupGroundLayers needs stencil; skipped)
  const pkg: any = { name: index.name, origin: index.origin, ground: index.ground, region: index.region, terrain: index.terrain, sea: index.sea,
    water: [], box: index.box, walls: index.walls, garden: index.garden }
  const city: any = new City(scene, pkg, atlas, ASSETS).omit(OMIT)
  const prepared = new MemoryTiles(new Map())
  city.source = prepared
  city.exists = (k: string) => src.has(k)
  const prepare = tilePreparer([], index, new ParkMap(region(index.region).park.minPieceM2))

  // route
  const proj = new Projection(index.origin)
  const edges = [...rides!.edges.values()]
  let start = edges[0].points[0]
  const pts: { x: number; z: number }[] = []
  const nodeEdges = new Map<number, any[]>()
  for (const e of edges) for (const n of [e.a, e.b]) { if (!nodeEdges.has(n)) nodeEdges.set(n, []); nodeEdges.get(n)!.push(e) }
  const used = new Set<number>()
  let cur = edges[Math.floor(edges.length / 2)], node = cur.a
  for (let i = 0; i < 400 && cur; i++) {
    used.add(cur.id)
    const fwd = cur.a === node
    const p = fwd ? cur.points : [...cur.points].reverse()
    pts.push(...p); node = fwd ? cur.b : cur.a
    const next = (nodeEdges.get(node) ?? []).filter((e: any) => !used.has(e.id))
    cur = next[0]
  }
  if (pts.length) start = pts[0]
  log('route points', pts.length, 'start', start.x | 0, start.z | 0)
  // cumulative distance
  const cum = [0]; for (let i = 1; i < pts.length; i++) cum.push(cum[i - 1] + Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z))
  const at = (d: number) => { let i = 1; while (i < cum.length - 1 && cum[i] < d) i++; const t = (d - cum[i - 1]) / Math.max(1e-6, cum[i] - cum[i - 1]); return { x: pts[i - 1].x + (pts[i].x - pts[i - 1].x) * t, z: pts[i - 1].z + (pts[i].z - pts[i - 1].z) * t } }

  // streaming
  const have = new Set<string>(); const busy = new Set<string>()
  let nMesh = 0
  const bring = async (k: string) => {
    if (have.has(k) || busy.has(k) || !src.has(k)) return
    busy.add(k)
    try {
      const raw = await timedA('srcload', () => src.load(k)); if (!raw) return
      const ready = timed('prepare', () => prepare(raw))
      prepared.tiles.set(k, ready)
      city.terrain.addTile(...(k.split(',').map(Number) as [number, number]), raw.terrain)
      timed('ingest', () => city.ingest(ready))
      have.add(k)
    } catch (e: any) { log('TILE FAIL', k, e?.stack ?? e) } finally { busy.delete(k) }
  }
  let lastWant = 0
  const want = (x: number, z: number) => {
    const cx = Math.floor(x / TILE), cz = Math.floor(z / TILE)
    for (let r = 0; r <= VIEW + 2; r++) for (let dx = -r; dx <= r; dx++) for (let dz = -r; dz <= r; dz++) if (Math.max(Math.abs(dx), Math.abs(dz)) === r) void bring(tileKey(cx + dx, cz + dz))
    for (const k of [...have]) { const [tx, tz] = k.split(',').map(Number); if (Math.max(Math.abs(tx - cx), Math.abs(tz - cz)) > VIEW + 4) { have.delete(k); src.forget(k); city.forget(k); city.terrain.dropTile(tx, tz); prepared.tiles.delete(k) } }
  }
  const cam = new FreeCamera('cam', new Vector3(start.x, 30, start.z), scene)
  cam.minZ = 0.3; cam.maxZ = 2500; scene.activeCamera = cam
  want(start.x, start.z)

  // HUD
  const HUD_W = 512, HUD_H = 128
  let hudTex: any = null
  try {
    const plane = BABYLON.MeshBuilder.CreatePlane('hud', { width: 0.5, height: 0.125 }, scene)
    plane.parent = cam; plane.position.set(-0.28, 0.2, 1); plane.isPickable = false
    hudTex = new BABYLON.DynamicTexture('hudT', { width: HUD_W, height: HUD_H }, scene, false)
    const m = new BABYLON.StandardMaterial('hudM', scene); m.diffuseTexture = hudTex; m.emissiveColor = new Color3(1, 1, 1)
    m.disableLighting = true; m.opacityTexture = hudTex; m.fogEnabled = false; plane.material = m
    plane.renderingGroupId = 3
    log('hud ok')
  } catch (e: any) { log('hud FAIL', e?.stack ?? e) }
  const drawHud = (kmh: number, fps: number) => {
    if (!hudTex) return
    try {
      const ctx = hudTex.getContext(); ctx.clearRect(0, 0, HUD_W, HUD_H)
      ctx.fillStyle = 'rgba(0,0,0,0.5)'; ctx.fillRect(0, 0, HUD_W, HUD_H)
      ctx.font = 'bold 44px sans-serif'; ctx.fillStyle = '#fff'
      ctx.fillText(`${kmh.toFixed(1)} km/h`, 12, 55); ctx.fillText(`${fps.toFixed(0)} fps`, 12, 110)
      hudTex.update()
    } catch (e: any) { log('hud draw FAIL', e?.message); hudTex = null }
  }

  let d = 0, last = Date.now(), frames = 0, lastLog = Date.now(), lastHud = 0
  const SPEED = G.__speed ?? 6, STOPAT = G.__stopAt ?? 0, H = G.__h ?? 2.0
  scene.onBeforeRenderObservable.add(() => {
    const now = Date.now(), dt = Math.min(0.1, (now - last) / 1000); last = now
    d = Math.min(d + (STOPAT && now - t0 > STOPAT ? 0 : SPEED) * dt, cum[cum.length - 1] - 10)
    const p = at(d), q = at(d + 8)
    const y = city.terrain.heightAt(p.x, p.z) + H
    cam.position.set(p.x, y, p.z)
    const ty = city.terrain.heightAt(q.x, q.z) + H
    cam.setTarget(new Vector3(q.x, ty - 0.3, q.z))
    timed('cityupdate', () => city.update(p.x, p.z))
    if (now - lastWant > 250) { lastWant = now; timed('want', () => want(p.x, p.z)) }
    frames++
    if (!G.__ft && have.size >= 20) { G.__ft = 1; log('first 20 tiles at', now - t0, 'ms') }
    if (now - lastHud > 500) { lastHud = now; drawHud(SPEED * 3.6, engine.getFps()) }
    if (now - lastLog > 5000) {
      lastLog = now
      if (G.__prof && !G.__profd && have.size >= 20) { G.__profd = 1
        for (const m of scene.materials) { const o = m.bindForSubMesh?.bind(m); if (o) m.bindForSubMesh = (...a: any[]) => timed('bind:' + m.getClassName() + ':' + m.name.slice(0, 14), () => o(...a)) }
        for (const k of ['drawElementsType', 'drawArraysType', 'bindBuffers', 'setDirectViewport', 'enableEffect', '_bindTexture', 'bindUniformBufferBase']) { const o = engine[k]; if (typeof o === 'function') { const b = o.bind(engine); engine[k] = (...a: any[]) => timed('eng:' + k, () => b(...a)) } }
        for (const [C, names] of [[BABYLON.RenderingGroup, ['render', '_renderOpaque', '_renderAlphaTest', '_renderTransparent', '_renderSorted', '_renderUnsorted', 'prepare', 'dispatch']], [BABYLON.SubMesh, ['render', '_getMaterial']], [BABYLON.Scene, ['_renderForCamera', '_evaluateSubMesh', '_renderingManager']]] as any) for (const n of names) { const o = C?.prototype?.[n]; if (typeof o === 'function') C.prototype[n] = function (...a: any[]) { return timed('C:' + (C.name || '?') + '.' + n, () => o.apply(this, a)) } }
        const rm = BABYLON.Mesh.prototype._processRendering; if (rm) BABYLON.Mesh.prototype._processRendering = function (...a: any[]) { return timed('processRendering', () => rm.apply(this, a)) } }
      { const f = Math.max(1, frames - (G.__pf ?? 0)); G.__pf = frames; const o = Object.keys(P).map(k => `${k}=${(P[k] / f).toFixed(1)}`).join(' '); log(`PERF/frame(${f}fr) ${o} logs=${PN.logs ?? 0} eff#=${PN.effect ?? 0} srcload#=${PN.srcload ?? 0}`); for (const k of Object.keys(P)) P[k] = 0; PN.logs = 0; PN.effect = 0; PN.srcload = 0 }
      log(`t=${((now - t0) / 1000) | 0}s d=${d | 0}m fps=${engine.getFps().toFixed(1)} tiles=${have.size} meshes=${scene.meshes.length} active=${scene.getActiveMeshes().length} mats=${scene.materials.length}`)
    }
  })

  // screenshot: render the scene to a texture, read the pixels back, emit as base64 raw RGBA lines ("[px] ..") for tools to decode
  const SNAP_AT = G.__snapAt ?? 0
  if (SNAP_AT) setTimeout(async () => {
    try {
      const W = 640, Hh = 400
      const rt = new BABYLON.RenderTargetTexture('snap', { width: W, height: Hh }, scene, false)
      rt.activeCamera = cam; rt.renderList = null as any; (rt as any).renderList = scene.meshes
      scene.customRenderTargets.push(rt)
      rt.refreshRate = 0
      await new Promise((r) => setTimeout(r, 1500))
      const px = await rt.readPixels()
      scene.customRenderTargets.length = 0
      const u8 = new Uint8Array(px.buffer ?? px)
      log('snap bytes', u8.length)
      const b64 = (a: Uint8Array) => { const T = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/'; let o = ''; for (let i = 0; i < a.length; i += 3) { const n = (a[i] << 16) | ((a[i + 1] ?? 0) << 8) | (a[i + 2] ?? 0); o += T[n >> 18] + T[(n >> 12) & 63] + (i + 1 < a.length ? T[(n >> 6) & 63] : '=') + (i + 2 < a.length ? T[n & 63] : '=') } return o }
      const s = b64(u8)
      console.log('[px] START ' + W + ' ' + Hh)
      for (let i = 0; i < s.length; i += 4000) console.log('[px] ' + s.slice(i, i + 4000))
      console.log('[px] END')
    } catch (e: any) { log('snap FAIL', String(e?.message ?? e)) }
  }, SNAP_AT)
  log('scene ready', Date.now() - t0, 'ms')
  return scene
}
