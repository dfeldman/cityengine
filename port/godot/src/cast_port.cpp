// cast_port.cpp: see cast_port.h.
#include "cast_port.h"
#include <atomic>
#include <chrono>
#include <map>
#include <mutex>
#include <thread>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/texture2d_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include "cafe_diners.hpp"
#include "datafs_godot.h"
#include "quality.h"
#include "tex_compress.h"
using namespace godot;
namespace cityport {
namespace {
constexpr double LOD_NEAR = 9, LOD_FAR = 27, LOD_KEEP = 1.5;      // m from the eye: full body, middle body, far body; and how far past the line before it changes back
constexpr double FEET = 32;                                        // m: nearer than this the feet are set down exactly
constexpr int DINERS = 160;                                        // most guests at the cafes at once, nearest first
constexpr int COLS = 70, STRIDE = 16, GROW = 8, ROWS0 = 192;       // the pose texture's width: 63 bone texels, 5 garments, hair, skin
double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
}
struct CastFleet::Impl {
  struct Batch { Ref<MultiMesh> mm; MultiMeshInstance3D* node = nullptr; PackedFloat32Array buf; int n = 0, cap = 0, shown = 0; Vector3 lo, hi; };      // one body at one level
  struct Dummy { geo::cast::Pose p; geo::cast::Placed j; geo::cast::Dress d; int person = 0; double x, y, z, heading; };
  Node3D* parent; std::string root; geo::cast::Cast cast; std::unique_ptr<geo::sim::Strollers> S; const geo::ride::RideGraph& map; Ref<ShaderMaterial> mat; Ref<ImageTexture> poseTex; PackedByteArray poseBuf; int rows = ROWS0, row = 0;
  std::thread worker; std::atomic<int> stage{0}; std::atomic<bool> stop{false}; std::vector<Array> arrays; std::vector<Ref<Image>> layers; std::vector<char> layerOk; size_t made = 0; bool up = false, failed = false;      // stage: 1 loaded, -1 no cast
  std::vector<Batch> batches; std::vector<char> lodWas; std::map<int, Dummy> dummies; int nextDummy = 1; std::unordered_map<int, int> lods; double dt = 0, cx = 0, cz = 0, t0 = 0, spent = 0, sum = 0; long frames = 0; Stats st;
  std::unordered_map<long, std::vector<Seat>> seats; std::vector<std::pair<double, Seat>> sat; double satX = 1e9, satZ = 1e9, clock = 0; bool satDirty = false; std::vector<int> sitters;

  // ---- loading (its own thread)
  Ref<Image> layer(int l, bool& ok) {
    const std::string base = root + "/port/assets/people/p" + std::to_string(l); const int size = gq::cfg().mobile ? 512 : 1024; const tc::Fmt fmt = tc::format(); std::string c, a; ok = geo::datafs::read(base + "_c.jpg", c); geo::datafs::read(base + "_a.jpg", a); const std::string key = tc::cacheDir() + "/people/" + std::to_string(tc::fnv(c + a + std::to_string(size) + tc::name(fmt))) + ".tex";
    if (ok) if (Ref<Image> im = tc::readCache(key); im.is_valid()) return im;
    PackedByteArray px; px.resize((int64_t)1024 * 1024 * 4); uint8_t* o = px.ptrw(); std::memset(o, 255, (size_t)px.size()); Ref<Image> C, A; if (ok) C = gp::dfImage(base + "_c.jpg"); if (!a.empty()) A = gp::dfImage(base + "_a.jpg"); ok = C.is_valid() && C->get_width() == 1024 && C->get_height() == 1024 && (a.empty() || (A.is_valid() && A->get_width() == 1024 && A->get_height() == 1024));
    if (ok) { C->convert(Image::FORMAT_RGBA8); const PackedByteArray cd = C->get_data(); for (int64_t i = 0; i < px.size(); i++) o[i] = (i & 3) == 3 ? 255 : cd[i]; if (A.is_valid()) { A->convert(Image::FORMAT_RGBA8); const PackedByteArray ad = A->get_data(); for (int64_t i = 0; i < 1024 * 1024; i++) o[i * 4 + 3] = ad[i * 4]; } }
    Ref<Image> im = Image::create_from_data(1024, 1024, false, Image::FORMAT_RGBA8, px); if (size != 1024) im->resize(size, size); im->generate_mipmaps(); if (fmt == tc::ETC2) im->compress(Image::COMPRESS_ETC2, Image::COMPRESS_SOURCE_GENERIC); else if (fmt != tc::RAW) im->compress(Image::COMPRESS_ASTC, Image::COMPRESS_SOURCE_GENERIC, fmt == tc::ASTC8 ? Image::ASTC_FORMAT_8x8 : Image::ASTC_FORMAT_4x4); if (ok) tc::writeCache(key, im); return im;
  }
  static Array arraysOf(const geo::cast::Mesh& m) {
    const int64_t n = (int64_t)m.v.size(); PackedVector3Array P, N; PackedColorArray C; PackedVector2Array U, U2; PackedInt32Array I; P.resize(n); N.resize(n); C.resize(n); U.resize(n); U2.resize(n); I.resize((int64_t)m.i.size()); auto *p = P.ptrw(), *q = N.ptrw(); auto* c = C.ptrw(); auto *u = U.ptrw(), *w = U2.ptrw();
    for (int64_t i = 0; i < n; i++) { const auto& v = m.v[(size_t)i]; p[i] = Vector3(v.p[0], v.p[1], v.p[2]); q[i] = Vector3(v.n[0], v.n[1], v.n[2]).normalized(); c[i] = Color(v.w[0] / 255.f, v.w[1] / 255.f, v.ao / 255.f, v.zones / 255.f); u[i] = Vector2(v.uv[0], v.uv[1]); w[i] = Vector2((float)(v.mat + 64 * v.layer), (float)(v.bone[0] + 32 * v.bone[1] + 1024 * v.bone[2])); }
    int32_t* x = I.ptrw(); for (size_t i = 0; i < m.i.size(); i++) x[i] = (int32_t)m.i[i]; Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_COLOR] = C; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_TEX_UV2] = U2; a[Mesh::ARRAY_INDEX] = I; return a;
  }
  void load() {
    std::string b; if (!geo::datafs::read(root + "/port/assets/people/cast.bin", b) || !cast.load(b)) { stage = -1; return; }
    for (auto& w : cast.people) for (auto& m : w.lod) { if (stop) return; arrays.push_back(arraysOf(m)); st.meshMB += (m.v.size() * 40. + m.i.size() * 2.) / 1e6; m.v = {}; m.i = {}; }      // (the corners are on the card from here on)
    const int n = cast.layers; layers.resize((size_t)n); layerOk.assign((size_t)n, 0); std::atomic<int> next{0}; auto work = [&] { for (int l; !stop && (l = next++) < n;) { bool ok = false; layers[(size_t)l] = layer(l, ok); layerOk[(size_t)l] = ok; } }; std::thread more(work); work(); more.join(); if (stop) return;
    for (char ok : layerOk) if (!ok) { stage = -1; return; }      // never a body whose clothes are missing
    stage = 1;
  }
  // ---- the scene (main thread)
  void adopt() {      // a few meshes a frame
    if (!made) { Ref<Shader> sh = ResourceLoader::get_singleton()->load("res://shaders/port/people-traced.gdshader"); if (sh.is_null()) { failed = true; return; } mat.instantiate(); mat->set_shader(sh); Array ims; for (auto& im : layers) { ims.push_back(im); st.textureMB += im->get_data().size() / 1e6; } Ref<Texture2DArray> t; t.instantiate(); t->create_from_images(ims); mat->set_shader_parameter("folk", t); layers.clear(); sizePose(ROWS0); batches.resize(arrays.size()); }
    for (int k = 0; k < 4 && made < arrays.size(); k++, made++) { Batch& b = batches[made]; Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arrays[made]); m->surface_set_material(0, mat); arrays[made] = Array(); b.mm.instantiate(); b.mm->set_transform_format(MultiMesh::TRANSFORM_3D); b.mm->set_use_custom_data(true); b.mm->set_mesh(m); room(b, GROW); b.mm->set_visible_instance_count(0); b.node = memnew(MultiMeshInstance3D); b.node->set_name(String("cast") + String::num_int64((int64_t)made)); b.node->set_multimesh(b.mm); b.node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_ON); b.node->set_visible(false); parent->add_child(b.node); }
    if (made == arrays.size()) { S.reset(new geo::sim::Strollers(cast, map)); if (!S->ok()) { failed = true; return; } up = true; if (std::getenv("GP_CROWDLOG")) UtilityFunctions::print(String("cast: ") + String::num_int64((int64_t)cast.people.size()) + " people, textures " + String::num(st.textureMB, 1) + " MB, meshes " + String::num(st.meshMB, 1) + " MB"); }
  }
  void sizePose(int n) { rows = n; PackedByteArray b; b.resize((int64_t)rows * COLS * 16); std::memset(b.ptrw(), 0, (size_t)b.size()); if (!poseBuf.is_empty()) std::memcpy(b.ptrw(), poseBuf.ptr(), (size_t)std::min(b.size(), poseBuf.size())); poseBuf = b; Ref<Image> im = Image::create_from_data(COLS, rows, false, Image::FORMAT_RGBAF, poseBuf); poseTex = ImageTexture::create_from_image(im); mat->set_shader_parameter("pose", poseTex); }
  void room(Batch& b, int cap) { PackedFloat32Array was = b.buf; b.cap = cap; b.mm->set_instance_count(cap); b.buf.resize((int64_t)cap * STRIDE); std::memset(b.buf.ptrw(), 0, (size_t)b.buf.size() * 4); if (!was.is_empty()) std::memcpy(b.buf.ptrw(), was.ptr(), (size_t)std::min(was.size(), b.buf.size()) * 4); }
  void put(int person, int lod, const geo::cast::Pose& p, const geo::cast::Placed& j, const geo::cast::Dress& d, double x, double y, double z, float yaw, float size, float head, float seed, bool dummy) {
    if (row >= rows) sizePose(rows * 2); float* o = (float*)poseBuf.ptrw() + (size_t)row * COLS * 4; geo::cast::Cast::matrices(cast.people[(size_t)person], p, j, o, head); o += geo::cast::BONES * 12; for (int k = 0; k < geo::cast::SLOTS; k++, o += 4) { o[0] = d.dye[k][0]; o[1] = d.dye[k][1]; o[2] = d.dye[k][2]; o[3] = 1; } for (const float* c : {d.hair, d.skin}) { o[0] = c[0]; o[1] = c[1]; o[2] = c[2]; o[3] = 1; o += 4; }
    Batch& b = batches[(size_t)(person * geo::cast::LODS + lod)]; if (b.n >= b.cap) room(b, b.cap * 2); const float c = std::cos(yaw) * size, s = std::sin(yaw) * size; float* i = b.buf.ptrw() + (int64_t)b.n * STRIDE; const float m[16] = {c, 0, s, (float)x, 0, size, 0, (float)y, -s, 0, c, (float)z, (float)row, seed, dummy ? 1.f : 0.f, 0}; std::memcpy(i, m, sizeof m);
    const Vector3 lo((float)x - 1.1f, (float)y - .3f, (float)z - 1.1f), hi((float)x + 1.1f, (float)y + 2.3f, (float)z + 1.1f); b.lo = b.n ? b.lo.min(lo) : lo; b.hi = b.n ? b.hi.max(hi) : hi; b.n++; row++; st.drawn++;
  }
  int lodOf(int id, double d) { int& l = lods.try_emplace(id, d < LOD_NEAR ? 0 : d < LOD_FAR ? 1 : 2).first->second; const double edge[2] = {LOD_NEAR, LOD_FAR}; while (l < 2 && d > edge[l] + LOD_KEEP) l++; while (l > 0 && d < edge[l - 1]) l--; return l; }
};

CastFleet::CastFleet(Node3D* parent, const std::string& root, const geo::ride::RideGraph& map) : I(new Impl{parent, root, {}, nullptr, map}) { Impl* m = I.get(); m->worker = std::thread([m] { m->load(); }); }
CastFleet::~CastFleet() { I->stop = true; if (I->worker.joinable()) I->worker.join(); }      // (the nodes go with their parent)
bool CastFleet::ready() const { return I->up; }
CastFleet::Stats CastFleet::stats() const { Stats s = I->st; s.people = (int)I->cast.people.size(); s.dummies = (int)I->dummies.size(); s.msMean = I->sum / std::max(1l, I->frames); if (I->S) { s.shoves = I->S->shoves; s.dodges = I->S->dodges; } return s; }

void CastFleet::begin(double dt, double camX, double camZ, geo::sim::Crowd& crowd, const std::vector<geo::sim::StrollCar>& cars, const geo::sim::StrollRider& rider) {
  Impl& m = *I; if (!m.up) { if (!m.failed && m.stage == 1) m.adopt(); if (!m.up) return; }
  m.t0 = nowMs(); m.spent = 0; m.dt = dt; m.cx = camX; m.cz = camZ; m.row = 0; m.st.drawn = 0; for (auto& b : m.batches) b.n = 0; if (m.S->onShove == nullptr && onShove) m.S->onShove = [this](const geo::sim::Shove& s) { onShove(s); };
  m.S->direct(crowd, dt, cars); m.S->meet(rider); m.spent += nowMs() - m.t0;
}
const geo::sim::Stroller* CastFleet::draw(const geo::sim::Walker& w, double groundY, const Ground& ground) {
  Impl& m = *I; if (!m.up || !geo::sim::Strollers::takes(w)) return nullptr; const double t = nowMs(), d = std::hypot(w.at.x - m.cx, w.at.z - m.cz), RANGE = gq::cfg().crowdRange, SOFT = gq::cfg().crowdGrow; if (d > RANGE + 5) return nullptr;
  geo::sim::Stroller& s = m.S->step(w, groundY, m.dt, d < FEET, ground); const double e = std::hypot(s.x - m.cx, s.z - m.cz); const float grow = (float)std::clamp((RANGE - e) / SOFT, 0., 1.);
  if (grow > .02f) m.put(s.person, m.lodOf(w.id, e), s.pose, s.joints, s.dress, s.x, s.y, s.z, s.yaw, s.size * grow, s.head, geo::cast::unit((uint32_t)w.id, 5), false); m.spent += nowMs() - t; return &s;
}
void CastFleet::setDinerSeats(long key, const std::vector<Seat>& s) { if (s.empty()) I->seats.erase(key); else I->seats[key] = s; I->satDirty = true; }
int CastFleet::mannequin(double x, double y, double z, double heading, uint32_t seed) {
  Impl& m = *I; if (!m.up) return 0; const char* STANCE[] = {"standa", "standb", "plaina", "wait", "slowa"}; const int person = (int)(geo::cast::unit(seed, 1) * m.cast.people.size() * .9999f); const auto& P = m.cast.people[(size_t)person]; int c = m.cast.clip(STANCE[(int)(geo::cast::unit(seed, 2) * 4.99f)]); if (c < 0) c = 0;
  Impl::Dummy d; d.person = person; d.p = m.cast.stand(P, c, geo::cast::unit(seed, 3)); d.j = geo::cast::Cast::place(P, d.p); d.d = geo::cast::dress(P, seed); d.x = x; d.y = y; d.z = z; d.heading = heading; m.dummies[m.nextDummy] = d; return m.nextDummy++;
}
void CastFleet::dropMannequins(const std::vector<int>& ids) { for (int i : ids) I->dummies.erase(i); }
void CastFleet::end() {
  Impl& m = *I; if (!m.up) return; const double t = nowMs(); m.S->end(); m.clock += m.dt;
  if (!m.seats.empty() || !m.sat.empty()) {      // the cafes' guests: the nearest chairs, picked again as the eye moves on
    if (m.satDirty || std::hypot(m.cx - m.satX, m.cz - m.satZ) > 4) { m.satDirty = false; m.satX = m.cx; m.satZ = m.cz; m.sat.clear(); for (auto& kv : m.seats) for (auto& s : kv.second) if (const double d = std::hypot(s.x - m.cx, s.z - m.cz); d < gq::cfg().cafeDinerRange) m.sat.push_back({d, s}); std::sort(m.sat.begin(), m.sat.end(), [](auto& a, auto& b) { return a.first < b.first; }); if (m.sat.size() > (size_t)std::clamp(gq::cfg().cafeDinerMax, 0, DINERS)) m.sat.resize((size_t)std::clamp(gq::cfg().cafeDinerMax, 0, DINERS)); }
    if (m.sitters.empty()) for (size_t k = 0; k < m.cast.people.size(); k++) if (!m.cast.people[k].is('D')) m.sitters.push_back((int)k);      // (long skirts do not fold over a chair)
    static const int sit = m.cast.clip("sit"), talk = m.cast.clip("sittalk"); if (sit >= 0 && talk >= 0) for (auto& q : m.sat) { const Seat& s = q.second; const uint32_t id = (uint32_t)(long)std::floor(s.x * 10) * 73856093u ^ (uint32_t)(long)std::floor(s.z * 10) * 19349663u; const int who = m.sitters[(size_t)(geo::cast::unit(id, 1) * m.sitters.size() * .9999f)]; const auto& P = m.cast.people[(size_t)who]; const auto L = geo::cafe_diners::look(s.x, s.z, s.yaw, 1);
      auto ph = [&](int c, uint32_t n) { const double v = m.clock / m.cast.clips[(size_t)c].secs * (.85 + .3 * geo::cast::unit(id, n)) + geo::cast::unit(id, n + 1); return (float)(v - std::floor(v)); }; geo::cast::Pose p = m.cast.stand(P, sit, ph(sit, 3)); const float u = geo::cast::smooth(.45f, .62f, .5f + .5f * (float)std::sin(m.clock * .23 + 6.28 * geo::cast::unit(id, 7))); geo::cast::Cast::blend(p, m.cast.stand(P, talk, ph(talk, 5)), u);
      m.put(who, q.first < LOD_NEAR ? 0 : q.first < LOD_FAR ? 1 : 2, p, geo::cast::Cast::place(P, p), geo::cast::dress(P, id), L.bx, s.y, L.bz, (float)s.yaw, 1, 1, geo::cast::unit(id, 9), false); }
    m.st.diners = (int)m.sat.size(); }
  for (auto& kv : m.dummies) { auto& d = kv.second; const double e = std::hypot(d.x - m.cx, d.z - m.cz); if (e < 60) m.put(d.person, e < LOD_NEAR ? 0 : e < LOD_FAR ? 1 : 2, d.p, d.j, d.d, d.x, d.y, d.z, (float)d.heading, 1, 1, 0, true); }
  if (m.row) { Ref<Image> im = Image::create_from_data(COLS, m.rows, false, Image::FORMAT_RGBAF, m.poseBuf); m.poseTex->update(im); }
  for (auto& b : m.batches) { if (b.n) { b.mm->set_buffer(b.buf); b.mm->set_custom_aabb(AABB(b.lo, b.hi - b.lo)); b.mm->set_visible_instance_count(b.n); } if ((b.n > 0) != (b.shown > 0)) b.node->set_visible(b.n > 0); b.shown = b.n; }
  if (m.lods.size() > 2000) m.lods.clear(); m.spent += nowMs() - t; m.st.ms = m.spent; m.sum += m.spent; m.frames++; if (m.frames > 120) m.st.msMost = std::max(m.st.msMost, m.spent);
  static const bool log = std::getenv("GP_CROWDLOG") != nullptr; if (log) { static double sum = 0, most = 0; static int n = 0; sum += m.spent; most = std::max(most, m.spent); if (++n == 300) { UtilityFunctions::print(String("cast: ") + String::num_int64(m.st.drawn) + " drawn, " + String::num(sum / n, 2) + " ms a frame, most " + String::num(most, 2) + ", touched " + String::num_int64(m.S->shoves) + ", dodged " + String::num_int64(m.S->dodges)); sum = most = 0; n = 0; } }
}
}  // namespace cityport
