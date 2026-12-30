// furniture_port.cpp — see furniture_port.h
#include "mem_cap.hpp"
#include "furniture_port.h"
#include "../../geo/landmarks/models.hpp"
namespace geo { using Rgb = std::array<double, 3>; }   // (as bridge_structures.hpp has it: letters3d.hpp needs it)
#include "../../geo/letters3d.hpp"
#include "furniture_fine.hpp"
#include "greens.hpp"
#include "quality.h"
#include <functional>
#include "tex_compress.h"
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/viewport.hpp>

using namespace godot;
namespace furn {
TUNE(double, FURN_NEAR, 18); TUNE(double, FURN_NEAR_BIG, 28); TUNE(double, FURN_NEAR_TALL, 45); TUNE(double, FURN_FAR, 420); TUNE(double, DISH_NEAR, 7); TUNE(double, DISH_FAR, 45);   // m from the camera: small pieces in full; benches, shelters, planters, boxes in full; nothing at all beyond
bool on() { static const bool q = [] { const char* e = std::getenv("GP_OLDFURN"); return !(e && *e && std::string(e) != "0"); }(); return q; }
TUNE(double, GREEN_NEAR, 9); TUNE(double, GREEN_FAR, 75);   // the scanned plants: in full, at all
static bool isGreen(int k) { return k >= geo::fine::GREEN && k < geo::fine::GARAGE_DOOR; }
static bool isDish(int k) { return k >= geo::fine::DISH && k < geo::fine::NEWS_LOW; }
TUNE(double, POTS_CLOSE, 8); TUNE(double, POTS_NEAR, 20); TUNE(double, POTS_FAR, 110);   // the pots and plants of geo/pots_fine.hpp: in full (300 and 800 triangles), middling (200), at all (80)
static bool isPot(int k) { return k >= geo::fine::POT && k < geo::fine::PLANT + geo::fine::pot::PLANTS_N; }
TUNE(double, TURF_FULL, 14); TUNE(double, TURF_FAR, 48); TUNE(double, TURF_DENSITY, 1); TUNE(double, TURF_NEAR, 9);   // m: the lawns' borders: all of them, none beyond, fewer and fewer between; share of the pieces drawn at all; blade by blade
TUNE(double, EDGING_FULL, 30);   // m: the stone strips between lawn and paving stand unbroken so far
static bool isTurf(int k) { return k == geo::fine::TURF_EDGE || k == geo::fine::TURF_EDGE_B; }
static bool thinned(float x, float z, double e, bool edging = false) { if (edging && e < EDGING_FULL) return false;  const double q = std::sin(x * 12.9898 + z * 78.233) * 43758.5453, h = q - std::floor(q); return h >= TURF_DENSITY * std::min(1., std::max(0., (TURF_FAR - e) / std::max(1., TURF_FAR - TURF_FULL))); }
static bool isBed(int k) { return k == geo::fine::FENCE + geo::fence::BED_IRON || k == geo::fine::FENCE + geo::fence::BED_ARCS; }   // the low iron round street trees
static bool isFence(int k) { return k >= geo::fine::FENCE && k < geo::fine::WORKS; }
TUNE(double, BED_SINK, 1.5); TUNE(double, BED_FADE, 8);   // m over which the bars sink into the lower rail; over which the whole fence sinks into the ground
static double nearOf(int k) { using namespace geo::fine; return isBed(k) ? gq::cfg().bedBars : isFence(k) ? gq::cfg().fenceNear : k == PLAN ? -1e9 : isTurf(k) ? TURF_NEAR : k >= POT && k < SIGNAL_SLIM_L ? POTS_NEAR : k == PLAN ? -1e9 : k >= CONTAINER && k <= YARD_MAST ? FURN_NEAR_TALL : isGreen(k) ? GREEN_NEAR : (k >= SIGNAL_SLIM && k <= SIGNAL_HEAD) || (k >= SIGNAL_SLIM_L && k <= SIGNAL_US_MAST_L) ? FURN_NEAR_TALL : k == STOOP_IRON || k == STOOP_WOOD || k == PORTE || k >= GARAGE_DOOR || k == LAMP_COLUMN || k == LANTERN || k == CABINET_DOUBLE || k == CABINET_SINGLE ? FURN_NEAR_BIG : k >= LETTER_BOX && k <= SCRAPER ? 9.0 : k == BOULEVARD_BENCH || k == DOWNTOWN_BENCH || k == BOULEVARD_SHELTER || k == DOWNTOWN_SHELTER || (k >= PLANTER && k < CAGE_BIN) || k == DOWNTOWN_BIN || k == BIG_BELLY || k == USPS_BOX || k == HORODATEUR || k == POSTE_BOX || k == CANNON ? FURN_NEAR_BIG : isDish(k) ? DISH_NEAR : k == BILLBOARD || k == RUGBY || k == GRIDIRON ? FURN_NEAR_TALL : (k >= PICNIC && k <= SENIOR) || k == SANISETTE || (k >= TREE_GUARD && k <= NET_POST && k != SPRING_RIDER) ? FURN_NEAR_BIG : FURN_NEAR; }
static bool isTiny(int k) { using namespace geo::fine; return (k >= LETTER_BOX && k <= SCRAPER) || (k >= COVER_CROSSED && k <= GULLY); }   // (what nobody sees from across a square)
TUNE(double, TINY_FAR, 70); TUNE(double, DOOR_FAR, 220);
TUNE(double, PLAN_FAR, 45); TUNE(double, LAND_FAR, 900);
TUNE(double, WORKS_FAR, 190);
static double farOf(int k) { return isBed(k) ? gq::cfg().bedFar : k == PLAN ? PLAN_FAR : k >= geo::fine::WORKS ? WORKS_FAR : isTurf(k) ? TURF_FAR : k >= geo::fine::POT ? POTS_FAR : k == PLAN ? PLAN_FAR : k >= geo::fine::CONTAINER && k <= geo::fine::YARD_MAST ? LAND_FAR : isGreen(k) ? GREEN_FAR : isDish(k) ? DISH_FAR : k >= geo::fine::GARAGE_DOOR ? DOOR_FAR : isTiny(k) ? TINY_FAR : k >= geo::fine::FRONT_DOOR && k <= geo::fine::DOOR_BUSH ? DOOR_FAR : FURN_FAR; }
static Ref<ArrayMesh> meshAll(const PackedVector3Array& P, const PackedVector3Array& N, const PackedColorArray& C, const geo::fine::Piece& b) { PackedInt32Array I; I.resize((int64_t)b.i.size()); for (size_t i = 0; i < b.i.size(); i++) I.set((int64_t)i, (int32_t)b.i[i]); Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_COLOR] = C; a[Mesh::ARRAY_INDEX] = I; Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); return m; }   // (nothing but glass: as it was)
static Ref<ArrayMesh> meshOf(const geo::fine::Piece& b, bool cut = false) {   // the surface and its colour in the vertex colour; clear glass is the mesh's second surface (street-glass.gdshader)
  const int64_t n = (int64_t)b.v.size(); PackedVector3Array P, N; PackedColorArray C; PackedInt32Array I; P.resize(n); N.resize(n); C.resize(n); I.resize((int64_t)b.i.size());
  for (int64_t i = 0; i < n; i++) { const auto& q = b.v[(size_t)i]; const auto& l = b.looks[q.mat]; P.set(i, Vector3(q.p[0], q.p[1], q.p[2])); N.set(i, Vector3(q.n[0], q.n[1], q.n[2])); C.set(i, Color((float)l.surface / 255.f, l.r, l.g, l.b)); } int64_t ni = 0; std::vector<uint32_t> G; for (size_t i = 0; i + 2 < b.i.size(); i += 3) { const bool g = b.looks[b.v[b.i[i]].mat].surface == geo::fine::CLEAR; for (int j = 0; j < 3; j++) if (g) G.push_back(b.i[i + j]); else I.set(ni++, (int32_t)b.i[i + j]); } if (!ni) return meshAll(P, N, C, b); I.resize(ni);
  Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_COLOR] = C; a[Mesh::ARRAY_INDEX] = I; if (cut) { PackedVector2Array U; U.resize(n); for (int64_t i = 0; i < n; i++) U.set(i, Vector2(b.v[(size_t)i].axle[0], b.v[(size_t)i].axle[1])); a[Mesh::ARRAY_TEX_UV] = U; } Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); if (G.empty()) return m;
  PackedVector3Array gp, gn; PackedColorArray gc; PackedInt32Array gi; std::map<uint32_t, int32_t> at; gi.resize((int64_t)G.size()); for (size_t i = 0; i < G.size(); i++) { const auto q = at.emplace(G[i], (int32_t)at.size()); if (q.second) { gp.push_back(P[(int64_t)G[i]]); gn.push_back(N[(int64_t)G[i]]); gc.push_back(C[(int64_t)G[i]]); } gi.set((int64_t)i, q.first->second); }
  Array g; g.resize(Mesh::ARRAY_MAX); g[Mesh::ARRAY_VERTEX] = gp; g[Mesh::ARRAY_NORMAL] = gn; g[Mesh::ARRAY_COLOR] = gc; g[Mesh::ARRAY_INDEX] = gi; m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, g); return m;
}
static Ref<ArrayMesh> greenMesh(int kind, int level) {   // geo/greens.hpp; the layer and whether it is cut in the vertex colour
  const auto& L = geo::greens::lib(); Ref<ArrayMesh> m; if (!L.ok || geo::memcap::tiny || kind - geo::fine::GREEN >= (int)L.items.size()) return m; const auto& l = L.items[(size_t)(kind - geo::fine::GREEN)].level[level]; PackedVector3Array P, N; PackedVector2Array U; PackedColorArray C; PackedInt32Array I; P.resize(l.nv); N.resize(l.nv); U.resize(l.nv); C.resize(l.nv); I.resize(l.ni);
  for (uint32_t i = 0; i < l.nv; i++) { const auto& q = L.v[l.base + i]; P.set(i, Vector3(q.x, q.y, q.z)); N.set(i, Vector3(q.n[0] / 127.f, q.n[1] / 127.f, q.n[2] / 127.f)); U.set(i, Vector2(q.u / 32767.f, q.v / 32767.f)); C.set(i, Color((float)q.layer / 255.f, L.cut[q.layer] ? 1.f : 0.f, 0, 1)); } for (uint32_t i = 0; i < l.ni; i++) I.set(i, L.i[l.first + i]);
  Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_COLOR] = C; a[Mesh::ARRAY_INDEX] = I; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); return m;
}
static std::vector<Ref<Image>> greenPages[2];
static void greenPictures() {   // on a worker, once: the main thread only hands them to the card
  static std::once_flag f; std::call_once(f, [] { const auto& L = geo::greens::lib(); if (!L.ok || geo::memcap::tiny) return; for (int k = 0; k < 2; k++) { const Ref<Image> im = gp::dfImage(geo::greens::root() + "/runtime/assets/greens/greens-" + (k ? "n" : "c") + ".png");   // (not tc::load: its picture is compressed, and cannot be cut into layers)
    if (im.is_null()) return; im->convert(Image::FORMAT_RGBA8); const PackedByteArray d = im->get_data(); const int w = im->get_width(); const int64_t one = (int64_t)w * w * 4;
    for (int i = 0; i < L.layers && (i + 1) * one <= d.size(); i++) { PackedByteArray e; e.resize(one); std::memcpy(e.ptrw(), d.ptr() + i * one, (size_t)one); Ref<Image> q = Image::create_from_data(w, w, false, Image::FORMAT_RGBA8, e); q->generate_mipmaps(); greenPages[k].push_back(q); } } });
}
static Ref<ShaderMaterial> greenMaterial() { static Ref<ShaderMaterial> m; if (!m.is_valid()) { m.instantiate(); m->set_shader(ResourceLoader::get_singleton()->load("res://shaders/port/greens.gdshader")); for (int k = 0; k < 2; k++) { TypedArray<Ref<Image>> a; for (const auto& q : greenPages[k]) a.push_back(q); Ref<Texture2DArray> t; t.instantiate(); if (!greenPages[k].empty() && t->create_from_images(a) == OK) m->set_shader_parameter(k ? "grN" : "grC", t); greenPages[k].clear(); } } return m; }
static const geo::fine::Piece& farPiece(int kind) { geo::fine::EDGING_LOW = !gq::cfg().litter; static std::mutex mu; static std::map<int, geo::fine::Piece> q; std::lock_guard<std::mutex> l(mu); auto it = q.find(kind); if (it == q.end()) { geo::fine::Piece m(false); if (!(isFence(kind) && gq::cfg().fencePlain && geo::fence::plain(m, kind - geo::fine::FENCE))) m = geo::fine::build(kind, false); it = q.emplace(kind, std::move(m)).first; } return it->second; }
void parts(const std::vector<geo::fine::Mark>& marks, const std::function<void(int, Ref<ArrayMesh>, Ref<MultiMesh>, int64_t, int64_t)>& make) {
  std::map<int, std::vector<const geo::fine::Mark*>> by; for (const auto& q : marks) if (q.kind >= 0 && q.kind < geo::fine::KINDS) by[q.kind].push_back(&q);
  for (auto& [kind, v] : by) {
    static const geo::fine::Piece none(false); const bool gr = isGreen(kind); if (gr) greenPictures(); const geo::fine::Piece& b = gr ? none : farPiece(kind); Ref<ArrayMesh> mesh = gr ? greenMesh(kind, 1) : meshOf(b, isPot(kind)); if (mesh.is_null()) continue; const auto* gl = gr ? &geo::greens::lib().items[(size_t)(kind - geo::fine::GREEN)].level[1] : nullptr; Ref<MultiMesh> mm; mm.instantiate(); mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_use_custom_data(true); mm->set_mesh(mesh); mm->set_instance_count((int32_t)v.size());
    PackedFloat32Array buf; buf.resize((int64_t)v.size() * 16); float* d = buf.ptrw(); for (const auto* q : v) { const double c = std::cos(q->yaw), s = std::sin(q->yaw); const auto bits = [](double x, int n) { return std::floor(std::min(1.0, std::max(0.0, x)) * n + .5); }; const double w = q->wide; const float t[16] = {(float)(c * w), 0, (float)(s * w), (float)q->x, (float)(q->upX * w), (float)q->tall, (float)(q->upZ * w), (float)q->y, (float)(-s * w), 0, (float)(c * w), (float)q->z, (float)q->a[0], (float)q->a[1], (float)q->a[2], (float)(bits(q->b[0], 31) * 2048 + bits(q->b[1], 63) * 32 + bits(q->b[2], 31))}; std::memcpy(d, t, sizeof t); d += 16; }
    mm->set_buffer(buf); make(kind, mesh, mm, gl ? gl->nv : (int64_t)b.v.size(), gl ? gl->ni / 3 : (int64_t)b.i.size() / 3);
  }
}
void plan(const geo::fine::Piece& b, double x, double z, const std::function<void(int, Ref<ArrayMesh>, Ref<MultiMesh>, int64_t, int64_t)>& make) {   // one piece in the city's frame, about x z: it stands once
  if (b.i.empty()) return; geo::fine::Piece q = b; for (auto& v : q.v) { v.p[0] -= (float)x; v.p[2] -= (float)z; } Ref<ArrayMesh> mesh = meshOf(q); Ref<MultiMesh> mm; mm.instantiate(); mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_use_custom_data(true); mm->set_mesh(mesh); mm->set_instance_count(1);
  const float t[16] = {1, 0, 0, (float)x, 0, 1, 0, 0, 0, 0, 1, (float)z, 1, 1, 1, 0}; PackedFloat32Array buf; buf.resize(16); std::memcpy(buf.ptrw(), t, sizeof t); mm->set_buffer(buf); make(PLAN, mesh, mm, (int64_t)b.v.size(), (int64_t)b.i.size() / 3);
}
static Ref<ShaderMaterial> material() { static Ref<ShaderMaterial> m; if (!m.is_valid()) { m.instantiate(); m->set_shader(ResourceLoader::get_singleton()->load("res://shaders/port/furniture.gdshader")); } return m; }
static Ref<ShaderMaterial> glassMaterial() { static Ref<ShaderMaterial> m; if (!m.is_valid()) { m.instantiate(); m->set_shader(ResourceLoader::get_singleton()->load("res://shaders/port/street-glass.gdshader")); } return m; }
static Ref<ShaderMaterial> potMaterial() { static Ref<ShaderMaterial> m; if (!m.is_valid()) { m.instantiate(); m->set_shader(ResourceLoader::get_singleton()->load("res://shaders/port/pots.gdshader")); } return m; }
static Ref<ShaderMaterial> materialOf(int kind) { return isGreen(kind) ? greenMaterial() : isPot(kind) ? potMaterial() : material(); }
static void dress(const Ref<ArrayMesh>& m, int kind) { m->surface_set_material(0, materialOf(kind)); if (m->get_surface_count() > 1) m->surface_set_material(1, glassMaterial()); }
static Ref<ArrayMesh> nearMesh(int kind) { geo::fine::EDGING_LOW = !gq::cfg().litter; static std::map<int, Ref<ArrayMesh>> q; Ref<ArrayMesh>& m = q[kind]; if (!m.is_valid()) { m = isGreen(kind) ? greenMesh(kind, 0) : meshOf(geo::fine::build(kind, true), isPot(kind)); dress(m, kind); } return m; }
TUNE(double, FURN_CLOSE, 8);   // m: bolts, words and litter on bins, news boxes, letter boxes, the kiosk
static bool hasClose(int k) { using namespace geo::fine; return isPot(k) || k == FENCE + geo::fence::BED_IRON || k == HOOP_BIN || k == DOWNTOWN_BIN || k == BIG_BELLY || k == USPS_BOX || k == POSTE_BOX || k == NEWS_LOW || k == NEWS_TALL || k == NEWSSTAND; }
static void layWords(geo::fine::Piece& m, const char* t, geo::fine::P3 c, double cap, double most, geo::fine::Mat q) {
  namespace L = geo::letters3d; const auto& f = L::font("grotesque"); const auto u = L::cps(t); const double w = L::length(f, u, .06), sx = std::min(cap, most / std::max(w, .01)); double x = -w / 2;
  for (uint32_t g : u) { const auto i = f.g.find(g); if (i == f.g.end()) { x += .56; continue; } const auto& G = i->second; const uint32_t b = (uint32_t)m.v.size(); for (int k = 0; k < G.nv; k++) m.put(c - geo::fine::P3{(x + G.xy[k * 2] / 1000.0) * sx, 0, 0} + geo::fine::P3{0, (G.xy[k * 2 + 1] / 1000.0 - .5) * cap, 0}, {0, 0, 1}, q); for (int k = 0; k < G.nt * 3; k++) m.i.push_back(b + (uint32_t)G.tri[k]); x += G.adv + .06; } }
static Ref<ArrayMesh> closeMesh(int kind) { static std::map<int, Ref<ArrayMesh>> q; geo::fine::WORDS = layWords; Ref<ArrayMesh>& m = q[kind]; if (!m.is_valid()) { const auto p = isBed(kind) ? geo::fence::bedBars() : geo::fine::build(kind, true, true); std::fprintf(stderr, "FURNCLOSE %d triangles %zu middle %zu\n", kind, p.i.size() / 3, geo::fine::build(kind, true).i.size() / 3); m = meshOf(p, isPot(kind)); dress(m, kind); } return m; }
Node3D* node(const Ref<MultiMesh>& far, int kind, const String& name) { FurnField* f = memnew(FurnField); f->set_name(name); f->setup(far, kind); return f; }
}  // namespace furn

namespace godot {
void FurnField::setup(const Ref<MultiMesh>& far, int k) {
  kind = k; count = far->get_instance_count(); all = far->get_buffer(); farM.instantiate(); farM->set_transform_format(MultiMesh::TRANSFORM_3D); farM->set_use_custom_data(true); farM->set_mesh(far->get_mesh()); farM->set_instance_count(count); farM->set_buffer(all);   // (its own: the part's stays whole for whoever else reads it)
  isNear.assign((size_t)count, 0); farN = memnew(MultiMeshInstance3D); farN->set_name("far"); farN->set_multimesh(farM); furn::dress(far->get_mesh(), k); add_child(farN);
  const float* d = all.ptr(); double x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18; for (int i = 0; i < count; i++) { const double x = d[i * 16 + 3], z = d[i * 16 + 11]; x0 = std::min(x0, x); x1 = std::max(x1, x); z0 = std::min(z0, z); z1 = std::max(z1, z); } cx = (x0 + x1) / 2; cz = (z0 + z1) / 2; reach = std::hypot(x1 - x0, z1 - z0) / 2; set_process(true);
}
void FurnField::_process(double) {
  if (furn::isPot(kind)) { const char* off = std::getenv("GP_NOPOTS"); const bool show = !off || *off != '1'; if (is_visible() != show) set_visible(show); }   // (a live switch: `do "env GP_NOPOTS=1"`)
  Camera3D* cam = get_viewport() ? get_viewport()->get_camera_3d() : nullptr; if (!cam || !count) return; const Vector3 e = cam->get_global_position(); const double x = e.x, z = -e.z; if (std::hypot(x - lastX, z - lastZ) < wait) return; lastX = x; lastZ = z;   // (the camera stands in the engine's frame, the furniture in the city's)
  const double far = std::hypot(x - cx, z - cz) - reach, R0 = furn::nearOf(kind), F = furn::farOf(kind), R = furn::isTurf(kind) || furn::isBed(kind) ? F : R0; farN->set_visible(far < F); wait = far > R ? std::max(.25, std::min(far - R, std::fabs(far - F))) : furn::isTurf(kind) ? 1. : furn::isBed(kind) ? .1 : .25;   // (nothing can change before the camera has gone that far)
  if (far > R && !any) return; if (furn::isBed(kind)) { beds(x, z, R0, F); return; }
  const float* d = all.ptr(); bool changed = false; int n = 0; for (int i = 0; i < count; i++) { const double e = std::hypot(d[i * 16 + 3] - x, d[i * 16 + 11] - z); const uint8_t q = furn::isTurf(kind) && furn::thinned(d[i * 16 + 3], d[i * 16 + 11], e, kind == geo::fine::TURF_EDGE_B && !geo::fine::EDGING_LOW) ? 3 : e < R0 ? (furn::hasClose(kind) && e < (furn::isPot(kind) ? furn::POTS_CLOSE : furn::FURN_CLOSE) ? 2 : 1) : 0; changed |= q != isNear[(size_t)i]; isNear[(size_t)i] = q; n += q > 0 && q < 3; } if (!changed) return; any = n > 0;
  if (!nearN) { nearM.instantiate(); nearM->set_transform_format(MultiMesh::TRANSFORM_3D); nearM->set_use_custom_data(true); nearM->set_mesh(furn::nearMesh(kind)); nearM->set_instance_count(count); nearN = memnew(MultiMeshInstance3D); nearN->set_name("near"); nearN->set_multimesh(nearM); add_child(nearN); }
  if (furn::hasClose(kind)) {
    PackedFloat32Array c; c.resize((int64_t)count * 16); std::memset(c.ptrw(), 0, (size_t)count * 64); int nc = 0; for (int i = 0; i < count; i++) if (isNear[(size_t)i] == 2) std::memcpy(c.ptrw() + 16 * nc++, d + i * 16, 64);
    if (nc && !closeN) { closeM.instantiate(); closeM->set_transform_format(MultiMesh::TRANSFORM_3D); closeM->set_use_custom_data(true); closeM->set_mesh(furn::closeMesh(kind)); closeM->set_instance_count(count); closeN = memnew(MultiMeshInstance3D); closeN->set_name("close"); closeN->set_multimesh(closeM); add_child(closeN); }
    if (closeN) { closeM->set_buffer(c); closeM->set_visible_instance_count(nc); closeN->set_visible(nc > 0); } }
  PackedFloat32Array a, b; a.resize((int64_t)count * 16); b.resize((int64_t)count * 16); float *pa = a.ptrw(), *pb = b.ptrw(); std::memset(pa, 0, (size_t)count * 64); std::memset(pb, 0, (size_t)count * 64); int na = 0, nb = 0; for (int i = 0; i < count; i++) if (isNear[(size_t)i] < 2) std::memcpy(isNear[(size_t)i] ? pa + 16 * na++ : pb + 16 * nb++, d + i * 16, 64);
  nearM->set_buffer(a); nearM->set_visible_instance_count(na); farM->set_buffer(b); farM->set_visible_instance_count(nb); nearN->set_visible(na > 0);
}
void FurnField::beds(double x, double z, double R0, double F) {   // the rails and posts are always there, first fine then broad; the bars sink into the lower rail before that, and far off the whole sinks into the ground: nothing appears or goes at once
  const float* d = all.ptr(); bool changed = false; const bool bars = furn::hasClose(kind); const auto share = [](double e, double end, double over) { return (float)std::min(1., std::max(0., (end - e) / over)); };
  for (int i = 0; i < count; i++) { const double e = std::hypot(d[i * 16 + 3] - x, d[i * 16 + 11] - z); const uint8_t q = e < R0 ? 1 : e < F ? 2 : 3; changed |= q != isNear[(size_t)i] || (bars && e > R0 - furn::BED_SINK - 1 && e < R0 + 1) || (e > F - furn::BED_FADE - 1 && e < F + 1); isNear[(size_t)i] = q; } if (!changed) return;
  const auto shade = [](MultiMeshInstance3D* n) { if (gq::cfg().fencePlain) n->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); };   // (a bar is finer than a dot of the phones' shadow picture: its shadow would flash as the bar did)
  if (!nearN && !any) shade(farN);
  const auto layer = [&](Ref<MultiMesh>& m, MultiMeshInstance3D*& n, const char* name, const std::function<Ref<ArrayMesh>()>& mesh) { if (n) return; m.instantiate(); m->set_transform_format(MultiMesh::TRANSFORM_3D); m->set_use_custom_data(true); m->set_mesh(mesh()); m->set_instance_count(count); n = memnew(MultiMeshInstance3D); n->set_name(name); n->set_multimesh(m); shade(n); add_child(n); };
  PackedFloat32Array b[3]; int k[3] = {0, 0, 0}; for (auto& q : b) { q.resize((int64_t)count * 16); std::memset(q.ptrw(), 0, (size_t)count * 64); } const auto put = [&](int to, int i, float tall) { float* o = b[to].ptrw() + 16 * k[to]++; std::memcpy(o, d + i * 16, 64); o[5] *= tall; };
  const double foot = geo::fence::BED_FOOT; for (int i = 0; i < count; i++) { if (isNear[(size_t)i] == 3) continue; const double e = std::hypot(d[i * 16 + 3] - x, d[i * 16 + 11] - z); if (isNear[(size_t)i] == 2) { put(0, i, share(e, F, furn::BED_FADE)); continue; } put(1, i, 1); if (!bars) continue; const float s = share(e, R0, furn::BED_SINK); if (s <= 0) continue; put(2, i, s); b[2].ptrw()[16 * (k[2] - 1) + 7] += (float)(foot * (1 - s)) * d[i * 16 + 5]; }
  any = k[1] > 0; farM->set_buffer(b[0]); farM->set_visible_instance_count(k[0]); if (k[1] || nearN) { layer(nearM, nearN, "near", [&] { return furn::nearMesh(kind); }); nearM->set_buffer(b[1]); nearM->set_visible_instance_count(k[1]); nearN->set_visible(k[1] > 0); }
  if (k[2] || closeN) { layer(closeM, closeN, "close", [&] { return furn::closeMesh(kind); }); closeM->set_buffer(b[2]); closeM->set_visible_instance_count(k[2]); closeN->set_visible(k[2] > 0); }
}
}  // namespace godot
