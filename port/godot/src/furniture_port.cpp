// furniture_port.cpp — see furniture_port.h
#include "furniture_port.h"
#include "furniture_fine.hpp"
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
static bool isDish(int k) { return k >= geo::fine::DISH && k < geo::fine::NEWS_LOW; }
static double nearOf(int k) { using namespace geo::fine; return k == PARIS_BENCH || k == SF_BENCH || k == PARIS_SHELTER || k == SF_SHELTER || (k >= PLANTER && k < CAGE_BIN) || k == SF_BIN || k == USPS_BOX || k == HORODATEUR || k == POSTE_BOX || k == CANNON ? FURN_NEAR_BIG : isDish(k) ? DISH_NEAR : k == BILLBOARD || k == RUGBY || k == GRIDIRON ? FURN_NEAR_TALL : (k >= PICNIC && k <= SENIOR) || k == SANISETTE || (k >= TREE_GUARD && k <= NET_POST && k != SPRING_RIDER) ? FURN_NEAR_BIG : FURN_NEAR; }
static Ref<ArrayMesh> meshOf(const geo::fine::Piece& b) {   // the surface and its colour in the vertex colour
  const int64_t n = (int64_t)b.v.size(); PackedVector3Array P, N; PackedColorArray C; PackedInt32Array I; P.resize(n); N.resize(n); C.resize(n); I.resize((int64_t)b.i.size());
  for (int64_t i = 0; i < n; i++) { const auto& q = b.v[(size_t)i]; const auto& l = b.looks[q.mat]; P.set(i, Vector3(q.p[0], q.p[1], q.p[2])); N.set(i, Vector3(q.n[0], q.n[1], q.n[2])); C.set(i, Color((float)l.surface / 255.f, l.r, l.g, l.b)); } for (size_t i = 0; i < b.i.size(); i++) I.set((int64_t)i, (int32_t)b.i[i]);
  Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_COLOR] = C; a[Mesh::ARRAY_INDEX] = I; Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); return m;
}
static const geo::fine::Piece& farPiece(int kind) { static std::mutex mu; static std::map<int, geo::fine::Piece> q; std::lock_guard<std::mutex> l(mu); auto it = q.find(kind); if (it == q.end()) it = q.emplace(kind, geo::fine::build(kind, false)).first; return it->second; }
void parts(const std::vector<geo::fine::Mark>& marks, const std::function<void(int, Ref<ArrayMesh>, Ref<MultiMesh>, int64_t, int64_t)>& make) {
  std::map<int, std::vector<const geo::fine::Mark*>> by; for (const auto& q : marks) if (q.kind >= 0 && q.kind < geo::fine::KINDS) by[q.kind].push_back(&q);
  for (auto& [kind, v] : by) {
    const geo::fine::Piece& b = farPiece(kind); Ref<ArrayMesh> mesh = meshOf(b); Ref<MultiMesh> mm; mm.instantiate(); mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_use_custom_data(true); mm->set_mesh(mesh); mm->set_instance_count((int32_t)v.size());
    PackedFloat32Array buf; buf.resize((int64_t)v.size() * 16); float* d = buf.ptrw(); for (const auto* q : v) { const double c = std::cos(q->yaw), s = std::sin(q->yaw); const auto bits = [](double x, int n) { return std::floor(std::min(1.0, std::max(0.0, x)) * n + .5); }; const double w = q->wide; const float t[16] = {(float)(c * w), 0, (float)(s * w), (float)q->x, 0, (float)q->tall, 0, (float)q->y, (float)(-s * w), 0, (float)(c * w), (float)q->z, (float)q->a[0], (float)q->a[1], (float)q->a[2], (float)(bits(q->b[0], 31) * 2048 + bits(q->b[1], 63) * 32 + bits(q->b[2], 31))}; std::memcpy(d, t, sizeof t); d += 16; }
    mm->set_buffer(buf); make(kind, mesh, mm, (int64_t)b.v.size(), (int64_t)b.i.size() / 3);
  }
}
static Ref<ShaderMaterial> material() { static Ref<ShaderMaterial> m; if (!m.is_valid()) { m.instantiate(); m->set_shader(ResourceLoader::get_singleton()->load("res://shaders/port/furniture.gdshader")); } return m; }
static Ref<ArrayMesh> nearMesh(int kind) { static std::map<int, Ref<ArrayMesh>> q; Ref<ArrayMesh>& m = q[kind]; if (!m.is_valid()) { m = meshOf(geo::fine::build(kind, true)); m->surface_set_material(0, material()); } return m; }
Node3D* node(const Ref<MultiMesh>& far, int kind, const String& name) { FurnField* f = memnew(FurnField); f->set_name(name); f->setup(far, kind); return f; }
}  // namespace furn

namespace godot {
void FurnField::setup(const Ref<MultiMesh>& far, int k) {
  kind = k; count = far->get_instance_count(); all = far->get_buffer(); farM.instantiate(); farM->set_transform_format(MultiMesh::TRANSFORM_3D); farM->set_use_custom_data(true); farM->set_mesh(far->get_mesh()); farM->set_instance_count(count); farM->set_buffer(all);   // (its own: the part's stays whole for whoever else reads it)
  isNear.assign((size_t)count, 0); farN = memnew(MultiMeshInstance3D); farN->set_name("far"); farN->set_multimesh(farM); farN->set_material_override(furn::material()); add_child(farN);
  const float* d = all.ptr(); double x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18; for (int i = 0; i < count; i++) { const double x = d[i * 16 + 3], z = d[i * 16 + 11]; x0 = std::min(x0, x); x1 = std::max(x1, x); z0 = std::min(z0, z); z1 = std::max(z1, z); } cx = (x0 + x1) / 2; cz = (z0 + z1) / 2; reach = std::hypot(x1 - x0, z1 - z0) / 2; set_process(true);
}
void FurnField::_process(double) {
  Camera3D* cam = get_viewport() ? get_viewport()->get_camera_3d() : nullptr; if (!cam || !count) return; const Vector3 e = cam->get_global_position(); const double x = e.x, z = -e.z; if (std::hypot(x - lastX, z - lastZ) < wait) return; lastX = x; lastZ = z;   // (the camera stands in the engine's frame, the furniture in the city's)
  const double far = std::hypot(x - cx, z - cz) - reach, R = furn::nearOf(kind), F = furn::isDish(kind) ? furn::DISH_FAR : furn::FURN_FAR; farN->set_visible(far < F); wait = far > R ? std::max(.25, std::min(far - R, std::fabs(far - F))) : .25;   // (nothing can change before the camera has gone that far)
  if (far > R && !any) return;
  const float* d = all.ptr(); bool changed = false; int n = 0; for (int i = 0; i < count; i++) { const uint8_t q = std::hypot(d[i * 16 + 3] - x, d[i * 16 + 11] - z) < R; changed |= q != isNear[(size_t)i]; isNear[(size_t)i] = q; n += q; } if (!changed) return; any = n > 0;
  if (!nearN) { nearM.instantiate(); nearM->set_transform_format(MultiMesh::TRANSFORM_3D); nearM->set_use_custom_data(true); nearM->set_mesh(furn::nearMesh(kind)); nearM->set_instance_count(count); nearN = memnew(MultiMeshInstance3D); nearN->set_name("near"); nearN->set_multimesh(nearM); nearN->set_material_override(furn::material()); add_child(nearN); }
  PackedFloat32Array a, b; a.resize((int64_t)count * 16); b.resize((int64_t)count * 16); float *pa = a.ptrw(), *pb = b.ptrw(); std::memset(pa, 0, (size_t)count * 64); std::memset(pb, 0, (size_t)count * 64); int na = 0, nb = 0; for (int i = 0; i < count; i++) std::memcpy(isNear[(size_t)i] ? pa + 16 * na++ : pb + 16 * nb++, d + i * 16, 64);
  nearM->set_buffer(a); nearM->set_visible_instance_count(na); farM->set_buffer(b); farM->set_visible_instance_count(nb); nearN->set_visible(na > 0);
}
}  // namespace godot
