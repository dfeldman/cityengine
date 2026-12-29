// engine/targets.inl — the pictures drawn into, the 2D over the frame, and the full-target pass. Part of render.cpp, namespace eng.
// ---- targets ------------------------------------------------------------------------------------------------------------------------------------
struct RT { sg_image img{}; sg_view att{}, tex{}, res{}; int w = 0, h = 0; };
static void freeRT(RT& r) { if (!r.img.id) return; for (sg_view v : {r.att, r.tex, r.res}) if (v.id) sg_destroy_view(v); sg_destroy_image(r.img); r = RT(); }
static void makeRT(RT& r, int w, int h, sg_pixel_format f, int samples, bool resolve) {
  if (r.img.id && r.w == w && r.h == h) return; freeRT(r); r.w = w; r.h = h; sg_image_desc d{}; d.width = w; d.height = h; d.pixel_format = f; d.sample_count = samples; const bool z = f == DEPTH; d.usage.color_attachment = !z; d.usage.depth_stencil_attachment = z; d.usage.resolve_attachment = resolve; r.img = sg_make_image(&d);
  sg_view_desc v{}; if (z) v.depth_stencil_attachment.image = r.img; else v.color_attachment.image = r.img; r.att = sg_make_view(&v); if (!z && samples == 1) { v = {}; v.texture.image = r.img; r.tex = sg_make_view(&v); } if (resolve) { v = {}; v.resolve_attachment.image = r.img; r.res = sg_make_view(&v); }
}
static RT color, colorMS, depth, glow[GLOW_LEVELS], ldr[2], outRT; static int lastSamples = 0, lastW = 0, lastH = 0; bool drawAside = false;
struct HudQuad { Ref<ImageTexture> tex; int x = 0, y = 0, w = 0, h = 0; bool on = false; }; static HudQuad hud[HUD_SLOTS];
void hudImage(int slot, int w, int h, const std::vector<uint8_t>& px) { PackedByteArray a; a.resize((int64_t)px.size()); std::memcpy(a.ptrw(), px.data(), px.size()); Ref<Image> i = Image::create_from_data(w, h, false, Image::FORMAT_RGBA8, a); HudQuad& q = hud[slot]; if (q.tex.is_null()) q.tex = ImageTexture::create_from_image(i); else q.tex->update(i); q.w = w; q.h = h; }
void hudPlace(int slot, int x, int y, bool on) { hud[slot].x = x; hud[slot].y = y; hud[slot].on = on; }

struct Batch2D { size_t off; int n; Texture2D* tex; Clip2D clip; }; static std::vector<Batch2D> batches; static std::vector<uint8_t> verts2; static sg_buffer buf2; static size_t cap2 = 0; static bool covered = false;
void cover3D(bool on) { covered = on; }
void draw2D(const std::vector<Vert2D>& t, Texture2D* tex, Clip2D c) { static_assert(sizeof(Vert2D) == 24, "Vert2D"); if (headless || t.empty()) return; const size_t n = t.size() * sizeof(Vert2D); if (!batches.empty()) { auto& b = batches.back(); if (b.tex == tex && b.clip.x == c.x && b.clip.y == c.y && b.clip.w == c.w && b.clip.h == c.h) { b.n += (int)t.size(); const size_t at = verts2.size(); verts2.resize(at + n); std::memcpy(verts2.data() + at, t.data(), n); return; } } const size_t at = verts2.size(); verts2.resize(at + n); std::memcpy(verts2.data() + at, t.data(), n); batches.push_back({at, (int)t.size(), tex, c}); }
int upscaler = 0; bool shadersWanted = false; std::vector<ShaderUse> shadersShown; static RT upRT;
static Frame F; static sg_pass_action LOAD_NONE() { sg_pass_action a{}; a.colors[0].load_action = SG_LOADACTION_DONTCARE; a.depth.load_action = SG_LOADACTION_DONTCARE; a.stencil.load_action = SG_LOADACTION_DONTCARE; return a; }
static sg_view engView(const std::string& n); static Ref<Texture2D> roomPics; static sg_sampler cmpSmp{}; static float Tr[89][4];
static bool bindTextures(sg_bindings& b, GpuShader* g, const std::vector<Ref<Texture2D>>& tx, sg_view screen) {
  for (size_t i = 0; i < g->texs.size(); i++) { const TexSlot& t = g->texs[i]; if (t.screen) { b.views[t.slot] = screen; continue; } if (t.eng) { b.views[t.slot] = engView(*t.name); continue; } Texture2D* x = i < tx.size() ? tx[i].ptr() : nullptr; GpuTexture* q = x ? x->gpu : nullptr; if (!q || (x->array != t.array)) q = (t.array ? whiteArr : t.black ? black : white)->gpu; b.views[t.slot] = q->view; }
  for (auto& s : g->smps) b.samplers[s.first] = s.second.id ? s.second : cmpSmp; return true;
}
/** a full-target canvas shader; `set` fills its uniforms by name, `views` its textures */
typedef std::vector<std::pair<const char*, std::vector<float>>> Vals;
static void blit(GpuShader* g, const Target& t, const Vals& vals, const std::vector<std::pair<const char*, sg_view>>& views) {
  if (!g->ok) return; sg_apply_pipeline(pipelineOf(g, nullptr, 0, false, t)); sg_bindings b{}; b.vertex_buffers[0] = quadBuf; bindTextures(b, g, {}, {}); for (auto& v : views) for (auto& s : g->texs) if (*s.name == v.first) b.views[s.slot] = v.second; sg_apply_bindings(&b);
  if (g->frameFs) { const sg_range r{&F, sizeof F}; sg_apply_uniforms(1, &r); } if (g->trace) { const sg_range r{Tr, sizeof Tr}; sg_apply_uniforms(5, &r); }
  for (auto& k : g->blocks) { std::vector<uint8_t> d((size_t)k.size); for (auto& m : k.m) { float* o = (float*)(d.data() + m.off); for (size_t i = 0; i < m.dv.size() && !m.count; i++) o[i] = m.dv[i]; for (auto& v : vals) if (*m.name == v.first) for (size_t i = 0; i < v.second.size(); i++) o[m.count ? i * 4 : i] = v.second[i]; } const sg_range r{d.data(), d.size()}; sg_apply_uniforms(k.slot, &r); }
  sg_draw(0, 3, 1);
}
