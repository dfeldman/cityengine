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
#include "trace_grid.hpp"

namespace eng { Stats stats; float dbg[12] = {}; }   // dbg 0: a shader id not drawn, 1: samples, 2: the scene's scale, 3: say what is drawn, shader by shader, 4: a shader id drawn alone, 5: 1 = no shadow pictures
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
  std::string text; uint64_t key = 0; std::vector<std::array<float, 4>> cuts; bool up = false; std::vector<std::string> keep;   // names the desc points at while the shader is made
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

static std::string& bundleText() { static auto& t = *new std::string; return t; }   // the file (55 MB), where it cannot be mapped
/** the file as pages of the disk: they cost no memory of ours, the system lets them go and reads them again. Empty: read it instead. (A new bake puts a new file in its place, so a mapped one never changes; an old map stays: shaders under way may point into it) */
static std::string_view bundleMap(const std::string& p) {
#ifdef __EMSCRIPTEN__
  return {};
#else
  const int fd = ::open(p.c_str(), O_RDONLY); if (fd < 0) return {}; struct ::stat sb; void* m = ::fstat(fd, &sb) == 0 && sb.st_size > 0 ? ::mmap(nullptr, (size_t)sb.st_size, PROT_READ, MAP_PRIVATE, fd, 0) : MAP_FAILED; ::close(fd);
  return m == MAP_FAILED ? std::string_view() : std::string_view((const char*)m, (size_t)sb.st_size);
#endif
}
static std::unordered_map<std::string, std::string_view>& bundle() { static auto& b = *new std::unordered_map<std::string, std::string_view>; return b; }   // key -> json text of the entry
static std::unordered_map<uint64_t, GpuShader*> shaders; static std::string bundlePath; static bool canBake = false; static int nextShader = 1, nextMat = 1; static std::vector<std::string> missed;
static sg_buffer defBuf, quadBuf, streamBuf; static size_t streamCap = 0; static std::vector<uint8_t> stream; static Ref<Texture2D> white, black, whiteArr;
static int64_t frameNo = 0;

static std::string hex(uint64_t k) { char b[20]; std::snprintf(b, sizeof b, "%016llx", (unsigned long long)k); return b; }
static bool splitBundle(const std::string_view T, std::unordered_map<std::string, std::string_view>& to) {
  size_t i = T.find("\"shaders\": ["); if (i == std::string::npos) return false; i += 12; int d = 0; bool q = false; size_t at = 0;
  for (; i < T.size(); i++) { const char c = T[i]; if (q) { if (c == '\\') i++; else if (c == '"') q = false; continue; } if (c == '"') q = true; else if (c == '{') { if (d++ == 0) at = i; } else if (c == '}') { if (--d == 0) { const std::string_view e = T.substr(at, i - at + 1); const size_t k = e.rfind("\"key\": \""); to[std::string(e.substr(k + 8, 16))] = e; } } else if (c == ']' && d == 0) break; }
  return true;
}
#ifdef __EMSCRIPTEN__
// Two bundles (tools/lite_shaders.py): the first, small, with light texts of the big shaders, is read at the start; the whole one by a thread of its own once the picture is up.
struct RestBundle { std::string text; std::unordered_map<std::string, std::string_view> all; std::atomic<int> state{0}; };   // 0 no first bundle was found or not begun, 1 on its way, 2 read, 3 in use
static RestBundle& restB() { static auto& r = *new RestBundle; return r; }
static bool firstOnly = false; struct FullShader { uint64_t key; int ms; }; static std::vector<FullShader> fulls; static std::vector<uint64_t> lacking;   // light ones in use; those the first bundle does not know
static void restStart() { auto& r = restB(); if (!firstOnly || r.state) return; r.state = 1; std::thread([] { auto& r = restB(); std::string p = bundlePath; p.replace(p.rfind(".json"), 5, "-rest.json"); if (!geo::datafs::read(p, r.text)) geo::datafs::read(bundlePath, r.text); splitBundle(r.text, r.all); r.state = 2; }).detach(); }
static void restTake() { auto& r = restB(); if (r.state != 2) return; r.state = 3; for (auto& e : r.all) bundle().insert(e); std::fprintf(stderr, "engine: all %d shaders are here, %d light ones in use, %d were lacking\n", (int)r.all.size(), (int)fulls.size(), (int)lacking.size()); }
/** Phone: the whole texts are 125 MB unpacked, for one shader that lacks. It takes that shader's part instead (tools/lite_shaders.py: 256 of them, by the key's first two letters), on one thread, and keeps nothing */
struct RestParts { std::mutex mu; std::vector<uint64_t> want; std::vector<std::pair<uint64_t, std::string>> got; bool busy = false; std::unordered_set<uint64_t> tried; };
static RestParts& restP() { static auto& r = *new RestParts; return r; }
static std::string partOf(const std::string& k) { std::string p = bundlePath, t; p.replace(p.rfind(".json"), 5, "-rest/" + k.substr(0, 2) + ".json"); std::unordered_map<std::string, std::string_view> m; if (geo::datafs::read(p, t)) splitBundle(t, m); const auto e = m.find(k); return e == m.end() ? std::string() : std::string(e->second); }
static void partStart(uint64_t key) {
  auto& r = restP(); std::lock_guard<std::mutex> l(r.mu); r.want.push_back(key); if (r.busy) return; r.busy = true;
  std::thread([] { auto& r = restP(); for (;;) { uint64_t k; { std::lock_guard<std::mutex> l(r.mu); if (r.want.empty()) { r.busy = false; return; } k = r.want.back(); r.want.pop_back(); } std::string t = partOf(hex(k)); std::lock_guard<std::mutex> l(r.mu); r.got.push_back({k, std::move(t)}); } }).detach();
}
#endif
static bool loadBundle() {   // one entry a line would be simpler to split, but json.dump writes one line: split at the depth-1 objects
  std::string t; const std::string_view onDisk = bundleMap(bundlePath);
#ifdef __EMSCRIPTEN__
  { std::string p = bundlePath; if (p.size() > 5) p.replace(p.size() - 5, 5, "-first.json"); static const char* all = std::getenv("ENGINE_FULL"); if (!all && geo::datafs::read(p, t)) firstOnly = true; }   // ENGINE_FULL=1: as before
#endif
  if (onDisk.empty() && t.empty() && !geo::datafs::read(bundlePath, t)) { std::ifstream f(bundlePath, std::ios::binary);
#ifdef ENGINE_REPO
    if (!f) f.open(std::string(ENGINE_REPO "/port/build/shaders/") + platformSlang() + ".json", std::ios::binary);
#endif
    std::stringstream b; b << f.rdbuf(); t = b.str(); }   // (the bundle is part of the game: packs alone do not hold it)
  if (t.empty() && onDisk.empty()) { std::string e = "engine: no shader bundle " + bundlePath + "\n"; std::fputs(e.c_str(), stderr); return false; }
  bundle().clear(); bundleText().swap(t); std::string().swap(t); return splitBundle(onDisk.empty() ? std::string_view(bundleText()) : onDisk, bundle());
}
static const std::string* nm(const std::string& s) { return StringName(s.c_str()).p; }

// ---- shaders ------------------------------------------------------------------------------------------------------------------------
static sg_view matView(const std::string& n); static void vpOf(int w, int h);
static sg_sampler samplerOf(bool nearest, bool mip, bool aniso, bool repeat) {
  static std::unordered_map<int, sg_sampler> c; const int k = nearest | mip << 1 | aniso << 2 | repeat << 3; auto it = c.find(k); if (it != c.end()) return it->second;
  sg_sampler_desc d{}; d.min_filter = d.mag_filter = nearest ? SG_FILTER_NEAREST : SG_FILTER_LINEAR; d.mipmap_filter = nearest ? SG_FILTER_NEAREST : SG_FILTER_LINEAR; d.max_lod = mip ? 1000.f : 0.f; d.min_lod = 0; d.wrap_u = d.wrap_v = d.wrap_w = repeat ? SG_WRAP_REPEAT : SG_WRAP_CLAMP_TO_EDGE; if (aniso && mip && !nearest) d.max_anisotropy = 4;
  if (!mip) d.max_lod = 0.001f; return c[k] = sg_make_sampler(&d);
}
#ifdef __EMSCRIPTEN__
static std::unordered_map<uint64_t, uint64_t>& lateShaders() { static auto& m = *new std::unordered_map<uint64_t, uint64_t>; return m; }   // shader key -> the program being compiled aside
#endif
#ifdef __EMSCRIPTEN__
static std::unordered_set<uint64_t>& asked() { static auto& m = *new std::unordered_set<uint64_t>; return m; }   // those of them the picture lacks
#endif
/** aside (the web): only start compiling; its number, 0: cannot */
static GpuShader* makeShader(const std::string& text, uint64_t* aside = nullptr) {
  const geo::Json j = geo::Json::parse(text); GpuShader* g = new GpuShader(); g->id = nextShader++;
#ifndef __EMSCRIPTEN__
  g->text = text;   // (reloadShaders compares)
#endif
  sg_shader_desc d{}; const geo::Json &y = j["y"], &m = j["mode"]; g->keep.reserve(128);
  auto keep = [&](const std::string& s) { g->keep.push_back(s); return g->keep.back().c_str(); }; auto stage = [](const std::string& s) { return s[0] == 'v' ? SG_SHADERSTAGE_VERTEX : SG_SHADERSTAGE_FRAGMENT; }; auto I = [](const geo::Json& v) { return v.type == geo::Json::Str ? std::atoi(v.s.c_str()) : (int)v.n; };
  d.vertex_func.source = keep(j["vs"].s); d.fragment_func.source = keep(j["fs"].s); const bool msl = sg_query_backend() != SG_BACKEND_GLES3 && sg_query_backend() != SG_BACKEND_GLCORE; d.vertex_func.entry = d.fragment_func.entry = msl ? "main0" : "main";
  static const std::map<std::string, int> SEM{{"POS", 0}, {"NRM", 1}, {"COL", 2}, {"UV", 3}, {"UV2", 4}, {"CUS0", 5}, {"CUS1", 6}, {"CUS2", 7}, {"BONES", 8}, {"WEIGHTS", 9}, {"M0", 10}, {"M1", 11}, {"M2", 12}, {"ICOL", 13}, {"ICUS", 14}, {"FSQ", 15}};
  static const char* GLSL[] = {"a_pos", "a_nrm", "a_col", "a_uv", "a_uv2", "a_cus0", "a_cus1", "a_cus2", "a_bones", "a_weights", "i_m0", "i_m1", "i_m2", "i_col", "i_cus", "a_pos"};
  for (size_t i = 0; i < j["attrs"].a.size(); i++) { const int s = SEM.at(j["attrs"][i].s); g->attrs.push_back(s); d.attrs[i].glsl_name = GLSL[s]; d.attrs[i].base_type = SG_SHADERATTRBASETYPE_FLOAT; }
  for (auto& e : y["ubs"].o) {
    const int slot = I(e.second["slot"]); auto& u = d.uniform_blocks[slot]; u.stage = stage(e.second["stage"].s); u.size = (uint32_t)I(e.second["size"]); u.layout = SG_UNIFORMLAYOUT_STD140; u.msl_buffer_n = (uint8_t)I(e.second["msl_buffer_n"]);
    if (!msl) { u.glsl_uniforms[0].type = SG_UNIFORMTYPE_FLOAT4; u.glsl_uniforms[0].array_count = (uint16_t)I(e.second["u_array_count"]); u.glsl_uniforms[0].glsl_name = keep(e.second["u_glsl_name"].s); }
    if (slot == 0) g->frameVs = true; if (slot == 1) g->frameFs = true; if (slot == 5) g->trace = true;
  }
  for (auto& u : j["ubs"].a) { Block b; b.slot = I(u["slot"]); b.size = I(u["size"]); for (auto& q : u["members"].a) { Member mm; mm.name = nm(q["name"].s); mm.n = I(q["n"]); mm.off = I(q["off"]); mm.count = I(q["count"]); for (auto& v : q["dv"].a) mm.dv.push_back((float)v.n); b.m.push_back(mm); } g->blocks.push_back(std::move(b)); }
  for (auto& t : j["texs"].a) { TexSlot s; s.name = nm(t["name"].s); s.slot = I(t["slot"]); s.array = t["array"].b; s.nearest = t["nearest"].b; s.screen = t["screen"].b; s.black = t["black"].b; s.eng = t["eng"].b; g->texs.push_back(s); }
  for (auto& e : y["views"].o) { auto& v = d.views[I(e.second["slot"])].texture; v.stage = stage(e.second["stage"].s); v.image_type = e.second["type"].s == "array" ? SG_IMAGETYPE_ARRAY : SG_IMAGETYPE_2D; v.sample_type = e.second["sample_type"].s == "uint" ? SG_IMAGESAMPLETYPE_UINT : e.second["sample_type"].s == "depth" ? SG_IMAGESAMPLETYPE_DEPTH : e.second["sample_type"].s == "unfilterable_float" ? SG_IMAGESAMPLETYPE_UNFILTERABLE_FLOAT : SG_IMAGESAMPLETYPE_FLOAT; v.msl_texture_n = (uint8_t)I(e.second["msl_texture_n"]); }
  for (auto& e : y["smps"].o) { auto& s = d.samplers[I(e.second["slot"])]; s.stage = stage(e.second["stage"].s); s.sampler_type = e.second["sampler_type"].s == "comparison" ? SG_SAMPLERTYPE_COMPARISON : e.second["sampler_type"].s == "nonfiltering" ? SG_SAMPLERTYPE_NONFILTERING : SG_SAMPLERTYPE_FILTERING; s.msl_sampler_n = (uint8_t)I(e.second["msl_sampler_n"]); }
  for (size_t i = 0; i < y["pairs"].a.size(); i++) { const geo::Json& e = y["pairs"][i]; auto& p = d.texture_sampler_pairs[I(e["slot"])]; p.stage = stage(e["stage"].s); p.view_slot = (uint8_t)I(e["view_slot"]); p.sampler_slot = (uint8_t)I(e["sampler_slot"]); if (!msl) p.glsl_name = keep(e["glsl_name"].s); }
  for (auto& s : j["smps"].a) if (s["cmp"].b) g->smps.push_back({I(s["slot"]), sg_sampler{0}}); else g->smps.push_back({I(s["slot"]), samplerOf(s["nearest"].b, s["mip"].b, s["aniso"].b, s["repeat"].b)});
  for (auto& c : m["cuts"].a) g->cuts.push_back({(float)c[(size_t)0].n, (float)c[1].n, (float)c[2].n, (float)c[3].n}); g->up = m["up"].b; g->canvas = m["canvas"].b; g->shadow = m["shadow"].b; g->trans = m["trans"].b; g->zwrite = m["zwrite"].b; g->ztest = m["ztest"].b; g->skin = m["skin"].b; g->cull = m["cull"].s == "back" ? 1 : m["cull"].s == "front" ? 2 : 0; g->blend = m["blend"].s == "add" ? 1 : m["blend"].s == "mul" ? 2 : 0;
  if (m["stencil"].type == geo::Json::Obj) { const geo::Json& s = m["stencil"]; g->stencil = true; g->stRead = s["read"].b; g->stWrite = s["write"].b; g->stRef = I(s["ref"]); static const std::map<std::string, sg_compare_func> C{{"always", SG_COMPAREFUNC_ALWAYS}, {"equal", SG_COMPAREFUNC_EQUAL}, {"not_equal", SG_COMPAREFUNC_NOT_EQUAL}, {"less", SG_COMPAREFUNC_LESS}, {"greater", SG_COMPAREFUNC_GREATER}, {"less_or_equal", SG_COMPAREFUNC_LESS_EQUAL}, {"greater_or_equal", SG_COMPAREFUNC_GREATER_EQUAL}}; auto it = C.find(s["cmp"].s); g->stCmp = it == C.end() || !g->stRead ? SG_COMPAREFUNC_ALWAYS : it->second; }
  const std::string label = j["key"].s; d.label = label.c_str(); g->chars = (double)j["fs"].s.size();
#ifdef __EMSCRIPTEN__
  if (aside) { *aside = platformProgramStart(d.vertex_func.source, d.fragment_func.source); if (*aside) { delete g; return nullptr; } }
#endif
  const double shT = eng::wallS(); g->sh = sg_make_shader(&d); { static double sum = 0; static int n = 0; const double t = eng::wallS() - shT; sum += t; n++; slow.shader += t * 1000; slow.shaders++; static const bool say = std::getenv("GP_STUDIO") || std::getenv("GP_STUDIO_TILE") || std::getenv("GP_PROFILE"); if (say && t > 1) std::printf("STUDIO shader %s took %.1f s to compile; %d shaders, %.1f s so far\n", label.c_str(), t, n, sum); } g->ok = sg_query_shader_state(g->sh) == SG_RESOURCESTATE_VALID; if (!g->ok) std::fprintf(stderr, "engine: shader %s failed\n", label.c_str());
  g->keep.clear(); return g;
}
static int shaderGen = 0;   // (reloadShaders: materials look their shader up again)
static uint64_t fnv(const std::string& s) { uint64_t h = 1469598103934665603ull; for (unsigned char c : s) { h ^= c; h *= 1099511628211ull; } return h; }
static bool shaderNow = false;   // (the web: compile at once, the page waits: what draws the whole picture)
static GpuShader* shaderOf(const std::string& code, uint64_t key) {
  auto it = shaders.find(key);
#ifdef __EMSCRIPTEN__
  if (shaderNow && it != shaders.end() && lateShaders().erase(key)) { asked().erase(key); GpuShader* g = makeShader(std::string(bundle().find(hex(key))->second)); g->key = key; *it->second = std::move(*g); }
#endif
  if (it != shaders.end()) {
#ifdef __EMSCRIPTEN__
    if (!it->second->ok && lateShaders().count(key)) asked().insert(key);
#endif
    return it->second; }
  const auto e = bundle().find(hex(key));
#ifdef __EMSCRIPTEN__
  if (geo::memcap::tiny && e == bundle().end() && firstOnly && restP().tried.insert(key).second) {
    std::fprintf(stderr, "engine: shader %s is not in the first bundle\n", hex(key).c_str()); if (!shaderNow) { lacking.push_back(key); partStart(key); GpuShader* g = new GpuShader(); g->key = key; return shaders[key] = g; }
    if (const std::string t = partOf(hex(key)); !t.empty()) { GpuShader* g = makeShader(t); g->key = key; return shaders[key] = g; } }
  if (!geo::memcap::tiny && e == bundle().end() && firstOnly && restB().state < 3) {   // it comes with the whole bundle: until then its things are not drawn; what draws the whole picture is waited for
    std::fprintf(stderr, "engine: shader %s is not in the first bundle\n", hex(key).c_str()); restStart(); if (!shaderNow) { lacking.push_back(key); GpuShader* g = new GpuShader(); g->key = key; return shaders[key] = g; }
    while (restB().state < 2) std::this_thread::sleep_for(std::chrono::milliseconds(2)); restTake(); return shaderOf(code, key); }
#endif
  if (e == bundle().end()) {
    stats.missingShaders++; std::fprintf(stderr, "engine: shader %s is not in the bundle\n", hex(key).c_str());
    if (canBake) { std::ofstream f(geo::datafs::root() + "/port/engine/shaders/variants/" + hex(key) + ".gdshader", std::ios::binary); f << code; missed.push_back(hex(key)); }
#ifdef __EMSCRIPTEN__
    else if (std::getenv("ENGINE_COLLECT")) platformPutShader(hex(key), code);
#endif
#ifdef ENGINE_IOS   // a phone cannot bake: it leaves the code in its Documents (tools/phone.sh shaders fetches, splits)
    { static std::set<uint64_t> said; if (said.insert(key).second) { std::ofstream f(platformDocs() + "/shaders.txt", std::ios::binary | std::ios::app); f << "\n//////// " << hex(key) << "\n" << code; } }
#endif
    return shaders[key] = new GpuShader();
  }
#ifdef __EMSCRIPTEN__
  { uint64_t id = 0; static const bool say = std::getenv("ENGINE_WARMLOG") != nullptr; if (say) std::fprintf(stderr, "WARM %s\n", hex(key).c_str()); GpuShader* g = shaderNow || lateShaders().count(key) ? makeShader(std::string(e->second)) : makeShader(std::string(e->second), &id); if (!g) { lateShaders()[key] = id; asked().insert(key); g = new GpuShader(); } g->key = key; return shaders[key] = g; }
#endif
  GpuShader* g = makeShader(std::string(e->second)); g->key = key; return shaders[key] = g;
}
#ifdef __EMSCRIPTEN__
static int64_t heldAt = -9;   // the last picture that left things out (firstDraw)
int shadersLate() { return (int)asked().size() + (frameNo - heldAt < 3 ? 1 : 0); }
/** the whole texts take the place of the light ones while riding: one at a time, the cheap first, compiled aside; the first draw with each still holds the page (the browser makes the machine code there), so a dear one is followed by a long rest */
TUNE(double, FULL_MOST_MS, 260);   // a whole text whose first draw holds the page longer waits for a quiet moment (eng::quiet: standing, a map or menu open, the loading screen)
TUNE(double, QUIET_MOST_MS, 300);   // (dearer ones never come: tools/lite_shaders.py STAY_MS, their light text is made to be looked at) and these for one where nothing moves (eng::quiet = 2: a map, a menu, the loading screen)
static int keptLight = 0;
static void swapIn(uint64_t key, GpuShader* g) { GpuShader* o = shaders[key]; for (auto& p : o->pips) sg_destroy_pipeline(p.second); sg_destroy_shader(o->sh); g->key = key; *o = std::move(*g); delete g; }
static void fullStep(double t, bool& any) {
  constexpr double AFTER_S = 6, GAP_S = 1.5, REST = 0.04;   // after the last thing the picture lacked; between two; holds are at most this share of the time
  static double calm = 0, next = 0, sum = 0; static FullShader at{0, 0}; static uint64_t id = 0; static int done = 0; if (!asked().empty() || !lateShaders().empty()) { calm = t; return; } if (!done && !at.key && !calm) calm = t;
  if (geo::memcap::tiny) {   // (Phone: the lacking ones as their parts come, one a picture; the light ones stay)
    std::pair<uint64_t, std::string> q{0, ""}; { auto& r = restP(); std::lock_guard<std::mutex> l(r.mu); if (r.got.empty()) return; q = std::move(r.got.back()); r.got.pop_back(); }
    lacking.erase(std::remove(lacking.begin(), lacking.end(), q.first), lacking.end()); if (q.second.empty()) { std::fprintf(stderr, "engine: shader %s is not in the bundle\n", hex(q.first).c_str()); return; }
    uint64_t p = 0; if (GpuShader* g = makeShader(q.second, &p)) { g->key = q.first; *shaders[q.first] = std::move(*g); any = true; } else lateShaders()[q.first] = p; return; }
  if (restB().state == 0 && t - calm > 1 && streetUp && !fulls.empty()) restStart(); restTake(); if (restB().state != 3) return;
  if (!lacking.empty()) { for (int n = 0; n < 4 && !lacking.empty(); n++) { const uint64_t k = lacking.back(); lacking.pop_back(); const auto e = bundle().find(hex(k)); if (e == bundle().end()) { std::fprintf(stderr, "engine: shader %s is not in the bundle\n", hex(k).c_str()); continue; } uint64_t p = 0; if (GpuShader* g = makeShader(std::string(e->second), &p)) { g->key = k; *shaders[k] = std::move(*g); any = true; } else lateShaders()[k] = p; } return; }
  if (t - calm < AFTER_S) return;
  if (!at.key) { if (t < next || fulls.empty()) return; const auto b = std::min_element(fulls.begin(), fulls.end(), [](auto& a, auto& c) { return a.ms < c.ms; }); if (b->ms > (eng::quiet > 1 ? 1e9 : eng::quiet ? (double)QUIET_MOST_MS : (double)FULL_MOST_MS)) return; at = *b; fulls.erase(b); const auto e = restB().all.find(hex(at.key)); if (e == restB().all.end()) { at.key = 0; return; }
    id = 0; if (GpuShader* g = makeShader(std::string(e->second), &id)) { swapIn(at.key, g); any = true; id = 0; } }
  if (id && !platformProgramDone(id)) return;
  if (id) { GpuShader* g = makeShader(std::string(restB().all.find(hex(at.key))->second)); swapIn(at.key, g); any = true; }
  std::fprintf(stderr, "engine: whole %s, %d ms expected%s\n", hex(at.key).c_str(), at.ms, eng::quiet ? ", quiet" : ""); next = t + (eng::quiet ? 0.7 : std::max(GAP_S, at.ms * 0.001 / REST)); done++; sum += at.ms; at.key = 0; if (fulls.empty()) std::fprintf(stderr, "engine: %d whole shaders in the place of light ones, %d of them dear\n", done, keptLight);
}
/** each frame: those the browser has finished come into use (an empty one stood for them: their things were not drawn). At the start those of shaders/warm.txt are begun, before anything asks */
static void shadersPoll() {
  static bool warm = false; static std::vector<std::string> ahead; static size_t begun = 0; if (!warm) { warm = true; std::string t, k; if (geo::datafs::read(geo::datafs::root() + "/port/engine/shaders/warm.txt", t)) { std::istringstream s(t); while (s >> k) ahead.push_back(k); } }
  constexpr size_t AT_ONCE = 16;   // (no more: what the picture needs now would wait behind them all, 7 s the first time)
  for (; begun < ahead.size() && lateShaders().size() < AT_ONCE; begun++) { const uint64_t key = std::strtoull(ahead[begun].c_str(), nullptr, 16); const auto e = bundle().find(ahead[begun]); if (e == bundle().end() || shaders.count(key)) continue; uint64_t id = 0; if (GpuShader* g = makeShader(std::string(e->second), &id)) { g->key = key; shaders[key] = g; } else { lateShaders()[key] = id; shaders[key] = new GpuShader(); } }
  constexpr double MOST_S = 0.012; const double t0 = eng::wallS(); bool any = false; auto& late = lateShaders(); static double first = 0; static size_t most = 0; if (late.size() > most) most = late.size(); if (!late.empty() && !first) first = t0;
  for (auto it = late.begin(); it != late.end() && eng::wallS() - t0 < MOST_S;) { if (!platformProgramDone(it->second)) { ++it; continue; } const uint64_t key = it->first; it = late.erase(it); asked().erase(key); GpuShader* g = makeShader(std::string(bundle().find(hex(key))->second)); g->key = key; GpuShader* old = shaders[key]; if (old) *old = std::move(*g); any = true;
    if (firstOnly) { const std::string_view s = bundle().find(hex(key))->second; const size_t l = s.rfind("\"lite\": "); if (l != s.npos && l + 60 > s.size()) { const int ms = std::atoi(std::string(s.substr(l + 8, 8)).c_str()); fulls.push_back({key, ms}); if (ms > FULL_MOST_MS) keptLight++; } } }
  if (firstOnly) fullStep(t0, any);
  if (any) shaderGen++; if (late.empty() && first) { std::fprintf(stderr, "engine: up to %d shaders compiled aside in %.1f s\n", (int)most, t0 - first); first = 0; most = 0; }
}
#else
int shadersLate() { return 0; }
#endif
/** development: bake what this run asked for and lacked, then carry on */
#ifdef ENGINE_IOS
static void bakeMissed() {}   // (a phone cannot start a program)
#else
static void bakeMissed() {
  if (missed.empty()) return; static std::unordered_set<std::string> tried; bool fresh = false; std::string keys; for (auto& k : missed) if (tried.insert(k).second) { fresh = true; keys += (keys.empty() ? "" : ",") + k; } missed.clear(); if (!fresh) return;   // (one that will not bake is asked for once, not every frame)
  std::fputs("engine: baking the missing shaders\n", stderr);
  if (std::system(("python3 '" + geo::datafs::root() + "/port/engine/tools/bake_shaders.py' --add " + keys + " 1>&2").c_str()) != 0) std::fputs("engine: the bake reported failures\n", stderr);
  if (loadBundle()) for (auto it = shaders.begin(); it != shaders.end();) { if (!it->second->sh.id) { stats.missingShaders--; it = shaders.erase(it);   /* (the placeholder stays: shaders and materials still point at it) */ } else ++it; }
}
#endif
static GpuShader* canvasShader(const char* file) { static std::map<std::string, GpuShader*> c; GpuShader*& g = c[file]; if (!g || !g->ok) { const std::string t = std::string("#include \"res://engine/") + file + ".gdshader\"\n"; shaderNow = true; g = shaderOf(t, fnv(t)); shaderNow = false; } return g; }

/** development: the shader files as they are on disk now, in the running game */
int reloadShaders() {
#ifdef ENGINE_IOS
  return 0;
#else
  if (std::system(("python3 '" + geo::datafs::root() + "/port/engine/tools/bake_shaders.py' --slang " + platformSlang() + " 1>&2").c_str()) != 0) std::fputs("engine: the bake reported failures\n", stderr);
  if (!loadBundle()) return -1; int n = 0;
  for (auto& q : shaders) { const auto e = bundle().find(hex(q.first)); if (e == bundle().end() || q.second->text == e->second) continue; GpuShader* g = makeShader(std::string(e->second)); if (!g->ok) { sg_destroy_shader(g->sh); delete g; continue; } for (auto& p : q.second->pips) sg_destroy_pipeline(p.second); sg_destroy_shader(q.second->sh); *q.second = std::move(*g); delete g; n++; }
  shaderGen++; return n;
#endif
}

/** the pipeline of a shader for a vertex layout, an instance layout and a target */
struct Target { sg_pixel_format color, depth; int samples; };
static sg_pipeline pipelineOf(GpuShader* g, const Surface* s, int inst, bool mirror, const Target& t) {   // inst: bit 0 colours, bit 1 custom data
  uint64_t k = (uint64_t)inst | (uint64_t)mirror << 2 | (uint64_t)t.color << 3 | (uint64_t)t.depth << 11 | (uint64_t)t.samples << 19; if (s) { uint64_t mask = 0; for (int i = 0; i < Surface::N_ATTR; i++) mask |= (uint64_t)(s->off[i] >= 0) << i; k |= mask << 24 | (uint64_t)s->wide << 40 | (uint64_t)(s->ni == 0) << 41; }
  auto it = g->pips.find(k); if (it != g->pips.end()) return it->second;
  sg_pipeline_desc d{}; d.shader = g->sh; d.color_count = 1; d.colors[0].pixel_format = t.color; d.depth.pixel_format = t.depth; d.sample_count = t.samples; if (g->shadow) { d.cull_mode = SG_CULLMODE_NONE; d.depth.bias = -2; d.depth.bias_slope_scale = -1.6f; } d.face_winding = mirror ? SG_FACEWINDING_CCW : SG_FACEWINDING_CW; d.cull_mode = g->canvas || g->shadow || g->cull == 0 ? SG_CULLMODE_NONE : g->cull == 1 ? SG_CULLMODE_BACK : SG_CULLMODE_FRONT;   // (a mirrored mesh winds the other way: said here, so FRONT_FACING stays true for its outside)
  if (g->canvas) { d.layout.attrs[0].format = SG_VERTEXFORMAT_FLOAT2; }
  else {
    static const sg_vertex_format F[] = {SG_VERTEXFORMAT_FLOAT3, SG_VERTEXFORMAT_SHORT4N, SG_VERTEXFORMAT_UBYTE4N, SG_VERTEXFORMAT_FLOAT2, SG_VERTEXFORMAT_FLOAT2, SG_VERTEXFORMAT_FLOAT4, SG_VERTEXFORMAT_FLOAT4, SG_VERTEXFORMAT_FLOAT4, SG_VERTEXFORMAT_SHORT4N, SG_VERTEXFORMAT_FLOAT4};
    bool def = false; const int istride = 48 + (inst & 1 ? 16 : 0) + (inst & 2 ? 16 : 0);
    for (size_t i = 0; i < g->attrs.size(); i++) {
      auto& a = d.layout.attrs[i]; const int q = g->attrs[i];
      if (q < Surface::N_ATTR) { if (s->off[q] >= 0) { a.buffer_index = 0; a.offset = s->off[q]; a.format = F[q]; } else { def = true; a.buffer_index = 2; a.offset = q == Surface::COL ? 0 : 16; a.format = SG_VERTEXFORMAT_FLOAT4; if (F[q] == SG_VERTEXFORMAT_FLOAT2) a.format = SG_VERTEXFORMAT_FLOAT2; if (F[q] == SG_VERTEXFORMAT_FLOAT3) a.format = SG_VERTEXFORMAT_FLOAT3; } }
      else if (q < 13) { a.buffer_index = 1; a.offset = (q - 10) * 16; a.format = SG_VERTEXFORMAT_FLOAT4; }
      else { const bool have = q == 13 ? inst & 1 : inst & 2; a.format = SG_VERTEXFORMAT_FLOAT4; if (have) { a.buffer_index = 1; a.offset = q == 13 ? 48 : 48 + (inst & 1 ? 16 : 0); } else { def = true; a.buffer_index = 2; a.offset = q == 13 ? 0 : 16; } }
    }
    d.layout.buffers[0].stride = s->stride; d.layout.buffers[1].stride = istride; d.layout.buffers[1].step_func = SG_VERTEXSTEP_PER_INSTANCE; if (def) { d.layout.buffers[2].stride = 32; d.layout.buffers[2].step_func = SG_VERTEXSTEP_PER_INSTANCE; d.layout.buffers[2].step_rate = 1 << 24; }
    d.index_type = s->ni == 0 ? SG_INDEXTYPE_NONE : s->wide ? SG_INDEXTYPE_UINT32 : SG_INDEXTYPE_UINT16;
    d.depth.write_enabled = g->zwrite && g->ztest; d.depth.compare = g->ztest ? SG_COMPAREFUNC_GREATER_EQUAL : SG_COMPAREFUNC_ALWAYS;   // reverse z
    if (g->stencil) { auto& z = d.stencil; z.enabled = true; z.ref = (uint8_t)g->stRef; z.read_mask = 255; z.write_mask = g->stWrite ? 255 : 0; z.front.compare = z.back.compare = g->stCmp; z.front.pass_op = z.back.pass_op = g->stWrite ? SG_STENCILOP_REPLACE : SG_STENCILOP_KEEP; z.front.fail_op = z.back.fail_op = z.front.depth_fail_op = z.back.depth_fail_op = SG_STENCILOP_KEEP; }
  }
  if (g->trans || (g->canvas && g->blend == 0 && t.color == LDR)) { auto& b = d.colors[0].blend; b.enabled = !g->canvas || true; b.src_factor_rgb = g->blend == 2 ? SG_BLENDFACTOR_DST_COLOR : SG_BLENDFACTOR_SRC_ALPHA; b.dst_factor_rgb = g->blend == 0 ? SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA : g->blend == 1 ? SG_BLENDFACTOR_ONE : SG_BLENDFACTOR_ZERO; b.src_factor_alpha = SG_BLENDFACTOR_ZERO; b.dst_factor_alpha = SG_BLENDFACTOR_ONE; }
  if (g->canvas) { auto& b = d.colors[0].blend; b.enabled = t.color != HDR; b.src_factor_rgb = SG_BLENDFACTOR_SRC_ALPHA; b.dst_factor_rgb = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA; b.src_factor_alpha = SG_BLENDFACTOR_ONE; b.dst_factor_alpha = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA; }
  const double pipeAt = ms(); const sg_pipeline p = sg_make_pipeline(&d); slow.pipe += ms() - pipeAt; slow.pipes++; if (sg_query_pipeline_state(p) != SG_RESOURCESTATE_VALID) std::fprintf(stderr, "engine: a pipeline of shader %d failed\n", g->id); return g->pips[k] = p;
}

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
    Draw w; w.mask = cast; w.s = &s; w.m = g; w.sh = g->sh; w.first = 0; w.count = (uint32_t)s.ni; w.inst = ib; w.off = ioff; w.n = icount; w.skel = skin ? sk : nullptr; w.dist = cd; w.ring = !g->sh->trans && !dbg[6] ? (int)(RING * std::log2(1 + d)) : 0; w.xf = x; w.single = !mm; w.pip = pipelineOf(g->sh, &s, iflags, mirror, sceneT); w.cpip = cast > 1 ? pipelineOf(g->cast->sh, &s, iflags, mirror, {SG_PIXELFORMAT_NONE, SG_PIXELFORMAT_DEPTH, 1}) : sg_pipeline{};
    size_t level = 0; static const bool noLod = std::getenv("ENGINE_NOLOD"); if (!noLod) for (auto& l : s.lods) { if (l.error * scale * lodK > lodPx * d * n->lodBias) break; w.first = l.first; w.count = l.count; level++; }
    const uint64_t pr = (uint64_t)(mat->priority + 128) & 255;   // opaque: priority, shader, material; see-through after, by priority then far to near
    auto put = [&] { w.key = (w.sh->trans ? 1ull << 63 : 0) | pr << 54 | (w.sh->trans ? (uint64_t)(0xFFFFFFFFu - (uint32_t)std::min(4e9f, cd * 1000)) << 20 : (uint64_t)(w.sh->id & 1023) << 44 | (uint64_t)(w.m->id & 0xFFFFF) << 24 | ((uint64_t)(uintptr_t)w.s >> 4 & 0xFFFFFF)); draws.push_back(w); };
    MaterialGpu* const pl = g->plain; const uint32_t whole = pl && pl->sh->ok && (!g->cast || pl->cast->sh->ok) && level < s.plain.size() ? s.plain[level] : 0; w.holes = !g->sh->trans && (whole > 0 || !g->sh->cuts.empty());
    if (whole) { Draw q = w; const uint32_t n0 = w.count; w.count = whole; w.holes = false; w.m = pl; w.sh = pl->sh; w.pip = pipelineOf(pl->sh, &s, iflags, mirror, sceneT); w.cpip = cast > 1 ? pipelineOf(pl->cast->sh, &s, iflags, mirror, {SG_PIXELFORMAT_NONE, SG_PIXELFORMAT_DEPTH, 1}) : sg_pipeline{}; put(); if (whole == n0) continue; w = q; w.first += whole; w.count = n0 - whole; }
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

#include "trace.inl"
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
// Letting buffers and pictures go: one that the card still reads makes the Linux driver wait for the whole picture (35 to 90 ms), however few they are. So they rest DRAIN_AGE pictures first, then go in slices; where the driver waits all the same, DRAIN_ONCE_MS go in that one wait and the next is DRAIN_REST pictures away.
TUNE(double, DRAIN_MS, 4); TUNE(double, DRAIN_LEAN_MS, 3); TUNE(int, DRAIN_AGE, 8); TUNE(int, DRAIN_REST, 90); TUNE(double, DRAIN_WAIT_MS, 2); TUNE(double, DRAIN_ONCE_MS, 20);
static void drain() {
  struct Gone { int64_t at; sg_buffer b; sg_image i; sg_view v; }; static std::deque<Gone> q; static int64_t rest = 0; const int64_t now = (int64_t)frameNo;
  std::vector<sg_buffer> b; std::vector<std::pair<sg_image, sg_view>> t; std::vector<MaterialGpu*> m; std::vector<GpuInstances*> in; { std::lock_guard<std::mutex> g(dropMu); b.swap(dropBuf); t.swap(dropTex); m.swap(dropMat); in.swap(dropInst); }
  for (auto* x : m) delete x; for (auto* x : in) { if (x->buf.id) { q.push_back({now, x->buf, {}, {}}); stats.bufBytes -= x->bytes; instBytes -= x->bytes; } delete x; } for (auto& x : b) if (x.id) q.push_back({now, x, {}, {}}); for (auto& x : t) q.push_back({now, {}, x.first, x.second});
  const bool tight = geo::memcap::level >= 3; if (now < rest && !tight) return; const double t0 = ms(), most = geo::memcap::lean ? DRAIN_LEAN_MS : DRAIN_MS; bool waited = false;
  while (!q.empty() && (tight || now - q.front().at >= DRAIN_AGE)) { const Gone g = q.front(); q.pop_front(); const double g0 = ms(); if (g.b.id) sg_destroy_buffer(g.b); else { sg_destroy_view(g.v); sg_destroy_image(g.i); } const double g1 = ms(); if (g1 - g0 > DRAIN_WAIT_MS) { waited = true; rest = now + DRAIN_REST; } if (!tight && g1 - t0 > (waited ? DRAIN_ONCE_MS : most)) break; }
}

// ENGINE_COLLECT=1 (native, with --headless --pack-sweep): writes every shader the scene holds, drawn or not, to shaders/variants, for the web's bundle, which cannot bake what it lacks
static void collect(Node* n) {
  static std::unordered_map<uint64_t, bool> seen; auto put = [](const std::string& t) { const uint64_t k = fnv(t); if (!seen.emplace(k, true).second) return; const std::string f = geo::datafs::root() + "/port/engine/shaders/variants/" + hex(k) + ".gdshader"; if (std::ifstream(f)) return; std::ofstream(f, std::ios::binary) << t; std::fprintf(stderr, "engine: collected %s\n", hex(k).c_str()); };
  if (n->kind == Node::MESH || n->kind == Node::MULTIMESH) {
    auto* g = static_cast<GeometryInstance3D*>(n); Mesh* mesh = n->kind == Node::MESH ? static_cast<MeshInstance3D*>(n)->mesh.ptr() : static_cast<MultiMeshInstance3D*>(n)->mm.is_valid() ? static_cast<MultiMeshInstance3D*>(n)->mm->mesh.ptr() : nullptr;
    if (mesh) for (size_t i = 0; i < mesh->surfaces.size(); i++) {
      Surface& q = mesh->surfaces[i]; Material* m = g->over.ptr(); if (!m && n->kind == Node::MESH) { auto& so = static_cast<MeshInstance3D*>(n)->surfOver; if (i < so.size()) m = so[i].ptr(); } if (!m) m = q.mat.ptr(); if (!m || m->shader.is_null()) continue;
      put(m->shader->code); if (q.off[Surface::BONES] >= 0) put("#define ENGINE_SKIN\n" + m->shader->code);
    }
  } else if (n->kind == Node::CANVAS) { auto* c = static_cast<CanvasItem*>(n); if (c->mat.is_valid() && c->mat->shader.is_valid()) put(c->mat->shader->code); }
  for (Node* k : n->kids) collect(k);
}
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

static void slog(const char* tag, uint32_t level, uint32_t item, const char* msg, uint32_t line, const char* file, void* ud) { if (level <= 2) { static int n = 0; stats.gpuErrors++; if (n++ > 40) return; } slog_func(tag, level, item, msg, line, file, ud); }
bool renderInit(const std::string& b, bool hl) {
  headless = hl; if (hl) { gAstc = true; return true; }
  sg_desc d{}; d.environment = platformEnvironment(); d.logger.func = slog; d.buffer_pool_size = 1 << 15; d.image_pool_size = 1 << 13; d.view_pool_size = 1 << 14; d.shader_pool_size = 512; d.pipeline_pool_size = 2048; d.sampler_pool_size = 64; d.uniform_buffer_size = (int)UNIFORM_BYTES; sg_setup(&d); up = true;
  gAstc = sg_query_pixelformat(SG_PIXELFORMAT_ASTC_4x4_RGBA).sample; gBc = sg_query_pixelformat(SG_PIXELFORMAT_BC1_RGBA).sample; platformReady();
  bundlePath = !b.empty() ? b : geo::datafs::root() + "/port/build/shaders/" + platformSlang() + ".json";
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
