// zoo.hpp — src/render/zoo.ts: zoo animals, the bison, swans, geese, deer, rabbits and peacocks roaming hand-drawn paddocks. The herds are data (zoo_herds.hpp, written by golden/zoo.ts from the TS's
// HERDS and SPECIES); here where each animal goes, what it does, how deep it wades, its fence, and where its enclosure's boulders stand. The models and the draw: godot/src/zoo_port.cpp.
// TS names kept, `// zoo.ts:N` tags. Golden: port/golden/zoo.ts.
#pragma once
#include "tune.hpp"
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "js_atrig.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "projection.hpp"
#include "zoo_herds.hpp"
#include "zoo_keepouts.hpp"

namespace geo {
namespace zoo {
TUNE(double, HELD_MAX, 3); TUNE(double, LOAD, 1200); TUNE(double, DRAW, 700); TUNE(double, FADE, 0.7); TUNE(double, POST_EVERY, 3); TUNE(double, FENCE_H, 1.9); TUNE(double, MESH_EVERY, 3); TUNE(double, MESH_H, 3.6); TUNE(double, MESH_ALPHA, 0.28); TUNE(double, ROCK_FOOT, 0.85); TUNE(double, DRESS_EDGE, 1.5); TUNE(double, DRESS_GAP, 0.6); TUNE(double, ROCK_CLEAR, 0.5); TUNE(double, SET_OFF, 0.5); TUNE(double, WADE, 0.8);
constexpr double RAILS[3] = {0.55, 1.15, 1.8}, WOOD[3] = {0.42, 0.31, 0.2}, STEEL[3] = {0.2, 0.22, 0.2}, ROCK_H[2] = {1.3, 3.0}, SHRUB_H[2] = {0.9, 2.2};
/** PORT-ONLY: deer on the hills across the Golden Gate (the TS has none outside Paris). The game turns them on; the golden test keeps to the TS's herds */
inline bool marinDeer = false;
/** PORT-ONLY: an animal another one blocks gives up after HELD_MAX s and does something else; the TS's walks on the spot, for good when both block each other. The game turns it on */
inline bool giveWay = false;
/** PORT-ONLY: the buildings and motor roads inside a paddock are kept off (zoo_keepouts.hpp); the TS's giraffes stand in the laboratory with their heads through its roof. The game turns it on */
inline bool keepOff = false;
/** PORT-ONLY: no pens beyond the edge of the baked map (San Francisco's zoo lies 2 km south of it: its lions walked on the water sheet). Drop the test when the map reaches it. The game turns it on */
inline bool skipOffMap = false;
inline bool offMap(const Herd& h) { return h.name.rfind("sfzoo-", 0) == 0; }
inline const std::vector<Herd>& allHerds() {
  static const std::vector<Herd> all = [] {
    std::vector<Herd> h = herds(); if (!marinDeer) return h; struct At { const char* name; double lat, lon; };
    constexpr double R = 0.00022, COS = 0.79;   // a clearing 25 m across, in degrees
    for (const At& a : {At{"headlands-w", 37.82803, -122.49953}, At{"headlands-e", 37.83342, -122.49498}, At{"battery-spencer", 37.83163, -122.48134}, At{"sausalito-ridge", 37.85319, -122.49271}}) {
      std::vector<std::array<double, 2>> ring; for (int i = 0; i < 8; i++) ring.push_back({a.lat + R * std::sin(i * 0.785398), a.lon + R / COS * std::cos(i * 0.785398)});
      const std::string n = a.name; h.push_back({n + "-deer", "deer", ring, {1.02, 0.95}, 0, 0, "", 0, 0, {}, {}}); h.push_back({n + "-does", "doe", ring, {1.03, 1.0, 0.96}, 0, 0, "", 0, 0, {}, {}}); h.push_back({n + "-fawns", "fawn", ring, {1}, 0, 0, "", 0, 0, {}, {}});
    }
    return h; }();
  return all;
}
enum Clip { IDLE = 0, BROWSE, WALK, NCLIPS };
struct ClipInfo { std::string name; double secs = 0; };   // a model's clips in file order (each draws a random start)
using Wet = std::function<bool(double, double)>; using Height = std::function<double(double, double)>; using Surface = std::function<bool(double, double, double&)>;

struct Mulberry { uint32_t a; explicit Mulberry(uint32_t s) : a(s) {} double operator()() { a += 0x6d2b79f5u; uint32_t t = a; t = (t ^ (t >> 15)) * (t | 1u); t ^= t + (t ^ (t >> 7)) * (t | 61u); return (double)(t ^ (t >> 14)) / 4294967296.0; } };
inline double dist(const Point& a, const Point& b) { return jsHypot({a.x - b.x, a.z - b.z}); }
inline bool inside(const Point& p, const std::vector<Point>& poly) { bool c = false; for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) { const Point &a = poly[i], &b = poly[j]; if ((a.z > p.z) != (b.z > p.z) && p.x < ((b.x - a.x) * (p.z - a.z)) / (b.z - a.z) + a.x) c = !c; } return c; }
inline double edgeDist(const Point& p, const std::vector<Point>& poly) { double best = INFINITY; for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) { const Point &a = poly[j], &b = poly[i]; const double dx = b.x - a.x, dz = b.z - a.z, t = jsMax(0, jsMin(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / jsOr1(dx * dx + dz * dz))); best = jsMin(best, jsHypot({p.x - a.x - dx * t, p.z - a.z - dz * t})); } return best; }
inline bool roomy(const Point& p, const std::vector<Point>& poly, double margin) { return inside(p, poly) && edgeDist(p, poly) > margin; }
inline bool clearPath(const Point& a, const Point& b, const std::vector<Point>& poly, double margin) { const double n = std::ceil(dist(a, b)); for (int i = 1; i <= n; i++) { const Point p{a.x + ((b.x - a.x) * i) / n, a.z + ((b.z - a.z) * i) / n}; if (!inside(p, poly) || edgeDist(p, poly) < margin - 0.5) return false; } return true; }

struct Beast { Clip clip = IDLE; int from = -1; double fade = 1, until = 0; bool walking = false; Point target, at; double heading = 0, size = 1, sink = 0, y = 0, held = 0; double t[NCLIPS] = {}, rate[NCLIPS] = {1, 1, 1}; };
struct Rock { double x, z, r, h, spin; std::string kind; };
struct Bar { double road; std::vector<Point> pts; };   // what the paddock's animals keep off: a building's ring (road 0) or a road's line and half width
struct Pen { std::vector<Bar> bars; const Herd* herd; const Species* sp; std::vector<Point> poly; Point centre; std::vector<Beast> beasts; bool ready = false; Mulberry rand; std::vector<Rock> rocks, shrubs; double x0, x1, z0, z1; };
struct Box { double sx, sy, sz, x, y, z, yaw, pitch; };   // a unit box: scaled, turned (yaw then pitch as RotationYawPitchRoll), placed

struct Zoo {
  std::vector<Pen> pens; double time = 0; Wet wet; Surface surface; Height rawHeightAt; std::map<std::string, std::vector<ClipInfo>> clips;
  Zoo(const Projection& proj) {
    const auto& hs = allHerds(); for (size_t i = 0; i < hs.size(); i++) { if (skipOffMap && offMap(hs[i])) continue; Pen p{{}, &hs[i], &speciesOf(hs[i].species), {}, {}, {}, false, Mulberry(0x9e3779b9u ^ (uint32_t)(i * 7919)), {}, {}, INFINITY, -INFINITY, INFINITY, -INFINITY}; double sx = 0, sz = 0;
      for (const auto& q : hs[i].paddock) { const Point v = proj.toLocal({q[0], q[1]}); p.poly.push_back(v); sx += v.x; sz += v.z; p.x0 = jsMin(p.x0, v.x); p.x1 = jsMax(p.x1, v.x); p.z0 = jsMin(p.z0, v.z); p.z1 = jsMax(p.z1, v.z); } p.centre = {sx / (double)p.poly.size(), sz / (double)p.poly.size()}; if (keepOff) for (const KeepOut& k : keepOuts()) if (hs[i].name == k.herd) { Bar b{k.road, {}}; for (const auto& q : k.pts) b.pts.push_back(proj.toLocal({q[0], q[1]})); p.bars.push_back(std::move(b)); } pens.push_back(std::move(p)); }
  }
  static const std::string& habitat(const Pen& p) { return p.herd->habitat.empty() ? p.sp->habitat : p.herd->habitat; }
  bool fits(const Pen& pen, const Point& p) const { const std::string& h = habitat(pen); return h.empty() || wet(p.x, p.z) == (h == "water"); }
  bool fitsAlong(const Pen& pen, const Point& a, const Point& b) const { if (pen.sp->habitat.empty()) return true; const double n = std::ceil(dist(a, b) / 2); for (int i = 1; i < n; i++) if (!fits(pen, {a.x + ((b.x - a.x) * i) / n, a.z + ((b.z - a.z) * i) / n})) return false; return true; }
  bool pastRocks(const Pen& pen, const Point& a, const Point& b) const { const double dx = b.x - a.x, dz = b.z - a.z, L = jsOr1(dx * dx + dz * dz); for (const Rock& r : pen.rocks) { const double t = jsMax(0, jsMin(1, ((r.x - a.x) * dx + (r.z - a.z) * dz) / L)); if (!(jsHypot({a.x + dx * t - r.x, a.z + dz * t - r.z}) > r.r + ROCK_CLEAR)) return false; } return true; }
  bool barred(const Pen& pen, const Point& p, double gap) const { for (const Bar& b : pen.bars) { if (!b.road) { if (inside(p, b.pts) || edgeDist(p, b.pts) < gap) return true; continue; }
    for (size_t i = 0; i + 1 < b.pts.size(); i++) if (edgeDist(p, {b.pts[i], b.pts[i + 1]}) < b.road + gap) return true; } return false; }
  bool barredAlong(const Pen& pen, const Point& a, const Point& b, double gap) const { if (pen.bars.empty()) return false; const double n = std::ceil(dist(a, b)); for (int i = 1; i <= n; i++) if (barred(pen, {a.x + (b.x - a.x) * i / n, a.z + (b.z - a.z) * i / n}, gap)) return true; return false; }
  double sinkAt(const Pen& pen, const Point& p) const { if (!pen.herd->sink || !wet(p.x, p.z)) return 0; const double ground = rawHeightAt(p.x, p.z); double s = ground; if (surface) surface(p.x, p.z, s); return ground - s + pen.herd->sink; }
  bool spot(Pen& pen, const Point* from, Point& out) {   // zoo.ts:573
    for (int k = 0; k < 300; k++) {
      const double rx = pen.rand(), rz = pen.rand(); const Point p{pen.x0 + rx * (pen.x1 - pen.x0), pen.z0 + rz * (pen.z1 - pen.z0)}; if (!roomy(p, pen.poly, pen.sp->margin) || !fits(pen, p) || barred(pen, p, pen.sp->margin)) continue;
      bool bad = false; for (const Rock& r : pen.rocks) bad = bad || dist({r.x, r.z}, p) < r.r + ROCK_CLEAR; if (bad) continue;
      if (from) { const double d = dist(p, *from); if (d < pen.sp->walkMin || d > pen.sp->walkMax || !clearPath(*from, p, pen.poly, pen.sp->margin) || !fitsAlong(pen, *from, p) || !pastRocks(pen, *from, p) || barredAlong(pen, *from, p, pen.sp->margin - 0.5)) continue; }
      for (const Beast& b : pen.beasts) bad = bad || dist(b.walking ? b.target : b.at, p) < pen.sp->spacing; if (bad) continue;
      out = p; return true;
    }
    return false;
  }
  double clipSecs(const Pen& pen, const char* name) const { auto it = clips.find(pen.herd->species); if (it != clips.end()) for (const ClipInfo& c : it->second) if (c.name == name) return c.secs; return 0; }
  static int clipOf(const std::string& n) { return n == "idle" ? IDLE : n == "browse" ? BROWSE : n == "walk" ? WALK : -1; }
  void load(Pen& pen) {   // zoo.ts:624 (the model's clips are in `clips` by now)
    if (pen.herd->rocks || pen.herd->shrubs) dress(pen); const Species& sp = *pen.sp;
    for (const double size : pen.herd->sizes) {
      Beast b; if (!spot(pen, nullptr, b.at)) { if (!habitat(pen).empty()) continue; b.at = pen.centre; }
      for (const ClipInfo& c : clips[pen.herd->species]) { const double r = pen.rand(); const int k = clipOf(c.name); if (k >= 0) b.t[k] = c.secs * r; }
      const double r = pen.rand(); b.until = time + sp.rest0 * r * 2; b.heading = pen.rand() * JS_PI_Z * 2; b.size = size; b.sink = sinkAt(pen, b.at); b.y = rawHeightAt(b.at.x, b.at.z) - b.sink; pen.beasts.push_back(b);
    }
    pen.ready = true;
  }
  void dress(Pen& pen) {   // zoo.ts:656
    const uint32_t seed = 0x51ed27u ^ (uint32_t)(pen.herd->name.size() * 104729) ^ (uint32_t)(int32_t)(int64_t)jsRound(pen.centre.x * 31); Mulberry rand(seed); std::vector<Rock> placed;
    auto scatter = [&](int n, const std::vector<std::string>& kinds, const double* H, double foot, std::vector<Rock>& to) {
      for (int k = 0, got = 0; k < n * 40 && got < n; k++) { const double h = H[0] + (H[1] - H[0]) * rand(), r = foot * h, rx = rand(), rz = rand(); const Point p{pen.x0 + rx * (pen.x1 - pen.x0), pen.z0 + rz * (pen.z1 - pen.z0)};
        bool bad = !roomy(p, pen.poly, r + DRESS_EDGE) || barred(pen, p, r + DRESS_EDGE); for (const Rock& q : placed) bad = bad || dist({q.x, q.z}, p) < q.r + r + DRESS_GAP; if (bad) continue;
        Rock o{p.x, p.z, r, h, 0, kinds[(size_t)got++ % kinds.size()]}; o.spin = rand() * JS_PI_Z * 2; placed.push_back(o); to.push_back(o); } };
    scatter(pen.herd->rocks, pen.herd->rockKinds, ROCK_H, ROCK_FOOT, pen.rocks); scatter(pen.herd->shrubs, pen.herd->shrubKinds, SHRUB_H, 0.4, pen.shrubs);
  }
  std::vector<Box> fence(const Pen& pen) const {   // zoo.ts:726 post and rail; :683 a big cat's posts and top rail (its mesh is a ribbon from post to post)
    const bool mesh = pen.herd->fence == 2; std::vector<Box> o; if (!pen.herd->fence) return o; const auto posts = fencePosts(pen);
    for (size_t i = 0; i < posts.size(); i++) { const auto &p = posts[i], &q = posts[(i + 1) % posts.size()]; const double dx = q[0] - p[0], dz = q[2] - p[2], h = jsHypot({dx, dz}), yaw = jsAtan2(dx, dz), pitch = -jsAtan2(q[1] - p[1], h), len = jsHypot({h, q[1] - p[1]}); const double mx = (p[0] + q[0]) / 2, my = (p[1] + q[1]) / 2, mz = (p[2] + q[2]) / 2;
      if (mesh) { o.push_back({0.1, MESH_H, 0.1, p[0], p[1] + MESH_H / 2, p[2], 0, 0}); o.push_back({0.07, 0.07, len, mx, my + MESH_H, mz, yaw, pitch}); }
      else { o.push_back({0.14, FENCE_H, 0.14, p[0], p[1] + FENCE_H / 2, p[2], 0, 0}); for (const double r : RAILS) o.push_back({0.06, 0.12, len, mx, my + r, mz, yaw, pitch}); } }
    return o;
  }
  std::vector<std::array<double, 3>> fencePosts(const Pen& pen) const { std::vector<std::array<double, 3>> o; const double every = pen.herd->fence == 2 ? MESH_EVERY : POST_EVERY; for (size_t i = 0; i < pen.poly.size(); i++) { const Point &a = pen.poly[i], &b = pen.poly[(i + 1) % pen.poly.size()]; const double n = jsMax(1, jsRound(dist(a, b) / every)); for (int k = 0; k < n; k++) { const double x = a.x + ((b.x - a.x) * k) / n, z = a.z + ((b.z - a.z) * k) / n; o.push_back({x, rawHeightAt(x, z), z}); } } return o; }

  static void play(Beast& b, Clip c) { if (b.clip == c) return; b.from = b.clip; b.clip = c; b.fade = 0; }
  void next(Pen& pen, Beast& b) {   // zoo.ts:772
    const Species& sp = *pen.sp; const double r = pen.rand(); if (r < sp.oddsWalk) { Point t; if (spot(pen, &b.at, t)) { b.target = t; b.walking = true; play(b, WALK); return; } }
    b.walking = false; play(b, r < sp.oddsWalk + sp.oddsIdle ? IDLE : BROWSE); const double g = clipSecs(pen, "browse"); b.until = time + (b.clip == BROWSE && g ? g : sp.rest0 + pen.rand() * (sp.rest1 - sp.rest0)); if (b.clip == BROWSE && g) b.t[BROWSE] = 0;
  }
  void step(Pen& pen, Beast& b, double dt) {   // zoo.ts:789
    const Species& sp = *pen.sp; const double pace = sp.walk * b.size;
    if (b.clip == WALK && b.walking) {
      const double dx = b.target.x - b.at.x, dz = b.target.z - b.at.z; double turn = jsAtan2(dx, dz) - b.heading; turn = jsAtan2(jsSin(turn), jsCos(turn)); b.heading += jsMax(-sp.turn * dt, jsMin(sp.turn * dt, turn));
      double speed = std::fabs(turn) > SET_OFF ? 0 : pace * jsCos(turn); const double reach = (sp.spacing * 2) / 3; const Point ahead{b.at.x + jsSin(b.heading) * reach, b.at.z + jsCos(b.heading) * reach};
      for (const Beast& o : pen.beasts) if (&o != &b && dist(o.at, ahead) < sp.spacing / 2) { speed = 0; break; }
      const Point n{b.at.x + jsSin(b.heading) * speed * dt, b.at.z + jsCos(b.heading) * speed * dt};
      if (jsHypot({dx, dz}) < 1.5 || ((!roomy(n, pen.poly, sp.margin) || !fits(pen, n) || barred(pen, n, sp.margin - 1)) && speed > 0)) { b.walking = false; play(b, IDLE); b.until = time + 2 + pen.rand() * 4; } else b.at = n;
      b.held = speed > 0 || std::fabs(turn) > SET_OFF ? 0 : b.held + dt; if (giveWay && b.held > HELD_MAX) { b.held = 0; b.walking = false; play(b, IDLE); b.until = time + 1 + pen.rand() * 5; }
      b.rate[WALK] = speed > 0 ? jsMax(0.3, speed / pace) : 0.35;
    } else if (time > b.until) next(pen, b);
    b.fade = jsMin(1, b.fade + dt / FADE); const double sink = sinkAt(pen, b.at); b.sink += jsMax(-WADE * dt, jsMin(WADE * dt, sink - b.sink)); b.y = rawHeightAt(b.at.x, b.at.z) - b.sink;
    for (const ClipInfo& c : clips[pen.herd->species]) { const int k = clipOf(c.name); if (k >= 0 && c.secs > 0) b.t[k] = std::fmod(b.t[k] + dt * b.rate[k], c.secs); }
  }
};
}  // namespace zoo
}  // namespace geo
