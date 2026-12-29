// engine/upload.inl — pictures, meshes and materials onto the card, when they are first drawn. Part of render.cpp, namespace eng.
// ---- resources --------------------------------------------------------------------------------------------------------------------------
static sg_pixel_format pixelFormat(Image::Format f) {
  switch (f) { case Image::FORMAT_R8: return SG_PIXELFORMAT_R8; case Image::FORMAT_RG8: return SG_PIXELFORMAT_RG8; case Image::FORMAT_RGBA8: return SG_PIXELFORMAT_RGBA8; case Image::FORMAT_RF: return SG_PIXELFORMAT_R32F; case Image::FORMAT_RGBAF: return SG_PIXELFORMAT_RGBA32F; case Image::FORMAT_DXT1: return SG_PIXELFORMAT_BC1_RGBA; case Image::FORMAT_DXT5: return SG_PIXELFORMAT_BC3_RGBA; case Image::FORMAT_ASTC_4x4: return SG_PIXELFORMAT_ASTC_4x4_RGBA; case Image::FORMAT_ASTC_8x8: return SG_PIXELFORMAT_ASTC_8x8_RGBA; default: return SG_PIXELFORMAT_NONE; }
}
static GpuTexture* textureUp(Texture2D* t) {
  std::vector<Ref<Image>> ims; { std::lock_guard<std::mutex> g(t->mu); ims.swap(t->pending); t->dirty = false; }   // (nothing stays here once it is on the card)
  if (ims.empty() || ims[0].is_null()) return t->gpu;
  for (auto& i : ims) if (i->fmt == Image::FORMAT_L8 || i->fmt == Image::FORMAT_LA8 || i->fmt == Image::FORMAT_RGB8) { Ref<Image> c; c.instantiate(); c->w = i->w; c->h = i->h; c->mips = i->mips; c->fmt = i->fmt; c->data = i->data; const bool mm = c->mips; c->convert(Image::FORMAT_RGBA8); if (mm) c->generate_mipmaps(); i = c; }
  const Image& a = *ims[0].ptr(); sg_image_desc d{}; d.type = t->array ? SG_IMAGETYPE_ARRAY : SG_IMAGETYPE_2D; d.width = a.w; d.height = a.h; d.num_slices = t->array ? (int)ims.size() : 1; d.num_mipmaps = a.mips ? Image::levels(a.w, a.h) : 1; d.pixel_format = pixelFormat(a.fmt);
  if (d.pixel_format == SG_PIXELFORMAT_NONE || !sg_query_pixelformat(d.pixel_format).sample) { static int said = 0; if (said++ < 8) std::fprintf(stderr, "engine: no texture format for %d (%dx%d)\n", (int)a.fmt, a.w, a.h); { std::lock_guard<std::mutex> g(t->mu); t->pending.clear(); } return t->gpu; }   // (asked every draw: it filled a log with millions of lines)
  std::vector<uint8_t> all; if (ims.size() == 1) { d.data = {a.data.ptr(), (size_t)a.data.size()}; } else { int64_t at = 0; for (int l = 0; l < d.num_mipmaps; l++) { const int64_t n = Image::levelBytes(a.fmt, std::max(1, a.w >> l), std::max(1, a.h >> l)); for (auto& i : ims) { if (i->fmt != a.fmt || i->w != a.w || i->h != a.h || i->data.size() < at + n) { std::fprintf(stderr, "engine: an array texture's layers differ\n"); return t->gpu; } all.insert(all.end(), i->data.ptr() + at, i->data.ptr() + at + n); } at += n; } d.data = {all.data(), all.size()}; }
  if (const int big = geo::memcap::tiny ? 1024 : geo::memcap::level >= 4 ? 1024 : geo::memcap::level >= 3 || geo::memcap::lean ? 2048 : 0; big && d.num_mipmaps > 3 && std::max(d.width, d.height) >= big && d.width % 16 == 0 && d.height % 16 == 0) {   // the memory cap: from now on without their largest level
    // Phone: two levels of the scanned surfaces (8x8 blocks, and the one great stack of scans; never signs or posters): 256 across 2 m is what 820 x 380 pixels show from 3 m
    for (int l = 0, n = geo::memcap::tiny && (a.fmt == Image::FORMAT_ASTC_8x8 || d.num_slices > 32) ? 2 : 1; l < n && d.width % 16 == 0 && d.height % 16 == 0; l++) { const size_t skip = (size_t)Image::levelBytes(a.fmt, d.width, d.height) * ims.size(); d.data = {(const uint8_t*)d.data.ptr + skip, d.data.size - skip}; d.width /= 2; d.height /= 2; d.num_mipmaps--; } }
  GpuTexture* g = new GpuTexture(); g->img = sg_make_image(&d); sg_view_desc v{}; v.texture.image = g->img; g->view = sg_make_view(&v); g->bytes = (int64_t)d.data.size; stats.texBytes += g->bytes; delete t->gpu; return t->gpu = g;
}
/** each index list in two parts, the triangles without holes first (Surface::plain says how many indices): the GPU skips hidden surfaces only where a shader has no `discard`. ENGINE_UP: they also face up, so their backs can be culled */
static void surfaceSplit(Surface& s, const GpuShader& g) {
  constexpr float STEEP = 0.05f; s.plain.assign(s.lods.size() + 1, 0); auto value = [&](uint32_t v, const std::array<float, 4>& c) { const int a = (int)c[0] / 4, k = (int)c[0] % 4; if (s.off[a] < 0) return a == Surface::COL ? 1.f : 0.f; const uint8_t* p = &s.vb[(size_t)v * s.stride + s.off[a]]; float f; if (a == Surface::COL) f = p[k] / 255.f; else std::memcpy(&f, p + k * 4, 4); return c[1] > 0 ? f - std::floor((f + 0.0001f) / c[1]) * c[1] : f; };
  std::vector<uint32_t> in, out, rest; const size_t w = s.wide ? 4 : 2;
  for (size_t l = 0; l <= s.lods.size(); l++) {
    const size_t first = l ? s.lods[l - 1].first : 0, n = l ? s.lods[l - 1].count : (size_t)s.ni; in.resize(n); out.clear(); rest.clear(); for (size_t i = 0; i < n; i++) in[i] = s.wide ? ((const uint32_t*)s.ib.data())[first + i] : ((const uint16_t*)s.ib.data())[first + i];
    for (size_t i = 0; i + 2 < n; i += 3) {
      uint32_t t[3] = {in[i], in[i + 1], in[i + 2]}; bool hole = false; for (auto& c : g.cuts) for (uint32_t v : t) { const float f = value(v, c); hole |= f >= c[2] && f <= c[3]; }
      if (g.up && !hole) { Vector3 p[3]; for (int k = 0; k < 3; k++) std::memcpy(&p[k], &s.vb[(size_t)t[k] * s.stride], 12); const Vector3 q = (p[1] - p[0]).cross(p[2] - p[0]); const float a = q.length(); if (a > 0 && std::fabs(q.y) < STEEP * a) hole = true; else if (q.y > 0) std::swap(t[1], t[2]); }
      auto& to = hole ? rest : out; to.insert(to.end(), t, t + 3);
    }
    s.plain[l] = (uint32_t)out.size(); out.insert(out.end(), rest.begin(), rest.end()); out.resize(n); for (size_t i = 0; i < n; i++) if (s.wide) ((uint32_t*)s.ib.data())[first + i] = out[i]; else ((uint16_t*)s.ib.data())[first + i] = (uint16_t)out[i];
  }
  (void)w;
}
#include "idle.inl"
static std::string kindOf(Material* mat, Node* n) {   // whose mesh, for the PHONE-BUFS line: the shader's file, or the material's or the node's name without its numbers
  std::string s; if (auto* m = dynamic_cast<ShaderMaterial*>(mat)) if (m->shader.is_valid()) s = m->shader->path; if (s.empty()) s = mat->path; if (s.empty()) for (Node* q = n; q && s.empty(); q = q->parent) for (char c : q->name) if (std::isalpha((unsigned char)c)) s += c;
  const size_t a = s.rfind('/'); if (a != std::string::npos) s = s.substr(a + 1); return s.substr(0, s.find('.'));
}
TUNE(double, UP_MS, 4); TUNE(double, UP_LEAN_MS, 3); TUNE(double, UP_MB, 4); TUNE(double, UP_FAST_MS, 25); TUNE(double, UP_FAST_MB, 16);   // new meshes in one picture, at least one; the rest a picture later (fast: behind the loading screen)
static bool surfaceUp(Surface& s, const GpuShader& sh) {   // false: packed, and this picture has unpacked enough
  if (s.gpu) { s.gpu->drawn = shownAt; if (s.gpu->vb.id || wake(*s.gpu)) return true; slow.late++; return false; } if (!s.nv) return true;
  if (slow.ups && (slow.up > (upFast ? UP_FAST_MS : geo::memcap::lean ? UP_LEAN_MS : UP_MS) || slow.upBytes > (int64_t)((upFast ? UP_FAST_MB : UP_MB) * 1048576))) { slow.late++; return false; } const double upAt = ms(); s.unpark(); if (sh.up || !sh.cuts.empty()) surfaceSplit(s, sh); auto g = std::make_shared<GpuSurface>(); sg_buffer_desc d{}; d.usage.vertex_buffer = true; d.data = {s.vb.data(), s.vb.size()}; g->vb = sg_make_buffer(&d);
  while (s.ib.size() & 3) s.ib.push_back(0); d = {}; d.usage.index_buffer = true; d.data = {s.ib.data(), s.ib.size()}; g->ib = sg_make_buffer(&d);
  g->nv = (size_t)s.nv; g->stride = (size_t)s.stride; g->ibSize = s.ib.size(); g->wide = s.wide; g->drawn = shownAt; g->never = g->stride % 4 || g->stride > 256 || !g->ibSize; kept.push_back(g);
  g->bytes = (int64_t)(s.vb.size() + s.ib.size()); stats.bufBytes += g->bytes; slow.upBytes += g->bytes; std::vector<uint8_t>().swap(s.vb); std::vector<uint8_t>().swap(s.ib); s.gpu = g; slow.ups++; slow.up += ms() - upAt; return true;
}
static size_t streamPut(const void* p, size_t n) { const size_t at = stream.size(); stream.resize(at + n); std::memcpy(stream.data() + at, p, n); return at; }
static void materialFill(MaterialGpu* g, GpuShader* sh, Material* m) {
  g->sh = sh; g->blocks.clear(); g->texs.clear(); if (!sh->ok) return;
  for (auto& b : sh->blocks) {
    std::vector<uint8_t> d((size_t)b.size); for (auto& q : b.m) {
      const ParamValue* p = m->param(q.name); float* o = (float*)(d.data() + q.off);
      if (q.count) { for (int i = 0; i < q.count; i++) for (int k = 0; k < q.n; k++) o[i * 4 + k] = p && p->arr && (size_t)(i * p->n + k) < p->arr->size() && k < p->n ? (*p->arr)[(size_t)(i * p->n + k)] : 0; }
      else for (int k = 0; k < q.n; k++) o[k] = p && p->n ? (k < p->n ? p->v[k] : 0) : k < (int)q.dv.size() ? q.dv[(size_t)k] : 0;
    }
    g->blocks.push_back(std::move(d));
  }
  for (auto& t : sh->texs) { const ParamValue* p = t.eng ? nullptr : m->param(t.name); g->texs.push_back(p ? p->tex : Ref<Texture2D>()); }
}
static GpuTexture* textureOf(Texture2D* t) {
  t->prepare(); if (!t->dirty && t->gpu) return t->gpu;
  { std::lock_guard<std::mutex> g(t->mu); for (auto& i : t->pending) if (i.is_valid()) slow.texBytes += (int64_t)i->data.size(); }
  if (upFast && slow.texs && slow.tex > UP_FAST_MS) { slow.late++; return t->gpu; }   // (behind the loading screen: the other pictures a frame later; the screen waits for them)
  const double t0 = ms(); GpuTexture* g = textureUp(t); slow.tex += ms() - t0; slow.texs++; return g;
}
/** a shader's other forms (skinned, shadow, without holes). The name of each is worked out once: hashing 100 to 400 kB for every material held the page for 300 to 500 ms at each new shader */
static GpuShader* formOf(Shader* s, const std::string& head, int kind) {
  static auto& keys = *new std::unordered_map<uint64_t, uint64_t>; const uint64_t at = (s->key ^ (uint64_t)(kind + 1)) * 0x9E3779B97F4A7C15ull; uint64_t& k = keys[at];
  if (k && s->key) { const auto it = shaders.find(k); if (it != shaders.end() && it->second && it->second->ok) return it->second; } const std::string t = head + s->code; k = fnv(t); return shaderOf(t, k);
}
static MaterialGpu* materialOf(Material* m, bool skin) {
  if (m->shader.is_null()) return nullptr; MaterialGpu* g = m->gpu; if (!g) { g = m->gpu = new MaterialGpu(); g->id = nextMat++; }
  const uint32_t v = m->version; if (g->version == v && g->gen == shaderGen && g->sh && g->sh->ok && (!g->cast || g->cast->sh->ok || !canBake) && (!g->plain || (g->plain->sh->ok && (!g->plain->cast || g->plain->cast->sh->ok)) || !canBake)) return g;
  Shader* s = m->shader.ptr(); GpuShader* sh = nullptr; const int sk = skin ? 1 : 0; const std::string skinned = skin ? "#define ENGINE_SKIN\n" : ""; if (skin) sh = formOf(s, skinned, 0); else { if (!s->gpu || !s->gpu->ok) s->gpu = shaderOf(s->code, s->key); sh = s->gpu; }
  g->version = v; g->gen = shaderGen; materialFill(g, sh, m); if (!sh->ok) return g;
  if (!sh->trans && sh->zwrite && sh->ztest && !sh->stencil && !sh->canvas) { GpuShader* c = formOf(s, skinned + "#define ENGINE_SHADOW\n", 2 + sk); if (!g->cast) { g->cast = new MaterialGpu(); g->cast->id = nextMat++; } materialFill(g->cast, c, m); }
  if (sh->up || !sh->cuts.empty()) {   // the same without its holes, and its shadow
    const std::string t = "#define ENGINE_WHOLE\n" + skinned; if (!g->plain) { g->plain = new MaterialGpu(); g->plain->id = nextMat++; } materialFill(g->plain, formOf(s, t, 4 + sk), m); if (g->cast) { if (!g->plain->cast) { g->plain->cast = new MaterialGpu(); g->plain->cast->id = nextMat++; } materialFill(g->plain->cast, formOf(s, t + "#define ENGINE_SHADOW\n", 6 + sk), m); }
  }
  return g;
}
