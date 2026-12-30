#pragma once
// air_port.h — what the air carries: smoke from chimneys, steam from the pavement's vents, plastic bags in the wind. One MultiMesh of soft puffs, one of bags, both filled each frame near the eye.
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include "water_kind.h"
#include "lamp_glow.hpp"
#include "quality.h"
#include "smoke_book.hpp"
#include "trace_grid.hpp"
#include "tune.hpp"
namespace gp {
TUNE(double, SMOKE_SHARE, 0.16);     // of the chimneys that smoke
TUNE(double, SMOKE_FAR, 190); TUNE(double, SMOKE_RISE, 0.9); TUNE(double, SMOKE_LIFE, 7); TUNE(double, SMOKE_ALPHA, 0.17); TUNE(double, SMOKE_SIZE, 1.5);
TUNE(double, VENT_SHARE, 0.09);      // of the street lamps that have a steaming vent by them
TUNE(double, VENT_FAR, 110); TUNE(double, VENT_RISE, 0.75); TUNE(double, VENT_LIFE, 4.2); TUNE(double, VENT_ALPHA, 0.20); TUNE(double, VENT_SIZE, 1.1);
TUNE(double, WIND, 1.7);             // metres a second, between gusts
TUNE(double, GUST, 3.4); TUNE(double, BAG_COUNT, 2); TUNE(double, BAG_EVERY_S, 260); TUNE(double, BAG_FOR_S, 40); TUNE(double, BAG_NEAR, 45); TUNE(double, BAG_SIZE, 0.21); TUNE(double, BAG_FALL, 1.1); TUNE(double, BAG_LIFT, 1.5);
class Air {
  static constexpr int PUFFS = 12, PLUMES = 60, BAGS = 12;
  struct Plume { double x, y, z, d, seed; bool vent; }; struct Bag { double x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0, a = 0, b = 0, wa = 1, wb = 1, seed = 0; bool on = false; };
  godot::Ref<godot::MultiMesh> puffM, bagM; godot::MultiMeshInstance3D *puffN = nullptr, *bagN = nullptr; std::vector<Plume> plumes; Bag bags[BAGS]; double t = 0, ax = 1e9, az = 1e9; int seenA = -1, seenB = -1; uint32_t rs = 7;
  static double h01(double x, double z, double s) { const double v = std::sin(x * 12.9898 + z * 78.233 + s * 37.719) * 43758.5453; return v - std::floor(v); }
  double r() { rs = rs * 1664525u + 1013904223u; return rs / 4294967296.0; }
  static godot::MultiMeshInstance3D* node(godot::Node3D* root, const char* name, const godot::Ref<godot::ArrayMesh>& mesh, const char* code, int cap, godot::Ref<godot::MultiMesh>& mm, bool shadow) {
    using namespace godot; Ref<Shader> sh; sh.instantiate(); sh->set_code(code); Ref<ShaderMaterial> mat; mat.instantiate(); mat->set_shader(sh); mm.instantiate(); mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_use_colors(false); mm->set_use_custom_data(true); mm->set_mesh(mesh); mm->set_instance_count(cap); mm->set_visible_instance_count(0);
    auto* n = memnew(MultiMeshInstance3D); n->set_name(name); n->set_multimesh(mm); n->set_material_override(mat); n->set_custom_aabb(AABB(Vector3(-1e5f, -500, -1e5f), Vector3(2e5f, 2000, 2e5f))); n->set_cast_shadows_setting(shadow ? GeometryInstance3D::SHADOW_CASTING_SETTING_ON : GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); root->add_child(n); return n;
  }
  static godot::Ref<godot::ArrayMesh> mesh(const godot::PackedVector3Array& P, const godot::PackedVector2Array& U, const godot::PackedInt32Array& I) {
    using namespace godot; PackedVector3Array N; for (int64_t i = 0; i < P.size(); i++) { const Vector3 p = P[i]; N.push_back(p.length() > 1e-4f ? p.normalized() : Vector3(0, 1, 0)); }
    Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_INDEX] = I; Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); return m;
  }
  void build(godot::Node3D* root) {
    using namespace godot; { PackedVector3Array P; PackedVector2Array U; PackedInt32Array I; for (int c = 0; c < 4; c++) { const float x = c == 1 || c == 2 ? 1 : -1, y = c > 1 ? 1 : -1; P.push_back(Vector3(x, y, 0)); U.push_back(Vector2(x, y)); } for (int q : {0, 1, 2, 0, 2, 3}) I.push_back(q);
      puffN = node(root, "steam", mesh(P, U, I), PUFF, PUFFS * PLUMES, puffM, false); }
    { PackedVector3Array P; PackedVector2Array U; PackedInt32Array I; constexpr int A = 14, B = 9;   // a crumpled sack, open at the mouth, two handles standing up
      for (int j = 0; j <= B; j++) for (int i = 0; i <= A; i++) { const double u = i * 6.2831853 / A, v = j / (double)B, w = std::sin(std::min(1.0, v * 1.25 + 0.06) * 1.5708) * (1 - 0.35 * v), k = 1 + 0.22 * std::sin(u * 3 + v * 7) * std::sin(v * 9 + u) + 0.1 * std::sin(u * 7 - v * 13); const double ear = j == B ? 0.35 * std::max(0.0, std::cos(u * 2) - 0.35) : 0; P.push_back(Vector3((float)(std::cos(u) * w * k), (float)(v * 1.7 - 0.8 + ear), (float)(std::sin(u) * w * k * 0.72))); U.push_back(Vector2((float)(i / (double)A), (float)v)); }
      for (int j = 0; j < B; j++) for (int i = 0; i < A; i++) { const int q = j * (A + 1) + i; for (int e : {q, q + A + 1, q + 1, q + 1, q + A + 1, q + A + 2}) I.push_back(e); }
      bagN = node(root, "bags", mesh(P, U, I), BAG, BAGS, bagM, true); }
  }
  static const char* PUFF; static const char* BAG;
  void choose(double x, double z) {
    geo::SmokeBook& s = geo::smokeBook(); geo::LampBook& l = geo::lampBook(); if (std::hypot(x - ax, z - az) < 8 && seenA == s.version && seenB == l.version) return; ax = x; az = z; plumes.clear();
    { std::lock_guard<std::mutex> g(s.mu); seenA = s.version; for (auto& kv : s.at) { const auto& p = kv.second; const double d = std::hypot(p.x - x, p.z - z); if (d < SMOKE_FAR && h01(p.x, p.z, 1) < SMOKE_SHARE) plumes.push_back({p.x, p.y, p.z, d, h01(p.x, p.z, 2), false}); } }
    { std::lock_guard<std::mutex> g(l.mu); seenB = l.version; for (auto& t_ : l.tiles) for (auto& p : t_.second) { if (p.part < 1) continue; const double d = std::hypot(p.x - x, p.z - z), a = h01(p.x, p.z, 4) * 6.2831853; if (d < VENT_FAR && h01(p.x, p.z, 3) < VENT_SHARE) plumes.push_back({p.x + std::cos(a) * 1.6, -1e6, p.z + std::sin(a) * 1.6, d, h01(p.x, p.z, 5), true}); } }
    const size_t n = std::min(plumes.size(), (size_t)PLUMES); std::partial_sort(plumes.begin(), plumes.begin() + (long)n, plumes.end(), [](auto& a, auto& b) { return a.d < b.d; }); plumes.resize(n);
  }
 public:
  /** x y z: the eye, in the TS frame */
  void step(godot::Node3D* root, double dt, double x, double y, double z, const geo::trace::TraceGrid* grid, const std::function<double(double, double)>& ground) {
    using namespace godot; if (!puffN) build(root); t += dt; const double dir = 0.7 + 0.6 * std::sin(t * 0.021), g = std::max(0.0, std::sin(t * 0.37) * std::sin(t * 0.13 + 1) + 0.25 * std::sin(t * 1.7)), w = WIND + GUST * g, wx = std::cos(dir) * w, wz = std::sin(dir) * w;
    auto put = [](PackedFloat32Array& B, const Basis& b, double px, double py, double pz, float c0, float c1, float c2, float c3) { for (int q = 0; q < 3; q++) { const Vector3 r = b.rows[q]; B.push_back(r.x); B.push_back(r.y); B.push_back(r.z); B.push_back((float)(q == 0 ? px : q == 1 ? py : pz)); } B.push_back(c0); B.push_back(c1); B.push_back(c2); B.push_back(c3); };
    PackedFloat32Array B; int n = 0;
    if (gq::cfg().steam) { choose(x, z); for (auto& p : plumes) { if (p.y < -1e5) p.y = ground(p.x, p.z) + 0.05; const double life = p.vent ? VENT_LIFE : SMOKE_LIFE, rise = p.vent ? VENT_RISE : SMOKE_RISE, far = p.vent ? VENT_FAR : SMOKE_FAR, puffing = 0.55 + 0.45 * std::sin(t * 0.23 + p.seed * 40), blow = p.vent ? 0.16 : 0.42;
      for (int k = 0; k < PUFFS; k++) { const double a = std::fmod(t / life + (k + p.seed) / PUFFS, 1.0), s = h01(p.seed, k, 6), age = a * life, size = (p.vent ? VENT_SIZE : SMOKE_SIZE) * (0.18 + 0.95 * std::sqrt(a)), al = (p.vent ? VENT_ALPHA : SMOKE_ALPHA) * puffing * std::min(1.0, a * 7) * (1 - a) * (1 - a) * std::min(1.0, 4 * (1 - p.d / far)) * 2.2, drift = age * std::min(1.0, age * 0.35);
        put(B, Basis::from_scale(Vector3((float)size, (float)size, (float)size)), p.x + wx * blow * drift + (s - 0.5) * 0.5 * a, p.y + rise * age * (1 - 0.3 * a), p.z + wz * blow * drift + (h01(p.seed, k, 7) - 0.5) * 0.5 * a, (float)al, (float)s, (float)age, p.vent ? 1.f : 0.f); n++; } } }
    if (n) { const int64_t full = (int64_t)PUFFS * PLUMES * 16; const int64_t had = B.size(); B.resize(full); float* q = B.ptrw(); std::fill(q + had, q + full, 0.f); puffM->set_buffer(B); } puffM->set_visible_instance_count(n);
    PackedFloat32Array C; int m = 0; const int want = gq::cfg().bags ? std::min((int)BAG_COUNT, BAGS) : 0;
    for (int i = 0; i < want; i++) { Bag& b = bags[i];
      if (!b.on || std::hypot(b.x - x, b.z - z) > BAG_NEAR * 1.5) { if (std::fmod(t + i * BAG_EVERY_S * 0.45, BAG_EVERY_S) > BAG_FOR_S) { b.on = false; continue; }   // a rare sight: each may come up for BAG_FOR_S in every BAG_EVERY_S, and stays until it is left behind
        const double a = r() * 6.2831853, d = b.on ? BAG_NEAR * (0.6 + 0.4 * r()) : BAG_NEAR * (0.2 + 0.8 * r()); b = Bag(); b.x = x + std::cos(a) * d; b.z = z + std::sin(a) * d; b.y = ground(b.x, b.z) + 0.2; b.seed = r(); b.a = a; b.wa = r() * 2 - 1; b.on = !grid || grid->solid(b.x, b.z, b.y, b.y + 0.4) == 0; if (!b.on) continue; }
      const double fl = std::sin(t * (0.9 + b.seed) + b.seed * 50), gx = wx * (0.75 + 0.35 * fl) + 1.3 * std::sin(t * 0.8 + b.seed * 90), gz = wz * (0.75 + 0.35 * fl) + 1.3 * std::cos(t * 0.67 + b.seed * 70), gy = ground(b.x, b.z), up = b.y - gy, hold = up < 0.25 && w < WIND + 0.9 ? 0.12 : 1.0, k = std::min(1.0, 1.7 * dt);
      b.vx += (gx * hold - b.vx) * k; b.vz += (gz * hold - b.vz) * k; b.vy += ((g > 0.35 && up < 7 ? BAG_LIFT * (0.4 + 1.3 * g) * (1 + fl) : 0) - BAG_FALL - b.vy) * k; double nx = b.x + b.vx * dt, nz = b.z + b.vz * dt; b.y += b.vy * dt;
      if (grid && grid->solid(nx, nz, b.y, b.y + 0.3) > 5) { b.vx *= -0.35; b.vz *= -0.35; b.vy += 0.5; nx = b.x; nz = b.z; } b.x = nx; b.z = nz; const double fl0 = ground(b.x, b.z) + BAG_SIZE * 0.75; const double sp = std::hypot(b.vx, b.vz); if (b.y < fl0) { b.y = fl0; b.vy = std::max(b.vy, 0.0); }
      if (const double w = cityport::WATER_TOP; w < 1e4 && ground(b.x, b.z) < w) { b.on = false; continue; }   // (over the river or the Bay it hung like a white blot: another one, elsewhere)
      b.a += b.wa * sp * 0.9 * dt; b.b += (0.6 + b.seed) * sp * 1.1 * dt; const float s = (float)(double)BAG_SIZE; put(C, Basis(Vector3(0, 1, 0), (float)b.a) * Basis(Vector3(1, 0, 0), (float)b.b) * Basis::from_scale(Vector3(s, s, s)), b.x, b.y, b.z, (float)b.seed, (float)std::min(1.0, sp / 4), 0, 0); m++; }
    if (m) { const int64_t full = (int64_t)BAGS * 16, had = C.size(); C.resize(full); float* q = C.ptrw(); std::fill(q + had, q + full, 0.f); bagM->set_buffer(C); } bagM->set_visible_instance_count(m);
  }
};
inline const char* Air::PUFF = R"(shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
#define TRACED_DONE 1
varying vec3 tW; varying vec4 tC;
void vertex() { vec3 d = INV_VIEW_MATRIX[0].xyz * VERTEX.x + INV_VIEW_MATRIX[1].xyz * VERTEX.y; VERTEX = vec3(d.x, d.y, -d.z); tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tC = INSTANCE_CUSTOM; }
void fragment() {
  float r = dot(UV, UV); if (r > 1.0) discard; vec2 q = UV * 2.1 + tC.y * 40.0; float n = tr_noise(q + vec2(0.0, -tC.z * 0.5)) * 0.6 + tr_noise(q * 2.3 - tC.z * 0.3) * 0.4;
  float a = tC.x * smoothstep(1.0, 0.1, r) * clamp(n * 1.9 - 0.25, 0.0, 1.0); vec3 up = vec3(0.0, 1.0, 0.0);
  vec3 lit = tr_ambient(tW, up) * 0.8 + tr_sun * tr_sunSeen(tW, tr_sunDir, true) * (0.35 + 0.35 * dot(vec3(UV.x, UV.y, 0.4), vec3(0.3, 0.6, 0.4))) + tr_lamps(tW, up) * 0.8;
  ALBEDO = tr_air(lit * 0.92, tW); ALPHA = a;
})";
inline const char* Air::BAG = R"(shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;
#define TRACED_DONE 1
varying vec3 tW; varying vec3 tN; varying vec4 tC;
void vertex() { float t = TIME * (5.0 + 5.0 * INSTANCE_CUSTOM.y) + INSTANCE_CUSTOM.x * 60.0; float a = 0.05 + 0.16 * UV.y * (0.4 + INSTANCE_CUSTOM.y);
  VERTEX += vec3(sin(t + VERTEX.y * 4.0 + VERTEX.z * 3.0), 0.5 * sin(t * 1.3 + VERTEX.x * 5.0), cos(t * 0.9 + VERTEX.x * 4.0 + VERTEX.y * 3.0)) * a;
  tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz * vec3(1.0, 1.0, -1.0); tC = INSTANCE_CUSTOM; }
void fragment() {
  vec3 v = normalize(tr_eye - tW), f = normalize(cross(dFdx(tW), dFdy(tW))), n = normalize(tN); if (dot(f, v) < 0.0) f = -f; if (dot(n, v) < 0.0) n = -n; n = normalize(n * 0.45 + f + 0.25 * (tr_noise(UV * vec2(34.0, 17.0)) - 0.5));
  vec3 c = tC.x < 0.6 ? vec3(0.78, 0.79, 0.80) : tC.x < 0.8 ? vec3(0.62, 0.70, 0.80) : vec3(0.75, 0.55, 0.40); TrMat m = tr_mat(c * 0.8, 0.32); vec3 lit = tr_lit(m, tW, n, n, v);
  lit += c * tr_sun * tr_sunSeen(tW, tr_sunDir, true) * 0.30 * max(-dot(n, tr_sunDir), 0.0); ALBEDO = tr_air(lit, tW);   // the sun through the film
})";
}  // namespace gp
