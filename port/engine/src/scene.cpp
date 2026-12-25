// engine/scene.cpp — objects, the node tree, meshes and multimeshes, singletons, worker tasks. No GPU here.
#include <pthread.h>
#include <sys/stat.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <fstream>
#include <shared_mutex>
#include <sstream>
#include <typeinfo>
#include <unordered_set>
#include "datafs.hpp"
#include "engine/gd.hpp"
#include "meshoptimizer.h"
#include "render.hpp"
#include "../../geo/stage_ms.hpp"

namespace godot {
// ---- names and objects (leaked on purpose: glue statics outlive main) -----------------------------------------------------------
const std::string* StringName::intern(const char* c) {
  static std::shared_mutex& mu = *new std::shared_mutex; static auto& set = *new std::unordered_set<std::string>;
  std::string s(c);
  { std::shared_lock<std::shared_mutex> l(mu); auto it = set.find(s); if (it != set.end()) return &*it; }
  std::unique_lock<std::shared_mutex> l(mu); return &*set.insert(std::move(s)).first;
}
static std::mutex& objMu() { static std::mutex& m = *new std::mutex; return m; }
static std::unordered_map<uint64_t, Object*>& objs() { static auto& m = *new std::unordered_map<uint64_t, Object*>; return m; }
static std::atomic<uint64_t> nextId{1};
Object::Object() : oid(nextId++) { std::lock_guard<std::mutex> g(objMu()); objs()[oid] = this; }
Object::~Object() { std::lock_guard<std::mutex> g(objMu()); objs().erase(oid); }
Object* ObjectDB::get_instance(uint64_t id) { std::lock_guard<std::mutex> g(objMu()); auto it = objs().find(id); return it == objs().end() ? nullptr : it->second; }
size_t ObjectDB::count() { std::lock_guard<std::mutex> g(objMu()); return objs().size(); }
std::map<std::pair<std::string, std::string>, ClassDB::Fn>& ClassDB::table() { static auto& t = *new std::map<std::pair<std::string, std::string>, Fn>; return t; }
std::string& ClassDB::cur() { static std::string& s = *new std::string; return s; }
Ref<Resource> Resource::duplicate(bool) const { std::fprintf(stderr, "engine: duplicate() of an unsupported resource\n"); return Ref<Resource>(); }

String Variant::str() const {
  char b[96];
  switch (type) {
    case NIL: return "<null>";
    case BOOL: return this->b ? "true" : "false";
    case INT: return String::num_int64(i);
    case FLOAT: { String s = String::num(f); if (s.s.find_first_of(".en") == std::string::npos) s.s += ".0"; return s; }
    case STRING: return *(const String*)box.get();
    case VECTOR2: std::snprintf(b, sizeof b, "(%g, %g)", v[0], v[1]); return b;
    case VECTOR3: std::snprintf(b, sizeof b, "(%g, %g, %g)", v[0], v[1], v[2]); return b;
    case VECTOR4: case COLOR: std::snprintf(b, sizeof b, "(%g, %g, %g, %g)", v[0], v[1], v[2], v[3]); return b;
    default: return "<object>";
  }
}

// ---- materials -------------------------------------------------------------------------------------------------------------------
void Shader::set_code(const String& c) { code = c.s; uint64_t h = 1469598103934665603ull; for (unsigned char ch : code) { h ^= ch; h *= 1099511628211ull; } key = h; gpu = nullptr; }
Material::~Material() { eng::freeMaterial(gpu); }
void Material::setParam(const StringName& n, const Variant& v) {
  ParamValue p;
  switch (v.type) {
    case Variant::BOOL: case Variant::INT: case Variant::FLOAT: p.n = 1; p.v[0] = (float)v.num(); break;
    case Variant::VECTOR2: p.n = 2; std::memcpy(p.v, v.v, 16); break;
    case Variant::VECTOR3: p.n = 3; std::memcpy(p.v, v.v, 16); break;
    case Variant::VECTOR4: case Variant::COLOR: p.n = 4; std::memcpy(p.v, v.v, 16); break;
    case Variant::OBJECT: p.n = 0; p.tex = v.ref<Texture2D>(); break;
    case Variant::PACKED_FLOAT32_ARRAY: { auto& a = *(const PackedFloat32Array*)v.box.get(); p.n = 1; p.arr = std::make_shared<std::vector<float>>(a.begin(), a.end()); break; }
#define PACKED(T, N) { auto& a = *(const T*)v.box.get(); p.n = N; p.arr = std::make_shared<std::vector<float>>(); for (auto& e : a) for (int k = 0; k < N; k++) p.arr->push_back(e[k]); break; }
    case Variant::PACKED_VECTOR2_ARRAY: PACKED(PackedVector2Array, 2)
    case Variant::PACKED_VECTOR3_ARRAY: PACKED(PackedVector3Array, 3)
    case Variant::PACKED_VECTOR4_ARRAY: PACKED(PackedVector4Array, 4)
    case Variant::PACKED_COLOR_ARRAY: PACKED(PackedColorArray, 4)
#undef PACKED
    default: break;
  }
  for (auto& e : params) if (e.first == n.p) {
    ParamValue& q = e.second;
    if (q.n == p.n && !q.arr && !p.arr && q.tex == p.tex && std::memcmp(q.v, p.v, 16) == 0) return;   // (unchanged: most per-frame sets)
    q = p; version++; return;
  }
  params.push_back({n.p, p}); version++;
}
/** StandardMaterial3D on engine/shaders/standard.gdshader: one text per variant, so the bundle holds each once */
void BaseMaterial3D::build() {
  std::string code = "shader_type spatial;\nrender_mode " + std::string(cull == CULL_DISABLED ? "cull_disabled" : cull == CULL_FRONT ? "cull_front" : "cull_back") + (shading == SHADING_MODE_UNSHADED ? ", unshaded" : "") + (transp == TRANSPARENCY_ALPHA ? ", blend_mix, depth_draw_never" : "") + ";\n";
  if (vcol) code += srgbVcol ? "#define VCOL 2\n" : "#define VCOL 1\n";
  if (tex[TEXTURE_ALBEDO].is_valid()) code += "#define TEX 1\n";
  if (transp == TRANSPARENCY_ALPHA_SCISSOR) code += "#define SCISSOR 1\n";
  if (transp == TRANSPARENCY_ALPHA) code += "#define BLEND 1\n";
  code += "#include \"res://engine/standard.gdshaderinc\"\n";
  static std::mutex& mu = *new std::mutex; static auto& cache = *new std::map<std::string, Ref<Shader>>;
  { std::lock_guard<std::mutex> g(mu); Ref<Shader>& s = cache[code]; if (s.is_null()) { s.instantiate(); s->set_code(code); } if (!(shader == s)) { shader = s; version++; } }
  const Color l = albedo.srgb_to_linear();
  setParam("albedo", Color(l.r, l.g, l.b, albedo.a)); setParam("rough", rough); setParam("metal", metal); setParam("spec", spec); setParam("scissor", scissor);
  if (tex[TEXTURE_ALBEDO].is_valid()) setParam("tex", tex[TEXTURE_ALBEDO]);
}

// ---- meshes ----------------------------------------------------------------------------------------------------------------------
static inline int16_t sn16(float v) { return (int16_t)std::lround(std::max(-1.0f, std::min(1.0f, v)) * 32767.0f); }
static inline uint8_t un8(float v) { return (uint8_t)std::lround(std::max(0.0f, std::min(1.0f, v)) * 255.0f); }
void Surface::park() {
  if (gpu || vbSize || !nv || stride % 4 || stride > 256 || vb.size() != (size_t)nv * stride || vb.size() < 4096) return; std::vector<uint8_t> a(meshopt_encodeVertexBufferBound((size_t)nv, (size_t)stride)); a.resize(meshopt_encodeVertexBuffer(a.data(), a.size(), vb.data(), (size_t)nv, (size_t)stride)); if (a.empty()) return;
  const size_t w = wide ? 4 : 2, n = ib.size() / w; std::vector<uint32_t> ix(n); for (size_t i = 0; i < n; i++) ix[i] = wide ? ((const uint32_t*)ib.data())[i] : ((const uint16_t*)ib.data())[i];
  std::vector<uint8_t> b(meshopt_encodeIndexSequenceBound(n, (size_t)nv)); b.resize(meshopt_encodeIndexSequence(b.data(), b.size(), ix.data(), n)); if (n && b.empty()) return;
  vbSize = vb.size(); ibSize = ib.size(); vb.assign(a.begin(), a.end()); ib.assign(b.begin(), b.end()); vb.shrink_to_fit(); ib.shrink_to_fit();
}
void Surface::unpark() {
  if (!vbSize) return; std::vector<uint8_t> a(vbSize), b(ibSize); const size_t n = ibSize / (wide ? 4 : 2); if (meshopt_decodeVertexBuffer(a.data(), (size_t)nv, (size_t)stride, vb.data(), vb.size()) || (n && meshopt_decodeIndexSequence(b.data(), n, wide ? 4 : 2, ib.data(), ib.size()))) std::fprintf(stderr, "engine: a parked mesh did not unpack\n");
  vb.swap(a); ib.swap(b); vbSize = ibSize = 0;
}
void Mesh::addSurface(const Array& arr, const std::vector<std::pair<float, PackedInt32Array>>* lods) {
  Surface s; for (auto& o : s.off) o = -1;
  const auto* P = arr[ARRAY_VERTEX].as<PackedVector3Array>(Variant::PACKED_VECTOR3_ARRAY); if (!P || P->is_empty()) { surfaces.push_back(std::move(s)); return; }
  const auto* N = arr[ARRAY_NORMAL].as<PackedVector3Array>(Variant::PACKED_VECTOR3_ARRAY);
  const auto* C = arr[ARRAY_COLOR].as<PackedColorArray>(Variant::PACKED_COLOR_ARRAY);
  const auto* U = arr[ARRAY_TEX_UV].as<PackedVector2Array>(Variant::PACKED_VECTOR2_ARRAY);
  const auto* U2 = arr[ARRAY_TEX_UV2].as<PackedVector2Array>(Variant::PACKED_VECTOR2_ARRAY);
  const PackedFloat32Array* K[3]; for (int i = 0; i < 3; i++) K[i] = arr[ARRAY_CUSTOM0 + i].as<PackedFloat32Array>(Variant::PACKED_FLOAT32_ARRAY);
  const auto* B = arr[ARRAY_BONES].as<PackedInt32Array>(Variant::PACKED_INT32_ARRAY); const auto* W = arr[ARRAY_WEIGHTS].as<PackedFloat32Array>(Variant::PACKED_FLOAT32_ARRAY);
  const auto* I = arr[ARRAY_INDEX].as<PackedInt32Array>(Variant::PACKED_INT32_ARRAY);
  const int64_t n = P->size(); s.nv = n;
  auto put = [&](Surface::Attr a, int bytes) { s.off[a] = (int16_t)s.stride; s.stride += bytes; };
  put(Surface::POS, 12); if (N && N->size() == n) put(Surface::NRM, 8); if (C && C->size() == n) put(Surface::COL, 4); if (U && U->size() == n) put(Surface::UV, 8); if (U2 && U2->size() == n) put(Surface::UV2, 8);
  for (int i = 0; i < 3; i++) if (K[i] && K[i]->size() == n * 4) put((Surface::Attr)(Surface::CUS0 + i), 16);
  if (B && W && B->size() == n * 4 && W->size() == n * 4) { put(Surface::BONES, 8); put(Surface::WEIGHTS, 16); }
  s.vb.resize((size_t)(n * s.stride)); uint8_t* d = s.vb.data(); const auto& o = s.off;
  Vector3 lo = (*P)[0], hi = lo;
  for (int64_t i = 0; i < n; i++, d += s.stride) {
    const Vector3& p = (*P)[i]; lo = lo.min(p); hi = hi.max(p); std::memcpy(d, &p, 12);
    if (o[Surface::NRM] >= 0) { const Vector3 v = (*N)[i].normalized(); const int16_t q[4] = {sn16(v.x), sn16(v.y), sn16(v.z), 0}; std::memcpy(d + o[Surface::NRM], q, 8); }
    if (o[Surface::COL] >= 0) { const Color& c = (*C)[i]; uint8_t* q = d + o[Surface::COL]; q[0] = un8(c.r); q[1] = un8(c.g); q[2] = un8(c.b); q[3] = un8(c.a); }
    if (o[Surface::UV] >= 0) std::memcpy(d + o[Surface::UV], &(*U)[i], 8);
    if (o[Surface::UV2] >= 0) std::memcpy(d + o[Surface::UV2], &(*U2)[i], 8);
    for (int k = 0; k < 3; k++) if (o[Surface::CUS0 + k] >= 0) std::memcpy(d + o[Surface::CUS0 + k], K[k]->ptr() + i * 4, 16);
    if (o[Surface::BONES] >= 0) { int16_t q[4]; for (int k = 0; k < 4; k++) q[k] = (int16_t)(*B)[i * 4 + k]; std::memcpy(d + o[Surface::BONES], q, 8); std::memcpy(d + o[Surface::WEIGHTS], W->ptr() + i * 4, 16); }
  }
  s.box = AABB(lo, hi - lo); s.wide = n > 65535;
  auto add = [&](const int32_t* ix, int64_t c) { const size_t at = s.ib.size(); if (s.wide) { s.ib.resize(at + (size_t)c * 4); std::memcpy(s.ib.data() + at, ix, (size_t)c * 4); } else { s.ib.resize(at + (size_t)c * 2); uint16_t* q = (uint16_t*)(s.ib.data() + at); for (int64_t k = 0; k < c; k++) q[k] = (uint16_t)ix[k]; } };
  if (I && !I->is_empty()) { s.ni = I->size(); add(I->ptr(), s.ni); }
  else { std::vector<int32_t> seq((size_t)n); for (int64_t i = 0; i < n; i++) seq[(size_t)i] = (int32_t)i; s.ni = n; add(seq.data(), n); }
  uint32_t first = (uint32_t)s.ni;
  if (lods) for (auto& l : *lods) { s.lods.push_back({l.first, first, (uint32_t)l.second.size()}); add(l.second.ptr(), l.second.size()); first += (uint32_t)l.second.size(); }
  surfaces.push_back(std::move(s));
}
/** How far a coarser index list strays from the first, m: 1, 2, 4 or 8, the smallest at which hardly any of either surface lies away from the other; 99: none. The simplifier's own error is
 *  an average: a tower that lost its bars, or one triangle over half a glass dome, cost it next to nothing (Eiffel Tower, Grand Palais). Asked for the landmarks only (generate_lods with a negative angle) */
static float strays(const Vector3* p, const unsigned* a, size_t na, const unsigned* b, size_t nb, float from) {
  constexpr float SHARE = 0.004f; constexpr size_t MOST = 600000;   // of the samples may lie apart; samples of one surface: past that only a coarser look is taken
  auto cells = [&](const unsigned* ix, size_t n, float c, std::vector<uint64_t>& o) {
    o.clear(); for (size_t t = 0; t + 2 < n; t += 3) { Vector3 A = p[ix[t]], B = p[ix[t + 1]], C = p[ix[t + 2]]; const float ab = (B - A).length(), bc = (C - B).length(), ca = (A - C).length();
      if (ab <= bc && ab <= ca) { const Vector3 q = C; C = B; B = q; } else if (bc <= ab && bc <= ca) { const Vector3 q = A; A = B; B = q; }   // A to C: the shortest side, so that a long thin one costs its length, not its length squared
      const Vector3 U = B - A, V = C - A; const int ni = std::max(1, (int)std::ceil(std::min(U.length() / c, 2000.f))), nj = std::max(1, (int)std::ceil(std::min(V.length() / c, 2000.f)));
      for (int i = 0; i <= ni; i++) { const float u = (float)i / ni; const int m = (int)std::ceil((1 - u) * nj); for (int k = 0; k <= m; k++) { const Vector3 q = A + U * u + V * (m ? (1 - u) * k / m : 0.f); const auto f = [&](float v) { return (uint64_t)((int64_t)std::floor(v / c) + (1 << 20)) & 0x1fffff; }; const uint64_t key = f(q.x) << 42 | f(q.y) << 21 | f(q.z); if (o.empty() || o.back() != key) o.push_back(key); } if (o.size() > MOST) return false; } }
    std::sort(o.begin(), o.end()); o.erase(std::unique(o.begin(), o.end()), o.end()); return true; };
  auto apart = [](const std::vector<uint64_t>& x, const std::vector<uint64_t>& y) { size_t n = 0; const size_t most = (size_t)(SHARE * (float)x.size()); for (uint64_t v : x) { bool near = std::binary_search(y.begin(), y.end(), v); for (int i = -1; i <= 1 && !near; i++) for (int j = -1; j <= 1 && !near; j++) { const uint64_t w = v + ((uint64_t)(int64_t)i << 42) + ((uint64_t)(int64_t)j << 21); auto it = std::lower_bound(y.begin(), y.end(), w - 1); near = it != y.end() && *it <= w + 1; } if (!near && ++n > most) return true; } return false; };
  std::vector<uint64_t> x, y; for (float c = std::max(1.f, from); c <= 8; c *= 2) { if (!cells(a, na, c, x) || !cells(b, nb, c, y)) continue; if (!apart(x, y) && !apart(y, x)) return c; } return 99;
}
/** by how many metres a coarser list is lower or narrower than the first: a mast or a finial is too small a share of the surface for strays(), yet it is the building's height */
static float shrunk(const Vector3* p, const unsigned* a, size_t na, const unsigned* b, size_t nb) {
  auto box = [&](const unsigned* ix, size_t n) { AABB o; if (n) o.position = p[ix[0]]; for (size_t i = 1; i < n; i++) o.expand_to(p[ix[i]]); return o; }; const AABB A = box(a, na), B = box(b, nb); const Vector3 lo = B.position - A.position, hi = (A.position + A.size) - (B.position + B.size);
  return std::max({lo.x, lo.y, lo.z, hi.x, hi.y, hi.z, 0.f});
}
/** Coarser index lists over the same vertices, each about half of the last (meshoptimizer, normals as attributes): Godot's ImporterMesh::generate_lods by result, not by text */
void ImporterMesh::generate_lods(float careful, float, const Array&) {
  const auto* P = arr[Mesh::ARRAY_VERTEX].as<PackedVector3Array>(Variant::PACKED_VECTOR3_ARRAY); const auto* N = arr[Mesh::ARRAY_NORMAL].as<PackedVector3Array>(Variant::PACKED_VECTOR3_ARRAY); const auto* I = arr[Mesh::ARRAY_INDEX].as<PackedInt32Array>(Variant::PACKED_INT32_ARRAY);
  if (!P || !I || I->size() < 60) return;
  const size_t nv = (size_t)P->size(), ni = (size_t)I->size();
  std::vector<unsigned> src((const unsigned*)I->ptr(), (const unsigned*)I->ptr() + ni), out(ni);
  // Each list is made from the last (half the work of starting over). Every attribute counts, not the place alone: a flat wall of window cells has no error of
  // place at all when merged, and its windows smeared at ten metres. Attribute seams may collapse, at the price of the jump: METRES of error for one unit of each.
  constexpr float STEP = 0.5f, MAX_ERR_M = 6, NORMAL_M = 100, NORMAL_FAR_M = 1.5f, UV_M = 1, COLOUR_M = 4, KIND_M = 200; constexpr size_t MIN_INDEX = 36; constexpr unsigned OPT = meshopt_SimplifyPermissive | meshopt_SimplifySparse;
  const float scale = meshopt_simplifyScale((const float*)P->ptr(), nv, 12); std::vector<float> w, at; size_t na = 0;
  { struct A { const float* p; int n; float m[4]; }; std::vector<A> as; if (N && N->size() == (int64_t)nv) as.push_back({(const float*)N->ptr(), 3, {NORMAL_M, NORMAL_M, NORMAL_M}});
    for (int k : {(int)Mesh::ARRAY_TEX_UV, (int)Mesh::ARRAY_TEX_UV2}) if (const auto* U = arr[k].as<PackedVector2Array>(Variant::PACKED_VECTOR2_ARRAY); U && U->size() == (int64_t)nv) as.push_back({(const float*)U->ptr(), 2, {UV_M, UV_M}});
    if (const auto* C = arr[Mesh::ARRAY_CUSTOM0].as<PackedFloat32Array>(Variant::PACKED_FLOAT32_ARRAY); C && C->size() == (int64_t)nv * 4) as.push_back({C->ptr(), 4, {COLOUR_M, COLOUR_M, COLOUR_M, KIND_M}});   // (alpha is the surface's kind)
    if (const auto* C = arr[Mesh::ARRAY_COLOR].as<PackedColorArray>(Variant::PACKED_COLOR_ARRAY); C && C->size() == (int64_t)nv) as.push_back({(const float*)C->ptr(), 4, {COLOUR_M, COLOUR_M, COLOUR_M, COLOUR_M}});
    for (auto& a : as) for (int k = 0; k < a.n; k++) w.push_back(a.m[k] / scale); na = w.size(); at.resize(nv * na); size_t o = 0; for (auto& a : as) { for (size_t v = 0; v < nv; v++) for (int k = 0; k < a.n; k++) at[v * na + o + (size_t)k] = a.p[v * (size_t)a.n + (size_t)k]; o += (size_t)a.n; } }
  // A window's edge is where the wall's and the glass's vertices share a place and differ in kind: it may shorten along itself, not wander over the wall (Protect). So with sharp corners (below; ENGINE_LODSOFT lets them go, to compare).
  std::vector<unsigned char> lock(nv, 0);
  if (const auto* C = arr[Mesh::ARRAY_CUSTOM0].as<PackedFloat32Array>(Variant::PACKED_FLOAT32_ARRAY); C && C->size() == (int64_t)nv * 4) {
    constexpr float SHARP_COS = 0.7f, KIND_STEP = 0.004f, COLOUR_STEP = 0.12f;
    std::unordered_map<uint64_t, unsigned> at0; at0.reserve(nv * 2); const float* c = C->ptr(); const Vector3* p = P->ptr(); std::vector<unsigned> rep(nv);
    for (size_t v = 0; v < nv; v++) { uint32_t b[3]; std::memcpy(b, &p[v], 12); uint64_t h = b[0] * 0x9E3779B97F4A7C15ull; h = (h ^ b[1]) * 0xBF58476D1CE4E5B9ull; h = (h ^ (h >> 29) ^ b[2]) * 0x94D049BB133111EBull; rep[v] = at0.emplace(h ^ (h >> 31), (unsigned)v).first->second; }
    std::vector<unsigned char> split(nv, 0); for (size_t v = 0; v < nv; v++) { const float *a = c + v * 4, *b = c + (size_t)rep[v] * 4; if (std::fabs(a[3] - b[3]) > KIND_STEP || std::fabs(a[0] - b[0]) + std::fabs(a[1] - b[1]) + std::fabs(a[2] - b[2]) > COLOUR_STEP) split[rep[v]] = 1; }
    // A window's reveal: moving its corner along the flat wall costs only the reveal's small share of the averaged error, and the wall smeared at two hundred metres. Sharp corners stay on their edges too.
    static const bool sharp = std::getenv("ENGINE_LODSOFT") == nullptr; if (sharp && N && N->size() == (int64_t)nv) for (size_t v = 0; v < nv; v++) if ((*N)[(int64_t)v].dot((*N)[rep[v]]) < SHARP_COS) split[rep[v]] = 1;
    for (size_t v = 0; v < nv; v++) if (split[rep[v]]) lock[v] = meshopt_SimplifyVertex_Protect;
  }
  size_t cur = ni; float err = 0; bool loose = false; unsigned opt = OPT;
  while (true) {
    const size_t target = std::max<size_t>((size_t)(cur * STEP) / 3 * 3, MIN_INDEX); if (target >= cur) break;
    float e = 0; const size_t got = na
      ? meshopt_simplifyWithAttributes(out.data(), src.data(), cur, (const float*)P->ptr(), nv, 12, at.data(), na * 4, w.data(), na, lock.data(), target, MAX_ERR_M / scale, opt, &e)
      : meshopt_simplify(out.data(), src.data(), cur, (const float*)P->ptr(), nv, 12, target, MAX_ERR_M / scale, opt, &e);
    if (got == 0 || got > cur * 0.8) {   // stuck: once more with every corner free to go and normals worth little, for afar (what it costs in shape and colour still counts as error)
      if (loose || !na) break; loose = true; std::fill(lock.begin(), lock.end(), (unsigned char)0); if (N && N->size() == (int64_t)nv) for (int k = 0; k < 3; k++) w[(size_t)k] = NORMAL_FAR_M / scale; opt |= meshopt_SimplifyPrune; continue;
    }
    err += e * scale; if (careful < 0) { const float far = strays(P->ptr(), (const unsigned*)I->ptr(), ni, out.data(), got, err); if (far > 50) break; err = std::max({err, far > 1 ? far : 0.f, shrunk(P->ptr(), (const unsigned*)I->ptr(), ni, out.data(), got)}); }
    PackedInt32Array q; q.resize((int64_t)got); std::memcpy(q.ptrw(), out.data(), got * 4); lods.push_back({err, q}); std::copy(out.begin(), out.begin() + (long)got, src.begin()); cur = got;
  }
}
static void boxSurface(Mesh& m, const std::vector<Vector3>& p, const std::vector<Vector3>& nn, const std::vector<Vector2>& uv, const std::vector<int32_t>& ix) {
  PackedVector3Array P, N; PackedVector2Array U; PackedInt32Array I; for (auto& v : p) P.push_back(v); for (auto& v : nn) N.push_back(v); for (auto& v : uv) U.push_back(v); for (int32_t i : ix) I.push_back(i);
  Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_INDEX] = I; m.surfaces.clear(); m.addSurface(a);
}
void BoxMesh::gen() {   // clockwise front faces, as Godot's
  std::vector<Vector3> p, n; std::vector<Vector2> u; std::vector<int32_t> ix; const Vector3 h = size * 0.5f;
  for (int ax = 0; ax < 3; ax++) for (int sg = -1; sg <= 1; sg += 2) {
    Vector3 nn; nn[ax] = (float)sg; Vector3 a, b; a[(ax + 1) % 3] = 1; b[(ax + 2) % 3] = 1; const int32_t o = (int32_t)p.size();
    for (int k = 0; k < 4; k++) { const float s = k & 1 ? 1.f : -1.f, t = k & 2 ? 1.f : -1.f; p.push_back((nn + a * s + b * t) * h); n.push_back(nn); u.push_back({(s + 1) / 2, (t + 1) / 2}); }
    if (sg > 0) for (int32_t i : {0, 2, 1, 1, 2, 3}) ix.push_back(o + i); else for (int32_t i : {0, 1, 2, 1, 3, 2}) ix.push_back(o + i);
  }
  boxSurface(*this, p, n, u, ix); surfaces[0].mat = mat_;
}
void CapsuleMesh::gen() {
  constexpr int R = 8, S = 24; std::vector<Vector3> p, n; std::vector<Vector2> u; std::vector<int32_t> ix; const float mid = std::max(0.0f, height * 0.5f - radius);
  for (int j = 0; j <= 2 * R + 1; j++) { const bool top = j <= R; const float a = (float)M_PI * (top ? j : j - 1) / (2 * R), y = std::cos(a), r = std::sin(a);
    for (int i = 0; i <= S; i++) { const float b = 2 * (float)M_PI * i / S; const Vector3 nn(r * std::sin(b), y, r * std::cos(b)); n.push_back(nn); p.push_back(nn * radius + Vector3(0, top ? mid : -mid, 0)); u.push_back({(float)i / S, (float)j / (2 * R + 1)}); } }
  for (int j = 0; j < 2 * R + 1; j++) for (int i = 0; i < S; i++) { const int32_t a = j * (S + 1) + i, b = a + S + 1; for (int32_t k : {a, a + 1, b, a + 1, b + 1, b}) ix.push_back(k); }
  boxSurface(*this, p, n, u, ix); surfaces[0].mat = mat_;
}

void MultiMesh::set_instance_transform(int i, const Transform3D& t) { float* d = buf.ptrw() + (int64_t)i * stride(); for (int r = 0; r < 3; r++) { for (int c = 0; c < 3; c++) d[r * 4 + c] = t.basis.rows[r][c]; d[r * 4 + 3] = t.origin[r]; } dirty = boxDirty = true; }
Transform3D MultiMesh::get_instance_transform(int i) const { const float* d = buf.ptr() + (int64_t)i * stride(); Transform3D t; for (int r = 0; r < 3; r++) { for (int c = 0; c < 3; c++) t.basis.rows[r][c] = d[r * 4 + c]; t.origin[r] = d[r * 4 + 3]; } return t; }
void MultiMesh::set_instance_color(int i, const Color& c) { if (colors) { std::memcpy(buf.ptrw() + (int64_t)i * stride() + 12, &c, 16); dirty = true; } }
void MultiMesh::set_instance_custom_data(int i, const Color& c) { if (custom) { std::memcpy(buf.ptrw() + (int64_t)i * stride() + 12 + (colors ? 4 : 0), &c, 16); dirty = true; } }
MultiMesh::~MultiMesh() { eng::freeInstances(gpu); }
const AABB& MultiMesh::bounds() {
  if (hasBox) return customBox;
  if (boxDirty) { boxDirty = false; box = AABB(); const int n = shown(); if (mesh.is_valid() && n) { const AABB m = mesh->get_aabb(); for (int i = 0; i < n; i++) { const AABB b = get_instance_transform(i).xform(m); box = i ? box.merge(b) : b; } } }
  return box;
}

// ---- nodes -----------------------------------------------------------------------------------------------------------------------
Node::~Node() {
  if (parent) parent->remove_child(this);
  while (!kids.empty()) { Node* k = kids.back(); kids.pop_back(); k->parent = nullptr; delete k; }
  if (!groups.empty()) { SceneTree* t = SceneTree::get(); for (auto& g : groups) { auto& v = t->groups[g]; v.erase(std::remove(v.begin(), v.end(), this), v.end()); } }
  if (dying) { auto& d = SceneTree::get()->dead; d.erase(std::remove(d.begin(), d.end(), this), d.end()); }
}
void Node::enter(bool in) { inTree = in; if (!in) _exit_tree(); if (Camera3D* c = dynamic_cast<Camera3D*>(this)) { Viewport* v = SceneTree::get()->root; if (in && !v->cam) c->make_current(); if (!in && v->cam == c) v->cam = nullptr; } for (size_t i = 0; i < kids.size(); i++) kids[i]->enter(in); }
void Node::add_child(Node* n, bool, int) { n->parent = this; kids.push_back(n); if (Node3D* q = dynamic_cast<Node3D*>(n)) { q->gdirty = false; q->touch(); } if (inTree) n->enter(true); }
void Node::remove_child(Node* n) { auto it = std::find(kids.begin(), kids.end(), n); if (it == kids.end()) return; kids.erase(it); n->parent = nullptr; if (n->inTree) n->enter(false); }
void Node::queue_free() { if (dying) return; dying = true; SceneTree::get()->dead.push_back(this); }
void Node::add_to_group(const StringName& g, bool) { groups.push_back(*g.p); SceneTree::get()->groups[*g.p].push_back(this); }
Viewport* Node::get_viewport() const { return inTree ? SceneTree::get()->root : nullptr; }
Window* Node::get_window() const { return inTree ? SceneTree::get()->root : nullptr; }
SceneTree* Node::get_tree() const { return inTree ? SceneTree::get() : nullptr; }
Node* Node::duplicate(int f) const {
  Node* n; const Node3D* s = dynamic_cast<const Node3D*>(this);
  auto geom = [](GeometryInstance3D* d, const GeometryInstance3D* q) { d->over = q->over; d->customBox = q->customBox; d->hasBox = q->hasBox; d->rangeBegin = q->rangeBegin; d->rangeEnd = q->rangeEnd; d->noShadow = q->noShadow; d->lodBias = q->lodBias; };
  if (auto* m = dynamic_cast<const MeshInstance3D*>(this)) { auto* d = new MeshInstance3D(); d->mesh = m->mesh; d->surfOver = m->surfOver; geom(d, m); n = d; }
  else if (auto* m2 = dynamic_cast<const MultiMeshInstance3D*>(this)) { auto* d = new MultiMeshInstance3D(); d->mm = m2->mm; geom(d, m2); n = d; }
  else n = s ? new Node3D() : new Node();
  if (s) { auto* d = static_cast<Node3D*>(n); d->xf = s->xf; d->vis = s->vis; }
  n->name = name; for (Node* k : kids) n->add_child(k->duplicate(f)); return n;
}
Ref<World3D> Node3D::get_world_3d() const { return inTree ? SceneTree::get()->root->world : Ref<World3D>(); }
void Camera3D::make_current() { Viewport* v = SceneTree::get()->root; if (v->cam) v->cam->cur = false; v->cam = this; cur = true; }
void WorldEnvironment::set_environment(const Ref<Environment>& e) { env = e; SceneTree::get()->root->world->env = e; }
SceneTree::SceneTree() { root = new Window(); root->name = "root"; root->inTree = true; }
SceneTree* SceneTree::get() { static SceneTree* t = new SceneTree(); return t; }
void SceneTree::call_group(const StringName& g, const StringName&, const Variant& a) { for (Node* n : groups[*g.p]) if (Node3D* q = dynamic_cast<Node3D*>(n)) q->set_visible((bool)a); }   // (set_visible is the only call the glue makes)
static void processAll(Node* n, double dt) {
  if (!n->readyDone) { n->readyDone = true; for (size_t i = 0; i < n->kids.size(); i++) processAll(n->kids[i], 0); n->_ready(); if (dt == 0) return; n->_process(dt); return; }
  if (geo::stage::always) { const double t0 = geo::stage::now(); n->_process(dt); const double d = geo::stage::now() - t0; if (d > 5) geo::stage::add(typeid(*n).name(), d); } else n->_process(dt);
  for (size_t i = 0; i < n->kids.size(); i++) processAll(n->kids[i], dt);
}
void SceneTree::process(double dt) { processAll(root, dt); flush(); }
void SceneTree::flush() { while (!dead.empty()) { Node* n = dead.back(); dead.pop_back(); n->dying = false; delete n; } }

// ---- singletons -------------------------------------------------------------------------------------------------------------------
#define SINGLETON(T) T* T::get_singleton() { static T* t = new T(); return t; }
SINGLETON(ResourceLoader) SINGLETON(ProjectSettings) SINGLETON(Engine) SINGLETON(OS) SINGLETON(Time) SINGLETON(Performance) SINGLETON(WorkerThreadPool) SINGLETON(RenderingServer)
Ref<Resource> ResourceLoader::load(const String& p) {   // shaders only: the baker expands the file (tools/bake_shaders.py)
  static std::mutex& mu = *new std::mutex; static auto& cache = *new std::map<std::string, Ref<Shader>>; std::lock_guard<std::mutex> g(mu);
  Ref<Shader>& s = cache[p.s]; if (s.is_null()) { s.instantiate(); s->set_code("#include \"" + p.s + "\"\n"); s->path = p.s; } return s;
}
String ProjectSettings::globalize_path(const String& p) const {
  if (p.begins_with("res://")) return geo::datafs::root() + "/port/godot/" + p.s.substr(6);
  if (p.begins_with("user://")) return eng::userDir() + "/" + p.s.substr(7);
  return p;
}
static std::string userPlace() { const char* e = std::getenv("ENGINE_USER_DIR"); if (!e || !*e) return eng::userHome(); mkdir(e, 0755); return e; }
}  // namespace godot
std::string eng::userDir() { static const std::string& d = *new std::string(godot::userPlace()); return d; }
namespace godot {
Object* Engine::get_main_loop() const { return SceneTree::get(); }
int64_t Engine::get_frames_drawn() const { return eng::stats.frames; }
double Engine::get_frames_per_second() const { return eng::stats.fps; }
static const auto T0 = std::chrono::steady_clock::now();
static std::atomic<int64_t> clockBase{-1}, clockAt{0};   // a film's clock (app/film.cpp): the time it was given, and the wall's when it was
static int64_t wallUs() { return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - T0).count(); }
uint64_t Time::get_ticks_usec() const { const int64_t b = clockBase; return (uint64_t)(b < 0 ? wallUs() : b + std::min<int64_t>(wallUs() - clockAt, 1000)); }
}  // namespace godot
namespace eng { void clockHold() { godot::clockBase = godot::wallUs(); godot::clockAt = godot::wallUs(); } void clockStep(double s) { godot::clockBase = godot::clockBase + (int64_t)std::llround(s * 1e6); godot::clockAt = godot::wallUs(); } double wallS() { return godot::wallUs() / 1e6; } }
namespace godot {
uint64_t Time::get_ticks_msec() const { return get_ticks_usec() / 1000; }
String OS::get_name() const {
#if defined(__EMSCRIPTEN__)
  return "Web";
#elif defined(ENGINE_IOS)
  return "iOS";
#elif defined(__APPLE__)
  return "macOS";
#else
  return "Linux";
#endif
}
bool OS::has_feature(const String& f) const {
  const std::string n = get_name().to_lower().s;
  return f.s == n || (f.s == "mobile" && n == "ios");
}
double Performance::get_monitor(Monitor m) const {
  switch (m) { case OBJECT_COUNT: return (double)ObjectDB::count(); case RENDER_TEXTURE_MEM_USED: return (double)eng::stats.texBytes; case RENDER_BUFFER_MEM_USED: return (double)eng::stats.bufBytes; case RENDER_VIDEO_MEM_USED: return (double)(eng::stats.texBytes + eng::stats.bufBytes); default: return 0; }
}

// Fixed workers with room for the city builders' deep recursion, started as tasks arrive. Waiting on a task nobody took yet runs it on the spot, so tasks may wait on tasks.
namespace {
constexpr size_t TASK_STACK = 8u << 20; constexpr int MAX_WORKERS = 6;
struct Task { Callable c; int state = 0; };   // 0 queued, 1 running, 2 done
struct Pool { std::mutex mu; std::condition_variable work, done; std::map<int64_t, std::shared_ptr<Task>> tasks; std::vector<std::shared_ptr<Task>> queue; int64_t next = 1; int workers = 0, idle = 0; };
Pool& pool() { static Pool& p = *new Pool; return p; }
void runTask(Pool& p, std::unique_lock<std::mutex>& l, std::shared_ptr<Task> t) { t->state = 1; l.unlock(); t->c.call(); t->c = Callable(); l.lock(); t->state = 2; p.done.notify_all(); }
void* worker(void*) {
  Pool& p = pool(); std::unique_lock<std::mutex> l(p.mu);
  while (true) { p.idle++; p.work.wait(l, [&] { return !p.queue.empty(); }); p.idle--; auto t = p.queue.front(); p.queue.erase(p.queue.begin()); if (t->state == 0) runTask(p, l, t); }
}
}  // namespace
int64_t WorkerThreadPool::add_task(const Callable& c, bool, const String&) {
  Pool& p = pool(); std::lock_guard<std::mutex> g(p.mu); auto t = std::make_shared<Task>(); t->c = c; const int64_t id = p.next++; p.tasks[id] = t; p.queue.push_back(t);
  if (p.idle < (int)p.queue.size() && p.workers < MAX_WORKERS) {
    pthread_t th; pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, TASK_STACK); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&th, &at, worker, nullptr) == 0) p.workers++; else std::fprintf(stderr, "engine: no worker thread (%d running)\n", p.workers);
    pthread_attr_destroy(&at);
  }
  p.work.notify_one(); return id;
}
Error WorkerThreadPool::wait_for_task_completion(int64_t id) {
  Pool& p = pool(); std::unique_lock<std::mutex> l(p.mu); auto it = p.tasks.find(id); if (it == p.tasks.end()) return ERR_INVALID_PARAMETER; auto t = it->second;
  if (t->state == 0) { p.queue.erase(std::remove(p.queue.begin(), p.queue.end(), t), p.queue.end()); runTask(p, l, t); }
  p.done.wait(l, [&] { return t->state == 2; }); p.tasks.erase(id); return OK;
}
bool WorkerThreadPool::is_task_completed(int64_t id) const { Pool& p = pool(); std::lock_guard<std::mutex> g(p.mu); auto it = p.tasks.find(id); return it == p.tasks.end() || it->second->state == 2; }

static std::map<uint64_t, Skeleton>& skels() { static auto& m = *new std::map<uint64_t, Skeleton>; return m; }
Skeleton* skeletonOf(RID r) { auto it = skels().find(r.id); return it == skels().end() ? nullptr : &it->second; }
RID RenderingServer::skeleton_create() { const uint64_t id = nextId++; skels()[id]; return {id}; }
void RenderingServer::skeleton_allocate_data(RID s, int n, bool) { if (Skeleton* k = skeletonOf(s)) { k->bones = n; k->m.assign((size_t)n * 12, 0.f); for (int i = 0; i < n; i++) k->m[i * 12] = k->m[i * 12 + 5] = k->m[i * 12 + 10] = 1; } }
void RenderingServer::skeleton_bone_set_transform(RID s, int i, const Transform3D& t) { if (Skeleton* k = skeletonOf(s)) { float* d = &k->m[(size_t)i * 12]; for (int r = 0; r < 3; r++) { for (int c = 0; c < 3; c++) d[r * 4 + c] = t.basis.rows[r][c]; d[r * 4 + 3] = t.origin[r]; } k->version++; } }
void RenderingServer::instance_attach_skeleton(RID inst, RID s) { if (auto* g = dynamic_cast<GeometryInstance3D*>(ObjectDB::get_instance(inst.id))) g->skel = s; }
void RenderingServer::free_rid(RID r) { skels().erase(r.id); }
}  // namespace godot
