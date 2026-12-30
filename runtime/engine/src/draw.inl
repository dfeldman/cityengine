// engine/draw.inl — the list of draws, sorted, onto the card. Part of render.cpp, namespace eng.
#ifdef __EMSCRIPTEN__
// The browser makes a program's machine code at its first draw, on its one graphics thread. Many in one picture hold it for seconds, and WebKit gives the context up after 15 s: so only so much a picture, the rest wait (not drawn) for the next ones.
TUNE(double, FIRST_MS, 90); TUNE(double, FIRST_CHARS_MS, 1500);   // most a picture, by a guess: so many letters of shader text take 1 ms
static bool firstDraw(uint32_t pip, const GpuShader* sh) {
  static auto& known = *new std::unordered_set<uint32_t>; static int64_t at = -1; static double sum = 0; if (known.count(pip)) return true; if (at != frameNo) { at = frameNo; sum = 0; }
  const double t = sh->chars / std::max(1.0, (double)FIRST_CHARS_MS); if (sum > 0 && sum + t > FIRST_MS) { heldAt = frameNo; return false; } sum += std::max(t, 0.1); known.insert(pip); return true;
}
#endif
/** the draws of one picture (bit 0 the scene, then the sun's), sorted; single meshes: runs of the same draw share one instanced call, their transforms go to the stream */
static void drawsFor(int bit, std::vector<Draw>& out) {
  out.clear(); static std::vector<size_t> ix; ix.clear(); for (size_t i = 0; i < draws.size(); i++) if (draws[i].mask & bit) ix.push_back(i);
  for (size_t i = 0; i < ix.size();) {
    const Draw& a = draws[ix[i]]; if (!a.single) { out.push_back(a); i++; continue; } Draw d = a; size_t j = i; d.off = stream.size(); d.n = 0;
    for (; j < ix.size(); j++) { const Draw& q = draws[ix[j]]; if (!(q.single && q.s == d.s && q.m == d.m && q.pip.id == d.pip.id && q.first == d.first && q.skel == d.skel && (j == i || !d.skel))) break; float o[12]; const Transform3D& x = q.xf; for (int r = 0; r < 3; r++) { for (int c = 0; c < 3; c++) o[r * 4 + c] = x.basis.rows[r][c]; o[r * 4 + 3] = x.origin[r]; } streamPut(o, 48); d.n++; }
    out.push_back(d); i = j;
  }
}
static int64_t drawList(const std::vector<Draw>& list, const Frame& f, bool cast) {
  uint32_t lastPip = 0; const MaterialGpu* lastMat = nullptr; int64_t prims = 0; static std::vector<float> bones((size_t)MAX_BONES * 12); static const int skip = std::getenv("ENGINE_SKIP") ? std::atoi(std::getenv("ENGINE_SKIP")) : 0;
  for (auto& d : list) {
    MaterialGpu* m = cast ? d.m->cast : d.m; GpuShader* sh = m->sh; const sg_pipeline pip = cast ? d.cpip : d.pip; if (skip && sh->id == skip) continue; if (!cast && ((dbg[0] && d.sh->id == (int)dbg[0]) || (dbg[4] && d.sh->id != (int)dbg[4]))) continue;
#ifdef __EMSCRIPTEN__
    if (!firstDraw(pip.id, sh)) continue;
#endif
    if (pip.id != lastPip) { sg_apply_pipeline(pip); lastPip = pip.id; lastMat = nullptr; const sg_range r{&f, sizeof f}; if (sh->frameVs) sg_apply_uniforms(0, &r); if (sh->frameFs) sg_apply_uniforms(1, &r); if (sh->trace) { const sg_range q{Tr, sizeof Tr}; sg_apply_uniforms(5, &q); } }
    sg_bindings b{}; b.vertex_buffers[0] = d.s->gpu->vb; b.index_buffer = d.s->gpu->ib; b.vertex_buffers[1] = d.inst.id ? d.inst : streamBuf; b.vertex_buffer_offsets[1] = d.inst.id ? 0 : (int)d.off;
    bool def = false; for (int q : sh->attrs) def |= q < Surface::N_ATTR ? d.s->off[q] < 0 : q >= 13; if (def) b.vertex_buffers[2] = defBuf; bindTextures(b, sh, m->texs, {}); sg_apply_bindings(&b);
    if (m != lastMat) { lastMat = m; for (size_t i = 0; i < sh->blocks.size(); i++) { const sg_range r{m->blocks[i].data(), m->blocks[i].size()}; sg_apply_uniforms(sh->blocks[i].slot, &r); } }
    if (sh->skin) { std::fill(bones.begin(), bones.end(), 0.f); std::memcpy(bones.data(), d.skel->m.data(), std::min(bones.size(), d.skel->m.size()) * 4); const sg_range r{bones.data(), bones.size() * 4}; sg_apply_uniforms(4, &r); }
    sg_draw((int)d.first, (int)d.count, d.n); prims += (int64_t)d.count / 3 * d.n;
  }
  return prims;
}
