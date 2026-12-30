// app/tools.cpp — the keys, and what they bring up: the development panel, J's paths, going to a place, copying it, looking round while paused
#include <algorithm>
#include <cmath>
#include <deque>
#include "app.hpp"
#include "game/coords.hpp"
#include "datafs.hpp"
#include "prof.hpp"
#include "render.hpp"
#include "ride_port.h"
#include "settings.hpp"
#include "studio_port.h"
#include "sokol_app.h"   // key codes only
#include "text.hpp"
#include "tours.hpp"
#include "transit.hpp"
#include "ui/glance.hpp"
#include "ui/jobs.hpp"
#include "ui/menu.hpp"
#include "ui/options.hpp"
#include "ui/turns.hpp"
#include "viewpoints.hpp"
#ifdef ENGINE_MAP
#include "map/map.hpp"
#endif
using namespace godot;
namespace app {
constexpr int SLOT_NOTE = 4, SLOT_DEV = 5, DEV_FONT = 15, DEV_PAD = 10; constexpr double NOTE_S = 2.5, DEV_EVERY_S = 0.25, WINDOW_S = 4;
constexpr float GRAPH_W = 360, GRAPH_H = 70, GRAPH_MS = 50;   // the frame-time graph: pixels, and the milliseconds at its top
constexpr double PATH_RADIUS = 350, PATH_REMAKE_M = 60; constexpr float PATH_LIFT = 0.12f, PATH_W = 0.35f, ROUTE_W = 0.9f;
static RidePort* ride = nullptr; static std::function<void(const std::string&)> clip; static double noteUntil = 0; static bool dev = false, paths = false;
void toolsInit(RidePort* r, bool devOn);
void setClipboard(std::function<void(const std::string&)> f) { clip = std::move(f); }

/** rows of text on a dark panel, one picture */
static void panel(int slot, const std::vector<std::string>& rows, float px, int& W, int& H) {
  std::vector<eng::TextBitmap> b; W = H = 0; for (auto& r : rows) { b.push_back(eng::textBitmap(r.empty() ? " " : r, px, false)); W = std::max(W, b.back().w); H += b.back().h; } W += DEV_PAD * 2; H += DEV_PAD * 2;
  std::vector<uint8_t> p((size_t)W * H * 4); for (size_t i = 0; i < p.size(); i += 4) { p[i] = 14; p[i + 1] = 18; p[i + 2] = 24; p[i + 3] = 200; }
  int y = DEV_PAD; for (auto& t : b) { for (int j = 0; j < t.h; j++) for (int i = 0; i < t.w; i++) { const int a = t.a[(size_t)j * t.w + i]; if (!a) continue; uint8_t* q = &p[((size_t)(y + j) * W + DEV_PAD + i) * 4]; for (int k = 0; k < 3; k++) q[k] = (uint8_t)(q[k] + (240 - q[k]) * a / 255); q[3] = (uint8_t)std::max<int>(q[3], a); } y += t.h; }
  eng::hudImage(slot, W, H, p);
}
void note(const std::string& s) { if (hudNote(s) || (hidden() && ride && ride->is_ready())) return; int w, h; panel(SLOT_NOTE, {s}, std::max(16.f, textH() * 0.028f), w, h); eng::hudPlace(SLOT_NOTE, (args().w - w) / 2, (int)(args().h * 0.2f), true); noteUntil = now() + NOTE_S; }

// ---- the frame times ----
struct Sample { double t, dt, step, render; }; static std::deque<Sample> window; static std::vector<float> kept; static bool keep = false;
void frameTimes(double dt, double stepMs, bool measure) {
  const double t = now(); window.push_back({t, dt * 1000, stepMs, eng::stats.cpuMs}); while (!window.empty() && window.front().t < t - WINDOW_S) window.pop_front();
  keep = measure; if (keep) kept.push_back((float)(dt * 1000));
}
void sayFrames() {
  if (kept.empty()) return; std::vector<float> v = kept; std::sort(v.begin(), v.end()); double s = 0; long late = 0; for (float x : v) { s += x; late += x > 25; } auto q = [&](double p) { return (double)v[std::min(v.size() - 1, (size_t)(p * v.size()))]; };
  say("RIDE-FRAMES n=%d fps=%.1f ms avg=%.1f p50=%.1f p95=%.1f p99=%.1f max=%.1f late=%d", {(int64_t)v.size(), 1000 * v.size() / s, s / v.size(), q(.5), q(.95), q(.99), (double)v.back(), (int64_t)late});
}
static std::string f(const char* fmt, ...) { char b[256]; va_list a; va_start(a, fmt); std::vsnprintf(b, sizeof b, fmt, a); va_end(a); return b; }
std::string placeText(double lat, double lon) { return f("%.6f, %.6f", lat, lon); }   // what Maps and Street View read
static void devDraw() {
  static double next = 0; static int w = 0, h = 0; const double t = now();
  if (t >= next && !window.empty()) {
    next = t + DEV_EVERY_S; double s = 0, st = 0, rn = 0, worst = 0; for (auto& x : window) { s += x.dt; st += x.step; rn += x.render; worst = std::max(worst, x.dt); } const double n = (double)window.size(); std::vector<double> d; for (auto& x : window) d.push_back(x.dt); std::sort(d.begin(), d.end());
    std::vector<std::string> r{f("%.0f fps   %.1f ms   99%% %.1f   worst %.1f", 1000 * n / s, s / n, d[(size_t)(0.99 * (n - 1))], worst), f("CPU   game %.2f ms   render %.2f ms (list %.2f, draw %.2f)", st / n, rn / n, eng::stats.listMs, eng::stats.cpuMs - eng::stats.listMs)};
    if (ride && ride->is_ready()) {
      const auto k = ride->timing(); const Dictionary q = ride->get_stats(); auto g = [&](const char* key) { return q.get(key, 0).num(); };
      r.push_back(f("game: sim %.2f   crowd and cars %.2f   tiles in %.2f   adopt %.2f ms", k.step, k.draw, k.events, k.adopt));
      r.push_back(f("tiles: %d drawn, %d of data   build avg %.0f ms, worst %.0f   adopt worst %.1f", (int)g("tiles_loaded"), (int)g("data_tiles"), g("avg_tile_build_ms"), g("max_tile_build_ms"), g("max_adopt_ms")));
    }
    r.push_back(f("memory: %.0f MB   heap %.0f MB   GPU textures %.0f, meshes %.0f MB", geo::footprintMB(), geo::heapMB(), eng::stats.texBytes / 1048576.0, eng::stats.bufBytes / 1048576.0));
    r.push_back(f("%d draws   %.2f M triangles   %d GPU errors", eng::stats.draws, eng::stats.prims / 1e6, eng::stats.gpuErrors));
    if (ride) { const auto p = ride->place(); if (p.ok) { r.push_back(placeText(p.lat, p.lon) + f("   (%.0f, %.0f)   ", p.x, p.z) + p.street); } }
    panel(SLOT_DEV, r, DEV_FONT * std::max(1.f, args().h / 900.f), w, h);
  }
  const int y = (int)(std::max(args().h * 0.09f, hudTop() + 6) + GRAPH_H) + 14; eng::hudPlace(SLOT_DEV, 8, y, true);   // under the level, clear of the job line
  std::vector<eng::Vert2D> v; const float x0 = 8, y1 = (float)y - 6, bw = GRAPH_W / (float)(WINDOW_S * 60); auto box = [&](float x, float a, float X, float b, uint8_t R, uint8_t G, uint8_t B, uint8_t A) { const eng::Vert2D p{x, a, 0, {R, G, B, A}}, q{X, a, 0, {R, G, B, A}}, c{X, b, 0, {R, G, B, A}}, e{x, b, 0, {R, G, B, A}}; for (auto& z : {p, q, c, p, c, e}) v.push_back(z); };
  box(x0, y1 - GRAPH_H, x0 + GRAPH_W, y1, 14, 18, 24, 170); float x = x0 + GRAPH_W; for (auto i = window.rbegin(); i != window.rend() && x > x0; ++i, x -= bw) { const float H = std::min(1.f, (float)i->dt / GRAPH_MS) * GRAPH_H, C = std::min(1.f, (float)(i->step + i->render) / GRAPH_MS) * GRAPH_H; const bool bad = i->dt > 25; box(x - bw, y1 - H, x, y1, bad ? 235 : 90, bad ? 90 : 170, 90, 255); box(x - bw, y1 - C, x, y1, 90, 140, 240, 255); }
  for (float m : {1000 / 60.f, 1000 / 30.f}) box(x0, y1 - m / GRAPH_MS * GRAPH_H, x0 + GRAPH_W, y1 - m / GRAPH_MS * GRAPH_H + 1, 255, 255, 255, 120);
  eng::draw2D(v);   // green: the frame (red over 25 ms); blue: the CPU's share; lines at 60 and 30 a second
}

// ---- J: the ride graph on the ground ----
static MeshInstance3D* pathNode = nullptr; static double pathX = 0, pathZ = 0; static size_t pathRoute = 0;
struct Ribbons {   // flat strips on the ground, coloured by the vertex
  PackedVector3Array v; PackedColorArray c; PackedInt32Array ix; PackedVector2Array uv;   // (uv: the turn arrows only)
  void add(const std::vector<Vector3>& at, float width, Color col, float lift) {
    const float w = width * 0.5f;
    for (size_t i = 0; i < at.size(); i++) { const Vector3 a = at[i ? i - 1 : 0], b = at[std::min(i + 1, at.size() - 1)]; Vector3 d = b - a; d.y = 0; const float n = std::max(1e-4f, d.length()); const Vector3 s(d.z / n * w, 0, -d.x / n * w), up(0, lift, 0); const int k = (int)v.size(); v.push_back(at[i] + s + up); v.push_back(at[i] - s + up); c.push_back(col); c.push_back(col); if (i) for (int q : {k - 2, k - 1, k, k, k - 1, k + 1}) ix.push_back(q); }
  }
  void show(MeshInstance3D*& node, const char* name, const char* shader = "res://shaders/port/pathmap.gdshader") {
    if (!node) { node = memnew(MeshInstance3D); node->set_name(name); ride->add_child(node); Ref<ShaderMaterial> m; m.instantiate(); m->set_shader(ResourceLoader::get_singleton()->load(shader)); node->set_material_override(m); }
    node->set_visible(!ix.is_empty()); if (ix.is_empty()) return; Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = v; a[Mesh::ARRAY_COLOR] = c; if (!uv.is_empty()) a[Mesh::ARRAY_TEX_UV] = uv; a[Mesh::ARRAY_INDEX] = ix; Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); node->set_mesh(m);
  }
};
static void pathsUpdate() {
  if (!paths) { if (pathNode) pathNode->set_visible(false); return; } const auto p = ride->place(); if (!p.ok) return; const size_t rt = ride->route_line().size();
  if (pathNode && pathNode->is_visible() && std::hypot(p.x - pathX, p.z - pathZ) < PATH_REMAKE_M && (rt == 0) == (pathRoute == 0)) return; pathX = p.x; pathZ = p.z; pathRoute = rt; Ribbons r;
  for (auto& l : ride->path_lines(PATH_RADIUS)) r.add(l.at, l.route ? ROUTE_W : PATH_W, l.route ? Color(1.f, .55f, .1f) : l.noBike ? Color(.9f, .2f, .2f) : l.foot ? Color(.3f, .85f, .45f) : Color(.25f, .6f, 1.f), PATH_LIFT);
  r.show(pathNode, "paths");
}
// ---- the ways out of the next junction: soft arrows on the road (shaders/turn-arrow), a breath of pathmap.ts's colours: left violet, straight on white, right orange; the one that will be taken wider and plainer ----
constexpr double TURN_WITHIN = 45, TURN_LENGTH = 15; constexpr float TURN_W = 2.6f, TURN_CHOSEN_K = 1.f, TURN_LIFT = 0.22f, TURN_FROM = 2.5f, TURN_IN = 3.5f, TURN_A = 0.34f, TURN_CHOSEN_A = 0.62f;   // m: seen from, long, a strip's width (the chosen one's share more), over the road, begins at and is full after; how strong
static MeshInstance3D* turnNode = nullptr;
static void turnsUpdate() {
  const bool turnLines = !args().test && settings::get("hud.turns", 1.0) > 0 && !hidden();   // the ways on at the next junction, the one that will be taken brightest
  static std::string was; std::string key; std::vector<RidePort::PathLine> ls; if (turnLines || paths) ls = ride->turn_lines(TURN_WITHIN, TURN_LENGTH, key); if (key == was && turnNode) return; was = key; Ribbons r;
  for (auto& l : ls) {
    float whole = 0; for (size_t i = 1; i < l.at.size(); i++) whole += (l.at[i] - l.at[i - 1]).length(); if (whole < TURN_FROM + TURN_IN) continue;
    const Color c = l.turn < 0 ? Color(.88f, .80f, 1.f) : l.turn > 0 ? Color(1.f, .86f, .70f) : Color(.95f, .95f, .95f); const float most = l.chosen ? TURN_CHOSEN_A : TURN_A, k = l.chosen ? TURN_CHOSEN_K : 1.f; const int first = (int)r.v.size(); r.add(l.at, TURN_W * k, c, l.chosen ? TURN_LIFT + 0.02f : TURN_LIFT); float s = 0;
    for (size_t i = 0; i < l.at.size(); i++) { if (i) s += (l.at[i] - l.at[i - 1]).length(); Color q = c; q.a = most * std::min(1.f, std::max(0.f, (s - TURN_FROM) / TURN_IN)); for (int j = 0; j < 2; j++) { r.c.set(first + 2 * (int)i + j, q); r.uv.push_back(Vector2((j ? -.5f : .5f) * TURN_W, whole - s)); } }
  }
  r.show(turnNode, "turns", "res://shaders/port/turn-arrow.gdshader");
  if (std::getenv("GP_TURNLOG")) { const auto p = ride->place(); std::fprintf(stderr, "TURNS %s lines %d verts %d uv %d him %.1f %.1f %.1f", key.c_str(), (int)ls.size(), (int)r.v.size(), (int)r.uv.size(), p.x, p.ok ? ride->ground(p.x, p.z) : -1.0, p.z); for (auto& l : ls) std::fprintf(stderr, " | %d%s %.1f %.1f %.1f (%.1f)", l.turn, l.chosen ? "*" : "", l.at[0].x, l.at[0].y, l.at[0].z, ride->ground(l.at[0].x, l.at[0].z)); std::fprintf(stderr, "\n"); }
}

// ---- paused: the camera turns round, slides over and closes in on a point ----
void ridesRelease();
static struct { bool on = false; Vector3 at; float yaw = 0, pitch = 0, dist = 8; bool fast = false; bool keys[6] = {}; bool away = false; double fx = 0, fz = 0, alone = 0; } look3;   // away: the streets load round what is looked at (lookStream), not round the rider
static void lookPlace() { Camera3D* c = SceneTree::get()->root->cam; if (!c) return; const float cp = std::cos(look3.pitch); const Vector3 d(std::sin(look3.yaw) * cp, std::sin(look3.pitch), std::cos(look3.yaw) * cp); c->look_at_from_position(look3.at + d * look3.dist, look3.at, Vector3(0, 1, 0)); }
static double mapAlone = 0;   // nobody touches anything for so long: the pause ends, the map closes, the ride goes on
static void pause(bool on) {
  look3.alone = 0;
  ride->set_paused(on); ride->freeCamera = look3.on = on; if (!on && look3.away) { look3.away = false; ride->observe(false); } if (!on) return; Camera3D* c = SceneTree::get()->root->cam; const auto p = ride->place(); if (!c || !p.ok) return;
  look3.away = false; look3.fx = p.x; look3.fz = p.z; look3.at = Vector3((float)p.x, (float)p.y + 1.4f, -(float)p.z); Vector3 d = c->get_global_position() - look3.at; look3.dist = std::max(ride->firstPerson ? 3.5f : 1.f, d.length()); look3.yaw = std::atan2(d.x, d.z); look3.pitch = std::asin(std::clamp(d.y / look3.dist, -1.f, 1.f)); lookPlace(); note("Paused: drag to turn, right-drag to move, wheel to zoom");
}
constexpr double LOOK_REFOCUS = 40, LOOK_LEAD_S = 2.5, LOOK_LEAD_M = 380;   // m: moved so far, the streets are asked for there; and ahead of the way it goes: seconds of it, at most metres
/** paused, the camera taken away over the city: tiles stream in round the point looked at, as in flight (V), so that large areas can be gone over quickly */
static void lookStream(double dt) {
  static double px = 0, pz = 0, vx = 0, vz = 0; if (!look3.on || !ride->is_ready()) { vx = vz = 0; return; } const double x = look3.at.x, z = -look3.at.z; if (dt > 0) { const double k = 1 - std::exp(-4 * dt), nx = (x - px) / dt, nz = (z - pz) / dt; if (std::hypot(x - px, z - pz) < 400) { vx += (nx - vx) * k; vz += (nz - vz) * k; } } px = x; pz = z;
  if (std::hypot(x - look3.fx, z - look3.fz) > LOOK_REFOCUS) { look3.fx = x; look3.fz = z; look3.away = true; ride->observe(true, x, z, false); }
  if (look3.away) { double lx = vx * LOOK_LEAD_S, lz = vz * LOOK_LEAD_S; const double l = std::hypot(lx, lz); if (l > LOOK_LEAD_M) { lx *= LOOK_LEAD_M / l; lz *= LOOK_LEAD_M / l; } ride->observeAhead(x + lx, z + lz); }
}
constexpr float LOOK_SPEED = 900, LOOK_FAST = 6, SLIDE_DIST = 14;   // WASD: pixels a second of the drag it stands for, times six with shift; close up it moves as if from SLIDE_DIST metres
static void slide(float dx, float dy) { const float k = std::max(look3.dist, SLIDE_DIST) * 0.0016f, s = std::sin(look3.yaw), c = std::cos(look3.yaw); look3.at = look3.at + Vector3(-dx * c - dy * s, 0, dx * s - dy * c) * k; }
static bool flyDrag(float dx, float dy);
bool lookDrag(float dx, float dy, bool move) { look3.alone = 0; if (viewDrag(dx, dy, move) || flyDrag(dx, dy)) return true; if (!look3.on) return false; if (move) slide(dx, dy); else { look3.yaw -= dx * 0.005f; look3.pitch = std::clamp(look3.pitch + dy * 0.005f, -0.2f, 1.55f); } lookPlace(); return true; }
bool lookZoom(float k) { look3.alone = 0; if (viewZoom(k)) return true; if (!look3.on) return false; look3.dist = std::clamp(look3.dist * k, 0.8f, 1500.f); lookPlace(); return true; }

// ---- flying: V lifts the camera off the bike. The city goes on (the rider waits), and its streets load round the camera ----
constexpr float FLY_SPEED = 14, FLY_FAST = 7, FLY_HIGH = 0.5f, FLY_EASE = 5, FLY_LOW = 0.6f, FLY_TOP = 1500; constexpr double FLY_REFOCUS = 40, FLY_ALONE = 180;   // m/s, times this with shift, plus this much a second for every metre up; how soon it gets going (1/s); metres; seconds with no key before it lands by itself
constexpr double FLY_LEAD_S = 4, FLY_LEAD_M = 380;   // the streets are asked for so far ahead: seconds of flight, at most metres
constexpr float FLY_CLEAR = 1.5f, FLY_BACK = 3.5f, FLY_RISE = 1.0f;   // metres: nearer to the rider than this it starts so far behind and above instead
static struct { bool on = false; Vector3 at, v; float yaw = 0, pitch = 0; bool keys[6] = {}; double fx = 0, fz = 0, alone = 0; } fly_;
bool flying() { return fly_.on; }
static void flyPlace() { Camera3D* c = SceneTree::get()->root->cam; if (!c) return; const float cp = std::cos(fly_.pitch); c->look_at_from_position(fly_.at, fly_.at + Vector3(std::sin(fly_.yaw) * cp, std::sin(fly_.pitch), std::cos(fly_.yaw) * cp), Vector3(0, 1, 0)); }
static void fly(bool on) {
  if (on == fly_.on || !ride || !ride->is_ready()) return;
  if (!on) { fly_.on = false; ride->freeCamera = false; ride->observe(false); note("Back on the bike"); return; }
  if (look3.on) pause(false); Camera3D* c = SceneTree::get()->root->cam; const auto p = ride->place(); if (!c || !p.ok) return; ridesRelease();
  const Vector3 e = c->get_global_position(), d = Vector3((float)p.x, (float)p.y + 1.4f, -(float)p.z) - e; fly_ = {}; fly_.on = true; fly_.at = e; fly_.yaw = ride->firstPerson ? (float)(M_PI - p.heading) : std::atan2(d.x, d.z); fly_.pitch = ride->firstPerson ? 0 : std::asin(std::clamp(d.y / std::max(d.length(), .01f), -1.f, 1.f));
  if (ride->firstPerson || d.length() < FLY_CLEAR) { fly_.yaw = (float)(M_PI - p.heading); fly_.at = Vector3((float)p.x, (float)p.y + 1.4f + FLY_RISE, -(float)p.z) - Vector3(std::sin(fly_.yaw), 0, std::cos(fly_.yaw)) * FLY_BACK; fly_.pitch = -std::atan2(FLY_RISE, FLY_BACK); }   // from the rider's eyes: the whole rider is drawn now, so not from inside the head
  fly_.fx = fly_.at.x; fly_.fz = -fly_.at.z; ride->freeCamera = true; ride->observe(true, fly_.fx, fly_.fz, false); flyPlace(); note("Flying: W A S D, Q down, E up, shift faster, drag to look, V to land");
}
static bool flyDrag(float dx, float dy) { if (!fly_.on) return false; fly_.yaw -= dx * 0.004f; fly_.pitch = std::clamp(fly_.pitch - dy * 0.004f, -1.5f, 1.5f); fly_.alone = 0; flyPlace(); return true; }
static void flyStep(double dt) {
  if (!fly_.on) return; if (viewOn() || mapOn() || !ride->observing()) { fly_.on = false; if (!viewOn()) { ride->freeCamera = false; ride->observe(false); } return; }
  const bool* k = fly_.keys; bool any = false; for (int i = 0; i < 6; i++) any |= k[i]; fly_.alone = any ? 0 : fly_.alone + dt; if (fly_.alone > FLY_ALONE) { fly(false); return; }
  const float gy = (float)ride->ground(fly_.at.x, -fly_.at.z), sp = (FLY_SPEED + std::max(0.f, fly_.at.y - gy) * FLY_HIGH) * (look3.fast ? FLY_FAST : 1), cp = std::cos(fly_.pitch); const Vector3 f(std::sin(fly_.yaw) * cp, std::sin(fly_.pitch), std::cos(fly_.yaw) * cp), side(-std::cos(fly_.yaw), 0, std::sin(fly_.yaw));
  const Vector3 want = (f * (float)(k[0] - k[1]) + side * (float)(k[3] - k[2]) + Vector3(0, 1, 0) * (float)(k[5] - k[4])) * sp; fly_.v = fly_.v + (want - fly_.v) * (float)(1 - std::exp(-FLY_EASE * dt)); fly_.at = fly_.at + fly_.v * (float)dt; fly_.at.y = std::clamp(fly_.at.y, gy + FLY_LOW, gy + FLY_TOP);
  if (std::hypot(fly_.at.x - fly_.fx, -fly_.at.z - fly_.fz) > FLY_REFOCUS) { fly_.fx = fly_.at.x; fly_.fz = -fly_.at.z; ride->observe(true, fly_.fx, fly_.fz, false); }
  { double lx = fly_.v.x * FLY_LEAD_S, lz = -fly_.v.z * FLY_LEAD_S; const double l = std::hypot(lx, lz); if (l > FLY_LEAD_M) { lx *= FLY_LEAD_M / l; lz *= FLY_LEAD_M / l; } ride->observeAhead(fly_.at.x + lx, -fly_.at.z + lz); }   // the streets ahead first
  flyPlace();
}

// ---- going to a place ----
bool parsePlace(const std::string& s, double& lat, double& lon) { return geo::game::readCoords(s, lat, lon); }
#ifdef ENGINE_MAP
static bool mapStarted = false;
static void mapOpen(bool search) { if (!mapStarted) { mapStarted = true; map::start(geo::datafs::root(), ride->get_city().s); } if (look3.on) pause(false); viewDown(); hudOff(); mapAlone = 0; map::open(true); if (search) map::text('/'); }
bool mapOn() { return mapStarted && map::isOpen(); }
static void mapStep(double dt) {
  if (!mapStarted) return;
  if (const map::Goto g = map::takeGoto(); g.valid) { const bool ok = g.jump ? ride->go_to_xz(g.x, g.z) : ride->ride_to_xz(g.x, g.z); map::open(false); const std::string at = g.name.empty() ? placeText(g.lat, g.lon) : g.name; note(!ok ? (g.jump ? "No street near there in this city" : "No route there from here") : (g.jump ? "Jumped to " : "Riding to ") + at); }
  static bool was = false; const bool on = mapOn(); if (on != was) { was = on; eng::cover3D(on); ride->set_paused(on); if (on) hudOff(); }
  if (!on) return; if ((mapAlone += dt) > stage::MAP_S) { map::open(false); return; } const auto p = ride->place(); map::Rider r; r.valid = p.ok; r.x = p.x; r.z = p.z; r.heading = p.heading; r.route = ride->route_line(); r.haveDest = ride->destination(r.destX, r.destZ); map::draw(args().w, args().h, args().dpi, dt, r);
  if (const std::string c = map::takeCopy(); !c.empty() && clip) clip(c);
}
#else
static void mapOpen(bool) { note("This build has no map"); }
bool mapOn() { return false; }
static void mapStep(double) {}
#endif
bool goTo(double lat, double lon) {
  double x, z; if (!ride) return false; if (!ride->to_xz(lat, lon, x, z)) { note(placeText(lat, lon) + " is outside this city"); return false; } if (look3.on) pause(false); const bool ok = ride->go_to_xz(x, z); note(ok ? "Jumped to " + placeText(lat, lon) : "No street near " + placeText(lat, lon) + " in this city"); return ok;
}
void pasted(const std::string& s) {
#ifdef ENGINE_MAP
  if (mapOn()) { map::paste(s); return; }
#endif
  double a, b; if (parsePlace(s.substr(0, s.find("  up")), a, b)) goTo(a, b); else note("That is not a latitude and longitude"); }

// ---- input: sokol's key codes ----
void openMap(bool search) { if (ride && ride->is_ready()) mapOpen(search); }
void openSettings() { if (!ride || !ride->is_ready()) return; if (look3.on) pause(false); if (mapOn()) map::open(false); menu::openSettings(); }   // the Mac's menu bar, command and comma
static bool leftKey = false, rightKey = false; static double backAt = -1; constexpr double BACK_HOLD_S = 0.35;   // when the held down key begins to brake and back up; 0: it does; -1: not held
bool backHeld() { return backAt == 0; }
static bool swallow = false;   // the character of the key that opened the search
/** the mouse and the letters while the map is up (true = used). kind: 0 down, 1 up, 2 move, 3 wheel, 4 pinch, 5 letter */
bool mapInput(int kind, float x, float y, float a, float b, float c) {
#ifdef ENGINE_MAP
  if (!mapOn()) { swallow = false; return false; } mapAlone = 0;
  switch (kind) { case 0: map::mouse((int)a, true, x, y); break; case 1: map::mouse((int)a, false, x, y); break; case 2: map::move(x, y); break; case 3: map::wheel(a, x, y); break; case 4: map::pinch(a, x, y, b, c); break; case 5: if (swallow) swallow = false; else map::text((uint32_t)a); break; }
  return true;
#else
  return false;
#endif
}
bool rideKey(int k, bool down, int mods) {
  if (!ride) return false; const bool command = mods & 1; look3.fast = mods & 2; if (!down && (k == SAPP_KEYCODE_LEFT || k == SAPP_KEYCODE_A)) leftKey = menu::isOpen() ? false : leftKey; if (!down && (k == SAPP_KEYCODE_RIGHT || k == SAPP_KEYCODE_D)) rightKey = menu::isOpen() ? false : rightKey;
  if (down && command && k == SAPP_KEYCODE_COMMA) { openSettings(); return true; }
  if (menu::isOpen() && command) return false; if (menu::key(k, down)) return true; if (!command && toursKey(k, down)) return true;
#ifdef ENGINE_MAP
  if (mapOn()) { mapAlone = 0; map::key(k, down, mods); return true; }
#endif
  if (viewKey(k, down, mods)) return true;   // up a tower: its own keys
  if (down && !command && !look3.on && !(hidden() && k == SAPP_KEYCODE_T) && transitKey(k)) return true;   // B, T, a travel card's numbers, Esc aboard
  if (down && !command && k == SAPP_KEYCODE_V) { fly(!fly_.on); return true; } if (fly_.on && down && k == SAPP_KEYCODE_ESCAPE) { fly(false); return true; }
  if (look3.on || fly_.on) { const int i = k == SAPP_KEYCODE_W || k == SAPP_KEYCODE_UP ? 0 : k == SAPP_KEYCODE_S || k == SAPP_KEYCODE_DOWN ? 1 : k == SAPP_KEYCODE_A || k == SAPP_KEYCODE_LEFT ? 2 : k == SAPP_KEYCODE_D || k == SAPP_KEYCODE_RIGHT ? 3 : k == SAPP_KEYCODE_Q ? 4 : k == SAPP_KEYCODE_E ? 5 : -1; if (i >= 0 && !command) { (fly_.on ? fly_.keys : look3.keys)[i] = down; return true; } }
  { bool &l = leftKey, &r = rightKey; const bool L = k == SAPP_KEYCODE_LEFT || k == SAPP_KEYCODE_A, R = k == SAPP_KEYCODE_RIGHT || k == SAPP_KEYCODE_D; if ((L || R) && !command) { (L ? l : r) = down; ride->hold((int)r - (int)l); if (down) ride->steer(L ? -1 : 1); return true; } }
  if (k == SAPP_KEYCODE_Z && !command) { static double was = -1; if (down && was < 0) { was = ride->get_power(); ride->set_power(0); } else if (!down && was >= 0) { if (ride->get_power() <= 0) ride->set_power(was); was = -1; } return true; }   // held: coast (controls.ts)
  if ((k == SAPP_KEYCODE_S || k == SAPP_KEYCODE_W) && !command && ride->get_free()) { if (k == SAPP_KEYCODE_S) { ride->brake(down ? 1 : 0); if (down && ride->picking()) ride->steer(0); } else ride->hop(down); return true; }   // free rider: S brakes, W hops
  if ((k == SAPP_KEYCODE_DOWN || k == SAPP_KEYCODE_MINUS || k == SAPP_KEYCODE_KP_SUBTRACT) && ride->get_free() && (!command || !down)) {   // free rider: a tap takes power off; held it brakes, and from a standstill walks backwards
    if (!down) { backAt = -1; ride->back(false); return true; } if (backAt >= 0) return true; const bool still = ride->standing(); backAt = still ? 0 : now() + BACK_HOLD_S; if (still) ride->back(true); else if (k == SAPP_KEYCODE_DOWN) for (int i = 0; i < (mods & 2 ? 4 : 1); i++) tap('-'); return true; }
  if (!down || command) return false; const int big = mods & 2 ? 4 : 1;
  switch (k) {
    case SAPP_KEYCODE_Y: if (!ride->accept()) note("No order waiting"); return true; case SAPP_KEYCODE_X: note(ride->decline() ? "Order declined" : "No order to decline"); return true; case SAPP_KEYCODE_E: ride->eat(); return true;
    case SAPP_KEYCODE_H: { static const char *const KEY[] = {"first", "close", "chase"}, *const SAY[] = {"Rider's eyes", "Close behind", "Far behind"}; int v = (ride->get_view() + 1) % 3; if (v == 1 && !ride->get_free()) v = 2; ride->set_view(v); settings::set("view", std::string(KEY[v])); note(SAY[v]); return true; }   // free rider: three views
    case SAPP_KEYCODE_I: { const bool on = settings::get("facts", 1.0) <= 0; settings::set("facts", on ? 1.0 : 0.0); note(on ? "Landmark notes" : "Landmark notes off"); return true; }
    case SAPP_KEYCODE_K: tap('k'); return true; case SAPP_KEYCODE_S: ride->steer(0); return true; case SAPP_KEYCODE_U: ride->steer(2); return true;
    case SAPP_KEYCODE_UP: for (int i = 0; i < big; i++) tap('+'); return true; case SAPP_KEYCODE_DOWN: for (int i = 0; i < big; i++) tap('-'); return true;
    case SAPP_KEYCODE_BACKSPACE: ride->steer(2); return true;
    case SAPP_KEYCODE_N: { double x, z; if (!ride->destination(x, z)) note("No route to clear"); else { ride->clear_route(); note("Route cleared"); } return true; }
    case SAPP_KEYCODE_SPACE: case SAPP_KEYCODE_P: pause(!look3.on); return true;
    case SAPP_KEYCODE_ESCAPE: if (look3.on) pause(false); else menu::open(); return true;
    case SAPP_KEYCODE_M: mapOpen(false); return true; case SAPP_KEYCODE_SLASH: if (mods & 2) { menu::openKeys(); return true; } [[fallthrough]]; case SAPP_KEYCODE_G: mapOpen(true); swallow = true; return true;
    case SAPP_KEYCODE_J: paths = !paths; note(paths ? "Paths: blue ride, green foot, red no bikes, orange the route" : "Paths off"); return true;
    case SAPP_KEYCODE_C: {   // where the camera is, not the rider: one looks round for faults and copies the spot (its height over the rider's and its bearing too, as tools/live.py shot takes them)
      const auto p = ride->place(); Camera3D* c = SceneTree::get()->root->cam; if (!p.ok) return true; double lat = p.lat, lon = p.lon; std::string more;
      if (c) { const Vector3 q = c->get_global_position(), d = -c->get_global_transform().basis.get_column(2); if (ride->to_ll(q.x, -q.z, lat, lon)) more = f("  up %.0f m, facing %.0f", q.y - p.y, std::fmod(std::atan2(d.x, -d.z) * 180 / 3.14159265 + 360, 360.0)); else { lat = p.lat; lon = p.lon; } }
      const std::string t = placeText(lat, lon) + more; if (clip) clip(t); note("Copied " + t); return true; }
    case SAPP_KEYCODE_F3: case SAPP_KEYCODE_GRAVE_ACCENT: dev = !dev; settings::set("dev", (double)dev); if (!dev) eng::hudPlace(SLOT_DEV, 0, 0, false); return true;
    default: if (k >= SAPP_KEYCODE_1 && k <= SAPP_KEYCODE_9) if (const double e = hudExitEdge(k - SAPP_KEYCODE_0)) { ride->take_exit(e); return true; } return false;
  }
}
/** couch mode: a finger resting on an outer third steers that way while it is there */
void touchHold(float u, bool down) { if (!ride || !ride->is_ready()) return; const int side = u < 1 / 3.f ? -1 : u > 2 / 3.f ? 1 : 0; if (!down) ride->hold(0); else if (side && !look3.on && !viewOn() && !menu::isOpen()) ride->hold(side); }
/** a tap on a touch screen, u across it 0..1: the outer thirds turn, the middle pauses and goes on */
void touchTap(float u) { if (!ride || !ride->is_ready() || viewOn()) return; const int side = u < 1 / 3.f ? -1 : u > 2 / 3.f ? 1 : 0; if (hidden()) { hudWake(); if (!side) return; } if (!side) pause(!look3.on); else if (!look3.on) ride->steer(side); }
/** each new ride: what hung on the last one is gone with it */
void toolsInit(RidePort* r, bool devOn) {
  ride = r; dev = devOn; pathNode = turnNode = nullptr; look3.on = false; leftKey = rightKey = false; for (bool& k : look3.keys) k = false;
#ifdef ENGINE_MAP
  if (mapStarted) { map::open(false); eng::cover3D(false); mapStarted = false; }   // (it starts again with the city's own, on the next M)
#endif
}
static std::string mapQuery() {
#ifdef ENGINE_MAP
  if (mapOn()) return map::queryText();
#endif
  return "";
}
extern double uiUs;
static int quiet() { static int64_t at = 0; static int run = 0; if (!ride->streaming_idle() || !eng::matsReady()) run = 0; else run += (int)std::min<int64_t>(eng::stats.frames - at, 1); at = eng::stats.frames; return run >= 25; }   // idle for a while: a new focus is only asked for some frames on
std::string toolsState() {   // for the scripted window test
  if (godot::studio::now()) return godot::studio::now()->state(); if (!ride) return "no ride"; const auto p = ride->place(); char b[600]; std::snprintf(b, sizeof b, "ready=%d idle=%d paused=%d map=%d paths=%d panel=%d place=%.5f,%.5f look=%.0f,%.0f,%.0f dist=%.0f yaw=%.2f power=%.0f first=%d q=[%s]", (int)ride->is_ready(), quiet(), (int)look3.on, (int)mapOn(), (int)paths, (int)dev, p.lat, p.lon, look3.at.x, look3.at.y, look3.at.z, look3.dist, look3.yaw, ride->get_power(), (int)ride->firstPerson, mapQuery().c_str()); const auto h = ride->hud(); char c[300]; std::snprintf(c, sizeof c, " | hidden=%d job=%d energy=%.2f%s money=%.2f done=%d speed=%.1f mode=%s scale=%.2f draws=%d tris=%d people=%d cars=%d parked=%d mb=%.0f exits=%d ahead=%.0f phase_s=%.0f ui_us=%.0f loading=%d", (int)hidden(), h.phase, h.energyOn ? h.energy : -1.0, h.bonked ? "(spent)" : "", jobs::earned(), jobs::delivered(), h.speed, playMode().c_str(), options::scaleNow(), (int)eng::stats.draws, (int)eng::stats.prims, (int)ride->get_stats().get("walkers", 0).num(), (int)ride->get_stats().get("cars", 0).num(), (int)ride->get_stats().get("parked_now", 0).num(), geo::footprintMB(), (int)h.exits.size(), h.ahead, h.jobS, uiUs, (int)loadingUp());
  return b + ride->freeState() + transitState() + viewState() + toursState() + glance::state() + c + menu::state() + " draws=" + std::to_string(eng::stats.draws) + " prims=" + std::to_string(eng::stats.prims);
}
/** free rider: nothing stays held when the keys go elsewhere: another window, the map, the menu, up a tower */
void ridesRelease() { leftKey = rightKey = false; backAt = -1; if (ride && ride->is_ready()) { ride->hold(0); ride->bars(0); ride->brake(0); ride->hop(false); ride->back(false); } }
void toolsStep(double dt) {
  { static bool was = false; const bool away = viewOn() || mapOn() || menu::isOpen(); if (away && !was) ridesRelease(); was = away; }   // free rider
  if (noteUntil && now() > noteUntil) { eng::hudPlace(SLOT_NOTE, 0, 0, false); noteUntil = 0; } if (!ride || !ride->is_ready()) { if (dev) devDraw(); return; } mapStep(dt); if (dev) devDraw(); pathsUpdate(); turnsUpdate();
  if (backAt > 0 && now() >= backAt) { backAt = 0; ride->back(true); }
  lookStream(dt); flyStep(dt);
  if (look3.on) { const bool* k = look3.keys; if (k[0] || k[1] || k[2] || k[3] || k[4] || k[5]) look3.alone = 0; if ((look3.alone += dt) > stage::PAUSE_S) pause(false); }
  if (look3.on) { const bool* k = look3.keys; const float v = LOOK_SPEED * (look3.fast ? LOOK_FAST : 1) * (float)dt; if (k[0] || k[1] || k[2] || k[3]) slide((float)(k[2] - k[3]) * v, (float)(k[0] - k[1]) * v); if (k[4] || k[5]) look3.at.y += (float)(k[5] - k[4]) * std::max(look3.dist, 20.f) * (look3.fast ? LOOK_FAST : 1) * (float)dt * 0.8f; lookPlace(); }
}
}  // namespace app
