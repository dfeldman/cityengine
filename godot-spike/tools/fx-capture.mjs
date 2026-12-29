// In-page (page.evaluate): the game's own compiled shaders and what each material feeds them, for tools/bjs2godot.mjs.
// One frame is rendered with every mesh forcing a full material rebind; after each bind the effect's uploaded values are read back:
// the pipeline context's value cache (numbers and vectors as uploaded), the matrices and textures as set (patched setters).
// Returns { effects: {id: {v, f, attrs}}, mats: {key: {effect, cls, name, u: {name: number[]}, m: {name: number[16]}, t: {name: texId}, cull, alpha, side}},
//           textures: {texId: {kind, w, h, wrapU, wrapV, mode, png? | f32?, why?}}, meshMat: {meshUniqueId: [matKey per subMesh]} }.
// Keys: material uniqueId + ':' + effect uniqueId (one material can bind different effects, e.g. with/without instances).
export async function captureEffects(opts = {}) {
  const s = window.__scene, eng = s.getEngine()
  const meshes = s.meshes.filter((m) => m.isEnabled() && m.isVisible && m.subMeshes?.length)
  let anyFx = null
  for (const m of meshes) { for (const sm of m.subMeshes) if (sm.effect) { anyFx = sm.effect; break } if (anyFx) break }
  if (!anyFx) return { error: 'no effects' }
  const EffectP = Object.getPrototypeOf(anyFx), PcP = Object.getPrototypeOf(anyFx._pipelineContext)
  // patched setters: matrices and textures are not in the value cache as values
  const saved = { setMatrix: PcP.setMatrix, setMatrices: PcP.setMatrices, setMatrix3x3: PcP.setMatrix3x3, setMatrix2x2: PcP.setMatrix2x2, setTexture: EffectP.setTexture, setTextureArray: EffectP.setTextureArray }
  PcP.setMatrix = function (n, m) { (this.__m ??= {})[n] = Array.from(m.m ?? m); return saved.setMatrix.call(this, n, m) }
  PcP.setMatrices = function (n, a) { (this.__m ??= {})[n] = Array.from(a); return saved.setMatrices.call(this, n, a) }
  if (saved.setMatrix3x3) PcP.setMatrix3x3 = function (n, a) { (this.__m ??= {})[n] = Array.from(a); return saved.setMatrix3x3.call(this, n, a) }
  if (saved.setMatrix2x2) PcP.setMatrix2x2 = function (n, a) { (this.__m ??= {})[n] = Array.from(a); return saved.setMatrix2x2.call(this, n, a) }
  // uniform arrays go straight to the GPU, uncached: kept as set
  const arrSetters = Object.getOwnPropertyNames(PcP).filter((k) => /^set\w*Array\d?$/.test(k) && typeof PcP[k] === 'function')
  for (const k of arrSetters) { const f = PcP[k]; saved[k] = f; PcP[k] = function (n, a) { (this.__a ??= {})[n] = Array.from(a); return f.call(this, n, a) } }
  EffectP.setTexture = function (ch, t) { (this.__t ??= {})[ch] = t; return saved.setTexture.call(this, ch, t) }
  if (saved.setTextureArray) EffectP.setTextureArray = function (ch, t) { (this.__t ??= {})[ch] = t; return saved.setTextureArray.call(this, ch, t) }
  const effects = {}, mats = {}, texObjs = new Map(), meshMat = {}
  const fxId = (e) => {
    const id = 'e' + e.uniqueId
    // the source as the driver got it (gl.getShaderSource): Babylon's own copies can differ from what was compiled
    let gv = null, gf = null
    try { const gl = eng._gl, prog = e._pipelineContext?.program; for (const sh of gl.getAttachedShaders(prog) ?? []) { const src = gl.getShaderSource(sh); if (gl.getShaderParameter(sh, gl.SHADER_TYPE) === gl.VERTEX_SHADER) gv = src; else gf = src } } catch { /* keep Babylon's */ }
    if (!effects[id]) effects[id] = { v: gv ?? e._vertexSourceCode ?? e.vertexSourceCode, f: gf ?? e._fragmentSourceCode ?? e.fragmentSourceCode, fromGl: !!(gv && gf), attrs: e.getAttributesNames?.() ?? [], name: e.name?.vertex ?? e.name?.vertexElement ?? String(e.name?.vertex ?? '') }
    return id
  }
  const texId = (t) => { if (!t) return null; if (!texObjs.has(t)) texObjs.set(t, 't' + t.uniqueId); return texObjs.get(t) }
  const snap = (mat, mesh, effect) => {
    if (!effect) return null
    const key = mat.uniqueId + ':' + effect.uniqueId
    if (mats[key]) return key
    const pc = effect._pipelineContext, u = {}, vc = pc?._valueCache ?? {}
    for (const [n, v] of Object.entries(pc?.__a ?? {})) u[n] = v
    for (const [n, v] of Object.entries(vc)) if (typeof v === 'number') u[n] = [v]; else if (v && v.length != null && typeof v[0] === 'number') u[n] = Array.from(v)
    // arrays set with setArray* are uploaded straight (not cached): read them from the uniform locations' last values if Babylon kept them
    const t = {}
    for (const [ch, tex] of Object.entries(effect.__t ?? {})) t[ch] = texId(tex)
    mats[key] = { effect: fxId(effect), cls: mat.getClassName(), name: mat.name, u, m: { ...(pc?.__m ?? {}) }, t,
      cull: mat.backFaceCulling !== false, side: mat.sideOrientation ?? null, alpha: mat.alpha ?? 1, blend: !!mat.needAlphaBlendingForMesh?.(mesh),
      alphaMode: mat.alphaMode ?? null, test: !!mat.needAlphaTesting?.(), depthWrite: !mat.disableDepthWrite, zOffset: mat.zOffset ?? 0, wire: !!mat.wireframe }
    return key
  }
  // force a full bind for every mesh in the capture frame, and read the effect after it
  const obs = []
  const seenMat = new Set()
  for (const m of meshes) obs.push([m.onBeforeRenderObservable, m.onBeforeRenderObservable.add(() => s.resetCachedMaterial())])
  const mlist = new Set(); for (const m of meshes) for (const sm of m.subMeshes) { const mt = sm.getMaterial?.() ?? m.material; if (mt) mlist.add(mt) }
  for (const mt of mlist) { if (seenMat.has(mt)) continue; seenMat.add(mt); obs.push([mt.onBindObservable, mt.onBindObservable.add((mesh) => {
    // (the effect bound for this mesh: the submesh's draw wrapper; for a plain mesh the material's own)
    for (const sm of mesh.subMeshes ?? []) { const mm = sm.getMaterial?.() ?? mesh.material; if (mm !== mt || !sm.effect) continue
      const k = snap(mt, mesh, sm.effect); const list = meshMat[mesh.uniqueId] ??= []; list[mesh.subMeshes.indexOf(sm)] = k }
  })]) }
  try { s.render() } finally {
    for (const [o, h] of obs) o.remove(h)
    Object.assign(PcP, { setMatrix: saved.setMatrix, setMatrices: saved.setMatrices }); if (saved.setMatrix3x3) PcP.setMatrix3x3 = saved.setMatrix3x3; if (saved.setMatrix2x2) PcP.setMatrix2x2 = saved.setMatrix2x2
    for (const k of arrSetters) PcP[k] = saved[k]
    EffectP.setTexture = saved.setTexture; if (saved.setTextureArray) EffectP.setTextureArray = saved.setTextureArray
  }
  // textures: 2D as PNG (8-bit) or float32 (base64); arrays and cubes noted for now
  const textures = {}
  const b64 = (a) => { const u8 = new Uint8Array(a.buffer, a.byteOffset, a.byteLength); let x = ''; for (let i = 0; i < u8.length; i += 0x8000) x += String.fromCharCode(...u8.subarray(i, i + 0x8000)); return btoa(x) }
  const toPng = (px, w, h) => { const c = document.createElement('canvas'); c.width = w; c.height = h; const g = c.getContext('2d'); const id = g.createImageData(w, h); id.data.set(px); g.putImageData(id, 0, 0); return c.toDataURL('image/png').slice(22) }
  const maxPx = opts.maxPx ?? 4096 * 4096
  for (const [t, id] of texObjs) {
    const it = t._texture ?? t.getInternalTexture?.(), sz = t.getSize?.() ?? { width: it?.width, height: it?.height }
    const r = { kind: t.getClassName?.() ?? '?', w: sz.width, h: sz.height, wrapU: t.wrapU, wrapV: t.wrapV, mode: t.samplingMode ?? it?.samplingMode, invertY: !!t.invertY,
      cube: !!(t.isCube || it?.isCube), is2DArray: !!(it?.is2DArray), is3D: !!it?.is3D, depth: it?.depth ?? 0, type: it?.type, format: it?.format, name: (t.name ?? '').slice(0, 80) }
    textures[id] = r
    if (r.is2DArray && r.depth > 0 && r.w * r.h * r.depth <= maxPx * 2) {
      // a 2D array (facade pages, shop interiors): each layer read through a framebuffer, stacked top to bottom in one PNG (layers = depth)
      try {
        const gl = s.getEngine()._gl, tex = it._hardwareTexture?.underlyingResource
        const prev = gl.getParameter(gl.FRAMEBUFFER_BINDING), fb = gl.createFramebuffer(); gl.bindFramebuffer(gl.FRAMEBUFFER, fb)
        const all = new Uint8Array(r.w * r.h * 4 * r.depth), one = new Uint8Array(r.w * r.h * 4)
        for (let l = 0; l < r.depth; l++) {
          gl.framebufferTextureLayer(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, tex, 0, l)
          if (gl.checkFramebufferStatus(gl.FRAMEBUFFER) !== gl.FRAMEBUFFER_COMPLETE) throw new Error('fb incomplete')
          gl.readPixels(0, 0, r.w, r.h, gl.RGBA, gl.UNSIGNED_BYTE, one); all.set(one, l * one.length)
        }
        gl.bindFramebuffer(gl.FRAMEBUFFER, prev); gl.deleteFramebuffer(fb)
        r.png = toPng(all, r.w, r.h * r.depth); r.layers = r.depth
      } catch (e) { r.why = 'array: ' + String(e).slice(0, 100) }
      continue
    }
    if (r.cube || r.is2DArray || r.is3D) { r.why = 'array/cube not read yet'; continue }
    if (!r.w || r.w * r.h > maxPx) { r.why = 'size'; continue }
    try {
      const px = await t.readPixels(0, 0, null, true, true)
      if (!px) { r.why = 'null'; continue }
      if (px instanceof Float32Array || px instanceof Uint16Array) r.f32 = b64(px instanceof Float32Array ? px : Float32Array.from(px)), r.channels = px.length / (r.w * r.h)
      else { const u8 = px instanceof Uint8Array || px instanceof Uint8ClampedArray ? px : Uint8Array.from(px); if (u8.length === r.w * r.h * 4) r.png = toPng(u8, r.w, r.h); else r.why = 'len ' + u8.length }
    } catch (e) { r.why = String(e).slice(0, 120) }
  }
  const cp = s.activeCamera?.globalPosition ?? s.activeCamera?.position
  return { effects, mats, textures, meshMat, cam: cp ? [cp.x, cp.y, cp.z] : null }
}
