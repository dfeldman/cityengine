#pragma once
// lamps_port.h — render/lamps.ts SignalLamps: the lens that is on, over every signal head the renderer drew, on the clock the traffic obeys. One MultiMesh for the city: the custom data
// says what a lens shows (KIND: 0 a round light, 1 US hand, 2 US walker, 3 French standing, 4 French walking, 10 + n the countdown), drawn by the shader instead of canvas pictures.
#include <cmath>
#include <map>
#include <vector>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include "../../geo/city_furniture.hpp"
#include "../../geo/sim/signals.hpp"
namespace gp {
inline const bool FINE_SIGNALS_ON = (geo::fineSignals = true);   // the game has the well modelled traffic lights (geo/signal_heads.hpp); the goldens keep the TS's
class SignalLamps {
  static constexpr double EVERY_S = 0.1, RANGE = 320, LIGHT_R = 0.105, US_SIZE = 0.17, FR_SIZE = 0.16; static constexpr int COUNT_MAX = 12, CAP_STEP = 256;   // RANGE: past it a lens is under a pixel
  static constexpr const char* SHADER = R"(shader_type spatial;
render_mode unshaded, cull_disabled, fog_disabled;
varying flat vec4 what;
vec3 lin(vec3 c) { c = clamp(c, 0.0, 1.0); return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }
void vertex() { what = INSTANCE_CUSTOM; }
float bar(vec2 p, vec2 a, vec2 b, float r) { vec2 d = b - a, q = p - a; return length(q - d * clamp(dot(q, d) / max(dot(d, d), 1e-6), 0.0, 1.0)) - r; }
float man(vec2 p, bool walks) {   // the TS's canvas figure, in its 64 units
  float d = length(p - vec2(32.0, 11.0)) - 6.0;
  if (walks) {
    d = min(d, bar(p, vec2(31.0, 21.0), vec2(29.0, 38.0), 3.5)); d = min(d, bar(p, vec2(20.0, 32.0), vec2(26.0, 22.0), 3.5)); d = min(d, bar(p, vec2(26.0, 22.0), vec2(37.0, 24.0), 3.5));
    d = min(d, bar(p, vec2(37.0, 24.0), vec2(43.0, 33.0), 3.5)); d = min(d, bar(p, vec2(18.0, 58.0), vec2(23.0, 46.0), 3.5)); d = min(d, bar(p, vec2(23.0, 46.0), vec2(29.0, 38.0), 3.5));
    d = min(d, bar(p, vec2(29.0, 38.0), vec2(36.0, 47.0), 3.5)); d = min(d, bar(p, vec2(36.0, 47.0), vec2(44.0, 57.0), 3.5));
  } else {
    d = min(d, bar(p, vec2(32.0, 21.0), vec2(32.0, 38.0), 3.5)); d = min(d, bar(p, vec2(24.5, 24.0), vec2(24.0, 37.0), 3.5)); d = min(d, bar(p, vec2(24.5, 24.0), vec2(39.5, 24.0), 3.5));
    d = min(d, bar(p, vec2(39.5, 24.0), vec2(40.0, 37.0), 3.5)); d = min(d, bar(p, vec2(28.0, 39.0), vec2(27.0, 59.0), 3.5)); d = min(d, bar(p, vec2(36.0, 39.0), vec2(37.0, 59.0), 3.5));
  }
  return d;
}
float hand(vec2 p) {
  float d = bar(p, vec2(25.0, 40.0), vec2(39.0, 40.0), 8.0); d = min(d, bar(p, vec2(21.7, 19.0), vec2(21.7, 34.0), 2.7)); d = min(d, bar(p, vec2(28.5, 15.0), vec2(28.5, 34.0), 2.7));
  d = min(d, bar(p, vec2(35.3, 15.0), vec2(35.3, 34.0), 2.7)); d = min(d, bar(p, vec2(42.1, 19.0), vec2(42.1, 34.0), 2.7)); return min(d, bar(p, vec2(44.0, 44.0), vec2(52.0, 30.0), 2.75));
}
float digit(vec2 p, int n) {   // seven bars, as such a display has
  int s = n == 0 ? 119 : n == 1 ? 36 : n == 2 ? 93 : n == 3 ? 109 : n == 4 ? 46 : n == 5 ? 107 : n == 6 ? 123 : n == 7 ? 37 : n == 8 ? 127 : 111; float d = 99.0; const float W = 7.0, H = 13.0, R = 2.3;
  if ((s & 1) != 0) d = min(d, bar(p, vec2(-W, -H), vec2(W, -H), R)); if ((s & 2) != 0) d = min(d, bar(p, vec2(-W, -H), vec2(-W, 0.0), R)); if ((s & 4) != 0) d = min(d, bar(p, vec2(W, -H), vec2(W, 0.0), R));
  if ((s & 8) != 0) d = min(d, bar(p, vec2(-W, 0.0), vec2(W, 0.0), R)); if ((s & 16) != 0) d = min(d, bar(p, vec2(-W, 0.0), vec2(-W, H), R)); if ((s & 32) != 0) d = min(d, bar(p, vec2(W, 0.0), vec2(W, H), R));
  if ((s & 64) != 0) d = min(d, bar(p, vec2(-W, H), vec2(W, H), R)); return d;
}
void fragment() {
  vec2 p = UV * 64.0; int k = int(what.a + 0.5); float d;
  if (k == 0 || k == 3 || k == 4) { if (length(p - 32.0) > 31.0) discard; }
  if (k == 0) d = -1.0; else if (k == 1) d = hand(p); else if (k == 2 || k == 4) d = man(p, true); else if (k == 3) d = man(p, false);
  else { int n = k - 10; d = n > 9 ? min(digit(p - vec2(18.0, 32.0), n / 10), digit(p - vec2(44.0, 32.0), n % 10)) : digit(p - 32.0, n); }
  float e = max(fwidth(d), 0.001); vec2 q = UV * 2.0 - 1.0; float px = fwidth(q.x);
  if (k == 0) {   // the lens' small prisms, bright in the middle; past where they are a pixel each they fade into their mean. Above 1: the picture's glow comes from it
    vec2 g = fract(vec2(q.x + q.y, q.x - q.y) * 5.5) - 0.5; float prism = mix(0.8, 1.12 - 2.0 * dot(g, g), clamp(1.4 - px * 11.0, 0.0, 1.0)); float r2 = dot(q, q);
    ALBEDO = (lin(what.rgb) * (1.25 - 0.75 * r2) + vec3(0.22) * exp(-r2 * 6.0)) * prism * 2.6;
  } else {        // rows of LEDs
    vec2 g = fract(p / 3.2) - 0.5; float led = mix(0.75, clamp(1.35 - 3.6 * dot(g, g), 0.0, 1.0), clamp(1.5 - px * 32.0 / 2.0, 0.0, 1.0)); float on = clamp(0.5 - d / e, 0.0, 1.0);
    ALBEDO = mix(vec3(0.0025), lin(what.rgb) * led * 1.9, on);
  }
}
)";
  std::map<std::pair<int, int>, std::vector<geo::SignalHeadOut>> heads; godot::MultiMeshInstance3D* node = nullptr; godot::Ref<godot::MultiMesh> mm; godot::PackedFloat32Array buf; int cap = 0; double next = -1;
  void build(godot::Node3D* root) {
    using namespace godot; PackedVector3Array P, N; PackedVector2Array U; PackedInt32Array I;
    for (const int c : {0, 1, 2, 3}) { const float x = c == 1 || c == 2 ? 1.f : 0.f, y = c > 1 ? 1.f : 0.f; P.push_back(Vector3(x - 0.5f, y - 0.5f, 0)); N.push_back(Vector3(0, 0, 1)); U.push_back(Vector2(1 - x, 1 - y));   /* (seen from +z, +x is on the left: x is east and z north. The other way about the figures and digits were mirrored) */ } for (const int q : {0, 1, 2, 0, 2, 3}) I.push_back(q);
    Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_INDEX] = I; Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a);
    Ref<Shader> sh; sh.instantiate(); sh->set_code(SHADER); Ref<ShaderMaterial> mat; mat.instantiate(); mat->set_shader(sh); m->surface_set_material(0, mat);
    mm.instantiate(); mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_use_colors(false); mm->set_use_custom_data(true); mm->set_mesh(m); mm->set_custom_aabb(AABB(Vector3(-40000, -500, -40000), Vector3(80000, 3000, 80000)));
    node = memnew(MultiMeshInstance3D); node->set_name("signal_lamps"); node->set_multimesh(mm); node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); root->add_child(node);
  }
 public:
  int shown = 0;
  void put(int tx, int tz, std::vector<geo::SignalHeadOut> h) { if (h.empty()) heads.erase({tx, tz}); else heads[{tx, tz}] = std::move(h); next = -1; }
  void drop(int tx, int tz) { heads.erase({tx, tz}); next = -1; }
  /** relit a few times a second: `t` the traffic's clock, `now` the wall's (seconds) */
  void step(godot::Node3D* root, geo::sim::Signals& sig, double t, double now, double cx, double cz) {
    if (now < next || (heads.empty() && !node)) return; next = now + EVERY_S; if (!node) build(root);
    int n = 0; const bool blink = (int64_t)std::floor(now * 2) % 2 == 0;
    auto add = [&](const geo::SignalHeadOut& h, size_t at, double size, int kind, float r, float g, float b) {
      if (at >= h.at.size()) return; if (n == cap) { cap += CAP_STEP; buf.resize((int64_t)cap * 16); } float* q = buf.ptrw() + (int64_t)n++ * 16; const double s = size * h.scale, c = std::cos(h.facing), k = std::sin(h.facing); const auto& p = h.at[at];
      const float m[16] = {(float)(c * s), 0, (float)k, (float)p[0], 0, (float)s, 0, (float)p[1], (float)(-k * s), 0, (float)c, (float)p[2], r, g, b, (float)kind}; std::copy(m, m + 16, q);   // (the quad faces +z, the way the head does)
    };
    for (const auto& kv : heads) for (const geo::SignalHeadOut& h : kv.second) {
      if (h.at.empty() || std::hypot(h.at[0][0] - cx, h.at[0][2] - cz) > RANGE) continue; const geo::ride::Id node = (geo::ride::Id)h.nodeId, edge = (geo::ride::Id)h.edgeId;
      if (h.ped.empty()) {
        const auto a = sig.aspect(node, edge, t); if (a == geo::sim::Aspect::Red) add(h, 0, LIGHT_R * 2, 0, 1, 0.12f, 0.08f); else if (a == geo::sim::Aspect::Amber) add(h, 1, LIGHT_R * 2, 0, 1, 0.62f, 0.05f); else if (a == geo::sim::Aspect::Green) add(h, 2, LIGHT_R * 2, 0, 0.2f, 1, 0.45f); continue;
      }
      const auto w = sig.walk(node, edge, t); if (!w) continue; constexpr float HAND[3] = {1, 0.54f, 0.12f};
      if (h.ped == "fr") { if (w->state == 0) add(h, 1, FR_SIZE, 4, 0.17f, 1, 0.44f); else add(h, 0, FR_SIZE, 3, 1, 0.16f, 0.1f); continue; }
      if (w->state == 0) add(h, 1, US_SIZE, 2, 0.95f, 0.96f, 1); else if (w->state == 2 || blink) add(h, 0, US_SIZE, 1, HAND[0], HAND[1], HAND[2]);
      if (w->state == 1) add(h, 2, US_SIZE, 10 + std::min(COUNT_MAX, (int)std::ceil(w->left)), HAND[0], HAND[1], HAND[2]);
    }
    if (n && mm->get_instance_count() != cap) mm->set_instance_count(cap); if (n) mm->set_buffer(buf); mm->set_visible_instance_count(n); node->set_visible(n > 0); shown = n;
  }
};
}  // namespace gp
