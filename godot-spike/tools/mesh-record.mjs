// Shared mesh recorder for dump-scene.mjs and dump-tiles.mjs. `installRecorder` runs in the page (page.evaluate(installRecorder)) and
// defines window.__recBegin / __recEnd / __recAllItems / __rec; `makeSink` is the Node side: the binary file the page streams into.
// Record schema: see dump-scene.mjs (name/world/v/i/skinned/sub/layer/group/shadow/thin/inst + pos/nrm/col/colf/uv/idx/thinM/tinst/crowd fields).
import { openSync, writeSync, closeSync, statSync } from 'node:fs'

/** Node side. sink.open(path[, append]) starts a .bin (offsets count from 0, or from the old size when appending); sink.close() returns its size. */
export async function makeSink(page) {
  let fd = null, off = 0
  await page.exposeFunction('__dumpPut', (b64) => { const b = Buffer.from(b64, 'base64'); writeSync(fd, b); const o = off; off += b.length; return o })
  await page.exposeFunction('__dumpOpen', (path, append) => { if (fd !== null) closeSync(fd); off = append ? (() => { try { return statSync(path).size } catch { return 0 } })() : 0; fd = openSync(path, append ? 'a' : 'w'); return off })
  await page.exposeFunction('__dumpClose', () => { if (fd !== null) closeSync(fd); fd = null; return off })
  return {
    open: (path, append = false) => { if (fd !== null) closeSync(fd); off = append ? (() => { try { return statSync(path).size } catch { return 0 } })() : 0; fd = openSync(path, append ? 'a' : 'w') },
    close: () => { if (fd !== null) closeSync(fd); fd = null; return off },
    get bytes() { return off },
  }
}

/** In the page. Items are { m, idx?: instance indices (thin-instanced meshes: only these copies are recorded), insts?: world matrices of InstancedMesh copies }. */
export function installRecorder() {
  const w = window
  w.__recCache = null
  let saved = null
  // stop the render loop (the dump awaits between pieces; a frame in between would rebind the vertex arrays); __recEnd puts it back
  w.__recBegin = () => {
    const e = w.__scene.getEngine(), gl = e._gl
    saved = e._activeRenderLoops.slice(); e.stopRenderLoop()
    gl.bindVertexArray(null); e._cachedVertexArrayObject = null
  }
  w.__recEnd = () => {
    const e = w.__scene.getEngine(), gl = e._gl
    gl.bindVertexArray(null); e._cachedVertexArrayObject = null
    if (saved) for (const f of saved) e.runRenderLoop(f)
    saved = null; w.__recCache = null
  }
  // every enabled, visible, non-instanced mesh with its enabled instances (dump-scene's selection)
  w.__recAllItems = () => {
    const s = w.__scene, items = [], bySrc = new Map()
    for (const m of s.meshes) { if (!m.isEnabled() || !m.isVisible || m.getClassName() === 'InstancedMesh') continue; const it = { m, idx: null, insts: [] }; bySrc.set(m, it); items.push(it) }
    for (const m of s.meshes) if (m.getClassName() === 'InstancedMesh' && m.isEnabled() && m.isVisible && bySrc.has(m.sourceMesh)) bySrc.get(m.sourceMesh).insts.push(Array.from(m.computeWorldMatrix(true).m))
    return items
  }
  w.__rec = async (items, opts = {}) => {
    const s = w.__scene, mats = new Map(), out = [], e = s.getEngine(), gl = e._gl
    const posed = !!opts.posed, cache = w.__recCache
    const skipped = {}
    // tile meshes free their CPU copies after upload (geometry.clearCachedData): read the GL buffer back
    const glRead = (target, db) => { const b = db?.underlyingResource; if (!b) return null; gl.bindBuffer(target, b)
      const n = gl.getBufferParameter(target, gl.BUFFER_SIZE), u = new Uint8Array(n); gl.getBufferSubData(target, 0, u); gl.bindBuffer(target, null); return u }
    const attr0 = (m, kind, comps) => {
      const cpu = m.getVerticesData(kind); if (cpu) return { data: cpu, size: cpu.length / Math.max(1, m.getTotalVertices() || cpu.length / comps) }
      const vb = m.getVertexBuffer(kind); if (!vb) return null
      const u = glRead(gl.ARRAY_BUFFER, vb.getBuffer()); if (!u) return null
      const size = vb.getSize(), stride = vb.byteStride, off = vb.byteOffset, dv = new DataView(u.buffer)
      const n = Math.floor((u.length - off) / stride), f = new Float32Array(n * size), T = vb.type
      const es = T === 5126 ? 4 : T === 5123 || T === 5122 ? 2 : 1
      for (let i = 0; i < n; i++) for (let k = 0; k < size; k++) { const o = off + i * stride + k * es
        let x = T === 5126 ? dv.getFloat32(o, true) : T === 5121 ? dv.getUint8(o) : T === 5120 ? dv.getInt8(o) : T === 5123 ? dv.getUint16(o, true) : dv.getInt16(o, true)
        if (vb.normalized && T !== 5126) x /= T === 5121 ? 255 : T === 5120 ? 127 : T === 5123 ? 65535 : 32767
        f[i * size + k] = x }
      return { data: f, size }
    }
    const indices0 = (m) => { const cpu = m.getIndices(); if (cpu && cpu.length) return cpu
      const g = m.geometry, db = g?.getIndexBuffer?.(); const u = glRead(gl.ELEMENT_ARRAY_BUFFER, db); if (!u) return null
      return db.is32Bits ? new Uint32Array(u.buffer, 0, u.length >> 2) : Uint32Array.from(new Uint16Array(u.buffer, 0, u.length >> 1)) }
    // (the tile exporter records a pooled mesh once per tile it has copies in: the read-back is kept for the stop)
    const attr = (m, kind, comps) => { if (!cache) return attr0(m, kind, comps); const k = m.uniqueId + kind; if (!cache.has(k)) cache.set(k, attr0(m, kind, comps)); return cache.get(k) }
    const indices = (m) => { if (!cache) return indices0(m); const k = m.uniqueId + 'idx'; if (!cache.has(k)) cache.set(k, indices0(m)); return cache.get(k) }
    const b64 = (ta) => { const u = new Uint8Array(ta.buffer, ta.byteOffset, ta.byteLength); let str = ''; for (let i = 0; i < u.length; i += 0x8000) str += String.fromCharCode.apply(null, u.subarray(i, i + 0x8000)); return btoa(str) }
    // batch pieces so each bridge call carries a few MB
    let batch = [], bytes = 0
    const flush = async () => { if (!batch.length) return; const tot = batch.reduce((a, p) => a + p.ta.byteLength, 0), u = new Uint8Array(tot); let o = 0
      for (const p of batch) { u.set(new Uint8Array(p.ta.buffer, p.ta.byteOffset, p.ta.byteLength), o); p.rel = o; o += p.ta.byteLength }
      const base = await w.__dumpPut(b64(u)); for (const p of batch) p.rec[p.key] = base + p.rel; batch = []; bytes = 0 }
    const put = async (rec, key, ta) => { batch.push({ rec, key, ta }); bytes += ta.byteLength; if (bytes > 4e6) await flush() }
    const matKey = (m) => {
      if (!m) return -1
      if (mats.has(m)) return mats.get(m).id
      const c = m.diffuseColor ?? m.albedoColor ?? m.emissiveColor ?? null
      const r = { id: mats.size, cls: m.getClassName(), name: m.name, color: c ? [c.r, c.g, c.b] : null, alpha: m.alpha, back: m.backFaceCulling,
        transp: m.needAlphaBlending ? m.needAlphaBlending() : false, test: m.needAlphaTesting ? m.needAlphaTesting() : false, shader: m.getClassName() === 'ShaderMaterial' ? (m._shaderPath?.vertex ?? m._shaderPath ?? '') + '' : undefined,
        tex: !!(m.diffuseTexture || m.albedoTexture || m.getActiveTextures?.().length) }
      mats.set(m, r); return r.id
    }
    // the slice of a per-copy buffer for the chosen copies (all, or the listed indices)
    const pick = (a, n, idx, count) => { if (!idx) return a.subarray(0, count * n); const f = new Float32Array(idx.length * n); for (let j = 0; j < idx.length; j++) for (let k = 0; k < n; k++) f[j * n + k] = a[idx[j] * n + k]; return f }
    for (const it of items) {
      const m = it.m, idx = it.idx ?? null
      // it.bare: the mesh alone, no copies, even while hidden (a kit: the tree models, whose copies Godot places itself)
      if (!it.bare && (!m.isEnabled() || !m.isVisible || m.getClassName() === 'InstancedMesh')) continue
      if (idx && !idx.length) continue
      // --posed: skinned meshes in their current pose (Mesh.applySkeleton bakes the bones into the CPU positions)
      if (posed && m.skeleton && m.getVerticesData('position')) { try { m.applySkeleton(m.skeleton) } catch { /* keep bind pose */ } }
      const P = attr(m, 'position', 3); if (!P) { const k = m.name.replace(/[\d_:#.\-\s].*$/, '') || m.getClassName(); skipped[k] = (skipped[k] ?? 0) + 1; continue }
      const nv = P.data.length / P.size, pos = new Float32Array(nv * 3)
      for (let i = 0; i < nv; i++) { pos[i * 3] = P.data[i * P.size]; pos[i * 3 + 1] = P.data[i * P.size + 1]; pos[i * 3 + 2] = P.data[i * P.size + 2] }
      const ix = indices(m)
      if (!ix || !ix.length) { skipped.noIndex = (skipped.noIndex ?? 0) + 1; continue }
      const wm = m.computeWorldMatrix(true).m
      const mat = m.material
      const multi = mat && mat.getClassName() === 'MultiMaterial'
      const thinAll = m.thinInstanceCount || 0
      const rec = { name: m.name, world: Array.from(wm), v: nv, i: ix.length, skinned: !!(m.skeleton || m.morphTargetManager),
        sub: (m.subMeshes ?? []).map((sm) => ({ start: sm.indexStart, count: sm.indexCount, mat: matKey(multi ? mat.subMaterials[sm.materialIndex] : mat) })),
        layer: m.layerMask, group: m.renderingGroupId, shadow: !!m.receiveShadows, thin: it.bare ? 0 : idx ? idx.length : thinAll, inst: it.insts ?? [], uid: m.uniqueId }
      await put(rec, 'pos', pos)
      const N = attr(m, 'normal', 3); if (N && N.data.length / N.size === nv) { const f = new Float32Array(nv * 3); for (let i = 0; i < nv; i++) for (let k = 0; k < 3; k++) f[i * 3 + k] = N.data[i * N.size + k]; await put(rec, 'nrm', f) }
      const C = attr(m, 'color', 4)
      if (C && C.data.length / C.size === nv) { const u = new Uint8Array(nv * 4)
        for (let i = 0; i < nv; i++) for (let k = 0; k < 4; k++) u[i * 4 + k] = Math.max(0, Math.min(255, Math.round((k < C.size ? C.data[i * C.size + k] : 1) * 255)))
        await put(rec, 'col', u)
        // the road shaders' vertex alpha is a signed half-width in metres (negative on pavements): 8 bits clamped to 0..1 lose it, so keep the floats
        let out2 = false; for (let i = 0; i < nv && !out2; i++) for (let k = 0; k < C.size; k++) { const x = C.data[i * C.size + k]; if (x < 0 || x > 1) { out2 = true; break } }
        if (out2) { const f = new Float32Array(nv * 4); for (let i = 0; i < nv; i++) for (let k = 0; k < 4; k++) f[i * 4 + k] = k < C.size ? C.data[i * C.size + k] : 1; await put(rec, 'colf', f) } }
      const UV = attr(m, 'uv', 2); if (UV && UV.data.length / UV.size === nv) { const f = new Float32Array(nv * 2); for (let i = 0; i < nv; i++) { f[i * 2] = UV.data[i * UV.size]; f[i * 2 + 1] = UV.data[i * UV.size + 1] } await put(rec, 'uv', f) }
      await put(rec, 'idx', ix instanceof Uint32Array ? ix : new Uint32Array(ix))
      // crowd bodies (crowd-baked.ts mergedVariant): the skinning inputs, the baked animation texture (RGBA float, 4 texels per bone, one row per
      // frame), the hair-cut texture, and the per-instance buffers (settings = start,end,offset,fps; color = 4 packed rgb floats; crowdFrame)
      if (m.bakedVertexAnimationManager && /\.crowd$/.test(m.material?.name ?? '')) {
        try {
          const BI = attr(m, 'matricesIndices', 4), BW = attr(m, 'matricesWeights', 4), CU = attr(m, 'crowdUV', 2)
          const four = (A) => { const f = new Float32Array(nv * 4); for (let i = 0; i < nv; i++) for (let k = 0; k < 4; k++) f[i * 4 + k] = k < A.size ? A.data[i * A.size + k] : 0; return f }
          if (BI && BW && BI.data.length / BI.size === nv && BW.data.length / BW.size === nv) { await put(rec, 'bi', four(BI)); await put(rec, 'bw', four(BW)) }
          if (CU && CU.data.length / CU.size === nv) { const f = new Float32Array(nv * 2); for (let i = 0; i < nv; i++) { f[i * 2] = CU.data[i * CU.size]; f[i * 2 + 1] = CU.data[i * CU.size + 1] } await put(rec, 'cuv', f) }
          if (C && C.data.length / C.size === nv && C.size === 4) { const f = new Float32Array(nv); for (let i = 0; i < nv; i++) f[i] = Math.round(C.data[i * 4 + 3]); await put(rec, 'part', f) }
          const tex = m.bakedVertexAnimationManager.texture
          if (tex) {
            const sz = tex.getSize(); let px = cache?.get('anim' + tex.uniqueId) ?? await tex.readPixels()
            if (cache) cache.set('anim' + tex.uniqueId, px)
            if (px && px.length === sz.width * sz.height * 4) { if (!(px instanceof Float32Array)) { px = Float32Array.from(px); if (cache) cache.set('anim' + tex.uniqueId, px) } rec.animW = sz.width; rec.animH = sz.height; await put(rec, 'anim', px) }
            else rec.animWhy = `readPixels ${px?.constructor?.name} ${px?.length} vs ${sz.width}x${sz.height}`
          }
          const hair = m.material?.pluginManager?.getPlugin?.('CrowdTint')?.hair
          if (hair?.isReady?.()) { const hs = hair.getSize(); const hp = cache?.get('hair' + hair.uniqueId) ?? await hair.readPixels()
            if (cache) cache.set('hair' + hair.uniqueId, hp)
            if (hp && hp.length === hs.width * hs.height * 4 && hs.width * hs.height <= 4096 * 4096) { rec.hairW = hs.width; rec.hairH = hs.height; rec.hairInvertY = !!hair.invertY; await put(rec, 'hair', hp instanceof Uint8Array ? hp : Uint8Array.from(hp, (x) => Math.min(255, Math.max(0, x * 255)))) } }
          const st = m._userThinInstanceBuffersStorage?.data ?? {}
          for (const [kind, key, n] of [['bakedVertexAnimationSettingsInstanced', 'tset', 4], ['color', 'tcol', 4], ['crowdFrame', 'tframe', 1]]) {
            const a = st[kind]; if (a && rec.thin) await put(rec, key, Float32Array.from(pick(a, n, idx, thinAll)))
          }
        } catch (er) { rec.crowdErr = String(er) }
      }
      if (rec.thin) await put(rec, 'thinM', Float32Array.from(pick(m._thinInstanceDataStorage.matrixData, 16, idx, thinAll)))
      // per-copy colour of the instanced cartoon models (cartoon-material.ts instColor: parked cars' paint, a = how much replaces the body)
      { const ic = m._userThinInstanceBuffersStorage?.data?.instColor; if (ic && rec.thin && !rec.tcol) await put(rec, 'tinst', Float32Array.from(pick(ic, 4, idx, thinAll))) }
      out.push(rec)
    }
    await flush()
    return { meshes: out, materials: [...mats.values()], skipped }
  }
}
