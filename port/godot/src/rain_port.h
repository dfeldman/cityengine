#pragma once
// rain_port.h — what falls in the weather "drizzle" and "downpour" (lk::state().POUR 0..1; notes: build/live/notes/rain.md): Rain, the drops in the air (shaders/rain.gdshaderinc), and Splash, what they do where they land
// (rain-splash.gdshaderinc): crowns on street, pavement, car roofs and the rider's own bars, drips from edges, spray behind wheels. Where it is dry: the height grid. gq::cfg().rain: 0 a phone (one layer, splashes to 8 m), 1, 2 all.
#include <algorithm>
#include <cmath>
#include <vector>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include "../../geo/trace_grid.hpp"
#include "tune.hpp"
namespace gp {
namespace rn {
TUNE(float, FALL_FINE, 3.2f); TUNE(float, FALL_HARD, 9.0f); TUNE(float, WIND_X, 1.7f); TUNE(float, WIND_Z, 0.9f);            // m/s; a drizzle drifts, a downpour slants
TUNE(float, OPEN_FINE, 0.022f); TUNE(float, OPEN_HARD, 0.045f); TUNE(float, FAST_MOST, 9.0f);                                // s a streak is held; m/s of the rider's own way that still draws it longer
TUNE(float, DENSE_FINE, 0.55f); TUNE(float, DENSE_HARD, 1.0f); TUNE(float, DROP_GAIN, 2.1f); TUNE(float, SPLASH_GAIN, 2.0f);
TUNE(float, N_NEAR, 1100); TUNE(float, N_MID, 2600); TUNE(float, N_FAR, 3000); TUNE(float, N_PHONE, 1300); TUNE(float, FINE_SHARE, 0.45f);   // drops: 12, 24 and 72 m boxes; a drizzle has that share of them
TUNE(float, SPLASH_R, 20.0f); TUNE(float, SPLASH_R_PHONE, 8.0f); TUNE(float, SPLASH_S, 1700.0f); TUNE(float, SPLASH_S_PHONE, 260.0f); TUNE(float, SPLASH_LIFE, 0.24f); TUNE(float, SPLASH_SIZE, 0.105f);
TUNE(float, BARS_S, 26.0f); TUNE(float, DRIP_S, 110.0f); TUNE(float, DRIP_R, 13.0f); TUNE(float, SPRAY_CAR, 5.0f); TUNE(float, SPRAY_OWN, 9.0f); TUNE(float, SPRAY_FROM, 2.5f); TUNE(float, SPRAY_R, 45.0f);   // a second; puffs a second for each m/s over SPRAY_FROM / 3
}
struct RainCar { double x, z, y, heading, speed, len, wid, roof; };
class Rain {
  static constexpr int CAP = 900; struct Bit { float x, y, z, vx, vy, vz, size, life, drop, born, kind, seed, k; };
  godot::MeshInstance3D* node = nullptr; godot::Ref<godot::ShaderMaterial> mat, smat; godot::Ref<godot::MultiMesh> mm; double t = 0, sh[3] = {}, was[3] = {}, own[3] = {}, owe[4] = {}; bool have = false;
  std::vector<Bit> bits; int next = 0; uint32_t rs = 7; godot::PackedFloat32Array B; float pour = 0; int level = 2;
  double rnd() { rs = rs * 1664525u + 1013904223u; return (rs >> 8) / 16777216.0; }
  void bit(const Bit& b) { bits[(size_t)next] = b; bits[(size_t)next].born = (float)t; bits[(size_t)next].seed = (float)rnd(); next = (next + 1) % (int)bits.size(); }
 public:
  std::vector<RainCar> cars;   // filled anew by the ride's drawSims
  bool on() const { return node != nullptr; }
  bool splashes() const { return mm.is_valid(); }
  void build(godot::Node3D* root, double pour_, int level_) {
    using namespace godot; if (node) return; pour = (float)pour_; level = level_; const bool hard = pour > 0.5f; uint32_t seed = 20260921; auto r = [&] { seed = seed * 1664525u + 1013904223u; return (seed >> 8) / 16777216.0; };
    PackedVector3Array P, N; PackedVector2Array U; PackedFloat32Array T; PackedInt32Array I;
    const auto layer = [&](double n, float box, float wide, float a) { if (!hard) { n *= rn::FINE_SHARE; wide *= 0.55f; } for (int i = 0; i < (int)n; i++) { const Vector3 at((float)r(), (float)r(), (float)r()); const float al = a * (float)(0.6 + r() * 0.7), len = (float)(0.7 + r() * 0.6); const int b = (int)P.size();
        for (int c = 0; c < 4; c++) { P.push_back(at); N.push_back(Vector3(0, 1, 0)); U.push_back(Vector2(c == 1 || c == 2 ? 1.f : -1.f, c > 1 ? 1.f : 0.f)); for (const float v : {box, wide, al, len}) T.push_back(v); } for (const int q : {0, 1, 2, 0, 2, 3}) I.push_back(b + q); } };
    if (level <= 0) layer(rn::N_PHONE, 24, 0.007f, 0.42f); else { layer(rn::N_NEAR, 12, 0.0045f, 0.42f); layer(rn::N_MID, 24, 0.007f, 0.40f); if (hard) layer(level > 1 ? rn::N_FAR : rn::N_FAR * 0.5f, 72, 0.016f, 0.34f); }
    Array arr; arr.resize(Mesh::ARRAY_MAX); arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_TEX_UV] = U; arr[Mesh::ARRAY_CUSTOM0] = T; arr[Mesh::ARRAY_INDEX] = I;
    Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr, Array(), Dictionary(), (uint64_t)Mesh::ARRAY_CUSTOM_RGBA_FLOAT << Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT);
    const auto shaderOf = [](const char* f) { Ref<Shader> s; s.instantiate(); s->set_code(String("shader_type spatial;\nrender_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;\n#include \"res://shaders/port/") + f + ".gdshaderinc\"\n"); Ref<ShaderMaterial> q; q.instantiate(); q->set_shader(s); q->set_render_priority(20); return q; };
    mat = shaderOf("rain"); mat->set_shader_parameter("open_s", hard ? rn::OPEN_HARD : rn::OPEN_FINE); mat->set_shader_parameter("gain", rn::DROP_GAIN); mat->set_shader_parameter("dense", hard ? rn::DENSE_HARD : rn::DENSE_FINE);
    node = memnew(MeshInstance3D); node->set_name("rain"); node->set_mesh(m); node->set_material_override(mat); node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); node->set_custom_aabb(AABB(Vector3(-40, -40, -40), Vector3(80, 80, 80))); root->add_child(node);
    if (!hard) return;
    PackedVector3Array q, qn; PackedVector2Array qu; PackedInt32Array qi; for (int c = 0; c < 4; c++) { q.push_back(Vector3(0, 0, 0)); qn.push_back(Vector3(0, 1, 0)); qu.push_back(Vector2(c == 1 || c == 2 ? 1.f : -1.f, c > 1 ? 1.f : -1.f)); } for (const int k : {0, 1, 2, 0, 2, 3}) qi.push_back(k);
    Array qa; qa.resize(Mesh::ARRAY_MAX); qa[Mesh::ARRAY_VERTEX] = q; qa[Mesh::ARRAY_NORMAL] = qn; qa[Mesh::ARRAY_TEX_UV] = qu; qa[Mesh::ARRAY_INDEX] = qi; Ref<ArrayMesh> qm; qm.instantiate(); qm->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, qa);
    bits.assign((size_t)(level > 0 ? CAP : CAP / 5), Bit{}); for (auto& b : bits) b.born = -99; smat = shaderOf("rain-splash"); smat->set_shader_parameter("gain", rn::SPLASH_GAIN);
    mm.instantiate(); mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_use_colors(false); mm->set_use_custom_data(true); mm->set_mesh(qm); mm->set_instance_count((int)bits.size());
    auto* n = memnew(MultiMeshInstance3D); n->set_name("rain-splash"); n->set_multimesh(mm); n->set_material_override(smat); n->set_custom_aabb(AABB(Vector3(-1e5f, -500, -1e5f), Vector3(2e5f, 2000, 2e5f))); n->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); root->add_child(n);
  }
  /** eye and its way of looking in the TS frame; the grid; the rider: his bars get wet and his wheels throw water (speed < 0: not there) */
  void step(double dt, double x, double y, double z, double fx, double fz, const geo::trace::TraceGrid* g, double rx, double ry, double rz, double heading, double speed) {
    if (!node) return; t += dt; if (t > 1800) { t -= 1800; for (auto& b : bits) b.born -= 1800; }
    const double p[3] = {x, y, z}, fall = rn::FALL_FINE + (rn::FALL_HARD - rn::FALL_FINE) * pour, w[3] = {rn::WIND_X * (0.5 + 0.5 * pour), -fall, rn::WIND_Z * (0.5 + 0.5 * pour)};
    for (int i = 0; i < 3; i++) { const double d = have ? p[i] - was[i] : 0; was[i] = p[i]; if (dt > 1e-4 && std::abs(d) < 40 * dt + 0.5) own[i] += (std::clamp(d / dt, -(double)rn::FAST_MOST, (double)rn::FAST_MOST) - own[i]) * std::min(1.0, dt * 6); sh[i] = std::fmod(sh[i] + w[i] * dt - d, 72.0); if (sh[i] < 0) sh[i] += 72; } have = true;
    node->set_position(godot::Vector3((float)x, (float)y, (float)z)); mat->set_shader_parameter("shift", godot::Vector3((float)sh[0], (float)sh[1], (float)sh[2])); mat->set_shader_parameter("vel", godot::Vector3((float)(w[0] - own[0]), (float)(w[1] - own[1] * 0.3), (float)(w[2] - own[2])));
    if (!mm.is_valid()) return;
    const float life = rn::SPLASH_LIFE, size = rn::SPLASH_SIZE; const double R = level > 0 ? rn::SPLASH_R : rn::SPLASH_R_PHONE; const auto due = [&](int k, double a) { owe[k] = std::min(owe[k] + a * dt, 60.0); const int n = (int)owe[k]; owe[k] -= n; return n; };
    if (g) for (int n = due(0, level > 0 ? rn::SPLASH_S : rn::SPLASH_S_PHONE); n > 0; n--) {   // more of them close by, and most where one looks
      const double a = std::atan2(fx, fz) + (rnd() - 0.5) * (rnd() < 0.85 ? 1.9 : 6.28), d = 0.7 + (R - 0.7) * std::pow(rnd(), 0.75), X = x + std::sin(a) * d, Z = z + std::cos(a) * d; const auto c = g->at(X, Z); double Y = g->ground(X, Z, c.ground);
      if (c.deckTop > Y) { if (c.deckUnder > y - 0.5) continue; Y = c.deckTop; } if (c.solid > Y && c.solidCover >= 8) Y = c.solid; if (Y > y + 0.5) continue;
      for (auto& q : cars) { const double dx = X - q.x, dz = Z - q.z, s = std::sin(q.heading), k = std::cos(q.heading), al = dx * s + dz * k, ac = dx * k - dz * s; if (std::abs(al) < q.len * 0.48 && std::abs(ac) < q.wid * 0.46) { Y = q.y + (q.roof > 2 || (al < q.len * 0.16 && al > -q.len * 0.36) ? q.roof : q.roof * 0.66); break; } }
      bit({(float)X, (float)(Y + 0.012), (float)Z, 0, 0, 0, size * (float)(0.6 + 0.8 * rnd()), life, 0, 0, 0, 0, 0.75f});
    }
    const bool dry = g && [&] { const auto c = g->at(rx, rz); return c.deckUnder > ry + 1; }(); const double s = std::sin(heading), k = std::cos(heading);
    if (speed >= 0 && !dry) {
      for (int n = due(1, rn::BARS_S); n > 0; n--) { const bool basket = rnd() < 0.5; const double f = basket ? 0.62 + rnd() * 0.26 : 0.44 + rnd() * 0.06, q = (rnd() - 0.5) * (basket ? 0.32 : 0.56); bit({(float)(rx + s * f + k * q), (float)(ry + (basket ? 0.93 : 1.06)), (float)(rz + k * f - s * q), (float)(s * speed), 0, (float)(k * speed), size * 0.32f, life * 0.8f, 0, 0, 0, 0, 0.6f}); }
      if (speed > rn::SPRAY_FROM) for (int n = due(2, rn::SPRAY_OWN * (speed - rn::SPRAY_FROM) / 3); n > 0; n--) { const double f = rnd() < 0.5 ? 0.42 : -0.66; bit({(float)(rx + s * f), (float)(ry + 0.06), (float)(rz + k * f), (float)(s * speed * 0.35 + (rnd() - 0.5) * 0.5), 0.9f, (float)(k * speed * 0.35 + (rnd() - 0.5) * 0.5), 0.26f, 0.4f, 0, 0, 2, 0, 0.16f}); }
    }
    if (level > 0) for (auto& q : cars) { const double v = std::abs(q.speed); if (v < rn::SPRAY_FROM || std::hypot(q.x - x, q.z - z) > rn::SPRAY_R) continue; if (rnd() > dt * rn::SPRAY_CAR * v / 3) continue; if (g && g->at(q.x, q.z).deckUnder > q.y + 1) continue;
      const double a = std::sin(q.heading), b = std::cos(q.heading), side = (rnd() < 0.5 ? -1 : 1) * q.wid * 0.40; bit({(float)(q.x - a * q.len * 0.42 + b * side), (float)(q.y + 0.18), (float)(q.z - b * q.len * 0.42 - a * side), (float)(a * v * 0.4), 0.7f, (float)(b * v * 0.4), (float)std::min(1.5, 0.5 + v * 0.08), 0.75f, 0, 0, 2, 0, 0.24f}); }
    if (g && level > 0) for (int n = due(3, rn::DRIP_S * 4); n > 0; n--) {   // a covered place beside an open one: its edge drips
      const double X = x + (rnd() - 0.5) * 2 * rn::DRIP_R, Z = z + (rnd() - 0.5) * 2 * rn::DRIP_R; const auto c = g->at(X, Z); double e = -1e9; if (c.deckUnder > c.ground + 1.9 && c.deckUnder < c.ground + 9) e = c.deckUnder; else if (c.solid > c.ground + 2.5 && c.solidCover >= 8) e = std::min(c.solid, c.ground + 5.0); if (e < -1e8) continue;
      const int q = (int)(rnd() * 4); const double ox = q == 0 ? 0.5 : q == 1 ? -0.5 : 0, oz = q == 2 ? 0.5 : q == 3 ? -0.5 : 0; const auto o = g->at(X + ox, Z + oz); if (o.deckUnder > -1e8 || (o.solid > e - 1)) continue;
      const double cx = (std::floor(X / 0.5) + 0.5) * 0.5 + ox * 0.62, cz = (std::floor(Z / 0.5) + 0.5) * 0.5 + oz * 0.62, h = e - o.ground, tf = std::sqrt(h / 4.9); if (h < 0.5) continue; bit({(float)(ox ? cx : X), (float)e, (float)(oz ? cz : Z), 0, 0, 0, 0.09f, (float)tf, (float)h, 0, 1, 0, 0.75f});
    }
    B.resize((int64_t)bits.size() * 16); float* o = B.ptrw(); for (auto& b : bits) { const float v[16] = {b.vx, b.size, 0, b.x, b.vy, b.life, 1, b.y, b.vz, b.drop, 0, b.z, b.born, b.kind, b.seed, b.k}; std::copy(v, v + 16, o); o += 16; } mm->set_buffer(B); mm->set_visible_instance_count((int)bits.size()); smat->set_shader_parameter("now", (float)t);
  }
};
}  // namespace gp
