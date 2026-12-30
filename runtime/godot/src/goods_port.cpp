// goods_port.cpp — see goods_port.h
#include "ground_port.h"
#include "goods_port.h"
#include "tex_compress.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <set>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include "../../geo/city_data.hpp"
#include "../../geo/green_places.hpp"
#include "../../geo/shop_goods.hpp"
#include "../../geo/props.hpp"
#include "../../geo/sign_scripts.hpp"
#include "../../geo/signs.hpp"

namespace gp {
using namespace godot; namespace gg = geo::goods;
namespace {
TUNE(double, GOODS_NEAR, 13); TUNE(double, GOODS_NEAR_BIG, 20); TUNE(double, GOODS_FAR, 170); TUNE(double, CARD_FAR, 32);   // m from the camera: every fruit; stands, rails, books in full; anything; the price cards
constexpr int STRIDE = 16, SCRIPTS = 2000;   // SCRIPTS: not goods but the shops' second lines (geo/sign_scripts.hpp)
bool flag(const char* n) { const char* e = std::getenv(n); return e && *e && std::string(e) != "0"; }
double nearOf(int k) { return k >= gg::BOARD || k <= gg::SHELF_WOOD || k == gg::STEPS || k == gg::BOOKS || k == gg::SPINNER || k == gg::RAIL ? GOODS_NEAR_BIG : GOODS_NEAR; }
double farOf(int k) { return k == gg::CARD || k == gg::SLATE ? CARD_FAR : GOODS_FAR; }
Ref<ArrayMesh> meshOf(const geo::fine::Piece& b) {   // the surface and its colour, or the vertex's own two numbers and the light that gets there, in the vertex colour
  const int64_t n = (int64_t)b.v.size(); PackedVector3Array P, N; PackedColorArray C; PackedInt32Array I; P.resize(n); N.resize(n); C.resize(n); I.resize((int64_t)b.i.size());
  for (int64_t i = 0; i < n; i++) { const auto& q = b.v[(size_t)i]; const auto& l = b.looks[q.mat]; const bool own = l.r < 0; P.set(i, Vector3(q.p[0], q.p[1], q.p[2])); N.set(i, Vector3(q.n[0], q.n[1], q.n[2])); C.set(i, Color((float)l.surface / 255.f, own ? q.axle[0] : l.r, own ? q.axle[1] : l.g, l.b)); }
  for (size_t i = 0; i < b.i.size(); i++) I.set((int64_t)i, (int32_t)b.i[i]);
  Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_COLOR] = C; a[Mesh::ARRAY_INDEX] = I; Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); return m;
}
const geo::fine::Piece& farPiece(int kind) { static std::mutex mu; static std::map<int, geo::fine::Piece> q; std::lock_guard<std::mutex> l(mu); auto it = q.find(kind); if (it == q.end()) it = q.emplace(kind, gg::build(kind, false)).first; return it->second; }
Ref<Image> boardPage; std::once_flag boardOnce;   // the boards' faces: read on the worker, handed over by the first node
Ref<ShaderMaterial> material() { static Ref<ShaderMaterial> m; if (!m.is_valid()) { m.instantiate(); m->set_shader(ResourceLoader::get_singleton()->load("res://shaders/port/goods.gdshader")); if (boardPage.is_valid()) m->set_shader_parameter("boards", ImageTexture::create_from_image(boardPage)); } return m; }
Ref<ArrayMesh> nearMesh(int kind) { static std::map<int, Ref<ArrayMesh>> q; Ref<ArrayMesh>& m = q[kind]; if (!m.is_valid()) m = meshOf(gg::build(kind, true)); return m; }
Ref<MultiMesh> many(const Ref<ArrayMesh>& mesh, int n) { Ref<MultiMesh> mm; mm.instantiate(); mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_use_custom_data(true); mm->set_mesh(mesh); mm->set_instance_count(n); return mm; }
Ref<Image> scriptPage; std::once_flag scriptOnce;   // read on the worker, handed over by the first node
Ref<ShaderMaterial> scriptMaterial() { static Ref<ShaderMaterial> m; if (!m.is_valid()) { m.instantiate(); m->set_shader(ResourceLoader::get_singleton()->load("res://shaders/port/sign-scripts.gdshader")); if (scriptPage.is_valid()) m->set_shader_parameter("page", ImageTexture::create_from_image(scriptPage)); scriptPage = Ref<Image>(); } return m; }
}  // namespace

void scriptsHere(const std::string& root, const std::string& city, bool upright) {
  std::call_once(scriptOnce, [&] { geo::sign_scripts::where() = {root, city, upright}; if (!geo::sign_scripts::lib().ok) return; scriptPage = tc::load(root + "/runtime/assets/signs/scripts.png", false); if (scriptPage.is_valid()) scriptPage->generate_mipmaps(); });
}
void scriptLine(geo::MeshBuilder& lines, const geo::DrawnWall& d, const geo::shop_wish::Span& s) {
  const auto q = geo::signs::wallFrame(d); if (geo::sign_scripts::lay(lines, s, d.ax, d.az, q.ux, q.uz, q.nx, q.nz, d.base) && flag("GP_GOODSLOG")) std::fprintf(stderr, "SCRIPT x=%.1f z=%.1f %s\n", d.ax + q.ux * s.sign.t, d.az + q.uz * s.sign.t, geo::sign_scripts::of(s)->text.c_str());
}
void scriptPart(geo::MeshBuilder& lines, const std::string& key, TileGround& out) {
  if (!lines.indices.empty()) { Part p; p.name = "goods:" + key + ":scripts"; p.mat = "goods"; p.tag = "solid"; p.pri = SCRIPTS; p.d = pack(lines, false); p.nv = p.d.P.size(); p.nt = p.d.I.size() / 3; p.mesh = toMesh(p.d, false); p.d = PackedMesh(); p.mm.instantiate(); p.mm->set_transform_format(MultiMesh::TRANSFORM_3D); p.mm->set_mesh(p.mesh); p.mm->set_instance_count(1); p.mm->set_instance_transform(0, Transform3D()); p.ninst = 1; out.parts.push_back(std::move(p)); }
}
void GoodsBuilder::tile(const geo::CityData& cd, geo::City& city, const std::string& root, const std::string& key, int tx, int tz, const std::map<double, std::vector<geo::DrawnWall>>& walls, TileGround& out) {
  static const bool off = flag("GP_NOGOODS"), log = flag("GP_GOODSLOG"); if (off) return;
  std::call_once(boardOnce, [&] { if (cd.profile->words->pictures.boards.empty()) return; boardPage = tc::load(root + "/runtime/assets/signs/boards-" + cd.profile->words->pictures.boards + ".png", false); if (boardPage.is_valid()) boardPage->generate_mipmaps(); });
  bool any = false; for (const auto& w : walls) for (const auto& d : w.second) any = any || !d.spans.empty(); if (!any) return;
  const geo::TileData* own = cd.tileAt(key); if (!own) return;
  std::vector<geo::PackedEdge> edges; std::vector<const geo::PackedEdge*> refs; std::set<double> once;
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const geo::TileData* t = cd.tileAt(geo::tileKeyStr(tx + dx, tz + dz))) for (const geo::PackedEdge& e : t->edges) if (once.insert(e.id).second) { edges.push_back(e); refs.push_back(&e); }
  geo::Terrain& te = *city.terrain; const auto ground = [&te](double x, double z) { return te.heightAt(x, z) + 0.15; }; const gg::Streets st(edges); const geo::Profile& place = *cd.profile; const int propSet = geo::props::setNamed(place.furnitureSet.props); const bool market = place.shops.outside.market;
  std::vector<std::array<double, 3>> there; if (furn::on() && !flag("GP_NOGREENS")) for (const auto& m : geo::greens::places(*own, refs, [&te](double x, double z) { return te.heightAt(x, z); }).marks) if (m.kind < geo::fine::GREEN + geo::greens::WEED) there.push_back({m.x, m.z, .3});   // the pots before the shops (terraces_port.cpp stands them there by the same rule)
  const auto taken = [&](double x, double z, double r) { for (const auto& q : there) if (std::hypot(q[0] - x, q[1] - z) < r + q[2]) return true; return false; };
  gg::Laid L; 
  for (const auto& w : walls) for (const auto& d : w.second) { if (d.spans.empty() || d.len < 1) continue; const auto q = geo::signs::wallFrame(d); const gg::Site s{d.ax, d.az, q.ux, q.uz, q.nx, q.nz}; for (const auto& sp : d.spans) { const size_t n0 = L.marks.size(); const int fruit0 = L.fruit, flower0 = L.flowers; gg::before(sp, s, st, place, ground, taken, L);
    if (!sp.shut && sp.d1 > sp.d0 && !flag("GP_NOPROPS")) { namespace pr = geo::props; const double yaw = std::atan2(q.nx, q.nz), h = geo::boulders::hash(sp.t0 + d.ax, d.az, 41), g = geo::boulders::hash(sp.t0 + d.ax, d.az, 43); const auto at = [&](double t, double o) { return std::array<double, 2>{d.ax + q.ux * t + q.nx * o, d.az + q.uz * t + q.nz * o}; };   // geo/props.hpp: a crate or a pail of ours before the stand, or a pair of pots at the door
      bool fruit = false, flowers = false; fruit = L.fruit > fruit0; flowers = L.flowers > flower0;   // (the stand is there: goods knows the trades by its own list)
      const auto set = [&](const pr::Model& m, double t, double out_) { const auto p = at(t, out_); if (taken(p[0], p[1], m.radius + .1)) return; const double y = ground(p[0], p[1]); pr::put(out.boulders, m, p[0], y, p[1], yaw); out.posts.push_back({(float)p[0], (float)p[1], (float)m.radius}); there.push_back({p[0], p[1], m.radius}); };
      const auto deep = [&](double t) { const auto p = at(t, 0); return st.room(p[0], p[1], q.nx, q.nz, 4); };
      static thread_local std::string of; static thread_local std::map<std::string, int> seen; if (of != key) { of = key; seen.clear(); }
      const auto one = [&](const std::vector<const pr::Model*>& v, double t, double o) -> const pr::Model* { const auto p = at(t, o); const pr::Model* m = pr::once(v, p[0], p[1], g, seen); if (m) pr::taken(*m, p[0], p[1], seen); return m; };
      if (fruit || flowers) { const auto v = pr::here(fruit ? pr::CRATE : pr::FLOWERS, propSet); int n = 0; if (h < pr::PROP_CRATES) for (int k = 0; k < 9 && n < 2; k++) { const double t = (k % 2 ? sp.d1 + .55 + .31 * (k - 1) : sp.d0 - .55 - .31 * k), o = std::max(0., sp.out) + 1.35; if (t < sp.t0 + .3 || t > sp.t1 - .3 || deep(t) < 2.5) continue; const auto p = at(t, o); if (taken(p[0], p[1], .4)) continue; if (const pr::Model* m = one(v, t, o)) { set(*m, t, o); n++; } else break; } if (log) std::fprintf(stderr, "CRATES %s h=%.2f laid %d deep %.1f %.1f\n", fruit ? "fruit" : "flowers", h, n, deep(sp.d0), deep(sp.d1)); }
      else if (L.marks.size() == n0 && h < pr::PROP_SHOP && deep(sp.d0) > 2.6) { auto v = pr::here(pr::POT, propSet); v.erase(std::remove_if(v.begin(), v.end(), [](const pr::Model* m) { return m->radius >= .5; }), v.end()); if (const pr::Model* m = one(v, sp.d0, 0)) for (double t : {sp.d0 - .15 - m->radius, sp.d1 + .15 + m->radius}) set(*m, t, std::max(0., sp.out) + .12 + m->radius); } } if (log && L.marks.size() > n0) std::fprintf(stderr, "GOODS %s/%s x=%.1f z=%.1f out=%.0f %zu\n", sp.trade.c_str(), sp.kind.c_str(), L.marks[n0].x, L.marks[n0].z, std::atan2(q.nx, q.nz) * 57.2958, L.marks.size() - n0); } }
  if (log) std::fprintf(stderr, "[goods] %s: fruit %d flowers %d books %d cards %d clothes %d bread %d wine %d of %d wanted, %d places too narrow\n", key.c_str(), L.fruit, L.flowers, L.books, L.cards, L.clothes, L.bread, L.wine, L.wanted, L.narrow);
  if (log && !L.tight.empty()) { std::fprintf(stderr, "[goods] %s room:", key.c_str()); for (double q : L.tight) std::fprintf(stderr, " %.1f", q); std::fprintf(stderr, "\n"); }
  for (const auto& p : L.posts) out.posts.push_back({(float)p.x, (float)p.z, (float)p.r});
  std::vector<geo::fine::Mark> greens; std::map<int, std::vector<const geo::fine::Mark*>> by; for (const auto& m : L.marks) if (gg::is(m.kind)) by[m.kind].push_back(&m); else greens.push_back(m);
  if (!greens.empty()) addFurniture(out, "goods:" + key, std::move(greens));
  for (const auto& [kind, v] : by) {
    const geo::fine::Piece& b = farPiece(kind); Part p; p.name = "goods:" + key + ":" + std::to_string(kind - gg::FIRST); p.mat = "goods"; p.tag = "solid"; p.pri = kind; p.mesh = meshOf(b); p.mm = many(p.mesh, (int)v.size()); p.ninst = (int64_t)v.size(); p.nv = (int64_t)b.v.size(); p.nt = (int64_t)b.i.size() / 3;
    PackedFloat32Array buf; buf.resize((int64_t)v.size() * STRIDE); float* d = buf.ptrw(); const auto bits = [](double x, int n) { return std::floor(std::min(1.0, std::max(0.0, x)) * n + .5); };
    for (const auto* q : v) { const double c = std::cos(q->yaw), s = std::sin(q->yaw), w = q->wide; const float t[STRIDE] = {(float)(c * w), 0, (float)(s * w), (float)q->x, 0, (float)q->tall, 0, (float)q->y, (float)(-s * w), 0, (float)(c * w), (float)q->z, (float)q->a[0], (float)q->a[1], (float)q->a[2], (float)(bits(q->b[0], 31) * 2048 + bits(q->b[1], 63) * 32 + bits(q->b[2], 31))}; std::memcpy(d, t, sizeof t); d += STRIDE; }
    p.mm->set_buffer(buf); out.parts.push_back(std::move(p));
  }
}
namespace goods { Node3D* node(const Ref<MultiMesh>& far, int kind, const String& name) { if (kind == SCRIPTS) { MultiMeshInstance3D* q = memnew(MultiMeshInstance3D); q->set_name(name); q->set_multimesh(far); q->set_material_override(scriptMaterial()); return q; } GoodsField* f = memnew(GoodsField); f->set_name(name); f->setup(far, kind); return f; } }
}  // namespace gp

namespace godot {
void GoodsField::setup(const Ref<MultiMesh>& far, int k) {
  kind = k; count = far->get_instance_count(); all = far->get_buffer(); farM = gp::many(far->get_mesh(), count); farM->set_buffer(all); isNear.assign((size_t)count, 0); farN = memnew(MultiMeshInstance3D); farN->set_name("far"); farN->set_multimesh(farM); farN->set_material_override(gp::material()); add_child(farN);
  const float* d = all.ptr(); double x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18; for (int i = 0; i < count; i++) { const double x = d[i * gp::STRIDE + 3], z = d[i * gp::STRIDE + 11]; x0 = std::min(x0, x); x1 = std::max(x1, x); z0 = std::min(z0, z); z1 = std::max(z1, z); } cx = (x0 + x1) / 2; cz = (z0 + z1) / 2; reach = std::hypot(x1 - x0, z1 - z0) / 2; set_process(true);
}
void GoodsField::_process(double) {
  Camera3D* cam = get_viewport() ? get_viewport()->get_camera_3d() : nullptr; if (!cam || !count) return; const Vector3 e = cam->get_global_position(); const double x = e.x, z = -e.z; if (std::hypot(x - lastX, z - lastZ) < wait) return; lastX = x; lastZ = z;   // (the camera stands in the engine's frame, the goods in the city's)
  const double far = std::hypot(x - cx, z - cz) - reach, R = gp::nearOf(kind), F = gp::farOf(kind); farN->set_visible(far < F); wait = far > R ? std::max(.25, std::min(far - R, std::fabs(far - F))) : .25; if (far > R && !any) return;
  const float* d = all.ptr(); bool changed = false; int n = 0; for (int i = 0; i < count; i++) { const uint8_t q = std::hypot(d[i * gp::STRIDE + 3] - x, d[i * gp::STRIDE + 11] - z) < R; changed |= q != isNear[(size_t)i]; isNear[(size_t)i] = q; n += q; } if (!changed) return; any = n > 0;
  if (!nearN) { nearM = gp::many(gp::nearMesh(kind), count); nearN = memnew(MultiMeshInstance3D); nearN->set_name("near"); nearN->set_multimesh(nearM); nearN->set_material_override(gp::material()); add_child(nearN); }
  const size_t row = gp::STRIDE * sizeof(float); PackedFloat32Array a, b; a.resize((int64_t)count * gp::STRIDE); b.resize((int64_t)count * gp::STRIDE); float *pa = a.ptrw(), *pb = b.ptrw(); std::memset(pa, 0, (size_t)count * row); std::memset(pb, 0, (size_t)count * row); int na = 0, nb = 0; for (int i = 0; i < count; i++) std::memcpy(isNear[(size_t)i] ? pa + gp::STRIDE * na++ : pb + gp::STRIDE * nb++, d + i * gp::STRIDE, row);
  nearM->set_buffer(a); nearM->set_visible_instance_count(na); farM->set_buffer(b); farM->set_visible_instance_count(nb); nearN->set_visible(na > 0);
}
}  // namespace godot
