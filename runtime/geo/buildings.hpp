// geo/buildings.hpp — line-by-line port of the rest of src/render/buildings.ts (the MeshBuilder + caps live in mesh_builder.hpp):
// wall, features, awnings, shop doors, buildBuilding. `// buildings.ts:<line>` marks where each piece starts in the TS. Doubles
// everywhere JS uses numbers; ToInt32 for every bitwise op; Math.round = jsRound; Math.hypot = jsHypot. Compile with -ffp-contract=off.
#pragma once
#include <atomic>
#include "balcony_spots.hpp"
#include "home_windows.hpp"
#include "room_slots.hpp"
#include "tune.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "facade.hpp"
#include "door_side.hpp"
#include "lane_before.hpp"
#include "shop_door.hpp"
#include "facade_fine.hpp"
#include "shopfront.hpp"
#include "json.hpp"
#include "jsnum.hpp"
#include "mesh_builder.hpp"
#include "roofs.hpp"
#include "landmarks/blank_wall.hpp"
#include "flat_rooftops.hpp"

namespace geo {

// ---- constants from facade-material.ts:862-865 ------------------------------------------------------------------------
/** How a vertex says which page it wants; written into the alpha of the colour attribute. */
TUNE(double, KIND_WALL, 0);
TUNE(double, KIND_ATLAS, 1);
TUNE(double, KIND_CURTAIN, 0.5);   // (port) a glass wall in one piece, uv in panes and storeys: shaders/glass.gdshaderinc draws the panes, frames and rooms
TUNE(double, CURTAIN_PANE, 1.5); TUNE(double, CURTAIN_LEAST, 2);   // a pane's width, m; storeys above the street's that make it worth one

/** a wrought-iron rail, its openwork cut in the shader */
TUNE(double, KIND_RAIL, 2);

// buildings.ts:28 a deep (>=1 m) concrete balcony slab's thickness, m: thin ones read as a line across the front
TUNE(double, BALCONY_SLAB_DEEP, 0.28);

using Q4 = std::array<V3, 4>;
using UV4 = std::array<V2, 4>;
/** `at(t, y)`: a point on the wall, t metres along it, y up from the base */
using AtFn = std::function<V3(double, double)>;

// buildings.ts:39
struct AtlasUV { double u0 = 0, v0 = 0, u1 = 0, v1 = 0; };
struct AtlasManifest {
  std::map<std::string, std::vector<AtlasUV>> elements;
  static AtlasManifest fromJson(const Json& j) {
    AtlasManifest m;
    const Json& e = j["elements"];
    for (auto& kv : e.o) {
      std::vector<AtlasUV>& v = m.elements[kv.first];
      for (auto& u : kv.second.a) v.push_back({u["u0"].num(), u["v0"].num(), u["u1"].num(), u["v1"].num()});
    }
    return m;
  }
};

// buildings.ts:162 the weathering channel's "not a building": far below any foot, so the shader leaves the pixel as it was
TUNE(double, NO_FOOT, -10000);
inline void padFoot(MeshBuilder& out, size_t vertices) {
  while (out.uvs2.size() < vertices * 2) { out.uvs2.push_back(NO_FOOT); out.uvs2.push_back(0); }
}

// debugging aid (not in the TS): when set, every wall / feature / roof call records (vertexCount, label)
inline std::vector<std::pair<size_t, std::string>>* traceSink = nullptr;
inline void traceMark(const MeshBuilder& out, const std::string& s) { if (traceSink) traceSink->emplace_back(out.vertexCount(), s); }

// buildings.ts:167
inline V3 rgb(const std::string& hex) {
  std::string h = hex;
  const size_t p = h.find('#');
  if (p != std::string::npos) h.erase(p, 1);
  auto sl = [&](size_t a, size_t b) { return a >= h.size() ? std::string() : h.substr(a, b - a); };
  return {jsParseIntHex(sl(0, 2)) / 255, jsParseIntHex(sl(2, 4)) / 255, jsParseIntHex(sl(4, 6)) / 255};
}

// buildings.ts:176 Pick which painting of an element this cell gets. The grammar hands over a 0-1 `variant`.
inline std::optional<AtlasUV> uvFor(const AtlasManifest& atlas, const std::string& element, double variant) {
  auto it = atlas.elements.find(element);
  if (it == atlas.elements.end() || it->second.empty()) return std::nullopt;
  const auto& set = it->second;
  return set[(size_t)jsMin((double)set.size() - 1, std::floor(variant * (double)set.size()))];
}

// buildings.ts:183 How far the ring runs inward from the middle of edge i, along its inward normal (to the first other edge hit).
inline double depthBehind(const Ring& ring, size_t i) {
  const P2& a = ring[i];
  const P2& b = ring[(i + 1) % ring.size()];
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2, dx = -(b.z - a.z) / L, dz = (b.x - a.x) / L;  // inward, CCW ring
  double best = INFINITY;
  for (size_t j = 0; j < ring.size(); j++) {
    if (j == i) continue;
    const P2& p = ring[j];
    const P2& q = ring[(j + 1) % ring.size()];
    const double ex = q.x - p.x, ez = q.z - p.z, den = dx * ez - dz * ex;
    if (std::fabs(den) < 1e-9) continue;
    const double t = ((p.x - mx) * ez - (p.z - mz) * ex) / den, u = ((p.x - mx) * dz - (p.z - mz) * dx) / den;
    if (t > 0.05 && u >= 0 && u <= 1) best = jsMin(best, t);
  }
  return best;
}

// ---- types the wall code needs (declared further down in the TS, hoisted there) ------------------------------------------
// buildings.ts:549 A passage through a wall: centre along the wall, half-width, crown height.
struct Arch { double t = 0, half = 0, top = 0; bool flat = false; };   // flat (port): a square head, passage_solid.hpp's bays

// buildings.ts:551 What a street-facing wall is on
struct StreetFacing {
  double rate = 0;
  bool main = false;
  /** how far the pavement in front of this wall is above the building's base (a hillside's uphill side) */
  std::optional<double> rise;
  /** wall to kerb (m): an awning stops short of it */
  std::optional<double> pavement;  // number | null | undefined
  bool alley = false;
  /** this wall carries part of the block's corner shop */
  std::optional<CornerShop> corner;
};

// buildings.ts:579
struct AwningRun { double x0, x1, top, drop, valance, depth; };

// buildings.ts:312 something proud of a wall: along it t0-t1 (m from its start), y0-y1 absolute, out to `d` m from the wall plane
struct WallObstacle { double t0, t1, y0, y1, d; std::string kind; };
// buildings.ts:313
struct DrawnWall {
  double ax = 0, az = 0, bx = 0, bz = 0, len = 0;
  double base = 0;                  // the wall's foot, absolute
  std::optional<double> groundTop;  // the ground storey's top, absolute; null where no street-level ground storey
  double top = 0;                   // the wall's top (its eaves), absolute
  std::vector<std::array<double, 2>> shops;  // the shopfront bays along the ground storey, [t0, t1]
  std::vector<WallObstacle> obstacles;
  bool decided = false; std::vector<shop_wish::Span> spans; bool blank = false; double shopY0 = 0;  // (port) blank: a wall with no window; the places decided this building's fronts: whose each stretch is
};
// buildings.ts:325
inline std::vector<DrawnWall>* wallSink = nullptr;

// buildings.ts:333 BURIED STOREYS
TUNE(double, BURY_TOL, 0.35);      // a cell whose foot is more than this under the ground in front of it is drawn as plain wall
inline constexpr double LEAST_WALL = 0.4;   // m: a narrower wall is not drawn at all
TUNE(double, BURY_SHOP, 0.8);      // (port) ... more than this where a real shop is known: it is there, a street that climbs hides the foot of its window
inline thread_local bool PLINTH = false;   // set round one building's build
TUNE(double, BURY_SILL, 0.05); TUNE(double, BURY_GARAGE, 0.9);   // (port) m: a window stays whose sill is this far over the ground; a garage up to this deep
TUNE(double, BURY_RAISE, 2.45);    // (port) m: where a climbing street buries a ground storey's window, shop or gate but leaves this much of the storey over it, the opening stands at the pavement there, shorter (0: plain wall, as before)
TUNE(double, BURY_RAISE_UP, 1.7); TUNE(double, BURY_RAISE_SHOP, 2.9);   // ... and this much for a shop that is drawn in the round: it has its own floor (shop_steps.hpp)
TUNE(double, BURY_OUT, 0.8);       // how far out from the wall the ground is read (m): clear of the building's own flattening
TUNE(double, BURY_STEP, 1.5);      // samples along a cell, at least two
// buildings.ts:338
inline std::function<double(double, double)> wallGround;  // empty = none
// buildings.ts:340 City: the terrain, while it draws its buildings; empty for none (the showcase, landmarks)
inline void setWallGround(std::function<double(double, double)> fn) { wallGround = std::move(fn); }

// buildings.ts:341
inline std::vector<Cell> burySunk(const std::vector<Cell>& cells, const P2& a, double ux, double uz, double nx, double nz, double baseY,
                                  const std::function<double(double, double)>& ground, const std::vector<shop_wish::Span>& shops = {}, double storey = 0) {   // storey: the ground storey's height
  std::map<double, double> memo;
  auto grade = [&](double t) {
    const double k = jsRound(t * 4);
    auto it = memo.find(k);
    if (it == memo.end()) it = memo.emplace(k, ground(a.x + ux * t + nx * BURY_OUT, a.z + uz * t + nz * BURY_OUT) - baseY).first;
    return it->second;
  };
  bool any = false;
  std::vector<Cell> out;
  out.reserve(cells.size());
  for (const Cell& c : cells) {
    if (c.y0 > 20) { out.push_back(c); continue; }
    const double n = jsMax(2, std::ceil((c.x1 - c.x0) / BURY_STEP) + 1);
    double top = -INFINITY;
    for (double i = 0; i < n; i++) top = jsMax(top, grade(c.x0 + (c.x1 - c.x0) * i / (n - 1)));
    if (c.y0 >= top - BURY_TOL) { out.push_back(c); continue; }
    if (!shops.empty() && (c.y0 >= top - BURY_SHOP || (BURY_RAISE > 0 && c.y0 < .5 && std::min(c.y1, storey) - top >= BURY_RAISE_SHOP))) { bool shop = false; for (const auto& s : shops) shop = shop || ((c.x0 + c.x1) / 2 > s.t0 && (c.x0 + c.x1) / 2 < s.t1); if (shop) { out.push_back(c); continue; } }
    // (port) a street that climbs a little hides the foot of a ground storey, not the storey: a window whose sill is clear stays, and a garage, whose door then stands at the pavement (door_side.hpp)
    if (FRONTS && c.y0 < .5) { const Opening* o = facade_fine::openingOf(c.element); const bool garage = c.element.size() > 7 && c.element.compare(c.element.size() - 7, 7, "/garage") == 0, window = c.element.size() > 7 && c.element.compare(c.element.size() - 7, 7, "/window") == 0;
      if ((window && o && c.y1 - (c.y1 - c.y0) * o->y1 >= top + BURY_SILL) || (garage && top < BURY_GARAGE)) { out.push_back(c); continue; } }
    any = true;
    Cell d = c;
    d.element = "buried";
    if (const size_t cut = c.element.rfind('/'); BURY_RAISE > 0 && storey > 0 && c.y0 < .5 && c.y1 <= storey + .05 && cut != std::string::npos && c.y1 - top >= BURY_RAISE) {
      const std::string k = c.element.substr(cut + 1); if (k == "window" || k == "shopfront" || k == "glazed" || k == "carriage" || k == "arcade" || (k == "recessed" && door_side::SIDE && door_side::SIDE->porte)) { Cell e = c; e.y0 = top; d.y1 = top; out.push_back(d); out.push_back(e); continue; }
    }
    if (BURY_RAISE > 0 && storey > 0 && c.y0 >= .5 && c.y1 - top >= BURY_RAISE_UP && c.element.size() > 7 && c.element.compare(c.element.size() - 7, 7, "/window") == 0) { Cell e = c; e.y0 = top; d.y1 = top; out.push_back(d); out.push_back(e); continue; }   // (the storey over a buried one)
    out.push_back(d);
  }
  return any ? out : cells;
}

// buildings.ts:362 how far over the ground storey's top a sign can reach (a hanging blade): obstacles above it are not recorded
TUNE(double, SIGN_REACH, 2.5);
// buildings.ts:364 City: collect the walls of the building it is about to draw into `into`, or stop (nullptr)
inline void recordWalls(std::vector<DrawnWall>* into) { wallSink = into; }

/** `/\/(shopfront|glazed|recessed)$/.test(el)` */
inline bool endsShopGlazedRecessed(const std::string& el) {
  for (const char* s : {"/shopfront", "/glazed", "/recessed"}) {
    const std::string t = s;
    if (el.size() >= t.size() && el.compare(el.size() - t.size(), t.size(), t) == 0) return true;
  }
  return false;
}

// buildings.ts:365
inline void recordWall(std::vector<DrawnWall>& sink, const P2& a, const P2& b, double len, double baseY, const FacadePlan& plan,
                       const std::vector<Cell>& cells, const std::vector<Feature>& features, const std::vector<AwningRun>& runs,
                       const std::vector<Arch>& arches) {
  const Storey* g = plan.storeys.empty() ? nullptr : &plan.storeys[0];
  const bool ground = g && g->kind == "ground" && g->y0 < 0.5;
  // (only what a sign can meet: nothing above the ground storey's top + SIGN_REACH, and nothing on a wall with no street-level ground storey)
  if (!ground) {
    DrawnWall w; w.ax = a.x; w.az = a.z; w.bx = b.x; w.bz = b.z; w.len = len; w.base = baseY; w.groundTop = std::nullopt; w.top = baseY + plan.height;
    sink.push_back(w);
    return;
  }
  const double groundTop = baseY + g->y1;
  std::vector<WallObstacle> obstacles;
  for (const Feature& f : features) {
    if (f.depth <= 0 || baseY + f.y0 > groundTop + SIGN_REACH) continue;
    // a whole-wall band runs past both ends (feature()'s mitre)
    obstacles.push_back({f.x0 ? *f.x0 : -f.depth, f.x1 ? *f.x1 : len + f.depth, baseY + f.y0, baseY + f.y1, f.depth, f.kind});
  }
  for (const AwningRun& r : runs) obstacles.push_back({r.x0, r.x1, baseY + r.top - r.drop - r.valance, baseY + r.top, r.depth, "awning"});
  for (const Arch& h : arches) obstacles.push_back({h.t - h.half, h.t + h.half, baseY, baseY + h.top, 9, "arch"});
  std::vector<std::array<double, 2>> shops;
  for (const Cell& c : cells) if (c.y0 <= 0.5 && endsShopGlazedRecessed(c.element)) shops.push_back({c.x0, c.x1});
  DrawnWall w; w.ax = a.x; w.az = a.z; w.bx = b.x; w.bz = b.z; w.len = len; w.base = baseY; w.groundTop = groundTop; w.top = baseY + plan.height;
  w.shops = shops; w.obstacles = obstacles;
  sink.push_back(std::move(w));
}

inline V3 shadeRgb(const V3& c, double k);  // buildings.ts:1182 (defined below)

// buildings.ts:389 A bay window: three small walls standing out from the facade, each with a window from the style's own cells, and a cap.
inline void bay(MeshBuilder& out, const Feature& f, const AtFn& at, double ux, double uz, double nx, double nz, const FacadePlan& plan,
                const AtlasManifest& atlas, double seed, V3 tint) {
  const double x0 = *f.x0;
  const double x1 = *f.x1;
  const double d = f.depth;
  auto p = [&](double t, double y, double off) -> V3 {
    const V3 q = at(t, y);
    return {q[0] + nx * off, q[1], q[2] + nz * off};
  };
  const auto uv = uvFor(atlas, artOf(plan.style) + "/window", std::fmod((double)(toUint32(seed) >> 3), 97) / 97);
  // (a label's bays may be painted apart from the wall: red bays on a cream block)
  if (truthy(f.body)) tint = rgb(*f.body);
  // [t0, off0, t1, off1]: three faces at 45 deg (angled), a box (square), or a curve in six (rounded)
  std::vector<std::array<double, 4>> faces;
  if (f.shape && *f.shape == "square") {
    faces = {{x0, 0, x0, d}, {x0, d, x1, d}, {x1, d, x1, 0}};
  } else if (f.shape && *f.shape == "rounded") {
    for (int i = 0; i < 6; i++) {
      const double a0 = M_PI * (i / 6.0), a1 = M_PI * ((i + 1) / 6.0);
      const double c = (x0 + x1) / 2, r = (x1 - x0) / 2;
      faces.push_back({c - std::cos(a0) * r, std::sin(a0) * d, c - std::cos(a1) * r, std::sin(a1) * d});
    }
  } else {
    faces = {{x0, 0, x0 + d, d}, {x0 + d, d, x1 - d, d}, {x1 - d, d, x1, 0}};
  }
  const V3 trim = rgb(plan.palette.trim);
  for (const auto& fc : faces) {
    const double t0 = fc[0], o0 = fc[1], t1 = fc[2], o1 = fc[3];
    // outward normal of this face: its direction along the wall turned outward
    const double ex = ux * (t1 - t0) + nx * (o1 - o0);
    const double ez = uz * (t1 - t0) + nz * (o1 - o0);
    const double el = jsOr1(jsHypot({ex, ez}));
    const V3 n{ez / el, 0, -ex / el};
    const Q4 quad{p(t0, f.y0, o0), p(t1, f.y0, o1), p(t1, f.y1, o1), p(t0, f.y1, o0)};
    if (uv) out.quad(quad, n, {{{uv->u0, uv->v1}, {uv->u1, uv->v1}, {uv->u1, uv->v0}, {uv->u0, uv->v0}}}, tint, KIND_ATLAS);
    else out.quad(quad, n, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, tint, KIND_WALL);
  }
  // the cap over it and the soffit under it, in the trim colour
  auto cap = [&](double y, bool up) {
    Q4 pts{p(x0 - 0.05, y, 0), p(x0 + d, y, d + 0.08), p(x1 - d, y, d + 0.08), p(x1 + 0.05, y, 0)};
    if (!up) std::reverse(pts.begin(), pts.end());
    out.quad(pts, {0, up ? 1.0 : -1.0, 0}, {{{0, 0}, {0.3, 0}, {0.3, 0.1}, {0, 0.1}}}, trim, KIND_WALL);
  };
  cap(f.y1, true);
  cap(f.y0, false);
  // a band of trim between storeys on the bay's front
  out.quad({p(x0 + d, f.y1 - 0.25, d + 0.04), p(x1 - d, f.y1 - 0.25, d + 0.04), p(x1 - d, f.y1, d + 0.04), p(x0 + d, f.y1, d + 0.04)},
           {nx, 0, nz}, {{{0, 0}, {0.3, 0}, {0.3, 0.1}, {0, 0.1}}}, trim, KIND_WALL);
}

// buildings.ts:439 A Queen Anne's corner turret: an octagon standing half out of the wall from the first floor up, under a steep eight-sided cap.
inline void turret(MeshBuilder& out, const Feature& f, const AtFn& at, double ux, double uz, double nx, double nz, const FacadePlan& plan,
                   const AtlasManifest& atlas, double seed, const V3& tint) {
  const double r = (*f.x1 - *f.x0) / 2;
  const double c = (*f.x0 + *f.x1) / 2;
  const double out0 = f.depth - r;
  auto p = [&](double a, double y, double rr) -> V3 {
    const V3 q = at(c + std::cos(a) * rr, y);
    const double o = out0 + std::sin(a) * rr;
    return {q[0] + nx * o, q[1], q[2] + nz * o};
  };
  const auto uv = uvFor(atlas, artOf(plan.style) + "/window", std::fmod((double)(toUint32(seed) >> 5), 89) / 89);
  const V3 roof = rgb(plan.palette.roof);
  const V3 trim = rgb(plan.palette.trim);
  const V3 apex = [&]() -> V3 { const V3 q = at(c, f.y1 + r * 2.4); return {q[0] + nx * out0, q[1], q[2] + nz * out0}; }();
  for (int i = 0; i < 8; i++) {
    const double a0 = (M_PI * 2 * i) / 8 + M_PI / 8, a1 = (M_PI * 2 * (i + 1)) / 8 + M_PI / 8;
    const double m = (a0 + a1) / 2;
    // the outward normal, in world terms: along the wall by cos, out of it by sin
    const V3 n{ux * std::cos(m) + nx * std::sin(m), 0, uz * std::cos(m) + nz * std::sin(m)};
    // (wound as the bay's faces are, left to right seen from outside: the angle runs the other way along the wall)
    const Q4 quad{p(a1, f.y0, r), p(a0, f.y0, r), p(a0, f.y1, r), p(a1, f.y1, r)};
    if (uv) out.quad(quad, n, {{{uv->u0, uv->v1}, {uv->u1, uv->v1}, {uv->u1, uv->v0}, {uv->u0, uv->v0}}}, tint, KIND_ATLAS);
    else out.quad(quad, n, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, tint, KIND_WALL);
    // a band of trim at its top, and the cap: eight steep triangles to a point
    out.quad({p(a1, f.y1 - 0.3, r + 0.06), p(a0, f.y1 - 0.3, r + 0.06), p(a0, f.y1, r + 0.06), p(a1, f.y1, r + 0.06)}, n,
             {{{0, 0}, {0.3, 0}, {0.3, 0.1}, {0, 0.1}}}, trim, KIND_WALL);
    out.quad({p(a1, f.y1, r + 0.15), p(a0, f.y1, r + 0.15), apex, apex}, {n[0], 0.5, n[2]}, {{{0, 0}, {0.3, 0}, {0.3, 0.1}, {0, 0.1}}}, roof, KIND_WALL);
  }
}

// buildings.ts:471 A fire escape storey: an iron platform, its railing, and a stair up to the platform above.
inline void fireEscape(MeshBuilder& out, const Feature& f, const AtFn& at, double nx, double nz) {
  const V3 iron{0.12, 0.12, 0.13};
  const double x0 = *f.x0;
  const double x1 = *f.x1;
  const double d = f.depth;
  auto p = [&](double t, double y, double off) -> V3 {
    const V3 q = at(t, y);
    return {q[0] + nx * off, q[1], q[2] + nz * off};
  };
  const double y = f.y0 + 0.05;
  const UV4 flat{{{0, 0}, {0.1, 0}, {0.1, 0.1}, {0, 0.1}}};
  // the platform, top and underside
  out.quad({p(x0, y, d), p(x1, y, d), p(x1, y, 0), p(x0, y, 0)}, {0, 1, 0}, flat, iron, KIND_WALL);  // (.reverse() of [p(x0,y,0), p(x1,y,0), p(x1,y,d), p(x0,y,d)])
  out.quad({p(x0, y - 0.06, 0), p(x1, y - 0.06, 0), p(x1, y - 0.06, d), p(x0, y - 0.06, d)}, {0, -1, 0}, flat, iron, KIND_WALL);
  // the railing: a top rail and a bottom rail on three sides, and uprights
  for (const double ry : {0.95, 0.45}) {
    out.quad({p(x0, y + ry, d), p(x1, y + ry, d), p(x1, y + ry + 0.05, d), p(x0, y + ry + 0.05, d)}, {nx, 0, nz}, flat, iron, KIND_WALL);
    for (const double t : {x0, x1}) {
      out.quad({p(t, y + ry, 0), p(t, y + ry, d), p(t, y + ry + 0.05, d), p(t, y + ry + 0.05, 0)}, {0, 0, 0}, flat, iron, KIND_WALL);
    }
  }
  for (double t = x0; t <= x1 + 0.01; t += 0.5) {
    out.quad({p(t - 0.02, y, d), p(t + 0.02, y, d), p(t + 0.02, y + 1.0, d), p(t - 0.02, y + 1.0, d)}, {nx, 0, nz}, flat, iron, KIND_WALL);
  }
  // the stair: a diagonal strip from this platform's left end to the next one's right end
  const double h = f.y1 - f.y0;
  const double s0 = x0 + 0.2;
  const double s1 = x1 - 0.2;
  const double o = d * 0.55;
  out.quad({p(s0, y, o - 0.3), p(s0, y, o + 0.3), p(s1, y + h, o + 0.3), p(s1, y + h, o - 0.3)}, {0, 1, 0}, flat, iron, KIND_WALL);
}

// buildings.ts:505 A gable on the street wall: a triangle above the cornice, in the wall colour, edged in the trim; and the roof behind it.
inline void gable(MeshBuilder& out, const Feature& f, const AtFn& at, double nx, double nz, double len, const V3& trim, double depth = INFINITY) {
  auto off = [&](const V3& q, double o) -> V3 { return {q[0] + nx * o, q[1], q[2] + nz * o}; };
  const V3 apex = at(len / 2, f.y1);
  const V3 tint = rgb(f.colour);
  const UV4 flat{{{0, 0}, {0.4, 0}, {0.4, 0.2}, {0, 0.2}}};
  out.quad({off(at(0, f.y0), 0.02), off(at(len, f.y0), 0.02), off(apex, 0.02), off(apex, 0.02)}, {nx, 0, nz}, flat, tint, KIND_WALL);
  // the raking cornices along its two top edges
  const std::array<std::array<V3, 2>, 2> rakes{{{at(-0.15, f.y0 - 0.05), apex}, {apex, at(len + 0.15, f.y0 - 0.05)}}};
  for (const auto& rk : rakes) {
    const V3& a0 = rk[0];
    const V3& a1 = rk[1];
    out.quad({off(a0, 0.06), off(a1, 0.06), off({a1[0], a1[1] + 0.22, a1[2]}, 0.06), off({a0[0], a0[1] + 0.22, a0[2]}, 0.06)}, {nx, 0, nz}, flat, trim, KIND_WALL);
  }
  // …and the ROOF behind it: two shingled slopes run back from its raking edges along a ridge, and a second gable closes them at the back.
  // …and never past the back of the building: on a short lot it ran out over the neighbour, a roof in mid-air
  const double deep = jsMin(jsMax(3, jsMin(7, len)), jsMax(1, depth - 0.3));
  auto back = [&](const V3& q) -> V3 { return {q[0] - nx * deep, q[1], q[2] - nz * deep}; };
  const V3 l0 = at(-0.1, f.y0 - 0.05);
  const V3 r0 = at(len + 0.1, f.y0 - 0.05);
  const V3 top{apex[0], apex[1] + 0.12, apex[2]};
  const V3 roof{0.3, 0.29, 0.3};
  // each slope's normal: up and out to its side
  const double across[3] = {r0[0] - l0[0], 0, r0[2] - l0[2]};
  const double al = jsOr1(jsHypot({across[0], across[2]}));
  const double rise = jsMax(0.1, f.y1 - f.y0);
  const double run = len / 2;
  const double k = 1 / jsHypot({rise, run});
  auto sideN = [&](double s) -> V3 { return {(-across[0] / al) * s * rise * k, run * k, (-across[2] / al) * s * rise * k}; };
  out.quad({l0, top, back(top), back(l0)}, sideN(1), flat, roof, KIND_WALL);
  out.quad({top, r0, back(r0), back(top)}, sideN(-1), flat, roof, KIND_WALL);
  out.quad({back(at(0, f.y0)), back(at(len, f.y0)), back(apex), back(apex)}, {-nx, 0, -nz}, flat, tint, KIND_WALL);
}

// buildings.ts:564
inline const std::vector<V3> AWNING_COLOURS{{0.62, 0.14, 0.12}, {0.14, 0.34, 0.22}, {0.13, 0.19, 0.36}, {0.52, 0.1, 0.16}, {0.66, 0.48, 0.16}};
inline const V3 CREAM{0.92, 0.89, 0.8};
inline const std::vector<V3> TRICOLOUR{{0.16, 0.25, 0.58}, {0.93, 0.92, 0.9}, {0.78, 0.14, 0.17}};

// (the wooden shopfronts of shopFrames below, and doors that stand open)
TUNE(bool, SHOP_FRAMES, false); TUNE(double, SHOP_OPEN, 0.16);
TUNE(double, DOOR_EVERY, 5); TUNE(double, DOOR_RATE, 0.85); TUNE(double, DOOR_W, 0.95); TUNE(double, DOOR_H, 2.25); TUNE(double, DOOR_OUT, 0.03); TUNE(double, DOOR_FRAME, 0.07);
inline const std::vector<V3> DOOR_COLOURS{{0.08, 0.08, 0.09}, {0.1, 0.22, 0.16}, {0.35, 0.1, 0.09}, {0.32, 0.22, 0.13}, {0.1, 0.14, 0.26}, {0.55, 0.55, 0.53}};
inline const V3 DOOR_GLASS{0.1, 0.12, 0.14};
// (port) a door in a glass front is a glass door: it stands wholly inside the painted cell's opening and has no pane of its own, so that the room behind shows through it. Off in the code (the tests compare the web game's); tune/city.conf turns it on
TUNE(bool, GLASS_DOORS, false); TUNE(double, GLASS_DOOR_KICK, 0.24);
struct DoorCount { std::atomic<long> all{0}, offGlass{0}, solid{0}; }; inline DoorCount DOORS_MADE;   // (for poi_bays_test tiny)
/** (port) which of the real shops' stretches has the middle of a cell; -1 none */
inline int spanAt(const std::vector<shop_wish::Span>& spans, double t) { for (size_t i = 0; i < spans.size(); i++) if (t > spans[i].t0 && t < spans[i].t1) return (int)i; return -1; }
inline void shopDoors(MeshBuilder& out, const std::vector<Cell>& cells, double seed, const AtFn& at, double nx, double nz, const std::vector<shop_wish::Span>& spans = {}) {
  std::vector<Cell> shop;
  for (const Cell& c : cells) if (c.y0 <= 0.5 && c.y1 - c.y0 > DOOR_H + 0.2 && endsShopGlazedRecessed(c.element)) shop.push_back(c);
  std::stable_sort(shop.begin(), shop.end(), [](const Cell& a, const Cell& b) { return a.x0 - b.x0 < 0; });
  std::vector<std::vector<Cell>> runs;
  for (const Cell& c : shop) {
    if (!runs.empty() && c.x0 - runs.back().back().x1 < 0.1 && (spans.empty() || spanAt(spans, (c.x0 + c.x1) / 2) == spanAt(spans, (runs.back()[0].x0 + runs.back()[0].x1) / 2))) runs.back().push_back(c);
    else runs.push_back({c});
  }
  Rng r = rng(jsXor(seed, 0x5d00a));
  const UV4 FLAT{{{0.02, 0.02}, {0.03, 0.02}, {0.03, 0.03}, {0.02, 0.03}}};
  auto face = [&](double t0, double t1, double y0, double y1, double d, const V3& c) {
    auto o = [&](const V3& p) -> V3 { return {p[0] + nx * d, p[1], p[2] + nz * d}; };
    out.quad({o(at(t0, y0)), o(at(t1, y0)), o(at(t1, y1)), o(at(t0, y1))}, {nx, 0, nz}, FLAT, c, KIND_WALL);
  };
  for (const auto& run : runs) {
    const double len = run.back().x1 - run[0].x0;
    const bool real = !spans.empty() && spanAt(spans, (run[0].x0 + run[0].x1) / 2) >= 0;  // (one shop, one door)
    const double n = real ? 1 : jsMax(1, jsRound(len / DOOR_EVERY));
    for (double k = 0; k < n; k++) {
      if (r() > DOOR_RATE && !real) continue;
      // a cell in this stretch of the run, the door at its left or right edge
      const double want = run[0].x0 + (k + 0.5) * len / n;
      const Cell* c = &run[0];
      for (size_t q = 1; q < run.size(); q++) {
        const Cell& x = run[q];
        if (std::fabs((x.x0 + x.x1) / 2 - want) < std::fabs((c->x0 + c->x1) / 2 - want)) c = &x;
      }
      if (c->x1 - c->x0 < DOOR_W + 0.3) continue;
      const Opening* op = nullptr; for (const auto& o : OPENINGS) if (c->element == o.element) { op = &o; break; }
      const double cw = c->x1 - c->x0, gl = op ? c->x0 + op->x0 * cw : c->x0, gr = op ? c->x0 + op->x1 * cw : c->x1;   // the glass
      if (GLASS_DOORS && (gr - gl < DOOR_W + 2 * DOOR_FRAME || (shop_door::PARTS && !op && c->element.size() > 9 && c->element.compare(c->element.size() - 9, 9, "/recessed") == 0))) { r(); r(); r(); continue; }   // (a painted porch has its door already)
      const double in = GLASS_DOORS ? (double)DOOR_FRAME : 0.12, el = GLASS_DOORS ? gl : c->x0, er = GLASS_DOORS ? gr : c->x1;
      const double t0 = r() < 0.5 ? el + in : er - in - DOOR_W, t1 = t0 + DOOR_W;
      DOORS_MADE.all++; if (t0 - DOOR_FRAME < gl - 1e-6 || t1 + DOOR_FRAME > gr + 1e-6) DOORS_MADE.offGlass++;
      const double y0 = c->y0 + 0.02, top = y0 + DOOR_H;
      const V3 col = DOOR_COLOURS[(size_t)std::floor(r() * (double)DOOR_COLOURS.size())];
      const bool glass = r() < 0.75 || GLASS_DOORS, ajar = SHOP_FRAMES && r() < SHOP_OPEN && !shop_door::PARTS; const V3 mid = at((t0 + t1) / 2, y0); const bool open = ajar && lane_before::opens(mid[0], mid[2], nx, nz);
      if (open) {   // the leaf stands out over the step, the doorway behind it dark and warm
        face(t0 - DOOR_FRAME, t0, y0, top + DOOR_FRAME, DOOR_OUT, col); face(t1, t1 + DOOR_FRAME, y0, top + DOOR_FRAME, DOOR_OUT, col); face(t0, t1, top, top + DOOR_FRAME, DOOR_OUT, col); face(t0, t1, y0, top, DOOR_OUT * 0.5, {0.13, 0.10, 0.075}); face(t0, t1, y0, y0 + 0.5, DOOR_OUT * 0.6, {0.26, 0.21, 0.16});
        const bool left = r() < 0.5; const double h = left ? t0 : t1, lean = (left ? -1 : 1) * 0.22; auto o = [&](double e, double y) -> V3 { const V3 p = at(h + lean * e, y); return {p[0] + nx * e * DOOR_W * 0.97, p[1], p[2] + nz * e * DOOR_W * 0.97}; }; const V3 q0 = o(0, y0), q1 = o(1, y0); const double lx = q1[0] - q0[0], lz = q1[2] - q0[2], ll = std::hypot(lx, lz);
        auto leaf = [&](double e0, double e1, double a, double b, const V3& c) { out.quad({o(e0, a), o(e1, a), o(e1, b), o(e0, b)}, {lz / ll, 0, -lx / ll}, FLAT, c, KIND_WALL); out.quad({o(e1, a), o(e0, a), o(e0, b), o(e1, b)}, {-lz / ll, 0, lx / ll}, FLAT, c, KIND_WALL); };
        leaf(0, 1, y0, y0 + 0.4, col); leaf(0, 0.1, y0 + 0.4, top, col); leaf(0.9, 1, y0 + 0.4, top, col); leaf(0.1, 0.9, top - 0.12, top, col); leaf(0.1, 0.9, y0 + 0.4, top - 0.12, glass ? V3{0.34, 0.38, 0.40} : shadeRgb(col, 0.85)); continue;
      }
      if (GLASS_DOORS && shop_door::PARTS) {   // the parts as boxes with sides; the room shows between them
        auto o = [&](double t, double y, double d) -> V3 { const V3 p = at(t, y); return {p[0] + nx * d, p[1], p[2] + nz * d}; }; const V3 w0 = at(t0, y0), w1 = at(t1, y0); const double wl = std::hypot(w1[0] - w0[0], w1[2] - w0[2]), wx = (w1[0] - w0[0]) / wl, wz = (w1[2] - w0[2]) / wl;
        auto bar = [&](double a, double b, double lo, double hi, double d, const V3& k) { face(a, b, lo, hi, d, k); out.quad({o(a, lo, 0), o(a, lo, d), o(a, hi, d), o(a, hi, 0)}, {-wx, 0, -wz}, FLAT, k, KIND_WALL); out.quad({o(b, lo, d), o(b, lo, 0), o(b, hi, 0), o(b, hi, d)}, {wx, 0, wz}, FLAT, k, KIND_WALL); out.quad({o(a, hi, d), o(b, hi, d), o(b, hi, 0), o(a, hi, 0)}, {0, 1, 0}, FLAT, k, KIND_WALL); };
        const V3 steel{0.60, 0.60, 0.58}; bar(t0 - DOOR_FRAME, t0, y0, top + DOOR_FRAME, 0.07, col); bar(t1, t1 + DOOR_FRAME, y0, top + DOOR_FRAME, 0.07, col); bar(t0, t1, top, top + DOOR_FRAME, 0.07, col);
        bar(t0, t1, y0, y0 + GLASS_DOOR_KICK, 0.045, steel); bar(t0 + .006, t0 + 0.08, y0 + GLASS_DOOR_KICK, top - 0.006, 0.045, col); bar(t1 - 0.08, t1 - .006, y0 + GLASS_DOOR_KICK, top - 0.006, 0.045, col); bar(t0 + 0.08, t1 - 0.08, top - 0.10, top - 0.006, 0.045, col);
        const double hx = t0 - el < er - t1 ? t1 - 0.05 : t0 + 0.024; bar(hx, hx + 0.026, y0 + 0.9, y0 + 1.35, 0.10, steel); continue;
      }
      if (!GLASS_DOORS) DOORS_MADE.solid++;
      const double kick = GLASS_DOORS ? (double)GLASS_DOOR_KICK : 0.4;
      // the frame (sides and head), then the leaf: a kick panel, the glass or a solid panel, a rail, a push bar
      face(t0 - DOOR_FRAME, t0, y0, top + DOOR_FRAME, DOOR_OUT, col);
      face(t1, t1 + DOOR_FRAME, y0, top + DOOR_FRAME, DOOR_OUT, col);
      face(t0, t1, top, top + DOOR_FRAME, DOOR_OUT, col);
      face(t0, t1, y0, y0 + kick, DOOR_OUT * 0.6, col);
      face(t0, t0 + 0.09, y0 + kick, top, DOOR_OUT * 0.6, col);
      face(t1 - 0.09, t1, y0 + kick, top, DOOR_OUT * 0.6, col);
      face(t0 + 0.09, t1 - 0.09, top - 0.12, top, DOOR_OUT * 0.6, col);
      if (!GLASS_DOORS) face(t0 + 0.09, t1 - 0.09, y0 + 0.4, top - 0.12, DOOR_OUT * 0.4, glass ? DOOR_GLASS : shadeRgb(col, 0.85));
      face(t0 + 0.15, t1 - 0.15, y0 + 1.0, y0 + 1.05, DOOR_OUT * 1.6, {0.6, 0.6, 0.58});
    }
  }
}

// ---- wooden shopfronts (this port's own): each shop's bays set in joinery that stands off the wall: a plinth, a post at each end and slim ones between, a head board, a moulding.
// Off in the code, so that the meshes the tests compare stay the web game's; runtime/tune/city.conf turns it on.
TUNE(double, SHOP_CREAM, 0.58);   // the share left in the street's cream; the rest are painted
TUNE(double, SHOP_POST, 0.2); TUNE(double, SHOP_OUT, 0.11); TUNE(double, SHOP_PLINTH, 0.42); TUNE(double, SHOP_MULLION, 0.055); TUNE(double, SHOP_MOULD, 0.1);   // SHOP_OPEN: doors standing open
// buildings.ts:585 SHOP DOORS: along each run of street-level shopfront cells, one door every DOOR_EVERY metres (at least one a run, DOOR_RATE of the time)
// buildings.ts:588
inline const std::vector<V3> SHOP_CREAMS{{0.86, 0.81, 0.69}, {0.90, 0.87, 0.78}, {0.82, 0.77, 0.66}, {0.88, 0.84, 0.72}};
inline const std::vector<V3> SHOP_PAINTS{{0.10, 0.20, 0.15}, {0.36, 0.07, 0.08}, {0.10, 0.15, 0.28}, {0.07, 0.07, 0.08}, {0.24, 0.36, 0.40}, {0.45, 0.30, 0.12}, {0.32, 0.16, 0.24}, {0.55, 0.62, 0.55}, {0.72, 0.42, 0.12}, {0.16, 0.34, 0.36}, {0.62, 0.70, 0.76}, {0.30, 0.17, 0.10}};
inline void shopFrames(MeshBuilder& out, const std::vector<Cell>& cells, const FacadePlan& plan, double seed, const AtFn& at, double ux, double uz, double nx, double nz, const std::vector<shop_wish::Span>& spans = {}) {
  std::vector<Cell> shop; const std::string suf = "/shopfront"; for (const Cell& c : cells) if (c.y0 <= 0.5 && c.element.size() >= suf.size() && c.element.compare(c.element.size() - suf.size(), suf.size(), suf) == 0) shop.push_back(c);
  std::stable_sort(shop.begin(), shop.end(), [](const Cell& a, const Cell& b) { return a.x0 < b.x0; }); Rng r = rng(jsXor(seed, 0x5f7a3)); const UV4 FLAT{{{0.02, 0.02}, {0.03, 0.02}, {0.03, 0.03}, {0.02, 0.03}}};
  auto bar = [&](double t0, double t1, double y0, double y1, double d, const V3& c) {   // a board on the wall, d proud of it
    auto o = [&](double t, double y, double e) -> V3 { const V3 p = at(t, y); return {p[0] + nx * e, p[1], p[2] + nz * e}; };
    out.quad({o(t0, y0, d), o(t1, y0, d), o(t1, y1, d), o(t0, y1, d)}, {nx, 0, nz}, FLAT, c, KIND_WALL); out.quad({o(t0, y1, d), o(t1, y1, d), o(t1, y1, 0), o(t0, y1, 0)}, {0, 1, 0}, FLAT, c, KIND_WALL); out.quad({o(t0, y0, 0), o(t1, y0, 0), o(t1, y0, d), o(t0, y0, d)}, {0, -1, 0}, FLAT, c, KIND_WALL);
    out.quad({o(t0, y0, 0), o(t0, y0, d), o(t0, y1, d), o(t0, y1, 0)}, {-ux, 0, -uz}, FLAT, c, KIND_WALL); out.quad({o(t1, y0, d), o(t1, y0, 0), o(t1, y1, 0), o(t1, y1, d)}, {ux, 0, uz}, FLAT, c, KIND_WALL);
  };
  for (size_t i = 0; i < shop.size();) {
    size_t j = i + 1; double want = 1 + std::floor(r() * 3);
    const int sp = spans.empty() ? -1 : spanAt(spans, (shop[i].x0 + shop[i].x1) / 2); if (sp >= 0) want = 99;  // (a real shop's own stretch, no more and no less)
    while (j < shop.size() && (double)(j - i) < want && std::fabs(shop[j].x0 - shop[j - 1].x1) < 0.3 && (spans.empty() || spanAt(spans, (shop[j].x0 + shop[j].x1) / 2) == sp)) j++;
    const bool cream = r() < SHOP_CREAM; const auto& P = cream ? SHOP_CREAMS : SHOP_PAINTS; const V3 c = P[(size_t)std::floor(r() * (double)P.size())], dark = {c[0] * 0.86, c[1] * 0.86, c[2] * 0.86}; const double x0 = shop[i].x0 + 0.02, x1 = shop[j - 1].x1 - 0.02, y0 = shop[i].y0 + 0.02, y1 = shop[i].y1; const bool panels = r() < 0.6;
    if (x1 - x0 > 1.2 && y1 - y0 > 2.6) {
      const double head = jsMax(y0 + 2.35, y1 - 0.85), O = SHOP_OUT, W = SHOP_POST;
      bar(x0, x0 + W, y0, head, O, c); bar(x1 - W, x1, y0, head, O, c); bar(x0 - 0.02, x0 + W + 0.03, y0, y0 + 0.16, O + 0.03, dark); bar(x1 - W - 0.03, x1 + 0.02, y0, y0 + 0.16, O + 0.03, dark);
      bar(x0, x1, head, y1 - SHOP_MOULD, O, c); bar(x0 - 0.05, x1 + 0.05, y1 - SHOP_MOULD, y1 - 0.01, O + 0.1, c); bar(x0, x1, head - 0.05, head, O + 0.03, dark);
      if (panels) { const double m = 0.09; for (const double e : {x0, x1 - W}) bar(e + W * 0.28, e + W * 0.72, y0 + 0.3, head - m * 2, O + 0.018, dark); }
      for (size_t q = i; q < j; q++) { if (q > i) bar(shop[q].x0 - SHOP_MULLION, shop[q].x0 + SHOP_MULLION, y0, head, O * 0.7, c); }
    }
    i = j;
  }
}

// ---- (port) the door of the house itself, where a front that was guessed to be shops is an ordinary ground floor: two painted leaves under a light, in a stone frame
TUNE(double, HOUSE_DOOR_W, 1.5); TUNE(double, HOUSE_DOOR_H, 2.65);
inline const std::vector<V3> HOUSE_DOORS{{0.09, 0.17, 0.13}, {0.10, 0.14, 0.25}, {0.27, 0.07, 0.07}, {0.24, 0.15, 0.08}, {0.08, 0.08, 0.09}, {0.33, 0.21, 0.11}, {0.22, 0.28, 0.32}};
inline void houseDoor(MeshBuilder& out, const WallPlan& w, const FacadePlan& plan, double seed, const AtFn& at, double nx, double nz) {
  const Storey& g = plan.storeys[0]; const double y0 = g.y0 + 0.06, h = jsMin(HOUSE_DOOR_H, g.y1 - g.y0 - 1.0), t0 = *w.door - HOUSE_DOOR_W / 2, t1 = t0 + HOUSE_DOOR_W;
  if (h < 1.9 || g.y0 > 0.5) return;
  for (const Cell& c : w.cells) if (c.element == "buried" && c.x0 < t1 && c.x1 > t0 && c.y0 < 0.5) return;
  Rng r = rng(jsXor(seed, 0x7d00b)); const V3 col = HOUSE_DOORS[(size_t)std::floor(r() * (double)HOUSE_DOORS.size())], dark = shadeRgb(col, 0.6), stone = rgb(plan.palette.trim);
  const UV4 FLAT{{{0.02, 0.02}, {0.03, 0.02}, {0.03, 0.03}, {0.02, 0.03}}}; const double ux = -nz, uz = nx, top = y0 + h, light = top - 0.42, mid = (t0 + t1) / 2;
  auto box = [&](double a, double b, double lo, double hi, double d, const V3& c) {
    auto o = [&](double t, double y, double e) -> V3 { const V3 p = at(t, y); return {p[0] + nx * e, p[1], p[2] + nz * e}; };
    out.quad({o(a, lo, d), o(b, lo, d), o(b, hi, d), o(a, hi, d)}, {nx, 0, nz}, FLAT, c, KIND_WALL); out.quad({o(a, hi, d), o(b, hi, d), o(b, hi, 0), o(a, hi, 0)}, {0, 1, 0}, FLAT, c, KIND_WALL);
    out.quad({o(a, lo, 0), o(a, lo, d), o(a, hi, d), o(a, hi, 0)}, {-ux, 0, -uz}, FLAT, c, KIND_WALL); out.quad({o(b, lo, d), o(b, lo, 0), o(b, hi, 0), o(b, hi, d)}, {ux, 0, uz}, FLAT, c, KIND_WALL);
  };
  for (const double x : {t0 - 0.18, t1}) box(x, x + 0.18, g.y0, top + 0.16, 0.12, stone);          // the jambs, the lintel, the step
  box(t0 - 0.26, t1 + 0.26, top, top + 0.24, 0.16, stone); box(t0, t1, g.y0, y0 + 0.08, 0.2, shadeRgb(stone, 0.8));
  box(t0, t1, light, top, 0.02, {0.09, 0.11, 0.13}); box(t0, t1, light - 0.07, light, 0.07, dark);    // the light over it
  if (door_side::SIDE) return;   // (its leaves are a piece of their own: door_side.hpp)
  for (const double x : {t0, mid + 0.015}) {
    const double e = x + HOUSE_DOOR_W / 2 - 0.015; box(x, e, y0 + 0.08, light - 0.07, 0.03, col);
    box(x + 0.12, e - 0.12, y0 + 0.24, y0 + 0.85, 0.05, dark); box(x + 0.12, e - 0.12, y0 + 1.0, light - 0.2, 0.05, dark);
    box(x + 0.16, e - 0.16, y0 + 0.28, y0 + 0.81, 0.06, col); box(x + 0.16, e - 0.16, y0 + 1.04, light - 0.24, 0.06, col);
  }
  box(mid + 0.06, mid + 0.1, y0 + 0.95, y0 + 1.12, 0.1, {0.6, 0.5, 0.28});   // the handle
}

// buildings.ts:629 Canvas awnings over the shopfronts of a street-facing wall: a sloping cloth, a valance, the two triangular cheeks.
inline std::vector<AwningRun> awnings(MeshBuilder& out, const std::vector<Cell>& cells, const FacadePlan& plan, double seed, const AtFn& at,
                                      double ux, double uz, double nx, double nz, const StreetFacing& street) {
  std::vector<AwningRun> drawn;
  const Storey* ground = nullptr;
  for (const Storey& s : plan.storeys) if (s.index == 0) { ground = &s; break; }
  if (!ground || street.rate <= 0 || street.alley) return drawn;
  const double fascia = jsMax(2.8, ground->y1 - 0.85);
  // no higher than 3.1 m at the wall, however tall the shop (BUGS.md #16) — but a Paris shop's ground floor is tall: over the window, under the board
  const double top = (plan.dress && plan.dress->haussmann) ? fascia - 0.47 : jsMin(fascia - 0.47, 3.1);
  const double valance = 0.25;
  auto off = [&](const V3& p, double d, double dy) -> V3 { return {p[0] + nx * d, p[1] + dy, p[2] + nz * d}; };
  // a patch of the wall page small enough to read as flat canvas, not as the stone's joints
  const UV4 FLAT{{{0.02, 0.02}, {0.03, 0.02}, {0.03, 0.03}, {0.02, 0.03}}};
  std::vector<Cell> shops;
  for (const Cell& c : cells) {
    const std::string suf = "/shopfront";
    if (c.element.size() >= suf.size() && c.element.compare(c.element.size() - suf.size(), suf.size(), suf) == 0 && c.y0 <= 0.5) shops.push_back(c);
  }
  std::stable_sort(shops.begin(), shops.end(), [](const Cell& p, const Cell& q) { return p.x0 - q.x0 < 0; });
  Rng r = rng(jsXor(seed, 0x0a3b1e5));
  for (size_t i = 0; i < shops.size();) {
    // a run of adjacent shop bays
    size_t j = i + 1;
    const double want = 1 + std::floor(r() * 3);
    while (j < shops.size() && (double)(j - i) < want && std::fabs(shops[j].x0 - shops[j - 1].x1) < 0.3) j++;
    const std::vector<Cell> run(shops.begin() + i, shops.begin() + j);
    i = j;
    if (r() >= street.rate) continue;
    double depth = street.main ? 1.5 + r() * 0.7 : 0.9 + r() * 0.3;
    if (street.pavement) depth = jsMin(depth, jsMax(0.6, *street.pavement - 0.3));
    // on a slope the uphill walls' shopfronts are partly buried; an awning there would lie on the pavement
    const double room = top - valance - 2.3 - jsMax(0, street.rise ? *street.rise : 0);
    if (room < 0.15) continue;
    const double drop = jsMin(depth * 0.36, room);
    if (drop < depth * 0.2) depth = drop / 0.2;
    const double pick = r();
    V3 tint;
    if (pick < 0.25) tint = rgb(plan.palette.accent);
    else tint = AWNING_COLOURS[(size_t)std::floor(r() * (double)AWNING_COLOURS.size())];
    const bool stripes = street.main && r() < 0.5;
    // (a Paris shop's now and then in the tricolour's three stripes, blue, white, red)
    const bool tricolour = plan.style == "haussmann" && r() < 0.07;
    const double x0 = run[0].x0 + 0.08;
    const double x1 = run.back().x1 - 0.08;
    drawn.push_back({x0, x1, top, drop, valance, depth});
    const double n = tricolour ? 3 : stripes ? jsMax(3, jsRound((x1 - x0) / 0.32)) : 1;
    for (double k = 0; k < n; k++) {
      const double a0 = x0 + ((x1 - x0) * k) / n;
      const double a1 = x0 + ((x1 - x0) * (k + 1)) / n;
      const V3 c = tricolour ? TRICOLOUR[(size_t)jsMin(2, std::floor((k / n) * 3))] : (stripes && std::fmod(k, 2) == 1) ? CREAM : tint;
      const V3 wl = at(a0, top);
      const V3 wr = at(a1, top);
      const V3 fl = off(wl, depth, -drop);
      const V3 fr = off(wr, depth, -drop);
      // the cloth, both faces, so it reads from the pavement below and the street beyond
      out.quad({fl, fr, wr, wl}, {nx * 0.36, 0.93, nz * 0.36}, FLAT, c, KIND_WALL);
      out.quad({wl, wr, fr, fl}, {0, -1, 0}, FLAT, {c[0] * 0.6, c[1] * 0.6, c[2] * 0.6}, KIND_WALL);
      // the valance
      const V3 vl = off(fl, 0, -valance);
      const V3 vr = off(fr, 0, -valance);
      out.quad({vl, vr, fr, fl}, {nx, 0, nz}, FLAT, c, KIND_WALL);
      out.quad({fl, fr, vr, vl}, {-nx, 0, -nz}, FLAT, c, KIND_WALL);
    }
    // the cheeks, as degenerate quads (a triangle each), both faces
    const V3 wl = at(x0, top);
    const V3 wr = at(x1, top);
    const V3 fl = off(wl, depth, -drop);
    const V3 fr = off(wr, depth, -drop);
    out.quad({wl, fl, fl, off(wl, 0, 0)}, {-ux, 0, -uz}, FLAT, tint, KIND_WALL);
    out.quad({wl, off(wl, 0, 0), fl, fl}, {-ux, 0, -uz}, FLAT, tint, KIND_WALL);
    out.quad({fr, wr, off(wr, 0, 0), fr}, {ux, 0, uz}, FLAT, tint, KIND_WALL);
    out.quad({fr, fr, off(wr, 0, 0), wr}, {ux, 0, uz}, FLAT, tint, KIND_WALL);
  }
  return drawn;
}

// buildings.ts:709 The things that stick out. Each is a small box: a face proud of the wall, a soffit underneath, and a top the sun lands on.
inline void feature(MeshBuilder& out, const Feature& f, const P2& a, const P2& /*_b*/, double ux, double uz, double nx, double nz, double len,
                    double baseY, const FacadePlan& plan) {
  // A band that runs the whole wall is extended past both ends by its own depth, so it MITRES at the corner.
  const bool full = !f.x0 && !f.x1;
  const double x0 = full ? -f.depth : (f.x0 ? *f.x0 : 0);
  const double x1 = full ? len + f.depth : (f.x1 ? *f.x1 : len);
  if (x1 - x0 < 0.05) return;
  const double d = f.depth;
  const V3 tint = rgb(f.colour);
  const double s = WALL_PAGE_METRES;
  const bool flat = f.flat.value_or(false);
  // (a flat-painted feature reads one small patch of the page, too small to show the stone's joints — as the awnings do)
  const UV4 FLAT_UV{{{0.02, 0.02}, {0.03, 0.02}, {0.03, 0.03}, {0.02, 0.03}}};
  const UV4 uvq = flat ? FLAT_UV : UV4{{{0, 0}, {(x1 - x0) / s, 0}, {(x1 - x0) / s, d / s}, {0, d / s}}};

  auto at = [&](double t, double y, double o) -> V3 { return {a.x + ux * t + nx * o, baseY + y, a.z + uz * t + nz * o}; };

  if (f.kind == "balcony") {
    // A balcony is a THIN slab you stand on plus an openwork rail to lean over — not a solid metre of wall.
    const double slabTop = f.y0 + (f.depth >= 1 ? BALCONY_SLAB_DEEP : 0.14);
    const double railTop = f.y0 + 0.95;
    const V3 railTint = tint;
    // the slab is STONE, the facade's trim — in the rail's dark iron it was a black band seen from any angle
    const V3 slab = rgb(plan.palette.trim);
    if (f.y0 < 16) { const V3 p = at(x0, slabTop, d), q = at(x1, slabTop, d); greens::balcony({p[0], p[1], p[2], q[0], q[2], nx, nz, d}); }   // (port)
    // the slab: edge, top, soffit
    out.quad({at(x0, f.y0, d), at(x1, f.y0, d), at(x1, slabTop, d), at(x0, slabTop, d)}, {nx, 0, nz}, uvq, slab, KIND_WALL);
    out.quad({at(x0, slabTop, 0), at(x1, slabTop, 0), at(x1, slabTop, d), at(x0, slabTop, d)}, {0, 1, 0}, uvq, slab, KIND_WALL);
    out.quad({at(x0, f.y0, d), at(x1, f.y0, d), at(x1, f.y0, 0), at(x0, f.y0, 0)}, {0, -1, 0}, uvq, shadeRgb(slab, 0.8), KIND_WALL);
    // the rail, set at the slab's outer edge, with a lighter cap along the top
    const bool glass = f.glass.value_or(false);
    out.quad({at(x0, slabTop, d), at(x1, slabTop, d), at(x1, railTop, d), at(x0, railTop, d)}, {nx, 0, nz},
             glass ? FLAT_UV : UV4{{{x0, 0}, {x1, 0}, {x1, 1}, {x0, 1}}}, railTint, glass ? KIND_WALL : KIND_RAIL);
    out.quad({at(x0, railTop, d - 0.05), at(x1, railTop, d - 0.05), at(x1, railTop, d), at(x0, railTop, d)}, {0, 1, 0}, uvq,
             rgb(plan.palette.trim), KIND_WALL);
    return;
  }

  // Everything else is a band proud of the wall: a face, a top the sun lands on, and a soffit in shadow.
  out.quad({at(x0, f.y0, d), at(x1, f.y0, d), at(x1, f.y1, d), at(x0, f.y1, d)}, {nx, 0, nz},
           flat ? FLAT_UV : UV4{{{0, 0}, {(x1 - x0) / s, 0}, {(x1 - x0) / s, (f.y1 - f.y0) / s}, {0, (f.y1 - f.y0) / s}}}, tint, KIND_WALL);
  out.quad({at(x0, f.y1, 0), at(x1, f.y1, 0), at(x1, f.y1, d), at(x0, f.y1, d)}, {0, 1, 0}, uvq, tint, KIND_WALL);
  out.quad({at(x0, f.y0, d), at(x1, f.y0, d), at(x1, f.y0, 0), at(x0, f.y0, 0)}, {0, -1, 0}, uvq, shadeRgb(tint, f.kind == "canopy" ? 0.7 : 1), KIND_WALL);
  // A dressed building's parts that stand free (dressWall): a pier, a bracket or a canopy is seen from along the street, so it has ends;
  // a raised parapet or a name panel stands above the roof and is seen from behind, so it has a back.
  const double ys = (f.y1 - f.y0) / s;
  if (!full && (f.kind == "pilaster" || f.kind == "bracket" || f.kind == "canopy" || f.kind == "panel")) {
    out.quad({at(x0, f.y0, 0), at(x0, f.y0, d), at(x0, f.y1, d), at(x0, f.y1, 0)}, {-ux, 0, -uz}, {{{0, 0}, {d / s, 0}, {d / s, ys}, {0, ys}}}, tint, KIND_WALL);
    out.quad({at(x1, f.y0, d), at(x1, f.y0, 0), at(x1, f.y1, 0), at(x1, f.y1, d)}, {ux, 0, uz}, {{{0, 0}, {d / s, 0}, {d / s, ys}, {0, ys}}}, tint, KIND_WALL);
  }
  const double roofline = plan.height + 0.3;
  if ((f.kind == "parapet" || f.kind == "panel") && f.y1 > roofline) {
    const double hy = (f.y1 - plan.height) / s;
    out.quad({at(x1, plan.height, 0), at(x0, plan.height, 0), at(x0, f.y1, 0), at(x1, f.y1, 0)}, {-nx, 0, -nz},
             {{{0, 0}, {(x1 - x0) / s, 0}, {(x1 - x0) / s, hy}, {0, hy}}}, shadeRgb(tint, 0.85), KIND_WALL);
  }
}

// buildings.ts:200 Build one wall of a building, from corner `a` to corner `b`, at the plan's storey heights.
// (port) Two false rooms that meet at a building's corner would show a line of sight no real room has. So at every outward corner one wall keeps its rooms
// and the other's panes within CORNER_CLEAR of it are closed (blinds, a display's back board): facade-material.gdshaderinc paneClosed.
TUNE(double, CORNER_CLEAR, 7);       // metres of wall
TUNE(double, CORNER_TURN, 0.94);     // cosine: walls that turn less than this are one front
TUNE(double, BLIND_WALLS, 0.35); TUNE(double, BLIND_LEN, 8); TUNE(double, BLIND_HEIGHT, 7);   // San Francisco: this share of the shop buildings have side walls so long and high without windows
constexpr double CORNER_CODE = 100;  // added to uv2.y's integer part
constexpr double WINDOW_CODE = 256;  // times 1..WINDOW_KINDS, added to the same: one number a window (worked out per pixel from where the window stands, it broke into speckle)
constexpr uint32_t WINDOW_KINDS = home_windows::HOME_FIRST - 1;   // (from FIRST on the number says which room is behind: room_slots.hpp)
struct WallRole { bool front = false, face = false; bool shutStart = false, shutEnd = false; int foot = 0; };   // foot (port): the one wall with the house's door
inline void wall(MeshBuilder& out, const P2& a, const P2& b, const FacadePlan& plan, const AtlasManifest& atlas, double seed, double baseY,
                 std::optional<StreetFacing> street = std::nullopt,
                 /** where a passage goes through this wall: its centre `t` along it, half-width, and the arch's height */
                 const std::vector<Arch>& arches = {},
                 /** how far the building runs back behind this wall's middle (a front gable's roof may not run further) */
                 double depth = INFINITY,
                 /** which of the building's features this wall carries (facade.ts planWall `role`; `fronts` below) */
                 WallRole role = WallRole{}) {
  const double dx = b.x - a.x;
  const double dz = b.z - a.z;
  const double len = jsHypot({dx, dz});
  if (len < LEAST_WALL) return;
  const double ux = dx / len;
  const double uz = dz / len;
  // Outward normal for a counter-clockwise ring in a right-handed y-up frame.
  const double nx = uz;
  const double nz = -ux;

  traceMark(out, "wall");
  Street st;
  if (street) { st.pavement = street->pavement; st.main = street->main; st.alley = street->alley; st.corner = street->corner; }
  Role prole; prole.front = role.front; prole.face = role.face; prole.foot = role.foot; if (FRONTS && role.foot && wallGround) { const double ga = wallGround(a.x + ux * .8 + nx * BURY_OUT, a.z + uz * .8 + nz * BURY_OUT), gb = wallGround(a.x + ux * (len - .8) + nx * BURY_OUT, a.z + uz * (len - .8) + nz * BURY_OUT); prole.up = gb > ga + .25 ? 1 : ga > gb + .25 ? -1 : 0; }
  // (port) the real shops on this wall (poi_fronts.hpp): a wall that has one looks on a street, whatever the way in front is
  shop_wish::WallWish wish; std::optional<StreetFacing> shopStreet;
  if (plan.shops) {
    wish = shop_wish::onWall(*plan.shops, a.x, a.z, ux, uz, nx, nz, len, street && street->main);
    prole.wish = &wish;
    if (!wish.shops.empty() && (!street || street->alley)) {
      shopStreet.emplace(); if (street) *shopStreet = *street;
      shopStreet->alley = false; street = shopStreet;
      st.pavement = street->pavement; st.alley = false;
    }
  }
  WallPlan w = planWall(plan, len, seed, street ? &st : nullptr, prole);
  // (port) San Francisco: some shop buildings' side walls have no windows, and an old name painted across them (shop_signs.hpp painted)
  const bool blind = plan.shops && wish.place->shops.fronts.blindWalls && !street && len >= BLIND_LEN && plan.height >= BLIND_HEIGHT && wish.shops.empty() && plan.shops->shops.size() > 0 && shop_wish::chance((uint32_t)(int64_t)(std::fabs(plan.shops->shops[0].x) * 16), 93) < BLIND_WALLS;
  if (blind) {
    std::string stone; for (const Cell& c : w.cells) if (stone.empty() && c.element.size() > 5 && c.element.compare(c.element.size() - 5, 5, "/wall") == 0) stone = c.element;
    if (!stone.empty()) { w.cells.clear(); for (const auto& s : plan.storeys) { Cell c; c.x0 = 0; c.x1 = len; c.y0 = s.y0; c.y1 = s.y1; c.element = stone; w.cells.push_back(c); } std::vector<Feature> f; for (const Feature& q : w.features) if (!q.x0) f.push_back(q); w.features = f; w.spans.clear(); w.door.reset(); }
  }
  if (wallGround) w.cells = burySunk(w.cells, a, ux, uz, nx, nz, baseY, wallGround, w.spans, plan.storeys.empty() || plan.storeys[0].y0 > .5 ? 0 : plan.storeys[0].y1);
  // (port) a house seated at its street front (city_buildings.hpp): under its other walls a plinth, in steps, down to the ground
  if (PLINTH && wallGround) { const int n = std::max(1, (int)std::ceil(len / 2.4)); for (int i = 0; i < n; i++) { const double x0 = len * i / n, x1 = len * (i + 1) / n; double lo = 0; for (double t : {x0, (x0 + x1) / 2, x1}) for (double o : {.05, 1.0}) lo = std::min(lo, wallGround(a.x + ux * t + nx * o, a.z + uz * t + nz * o) - baseY); if (lo < -.02) { Cell c; c.x0 = x0; c.x1 = x1; c.y0 = lo - .35; c.y1 = 0; c.element = "plinth"; w.cells.push_back(c); } } }
  // (port) the shops of a decided wall are drawn by shopfront.hpp: their cells go, and what low thing of the facade crosses them is cut there
  std::vector<Cell> kept; double shopLow = INFINITY, shopY0 = 0, shopY1 = 0;
  if (!w.spans.empty()) {
    shopY1 = plan.storeys[0].y1;
    const auto inSpan = [&](const Cell& c, const shop_wish::Span& s) { const double m = (c.x0 + c.x1) / 2; return c.y0 < shopY1 - 0.01 && m > s.t0 && m < s.t1; };
    std::vector<shop_wish::Span> good;
    for (shop_wish::Span s : w.spans) {
      if (!s.who && (!street || street->alley)) continue;   // (guessed, and no street in front)
      double r0 = 0, r1 = 0, b0 = 0, b1 = 0; int n = 0, bn = 0;   // (the longest run of it the ground leaves free)
      for (const Cell& c : w.cells) if (inSpan(c, s) && c.y0 < 0.5) { if (c.element == "buried") { n = 0; continue; } if (!n) r0 = c.x0; r1 = c.x1; if (++n > bn) { bn = n; b0 = r0; b1 = r1; } }
      bool ok = bn > 0 && b1 - b0 > 1.6; if (ok && bn < s.bays) { s.bays = bn; s.t0 = b0; s.t1 = b1; }
      for (const Arch& h : arches) ok = ok && !(s.t1 > h.t - h.half && s.t0 < h.t + h.half);
      if (ok) good.push_back(s);
    }
    w.spans = good; const shop_steps::Pave shopPave = [&](double t) { return wallGround(a.x + ux * t + nx * BURY_OUT, a.z + uz * t + nz * BURY_OUT) - baseY; };
    if (wallGround) for (const shop_wish::Span& s : w.spans) shopY0 = std::max(shopY0, std::min((double)BURY_SHOP, wallGround(a.x + ux * (s.t0 + s.t1) / 2 + nx * BURY_OUT, a.z + uz * (s.t0 + s.t1) / 2 + nz * BURY_OUT) - baseY));
    shopY0 = std::max(0.0, std::min(shopY0, shopY1 - 2.9)); const double wallY0 = shopY0;
    for (shop_wish::Span& s : w.spans) { s.floor = wallY0; if (!wallGround || shop_steps::STEPS < .5) continue;   // (port) each shop at the pavement of its own door, not all of a wall at one height (shop_steps.hpp)
      const auto d = shopfront::doorAt(s, shopfront::design(s, *wish.place)); const double t0 = d[0] < s.t1 ? d[0] : s.t0 + .3, t1 = d[0] < s.t1 ? d[1] : s.t1 - .3, g = shop_steps::highest(shopPave, t0, t1);
      if (std::fabs(g - wallY0) > shop_steps::tol(*wish.place)) s.floor = std::max(-(double)shop_steps::STEP_DOWN, std::min(g, shopY1 - shop_steps::STEP_ROOM)); shopY0 = std::max(shopY0, s.floor); }
    for (const Cell& c : w.cells) { bool of = false; for (const auto& s : w.spans) of = of || inSpan(c, s); if (!of) kept.push_back(c); }
    std::vector<Feature> feats;
    for (const Feature& f : w.features) {
      const double f0 = f.x0 ? *f.x0 : 0, f1 = f.x1 ? *f.x1 : len; bool meets = false;
      if (f.y0 < shopY1 && f.y1 > 0) for (const auto& s : w.spans) meets = meets || (f0 < s.t1 && f1 > s.t0);
      if (!meets || f.kind == "gable" || f.kind == "turret") { feats.push_back(f); continue; }
      if (f.y0 > shopY0 + 2.75) { shopLow = std::min(shopLow, f.y0); feats.push_back(f); continue; }
      double at = f0;   // (what is left of it between the shops)
      for (const auto& s : w.spans) { if (s.t1 <= f0 || s.t0 >= f1) continue; if (s.t0 - at > 0.15) { Feature g = f; g.x0 = at; g.x1 = s.t0; feats.push_back(g); } at = std::max(at, s.t1); }
      if (f1 - at > 0.15) { Feature g = f; g.x0 = at; g.x1 = f1; feats.push_back(g); }
    }
    w.features = feats;
    shopfront::plan(w.spans, *wish.place, wish.only, shopY1, shopLow);
    for (shop_wish::Span& s : w.spans) if (s.sign.tall > 0) {   // a tall blade: as high as nothing deep stands out of the wall beside the shop's end
      const double t = s.t1 - 0.17, foot = s.band - 0.3; double top = std::min(plan.height - 0.5, foot + 3.4 + 1.8 * shop_wish::chance(s.seed, 71));
      for (const Feature& f : w.features) if (f.depth > 0.18 && f.y1 > foot - 0.1 && (f.x0 ? *f.x0 : 0) < t + 0.4 && (f.x1 ? *f.x1 : len) > t - 0.4) top = std::min(top, f.y0 - 0.15);
      s.sign.tall = top - foot > 1.9 ? top : 0;
    }
  }
  const std::vector<Cell>& wallCells = w.spans.empty() ? w.cells : kept;
  const V3 tint = rgb(plan.palette.wall);
  // the ground storey's own paint, where the palette gives one: its cells are the ones drawn with the style's own ground element
  const V3 groundTint = truthy(plan.palette.ground) ? rgb(*plan.palette.ground) : tint;
  const std::set<std::string> groundEls{groundArtOf(plan.style) + "/" + plan.ground, artOf(plan.style) + "/carriage"};
  // (…and a label's ground bays, each borrowed from whichever style has the painting: facade.ts Dress.ground)
  const bool borrowed = (plan.dress && plan.dress->ground) || plan.shops;
  auto tintOf = [&](const std::string& el) -> V3 {
    if (groundEls.count(el)) return groundTint;
    if (borrowed) {  // /\/(garage|shopfront|stoop|recessed|arcade)$/.test(el)
      for (const char* sfx : {"/garage", "/shopfront", "/stoop", "/recessed", "/arcade"}) {
        const std::string t = sfx;
        if (el.size() >= t.size() && el.compare(el.size() - t.size(), t.size(), t) == 0) return groundTint;
      }
    }
    return tint;
  };
  const AtFn at = [&](double t, double y) -> V3 { return {a.x + ux * t, baseY + y, a.z + uz * t}; };

  // the cells an arch passes through are left out: the opening is a real hole, and what is left of those cells round the arch is filled with plain wall below
  auto cut = [&](const Cell& c) -> int {
    for (size_t i = 0; i < arches.size(); i++) {
      const Arch& h = arches[i];
      if (c.x1 > h.t - h.half && c.x0 < h.t + h.half && c.y0 < h.top) return (int)i;
    }
    return -1;
  };
  struct Hole { int arch; double x0, x1, y1; };
  std::vector<Hole> holes;  // a Map<Arch, …>: insertion order
  const bool shut = role.shutStart || role.shutEnd;
  room_slots::Wall inside(plan.newWorld ? 1 : 0, plan.use, (uint32_t)(int64_t)(seed + std::floor(a.x) * 31 + std::floor(a.z) * 17), (int)w.bays, (int)plan.storeys.size(), (uint32_t)(int64_t)seed, std::fabs(nx) > std::fabs(nz) ? 1 : 0);
  std::map<int, int> bayOf;   // (how many windows of each storey so far)
  const auto storeyAt = [&](double y0) { int i = 0; for (size_t q = 0; q < plan.storeys.size(); q++) if (plan.storeys[q].y0 <= y0 + 0.6) i = (int)q; return i; };
  auto closeFrom = [&](size_t v) { for (; v < out.vertexCount(); v++) out.closed.push_back((uint32_t)v); };
  // (port) a modern tower is one sheet of glass above its street level
  double curtainFrom = INFINITY;
  if (plan.style == "skyscraper" && !blind && CURTAIN_PANE > 0 && !(plan.dress && plan.dress->blank) && !(plan.dress && plan.dress->balconies)) {
    size_t i0 = 0; while (i0 < plan.storeys.size() && (plan.storeys[i0].kind == "ground" || plan.storeys[i0].y0 < 0.5)) i0++;
    if ((double)(plan.storeys.size() - i0) >= CURTAIN_LEAST) {
      const double y0 = plan.storeys[i0].y0, y1 = plan.storeys.back().y1, nb = jsMax(1, jsRound(len / CURTAIN_PANE)), nf = (double)(plan.storeys.size() - i0); bool hit = false; for (const Arch& h : arches) hit = hit || h.top > y0;
      if (!hit && y1 - y0 > 3) { curtainFrom = y0; out.quad({at(0, y0), at(len, y0), at(len, y1), at(0, y1)}, {nx, 0, nz}, {{{0, 0}, {nb, 0}, {nb, nf}, {0, nf}}}, tint, KIND_WALL + KIND_CURTAIN); }
    }
  }
  for (const Cell& c : wallCells) {
    if (c.y0 > curtainFrom - 0.05) continue;
    const int h = cut(c);
    if (h >= 0) {
      Hole* got = nullptr;
      for (Hole& g : holes) if (g.arch == h) { got = &g; break; }
      if (!got) { holes.push_back({h, INFINITY, -INFINITY, 0}); got = &holes.back(); }
      got->x0 = jsMin(got->x0, c.x0);
      got->x1 = jsMax(got->x1, c.x1);
      got->y1 = jsMax(got->y1, c.y1);
      continue;
    }
    const auto uv = uvFor(atlas, c.element, c.variant);
    if (uv) {
      out.quad({at(c.x0, c.y0), at(c.x1, c.y0), at(c.x1, c.y1), at(c.x0, c.y1)}, {nx, 0, nz},
               {{{uv->u0, uv->v1}, {uv->u1, uv->v1}, {uv->u1, uv->v0}, {uv->u0, uv->v0}}}, truthy(c.tint) ? rgb(*c.tint) : tintOf(c.element), KIND_ATLAS);
      const bool dark = shut && ((role.shutStart && c.x0 < CORNER_CLEAR) || (role.shutEnd && len - c.x1 < CORNER_CLEAR));
      if (dark) closeFrom(out.vertexCount() - 4);
      if (plan.use) {   // the room behind it
        const std::string kind = c.element.substr(c.element.rfind('/') + 1); int slot = -1; const int st = storeyAt(c.y0);
        if (c.y0 < 1.5 && kind != "wall" && kind != "garage" && inside.tall(c.y1 - c.y0)) { slot = !room_slots::ROOMS_ON || (dark && !inside.foot) ? -1 : inside.hall(len);   /* (a foyer goes round the corner: never a guessed shop there) */ if (room_slots::hallSpy) room_slots::hallSpy(plan.use, (int)plan.storeys.size(), slot, at((c.x0 + c.x1) / 2, 0)[0], at((c.x0 + c.x1) / 2, 0)[2], nx, nz, len); }
        if (room_slots::ROOMS_ON && slot < 0 && (kind == "window" || kind == "dormer")) slot = inside.window(st, bayOf[st]++, c.x0, c.x1, plan.storeys[(size_t)st].kind == "ground", dark);
        if (slot < 0 && home_windows::HOMES_ON > .5 && plan.use == building_use::Homes && (kind == "window" || kind == "dormer")) slot = home_windows::DRESS + home_windows::dress((uint32_t)(int64_t)seed, plan.newWorld, plan.storeys[(size_t)st].kind == "ground", st, c.x0);   // (what hangs in it)
        if (slot >= 0) out.rooms.push_back({(uint32_t)out.vertexCount() - 4, (uint32_t)slot});
      }
    } else {
      // No painting for this element: fall back to the seamless wall page, in metres so it tiles honestly.
      const double s = WALL_PAGE_METRES;
      out.quad({at(c.x0, c.y0), at(c.x1, c.y0), at(c.x1, c.y1), at(c.x0, c.y1)}, {nx, 0, nz},
               {{{c.x0 / s, c.y1 / s}, {c.x1 / s, c.y1 / s}, {c.x1 / s, c.y0 / s}, {c.x0 / s, c.y0 / s}}}, truthy(c.tint) ? rgb(*c.tint) : tintOf(c.element), KIND_WALL);
    }
  }

  // the wall round each arch: plain wall page from the hole's edges in to the arch's curve
  const double s0 = WALL_PAGE_METRES;
  auto wq = [&](const std::array<V2, 4>& p) {
    out.quad({at(p[0][0], p[0][1]), at(p[1][0], p[1][1]), at(p[2][0], p[2][1]), at(p[3][0], p[3][1])}, {nx, 0, nz},
             {{{p[0][0] / s0, p[0][1] / s0}, {p[1][0] / s0, p[1][1] / s0}, {p[2][0] / s0, p[2][1] / s0}, {p[3][0] / s0, p[3][1] / s0}}}, tint, KIND_WALL);
  };
  for (const Hole& hr : holes) {
    const Arch& h = arches[(size_t)hr.arch];
    const Hole& r = hr;
    const double l = h.t - h.half;
    const double rr = h.t + h.half;
    const double spring = h.flat ? h.top : h.top * 0.7, crownRise = h.flat ? 0 : h.top * 0.3;
    if (l > r.x0) wq({{{r.x0, 0}, {l, 0}, {l, r.y1}, {r.x0, r.y1}}});
    if (r.x1 > rr) wq({{{rr, 0}, {r.x1, 0}, {r.x1, r.y1}, {rr, r.y1}}});
    const int seg = 10;
    for (int i = 0; i < seg; i++) {
      const double a0 = M_PI * ((double)i / seg);
      const double a1 = M_PI * ((double)(i + 1) / seg);
      const V2 p0{h.t - std::cos(a0) * h.half, spring + std::sin(a0) * crownRise};
      const V2 p1{h.t - std::cos(a1) * h.half, spring + std::sin(a1) * crownRise};
      wq({{p0, p1, {p1[0], r.y1}, {p0[0], r.y1}}});
    }
  }

  // (port) near the rider the moulded parts of facade_fine.hpp stand here; what they replace is left out, what they wrap is thinner and in the wall's own tone
  const bool fineOn = !blind && facade_fine::on(plan, role.front || street.has_value(), len); std::optional<FacadePlan> finePlan; std::string fineTone;
  if (fineOn) {
    facade_fine::wall(w, plan, a.x, a.z, ux, uz, nx, nz, len, baseY, arches, curtainFrom < 1e8);
    const auto fam = facade_fine::familyOf(artOf(plan.style)); fineTone = fam == facade_fine::WOOD ? plan.palette.trim : fam == facade_fine::BRICK ? std::string("#cdc3ab") : plan.palette.wall; finePlan = plan; finePlan->palette.trim = fineTone;
  }
  for (const Feature& f0 : w.features) {
    if (fineOn && facade_fine::owns(f0)) continue;
    std::optional<Feature> f1; if (fineOn && f0.colour == plan.palette.trim) { f1 = f0; f1->colour = fineTone; f1->depth *= facade_fine::thin(f0); } const Feature& f = f1 ? *f1 : f0;
    if (door_side::SIDE && w.porte && arches.empty() && f.kind == "panel" && f.x0 && f.x1 && *f.x0 >= w.porte->x0 - 0.01 && *f.x1 <= w.porte->x1 + 0.01 && f.y1 <= w.porte->y1 + 0.01 && (role.front || (street && !street->alley))) continue;   // (port) the carriage door stands there itself: door_side.hpp
    // nothing that sticks out may cross the opening (a sill, a string course low enough to cut it)
    bool skip = false;
    for (const Arch& h : arches) if (f.y0 < h.top && (f.x1 ? *f.x1 : len) > h.t - h.half && (f.x0 ? *f.x0 : 0) < h.t + h.half) { skip = true; break; }
    if (skip) continue;
    traceMark(out, "feature:" + f.kind);
    const size_t fv0 = out.vertexCount();
    if (f.kind == "bay") bay(out, f, at, ux, uz, nx, nz, plan, atlas, seed, tint);
    else if (f.kind == "turret") turret(out, f, at, ux, uz, nx, nz, plan, atlas, seed, tint);
    else if (f.kind == "fireEscape") fireEscape(out, f, at, nx, nz);
    else if (f.kind == "gable") gable(out, f, at, nx, nz, len, rgb(plan.palette.trim), depth);
    else feature(out, f, a, b, ux, uz, nx, nz, len, baseY, finePlan ? *finePlan : plan);
    if ((f.kind == "bay" || f.kind == "turret") && f.x0 && plan.use == building_use::Homes && home_windows::HOMES_ON > .5)
      for (const uint32_t q : out.panes) if (q >= fv0) out.rooms.push_back({q, (uint32_t)(home_windows::DRESS + home_windows::dress((uint32_t)(int64_t)seed, plan.newWorld, false, storeyAt(out.positions[(size_t)q * 3 + 1] - baseY + .3), *f.x0 + (q - fv0) * .07))});   // (the bay's own room, if it has one, comes after and wins)
    if (room_slots::ROOMS_ON && f.kind == "bay" && plan.use && storeyAt(f.y0) > 0 && !(role.shutStart && *f.x0 < CORNER_CLEAR) && !(role.shutEnd && len - *f.x1 < CORNER_CLEAR))   // (its front pane alone)
      if (const int slot = inside.bay(storeyAt(f.y0), (int)*f.x0); slot >= 0) for (const uint32_t q : out.panes) if (q >= fv0 && out.normals[(size_t)q * 3] * nx + out.normals[(size_t)q * 3 + 2] * nz > 0.99) { out.rooms.push_back({q, (uint32_t)slot}); break; }
    if (f.kind == "bay" || f.kind == "turret") for (size_t v = fv0; v < out.vertexCount(); v++)   // a bay's cheeks and a turret's sides stand round a corner from its front
      if (f.kind == "turret" || out.normals[v * 3] * nx + out.normals[v * 3 + 2] * nz < CORNER_TURN) out.closed.push_back((uint32_t)v);
  }
  traceMark(out, "awnings");
  std::vector<AwningRun> runs;
  if (SHOP_FRAMES && street && arches.empty()) shopFrames(out, wallCells, plan, seed, at, ux, uz, nx, nz);
  if (street && arches.empty()) runs = awnings(out, wallCells, plan, seed, at, ux, uz, nx, nz, *street);
  traceMark(out, "shopDoors");
  if (street && !street->alley && arches.empty()) shopDoors(out, wallCells, seed, at, nx, nz);
  if (!w.spans.empty()) {
    traceMark(out, "shopfront"); const double pave = street && street->pavement ? *street->pavement : 2.0;
    for (shop_wish::Span& s : w.spans) {
      const size_t v = out.vertexCount();
      shopfront::build(out, s, *wish.place, at, ux, uz, nx, nz, s.floor, shopLow, tint, rgb(plan.palette.trim), pave, (role.shutStart && s.t0 < CORNER_CLEAR) || (role.shutEnd && len - s.t1 < CORNER_CLEAR), wallGround ? shop_steps::Pave([&](double t) { return wallGround(a.x + ux * t + nx * BURY_OUT, a.z + uz * t + nz * BURY_OUT) - baseY; }) : shop_steps::Pave{});
      if (shut && ((role.shutStart && s.t0 < CORNER_CLEAR) || (role.shutEnd && len - s.t1 < CORNER_CLEAR))) closeFrom(v);
    }
  }
  const size_t marks0 = door_side::SIDE ? door_side::SIDE->marks.size() : 0;
  if (door_side::SIDE && arches.empty() && (role.front || role.foot || (street && !street->alley))) { double pave = street && street->pavement ? *street->pavement : 2.0; const int k = std::max(2, (int)std::ceil(len / 3)); if (lane_before::DOOR_CLEAR > 0) for (int i = 0; i <= k; i++) { const double t = w.door ? *w.door + ((double)i / k - .5) * 1.5 : len * i / k; pave = std::min(pave, lane_before::before(a.x + ux * t, a.z + uz * t, nx, nz)); }   // (at its door, or all along)
    door_side::wall(w, plan, seed, a.x, a.z, ux, uz, nx, nz, len, baseY, pave, wallGround); }   // (port)
  if (door_side::SEEN) door_side::SEEN(w, plan, role.foot, !street ? 0 : street->alley ? 1 : 2, a.x, a.z, nx, nz, ux, uz, len, baseY, seed, marks0);
  if (w.door && !w.cells.empty()) houseDoor(out, w, plan, seed, at, nx, nz);
  if (blind && blank_wall::BW_ON) { blank_wall::things(out, blank_wall::along({a.x, a.z}, {b.x, b.z}, nx, nz), baseY, baseY + plan.height, {.52, .51, .49}, true, false, KIND_WALL); blank_wall::COUNT++; }   // (port) a side wall without windows: doors, vents, pipes
  if (wallSink) { recordWall(*wallSink, a, b, len, baseY, plan, w.cells, w.features, runs, arches); wallSink->back().decided = plan.shops != nullptr; wallSink->back().spans = w.spans; wallSink->back().shopY0 = shopY0; wallSink->back().blank = blind; }
}

// buildings.ts:956 A glass tint as a fraction under 0.5 added to every vertex alpha (the page kind, an integer): 4 bits a channel,
// code + 1 over GLASS_SCALE, so 0 means none. facade-material.ts decodes it; tune GLASS_SCALE in both together.
TUNE(double, GLASS_SCALE, 8192);
inline double glassCode(const std::string& hex0) {
  std::string hex = hex0;
  const size_t p = hex.find('#');
  if (p != std::string::npos) hex.erase(p, 1);
  const double v = jsParseIntHex(hex);
  const int32_t vi = toInt32(v);
  const int32_t r = (vi >> 20) & 15, g = (vi >> 12) & 15, b = (vi >> 4) & 15;
  return (double)((((r << 8) | (g << 4)) | b)) + 1;
}

// buildings.ts:964 the deepest a wall's depth behind it is told to the shader as (uv2.y's integer part, facade-material vRoomD)
TUNE(double, ROOM_WIDTH_MAX, 60);

// buildings.ts:1115
inline const std::vector<std::string> CORNER_PAINT{"#1f2a44", "#22272b", "#5a1f22", "#24382d", "#2e3f52", "#6b2232", "#141516", "#3d2f24"};
using Streets = std::vector<std::optional<StreetFacing>>;
// buildings.ts:1116 A Paris building's corner shop, if it has one: where two street walls meet at a real angle, or a short cut corner
// (a pan coupe, under 8 m) joins them, six buildings in ten give the corner to one shop (facade.ts CornerShop).
inline Streets cornerShops(const Ring& ring, const Streets& streets, const FacadePlan& plan, double seed) {
  if (!(plan.dress && plan.dress->haussmann) || plan.storeys.empty() || plan.storeys[0].kind != "ground") return streets;
  const long n = (long)ring.size();
  Rng r = rng(jsXor(seed, 0xc0e4));
  if (r() >= 0.6) return streets;
  auto on = [&](long i) -> bool { const auto& s = streets[(size_t)(((i % n) + n) % n)]; return s.has_value() && !s->alley; };
  struct Dir { double x, z, L; };
  auto dir = [&](long i) -> Dir {
    const P2& a = ring[(size_t)(((i % n) + n) % n)];
    const P2& b = ring[(size_t)((((i + 1) % n) + n) % n)];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    return {(b.x - a.x) / L, (b.z - a.z) / L, L};
  };
  const std::string paint = CORNER_PAINT[(size_t)std::floor(r() * (double)CORNER_PAINT.size())];
  const double variant = r();
  auto mark = [&](long i, bool atStart, bool atEnd, Streets& out) {
    const size_t k = (size_t)(((i % n) + n) % n);
    StreetFacing s = *out[k];
    CornerShop cs; cs.atStart = atStart; cs.atEnd = atEnd; cs.paint = paint; cs.variant = variant;
    s.corner = cs;
    out[k] = s;
  };
  for (long i = 0; i < n; i++) {
    const Dir a = dir(i), b = dir(i + 1), c = dir(i + 2);
    // the cut corner: a short street wall between two street walls that turn through a real angle
    if (on(i) && on(i + 1) && on(i + 2) && b.L < 8 && a.L >= 4 && c.L >= 4 && a.x * c.x + a.z * c.z < 0.5) {
      Streets out = streets;
      mark(i, false, true, out); mark(i + 1, true, true, out); mark(i + 2, true, false, out);
      return out;
    }
    // the plain corner
    if (on(i) && on(i + 1) && a.L >= 4 && b.L >= 4 && a.x * b.x + a.z * b.z < 0.5) {
      Streets out = streets;
      mark(i, false, true, out); mark(i + 1, true, false, out);
      return out;
    }
  }
  return streets;
}

// buildings.ts:1158 Which walls carry a building's front (facade.ts planWall `role`). The narrow front — a Victorian's bay window and gable —
// is ONE wall: the longest street wall short enough to be a lot's front (<= 9.5 m), preferring a main street on a corner lot. The walls a
// street sees carry what an apartment block shows the street, its fire escape and bay stacks.
inline std::vector<WallRole> fronts(const Ring& ring, const Streets& streets) {
  auto len = [&](size_t i) { return jsHypot({ring[(i + 1) % ring.size()].x - ring[i].x, ring[(i + 1) % ring.size()].z - ring[i].z}); };
  std::vector<size_t> idx;
  for (size_t i = 0; i < ring.size(); i++) idx.push_back(i);
  // xs.reduce((a, b) => ((streets[b]?.main ? 1 : 0) - (streets[a]?.main ? 1 : 0) || len(b) - len(a)) > 0 ? b : a)
  auto best = [&](const std::vector<size_t>& xs) -> long {
    if (xs.empty()) return -1;
    size_t acc = xs[0];
    for (size_t q = 1; q < xs.size(); q++) {
      const size_t b = xs[q];
      const double m = (streets[b] && streets[b]->main ? 1 : 0) - (streets[acc] && streets[acc]->main ? 1 : 0);
      const double v = jsTruthy(m) ? m : len(b) - len(acc);
      if (v > 0) acc = b;
    }
    return (long)acc;
  };
  bool anyStreet = false;
  for (const auto& s : streets) if (s) anyStreet = true;
  std::vector<size_t> narrow, narrowStreet;
  for (size_t i : idx) if (len(i) <= 9.5 && len(i) >= 3) { narrow.push_back(i); if (streets[i]) narrowStreet.push_back(i); }
  const long front = anyStreet ? best(narrowStreet) : best(narrow);
  const long longest = best(idx);
  // (port) the wall with a San Francisco house's door and garage: the front if it looks on a street, else the best wall that does (a front over 9.5 m has no `front`), an alley's only if there is no other
  std::vector<size_t> open, seen; for (size_t i : idx) if (streets[i] && len(i) >= 3) { seen.push_back(i); if (!streets[i]->alley) open.push_back(i); }
  const long foot = front >= 0 && streets[(size_t)front] && !streets[(size_t)front]->alley ? front : !open.empty() ? best(open) : !seen.empty() ? best(seen) : front >= 0 ? front : longest;
  // (a front in pieces, as the real outlines have them: the door on the longest, the garage on the next one that looks the same way)
  long twin = -1; if (foot >= 0 && streets[(size_t)foot] && !streets[(size_t)foot]->alley && len((size_t)foot) < bay_houses::SFH_PIECE) { std::vector<size_t> same; const auto dir = [&](size_t i, double& x, double& z) { x = (ring[(i + 1) % ring.size()].x - ring[i].x) / len(i); z = (ring[(i + 1) % ring.size()].z - ring[i].z) / len(i); };
    double fx, fz; dir((size_t)foot, fx, fz); for (size_t i : open) if ((long)i != foot && len(i) <= 9.5) { double x, z; dir(i, x, z); if (x * fx + z * fz > .94) same.push_back(i); } twin = best(same); }
  std::vector<WallRole> out;
  for (size_t i : idx) out.push_back({(long)i == front, anyStreet ? streets[i].has_value() : (long)i == longest, false, false, (long)i == foot ? (twin >= 0 ? 2 : 1) : (long)i == twin ? 3 : 0});
  return out;
}

// buildings.ts:1171 A rectangular footprint, which is what the showcase uses and what most of OSM looks like anyway.
inline Ring rectangle(double width, double depth, double cx = 0, double cz = 0) {
  const double w = width / 2;
  const double d = depth / 2;
  return {{cx - w, cz - d}, {cx + w, cz - d}, {cx + w, cz + d}, {cx - w, cz + d}};
}

// buildings.ts:1182
inline V3 shadeRgb(const V3& c, double k) { return {c[0] * k, c[1] * k, c[2] * k}; }

// buildings.ts:1185 a flat roof at `y`, where a set-back storey would not fit
inline void buildRoofOnly(MeshBuilder& out, const Ring& ring, const FacadePlan& plan, double y) {
  RoofSpec s; s.shape = "flat"; s.y = y; s.height = 0; s.colour = rgb(plan.palette.roof);
  buildRoof(out, ring, s);
}

// ---- buildBuildingRaw ---------------------------------------------------------------------------------------------------
/** buildBuildingRaw's `roofSpec?`: what the bake says; each field may be missing */
struct RoofIn {
  std::optional<std::string> shape;
  std::optional<double> height;
  std::optional<double> direction;
  std::optional<V3> colour;
  std::optional<bool> walled;
};
using FacesStreetFn = std::function<std::optional<StreetFacing>(int)>;  // empty function = undefined
using ArchesFn = std::function<std::vector<Arch>(int)>;
inline thread_local bool COURT_ARCHES = false;   // (port) the lookup knows the courts' walls too, as 1000 (k + 1) + i (passage_solid.hpp)

// buildings.ts:999
inline void buildBuildingRaw(MeshBuilder& out, const Ring& ring, const FacadePlan& plan, const AtlasManifest& atlas, double seed, double baseY = 0,
                             const std::optional<RoofIn>& roofSpec = std::nullopt,
                             /** what the region puts on its roofs — chimneys, dormers (roofs.ts `addRoofscape`) */
                             const Roofscape* roofscape = nullptr,
                             /** whether wall i (ring[i] -> ring[i+1]) faces a street, and what kind; the shop awnings go only there */
                             const FacesStreetFn& facesStreet = FacesStreetFn(),
                             /** courtyards: clockwise inner rings, whose walls face into the court (PackedBuilding.holes) */
                             const std::vector<Ring>& holes = {},
                             /** the arches cut through each outer wall i by passages (render/passages.ts `passageArches`) */
                             const ArchesFn& arches = ArchesFn()) {
  // a Paris post-war block's set-back top storeys (facade.ts PostwarDress): the body to the terrace, its rail a raised parapet,
  // then each storey on a ring stepped further in, plain all round
  const std::optional<PostwarDress> pw = plan.dress ? plan.dress->postwar : std::nullopt;
  // a set-back ground storey (PostwarDress.inset): the shops on a ring stepped in, the piers out to the old line, and the storeys above on the full ring over a soffit
  if (pw && pw->inset.value_or(false) && holes.empty() && plan.storeys.size() >= 3 && plan.storeys[0].kind == "ground") {
    const Storey g = plan.storeys[0];
    const Ring inner = roofs::insetRing(ring, POSTWAR_DIM.insetD);
    if (inner.size() >= 3 && insetValid(ring, inner)) {
      FacadePlan ground = plan;
      ground.storeys = {g}; ground.height = g.y1; ground.levels = 1;
      ground.dress->parapet = 0;
      ground.dress->postwar = *pw;
      ground.dress->postwar->attic = 0; ground.dress->postwar->balconies = "none"; ground.dress->postwar->tower = false;
      ground.dress->postwar->coping = false; ground.dress->postwar->frame = false;
      buildBuildingRaw(out, inner, ground, atlas, seed, baseY, std::nullopt, nullptr, facesStreet, {}, arches);
      FacadePlan upper = plan;
      upper.storeys.clear();
      for (size_t q = 1; q < plan.storeys.size(); q++) { Storey s = plan.storeys[q]; s.y0 = s.y0 - g.y1; s.y1 = s.y1 - g.y1; upper.storeys.push_back(s); }
      upper.height = plan.height - g.y1; upper.levels = (double)plan.storeys.size() - 1;
      upper.dress->postwar = *pw; upper.dress->postwar->inset = false;
      buildBuildingRaw(out, ring, upper, atlas, seed, baseY + g.y1, roofSpec, roofscape, facesStreet, {}, arches);
      // the soffit over the recess, facing down
      const size_t base = out.vertexCount(), i0 = out.indices.size();
      capPolygonWithHoles(out, {ring}, baseY + g.y1, shadeRgb(rgb(plan.palette.wall), POSTWAR_DIM.soffitShade), KIND_WALL);
      for (size_t v = base; v < out.vertexCount(); v++) out.normals[v * 3 + 1] = -1;
      for (size_t k = i0; k < out.indices.size(); k += 3) std::swap(out.indices[k], out.indices[k + 1]);
      return;
    }
  }
  if (pw && pw->attic > 0 && holes.empty() && (double)plan.storeys.size() > pw->attic + 2) {
    const size_t n = plan.storeys.size() - (size_t)pw->attic;
    const double bodyH = plan.storeys[n - 1].y1;
    FacadePlan body = plan;
    body.storeys.assign(plan.storeys.begin(), plan.storeys.begin() + n); body.height = bodyH; body.levels = (double)n;
    body.dress->parapet = 0.95;
    body.dress->postwar = *pw; body.dress->postwar->attic = 0;
    buildBuildingRaw(out, ring, body, atlas, seed, baseY, std::nullopt, nullptr, facesStreet, {}, arches);
    Ring inner = ring;
    for (double k = 0; k < pw->attic; k++) {
      const Ring next = roofs::insetRing(inner, pw->atticStep);
      if (next.size() < 3 || !insetValid(inner, next)) return buildRoofOnly(out, inner, plan, baseY + plan.storeys[(size_t)((double)n + k - 1)].y1);
      inner = next;
      const Storey s = plan.storeys[(size_t)((double)n + k)];
      const bool last = k == pw->attic - 1;
      const double y0 = s.y0;
      FacadePlan storey = plan;
      Storey ns = s; ns.y0 = 0; ns.y1 = s.y1 - y0; ns.kind = "top"; ns.index = 0;
      storey.storeys = {ns}; storey.height = s.y1 - y0; storey.levels = 1;
      storey.dress->parapet = last ? 0 : 0.95;
      storey.dress->postwar = *pw; storey.dress->postwar->attic = 0; storey.dress->postwar->balconies = "none"; storey.dress->postwar->frame = false;
      buildBuildingRaw(out, inner, storey, atlas, jsXor(seed, (k + 1) * 0x51ed27), baseY + y0, last ? roofSpec : std::nullopt);
    }
    return;
  }
  Streets streets0;
  for (size_t i = 0; i < ring.size(); i++) {
    std::optional<StreetFacing> s;
    if (facesStreet) s = facesStreet((int)i);
    streets0.push_back(s);
  }
  const Streets streets = cornerShops(ring, streets0, plan, seed);
  std::vector<WallRole> roles = fronts(ring, streets);
  for (size_t i = 0, n = ring.size(); i < n && n > 2; i++) {   // which wall keeps its rooms at the corner between i and i + 1: the street's, then a cut corner, then the longer
    const size_t j = (i + 1) % n; const P2 &p = ring[i], &q = ring[j], &t = ring[(j + 1) % n];
    const double lx = q.x - p.x, lz = q.z - p.z, mx = t.x - q.x, mz = t.z - q.z, L = jsHypot({lx, lz}), M = jsHypot({mx, mz});
    if (L < 0.4 || M < 0.4 || (lx * mx + lz * mz) / (L * M) > CORNER_TURN || lz * mx - lx * mz > 0) continue;   // straight on, or an inward corner
    const auto rank = [&](size_t k, double len) { const auto& s = streets[k]; return (s ? s->alley ? 1000.0 : 2000.0 : 0.0) + (len > 2.5 && len < 8 ? 500 : jsMin(len, 400)); };
    if (rank(i, L) >= rank(j, M)) roles[j].shutStart = true; else roles[i].shutEnd = true;
  }
  for (size_t i = 0; i < ring.size(); i++) {
    std::vector<Arch> as;
    if (arches) as = arches((int)i);
    facade_fine::join(ring, i);   // (port)
    wall(out, ring[i], ring[(i + 1) % ring.size()], plan, atlas, jsXor(seed, (double)i * (double)0x9e3779b1u), baseY, streets[i], as, depthBehind(ring, i), roles[i]);
  }
  traceMark(out, "soffit/courts/roof");
  // a part that starts above the street (OSM min_height: a cantilever, an overhang) has an underside: the soffit, facing down (PARIS_BUGS #307)
  const double y0 = plan.storeys.empty() ? 0 : plan.storeys[0].y0;
  if (y0 > 0.5) {
    const size_t b0 = out.vertexCount(), i0 = out.indices.size();
    std::vector<Ring> rings{ring};
    for (const Ring& h : holes) rings.push_back(h);
    capPolygonWithHoles(out, rings, baseY + y0, shadeRgb(rgb(plan.palette.wall), 0.75), KIND_WALL);
    for (size_t v = b0; v < out.vertexCount(); v++) out.normals[v * 3 + 1] = -1;
    for (size_t k = i0; k < out.indices.size(); k += 3) std::swap(out.indices[k], out.indices[k + 1]);
  }
  // the court walls: a clockwise ring's outward normal (uz, -ux) points into the court (a court's walls carry no shop sign: not recorded)
  std::vector<DrawnWall>* const sink = wallSink;
  wallSink = nullptr;
  for (size_t k = 0; k < holes.size(); k++) {
    const Ring& h = holes[k];
    for (size_t i = 0; i < h.size(); i++) {
      wall(out, h[i], h[(i + 1) % h.size()], plan, atlas, jsXor(jsXor(seed, ((double)k + 7) * (double)0x85ebca6bu), (double)i * (double)0x9e3779b1u), baseY, std::nullopt, COURT_ARCHES && arches ? arches((int)(1000 * (k + 1) + i)) : std::vector<Arch>());
    }
  }
  wallSink = sink;
  const double eaves = baseY + plan.height;
  // no mansard on a single storey (BUGS.md #25) — a low building keeps a flat roof and no lucarnes
  const bool low = plan.height < 7 && roofSpec && roofSpec->shape && *roofSpec->shape == "mansard";
  RoofSpec spec;
  const std::string shapeIn = roofSpec && roofSpec->shape ? *roofSpec->shape : "flat";
  spec.shape = low ? "flat" : shapeIn;
  spec.y = eaves;
  spec.height = low ? 0 : (roofSpec && roofSpec->height ? *roofSpec->height : 0);
  if (roofSpec) spec.direction = roofSpec->direction;
  spec.walled = roofSpec && roofSpec->walled.value_or(false);
  // (a FLAT stucco roof is tar and gravel: the palette's roof is the colour of its tiles, and on a flat top it painted the Sunset and the Marina as acres of orange slabs)
  if (roofSpec && roofSpec->colour) spec.colour = *roofSpec->colour;
  else spec.colour = ((low || shapeIn == "flat") && plan.style == "stucco") ? V3{0.5, 0.49, 0.47} : rgb(plan.palette.roof);
  if (flat_rooftops::ON && spec.shape == "flat") spec.colour = flat_rooftops::flatOf(spec.colour, seed);   // (port)
  const double reached = !holes.empty() ? buildRoofAroundCourts(out, ring, holes, spec) : buildRoof(out, ring, spec);
  // a pitched roof whose insets folded on an awkward outline is drawn flat (roofs.ts) — and the roofscape must know, or its lucarnes stand in the air
  RoofSpec drawn = spec;
  if (reached <= spec.y + 0.01) { drawn.shape = "flat"; drawn.height = 0; }
  // a modern building carries no chimney pots, whatever the city's roofs do
  const bool modern = plan.style == "opera" || plan.style == "operaGlass" || plan.style == "skyscraper";
  if (roofscape && !modern && (roofscape->chimneys || roofscape->dormers || roofscape->waterTanks)) {
    RoofscapeContext ctx;
    ctx.wall = rgb(plan.palette.wall);
    ctx.bayWidth = plan.bayWidth;
    ctx.seed = seed;
    ctx.levels = plan.levels;
    const auto d0 = uvFor(atlas, artOf(plan.style) + "/dormer", 0);
    const auto d1 = d0 ? d0 : uvFor(atlas, artOf(plan.style) + "/window", 0);
    if (d1) ctx.dormerUV = DormerUV{d1->u0, d1->v0, d1->u1, d1->v1};
    const auto scape = addRoofscape(out, ring, drawn, *roofscape, ctx);
    if (facade_fine::COLLECT) for (const auto& q : scape.dormers) facade_fine::dormer(ring, plan, q.x, q.z, q.y, 1.2, 1.5);   // (port)
  }
  if (flat_rooftops::ON && drawn.shape == "flat") {   // (port) San Francisco's roofline (flat_rooftops.hpp)
    int foot = -1; bool gabled = false; const auto gable = plan.dress ? plan.dress->gable : std::optional<bool>();
    for (size_t i = 0; i < ring.size(); i++) { if (roles[i].foot == 1 || roles[i].foot == 2) foot = (int)i; if (roles[i].front && (gable ? *gable : plan.top == "gable")) { const P2 &p = ring[i], &q = ring[(i + 1) % ring.size()]; gabled = std::hypot(q.x - p.x, q.z - p.z) <= (gable && *gable ? 12 : 9.5); } }   // (as facade.hpp gableOn)
    flat_rooftops::build(out, ring, !holes.empty(), plan, foot, gabled, eaves, seed);
  }
}

// buildings.ts:967 One building: every wall of the ring, plus its roof. Adds the weathering channel (uvs2) and the glass tint.
inline void buildBuilding(MeshBuilder& out, const Ring& ring, const FacadePlan& plan, const AtlasManifest& atlas, double seed, double baseY = 0,
                          const std::optional<RoofIn>& roofSpec = std::nullopt, const Roofscape* roofscape = nullptr,
                          const FacesStreetFn& facesStreet = FacesStreetFn(), const std::vector<Ring>& holes = {},
                          const ArchesFn& arches = ArchesFn()) {
  const size_t c0 = out.colors.size();
  const size_t v0 = out.vertexCount();
  facade_fine::building(baseY, 0.001 + 0.998 * (double)(uint32_t)imul((double)toInt32(seed), 2654435761.0) / 4294967296.0);   // (port)
  buildBuildingRaw(out, ring, plan, atlas, seed, baseY, roofSpec, roofscape, facesStreet, holes, arches);
  // the weathering channel: this building's foot and seed on every vertex it just added
  padFoot(out, v0);
  const double foot = baseY;  // a[5] ?? 0
  const double sd0 = 0.75 + 62.5 * (double)(uint32_t)imul((double)toInt32(seed), 2654435761.0) / 4294967296.0, sd = (std::floor(sd0 + .5) + (sd0 - std::floor(sd0 + .5)) * .2) / 64;   // (kept off the half steps of 1/64: the shaders' floor(vFoot.y * 64 + 0.5) broke into speckle there)  // (0 means none: a mesh without the channel reads 0)
  // …and in seed's integer part, how deep the building runs behind this vertex's wall (+1; 0 = a roof or not known)
  const auto& P = out.positions;
  const auto& N = out.normals;
  std::unordered_map<int64_t, double> memo; double lx = NAN, lz = NAN, ld = NAN, ldeep = 0;   // (the TS keys a text of the three whole numbers; the last corner's answer first, a quad's four mostly share it)
  const size_t nv = out.positions.size() / 3;
  for (size_t v = v0; v < nv; v++) {
    const double nx = N[v * 3], ny = N[v * 3 + 1], nz = N[v * 3 + 2];
    double dq = 0;
    if (std::fabs(ny) < 0.4 && ring.size() > 2) {
      const double h = jsHypot({nx, nz}), ux = nx / h, uz = nz / h, d0 = P[v * 3] * ux + P[v * 3 + 2] * uz;
      const double kx = jsRound(ux * 50), kz = jsRound(uz * 50), kd = jsRound(d0); double deep;
      if (kx == lx && kz == lz && kd == ld) deep = ldeep; else {
      const int64_t key = std::isfinite(d0) ? ((int64_t)kx + 64) * (1LL << 52) + ((int64_t)kz + 64) * (1LL << 44) + (int64_t)kd + (1LL << 40) : -1;
      auto it = memo.find(key);
      if (it == memo.end()) {
        deep = 0;
        for (const P2& r : ring) deep = jsMax(deep, std::fabs(d0 - (r.x * ux + r.z * uz)));  // (either side: the footprint lies behind its wall)
        memo.emplace(key, deep);
      } else deep = it->second;
      lx = kx; lz = kz; ld = kd; ldeep = deep; }
      dq = 1 + jsMin(std::floor(deep), ROOM_WIDTH_MAX);
    }
    out.uvs2.push_back(foot);
    out.uvs2.push_back(sd + dq);
  }
  for (const uint32_t v : out.closed) if (v >= v0 && v < nv) out.uvs2[(size_t)v * 2 + 1] += CORNER_CODE;
  out.closed.clear();
  std::unordered_map<uint32_t, uint32_t> roomAt; for (const auto& q : out.rooms) roomAt[q[0]] = q[1];   // (only windows of a facade are in there, never a shop's glass)
  out.rooms.clear();
  for (const uint32_t q : out.panes) if (q >= v0 && q + 4 <= nv) { uint32_t h = ((q - (uint32_t)v0) / 4 + (uint32_t)(std::fabs(sd) * 1e6)) * 2654435761u; h ^= h >> 15; for (uint32_t i = 0; i < 4; i++) out.uvs2[(size_t)(q + i) * 2 + 1] += WINDOW_CODE * (roomAt.count(q) ? (roomAt[q] >= (uint32_t)home_windows::DRESS ? home_windows::HOME_FIRST + roomAt[q] - home_windows::DRESS : room_slots::FIRST + roomAt[q]) : 1 + h % WINDOW_KINDS); }
  out.panes.clear();
  const std::optional<std::string> hex = (plan.dress && plan.dress->glassTint) ? plan.dress->glassTint : plan.glassTint;
  if (!truthy(hex)) return;
  const double f = glassCode(*hex) / GLASS_SCALE;
  auto& c = out.colors;
  for (size_t i = c0 + 3; i < c.size(); i += 4) c[i] = std::floor(c[i] + 1e-6) + (c[i] - std::floor(c[i] + 1e-6) > 0.49 ? KIND_CURTAIN : 0) + jsMin(f, 4095 / GLASS_SCALE);
}

}  // namespace geo
