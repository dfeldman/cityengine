// app/viewpoints.cpp — see viewpoints.hpp
#include "profile/profile.hpp"
#include "viewpoints.hpp"
#include <algorithm>
#include <cmath>
#include "app.hpp"
#include "ui/turns.hpp"
#include "game/transit_loop.hpp"
#include "game/viewpoints.hpp"
#include "pills.hpp"
#include "placed_models.h"
#include "ride_port.h"
#include "sokol_app.h"   // key codes only
using namespace godot;
namespace app {
// render/obscura.ts FRAGMENT, as written: the round table in the dark, the finished picture squeezed onto it (the TS vUV runs up the screen)
static const char* OBSCURA_SHADER = R"(shader_type canvas_item;
render_mode unshaded;
uniform sampler2D screenTex : hint_screen_texture, filter_linear;
uniform float aspect = 1.6;
uniform float clock = 0.0;
float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
vec3 pic(vec2 s) { return textureLod(screenTex, vec2(s.x, 1.0 - s.y), 0.0).rgb; }
void fragment() {
  vec2 uv = vec2(SCREEN_UV.x, 1.0 - SCREEN_UV.y);
  vec2 p = uv - vec2(0.5, 0.48);
  vec2 e = vec2(p.x / 0.46, p.y / clamp(0.46 * aspect / 2.4, 0.2, 0.42));
  float r = length(e);
  vec3 c;
  if (r > 1.0) {
    float rim = smoothstep(1.0, 1.015, r) * (1.0 - smoothstep(1.035, 1.06, r));
    float room = 0.012 + 0.02 * (1.0 - smoothstep(1.0, 1.9, r));
    c = vec3(room + 0.05 * rim);
  } else {
    vec2 s = 0.5 + e * 0.5 * (1.0 - 0.07 * r * r);
    s.y += 0.055 * e.x * e.x;
    vec2 d = vec2(0.0016, 0.0016 * aspect);
    c = pic(s) * 0.4 + (pic(s + vec2(d.x, 0.0)) + pic(s - vec2(d.x, 0.0)) + pic(s + vec2(0.0, d.y)) + pic(s - vec2(0.0, d.y))) * 0.15;
    float l = dot(c, vec3(0.299, 0.587, 0.114));
    c = mix(vec3(l), c, 0.75);
    c = clamp((c - 0.5) * 1.12 + 0.47, 0.0, 1.0) * vec3(0.94, 0.97, 1.02);
    c *= mix(0.9, 0.32, smoothstep(0.3, 1.0, r));
    c += (hash(uv * 731.0 + floor(clock * 24.0)) - 0.5) * 0.025;
  }
  COLOR = vec4(c, 1.0);
}
)";
constexpr int OBSCURA_LAYER = 1;                    // over the grade (sky_port.cpp GRADE_LAYER 0), under the words
constexpr double ALONE_S = stage::LOOKOUT_S, BANNER_MS = 4500;   // ALONE_S PORT-ONLY: nobody touching anything for this long comes down by itself, so the ride goes on
static RidePort* ride = nullptr; static bool on = true; static std::vector<geo::game::ObservePoint> all; static const geo::game::ObservePoint *up = nullptr, *near_ = nullptr; static geo::game::OrbitLook orb; static double alone = 0, clock_ = 0; static bool keys[6] = {}, fast = false; static long ups = 0;
static ColorRect* sheet = nullptr; static Ref<ShaderMaterial> table;
void viewInit(RidePort* r, bool o) { ride = r; on = o; all.clear(); up = near_ = nullptr; sheet = nullptr; }
bool viewOn() { return up != nullptr; }
static bool aboard() { auto* t = ride->transit(); return t && t->aboard(); }
static double ground(double x, double z) { return ride->ground(x, z); }
static void obscura(bool show) {
  if (show && !sheet) {
    Ref<Shader> s; s.instantiate(); s->set_code(String(OBSCURA_SHADER)); table.instantiate(); table->set_shader(s); CanvasLayer* layer = memnew(CanvasLayer); layer->set_name("Obscura"); layer->set_layer(OBSCURA_LAYER);
    ColorRect* q = sheet = memnew(ColorRect); q->set_name("ObscuraRect"); q->set_anchors_preset(Control::PRESET_FULL_RECT); q->set_mouse_filter(Control::MOUSE_FILTER_IGNORE); q->set_material(table); layer->add_child(q); ride->add_child(layer);
  }
  if (sheet) sheet->set_visible(show);
}
static void place() {
  Camera3D* c = SceneTree::get()->root->cam; if (!c) return; double at[3], eye[3]; orb.place(ground, at, eye); const Vector3 e((float)eye[0], (float)eye[1], -(float)eye[2]), a((float)at[0], (float)at[1], -(float)at[2]); if (e.distance_to(a) > 0.01f) c->look_at_from_position(e, a, Vector3(0, 1, 0));
}
static void goUp(const geo::game::ObservePoint& o) {
  std::vector<geo::game::PlacedModel> m; for (auto& p : gp::placedModels().within(o.x, o.z, 200)) { geo::game::PlacedModel q; q.name = p.name; q.x = p.x; q.y = p.y; q.z = p.z; q.height = p.height; m.push_back(q); }
  orb = geo::game::goUp(o, ride->place().heading, m, ground); up = &o; ups++; alone = 0; for (bool& k : keys) k = false; ride->freeCamera = true; ride->observe(true, orb.x, orb.z, !o.obscura && !o.skyspace); obscura(o.obscura);
  const auto b = geo::game::upBanner(o, pills::touch()); ride->banner(b.title, b.sub, BANNER_MS); place();
}
void viewDown() { if (!up) return; up = nullptr; ride->freeCamera = false; ride->observe(false); obscura(false); }
void viewStep(double dt) {
  if (!ride || !ride->is_ready()) return; clock_ += dt; if (up && !ride->observing()) { up = nullptr; ride->freeCamera = false; obscura(false); }   // (a jump put the rider elsewhere)
  if (up) {
    const double k = std::min(dt, 0.1); auto h = [&](int i) { return keys[i] ? 1.0 : 0.0; }; const double a = h(0) - h(1), r = h(3) - h(2), u = h(5) - h(4); if (a || r || u) { alone = 0; orb.fly(k, a, r, u, fast); }
    if (up->obscura) { orb.yaw += dt * 2 * 3.14159265358979 / geo::game::OBSCURA_TURN_S; table->set_shader_parameter("aspect", (float)args().w / (float)std::max(1, args().h)); table->set_shader_parameter("clock", (float)std::fmod(clock_, 1000)); }
    if ((alone += dt) > ALONE_S) { viewDown(); return; }
    ride->observe(true, orb.x, orb.z, !up->obscura && !up->skyspace); place(); if (!mapOn()) pills::add(pills::touch() ? (up->obscura || up->skyspace ? "Tap to come out" : "Tap to come down") : (up->obscura || up->skyspace ? "O \u00b7 come out" : "O \u00b7 come down"), pills::DARK, [] { viewDown(); }, true); return;
  }
  static double next = 0; if ((next -= dt) <= 0) {
    next = 0.2; near_ = nullptr; if (on) { if (all.empty()) { double lat = 0, lon = 0; if (ride->to_ll(0, 0, lat, lon)) all = geo::game::observePoints(ride->profile().places<geo::places::Viewpoints>(), geo::Projection({lat, lon})); } const auto p = ride->place(); if (p.ok) near_ = geo::game::nearTop(all, p.x, p.z); }
  }
  if (near_ && !ride->freeCamera && !aboard() && !mapOn()) { const auto* o = near_; pills::add(geo::game::offerText(*o, pills::touch()), pills::DARK, [o] { if (!aboard()) goUp(*o); }); }
}
bool viewKey(int k, bool down, int mods) {
  if (!ride || !ride->is_ready()) return false; if (!up) { if (down && !(mods & 1) && k == SAPP_KEYCODE_O && near_ && !ride->freeCamera && !aboard()) { goUp(*near_); return true; } return false; }
  alone = 0; fast = mods & 2; if (mods & 1) return false; const int i = k == SAPP_KEYCODE_W || k == SAPP_KEYCODE_UP ? 0 : k == SAPP_KEYCODE_S || k == SAPP_KEYCODE_DOWN ? 1 : k == SAPP_KEYCODE_A || k == SAPP_KEYCODE_LEFT ? 2 : k == SAPP_KEYCODE_D || k == SAPP_KEYCODE_RIGHT ? 3 : k == SAPP_KEYCODE_Q ? 4 : k == SAPP_KEYCODE_E ? 5 : -1; if (i >= 0) { keys[i] = down; return true; }
  if (down && (k == SAPP_KEYCODE_O || k == SAPP_KEYCODE_P || k == SAPP_KEYCODE_SPACE || k == SAPP_KEYCODE_ESCAPE)) { viewDown(); return true; } return false;
}
bool viewDrag(float dx, float dy, bool slide) { if (!up) return false; alone = 0; if (slide) orb.slide(dx, dy); else orb.drag(dx, dy); return true; }
bool viewZoom(float k) { if (!up) return false; alone = 0; orb.zoom(k); return true; }
std::string viewState() { if (!ride) return ""; char b[200]; double at[3] = {}, eye[3] = {}; if (up) orb.place(ground, at, eye); std::snprintf(b, sizeof b, " view='%s' offer='%s' ups=%ld eye=%.1f,%.1f,%.1f", up ? up->name.c_str() : "", near_ ? near_->name.c_str() : "", ups, eye[0], eye[1], eye[2]); return b; }
}  // namespace app
