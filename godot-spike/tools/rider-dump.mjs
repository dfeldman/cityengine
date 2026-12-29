// Godot spike: capture the player (avatar kit body + bike, src/render/rider.ts) for src/rider.cpp.
//   node godot-spike/tools/rider-dump.mjs [--city=paris-centre --at=48.8606,2.3376] [--frames=32] [--out=../godot-tools/dump/rider]
// The game is loaded, the render loop stopped, and the rider stepped by hand through CYCLES pedal strokes (rider.update with an
// explicit crank angle, at the spot, heading 0); the last stroke is sampled FRAMES times. Each frame is one row of a matrix
// palette: the skeleton's bones (already times the body's world matrix) and then one entry per bike part (its world matrix).
// The wheels are held still (bike.update gets no distance); src/rider.cpp spins them about their centres.
// Writes <out>.json (meshes: pos/nrm/uv/idx/bi/bw as base64 floats, sub-meshes, materials; palette; chase offset) and <out>.tex/*.png.
// Needs window.__rider (game.ts, set with riderReady).
import { chromium } from 'playwright'
import { mkdirSync, writeFileSync } from 'node:fs'
import { resolve, dirname } from 'node:path'

const arg = (n, f = '') => { const h = process.argv.slice(2).find((a) => a.startsWith(`--${n}=`)); return h ? h.slice(n.length + 3) : f }
const OUT = resolve(arg('out', '../godot-tools/dump/rider'))
const FRAMES = Number(arg('frames', '32')), CYCLES = 3, SPEED = Number(arg('speed', '6'))
mkdirSync(dirname(OUT), { recursive: true })
const profile = '/private/tmp/claude-501/perf-chrome-profile'
const ctx = await chromium.launchPersistentContext(profile, { channel: 'chrome', headless: false, viewport: { width: 1000, height: 700 }, args: ['--ignore-gpu-blocklist'] })
const page = ctx.pages()[0] ?? await ctx.newPage()
page.on('console', (m) => { if (m.type() === 'error') console.log('page:', m.text().slice(0, 200)) })
await page.goto(`http://localhost:5200/dash.html?city=${arg('city', 'paris-centre')}&at=${arg('at', '48.8606,2.3376')}&mode=debug`)
await page.waitForFunction('window.gameReady === true && window.riderReady === true && !!window.__rider', null, { timeout: 300_000 })
await page.waitForTimeout(Number(arg('settle', '20')) * 1000)   // clothes and hair arrive over a few seconds

const res = await page.evaluate(async ({ FRAMES, CYCLES, SPEED }) => {
  const r = window.__rider, s = window.__scene, eng = s.getEngine(), cam = s.activeCamera
  // where the chase camera sits relative to the rider, in the rider's heading frame (Babylon: +z forward, +x right)
  const rp = r.root.position.clone(), q = r.root.rotationQuaternion, cp = cam.globalPosition ?? cam.position
  const heading = q ? q.toEulerAngles().y : r.root.rotation.y
  const d = cp.subtract(rp), sn = Math.sin(heading), cs = Math.cos(heading)
  const chase = { right: d.x * cs - d.z * sn, up: d.y, fwd: d.x * sn + d.z * cs, fov: cam.fov }
  eng.stopRenderLoop()
  const avatar = r.avatar, bike = r.bike
  // wheels held still (Godot spins them from road speed, the legs from cadence, as the game does)
  if (bike) { const bu = bike.update.bind(bike); bike.update = (c) => bu(c, 0) }
  const meshes = r.meshes().filter((m) => m.getVerticesData('position') && m.getIndices()?.length)
  // the wheel radius, from a wheel part's rest AABB (Godot spins the wheels about their centre)
  let R = 0.34
  for (const m of bike?.getMeshes() ?? []) if (/wheel/i.test(m.name) || /wheel/i.test(m.parent?.name ?? '')) { const b = m.getBoundingInfo().boundingBox; R = Math.max(0.2, (b.maximum.y - b.minimum.y) / 2); break }
  const dt = (2 * Math.PI * R) / SPEED / FRAMES
  const skel = avatar.skeleton ?? meshes.find((m) => m.skeleton)?.skeleton, nb = skel.bones.length
  const bikeMeshes = meshes.filter((m) => !m.skeleton)
  const P = nb + bikeMeshes.length, pal = new Float32Array(FRAMES * P * 16)
  const crankLog = []
  const B = window.BABYLON ?? null
  for (let k = 0; k < CYCLES * FRAMES; k++) {
    const crank = (k / FRAMES) * 2 * Math.PI
    r.update(dt, { x: 0, z: 0 }, 0, SPEED, crank, 0, true, -0.05, 0)
    const f = k - (CYCLES - 1) * FRAMES; if (f < 0) continue
    crankLog.push(+avatar.animator.crank.toFixed(3))
    skel.prepare(true)
    const body = meshes.find((m) => m.skeleton), W = body.computeWorldMatrix(true)
    const bm = skel.getTransformMatrices(body)
    for (let b = 0; b < nb; b++) {
      // Babylon row-vector order: v * bone * world
      const M = W.constructor.FromArray(bm, b * 16).multiply(W)
      pal.set(M.m, (f * P + b) * 16)
    }
    bikeMeshes.forEach((m, j) => pal.set(m.computeWorldMatrix(true).m, (f * P + nb + j) * 16))
  }
  const b64 = (a) => { const u = new Uint8Array(a.buffer, a.byteOffset, a.byteLength); let s = ''; for (let i = 0; i < u.length; i += 0x8000) s += String.fromCharCode(...u.subarray(i, i + 0x8000)); return btoa(s) }
  const toPng = (px, w, h) => { const c = document.createElement('canvas'); c.width = w; c.height = h; const g = c.getContext('2d')
    const id = g.createImageData(w, h); id.data.set(px); g.putImageData(id, 0, 0); return c.toDataURL('image/png').slice(22) }
  const mats = {}, why = {}
  const matRec = async (m) => {
    if (!m) return ''
    if (mats[m.name]) return m.name
    const c = m.albedoColor ?? m.diffuseColor ?? { r: 1, g: 1, b: 1 }
    const rec = { cls: m.getClassName(), color: [c.r, c.g, c.b], alpha: m.alpha ?? 1, rough: m.roughness ?? null, metal: m.metallic ?? null,
      blend: !!m.needAlphaBlending?.(), test: !!m.needAlphaTesting?.(), back: m.backFaceCulling, linear: m.getClassName() === 'PBRMaterial' }
    const t = m.albedoTexture ?? m.diffuseTexture
    if (t) {
      try {
        const { width: w, height: h } = t.getSize(); let px = await t.readPixels()
        if (px && !(px instanceof Uint8Array || px instanceof Uint8ClampedArray)) { const f = px; px = new Uint8Array(f.length); for (let i = 0; i < f.length; i++) px[i] = Math.min(255, Math.max(0, f[i] * 255)) }
        if (px && px.length === w * h * 4) { rec.png = toPng(px, w, h); rec.w = w; rec.h = h; rec.invertY = !!t.invertY; rec.texAlpha = !!t.hasAlpha; rec.u = [t.uScale, t.vScale, t.uOffset, t.vOffset] }
        else why[m.name] = 'pixels ' + (px?.length ?? 'null')
      } catch (e) { why[m.name] = String(e) }
    }
    mats[m.name] = rec; return m.name
  }
  const out = []
  for (const m of meshes) {
    const nv = m.getTotalVertices(), mat = m.material, multi = mat?.getClassName() === 'MultiMaterial'
    const rec = { name: m.name, v: nv, enabled: m.isEnabled(), sub: [] }
    for (const sm of m.subMeshes ?? []) rec.sub.push({ start: sm.indexStart, count: sm.indexCount, mat: await matRec(multi ? mat.subMaterials[sm.materialIndex] : mat) })
    const get = (k, n) => { const a = m.getVerticesData(k); return a && a.length === nv * n ? b64(Float32Array.from(a)) : null }
    rec.pos = get('position', 3); rec.nrm = get('normal', 3); rec.uv = get('uv', 2); rec.col = get('color', 4)
    rec.idx = b64(Uint32Array.from(m.getIndices()))
    if (m.skeleton) { rec.bi = get('matricesIndices', 4); rec.bw = get('matricesWeights', 4); rec.extra = !!m.getVerticesData('matricesIndicesExtra'); rec.inf = m.numBoneInfluencers }
    else rec.bone = nb + bikeMeshes.indexOf(m)
    { const b = m.getBoundingInfo().boundingBox; rec.centre = [b.center.x, b.center.y, b.center.z] }
    out.push(rec)
  }
  return { frames: FRAMES, bones: nb, palette: P, pal: b64(pal), meshes: out, mats, why, chase, wheelR: R, strokeMetres: 2 * Math.PI * R, crankLog }
}, { FRAMES, CYCLES, SPEED })

mkdirSync(OUT + '.tex', { recursive: true })
for (const [name, m] of Object.entries(res.mats)) if (m.png) { m.file = name.replace(/[^\w.-]+/g, '_') + '.png'; writeFileSync(`${OUT}.tex/${m.file}`, Buffer.from(m.png, 'base64')); delete m.png }
writeFileSync(OUT + '.json', JSON.stringify(res))
console.log(`rider: ${res.meshes.length} meshes (${res.meshes.filter((m) => m.bi).length} skinned), ${res.bones} bones, palette ${res.palette}, ${Object.keys(res.mats).length} materials, wheel r ${res.wheelR.toFixed(3)}`)
console.log('chase', JSON.stringify(res.chase), 'crank', res.crankLog.slice(0, 4).join(','), '…', res.crankLog.at(-1))
console.log('meshes', res.meshes.map((m) => `${m.name}${m.extra ? '!extra' : ''}${m.enabled ? '' : '(off)'}`).join(' '))
if (Object.keys(res.why).length) console.log('tex why', JSON.stringify(res.why))
await ctx.close()
