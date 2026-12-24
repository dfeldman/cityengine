// idle.inl — meshes on the card that nobody has drawn for a while: read back, packed without loss (a third to a half) and let go; the next draw unpacks them. Only where the memory cap is at work (geo/mem_cap.hpp). In render.cpp.
TUNE(double, IDLE_ALWAYS_S, 60); TUNE(double, IDLE_S, 25); TUNE(double, IDLE_WARN_S, 4); TUNE(int, IDLE_KB, 256); TUNE(int, IDLE_MOST_KB, 1024); TUNE(int, IDLE_LOOK, 400);   // seconds undrawn; after a warning; packed a frame (at least one mesh); larger ones stay (a hitch when they come back); looked at a frame
static std::vector<std::weak_ptr<GpuSurface>> kept; static double shownAt = 0;   // ms: of the picture being made
static double ms();
static void wake(GpuSurface& g) {
  std::vector<uint8_t> a((size_t)g.nv * g.stride), b(g.ibSize); const size_t w = g.wide ? 4 : 2; if (meshopt_decodeVertexBuffer(a.data(), g.nv, g.stride, g.pv.data(), g.pv.size()) || (g.ibSize && meshopt_decodeIndexSequence(b.data(), g.ibSize / w, w, g.pi.data(), g.pi.size()))) std::fprintf(stderr, "engine: a packed mesh did not unpack\n");
  sg_buffer_desc d{}; d.usage.vertex_buffer = true; d.data = {a.data(), a.size()}; g.vb = sg_make_buffer(&d); d = {}; d.usage.index_buffer = true; d.data = {b.data(), b.size()}; g.ib = sg_make_buffer(&d);
  packedBytes -= (int64_t)(g.pv.size() + g.pi.size()); std::vector<uint8_t>().swap(g.pv); std::vector<uint8_t>().swap(g.pi); g.bytes = (int64_t)(a.size() + b.size()); stats.bufBytes += g.bytes;
}
static bool packIdle(GpuSurface& g) {
  const size_t vn = (size_t)g.nv * g.stride, w = g.wide ? 4 : 2, n = g.ibSize / w; std::vector<uint8_t> a(vn), b(g.ibSize); if (!platformBufferRead(g.vb, a.data(), a.size()) || !platformBufferRead(g.ib, b.data(), b.size())) { g.never = true; return false; }
  std::vector<uint8_t> pv(meshopt_encodeVertexBufferBound(g.nv, g.stride)), pi(meshopt_encodeIndexSequenceBound(n, g.nv)); pv.resize(meshopt_encodeVertexBuffer(pv.data(), pv.size(), a.data(), g.nv, g.stride));
  std::vector<uint32_t> ix(n); for (size_t i = 0; i < n; i++) ix[i] = g.wide ? ((const uint32_t*)b.data())[i] : ((const uint16_t*)b.data())[i]; pi.resize(meshopt_encodeIndexSequence(pi.data(), pi.size(), ix.data(), n));
  if (pv.empty() || (n && pi.empty()) || pv.size() + pi.size() > (vn + g.ibSize) * 3 / 4) { g.never = true; return false; }
  pv.shrink_to_fit(); pi.shrink_to_fit(); g.pv = std::move(pv); g.pi = std::move(pi); packedBytes += (int64_t)(g.pv.size() + g.pi.size());
  { std::lock_guard<std::mutex> l(dropMu); dropBuf.push_back(g.vb); dropBuf.push_back(g.ib); } g.vb = g.ib = {}; stats.bufBytes -= g.bytes; g.bytes = 0; return true;
}
static void idleStep(double now) {
  static size_t at = 0; const int level = geo::memcap::level; const double old = level >= 4 ? IDLE_WARN_S : level >= 2 ? IDLE_S : IDLE_ALWAYS_S; const bool pack = level >= 2 || geo::memcap::phone; int64_t did = 0;
  for (int i = 0; i < IDLE_LOOK && !kept.empty(); i++) {
    if (at >= kept.size()) { at = 0; if (i) break; } auto g = kept[at].lock(); if (!g) { kept[at] = std::move(kept.back()); kept.pop_back(); continue; } at++;
    if (!pack || g->never || !g->vb.id || now - g->drawn < old * 1000 || g->bytes < 4096 || g->bytes > (int64_t)IDLE_MOST_KB << 10) continue; did += g->bytes; packIdle(*g); if (did >= (int64_t)IDLE_KB << 10) break;
  }
}
BufSplit bufSplit() {
  BufSplit s; const double now = ms(); int64_t shown = 0, idle = 0; for (auto& w : kept) if (auto g = w.lock()) { s.n++; (now - g->drawn < 2000 ? shown : idle) += g->bytes; } s.shown = shown / 1048576.0; s.idle = idle / 1048576.0; s.inst = instBytes / 1048576.0; s.packed = packedBytes / 1048576.0; return s;
}
