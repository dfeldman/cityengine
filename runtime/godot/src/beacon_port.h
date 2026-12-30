#pragma once
// beacon_port.h — render/beacon.ts: the delivery's stop lit up. A glowing shell just outside the building's walls, a tall beam up from its roof, and a column on the street at its door, where arriving counts:
// amber for the pickup, green for the drop-off. It follows the delivery's state each frame, so a jump, a refusal or a new ride needs no word to it.
#include <cmath>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include "../../geo/game/deliveries.hpp"
namespace gp {
class Beacon {
  static constexpr double OUT = 0.4, UNDER = 0.2, OVER = 0.6, BEAM_H = 120, BEAM_TOP = 2, BEAM_FOOT = 3, COL_H = 24, COL_TOP = 0.8, COL_FOOT = 1.2, COL_SINK = 1, HEIGHT = 10; static constexpr int BEAM_N = 16, COL_N = 20;   // metres (radii), beacon.ts
  static constexpr const char* SHADER = R"(shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
uniform vec3 glow = vec3(1.0);
uniform float alpha = 0.6;
vec3 lin(vec3 c) { c = clamp(c, 0.0, 1.0); return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }
void fragment() { ALBEDO = lin(glow); ALPHA = alpha; })";
  struct Mesher {
    godot::PackedVector3Array P; godot::PackedInt32Array I;
    void quad(const godot::Vector3& a, const godot::Vector3& b, const godot::Vector3& c, const godot::Vector3& d) { const int k = (int)P.size(); for (auto& v : {a, b, c, d}) P.push_back(v); for (int q : {0, 1, 2, 0, 2, 3}) I.push_back(k + q); }
    void tube(double x, double y, double z, double h, double r0, double r1, int n) { auto at = [&](int i, double r, double Y) { const double a = i * 6.283185307179586 / n; return godot::Vector3((float)(x + std::cos(a) * r), (float)Y, (float)(z + std::sin(a) * r)); }; for (int i = 0; i < n; i++) quad(at(i, r0, y), at(i + 1, r0, y), at(i + 1, r1, y + h), at(i, r1, y + h)); }
  };
  godot::MeshInstance3D *shell = nullptr, *beam = nullptr; godot::Ref<godot::ShaderMaterial> shellMat, beamMat; int job = -1, phase = 0; double t = 0, px = 0, pz = 0;
  static void put(godot::MeshInstance3D* n, const Mesher& q) { using namespace godot; Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = q.P; a[Mesh::ARRAY_INDEX] = q.I; Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); n->set_mesh(m); n->set_visible(true); }
  void make(godot::Node3D* root) {
    using namespace godot; Ref<Shader> sh; sh.instantiate(); sh->set_code(SHADER);
    for (int i = 0; i < 2; i++) { Ref<ShaderMaterial>& m = i ? beamMat : shellMat; m.instantiate(); m->set_shader(sh); MeshInstance3D* n = memnew(MeshInstance3D); n->set_name(i ? "beacon_beam" : "beacon_shell"); n->set_material_override(m); n->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); root->add_child(n); (i ? beam : shell) = n; }
  }
 public:
  bool on() const { return phase != 0; }
  void step(godot::Node3D* root, const geo::game::DeliveryDriver* d, const std::function<double(double, double)>& ground, double dt) {
    using geo::game::Phase; using godot::Vector3; const Phase p = d ? d->delivery.phase : Phase::idle; const bool want = d && d->delivery.job && (p == Phase::toPickup || p == Phase::toDropoff);
    if (!want) { if (phase) { phase = 0; job = -1; shell->set_visible(false); beam->set_visible(false); } return; }
    const geo::game::Job& j = *d->delivery.job; const geo::game::Stop& s = p == Phase::toPickup ? j.pickup : j.dropoff;
    if (job != j.id || phase != (int)p || px != s.x || pz != s.z) {   // (a stop can be moved: another building)
      job = j.id; phase = (int)p; px = s.x; pz = s.z; if (!shell) make(root); const size_t n = s.ring.size() / 2; double cx = 0, cz = 0; for (size_t i = 0; i < n; i++) { cx += s.ring[2 * i]; cz += s.ring[2 * i + 1]; } if (n) { cx /= n; cz /= n; }
      const double y0 = s.baseY.value_or(0) - UNDER, y1 = s.baseY.value_or(0) + s.height.value_or(HEIGHT) + OVER; auto out = [&](size_t i, double y) { const double dx = s.ring[2 * i] - cx, dz = s.ring[2 * i + 1] - cz, l = std::hypot(dx, dz), k = OUT / (l > 0 ? l : 1); return Vector3((float)(s.ring[2 * i] + dx * k), (float)y, (float)(s.ring[2 * i + 1] + dz * k)); };
      Mesher w, b; for (size_t i = 0; i < n; i++) { const size_t e = (i + 1) % n; w.quad(out(i, y0), out(e, y0), out(e, y1), out(i, y1)); }
      b.tube(cx, y1, cz, BEAM_H, BEAM_FOOT, BEAM_TOP, BEAM_N); const auto door = d->glue.streetPoint(s.ring); b.tube(door.x, ground(door.x, door.z) - COL_SINK, door.z, COL_H, COL_FOOT, COL_TOP, COL_N); put(shell, w); put(beam, b);
      const Vector3 c = p == Phase::toPickup ? Vector3(1, 0.62f, 0.08f) : Vector3(0.25f, 1, 0.5f); shellMat->set_shader_parameter("glow", c); beamMat->set_shader_parameter("glow", c);
    }
    t = std::fmod(t + dt, 6.283185307179586); shellMat->set_shader_parameter("alpha", (float)(0.75 + 0.15 * std::sin(t * 3))); beamMat->set_shader_parameter("alpha", (float)(0.6 + 0.12 * std::sin(t * 3 + 1)));   // the gentle pulse
  }
};
}  // namespace gp
