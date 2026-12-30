#include <deque>
#include <set>
// engine/render.cpp — the scene on sokol_gfx. One frame: walk the tree and cull, sort the draws, upload what is new and stream the moving instances, then the passes:
// the HDR scene (MSAA) -> glow pyramid -> sRGB -> the glue's grade -> the HUD. Any thread may make or drop resources; every sg_ call is here, on the main thread.
#include "render.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstring>
#include <fstream>
#include <future>
#include <map>
#include <sstream>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include "astcenc.h"
#include "stb_dxt.h"
#include "surf_pack.hpp"
#include "meshoptimizer.h"
#include "mem_cap.hpp"
#include "datafs.hpp"
#include "tune.hpp"
#include "engine/gd.hpp"
#include "json.hpp"
#include "platform.hpp"
#include "sokol_gfx.h"
#include "sokol_log.h"
#ifndef __EMSCRIPTEN__
#include <fcntl.h>
#ifdef __APPLE__
#include <pthread/qos.h>
#endif
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
#include "engine/trace.hpp"

namespace eng { struct Program;   /* programs.inl */ bool pipesAside = false; Stats stats; float dbg[12] = {}; }   // dbg 0: a shader id not drawn, 1: samples, 2: the scene's scale, 3: say what is drawn, shader by shader, 4: a shader id drawn alone, 5: 1 = no shadow pictures
namespace {
// (never destroyed: a static picture, text say, is let go after them when the program ends)
std::mutex& dropMu = *new std::mutex; std::vector<sg_buffer>& dropBuf = *new std::vector<sg_buffer>; std::vector<std::pair<sg_image, sg_view>>& dropTex = *new std::vector<std::pair<sg_image, sg_view>>; bool headless = false, up = false;
std::atomic<int64_t> packedBytes{0}, instBytes{0};
std::vector<godot::MaterialGpu*>& dropMat = *new std::vector<godot::MaterialGpu*>; std::vector<godot::GpuInstances*>& dropInst = *new std::vector<godot::GpuInstances*>;
}
namespace godot {
struct GpuTexture { sg_image img{}; sg_view view{}; int64_t bytes = 0; ~GpuTexture() { if (img.id) { std::lock_guard<std::mutex> g(dropMu); dropTex.push_back({img, view}); eng::stats.texBytes -= bytes; } } };
static double ms() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
struct Slow { double tex = 0; int texs = 0, late = 0; int64_t texBytes = 0; double shader = 0, idle = 0, read = 0, wake = 0, up = 0, drain = 0, pipe = 0, list = 0; int shaders = 0, wakes = 0, ups = 0, pipes = 0; int64_t upBytes = 0; }; static Slow slow;   // of the picture being made: where its time went (PHONE-SLOW)
struct GpuSurface { sg_buffer vb{}, ib{}; int64_t bytes = 0; double drawn = 0; size_t nv = 0, stride = 0, ibSize = 0; bool wide = false, never = false; std::string kind; std::vector<uint8_t> pv, pi;   /* pv, pi: packed, off the card (idle.inl) */ ~GpuSurface() { packedBytes -= (int64_t)(pv.size() + pi.size()); std::lock_guard<std::mutex> g(dropMu); dropBuf.push_back(vb); dropBuf.push_back(ib); eng::stats.bufBytes -= bytes; } };
struct GpuInstances { sg_buffer buf{}; int64_t bytes = 0; int churn = 0; int64_t lastDirty = -1000, streamedAt = -1; size_t streamOff = 0; };
struct Member { const std::string* name; int n, off, count; std::vector<float> dv; };
struct Block { int slot, size; std::vector<Member> m; };
struct TexSlot { const std::string* name; int slot; bool array, nearest, screen, black, eng; };
struct GpuShader { double chars = 0;
  sg_shader sh{}; bool ok = false, canvas = false, trans = false, zwrite = true, ztest = true, skin = false, stencil = false, stRead = false, stWrite = false; int cull = 1, blend = 0, stRef = 0, id = 0; sg_compare_func stCmp = SG_COMPAREFUNC_ALWAYS;
  std::vector<int> attrs; std::vector<Block> blocks; std::vector<TexSlot> texs; std::vector<std::pair<int, sg_sampler>> smps; std::unordered_map<uint64_t, sg_pipeline> pips; bool frameVs = false, frameFs = false, trace = false, shadow = false;
  uint64_t text = 0, key = 0; eng::Program* prog = nullptr;   // text: the hash of its bundle entry (reloadShaders)
   std::vector<std::array<float, 4>> cuts; bool up = false; std::vector<std::string> keep;   // names the desc points at while the shader is made
};
struct MaterialGpu { MaterialGpu *cast = nullptr, *plain = nullptr; ~MaterialGpu() { delete cast; delete plain; }   // plain: the shader without its `discard`, for the triangles that have no holes (Surface::plain)
  uint32_t version = 0; int gen = 0; GpuShader* sh = nullptr; std::vector<std::vector<uint8_t>> blocks; std::vector<Ref<Texture2D>> texs; int id = 0; };
Texture2D::~Texture2D() { delete gpu; }
void Texture2DArray::update_layer(const Ref<Image>& im, int layer) { std::lock_guard<std::mutex> g(mu); if (layer < (int)pending.size()) { pending[(size_t)layer] = im; dirty = true; } }
}  // namespace godot
using namespace godot;

namespace eng {
void freeTexture(GpuTexture* t) { delete t; }
void freeMaterial(MaterialGpu* m) { if (m) { std::lock_guard<std::mutex> g(dropMu); dropMat.push_back(m); } }
void freeInstances(GpuInstances* i) { if (i) { std::lock_guard<std::mutex> g(dropMu); dropInst.push_back(i); } }
static bool gAstc = false, gBc = false; bool astcOk() { return gAstc; } bool bcOk() { return gBc; }

// ---- tunables ---------------------------------------------------------------------------------------------------------------------
constexpr int MAX_BONES = 64, GLOW_LEVELS = 7, STREAM_AFTER = 3, SETTLE_FRAMES = 120, SHADOWLESS = 0;
constexpr float RING = 2;   // opaque draws go near to far, in rings each 2^(1/RING) times the last: the GPU skips what is hidden, and a ring still draws shader by shader
constexpr size_t STREAM_MIN = 1 << 20, UNIFORM_BYTES = 48 << 20;
constexpr sg_pixel_format HDR = SG_PIXELFORMAT_RGBA16F, LDR = SG_PIXELFORMAT_RGBA8, DEPTH = SG_PIXELFORMAT_DEPTH_STENCIL;
struct Frame { float proj[16], view[16], inv[16], cam[4], vp[4], sun[4], sunCol[4], amb[4], fog[4], clip[4]; };
static_assert(sizeof(Frame) == 304, "bake_shaders.py FRAME");

#include "shader_bundle.inl"
#include "shader_log.inl"
#include "shader_libs.inl"
#include "programs.inl"

#include "shaders.inl"
#include "pipelines.inl"
#include "upload.inl"
#include "walk.inl"
#include "targets.inl"
#include "trace.inl"
#include "draw.inl"
#include "drain.inl"
#include "collect.inl"
void renderFrame(int W, int H, double time) {
  static const bool collecting = std::getenv("ENGINE_COLLECT") != nullptr; static int tick = 0; if (collecting && ++tick % 8 == 0) collect(SceneTree::get()->root);
  if (headless) { std::vector<MaterialGpu*> m; std::vector<GpuInstances*> in; { std::lock_guard<std::mutex> g(dropMu); m.swap(dropMat); in.swap(dropInst); } for (auto* x : m) delete x; for (auto* x : in) delete x; return; }
#ifdef __EMSCRIPTEN__
  shadersPoll();
#endif
  const double t0 = ms(); frameNo++; shownAt = t0; Window* root = SceneTree::get()->root; Camera3D* cam = root->cam; if (!cam || W < 1 || H < 1) return; slow = {}; idleStep(t0); slow.idle = ms() - t0; { const double d0 = ms(); drain(); slow.drain = ms() - d0; }
  const Environment dflt; const Environment* env = root->world->env.is_valid() ? root->world->env.ptr() : &dflt;
  const float sc3 = dbg[2] > 0 ? dbg[2] : root->scale3d; const int w = std::max(1, (int)std::lround(W * sc3)), h = std::max(1, (int)std::lround(H * sc3)); int samples = root->msaa == Viewport::MSAA_DISABLED ? 1 : root->msaa == Viewport::MSAA_2X ? 2 : 4; if (!sg_query_pixelformat(HDR).msaa) samples = 1; if (sg_query_backend() == SG_BACKEND_GLES3 && samples == 2) samples = 4;
  if (dbg[1] > 0) samples = (int)dbg[1]; samples = platformSamples(samples); sceneT = {HDR, DEPTH, samples};
  // the camera: reverse z, 0..w
  const Transform3D cx = cam->get_global_transform(); const Basis R = cx.basis.orthonormalized(); eye = cx.origin; const Transform3D v = Transform3D(R, eye).inverse(); const float f = 1 / std::tan(cam->fov * (float)M_PI / 360), asp = (float)w / h, zn = cam->near_, zf = cam->far_;
  std::memset(&F, 0, sizeof F); F.proj[0] = f / asp; F.proj[5] = f; F.proj[10] = zn / (zf - zn); F.proj[11] = -1; F.proj[14] = zf * zn / (zf - zn);
  for (int c = 0; c < 3; c++) for (int r = 0; r < 3; r++) { F.view[c * 4 + r] = v.basis.rows[r][c]; F.inv[c * 4 + r] = R.rows[r][c]; } for (int r = 0; r < 3; r++) { F.view[12 + r] = v.origin[r]; F.inv[12 + r] = eye[r]; } F.view[15] = F.inv[15] = 1;
  { const Vector3 fw = -R.get_column(2), rt = R.get_column(0), u = R.get_column(1); auto pl = [&](int i, const Vector3& n, float d) { planes[i][0] = n.x; planes[i][1] = n.y; planes[i][2] = n.z; planes[i][3] = d; }; const float tx = asp / f, ty = 1 / f; const Vector3 L = (fw * tx + rt).normalized(), Rr = (fw * tx - rt).normalized(), B = (fw * ty + u).normalized(), T = (fw * ty - u).normalized(); pl(0, L, -L.dot(eye)); pl(1, Rr, -Rr.dot(eye)); pl(2, B, -B.dot(eye)); pl(3, T, -T.dot(eye)); pl(4, fw, -fw.dot(eye) - zn); pl(5, -fw, fw.dot(eye) + zf); }
  lodPx = root->lodPx; lodK = w * f / asp * 0.5f;
  traceMake(); shadowPlaces(R); draws.clear(); stream.clear(); canvas.clear(); sun = nullptr; if (!covered) walk(root); if (!missed.empty()) { bakeMissed(); draws.clear(); stream.clear(); canvas.clear(); walk(root); }
  F.cam[0] = eye.x; F.cam[1] = eye.y; F.cam[2] = eye.z; F.cam[3] = (float)std::fmod(time, 3600.0); F.vp[0] = (float)w; F.vp[1] = (float)h; F.vp[2] = 1.f / w; F.vp[3] = 1.f / h;
  if (sun) { const Vector3 d = sun->get_global_transform().basis.get_column(2).normalized(); const Color c = sun->color.srgb_to_linear(); const float e = sun->p[Light3D::PARAM_ENERGY]; F.sun[0] = d.x; F.sun[1] = d.y; F.sun[2] = d.z; F.sun[3] = sun->p[Light3D::PARAM_SPECULAR]; F.sunCol[0] = c.r * e; F.sunCol[1] = c.g * e; F.sunCol[2] = c.b * e; }
  { const Color a = env->ambient.srgb_to_linear(), g = env->fogCol.srgb_to_linear(); const float e = env->ambientEnergy; F.amb[0] = a.r * e; F.amb[1] = a.g * e; F.amb[2] = a.b * e; F.fog[0] = g.r; F.fog[1] = g.g; F.fog[2] = g.b; F.fog[3] = env->fog ? env->fogDensity : 0; }
  const bool top = sg_query_features().origin_top_left; const bool z01 = platformClipZeroOne(); F.clip[0] = z01 ? 1.f : 2.f; F.clip[1] = z01 ? 0.f : 1.f; F.clip[2] = top ? 0.f : 1.f; F.clip[3] = top ? 1.f : -1.f;
  std::stable_sort(draws.begin(), draws.end(), [](const Draw& a, const Draw& b) { const uint64_t p = a.key >> 54, q = b.key >> 54; return p != q ? p < q : a.holes != b.holes ? b.holes : a.ring != b.ring ? a.ring < b.ring : a.key < b.key; });
  static std::vector<Draw> casts[CASCADES], shown; drawsFor(1, shown); for (int k = 0; k < CASCADES; k++) drawsFor(2 << k, casts[k]);
  if (roomPics.is_valid()) textureOf(roomPics.ptr());
  for (auto& d : draws) { for (auto& t : d.m->texs) if (t.is_valid()) textureOf(t.ptr()); if (d.mask > 1) for (auto& t : d.m->cast->texs) if (t.is_valid()) textureOf(t.ptr()); }
  for (auto* c : canvas) if (MaterialGpu* g = materialOf(c->mat.ptr(), false)) for (auto& t : g->texs) if (t.is_valid()) textureOf(t.ptr()); if (!missed.empty()) bakeMissed();
  for (auto& q : hud) if (q.on && q.tex.is_valid()) textureOf(q.tex.ptr());
  if (stream.size() > streamCap) { if (streamBuf.id) sg_destroy_buffer(streamBuf); streamCap = std::max(STREAM_MIN, stream.size() * 3 / 2) & ~(size_t)15; sg_buffer_desc d{}; d.size = streamCap; d.usage.vertex_buffer = true; d.usage.write_transient = true; streamBuf = sg_make_buffer(&d); }
  if (!stream.empty()) { sg_write_buffer_desc d{}; d.src.data = {stream.data(), stream.size()}; d.dst.buffer = streamBuf; d.size = stream.size(); sg_write_buffer_transient(&d); }
  for (auto& q : batches) if (q.tex) textureOf(q.tex);
  if (!verts2.empty()) { if (verts2.size() > cap2) { if (buf2.id) sg_destroy_buffer(buf2); cap2 = std::max(STREAM_MIN, verts2.size() * 3 / 2) & ~(size_t)15; sg_buffer_desc d{}; d.size = cap2; d.usage.vertex_buffer = true; d.usage.write_transient = true; buf2 = sg_make_buffer(&d); } sg_write_buffer_desc d{}; d.src.data = {verts2.data(), verts2.size()}; d.dst.buffer = buf2; d.size = verts2.size(); sg_write_buffer_transient(&d); }
  if (samples != lastSamples) { freeRT(colorMS); freeRT(depth); freeRT(color); lastSamples = samples; }
  makeRT(color, w, h, HDR, 1, samples > 1); if (samples > 1) makeRT(colorMS, w, h, HDR, samples, false); makeRT(depth, w, h, DEPTH, samples, false);

  static bool dumped = false; if (static const char* dbg = std::getenv("ENGINE_DRAWS"); dbg && (int)draws.size() >= std::atoi(dbg) && !std::exchange(dumped, true)) for (auto& d : draws) std::fprintf(stderr, "DRAW sh=%d trans=%d blend=%d z=%d%d st=%d%d ref=%d pri=%d n=%d tris=%u dist=%.0f box=%.0f,%.0f,%.0f\n", d.sh->id, d.sh->trans, d.sh->blend, d.sh->ztest, d.sh->zwrite, d.sh->stRead, d.sh->stWrite, d.sh->stRef, (int)(d.key >> 54 & 255) - 128, d.n, d.count / 3, d.dist, d.s->box.size.x, d.s->box.size.y, d.s->box.size.z);
  if (std::exchange(dbg[3], 0.f)) {   // what is drawn, shader by shader: triangles in the scene, in the shadow pictures of this frame, vertices' bytes, triangles past 100 m
    struct Sum { int n = 0; double b[5] = {}, full = 0, s = 0, inst = 0; int stride = 0; GpuShader* sh; }; std::map<int, Sum> by; auto tri = [](const Draw& d) { return (double)d.count / 3 * d.n; }; for (auto& d : draws) { auto& q = by[d.sh->id]; q.sh = d.sh; q.stride = d.s->stride; const float e = std::exp2((float)d.ring / RING) - 1; if (d.mask & 1) { q.n++; q.b[e < 50 ? 0 : e < 150 ? 1 : e < 400 ? 2 : e < 1000 ? 3 : 4] += tri(d); q.full += (double)(d.s->lods.empty() ? d.s->ni : d.s->lods[0].first) / 3 * d.n; q.inst += d.n; } for (int k = 0; k < CASCADES; k++) if (d.mask & 2 << k) q.s += tri(d); }
    for (auto& [id, q] : by) std::fprintf(stderr, "SHADER %d %s draws=%d inst=%.0f ktri=%.0f <50=%.0f <150=%.0f <400=%.0f <1000=%.0f far=%.0f full=%.0f shadow=%.0f stride=%d trans=%d\n", id, hex(q.sh->key).c_str(), q.n, q.inst, (q.b[0] + q.b[1] + q.b[2] + q.b[3] + q.b[4]) / 1e3, q.b[0] / 1e3, q.b[1] / 1e3, q.b[2] / 1e3, q.b[3] / 1e3, q.b[4] / 1e3, q.full / 1e3, q.s / 1e3, q.stride, q.sh->trans);
  }
  // 0. the light: the grid's changes, the sky, the sun's shadows, what has bounced
  gridUpload(); traceValues(time); { const Frame keep = F; skyPass(time); F = keep; }
  for (int k = 0; k < CASCADES; k++) if (casNow[k] && !dbg[5]) { sg_pass q{}; q.action.depth.load_action = SG_LOADACTION_CLEAR; q.action.depth.clear_value = 0; q.action.depth.store_action = SG_STOREACTION_STORE; q.attachments.depth_stencil = casAtt[k]; q.label = "sun shadow"; sg_begin_pass(&q); shadowPass = sg_query_backend() == SG_BACKEND_GLES3 || sg_query_backend() == SG_BACKEND_GLCORE; drawList(casts[k], shadowFrame(F, k), true); shadowPass = false; sg_end_pass(); }
  { const Frame keep = F; probePass(); F = keep; }
  // 1. the scene
  sg_pass p{}; p.action.colors[0].load_action = SG_LOADACTION_CLEAR; p.action.colors[0].store_action = samples > 1 ? SG_STOREACTION_DONTCARE : SG_STOREACTION_STORE; { const Color c = env->bg.srgb_to_linear(); p.action.colors[0].clear_value = {c.r, c.g, c.b, 1}; } p.action.depth.load_action = SG_LOADACTION_CLEAR; p.action.depth.clear_value = 0; p.action.depth.store_action = SG_STOREACTION_DONTCARE; p.action.stencil.load_action = SG_LOADACTION_CLEAR; p.action.stencil.clear_value = 0; p.action.stencil.store_action = SG_STOREACTION_DONTCARE;
  stats.listMs = ms() - t0; slow.list = stats.listMs - slow.idle - slow.drain;
  if (samples > 1) { p.attachments.colors[0] = colorMS.att; p.attachments.resolves[0] = color.res; } else p.attachments.colors[0] = color.att; p.attachments.depth_stencil = depth.att; p.label = "scene"; sg_begin_pass(&p);
  const int64_t prims = drawList(shown, F, false);
  sg_end_pass(); stats.draws = (int)shown.size(); stats.prims = prims; if (std::exchange(shadersWanted, false)) { std::map<int, ShaderUse> u; for (auto& d : shown) { auto& q = u[d.sh->id]; q.id = d.sh->id; q.draws += 1; q.prims += (int64_t)d.count / 3 * d.n; q.key = hex(d.sh->key); } shadersShown.clear(); for (auto& q : u) shadersShown.push_back(q.second); }

  // 2. glow
  std::vector<std::pair<const char*, sg_view>> fin{{"hdr", color.tex}}; std::vector<float> lv(7); static const char* GN[] = {"g0", "g1", "g2", "g3", "g4", "g5", "g6"};
  if (env->glow) {
    float sum = 0; int last = -1; for (int i = 0; i < GLOW_LEVELS; i++) if (env->glowLevel[i] > 0) { sum += env->glowLevel[i]; last = i; } const RT* src = &color; GpuShader* g = canvasShader("glow");
    for (int i = 0; i <= last; i++) {
      const int gw = std::max(1, w >> (i + 1)), gh = std::max(1, h >> (i + 1)); makeRT(glow[i], gw, gh, HDR, 1, false); sg_pass q{}; q.action = LOAD_NONE(); q.attachments.colors[0] = glow[i].att; q.label = "glow"; sg_begin_pass(&q);
      blit(g, {HDR, SG_PIXELFORMAT_NONE, 1}, {{"texel", {1.f / src->w, 1.f / src->h}}, {"first", {i == 0 ? 1.f : 0.f}}, {"threshold", {env->glowThresh / light_.exposure}}, {"ramp", {env->glowScale}}, {"bloom", {env->glowBloom}}, {"strength", {env->glowStrength}}}, {{"src", src->tex}}); sg_end_pass(); src = &glow[i];
      if (env->glowLevel[i] > 0) { lv[(size_t)i] = env->glowLevel[i] / (env->glowNorm ? sum : 1) * env->glowIntensity; fin.push_back({GN[i], glow[i].tex}); }
    }
  }
  { const Frame keep = F; eyePass(color.tex);   /* the whole picture: the glow holds only what is brighter than its threshold, and an eye that looked there saw a black street and stood wide open all day */ F = keep; } fin.push_back({"eye", eyeRT[eyeAt].tex});
  // 3. to the display's space, the grade, the HUD
  sg_swapchain sc{}; const bool window = !drawAside && platformSwapchain(sc); if (window && sc.invalid) { sg_commit(); return; }
  const Target outT = window ? Target{sc.color_format, sc.depth_format, sc.sample_count} : Target{LDR, SG_PIXELFORMAT_NONE, 1}; if (!window) makeRT(outRT, W, H, LDR, 1, false);
  auto finalPass = [&](const Target& t) { const Vals vals{{"lv", lv}, {"exposure", {env->exposure}}, {"fx", {1.f / w, 1.f / h, root->ssaa == Viewport::SCREEN_SPACE_AA_FXAA ? 1.f : 0.f, env->glow ? 1.f : 0.f}}}; blit(canvasShader("final"), t, vals, fin); };
  const bool small = upscaler > 0 && (w < W || h < H); const int gw = small ? w : W, gh = small ? h : H; const size_t gn = canvas.size() + (small ? 1 : 0);   // the grade at the size of the scene; the last pass only stretches
  for (size_t i = 0; i < gn; i++) makeRT(ldr[i & 1], gw, gh, LDR, 1, false);
  F.vp[0] = (float)gw; F.vp[1] = (float)gh; F.vp[2] = 1.f / gw; F.vp[3] = 1.f / gh;
  auto canvasPass = [&](CanvasItem* c, const Target& t, sg_view screen) { MaterialGpu* g = c->mat->gpu; if (!g || !g->sh->ok) return; sg_apply_pipeline(pipelineOf(g->sh, nullptr, 0, false, t)); sg_bindings b{}; b.vertex_buffers[0] = quadBuf; bindTextures(b, g->sh, g->texs, screen); sg_apply_bindings(&b); if (g->sh->frameFs) { const sg_range r{&F, sizeof F}; sg_apply_uniforms(1, &r); } for (size_t i = 0; i < g->blocks.size(); i++) { const sg_range r{g->blocks[i].data(), g->blocks[i].size()}; sg_apply_uniforms(g->sh->blocks[i].slot, &r); } sg_draw(0, 3, 1); };
  const Target L{LDR, SG_PIXELFORMAT_NONE, 1};
  for (size_t i = 0; i < gn; i++) { sg_pass q{}; q.action = LOAD_NONE(); q.attachments.colors[0] = ldr[i & 1].att; q.label = "display"; sg_begin_pass(&q); if (i == 0) finalPass(L); else canvasPass(canvas[i - 1], L, ldr[(i - 1) & 1].tex); sg_end_pass(); }
  sg_view pic{}; if (small) { const RT& l = ldr[(gn - 1) & 1]; pic = l.tex; if (upscaler == 2) { makeRT(upRT, W, H, LDR, 1, false); if (platformUpscale(l.img, upRT.img, w, h, W, H)) pic = upRT.tex; } F.vp[0] = (float)W; F.vp[1] = (float)H; F.vp[2] = 1.f / W; F.vp[3] = 1.f / H; }
  sg_pass o{}; o.action = LOAD_NONE(); o.label = "out"; if (window) o.swapchain = sc; else o.attachments.colors[0] = outRT.att; sg_begin_pass(&o); if (small) blit(canvasShader(sg_query_features().origin_top_left ? "quad" : "quadup"), outT, {}, {{"pic", pic}}); else if (canvas.empty()) finalPass(outT); else canvasPass(canvas.back(), outT, ldr[(canvas.size() - 1) & 1].tex);
  for (auto& q : hud) if (q.on && q.tex.is_valid() && q.tex->gpu) { sg_apply_viewport(q.x, q.y, q.w, q.h, true); blit(canvasShader("quad"), outT, {}, {{"pic", q.tex->gpu->view}}); }
  if (!batches.empty()) {
    static Surface s2; if (!s2.stride) { for (auto& o : s2.off) o = -1; s2.off[Surface::POS] = 0; s2.off[Surface::COL] = 12; s2.off[Surface::UV] = 16; s2.stride = 24; }
    GpuShader* g = canvasShader("flat2d"); if (g->ok) {
      sg_apply_pipeline(pipelineOf(g, &s2, 0, false, outT)); if (g->frameVs) { const sg_range r{&F, sizeof F}; sg_apply_uniforms(0, &r); } if (g->frameFs) { const sg_range r{&F, sizeof F}; sg_apply_uniforms(1, &r); }
      const float view[4] = {2.f / W, 2.f / H, 0, 0}; for (auto& k : g->blocks) { const sg_range r{view, 16}; sg_apply_uniforms(k.slot, &r); }
      for (auto& q : batches) { sg_bindings b{}; b.vertex_buffers[0] = buf2; b.vertex_buffer_offsets[0] = (int)q.off; b.vertex_buffers[1] = defBuf; b.vertex_buffers[2] = defBuf; bindTextures(b, g, {}, {}); if (q.tex && q.tex->gpu) b.views[g->texs[0].slot] = q.tex->gpu->view; sg_apply_viewport(0, 0, W, H, true); if (q.clip.w) sg_apply_scissor_rect(q.clip.x, q.clip.y, q.clip.w, q.clip.h, true); else sg_apply_scissor_rect(0, 0, W, H, true); sg_apply_bindings(&b); sg_draw(0, q.n, 1); }
    }
    batches.clear(); verts2.clear();
  }
  sg_end_pass(); upLate = slow.late; const double commitAt = ms(); sg_commit(); lastW = W; lastH = H; const double t1 = ms(); saySlow(t0, t1, t1 - commitAt); static double last = 0, avg = 16; if (last > 0) avg += (t1 - last - avg) * 0.05; last = t1; stats.fps = 1000 / std::max(0.01, avg); stats.cpuMs = t1 - t0;
}
// (a window's frame is read from the screen: platform_web.cpp can, within the frame)
bool grab(std::vector<uint8_t>& px, int& w, int& h) { if (headless) return false; w = outRT.img.id ? outRT.w : lastW; h = outRT.img.id ? outRT.h : lastH; px.resize((size_t)w * h * 4); return platformRead(outRT.img, w, h, px.data()); }
bool capture(const std::string& f) { if (headless) return false; const int w = outRT.img.id ? outRT.w : lastW, h = outRT.img.id ? outRT.h : lastH; Ref<Image> i = Image::create(w, h, false, Image::FORMAT_RGBA8); if (!platformRead(outRT.img, w, h, i->data.ptrw())) return false; for (int64_t k = 3; k < i->data.size(); k += 4) i->data.ptrw()[k] = 255; const bool ok = i->save_png(String(f.c_str())) == OK;
#ifdef __EMSCRIPTEN__
  if (ok) platformSaved(f);
#endif
  return ok; }

static void slog(const char* tag, uint32_t level, uint32_t item, const char* msg, uint32_t line, const char* file, void* ud) {
  if (item == SG_LOGITEM_GL_IMAGE_SAMPLER_NAME_NOT_FOUND_IN_SHADER) return;   // (GL: the driver took out a texture the program does not use; no fault)
  if (level <= 2) { static int n = 0; stats.gpuErrors++; if (n++ > 40) return; } slog_func(tag, level, item, msg, line, file, ud); }
bool renderInit(const std::string& b, bool hl) {
  headless = hl; if (hl) { gAstc = true; return true; }
  sg_desc d{}; d.environment = platformEnvironment(); d.logger.func = slog; d.buffer_pool_size = 1 << 15; d.image_pool_size = 1 << 13; d.view_pool_size = 1 << 14; d.shader_pool_size = 512; d.pipeline_pool_size = 2048; d.sampler_pool_size = 64; d.uniform_buffer_size = (int)UNIFORM_BYTES; sg_setup(&d); up = true;
  gAstc = sg_query_pixelformat(SG_PIXELFORMAT_ASTC_4x4_RGBA).sample; gBc = sg_query_pixelformat(SG_PIXELFORMAT_BC1_RGBA).sample; platformReady();
  bundlePath = !b.empty() ? b : geo::datafs::root() + "/runtime/build/shaders/" + platformSlang() + ".json";
#ifdef ENGINE_IOS
  if (b.empty()) bundlePath = platformShaders();
#endif
  canBake = platformCanBake(); const bool ok = loadBundle();
  const float def[20] = {1, 1, 1, 1}, q[6] = {-1, -1, 3, -1, -1, 3}; sg_buffer_desc bd{}; bd.usage.vertex_buffer = true; bd.data = {def, sizeof def}; defBuf = sg_make_buffer(&bd); bd.data = {q, sizeof q}; quadBuf = sg_make_buffer(&bd);
  Ref<Image> wi = Image::create(1, 1, false, Image::FORMAT_RGBA8), bi = Image::create(1, 1, false, Image::FORMAT_RGBA8); wi->fill(Color(1, 1, 1, 1)); bi->fill(Color(0, 0, 0, 1)); white = ImageTexture::create_from_image(wi); black = ImageTexture::create_from_image(bi); Ref<Texture2DArray> ta; ta.instantiate(); Array ar; ar.push_back(wi); ta->create_from_images(ar); whiteArr = ta; for (auto* t : {&white, &black, &whiteArr}) textureOf(t->ptr()); return ok;
}
void roomPictures(const Ref<Texture2D>& t) { roomPics = t; }   // one flat picture a room, a layer each; or one pixel a room, its red the kind
void renderShutdown() { if (!up) return; for (auto& q : hud) q.tex = Ref<ImageTexture>(); white = black = whiteArr = roomPics = Ref<Texture2D>(); drain(); sg_shutdown(); up = false; }
}  // namespace eng
