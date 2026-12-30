#pragma once
// splash_port.h — wheels and feet in water (notes: build/live/notes/rain.md "tunnels"). Under decks and in tunnels shallow puddles stand in any weather (shaders/wet-seep.gdshaderinc, the same height worked out here), in rain on every street (wet.gdshaderinc
// wet_puddle). A wheel that crosses one throws a thin sheet and drops to both sides, rings run out, a wet track follows it. Looks only: nobody is slowed, stopped or steered. One batch (rain-splash.gdshaderinc, kinds 3 to 6), hidden while nothing splashes.
// splashEvents(): where a splash starts, for the sound: valid until the next step.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <vector>
#include "rain_port.h"
#include "../../geo/city_data.hpp"
#include "../../geo/tunnels.hpp"
#include "../../geo/ride/graph.hpp"
namespace gp {
struct SplashEvent { double x, y, z, speed; int kind; float strength; bool own; };   // kind 0 bike or motorbike, 1 car or bus, 2 foot; speed m/s; strength 0..1; own: the rider's
inline std::vector<SplashEvent>& splashEvents() { static std::vector<SplashEvent> e; return e; }
namespace sp {
TUNE(float, REACH, 42.0f); TUNE(float, REACH_FOOT, 16.0f); TUNE(float, FROM, 0.8f);                 // m from the eye; m/s from which a wheel throws
TUNE(float, HIGH_BIKE, 0.72f); TUNE(float, HIGH_CAR, 1.25f); TUNE(float, HIGH_BUS, 1.4f); TUNE(float, HIGH_FOOT, 0.16f);           // m: at 7 m/s, at 13 m/s, a bus so much more, a step
TUNE(float, WIDE, 0.75f); TUNE(float, DROPS_BIKE, 34.0f); TUNE(float, DROPS_CAR, 26.0f); TUNE(float, DROPS_IN, 16.0f);              // m aside for a metre up; drops for each metre of water, each side; more as a wheel goes in
TUNE(float, SHEET_M, 0.16f); TUNE(float, PUFF_M, 0.55f); TUNE(float, RING_M, 0.55f); TUNE(float, RING_R, 0.42f); TUNE(float, RING_S, 1.1f);
TUNE(float, TRACK_M, 5.0f); TUNE(float, TRACK_S, 7.0f); TUNE(float, STEP_M, 0.72f); TUNE(float, DRIPS_S, 5.0f); TUNE(float, DRIP_UP, 4.2f); TUNE(float, EDGE_M, 70.0f);
}
struct Mover { long id; int kind; double x, y, z, heading, speed, len, wid; };
class Splash {
  static constexpr int CAP = 1700, FROM_[5] = {0, 360, 1060, 1500, CAP};   // places kept apart: the rider's drops, the others' drops, sheets, puffs and rings, tracks and drips: a bus never takes the rider's
  struct Bit { float gx, gy, gz, size, life, fall, x, y, z, born, kind, seed, k, in, e1, e2; }; struct Seg { double ax, az, bx, bz, half; bool bore; double ya, yb; }; struct Was { bool wet = false; double run = 0, sheet = 0, ring = 0, track = 0, owe = 0, puff = 0; float in = 0; double seen = 0, sx = 0, sz = 0, st = 0, sr = 0; float sk = -1; };   // s*: where the sheet has got to
  godot::Ref<godot::MultiMesh> mm; godot::Ref<godot::ShaderMaterial> mat; godot::MultiMeshInstance3D* node = nullptr; std::vector<Bit> bits; godot::PackedFloat32Array B; int next[4] = {FROM_[0], FROM_[1], FROM_[2], FROM_[3]}; double t = 0, until = 0, fresh = 0, dripOwe = 0; uint32_t rs = 11;
  std::vector<Seg> segs, tubes; bool haveTubes = false;   // tubes: every street tunnel of the city, taken once from the ride graph (the tiles' own lists do not hold them)
  std::unordered_map<long, Was> was;
  double rnd() { rs = rs * 1664525u + 1013904223u; return (rs >> 8) / 16777216.0; }
  static float fr(float v) { return v - std::floor(v); } static float ss(float a, float b, float v) { const float q = std::clamp((v - a) / (b - a), 0.f, 1.f); return q * q * (3 - 2 * q); }
  static float hash(float px, float py) { float x = fr(px * 0.1031f), y = fr(py * 0.1031f), z = x; const float d = x * (y + 33.33f) + y * (z + 33.33f) + z * (x + 33.33f); x += d; y += d; z += d; return fr((x + y) * z); }   // tr_hash
 public:
  static float noise(float x, float y) { const float i = std::floor(x), j = std::floor(y); float f = x - i, g = y - j; f = f * f * (3 - 2 * f); g = g * g * (3 - 2 * g); const float a = hash(i, j), b = hash(i + 1, j), c = hash(i, j + 1), d = hash(i + 1, j + 1); return (a + (b - a) * f) * (1 - g) + (c + (d - c) * f) * g; }
  /** wet-seep.gdshaderinc seep_height; 0..1 water */
  static float seep(float x, float z, float ax, float hw) {
    if (ax > hw + 0.05f) return 0; const float l = fr(ax / 3.3f), q = std::min(std::abs(l - 0.25f), std::abs(l - 0.75f)) * 3.3f;
    const float h = noise(x * 0.23f + 17, z * 0.23f + 17) * 0.55f + noise(x * 0.9f + 5, z * 0.9f + 5) * 0.30f + noise(x * 3.7f, z * 3.7f) * 0.15f + 0.12f * (1 - ss(0.2f, 1.1f, hw - ax)) + 0.07f * (1 - ss(0.1f, 0.45f, q)); return ss(0.665f, 0.715f, h);
  }
  /** wet.gdshaderinc wet_puddle */
  static float rainPool(float x, float z, float ax, float hw, float pour) {
    const float g = ss(0.55f, 1.0f, ax / std::max(hw, 0.5f)), h = noise(x * 0.21f + 3, z * 0.21f + 3) * 0.72f + noise(x * 0.93f + 11, z * 0.93f + 11) * 0.20f + noise(x * 4.1f, z * 4.1f) * 0.08f + 0.13f * g, low = 0.65f - 0.10f * std::max(pour - 0.12f, 0.f); return ss(low, low + 0.09f, h);
  }
  std::vector<Mover> movers;   // filled anew by the ride's drawSims; id 0: the rider
 private:
  void bit(float kind, double x, double y, double z, double gx, double gy, double gz, double size, double life, double fall, double k, double in, double wait = 0, double seed = -1, double e1 = 1, double e2 = 0, bool own = false) {
    const int p = kind == 5 ? (own ? 0 : 1) : kind == 6 || kind < 1.5f ? 3 : 2; int& n = next[p]; bits[(size_t)n] = {(float)gx, (float)gy, (float)gz, (float)size, (float)life, (float)fall, (float)x, (float)y, (float)z, (float)(t + wait), kind, (float)(seed < 0 ? rnd() : seed), (float)k, (float)in, (float)e1, (float)e2}; if (++n >= FROM_[p + 1]) n = FROM_[p]; until = std::max(until, t + wait + life);
  }
  void build(godot::Node3D* root) {
    using namespace godot; bits.assign(CAP, Bit{}); for (auto& b : bits) b.born = -99;
    PackedVector3Array q, n; PackedVector2Array u; PackedInt32Array ix; for (int c = 0; c < 12; c++) { q.push_back(Vector3(0, 0, 0)); n.push_back(Vector3(0, 1, 0)); u.push_back(Vector2(c & 1 ? 1.f : -1.f, (float)(c / 2) * 0.4f - 1)); } for (int c = 0; c < 10; c += 2) for (const int k : {0, 1, 3, 0, 3, 2}) ix.push_back(c + k);   // (five steps up: the sheet bends)
    Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = q; a[Mesh::ARRAY_NORMAL] = n; a[Mesh::ARRAY_TEX_UV] = u; a[Mesh::ARRAY_INDEX] = ix; Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a);
    Ref<Shader> s; s.instantiate(); s->set_code("shader_type spatial;\nrender_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;\n#include \"res://shaders/port/rain-splash.gdshaderinc\"\n"); mat.instantiate(); mat->set_shader(s); mat->set_shader_parameter("gain", rn::SPLASH_GAIN);
    mm.instantiate(); mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_use_colors(false); mm->set_use_custom_data(true); mm->set_mesh(m); mm->set_instance_count(CAP);
    node = memnew(MultiMeshInstance3D); node->set_name("wheel-splash"); node->set_multimesh(mm); node->set_material_override(mat); node->set_custom_aabb(AABB(Vector3(-1e5f, -500, -1e5f), Vector3(2e5f, 2000, 2e5f))); node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); root->add_child(node);
  }
  void roads(const geo::CityData& c, double x, double z) {
    segs.clear(); for (const Seg& s : tubes) if (std::hypot((s.ax + s.bx) / 2 - x, (s.az + s.bz) / 2 - z) < sp::EDGE_M + std::hypot(s.bx - s.ax, s.bz - s.az) / 2) segs.push_back(s);
    const auto [cx, cz] = c.tileOf(x, z);
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const auto it = c.edgesIn.find(geo::tileKeyStr(cx + i, cz + j)); if (it == c.edgesIn.end()) continue;
      for (const geo::PackedEdge& e : it->second) { if (e.foot || e.bore) continue; const auto& p = e.points; for (size_t k = 3; k < p.size(); k += 2) { const double ax = p[k - 3], az = p[k - 2], bx = p[k - 1], bz = p[k], l = std::hypot(bx - ax, bz - az); if (std::hypot((ax + bx) / 2 - x, (az + bz) / 2 - z) < sp::EDGE_M + l / 2) { const auto* h = e.heights && e.heights->size() * 2 == p.size() ? &*e.heights : nullptr; segs.push_back({ax, az, bx, bz, e.width / 2, e.bore, h ? (*h)[k / 2 - 1] : -1e9, h ? (*h)[k / 2] : -1e9}); } } } }
  }
  bool across(double x, double z, bool bore, float& ax, float& hw, double* floor = nullptr) const {
    double best = 1e9; for (const Seg& s : segs) { if (s.bore != bore) continue; const double dx = s.bx - s.ax, dz = s.bz - s.az, l2 = dx * dx + dz * dz, u = l2 > 0 ? std::clamp(((x - s.ax) * dx + (z - s.az) * dz) / l2, 0.0, 1.0) : 0, d = std::hypot(x - s.ax - dx * u, z - s.az - dz * u); if (d - s.half < best) { best = d - s.half; ax = (float)d; hw = (float)s.half; if (floor) *floor = s.ya + (s.yb - s.ya) * u; } }
    return best < 0.05;
  }
  /** 0 open air, 1 under a deck, 2 in a tube */
  int cover(double x, double y, double z, const geo::trace::TraceGrid* g) const { const auto c = g->at(x, z); if (c.deckTop > -1e8 && c.deckUnder > y + 1.6) return 1; float a, h; double fl = -1e9; if (across(x, z, true, a, h, &fl) && (fl > -1e8 ? std::abs(fl - y) < 2.5 : c.ground > y + 2)) return 2; return 0; }   // (a tube: by its own floor; the street over it is higher)
  float water(double x, double z, int in, double wet, double pour) const { float ax = 0, hw = 0; if (in == 2 && geo::tunnels::SEEP < 0.5) return 0; if ((!in && wet < 0.01) || !across(x, z, in == 2, ax, hw)) return 0; float w = in ? seep((float)x, (float)z, ax, hw) : 0; if (in < 2 && wet > 0.01) w = std::max(w, rainPool((float)x, (float)z, ax, hw, (float)pour)); return w; }
  /** the next piece of the sheet, from where it had got to; the shader bends it out and up: one curling wall of water for the whole puddle, thin at both ends */
  void sheet(Was& q, double X, double Z, double Y, double s, double c, double up0, double big, bool car, double a, double in) {
    const double L = std::hypot(X - q.sx, Z - q.sz), T = std::clamp(t - q.st, 0.001, 0.4); if (L < 0.01 || L > 3) { q.sx = X; q.sz = Z; q.st = t; return; } q.sr += L;
    for (const double sd : {-1.0, 1.0}) { if (car && sd * a < 0) continue; bit(4, X, Y, Z, X - q.sx, 0, Z - q.sz, sp::WIDE * 1.33, up0 / 4.9, up0, big, in, 0, q.sk, sd * T, q.sr); }
    q.sx = X; q.sz = Z; q.st = t; q.sk = (float)big; if (q.sr > 500) q.sr -= 500;
  }
 public:
  /** test aid: GP_SPLASHTRY=file with "serial kind age bearing dist up aim" (kind 0 the rider, 1 car, 4 bus, 2 foot, 3 other bike, -2 go on with the last one): the game stands still so long after the next such splash, seen from there (dist 0: the rider's own view) */
  struct Trial { int serial = 0, want = -1; double age = 0, bearing = 90, dist = 0, up = 1, aim = 0.3; long who = -1; double at = -1, x = 0, y = 0, z = 0, h = 0, v = 0; bool held = false; } trial;
  /** ... and runs slowly from the splash on, so that a slow machine draws it as finely as a fast one */
  double slow(double dt) const { return trial.want >= 0 && trial.at >= 0 ? std::min(dt, 0.016) : trial.want >= 0 ? std::min(dt, 0.05) : dt; }
  template <class Look> void tryStep(Look& look, bool& paused) {
    static const char* f = std::getenv("GP_SPLASHTRY"); if (!f) return; Trial& q = trial; static int n = 0; if (++n % 8 == 0) if (FILE* h = std::fopen(f, "r")) { Trial w; if (std::fscanf(h, "%d %d %lf %lf %lf %lf %lf", &w.serial, &w.want, &w.age, &w.bearing, &w.dist, &w.up, &w.aim) == 7 && w.serial != q.serial) { const bool on = w.want == -2; if (on) { w.want = q.want; w.who = q.who; w.at = q.at; w.x = q.x; w.y = q.y; w.z = q.z; w.h = q.h; w.v = q.v; } else look.on = false; q = w; paused = false; } std::fclose(h); }
    if (q.want < 0) return; if (q.at < 0) for (const auto& e : splashEvents()) { if (e.kind != (q.want == 4 ? 1 : q.want == 3 ? 0 : q.want) || (q.want == 0) != e.own || e.speed < (q.want == 2 ? 0.3 : q.want == 1 || q.want == 4 ? 6 : 3)) continue; const Mover* b = nullptr; for (const Mover& m : movers) if (std::hypot(m.x - e.x, m.z - e.z) < 0.7 * m.len + 0.3 && (m.id == 0) == e.own && m.kind == e.kind && (!b || std::hypot(m.x - e.x, m.z - e.z) < std::hypot(b->x - e.x, b->z - e.z))) b = &m; if (!b || (q.want == 1 && b->len > 8) || (q.want == 4 && b->len <= 8)) continue; q.who = b->id; q.at = t; q.v = e.speed; break; }
    if (q.at < 0) return; for (const Mover& m : movers) if (m.id == q.who) { q.x = m.x; q.y = m.y; q.z = m.z; q.h = m.heading; }
    if (q.dist > 0) { look.on = true; look.car = 0; look.turn = 0; look.fov = 50; look.x = q.x; look.y = q.y; look.z = q.z; look.bearing = q.h * 57.29578 + q.bearing; look.dist = q.dist; look.up = q.up; look.aim = q.aim; }
    if (!q.held && t - q.at >= q.age) { q.held = true; std::fprintf(stderr, "SPLASHHELD %d kind %d age %.2f speed %.1f at %.0f,%.0f\n", q.serial, q.want, t - q.at, q.v, q.x, q.z); } if (q.held) paused = true;
  }
  void step(godot::Node3D* root, double dt, double x, double y, double z, const geo::trace::TraceGrid* g, const geo::CityData& city, const geo::ride::RideGraph* graph, double wet, double pour) {
    const auto t0 = std::chrono::steady_clock::now(); auto& ev = splashEvents(); ev.clear(); if (!g || dt <= 0) return; t += dt; if (t > 1800) { t -= 1800; until -= 1800; for (auto& b : bits) b.born -= 1800; for (auto& w : was) w.second.seen -= 1800; }
    if (!haveTubes && graph) { haveTubes = true; for (const auto& e : graph->edgeList) if (e.bore && !e.foot) for (size_t k = 1; k < e.points.size(); k++) { const auto &a = e.points[k - 1], &b = e.points[k]; tubes.push_back({a.x, a.z, b.x, b.z, (e.width > 0 ? e.width : 7) / 2, true, -1e9, -1e9}); } }
    if ((fresh -= dt) < 0) { fresh = 0.5; roads(city, x, z); for (auto i = was.begin(); i != was.end();) i = t - i->second.seen > 3 ? was.erase(i) : std::next(i); }
    int most = 0; for (const Mover& m : movers) {
      const double far_ = std::hypot(m.x - x, m.z - z), v = std::abs(m.speed); if (far_ > (m.kind == 2 ? sp::REACH_FOOT : sp::REACH)) continue; const int in = cover(m.x, m.y, m.z, g); most = std::max(most, m.id == 0 ? in : 0); if (!in && wet < 0.01 && !was.count(m.id * 8)) continue; if (v < 0.2) continue;
      if (!node) build(root); const double s = std::sin(m.heading), c = std::cos(m.heading), go = std::min(v * dt, 1.5), thin = far_ < 14 ? 1.0 : far_ < 26 ? 0.55 : 0.3; const bool car = m.kind == 1, foot = m.kind == 2;
      for (int w = 0; w < (foot ? 1 : car ? 4 : 2); w++) {
        const double f = foot ? 0 : (w < (car ? 2 : 1) ? 1 : -1) * m.len * (car ? 0.31 : 0.30), a = car ? (w & 1 ? 1 : -1) * m.wid * 0.42 : 0, X = m.x + s * f + c * a, Z = m.z + c * f - s * a; Was& q = was[m.id * 8 + w + 1]; q.seen = t; if (in || wet > 0.01) was[m.id * 8].seen = t;
        const float pool = water(X, Z, in, wet, pour); const bool now = pool > 0.35f; const double Y = m.y + 0.012; const bool front = foot || w < (car ? 2 : 1);
        if (foot) { if ((q.run += go) < sp::STEP_M) continue; q.run = 0; if (!now) continue; const double side = (q.wet = !q.wet) ? 0.09 : -0.09, px = X + c * side, pz = Z - s * side; ev.push_back({px, m.y, pz, v, 2, 0.3f, false});
          bit(3, px, Y, pz, 0, 0, 0, sp::RING_R * 0.6, sp::RING_S * 0.7, 0, 0.8, in); for (int i = 0; i < 14; i++) { const double h = rnd() * 6.283, up = std::sqrt(19.6 * sp::HIGH_FOOT * (0.4 + 0.6 * rnd())); bit(5, px, Y, pz, std::sin(h) * 0.5 + s * 0.2, up, std::cos(h) * 0.5 + c * 0.2, 0.010 + 0.010 * rnd(), up / 4.9, 0, 0.9, in); } continue; }
        if (now && v > sp::FROM) {
          const bool bus = car && m.len > 8, own = m.id == 0; const double fast = car ? v / 13 : v / 7, H = (car ? sp::HIGH_CAR * (bus ? sp::HIGH_BUS : 1.f) : sp::HIGH_BIKE) * std::clamp(fast * fast * 0.6 + fast * 0.4, 0.05, 1.2) * (front ? !car && m.len > 3 ? 1.25 : 1 : 0.55), up0 = std::sqrt(19.6 * H), big = 0.55 + 0.45 * pool;
          if (!q.wet && front && (!car || w == 0 || !was[m.id * 8 + 1].wet)) ev.push_back({X, m.y, Z, v, m.kind, (float)std::clamp(fast, 0.1, 1.0), own});
          if (!q.wet) { q.ring = sp::RING_M; q.puff = sp::PUFF_M; q.sk = 0; q.sx = X - s * go; q.sz = Z - c * go; q.st = t - dt; q.owe = sp::DROPS_IN * thin; }
          q.wet = true; q.track = 0; q.in = (float)in; q.owe = std::min(q.owe + go * (car ? sp::DROPS_CAR : sp::DROPS_BIKE) * thin * 2, own ? 40.0 : 12.0);
          for (; q.owe >= 1; q.owe--) {   // the drops go the sheet's way, a little faster: they leave its rim
            const double sd = car ? (rnd() < 0.88 ? a : -a) > 0 ? 1 : -1 : rnd() < 0.5 ? 1 : -1, th = 0.45 + 0.75 * rnd(), sp_ = up0 * 1.13 * std::sqrt(big) * (0.72 + 0.5 * rnd()), up = sp_ * std::sin(th), u = sp_ * std::cos(th) * sp::WIDE * 1.33, b = rnd() * go, r = rnd(), fwd = v * (0.65 + 0.35 * rnd());
            bit(5, X - s * b + c * sd * 0.05, Y, Z - c * b - s * sd * 0.05, c * sd * u + s * fwd, up, -s * sd * u + c * fwd, (car ? 0.018 : 0.013) + (car ? 0.020 : 0.013) * r * r, up / 4.9, 0, 0.95, in, 0, -1, 1, 0, own); }
          if ((q.sheet += go) >= sp::SHEET_M && q.sk >= 0) { sheet(q, X, Z, Y, s, c, up0, big, car, a, in); q.sheet = 0; }
          if ((q.puff += go) >= sp::PUFF_M * (car ? 1.3 : 1)) { q.puff = 0; for (const double sd : {-1.0, 1.0}) { if (car && sd * a < 0) continue; bit(2, X + c * sd * 0.12, m.y + 0.04, Z - s * sd * 0.12, c * sd * up0 * 0.42 + s * v * 0.8, up0 * 0.34, -s * sd * up0 * 0.42 + c * v * 0.8, H * (car ? 1.9 : 1.6), 0.6, 0, 0.5, in); } }
          if ((q.ring += go) >= sp::RING_M * (car ? 2 : 1)) { q.ring = 0; const double o = (rnd() - 0.5) * 0.3; bit(3, X + c * o, Y, Z - s * o, 0, 0, 0, sp::RING_R * (car ? 1.9 : 1.25) * (0.7 + 0.6 * rnd()), sp::RING_S, 0, 1, in); }
        } else {
          if (q.wet) { if (q.sk > 0) { const double fast = car ? v / 13 : v / 7, H = (car ? sp::HIGH_CAR * (m.len > 8 ? sp::HIGH_BUS : 1.f) : sp::HIGH_BIKE) * std::clamp(fast * fast * 0.6 + fast * 0.4, 0.05, 1.2) * (front ? !car && m.len > 3 ? 1.25 : 1 : 0.55); sheet(q, X, Z, Y, s, c, std::sqrt(19.6 * H), 0, car, a, q.in); } q.sk = -1; q.wet = false; q.track = sp::TRACK_M; q.run = 0; }
          if (q.track > 0 && wet < 0.01) { q.track -= go; if ((q.run += go) >= 0.5) { bit(6, X - s * q.run / 2, Y - 0.004, Z - c * q.run / 2, s * q.run * 1.1, 0, c * q.run * 1.1, car ? 0.17 : 0.045, sp::TRACK_S, 0, std::clamp(q.track / sp::TRACK_M, 0.1, 1.0), q.in); q.run = 0; } }
        }
      }
    }
    if (most > 0) for (dripOwe += dt * sp::DRIPS_S * 5; dripOwe >= 1; dripOwe--) {   // the roof's joints drip into the puddles round the rider (a fifth of the tries meet water)
      const double X = x + (rnd() - 0.5) * 22, Z = z + (rnd() - 0.5) * 22; const Mover* me = nullptr; for (const Mover& m : movers) if (m.id == 0) me = &m; if (!me) break; const int in = cover(X, me->y, Z, g); if (!in || water(X, Z, in, wet, pour) < 0.5f) continue;
      double Y = g->ground(X, Z, me->y); if (in == 2 || std::abs(Y - me->y) > 1) Y = me->y; const double h = in == 1 ? std::min(g->at(X, Z).deckUnder - Y, 9.0) : sp::DRIP_UP, tf = std::sqrt(h / 4.9); if (h < 1) continue; if (!node) build(root);
      bit(1, X, Y + h, Z, 0, 0, 0, 0.05, tf, h, 0.7, in); bit(3, X, Y + 0.012, Z, 0, 0, 0, sp::RING_R * 0.5, sp::RING_S, 0, 0.9, in, tf);
    }
    if (static const bool log = std::getenv("GP_SPLASHLOG") != nullptr; log) { static double left = 0, sum = 0; static int n = 0, evs = 0, tot = 0; sum += std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count(); n++; evs += (int)ev.size(); if ((left -= dt) < 0) { left = 2; tot += evs; int nb = 0; for (const Bit& b : bits) nb += t - b.born < b.life; const Mover* me = nullptr; for (const Mover& m : movers) if (m.id == 0) me = &m; std::printf("SPLASH us=%.1f frames=%d events=%d all=%d live=%d cover=%d movers=%d tubes=%d/%d v=%.1f floor=%.1f y=%.1f ground=%.1f\n", sum / n, n, evs, tot, nb, me ? cover(me->x, me->y, me->z, g) : -1, (int)movers.size(), (int)tubes.size(), (int)std::count_if(segs.begin(), segs.end(), [](const Seg& s) { return s.bore; }), me ? me->speed : -1, [&] { float a, h; double fl = -1e9; if (me) across(me->x, me->z, true, a, h, &fl); return std::max(fl, -999.); }(), me ? me->y : 0, me ? g->at(me->x, me->z).ground : 0); std::fflush(stdout); sum = 0; n = evs = 0; } }
    if (!node) return; const bool live = t < until; node->set_visible(live); if (!live) return;
    B.resize((int64_t)CAP * 16); float* o = B.ptrw(); int n = 0; for (const Bit& b : bits) { if (t - b.born > b.life) continue; const float v[16] = {b.gx, b.size, b.in, b.x, b.gy, b.life, b.e1, b.y, b.gz, b.fall, b.e2, b.z, b.born, b.kind, b.seed, b.k}; std::copy(v, v + 16, o); o += 16; n++; } mm->set_visible_instance_count(n);
    mm->set_buffer(B); mat->set_shader_parameter("now", (float)t);
  }
};
}  // namespace gp
