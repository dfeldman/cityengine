// cast_port.cpp: see cast_port.h.
#include "helping.hpp"
#include "far_form.hpp"
#include "far_view.h"
#include "cast_port.h"
#include <ctime>
#include "cast_riders.h"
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
#include "datafs_godot.h"
#include "quality.h"
#include "tex_compress.h"
#ifdef __EMSCRIPTEN__
#include <atomic>
namespace eng { inline std::atomic<bool> streetUp{false}; }   // engine/src/render.hpp: the ride has begun
#endif
using namespace godot;
namespace cityport {
namespace {
constexpr int LEVELS = geo::cast::LODS + 1; TUNE(int, THIN_FOLK, 240); TUNE(double, THIN_BAGS, 60);   // the fourth body, for the phones (gq folkThin): triangles; m to which they carry things
TUNE(double, LOD_NEAR, 9); TUNE(double, LOD_FAR, 27); TUNE(double, LOD_KEEP, 1.5);      // m from the eye: full body, middle body, far body; and how far past the line before it changes back
TUNE(double, EVERY2, 60); TUNE(double, EVERY3, 85);            // m: from here on people are stepped every 2nd, every 3rd frame
TUNE(double, FEET, 32);                                        // m: nearer than this the feet are set down exactly
TUNE(int, SITTERS, 160);                                        // most people sitting at cafes and on benches at once, nearest first
constexpr int COLS = 70 + geo::cast::FINGER_BONES * 3, STRIDE = 16, GROW = 8, ROWS0 = 192;       // the pose texture's width: 63 bone texels, 5 garments, hair, skin, 12 for the fingers
double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
}
struct CastFleet::Impl {
  struct Batch { Ref<MultiMesh> mm; MultiMeshInstance3D* node = nullptr; PackedFloat32Array buf; int n = 0, cap = 0, shown = 0; Vector3 lo, hi; };      // one body at one level
  void carried(int person, int what, uint32_t id, const geo::cast::Pose& p, const geo::cast::Placed& j, double x, double y, double z, float yaw, float size) { if (gq::cfg().folkThin > 0 && (std::hypot(x - cx, z - cz) > THIN_BAGS || view.behind(x, z))) return; if (what) if (auto* R = CastRiders::now()) if (R->mark(30, x, z, yaw); true) R->carry(person, what, id, p, j, x, y, z, yaw, size, std::hypot(x - cx, z - cz)); }
  struct Dummy { geo::cast::Pose p; geo::cast::Placed j; geo::cast::Dress d; int person = 0; double x, y, z, heading; };
  Node3D* parent; std::string root; geo::cast::Cast cast; std::unique_ptr<geo::sim::Strollers> S; const geo::ride::RideGraph& map; Ref<ShaderMaterial> mat; Ref<ImageTexture> poseTex; PackedByteArray poseBuf; int rows = ROWS0, row = 0;
  std::thread worker; std::atomic<int> stage{0}; std::atomic<bool> stop{false}; std::vector<Array> arrays; std::vector<Ref<ArrayMesh>> made0; std::vector<Ref<Image>> layers; std::vector<char> layerOk; size_t made = 0; bool up = false, failed = false, bags = false; geo::profile::People folk;      // stage: 1 loaded, -1 no cast
  std::vector<Batch> batches; std::vector<char> lodWas; std::map<int, Dummy> dummies; std::map<long, std::vector<geo::sim::StrollPost>> postsAt; int nextDummy = 1, turn = 0; std::unordered_map<int, int> lods; double dt = 0, cx = 0, cz = 0, t0 = 0, spent = 0, sum = 0; long frames = 0; Stats st;
  std::vector<Head> heads;
  std::unordered_map<long, std::vector<Seat>> seats; std::vector<std::pair<double, Seat>> sat; double satX = 1e9, satZ = 1e9, clock = 0; bool satDirty = false;

  // ---- loading (its own thread)
  Ref<Image> layer(int l, bool& ok) {
    const std::string base = root + "/runtime/assets/people/p" + std::to_string(l); const int size = gq::cfg().mobile ? 512 : 1024; if (Ref<Image> im = tc::packed(base + "_c.jpg", std::to_string(size) + "|person"); im.is_valid()) { ok = true; return im; } const tc::Fmt fmt = tc::format(); std::string c, a; ok = geo::datafs::read(base + "_c.jpg", c); geo::datafs::read(base + "_a.jpg", a); const std::string key = tc::cacheDir() + "/people/" + std::to_string(tc::fnv(c + a + std::to_string(size) + tc::name(fmt) + "2")) + ".tex";
    if (ok) if (Ref<Image> im = tc::readCache(key); im.is_valid()) return im;
    PackedByteArray px; px.resize((int64_t)1024 * 1024 * 4); uint8_t* o = px.ptrw(); std::memset(o, 255, (size_t)px.size()); Ref<Image> C, A; if (ok) C = gp::dfImage(base + "_c.jpg"); if (!a.empty()) A = gp::dfImage(base + "_a.jpg"); ok = C.is_valid() && C->get_width() == 1024 && C->get_height() == 1024 && (a.empty() || (A.is_valid() && A->get_width() == 1024 && A->get_height() == 1024));
    if (ok) { C->convert(Image::FORMAT_RGBA8); const PackedByteArray cd = C->get_data(); for (int64_t i = 0; i < px.size(); i++) o[i] = (i & 3) == 3 ? 255 : cd[i]; if (A.is_valid()) { A->convert(Image::FORMAT_RGBA8); const PackedByteArray ad = A->get_data(); for (int64_t i = 0; i < 1024 * 1024; i++) o[i * 4 + 3] = ad[i * 4]; } o[3] = 200; }      // (one corner not quite opaque: on Linux the engine packs a picture with nothing to see through in another format, and the layers of one texture must be alike)
    Ref<Image> im = Image::create_from_data(1024, 1024, false, Image::FORMAT_RGBA8, px); if (size != 1024) im->resize(size, size); im->generate_mipmaps(); if (fmt == tc::ETC2) im->compress(Image::COMPRESS_ETC2, Image::COMPRESS_SOURCE_GENERIC); else if (fmt != tc::RAW) im->compress(Image::COMPRESS_ASTC, Image::COMPRESS_SOURCE_GENERIC, fmt == tc::ASTC8 ? Image::ASTC_FORMAT_8x8 : Image::ASTC_FORMAT_4x4); if (ok) tc::writeCache(key, im); return im;
  }
  static geo::cast::Mesh thinOf(const geo::cast::Mesh& m) {      // (the bones and what it is made of come with each corner)
    const size_t n = m.v.size(); std::vector<float> p(n * 3), q(n * 3), k(n * 4); for (size_t i = 0; i < n; i++) { const auto& v = m.v[i]; for (size_t j = 0; j < 3; j++) p[i * 3 + j] = v.p[j], q[i * 3 + j] = v.n[j] / 127.f; for (size_t j = 0; j < 4; j++) k[i * 4 + j] = (float)(((v.mat * 7) >> j) & 1); }
    const auto t = geo::farform::thin(p.data(), q.data(), k.data(), 4, .15f, .05f, n, m.i, (size_t)THIN_FOLK); geo::cast::Mesh o; for (uint32_t v : t.keep) o.v.push_back(m.v[v]); o.i = t.index; return o;
  }
  static Array arraysOf(const geo::cast::Mesh& m) {
    const int64_t n = (int64_t)m.v.size(); PackedVector3Array P, N; PackedColorArray C; PackedVector2Array U, U2; PackedInt32Array I; P.resize(n); N.resize(n); C.resize(n); U.resize(n); U2.resize(n); I.resize((int64_t)m.i.size()); auto *p = P.ptrw(), *q = N.ptrw(); auto* c = C.ptrw(); auto *u = U.ptrw(), *w = U2.ptrw();
    for (int64_t i = 0; i < n; i++) { const auto& v = m.v[(size_t)i]; p[i] = Vector3(v.p[0], v.p[1], v.p[2]); q[i] = Vector3(v.n[0], v.n[1], v.n[2]).normalized(); c[i] = Color(v.w[0] / 255.f, v.w[1] / 255.f, v.ao / 255.f, v.zones / 255.f); u[i] = Vector2(v.uv[0], v.uv[1]); w[i] = Vector2((float)(v.mat + 64 * v.layer), (float)(v.bone[0] + 32 * v.bone[1] + 1024 * v.bone[2])); }
    int32_t* x = I.ptrw(); for (size_t i = 0; i < m.i.size(); i++) x[i] = (int32_t)m.i[i]; Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_COLOR] = C; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_TEX_UV2] = U2; a[Mesh::ARRAY_INDEX] = I; return a;
  }
  void load() {
#ifdef __EMSCRIPTEN__
    for (int n = 0; n < 1200 && !stop && !eng::streetUp; n++) std::this_thread::sleep_for(std::chrono::milliseconds(50));   // 28 MB with their pictures: fetched once the ride has begun
#endif
    std::string b; if (!geo::datafs::read(root + "/runtime/assets/people/cast.bin", b) || !cast.load(b)) { stage = -1; return; } std::string().swap(b);
    for (auto& w : cast.people) { geo::cast::Vec lo{9, 9, 9}, hi{-9, -9, -9}; for (auto& v : w.lod[1].v) if (v.bone[0] == geo::cast::HEAD && v.w[0] > 200 && v.mat == geo::cast::SKIN) { lo = {std::min(lo.x, v.p[0]), std::min(lo.y, v.p[1]), std::min(lo.z, v.p[2])}; hi = {std::max(hi.x, v.p[0]), std::max(hi.y, v.p[1]), std::max(hi.z, v.p[2])}; } heads.push_back({(lo + hi) * .5f, (hi - lo) * .5f}); for (auto& m : w.lod) geo::cast::fingers(w, m); if (geo::cast::canRide(w)) for (int s = 0; s < 2; s++) w.hole[s] = geo::cast::armHole(w, w.lod[0], s); }
    auto put = [&](const Array& a) { Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); m->park(); arrays.push_back(Array()); made0.push_back(m); };   // (one body after the other: all arrays at once held 110 MB; and here, not on the frame's thread: packing took 10 ms each)
    for (auto& w : cast.people) for (auto& m : w.lod) { if (stop) return; put(arraysOf(m)); st.meshMB += (m.v.size() * 40. + m.i.size() * 2.) / 1e6; if (&m == &w.lod[geo::cast::LODS - 1]) put(arraysOf(thinOf(m))); decltype(m.v)().swap(m.v); decltype(m.i)().swap(m.i); }      // (the corners are on the card from here on)
    const int n = cast.layers; layers.resize((size_t)n); layerOk.assign((size_t)n, 0); std::atomic<int> next{0}; auto work = [&] { for (int l; !stop && (l = next++) < n;) { bool ok = false; layers[(size_t)l] = layer(l, ok); layerOk[(size_t)l] = ok; } }; std::thread more(work); work(); more.join(); if (stop) return;
    for (char ok : layerOk) if (!ok) { stage = -1; return; }      // never a body whose clothes are missing
    stage = 1;
  }
  // ---- the scene (main thread)
  void adopt() {      // a few meshes a frame
    if (!made) { Ref<Shader> sh = ResourceLoader::get_singleton()->load("res://shaders/port/people-traced.gdshader"); if (sh.is_null()) { failed = true; return; } mat.instantiate(); mat->set_shader(sh); Array ims; for (auto& im : layers) { ims.push_back(im); st.textureMB += im->get_data().size() / 1e6; } Ref<Texture2DArray> t; t.instantiate(); t->create_from_images(ims); mat->set_shader_parameter("folk", t); layers.clear(); sizePose(ROWS0); batches.resize(arrays.size()); }
    for (int k = 0; k < 4 && made < arrays.size(); k++, made++) { Batch& b = batches[made]; Ref<ArrayMesh> m = made0[made]; m->surface_set_material(0, mat); made0[made].unref(); b.mm.instantiate(); b.mm->set_transform_format(MultiMesh::TRANSFORM_3D); b.mm->set_use_custom_data(true); b.mm->set_mesh(m); room(b, GROW); b.mm->set_visible_instance_count(0); b.node = memnew(MultiMeshInstance3D); b.node->set_name(String("cast") + String::num_int64((int64_t)made)); b.node->set_multimesh(b.mm); b.node->set_cast_shadows_setting((int)(made % LEVELS) == geo::cast::LODS ? GeometryInstance3D::SHADOW_CASTING_SETTING_OFF : GeometryInstance3D::SHADOW_CASTING_SETTING_ON); b.node->set_visible(false); parent->add_child(b.node); }
    if (made == arrays.size()) { S.reset(new geo::sim::Strollers(cast, map)); S->schoolBags = bags; S->folk = folk; for (const auto& q : postsAt) S->setPosts(q.first, q.second); if (!S->ok()) { failed = true; return; } up = true; if (std::getenv("GP_CROWDLOG")) UtilityFunctions::print(String("cast: ") + String::num_int64((int64_t)cast.people.size()) + " people, textures " + String::num(st.textureMB, 1) + " MB, meshes " + String::num(st.meshMB, 1) + " MB"); }
  }
  void sizePose(int n) { rows = n; PackedByteArray b; b.resize((int64_t)rows * COLS * 16); std::memset(b.ptrw(), 0, (size_t)b.size()); if (!poseBuf.is_empty()) std::memcpy(b.ptrw(), poseBuf.ptr(), (size_t)std::min(b.size(), poseBuf.size())); poseBuf = b; Ref<Image> im = Image::create_from_data(COLS, rows, false, Image::FORMAT_RGBAF, poseBuf); poseTex = ImageTexture::create_from_image(im); mat->set_shader_parameter("pose", poseTex); }
  void room(Batch& b, int cap) { PackedFloat32Array was = b.buf; b.cap = cap; b.mm->set_instance_count(cap); b.buf.resize((int64_t)cap * STRIDE); std::memset(b.buf.ptrw(), 0, (size_t)b.buf.size() * 4); if (!was.is_empty()) std::memcpy(b.buf.ptrw(), was.ptr(), (size_t)std::min(was.size(), b.buf.size()) * 4); }
  FarView view;
  static int levelAt(double d) { const auto& q = gq::cfg(); return q.folkThin > 0 && d >= q.folkThin ? 3 : d < LOD_NEAR * q.folkNear ? 0 : d < LOD_FAR * q.folkNear ? 1 : 2; }
  void put(int person, int lod, const geo::cast::Pose& p, const geo::cast::Placed& j, const geo::cast::Dress& d, double x, double y, double z, float yaw, float size, float head, float seed, bool dummy, const float* curl = nullptr) { const float c = std::cos(yaw) * size, s = std::sin(yaw) * size, B[9] = {c, 0, s, 0, size, 0, -s, 0, c}; putAt(person, lod, p, j, d, x, y, z, B, head, seed, dummy, curl, 0); }
  void putAt(int person, int lod, const geo::cast::Pose& p, const geo::cast::Placed& j, const geo::cast::Dress& d, double x, double y, double z, const float* B, float head, float seed, bool dummy, const float* curl, float cut) {
    if (gq::cfg().folkThin > 0 && view.behind(x, z)) return;
    if (row >= rows) sizePose(rows * 2); float* o = (float*)poseBuf.ptrw() + (size_t)row * COLS * 4; geo::cast::Cast::matrices(cast.people[(size_t)person], p, j, o, head); if (cut < 0) geo::cast::stretchArms(cast.people[(size_t)person], j, o); o += geo::cast::BONES * 12; for (int k = 0; k < geo::cast::SLOTS; k++, o += 4) { o[0] = d.dye[k][0]; o[1] = d.dye[k][1]; o[2] = d.dye[k][2]; o[3] = 1; } for (const float* c : {d.hair, d.skin}) { o[0] = c[0]; o[1] = c[1]; o[2] = c[2]; o[3] = c == d.skin && cast.people[(size_t)person].is('K') ? 0 : c == d.skin && d.gloves ? 2 : 1; o += 4; }      // (skin's fourth: 0 = a child's, 2 = gloves on its hands)
    static const float OPEN[2] = {0, 0}; geo::cast::fingerMatrices(cast.people[(size_t)person], p, j, curl ? curl : OPEN, o);
    Batch& b = batches[(size_t)(person * LEVELS + lod)]; if (b.n >= b.cap) room(b, b.cap * 2); float* i = b.buf.ptrw() + (int64_t)b.n * STRIDE; const float m[16] = {B[0], B[1], B[2], (float)x, B[3], B[4], B[5], (float)y, B[6], B[7], B[8], (float)z, (float)row, seed, dummy ? 1.f : 0.f, cut}; std::memcpy(i, m, sizeof m);
    const Vector3 lo((float)x - 1.1f, (float)y - .3f, (float)z - 1.1f), hi((float)x + 1.1f, (float)y + 2.3f, (float)z + 1.1f); b.lo = b.n ? b.lo.min(lo) : lo; b.hi = b.n ? b.hi.max(hi) : hi; b.n++; row++; st.drawn++;
  }
  int lodOf(int id, double d) { const auto& q = gq::cfg(); const double T = q.folkThin > 0 ? q.folkThin : 1e9, edge[3] = {std::min(LOD_NEAR * q.folkNear, T), std::min(LOD_FAR * q.folkNear, T), T}; int& l = lods.try_emplace(id, levelAt(d)).first->second; while (l < 3 && d > edge[l] + LOD_KEEP) l++; while (l > 0 && d < edge[l - 1]) l--; return l; }
};

static CastFleet* g_cast = nullptr;
CastFleet::CastFleet(Node3D* parent, const std::string& root, const geo::ride::RideGraph& map) : I(new Impl{parent, root, {}, nullptr, map}) { Impl* m = I.get(); g_cast = this; helping::start(); m->worker = std::thread([m] { const helping::End end; m->load(); }); }
CastFleet* CastFleet::now() { return g_cast && g_cast->I->up ? g_cast : nullptr; }
const geo::cast::Cast* CastFleet::cast() const { return I->up ? &I->cast : nullptr; }
void CastFleet::livesIn(const geo::profile::People& folk) { const char* e = std::getenv("GP_SCHOOLDAY"); const long day = (long)((std::time(nullptr) + 3600) / 86400 + 4) % 7; I->bags = e ? std::atoi(e) != 0 : folk.schoolBags && day > 0 && day < 6; I->folk = folk; if (I->S) I->S->schoolBags = I->bags, I->S->folk = folk; }      // (day 0 = Sunday)
const CastFleet::Head& CastFleet::head(int p) const { return I->heads[(size_t)p]; }
double CastFleet::away(double x, double z) const { return std::hypot(x - I->cx, z - I->cz); }
void CastFleet::figure(int person, const geo::cast::Figure& f, const geo::cast::Dress& d, const double at[3], const float B[9], float seed, float head, float cut) { Impl& m = *I; if (!m.up) return; const double e = away(at[0], at[2]); m.putAt(person, Impl::levelAt(e), f.p, f.j, d, at[0], at[1], at[2], B, head, seed, false, f.curl, cut); }
CastFleet::~CastFleet() { if (g_cast == this) g_cast = nullptr; I->stop = true; if (I->worker.joinable()) I->worker.join(); }      // (the nodes go with their parent)
bool CastFleet::ready() const { return I->up; }
CastFleet::Stats CastFleet::stats() const { if (!I->stage) return {}; Stats s = I->st; s.people = (int)I->cast.people.size(); s.dummies = (int)I->dummies.size(); s.msMean = I->sum / std::max(1l, I->frames); if (I->S) { s.shoves = I->S->shoves; s.dodges = I->S->dodges; } return s; }

void CastFleet::begin(double dt, double camX, double camZ, geo::sim::Crowd& crowd, const std::vector<geo::sim::StrollCar>& cars, const geo::sim::StrollRider& rider) {
  Impl& m = *I; if (!m.up) { if (!m.failed && m.stage == 1) m.adopt(); if (!m.up) return; }
  m.t0 = nowMs(); m.spent = 0; m.dt = dt; m.turn++; m.cx = camX; m.cz = camZ; m.view.at(m.parent); m.row = 0; m.st.drawn = 0; for (auto& b : m.batches) b.n = 0; if (m.S->onShove == nullptr && onShove) m.S->onShove = [this](const geo::sim::Shove& s) { onShove(s); };
  m.S->direct(crowd, dt, cars); m.S->meet(rider); m.spent += nowMs() - m.t0;
}
const geo::sim::Stroller* CastFleet::draw(const geo::sim::Walker& w, double groundY, const Ground& ground) {
  Impl& m = *I; if (!m.up || !geo::sim::Strollers::takes(w)) return nullptr; const double d = std::hypot(w.at.x - m.cx, w.at.z - m.cz), RANGE = gq::cfg().crowdRange, SOFT = gq::cfg().crowdGrow; if (d > RANGE + 5) return nullptr;
  geo::sim::Stroller* far = d > EVERY2 && (m.turn + w.id) % (d > EVERY3 ? 3 : 2) ? m.S->glide(w, groundY, m.dt) : nullptr;   // (far people move every 2nd or 3rd frame and slide between)
  geo::sim::Stroller& s = far ? *far : m.S->step(w, groundY, m.dt, d < FEET, ground); if (auto* M = CastRiders::now()) { if (s.runs) M->mark(29, s.x, s.z, s.yaw); else if (s.child) { M->mark(22, s.x, s.z, s.yaw); if (s.skip > .5f) M->mark(26, s.x, s.z, s.yaw); if (m.cast.people[(size_t)s.person].is('R')) M->mark(27, s.x, s.z, s.yaw); } else if (!s.runs && s.v > .6) M->mark(23, s.x, s.z, s.yaw); else if (s.doing == 3 && s.v < .1) M->mark(25, s.x, s.z, s.yaw); } const double e = std::hypot(s.x - m.cx, s.z - m.cz); const float grow = (float)std::clamp((RANGE - e) / SOFT, 0., 1.);
  if (w.dog && grow > .02f && e < LOD_FAR && !w.chair) {      // the hand on the dog's lead is where geo/dogs.hpp has the lead's end (its HAND, in the walker's own frame)
    const auto& P = m.cast.people[(size_t)s.person]; geo::cast::Figure f; f.p = s.pose; f.j = s.joints; const float sg = w.dog->side > 0 ? 1.f : -1.f, k = (float)(.94 + (w.height - .9) * .5) / s.size; geo::cast::hold(P, f, sg > 0, {sg * .24f * k, .80f * k, .12f * k}, {sg * .1f, -.55f, .83f}, {-sg * .8f, -.4f, -.3f}, {sg * .4f, -.6f, -1}); f.j = geo::cast::Cast::place(P, f.p);
    m.put(s.person, m.lodOf(w.id, e), f.p, f.j, s.dress, s.x, s.y, s.z, s.yaw, s.size * grow, s.head, geo::cast::unit((uint32_t)w.id, 5), false, f.curl); m.carried(s.person, s.carry, (uint32_t)w.id, f.p, f.j, s.x, s.y, s.z, s.yaw, s.size * grow); return &s; }
  static const float GRIP[2] = {.95f, 0}; if (grow > .02f) { m.put(s.person, m.lodOf(w.id, e), s.pose, s.joints, s.dress, s.x, s.y, s.z, s.yaw, s.size * grow, s.head, geo::cast::unit((uint32_t)w.id, 5), false, geo::cast::inHand(s.carry) ? GRIP : nullptr); m.carried(s.person, s.carry, (uint32_t)w.id, s.pose, s.joints, s.x, s.y, s.z, s.yaw, s.size * grow); } return &s;
}
const geo::sim::Stroller* CastFleet::walk(const geo::sim::Walker& w, double groundY, const Ground& ground) { Impl& m = *I; if (!m.up || away(w.at.x, w.at.z) > gq::cfg().crowdRange + 5) return nullptr; return &m.S->step(w, groundY, m.dt, away(w.at.x, w.at.z) < FEET, ground); }
void CastFleet::setPosts(long key, const std::vector<geo::sim::StrollPost>& at) { I->postsAt[key] = at; if (at.empty()) I->postsAt.erase(key); if (I->S) I->S->setPosts(key, at); }
void CastFleet::setDinerSeats(long key, const std::vector<Seat>& s) { if (s.empty()) I->seats.erase(key); else I->seats[key] = s; I->satDirty = true; }
int CastFleet::mannequin(double x, double y, double z, double heading, uint32_t seed) {
  Impl& m = *I; if (!m.up) return 0; const char* STANCE[] = {"standa", "standb", "plaina", "wait", "slowa"}; int person = (int)(geo::cast::unit(seed, 1) * m.cast.town * .9999f); for (int n = 0; n < m.cast.town && geo::cast::retired(m.cast.people[(size_t)person]); n++) person = (person + 1) % m.cast.town; const auto& P = m.cast.people[(size_t)person]; int c = m.cast.clip(STANCE[(int)(geo::cast::unit(seed, 2) * 4.99f)]); if (c < 0) c = 0;
  Impl::Dummy d; d.person = person; d.p = m.cast.stand(P, c, geo::cast::unit(seed, 3)); d.j = geo::cast::Cast::place(P, d.p); d.d = geo::cast::dress(P, seed); d.x = x; d.y = y; d.z = z; d.heading = heading; m.dummies[m.nextDummy] = d; return m.nextDummy++;
}
void CastFleet::dropMannequins(const std::vector<int>& ids) { for (int i : ids) I->dummies.erase(i); }
void CastFleet::lineup(const Ground& ground) {
  static const char* line = std::getenv("GP_LINEUP"); Impl& m = *I; if (!line || !m.up) return; double q[6] = {0, 0, 0, 0, 7, 0}; std::sscanf(line, "%lf,%lf,%lf,%lf,%lf,%lf", q, q + 1, q + 2, q + 3, q + 4, q + 5);
    // (test) sixth number 1: rows about the eye, 6.5 m off: walkers with everything there is to carry ahead (+z, faces) and behind (backs), runners to both sides
    if (q[5] > 0) for (int row = 0; row < 4; row++) for (int k = 0; k < (int)q[4]; k++) { const bool run = row > 1; const int nr = (int)m.cast.people.size() - m.cast.sport; if (run && nr < 1) continue; const int w2 = run ? m.cast.sport + k % nr : ((int)q[3] + k * 7) % m.cast.town, what = run ? 0 : 1 + k % (geo::cast::CARRIES - 1); const uint32_t id = 40u + (uint32_t)k; const auto& B = m.cast.people[(size_t)w2];
      geo::cast::Pose bp = run ? geo::sim::Strollers::runner(m.cast, B, std::max({0, m.cast.clip("jog"), m.cast.clip("runa")}), .13f * k, 3.f) : m.cast.stand(B, std::max(0, m.cast.clip("plaina")), .13f * k); auto bj = geo::cast::Cast::place(B, bp); geo::cast::carryArm(B, bp, bj, what); auto bd = geo::cast::dress(B, id); if (run) geo::cast::sporty(bd, B, id);
      const double o = (k - (q[4] - 1) / 2) * .9, far = row & 1 ? -5 : 5, x = m.cx + (run ? far : o), z = m.cz + (run ? o : far), g = ground(x, z), yaw = run ? -M_PI / 2 : M_PI; static const float GR[2] = {.95f, 0}; m.put(w2, 0, bp, bj, bd, x, g, z, (float)yaw, 1, 1, .3f, false, geo::cast::inHand(what) ? GR : nullptr); m.carried(w2, what, id, bp, bj, x, g, z, (float)yaw, 1); }
}
void CastFleet::end(const Ground& ground) {
  Impl& m = *I; if (!m.up) return; const double t = nowMs(); m.S->end(); m.clock += m.dt;
  for (auto& kv : m.seats) if (!kv.second.empty() && kv.second[0].who < 0) { geo::cast::seatAll(m.cast, kv.second); m.satDirty = true; }
  static const char* line = std::getenv("GP_LINEUP"); if (line) {      // (test) "x,z,yaw,first,count": people standing in a row there, to look at from any distance
    double q[6] = {0, 0, 0, 0, 7, 0}; std::sscanf(line, "%lf,%lf,%lf,%lf,%lf,%lf", q, q + 1, q + 2, q + 3, q + 4, q + 5);      /* (a sixth number: 1 walkers with everything there is to carry, 2 runners) */ 
    for (int k = 0; k < (int)q[4]; k++) { const int who = ((int)q[3] + k * 7) % (int)m.cast.people.size(); const auto& P = m.cast.people[(size_t)who]; const double o = (k - (q[4] - 1) / 2) * .62, x = q[0] + std::cos(q[2]) * o, z = q[1] - std::sin(q[2]) * o; if (q[5] > 0) continue;
      const auto p = m.cast.stand(P, std::max(0, m.cast.clip("standa")), .1f * k); m.put(who, m.lodOf(-1000 - k, away(x, z)), p, geo::cast::Cast::place(P, p), geo::cast::dress(P, 40u + (uint32_t)k), x, ground(x, z), z, (float)q[2], 1, 1, .3f, false); } }
  if (!m.seats.empty() || !m.sat.empty()) {      // the cafes' guests and people on benches: the nearest seats, picked again as the eye moves on
    if (m.satDirty || std::hypot(m.cx - m.satX, m.cz - m.satZ) > 4) { m.satDirty = false; m.satX = m.cx; m.satZ = m.cz; m.sat.clear(); for (auto& kv : m.seats) for (auto& s : kv.second) if (const double d = std::hypot(s.x - m.cx, s.z - m.cz); d < gq::cfg().cafeDinerRange) m.sat.push_back({d, s}); std::sort(m.sat.begin(), m.sat.end(), [](auto& a, auto& b) { return a.first < b.first; }); if (m.sat.size() > (size_t)std::clamp(gq::cfg().cafeDinerMax, 0, SITTERS)) m.sat.resize((size_t)std::clamp(gq::cfg().cafeDinerMax, 0, SITTERS)); }
    for (auto& q : m.sat) { const Seat& s = q.second; const uint32_t id = geo::cast::seatId(s); const int who = s.who; if (who < 0) continue; const auto& P = m.cast.people[(size_t)who];
      const double e = std::hypot(s.x - m.cx, s.z - m.cz); if (e > gq::cfg().cafeDinerRange) continue; if (auto* M = CastRiders::now()) M->mark(24, s.x, s.z, (float)s.yaw); geo::cast::Placed j; const auto p = geo::cast::sit(m.cast, P, s, id, m.clock, j); m.put(who, e < LOD_NEAR ? 0 : e < LOD_FAR ? 1 : 2, p, j, geo::cast::dress(P, id), s.x, s.onGround ? ground(s.x, s.z) + .15 : s.y, s.z, (float)s.yaw, 1, 1, geo::cast::unit(id, 9), false); }
    m.st.diners = (int)m.sat.size(); }
  for (auto& kv : m.dummies) { auto& d = kv.second; const double e = std::hypot(d.x - m.cx, d.z - m.cz); if (e < 60) m.put(d.person, Impl::levelAt(e), d.p, d.j, d.d, d.x, d.y, d.z, (float)d.heading, 1, 1, 0, true); }
  if (m.row) { Ref<Image> im = Image::create_from_data(COLS, m.rows, false, Image::FORMAT_RGBAF, m.poseBuf); m.poseTex->update(im); }
  for (auto& b : m.batches) { if (b.n) { b.mm->set_buffer(b.buf); b.mm->set_custom_aabb(AABB(b.lo, b.hi - b.lo)); b.mm->set_visible_instance_count(b.n); } if ((b.n > 0) != (b.shown > 0)) b.node->set_visible(b.n > 0); b.shown = b.n; }
  if (m.lods.size() > 2000) m.lods.clear(); m.spent += nowMs() - t; m.st.ms = m.spent; m.sum += m.spent; m.frames++; if (m.frames > 120) m.st.msMost = std::max(m.st.msMost, m.spent);
  static const bool log = std::getenv("GP_CROWDLOG") != nullptr; if (log) { static double sum = 0, most = 0; static int n = 0; sum += m.spent; most = std::max(most, m.spent); if (++n == 300) { String near; for (bool tb : {true, false}) { const Seat* q = nullptr; double e = 1e9; int k = 0; for (auto& kv : m.seats) for (auto& z : kv.second) if (z.table == tb) { k++; if (const double f = std::hypot(z.x - m.cx, z.z - m.cz); f < e) { e = f; q = &z; } } if (q) near += String(tb ? ", cafe seats " : ", bench seats ") + String::num_int64(k) + " (x=" + String::num(q->x, 1) + " z=" + String::num(q->z, 1) + " yaw " + String::num(q->yaw, 1) + ")"; }
    UtilityFunctions::print(String("cast: ") + String::num_int64(m.st.drawn) + " drawn, " + String::num(sum / n, 2) + " ms a frame, most " + String::num(most, 2) + ", touched " + String::num_int64(m.S->shoves) + ", dodged " + String::num_int64(m.S->dodges) + ", guests " + String::num_int64(m.st.diners) + near); sum = most = 0; n = 0; } }
}
}  // namespace cityport
