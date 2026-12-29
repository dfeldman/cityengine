// idle.inl — meshes on the card that nobody has drawn for a while: read back, packed without loss (a third to a half) and let go; the next draw unpacks them. Only where the memory cap is at work (base/mem_cap.hpp). In render.cpp.
TUNE(double, IDLE_ALWAYS_S, 60); TUNE(double, IDLE_S, 25); TUNE(double, IDLE_WARN_S, 4); TUNE(int, IDLE_KB, 256); TUNE(int, IDLE_MOST_KB, 4096); TUNE(int, IDLE_LOOK, 400);   // seconds undrawn; after a warning; packed a frame (at least one mesh); larger ones stay (a hitch when they come back); looked at a frame
static std::vector<std::weak_ptr<GpuSurface>> kept; static double shownAt = 0;   // ms: of the picture being made
TUNE(double, SLOW_MS, 50); TUNE(double, IDLE_MS, 1); TUNE(double, WAKE_MS, 2); TUNE(double, IDLE_REST_S, 10);   // a frame: reading back at most so long; unpacking at most so long (what is left over is drawn a frame later); a card that made us wait for a read is left alone so long
/** packed meshes come back on the frame's thread, one at least, WAKE_MS in all; false: not this time */
static bool wake(GpuSurface& g) {
  if (slow.wake >= WAKE_MS) return false; const double t0 = ms();
  std::vector<uint8_t> a((size_t)g.nv * g.stride), b(g.ibSize); const size_t w = g.wide ? 4 : 2; if (meshopt_decodeVertexBuffer(a.data(), g.nv, g.stride, g.pv.data(), g.pv.size()) || (g.ibSize && meshopt_decodeIndexSequence(b.data(), g.ibSize / w, w, g.pi.data(), g.pi.size()))) std::fprintf(stderr, "engine: a packed mesh does not open\n");
  sg_buffer_desc d{}; d.usage.vertex_buffer = true; d.data = {a.data(), a.size()}; g.vb = sg_make_buffer(&d); d = {}; d.usage.index_buffer = true; d.data = {b.data(), b.size()}; g.ib = sg_make_buffer(&d);
  packedBytes -= (int64_t)(g.pv.size() + g.pi.size()); std::vector<uint8_t>().swap(g.pv); std::vector<uint8_t>().swap(g.pi); g.bytes = (int64_t)(a.size() + b.size()); stats.bufBytes += g.bytes; slow.wake += ms() - t0; slow.wakes++; return true;
}
// the packing itself is done by a thread, a batch at a time, on copies; the frame only reads the buffers back and, some frames later, lets them go
struct Pack { std::weak_ptr<GpuSurface> g; std::vector<uint8_t> a, b, pv, pi; size_t nv = 0, stride = 0; bool wide = false; };
static void packOne(Pack& p) {
  const size_t w = p.wide ? 4 : 2, n = p.b.size() / w; p.pv.resize(meshopt_encodeVertexBufferBound(p.nv, p.stride)); p.pi.resize(meshopt_encodeIndexSequenceBound(n, p.nv)); p.pv.resize(meshopt_encodeVertexBuffer(p.pv.data(), p.pv.size(), p.a.data(), p.nv, p.stride));
  std::vector<uint32_t> ix(n); for (size_t i = 0; i < n; i++) ix[i] = p.wide ? ((const uint32_t*)p.b.data())[i] : ((const uint16_t*)p.b.data())[i]; p.pi.resize(meshopt_encodeIndexSequence(p.pi.data(), p.pi.size(), ix.data(), n));
  if (p.pv.empty() || (n && p.pi.empty()) || p.pv.size() + p.pi.size() > (p.a.size() + p.b.size()) * 3 / 4) { p.pv.clear(); p.pi.clear(); } std::vector<uint8_t>(p.pv).swap(p.pv); std::vector<uint8_t>(p.pi).swap(p.pi); std::vector<uint8_t>().swap(p.a); std::vector<uint8_t>().swap(p.b);
}
static void idleStep(double now) {
  static size_t at = 0; static double rest = 0; static std::future<std::vector<Pack>> work; const int level = geo::memcap::level; const double old = level >= 4 ? IDLE_WARN_S : level >= 2 ? IDLE_S : IDLE_ALWAYS_S; const bool pack = geo::memcap::packs && (level >= 2 || geo::memcap::phone);
  if (work.valid()) {
    if (work.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
    for (Pack& p : work.get()) {
      auto g = p.g.lock(); if (!g || !g->vb.id) continue; if (p.pv.empty()) { g->never = true; continue; } if (now - g->drawn < old * 1000) continue;   // (seen again meanwhile: it stays)
      g->pv = std::move(p.pv); g->pi = std::move(p.pi); packedBytes += (int64_t)(g->pv.size() + g->pi.size()); { std::lock_guard<std::mutex> l(dropMu); dropBuf.push_back(g->vb); dropBuf.push_back(g->ib); } g->vb = g->ib = {}; stats.bufBytes -= g->bytes; g->bytes = 0;
    }
    return;
  }
  if (!pack) for (int i = 0; i < 40 && !kept.empty(); i++) { if (at >= kept.size()) { at = 0; break; } if (kept[at].expired()) { kept[at] = std::move(kept.back()); kept.pop_back(); } else at++; }   // (the full game: only forget the meshes that are gone)
  if (!pack || now < rest) return; std::vector<Pack> batch; int64_t did = 0; const double t0 = ms();
  for (int i = 0; i < IDLE_LOOK && !kept.empty(); i++) {
    if (at >= kept.size()) { at = 0; if (i) break; } auto g = kept[at].lock(); if (!g) { kept[at] = std::move(kept.back()); kept.pop_back(); continue; } at++;
    if (g->never || !g->vb.id || now - g->drawn < old * 1000 || g->bytes < 4096 || g->bytes > (int64_t)IDLE_MOST_KB << 10) continue;
    Pack p; p.g = g; p.nv = g->nv; p.stride = g->stride; p.wide = g->wide; p.a.resize(g->nv * g->stride); p.b.resize(g->ibSize); const double r0 = ms(); const bool ok = platformBufferRead(g->vb, p.a.data(), p.a.size()) && platformBufferRead(g->ib, p.b.data(), p.b.size()); const double r = ms() - r0; slow.read += r;
    if (r > 2) rest = now + IDLE_REST_S * 1000; if (!ok) { g->never = true; continue; } did += g->bytes; batch.push_back(std::move(p)); if (did >= (int64_t)IDLE_KB << 10 || r > 2 || ms() - t0 > IDLE_MS) break;
  }
  if (!batch.empty()) work = std::async(std::launch::async, [b = std::move(batch)]() mutable {
#ifdef __APPLE__
    pthread_set_qos_class_self_np(QOS_CLASS_UTILITY, 0);
#endif
    for (Pack& p : b) packOne(p); return std::move(b); });
}
static void saySlow(double t0, double t1, double commit) {   // a picture that took long: which part of it
  if (t1 - t0 <= SLOW_MS) return; std::shared_ptr<GpuSurface> big; for (size_t k = 0; k < (size_t)slow.ups && k < kept.size(); k++) if (auto g = kept[kept.size() - 1 - k].lock(); g && (!big || g->bytes > big->bytes)) big = g;   // (the largest mesh of this picture)
  std::printf("PHONE-SLOW draw=%.0f ours=%.0f tex=%.1f/%d/%.1fMB late=%d idle=%.1f read=%.1f wake=%.1f/%d drain=%.1f up=%.1f/%d/%.1fMB pipes=%.1f/%d list=%.1f shaders=%.1f/%d commit=%.1f rest=%.1f big=%s/%.1fMB\n", t1 - t0, t1 - t0 - slow.shader, slow.tex, slow.texs, slow.texBytes / 1048576.0, slow.late, slow.idle, slow.read, slow.wake, slow.wakes, slow.drain, slow.up, slow.ups, slow.upBytes / 1048576.0, slow.pipe, slow.pipes, slow.list, slow.shader, slow.shaders, commit, t1 - t0 - slow.idle - slow.drain - slow.list - commit, big ? big->kind.c_str() : "-", big ? big->bytes / 1048576.0 : 0.0), std::fflush(stdout);
}
std::string bufKinds() {   // MB on the card by kind, not drawn for 2 s / in all, number of meshes; the largest first
  std::map<std::string, std::array<double, 3>> k; const double now = ms(); for (auto& w : kept) if (auto g = w.lock()) { auto& q = k[g->kind]; q[1] += g->bytes / 1048576.0; if (now - g->drawn >= 2000) q[0] += g->bytes / 1048576.0; q[2]++; }
  std::vector<std::pair<double, std::string>> v; for (auto& e : k) { char b[120]; std::snprintf(b, sizeof b, " %s=%.0f/%.0f/%.0f", e.first.c_str(), e.second[0], e.second[1], e.second[2]); v.push_back({-e.second[1], b}); } std::sort(v.begin(), v.end()); std::string s; for (size_t i = 0; i < v.size() && i < 12; i++) s += v[i].second; return s;
}
BufSplit bufSplit() {
  BufSplit s; const double now = ms(); int64_t shown = 0, idle = 0; for (auto& w : kept) if (auto g = w.lock()) { s.n++; (now - g->drawn < 2000 ? shown : idle) += g->bytes; } s.shown = shown / 1048576.0; s.idle = idle / 1048576.0; s.inst = instBytes / 1048576.0; s.packed = packedBytes / 1048576.0; return s;
}
