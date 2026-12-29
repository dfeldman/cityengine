// engine/drain.inl — letting go of buffers and pictures, a few a frame. Part of render.cpp, namespace eng.
// Letting buffers and pictures go: one that the card still reads makes the Linux driver wait for the whole picture (35 to 90 ms), however few they are. So they rest DRAIN_AGE pictures first, then go in slices; where the driver waits all the same, DRAIN_ONCE_MS go in that one wait and the next is DRAIN_REST pictures away.
TUNE(double, DRAIN_MS, 4); TUNE(double, DRAIN_LEAN_MS, 3); TUNE(int, DRAIN_AGE, 8); TUNE(int, DRAIN_REST, 90); TUNE(double, DRAIN_WAIT_MS, 2); TUNE(double, DRAIN_ONCE_MS, 20);
static void drain() {
  struct Gone { int64_t at; sg_buffer b; sg_image i; sg_view v; }; static std::deque<Gone> q; static int64_t rest = 0; const int64_t now = (int64_t)frameNo;
  std::vector<sg_buffer> b; std::vector<std::pair<sg_image, sg_view>> t; std::vector<MaterialGpu*> m; std::vector<GpuInstances*> in; { std::lock_guard<std::mutex> g(dropMu); b.swap(dropBuf); t.swap(dropTex); m.swap(dropMat); in.swap(dropInst); }
  for (auto* x : m) delete x; for (auto* x : in) { if (x->buf.id) { q.push_back({now, x->buf, {}, {}}); stats.bufBytes -= x->bytes; instBytes -= x->bytes; } delete x; } for (auto& x : b) if (x.id) q.push_back({now, x, {}, {}}); for (auto& x : t) q.push_back({now, {}, x.first, x.second});
  const bool tight = geo::memcap::level >= 3; if (now < rest && !tight) return; const double t0 = ms(), most = geo::memcap::lean ? DRAIN_LEAN_MS : DRAIN_MS; bool waited = false;
  while (!q.empty() && (tight || now - q.front().at >= DRAIN_AGE)) { const Gone g = q.front(); q.pop_front(); const double g0 = ms(); if (g.b.id) sg_destroy_buffer(g.b); else { sg_destroy_view(g.v); sg_destroy_image(g.i); } const double g1 = ms(); if (g1 - g0 > DRAIN_WAIT_MS) { waited = true; rest = now + DRAIN_REST; } if (!tight && g1 - t0 > (waited ? DRAIN_ONCE_MS : most)) break; }
}
