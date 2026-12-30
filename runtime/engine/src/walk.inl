// engine/walk.inl — the scene's tree walked and culled into the list of draws. Part of render.cpp, namespace eng.
// ---- the frame's draw list -----------------------------------------------------------------------------------------------------------------
static int shadowMask(const AABB& b); static void drawsFor(int bit, std::vector<struct Draw>& out);
struct Draw { uint64_t key; float dist; int ring; bool holes; Surface* s; MaterialGpu* m; GpuShader* sh; sg_pipeline pip; uint32_t first, count; sg_buffer inst; size_t off; int n; const Skeleton* skel; Transform3D xf; bool single; int mask; sg_pipeline cpip; };
static std::vector<Draw> draws; static float planes[6][4]; static Vector3 eye; static float lodK = 0, lodPx = 1; static DirectionalLight3D* sun = nullptr; static std::vector<CanvasItem*> canvas; static Target sceneT;
static bool visible(const AABB& b) { const Vector3 c = b.get_center(), e = b.size * 0.5f; for (auto& p : planes) if (p[0] * c.x + p[1] * c.y + p[2] * c.z + p[3] + std::fabs(p[0]) * e.x + std::fabs(p[1]) * e.y + std::fabs(p[2]) * e.z < 0) return false; return true; }
static float distTo(const AABB& b) { const Vector3 e = b.get_end(); const Vector3 q(std::clamp(eye.x, b.position.x, e.x), std::clamp(eye.y, b.position.y, e.y), std::clamp(eye.z, b.position.z, e.z)); return (q - eye).length(); }
static void add(GeometryInstance3D* n, Mesh* mesh, MultiMesh* mm) {
  const Transform3D& x = n->get_global_transform(); const AABB local = n->hasBox ? n->customBox : mm ? mm->bounds() : mesh->get_aabb(); const AABB b = x.xform(local); const int mask = (visible(b) ? 1 : 0) | (n->noShadow ? 0 : shadowMask(b)); if (!mask) return;
  const float cd = (b.get_center() - eye).length(); if (n->rangeEnd > 0 && cd > n->rangeEnd) return; if (n->rangeBegin > 0 && cd < n->rangeBegin) return;
  const float d = distTo(b); const Skeleton* sk = n->skel.id ? skeletonOf(n->skel) : nullptr; const bool mirror = x.basis.determinant() < 0; const Vector3 sc = x.basis.get_scale_abs(); const float scale = std::max({sc.x, sc.y, sc.z});
  sg_buffer ib{}; size_t ioff = 0; int icount = 1, iflags = 0;
  if (mm) {
    icount = mm->shown(); if (icount <= 0) return; iflags = (mm->colors ? 1 : 0) | (mm->custom ? 2 : 0); GpuInstances* g = mm->gpu; if (!g) g = mm->gpu = new GpuInstances(); const size_t st = (size_t)mm->stride() * 4;
    const bool moved = !(x.basis.rows[0] == Vector3(1, 0, 0) && x.basis.rows[1] == Vector3(0, 1, 0) && x.basis.rows[2] == Vector3(0, 0, 1) && x.origin == Vector3());
    if (mm->dirty) { mm->dirty = false; g->churn = frameNo - g->lastDirty < SETTLE_FRAMES ? g->churn + 1 : 0; g->lastDirty = frameNo; if (g->buf.id) { std::lock_guard<std::mutex> l(dropMu); dropBuf.push_back(g->buf); stats.bufBytes -= g->bytes; instBytes -= g->bytes; g->buf = {}; } }
    if (moved || g->churn > STREAM_AFTER) {   // moving: this frame's stream (a node's own transform is folded into the instances here)
      if (g->churn > STREAM_AFTER && frameNo - g->lastDirty > SETTLE_FRAMES) g->churn = 0;
      if (moved || g->streamedAt != frameNo) { const size_t at = streamPut(mm->buf.ptr(), (size_t)icount * st); if (moved) for (int i = 0; i < icount; i++) { float* q = (float*)(stream.data() + at + (size_t)i * st); Transform3D t; for (int r = 0; r < 3; r++) { for (int c = 0; c < 3; c++) t.basis.rows[r][c] = q[r * 4 + c]; t.origin[r] = q[r * 4 + 3]; } t = x * t; for (int r = 0; r < 3; r++) { for (int c = 0; c < 3; c++) q[r * 4 + c] = t.basis.rows[r][c]; q[r * 4 + 3] = t.origin[r]; } } g->streamOff = at; g->streamedAt = moved ? -1 : frameNo; }
      ioff = g->streamOff;
    } else {
      if (!g->buf.id) { sg_buffer_desc bd{}; bd.usage.vertex_buffer = true; bd.data = {mm->buf.ptr(), (size_t)mm->count * st}; g->buf = sg_make_buffer(&bd); g->bytes = (int64_t)bd.data.size; stats.bufBytes += g->bytes; instBytes += g->bytes; }
      ib = g->buf;
    }
  }
  for (size_t i = 0; i < mesh->surfaces.size(); i++) {
    Surface& s = mesh->surfaces[i]; if (!s.nv || !s.ni) continue; if (!mm && mesh->surfaces.size() > 1 && mask == 1 && !visible(x.xform(s.box))) continue;
    Material* mat = n->over.ptr(); if (!mat && n->kind == Node::MESH) { auto& so = static_cast<MeshInstance3D*>(n)->surfOver; if (i < so.size()) mat = so[i].ptr(); } if (!mat) mat = s.mat.ptr(); if (!mat) { static Ref<StandardMaterial3D> dm; if (dm.is_null()) dm.instantiate(); mat = dm.ptr(); }
    const bool skin = sk && s.off[Surface::BONES] >= 0; MaterialGpu* g = materialOf(mat, skin); if (!g || !g->sh->ok) continue; const int cast = g->cast && g->cast->sh->ok ? mask : mask & 1; if (!cast) continue; const bool fresh = !s.gpu; if (!surfaceUp(s, *g->sh)) continue; if (fresh && s.gpu) s.gpu->kind = kindOf(mat, n);
    Draw w; w.mask = cast; w.s = &s; w.m = g; w.sh = g->sh; w.first = 0; w.count = (uint32_t)s.ni; w.inst = ib; w.off = ioff; w.n = icount; w.skel = skin ? sk : nullptr; w.dist = cd; w.ring = !g->sh->trans && !dbg[6] ? (int)(RING * std::log2(1 + d)) : 0; w.xf = x; w.single = !mm;
    size_t level = 0; static const bool noLod = std::getenv("ENGINE_NOLOD"); if (!noLod) for (auto& l : s.lods) { if (l.error * scale * lodK > lodPx * d * n->lodBias) break; w.first = l.first; w.count = l.count; level++; }
    const uint64_t pr = (uint64_t)(mat->priority + 128) & 255;   // opaque: priority, shader, material; see-through after, by priority then far to near
    auto put = [&] {   // (a pipeline is asked for by what is drawn with it alone; one that is still being made leaves its thing out)
      w.mask = cast;
      w.pip = cast & 1 ? pipelineOf(w.sh, &s, iflags, mirror, sceneT, false) : sg_pipeline{}; if (!w.pip.id) w.mask &= ~1;
      w.cpip = cast > 1 ? pipelineOf(w.m->cast->sh, &s, iflags, mirror, {SG_PIXELFORMAT_NONE, SG_PIXELFORMAT_DEPTH, 1}, false) : sg_pipeline{}; if (!w.cpip.id) w.mask &= 1;
      if (!w.mask) return;
      w.key = (w.sh->trans ? 1ull << 63 : 0) | pr << 54 | (w.sh->trans ? (uint64_t)(0xFFFFFFFFu - (uint32_t)std::min(4e9f, cd * 1000)) << 20 : (uint64_t)(w.sh->id & 1023) << 44 | (uint64_t)(w.m->id & 0xFFFFF) << 24 | ((uint64_t)(uintptr_t)w.s >> 4 & 0xFFFFFF)); draws.push_back(w); };
    MaterialGpu* const pl = g->plain; const uint32_t whole = pl && pl->sh->ok && (!g->cast || pl->cast->sh->ok) && level < s.plain.size() ? s.plain[level] : 0; w.holes = !g->sh->trans && (whole > 0 || !g->sh->cuts.empty());
    if (whole) { Draw q = w; const uint32_t n0 = w.count; w.count = whole; w.holes = false; w.m = pl; w.sh = pl->sh; put(); if (whole == n0) continue; w = q; w.first += whole; w.count = n0 - whole; }
    put();
  }
}
static void walk(Node* n) {
  switch (n->kind) {
    case Node::MESH: { auto* m = static_cast<MeshInstance3D*>(n); if (!m->vis) return; if (m->mesh.is_valid()) add(m, m->mesh.ptr(), nullptr); break; }
    case Node::MULTIMESH: { auto* m = static_cast<MultiMeshInstance3D*>(n); if (!m->vis) return; if (m->mm.is_valid() && m->mm->mesh.is_valid()) add(m, m->mm->mesh.ptr(), m->mm.ptr()); break; }
    case Node::LIGHT: { auto* l = static_cast<DirectionalLight3D*>(n); if (l->vis) sun = l; break; }
    case Node::SPATIAL: if (!static_cast<Node3D*>(n)->vis) return; break;
    case Node::CANVAS: { auto* c = static_cast<CanvasItem*>(n); if (!c->vis) return; if (c->mat.is_valid()) canvas.push_back(c); break; }
    default: if (dynamic_cast<SubViewport*>(n)) return;
  }
  for (Node* k : n->kids) walk(k);
}
