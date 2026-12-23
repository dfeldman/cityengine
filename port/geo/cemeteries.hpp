// cemeteries.hpp — src/render/cemeteries.ts (gravestone fields, tombs and alleys inside each cemetery's outline). Line-by-line port, TS names kept.
// The TS class `One` lays a cemetery out as a time-sliced generator (`*layout()`); here layout() is a plain function returning the Placed list (the yields are only slicing).
// The Babylon tail (raise: one thin-instanced mesh per proto; place: instance matrices on the ground; Cemeteries.update's NEAR/FAR/SETTLE streaming) is the caller's:
//   proto(p) is the nominal mesh of each part kind; a Placed is its instance (x, z, heading h, scale sx/sy/sz, colour c); the instance matrix is Scale(sx,sy,sz), RotY(h), T(x, ground(x,z) - 0.03, z).
// What the TS read from the game is a plain struct (World): the ways near the outline (graph edges: points, half-width, `row` = an unnamed footway) and the paved areas.
//   Order matters (the alley RNG is seeded by the segment index): worldFor() fixes it - tiles that touch the outline's box +/- WAYS_PAD ascending in tx then tz, an edge once (first wins), in tile order.
//   (the TS's live order is the streaming order of game.ts's graph: not reproducible.) `paved` is empty for a v3 city (game.ts reads pkg.areas, which a tile city leaves empty).
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include "city_data.hpp"
#include "js_atrig.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "json.hpp"
#include "mesh_builder.hpp"
#include "package.hpp"
#include "projection.hpp"

namespace geo {
namespace cemeteries {

// ── tunables (cemeteries.ts:28) ──
TUNE(double, NEAR, 450); TUNE(double, FAR, 750); TUNE(double, CLEAR, 0.9); TUNE(double, EDGE, 1.5);
struct KeepOff { double lat, lon, r; };
inline const std::vector<KeepOff>& KEEP_OFF() { static const std::vector<KeepOff> k = {{48.8382112, 2.3261303, 12.5}}; return k; }  // :36
TUNE(double, PLATE, 0.13);  // :37
TUNE(double, ROW_HALF, 0.45); TUNE(double, ROW_FACE, 0.15); TUNE(double, ROW_END, 0.6); TUNE(double, OCC, 0.5);  // :46-50
TUNE(double, WAYS_PAD, 20);  // the `x0 - 20` window layout() keeps ways in; worldFor() reads the tiles that window touches
TUNE(double, GROUND_SINK, 0.03);  // place(): t.set(p.x, ground - 0.03, p.z)

using RGB = std::array<double, 3>;
enum Proto { P_CHAPEL = 0, P_SLAB, P_STELE, P_CROSS, P_OBELISK, P_TABLET, P_STATUE, P_RAILING, P_LATIN, N_PROTOS };  // :56 PROTOS order
inline const char* protoName(int p) { static const char* n[] = {"chapel", "slab", "stele", "cross", "obelisk", "tablet", "statue", "railing", "latin"}; return n[p]; }

struct Colours {
  RGB limestone{0.78, 0.74, 0.65}, oldLime{0.66, 0.64, 0.58}, moss{0.42, 0.45, 0.36}, soot{0.38, 0.37, 0.35}, greyGranite{0.55, 0.56, 0.56}, darkGranite{0.36, 0.36, 0.38},
      black{0.12, 0.12, 0.13}, pink{0.56, 0.49, 0.47}, redBrown{0.4, 0.31, 0.29}, white{0.92, 0.91, 0.88}, paleGrey{0.72, 0.72, 0.7}, bronze{0.3, 0.37, 0.33},
      gravel{0.5, 0.48, 0.43}, cedar{0.5, 0.43, 0.36};
};
inline const Colours C{};  // :59

enum PlotKind { K_CHAPEL, K_FAMILY, K_LEDGER, K_CROSS, K_OBELISK, K_STATUE, K_OVERGROWN, K_TABLET, K_LATIN, K_KERB, K_TINY };
using StoneList = std::vector<std::pair<RGB, double>>;
/** `w` is Object.entries(mood.w): insertion order */
struct Mood { std::vector<std::pair<PlotKind, double>> w; StoneList stone; };
struct Style {
  double across = 0; std::array<double, 2> gap{0, 0}; double pathEvery = 0, path = 0, along = 0, jitter = 0, turn = 0, empty = 0, patch = 0;
  bool hasGround = false; RGB ground{0, 0, 0};
  bool alleys = false;
  std::vector<std::pair<Mood, double>> moods;
};

inline StoneList cat(StoneList a, const StoneList& b) { a.insert(a.end(), b.begin(), b.end()); return a; }
inline const StoneList& PARIS_GRANITE() { static const StoneList s = {{C.black, 4}, {C.greyGranite, 3}, {C.darkGranite, 2.5}, {C.pink, 0.8}, {C.redBrown, 0.8}}; return s; }  // :87
inline const StoneList& PARIS_LIME() { static const StoneList s = {{C.limestone, 3}, {C.oldLime, 4}, {C.soot, 2}, {C.moss, 1.5}}; return s; }  // :88

/** :90 STYLES */
inline const std::vector<std::pair<std::string, Style>>& STYLES() {
  static const std::vector<std::pair<std::string, Style>> S = [] {
    std::vector<std::pair<std::string, Style>> v;
    { Style s; s.across = 2.7; s.gap = {0.1, 0.4}; s.pathEvery = 4; s.path = 1.2; s.along = 0; s.jitter = 0.12; s.turn = 0.04; s.empty = 0.03; s.patch = 13; s.hasGround = true; s.ground = C.gravel; s.alleys = true;
      s.moods = {
        {{{{K_CHAPEL, 6}, {K_FAMILY, 1}, {K_STATUE, 1}}, PARIS_LIME()}, 3},
        {{{{K_FAMILY, 3}, {K_CROSS, 2}, {K_OVERGROWN, 2}, {K_OBELISK, 1}, {K_STATUE, 1}}, cat(PARIS_LIME(), PARIS_GRANITE())}, 3},
        {{{{K_OVERGROWN, 4}, {K_CROSS, 2}, {K_LEDGER, 1}}, {{C.moss, 3}, {C.soot, 2}, {C.oldLime, 2}}}, 2},
        {{{{K_CHAPEL, 2}, {K_OBELISK, 2}, {K_STATUE, 2}, {K_CROSS, 1}}, PARIS_LIME()}, 1}};
      v.emplace_back("paris-old", s); }
    { Style s; s.across = 2.8; s.gap = {0.2, 0.5}; s.pathEvery = 3; s.path = 1.4; s.along = 0; s.jitter = 0.06; s.turn = 0.02; s.empty = 0.04; s.patch = 15; s.hasGround = true; s.ground = C.gravel; s.alleys = true;
      s.moods = {
        {{{{K_FAMILY, 6}, {K_LEDGER, 2}, {K_CROSS, 1}}, PARIS_GRANITE()}, 4},
        {{{{K_CHAPEL, 5}, {K_FAMILY, 2}}, {{C.limestone, 3}, {C.oldLime, 2}, {C.greyGranite, 1}}}, 2},
        {{{{K_FAMILY, 2}, {K_CROSS, 2}, {K_OBELISK, 1}, {K_OVERGROWN, 1}, {K_STATUE, 0.5}}, cat(PARIS_LIME(), PARIS_GRANITE())}, 2}};
      v.emplace_back("paris-classic", s); }
    { Style s; s.across = 2.9; s.gap = {0.3, 0.6}; s.pathEvery = 3; s.path = 1.6; s.along = 0; s.jitter = 0.04; s.turn = 0.015; s.empty = 0.06; s.patch = 18; s.hasGround = true; s.ground = C.gravel; s.alleys = true;
      s.moods = {
        {{{{K_FAMILY, 8}, {K_LEDGER, 3}, {K_CROSS, 1}, {K_CHAPEL, 0.25}}, PARIS_GRANITE()}, 5},
        {{{{K_FAMILY, 4}, {K_CROSS, 2}, {K_CHAPEL, 0.6}, {K_OBELISK, 0.3}}, {{C.oldLime, 2}, {C.greyGranite, 2}, {C.black, 1}}}, 1.5},
        {{{{K_LATIN, 1}}, {{C.paleGrey, 1}}}, 0.6}};
      v.emplace_back("paris-suburban", s); }
    { Style s; s.across = 2.8; s.gap = {0, 0}; s.pathEvery = 0; s.path = 0; s.along = 1.4; s.jitter = 0; s.turn = 0; s.empty = 0; s.patch = 1000;
      s.moods = {{{{{K_LATIN, 1}}, {{C.white, 1}}}, 1}};
      v.emplace_back("military-cross", s); }
    { Style s; s.across = 2.4; s.gap = {0, 0}; s.pathEvery = 0; s.path = 0; s.along = 1.5; s.jitter = 0; s.turn = 0; s.empty = 0; s.patch = 1000;
      s.moods = {{{{{K_TABLET, 1}}, {{C.white, 1}}}, 1}};
      v.emplace_back("military-tablet", s); }
    { Style s; s.across = 3.2; s.gap = {0.6, 1.6}; s.pathEvery = 0; s.path = 0; s.along = 0; s.jitter = 0.3; s.turn = 0.12; s.empty = 0.25; s.patch = 10;
      s.moods = {{{{{K_TABLET, 5}, {K_OBELISK, 1}, {K_KERB, 2}, {K_CROSS, 1}}, {{C.paleGrey, 3}, {C.oldLime, 2}, {C.cedar, 1}, {C.white, 1}}}, 1}};
      v.emplace_back("us-old", s); }
    { Style s; s.across = 1.4; s.gap = {0.3, 0.8}; s.pathEvery = 0; s.path = 0; s.along = 0; s.jitter = 0.2; s.turn = 0.2; s.empty = 0.2; s.patch = 1000;
      s.moods = {{{{{K_TINY, 1}}, {{C.paleGrey, 2}, {C.white, 1}, {C.cedar, 1}}}, 1}};
      v.emplace_back("pet", s); }
    return v;
  }();
  return S;
}
inline const Style* styleOf(const std::string& id) { for (auto& kv : STYLES()) if (kv.first == id) return &kv.second; return nullptr; }

// ── the library (:128) ──
using UVq = std::array<V2, 4>;
inline const UVq UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
TUNE(double, SINK, -0.6); TUNE(double, RECOLOUR, 1); TUNE(double, KEEP, 0);
inline void cbox(MeshBuilder& o, double x0, double x1, double y0, double y1, double z0, double z1, const RGB& t, double k, bool top = true) {  // :132 box
  o.quad({{{x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}}}, {0, 0, 1}, UV, t, k);
  o.quad({{{x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}}}, {0, 0, -1}, UV, t, k);
  o.quad({{{x1, y0, z1}, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}}}, {1, 0, 0}, UV, t, k);
  o.quad({{{x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}}}, {-1, 0, 0}, UV, t, k);
  if (top) o.quad({{{x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, {x0, y1, z0}}}, {0, 1, 0}, UV, t, k);
}
/** :140 a frustum: base half-sizes (a, b) at y0, top (c, d) at y1 */
inline void taper(MeshBuilder& o, double a, double b, double c, double d, double y0, double y1, const RGB& t, double k) {
  const double B[4][2] = {{-a, -b}, {a, -b}, {a, b}, {-a, b}};
  const double T[4][2] = {{-c, -d}, {c, -d}, {c, d}, {-c, d}};
  for (int i = 0; i < 4; i++) {
    const int j = (i + 1) % 4;
    const double mx = (B[i][0] + B[j][0]) / 2, mz = (B[i][1] + B[j][1]) / 2;
    const double l = jsOr1(jsHypot({mx, mz}));
    o.quad({{{B[i][0], y0, B[i][1]}, {B[j][0], y0, B[j][1]}, {T[j][0], y1, T[j][1]}, {T[i][0], y1, T[i][1]}}}, {mx / l, 0.25, mz / l}, UV, t, k);
  }
  if (c > 0) o.quad({{{-c, y1, d}, {c, y1, d}, {c, y1, -d}, {-c, y1, -d}}}, {0, 1, 0}, UV, t, k);
}
inline const RGB W{1, 1, 1}, SLATE{0.4, 0.4, 0.41}, IRON{0.16, 0.18, 0.2};
/** :156 Every proto is 1 m wide (x), 1 m deep (z, its face to +z) and 1 m tall before scaling, unless noted. */
inline MeshBuilder proto(int p) {
  MeshBuilder o;
  switch (p) {
    case P_CHAPEL: {
      cbox(o, -0.53, 0.53, SINK, 0.08, -0.53, 0.53, W, RECOLOUR);
      cbox(o, -0.5, 0.5, 0.08, 0.72, -0.5, 0.5, W, RECOLOUR, false);
      const double r = 0.72, ridge = 0.92, ov = 0.06;
      o.quad({{{-0.5 - ov, r, 0.55}, {0, ridge, 0.55}, {0, ridge, -0.55}, {-0.5 - ov, r, -0.55}}}, {-0.7, 0.7, 0}, UV, SLATE, KEEP);
      o.quad({{{0.5 + ov, r, -0.55}, {0, ridge, -0.55}, {0, ridge, 0.55}, {0.5 + ov, r, 0.55}}}, {0.7, 0.7, 0}, UV, SLATE, KEEP);
      for (double s : {1.0, -1.0}) o.quad({{{-0.5, r, s * 0.5}, {0.5, r, s * 0.5}, {0, ridge, s * 0.5}, {0, ridge, s * 0.5}}}, {0, 0, s}, UV, W, RECOLOUR);
      cbox(o, -0.2, 0.2, 0.08, 0.55, 0.5, 0.515, IRON, KEEP);
      for (double s : {-1.0, 1.0}) { cbox(o, s * 0.46 - 0.06, s * 0.46 + 0.06, 0.08, 0.66, 0.5, 0.535, W, RECOLOUR, false); cbox(o, s * 0.225 - 0.025, s * 0.225 + 0.025, 0.08, 0.55, 0.5, 0.54, W, RECOLOUR, false); }   // corner pilasters, the door's jambs
      cbox(o, -0.27, 0.27, 0.55, 0.6, 0.5, 0.56, W, RECOLOUR); cbox(o, -0.55, 0.55, 0.665, 0.72, -0.545, 0.56, W, RECOLOUR); cbox(o, -0.3, 0.3, SINK, 0.045, 0.53, 0.66, W, RECOLOUR);   // lintel, cornice, step
      cbox(o, -0.025, 0.025, ridge - 0.02, ridge + 0.2, 0.47, 0.53, W, RECOLOUR);
      cbox(o, -0.08, 0.08, ridge + 0.1, ridge + 0.14, 0.47, 0.53, W, RECOLOUR);
      break;
    }
    case P_SLAB: cbox(o, -0.5, 0.5, SINK, 1, -0.5, 0.5, W, RECOLOUR); break;
    case P_STELE: cbox(o, -0.5, 0.5, SINK, 0.85, -0.5, 0.5, W, RECOLOUR); taper(o, 0.5, 0.5, 0.3, 0.5, 0.85, 1, W, RECOLOUR); break;
    case P_CROSS:
      cbox(o, -0.5, 0.5, SINK, 0.12, -0.5, 0.5, W, RECOLOUR);
      cbox(o, -0.32, 0.32, 0.12, 0.25, -0.32, 0.32, W, RECOLOUR);
      cbox(o, -0.07, 0.07, 0.25, 1, -0.07, 0.07, W, RECOLOUR);
      cbox(o, -0.3, 0.3, 0.68, 0.8, -0.07, 0.07, W, RECOLOUR);
      break;
    case P_LATIN:
      cbox(o, -0.06, 0.06, SINK, 1, -0.04, 0.04, W, RECOLOUR);
      cbox(o, -0.25, 0.25, 0.66, 0.78, -0.04, 0.04, W, RECOLOUR);
      break;
    case P_OBELISK:
      cbox(o, -0.5, 0.5, SINK, 0.18, -0.5, 0.5, W, RECOLOUR);
      cbox(o, -0.36, 0.36, 0.18, 0.3, -0.36, 0.36, W, RECOLOUR);
      taper(o, 0.22, 0.22, 0.13, 0.13, 0.3, 0.92, W, RECOLOUR);
      taper(o, 0.13, 0.13, 0, 0, 0.92, 1, W, RECOLOUR);
      break;
    case P_TABLET: cbox(o, -0.5, 0.5, SINK, 0.82, -0.5, 0.5, W, RECOLOUR); taper(o, 0.5, 0.5, 0.2, 0.5, 0.82, 1, W, RECOLOUR); break;
    case P_STATUE:
      cbox(o, -0.5, 0.5, SINK, 0.5, -0.5, 0.5, W, RECOLOUR);
      taper(o, 0.3, 0.22, 0.2, 0.15, 0.5, 0.88, W, RECOLOUR);
      cbox(o, -0.07, 0.07, 0.88, 1, -0.07, 0.07, W, RECOLOUR);
      break;
    case P_RAILING: {
      const double t = 0.025;
      const double fr[4][4] = {{-0.5, 0.5, -0.5, -0.5 + t}, {-0.5, 0.5, 0.5 - t, 0.5}, {-0.5, -0.5 + t, -0.5, 0.5}, {0.5 - t, 0.5, -0.5, 0.5}};
      for (auto& q : fr) {
        cbox(o, q[0], q[1], 0.82, 0.9, q[2], q[3], IRON, KEEP);
        cbox(o, q[0], q[1], 0.15, 0.2, q[2], q[3], IRON, KEEP);
      }
      for (double x : {-0.5, 0.5}) for (double z : {-0.5, 0.5}) cbox(o, x - 0.035, x + 0.035, SINK, 1, z - 0.035, z + 0.035, IRON, KEEP);
      for (int i = -4; i <= 4; i++) cbox(o, i * 0.11 - 0.008, i * 0.11 + 0.008, 0.15, 0.9, 0.49, 0.5, IRON, KEEP);
      break;
    }
  }
  return o;
}

// ── plots (:236) ──
struct Part { int p; double x, z, sx, sy, sz; RGB c; };
using Rand = std::function<double()>;
template <class T> inline T pick(const Rand& r, const std::vector<std::pair<T, double>>& ws) {  // :238
  double s = 0;
  for (auto& kv : ws) s += kv.second;
  double x = r() * s;
  for (auto& kv : ws) { x -= kv.second; if (x <= 0) return kv.first; }
  return ws.back().first;
}
inline double range(const Rand& r, double a, double b) { return a + (b - a) * r(); }  // :247
inline RGB shade(const RGB& c, const Rand& r, double by = 0.12) { const double k = 1 + (r() - 0.5) * 2 * by; return {c[0] * k, c[1] * k, c[2] * k}; }  // :248
struct PlotOut { double w = 0; std::vector<Part> parts; };

/** :256 A plot's width along the row and its parts, in the plot's frame: x along the row, z across it with the head of the grave at -z and the path it faces at +z.
 *  (every r() / stone() is hoisted into a local in the TS's evaluation order: C++ leaves argument order open) */
inline PlotOut plot(PlotKind kind, double depth, const Rand& r, const std::function<RGB()>& stone) {
  const double d = depth - 0.4;
  PlotOut o;
  switch (kind) {
    case K_CHAPEL: {
      const double w = range(r, 1.3, 2.0);
      const double dd = jsMin(d, range(r, 1.8, 2.4));
      const double h = range(r, 2.3, 3.4);
      const RGB s0 = stone(); const RGB c = shade(s0, r);
      o.w = w; o.parts = {{P_CHAPEL, 0, 0, w, h, dd, c}};
      return o;
    }
    case K_FAMILY: case K_LEDGER: {
      const double w = kind == K_FAMILY ? range(r, 1.0, 1.5) : range(r, 0.85, 1.1);
      const RGB s0 = stone(); const RGB c = shade(s0, r, 0.06);
      const double sy0 = range(r, 0.15, 0.4);
      o.parts.push_back({P_SLAB, 0, 0.15, w, sy0, jsMin(d, 2.1), c});
      if (kind == K_FAMILY) {
        const double h = range(r, 0.6, 1.3);
        const double k0 = range(r, 0.7, 1);
        o.parts.push_back({P_STELE, 0, 0.15 - jsMin(d, 2.1) / 2 - 0.08, w * k0, h, 0.16, c});
        if (r() < 0.3) o.parts.push_back({P_LATIN, 0, 0.15 - jsMin(d, 2.1) / 2 - 0.08, 0.5, h + 0.45, 1.5, c});
      }
      if (r() < 0.12) o.parts.push_back({P_RAILING, 0, 0.15, w + 0.2, 0.45, jsMin(d, 2.1) + 0.2, W});
      o.w = w + (o.parts.size() > 2 ? 0.1 : 0);
      return o;
    }
    case K_CROSS: {
      const double w = range(r, 0.9, 1.3);
      const RGB s0 = stone(); const RGB c = shade(s0, r);
      const double sy0 = range(r, 0.1, 0.3);
      const double sy1 = range(r, 1.2, 2.2);
      o.parts = {{P_SLAB, 0, 0.2, w, sy0, jsMin(d, 1.9), c}, {P_CROSS, 0, 0.2 - jsMin(d, 1.9) / 2 + 0.3, 0.6, sy1, 0.6, c}};
      o.w = w;
      return o;
    }
    case K_OBELISK: {
      const double s = range(r, 0.8, 1.2);
      const RGB s0 = stone(); const RGB c = shade(s0, r);
      const double sy = range(r, 2.0, 3.6);
      o.w = s + 0.2; o.parts = {{P_OBELISK, 0, -0.3, s, sy, s, c}};
      return o;
    }
    case K_STATUE: {
      const double s = range(r, 0.7, 1.0);
      const bool bronze = r() < 0.6;
      const double sy = range(r, 1.8, 2.6);
      RGB c;
      if (bronze) c = shade(C.bronze, r); else { const RGB s0 = stone(); c = shade(s0, r); }
      o.w = s + 0.3; o.parts = {{P_STATUE, 0, -0.2, s, sy, s, c}};
      return o;
    }
    case K_OVERGROWN: {
      const double w = range(r, 0.9, 1.3);
      const RGB s0 = stone(); const RGB c = shade(s0, r, 0.15);
      const double sy0 = range(r, 0.05, 0.2);
      o.parts.push_back({P_SLAB, 0, 0.1, w, sy0, jsMin(d, 2), c});
      if (r() < 0.5) {
        const double x = range(r, -0.2, 0.2);
        const double sy = range(r, 0.8, 1.4);
        o.parts.push_back({P_LATIN, x, -0.8, 1.2, sy, 2, c});
      } else {
        const double sy = range(r, 0.4, 0.9);
        o.parts.push_back({P_STELE, 0, -0.85, w * 0.7, sy, 0.14, c});
      }
      if (r() < 0.5) o.parts.push_back({P_RAILING, 0, 0.1, w + 0.15, 0.5, jsMin(d, 2) + 0.15, W});
      o.w = w;
      return o;
    }
    case K_TABLET: {
      const RGB s0 = stone(); const RGB c = shade(s0, r, 0.05);
      const double sx = range(r, 0.38, 0.5);
      const double sy = range(r, 0.75, 0.95);
      o.w = 0.5; o.parts = {{P_TABLET, 0, -0.6, sx, sy, 0.1, c}};
      return o;
    }
    case K_LATIN: {
      const RGB s0 = stone(); const RGB c = shade(s0, r, 0.03);
      o.w = 0.6; o.parts = {{P_LATIN, 0, -0.6, 1.1, 0.95, 1.2, c}};
      return o;
    }
    case K_KERB: {
      const double w = range(r, 1.4, 2.4);
      const RGB s0 = stone(); const RGB c = shade(s0, r);
      const double sy = range(r, 0.7, 1.1);
      o.w = w;
      o.parts = {{P_SLAB, -w / 2 + 0.05, 0, 0.1, 0.2, 2, c}, {P_SLAB, w / 2 - 0.05, 0, 0.1, 0.2, 2, c}, {P_SLAB, 0, 0.95, w, 0.2, 0.1, c}, {P_TABLET, 0, -0.95, 0.6, sy, 0.14, c}};
      return o;
    }
    case K_TINY: {
      const RGB s0 = stone(); const RGB c = shade(s0, r);
      const double sy = range(r, 0.2, 0.35);
      o.w = 0.3; o.parts = {{P_TABLET, 0, -0.3, 0.25, sy, 0.06, c}};
      return o;
    }
  }
  return o;
}

// ── layout (:329) ──
/** :323 CemeterySpec; ring and holes are [lat, lon] */
struct Spec { std::string name, osm, style; std::vector<std::pair<double, double>> ring; std::vector<std::vector<std::pair<double, double>>> holes; };
struct Way { std::vector<XZ> points; double half = 0; bool row = false; };
struct World { std::vector<Way> ways; std::vector<std::vector<XZ>> paved; };
struct Placed { int p = 0; double x = 0, z = 0, h = 0, sx = 0, sy = 0, sz = 0; RGB c{0, 0, 0}; };

inline bool inside(const std::vector<XZ>& r, double x, double z) {  // :344
  bool hit = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) hit = !hit;
  }
  return hit;
}
inline double hash(double a, double b, double s) {  // :351
  const uint32_t t = (uint32_t)imul(a, 374761393) + (uint32_t)imul(b, 668265263) + (uint32_t)imul(s, 2147483647);
  int32_t h = (int32_t)t;
  h = imul((double)(h ^ (int32_t)((uint32_t)h >> 13)), 1274126177);
  return (double)(uint32_t)(h ^ (int32_t)((uint32_t)h >> 16)) / 4294967296.0;
}
inline Rand rng(double seed) {  // :356
  uint32_t s0 = toUint32(seed); if (s0 == 0) s0 = 1;
  auto s = std::make_shared<uint32_t>(s0);
  return [s]() -> double {
    uint32_t v = *s;
    v = (uint32_t)imul((double)(int32_t)(v ^ (v >> 15)), (double)0x2c1b3c6d) + 0x6d2b79f5u;
    v ^= v >> 12;
    *s = v;
    return (double)v / 4294967296.0;
  };
}

struct Layout { std::vector<Placed> placed; std::vector<std::array<double, 6>> segs; double x0 = 0, x1 = 0, z0 = 0, z1 = 0; };

/** the outline's box in local metres (One's constructor, :326) */
inline void outlineBox(const Spec& spec, const Projection& proj, double& x0, double& x1, double& z0, double& z1) {
  x0 = INFINITY; x1 = -INFINITY; z0 = INFINITY; z1 = -INFINITY;
  for (auto& p : spec.ring) { Point q = proj.toLocal({p.first, p.second}); x0 = jsMin(x0, q.x); x1 = jsMax(x1, q.x); z0 = jsMin(z0, q.z); z1 = jsMax(z1, q.z); }
}

/** :410 One.layout(): the parts of one cemetery with world (x, z), heading and scale */
inline Layout layout(const Spec& spec, const Projection& proj, const World& world) {
  using std::vector;
  vector<XZ> ring;
  for (auto& p : spec.ring) { Point q = proj.toLocal({p.first, p.second}); ring.push_back({q.x, q.z}); }
  vector<vector<XZ>> holes;
  for (auto& h : spec.holes) { vector<XZ> hh; for (auto& p : h) { Point q = proj.toLocal({p.first, p.second}); hh.push_back({q.x, q.z}); } holes.push_back(hh); }
  struct KO { double x, z, r; };
  vector<KO> keepOff;
  for (auto& k : KEEP_OFF()) { Point q = proj.toLocal({k.lat, k.lon}); keepOff.push_back({q.x, q.z, k.r}); }
  double x0, x1, z0, z1;
  outlineBox(spec, proj, x0, x1, z0, z1);
  const Style* stp = styleOf(spec.style);
  if (!stp) stp = styleOf("paris-suburban");
  const Style& st = *stp;
  const double cx = (x0 + x1) / 2, cz = (z0 + z1) / 2;
  Layout L; L.x0 = x0; L.x1 = x1; L.z0 = z0; L.z1 = z1;
  vector<std::array<double, 6>>& segs = L.segs;
  const double G = 12;
  std::unordered_map<int64_t, vector<int>> grid;
  auto key = [](double i, double j) -> int64_t { return (int64_t)(i * 100003 + j); };
  for (const Way& w : world.ways) {
    for (size_t i = 1; i < w.points.size(); i++) {
      const XZ& a = w.points[i - 1]; const XZ& b = w.points[i];
      if (jsMax(a.x, b.x) < x0 - WAYS_PAD || jsMin(a.x, b.x) > x1 + WAYS_PAD || jsMax(a.z, b.z) < z0 - WAYS_PAD || jsMin(a.z, b.z) > z1 + WAYS_PAD) continue;
      const int k = (int)segs.size();
      const bool row = w.row && st.alleys;
      const double pad = row ? ROW_HALF : w.half + CLEAR;
      segs.push_back({a.x, a.z, b.x, b.z, pad, row ? 1.0 : 0.0});
      for (double gi = std::floor((jsMin(a.x, b.x) - pad) / G); gi <= std::floor((jsMax(a.x, b.x) + pad) / G); gi++) {
        for (double gj = std::floor((jsMin(a.z, b.z) - pad) / G); gj <= std::floor((jsMax(a.z, b.z) + pad) / G); gj++) grid[key(gi, gj)].push_back(k);
      }
    }
  }
  vector<const vector<XZ>*> paved;
  for (auto& r : world.paved) {
    bool any = false;
    for (auto& p : r) if (p.x > x0 - 20 && p.x < x1 + 20 && p.z > z0 - 20 && p.z < z1 + 20) { any = true; break; }
    if (any) paved.push_back(&r);
  }
  auto clear = [&](double x, double z, double rad) -> bool {
    if (!inside(ring, x, z)) return false;
    for (auto& h : holes) if (inside(h, x, z)) return false;
    for (auto& k : keepOff) if (jsHypot({x - k.x, z - k.z}) < k.r + rad) return false;
    auto it = grid.find(key(std::floor(x / G), std::floor(z / G)));
    if (it != grid.end()) {
      for (int k : it->second) {
        const auto& s = segs[k];
        const double ax = s[0], az = s[1], bx = s[2], bz = s[3], half = s[4];
        const double dx = bx - ax, dz = bz - az;
        double q = dx * dx + dz * dz; if (q == 0) q = 1e-9;  // `|| 1e-9`
        const double t = jsMax(0, jsMin(1, ((x - ax) * dx + (z - az) * dz) / q));
        if (jsHypot({ax + dx * t - x, az + dz * t - z}) < half + rad) return false;
      }
    }
    for (auto* r : paved) if (inside(*r, x, z)) return false;
    return true;
  };
  // the occupancy grid: a plot's footprint (w along, d across, about its centre, along (lx, lz)) must find it free
  std::unordered_set<int64_t> occ;
  auto okey = [](double i, double j) -> int64_t { return (int64_t)(i * 1000003 + j); };
  auto foot = [&](double x, double z, double lx, double lz, double w, double d, bool mark) -> bool {
    const double fx = -lz, fz = lx;
    for (double a = -w / 2 + OCC / 2; a < w / 2; a += OCC) {
      for (double b = -d / 2 + OCC / 2; b < d / 2; b += OCC) {
        const int64_t k = okey(std::floor((x + lx * a + fx * b) / OCC), std::floor((z + lz * a + fz * b) / OCC));
        if (mark) occ.insert(k); else if (occ.count(k)) return false;
      }
    }
    return true;
  };
  double seed = 0;  // `Number(osm.replace(/\D/g, '')) || 7`
  { std::string dg; for (char ch : spec.osm) if (ch >= '0' && ch <= '9') dg += ch; seed = dg.empty() ? 0 : std::strtod(dg.c_str(), nullptr); if (seed == 0) seed = 7; }
  vector<Placed>& out = L.placed;
  vector<std::pair<const Mood*, double>> moodList;
  for (auto& m : st.moods) moodList.emplace_back(&m.first, m.second);
  std::unordered_map<int64_t, const Mood*> moodOf;
  auto moodAt = [&](double u, double v) -> const Mood* {
    const double pi = std::floor(u / st.patch), pj = std::floor(v / st.patch);
    const int64_t k = (int64_t)(pi * 7919 + pj);
    auto it = moodOf.find(k);
    if (it != moodOf.end()) return it->second;
    const Mood* mood = pick(rng(std::floor(hash(pi, pj, seed) * 1e9)), moodList);
    moodOf[k] = mood;
    return mood;
  };
  /** one plot at (x, z) facing (fx, fz), if its corners are clear and its footprint free; its parts and plate pushed */
  auto lay = [&](double x, double z, double fx, double fz, const PlotOut& pl, double plateW, double plateD, double plateOff) -> bool {
    const double lx = fz, lz = -fx;  // its +x along the row (right-handed with the face)
    const double hu = pl.w / 2 * 0.6, hv = (st.across - 0.4) / 2 * 0.7;
    bool ok = clear(x, z, 0);
    const double cs[4][2] = {{hu, hv}, {-hu, hv}, {hu, -hv}, {-hu, -hv}};
    for (auto& ab : cs) if (ok) ok = clear(x + lx * ab[0] + fx * ab[1], z + lz * ab[0] + fz * ab[1], 0);
    if (!ok || !foot(x, z, lx, lz, pl.w, st.across - 0.3, false)) return false;
    foot(x, z, lx, lz, pl.w, st.across - 0.3, true);
    const double h = jsAtan2(fx, fz);
    if (st.hasGround) out.push_back({P_SLAB, x + fx * plateOff, z + fz * plateOff, h, plateW, PLATE, plateD, st.ground});
    for (const Part& p : pl.parts) out.push_back({p.p, x + lx * p.x + fx * p.z, z + lz * p.x + fz * p.z, h, p.sx, p.sy, p.sz, p.c});
    return true;
  };
  // the alleys first: plots along both sides of each, facing it
  const double off = ROW_HALF + ROW_FACE + st.across / 2;
  for (size_t k = 0; k < segs.size(); k++) {
    const auto& sg = segs[k];
    if (sg[5] == 0) continue;
    const double ax = sg[0], az = sg[1], bx = sg[2], bz = sg[3];
    const double Ln = jsHypot({bx - ax, bz - az});
    if (Ln < 2 * ROW_END + 1) continue;
    const double tx = (bx - ax) / Ln, tz = (bz - az) / Ln;
    for (double side : {1.0, -1.0}) {
      Rand r = rng(seed * 131 + (double)k * 2 + (side > 0 ? 0 : 1));
      // the normal on this side, and the face looking back at the alley
      const double nx = -tz * side, nz = tx * side;
      double t = ROW_END + r() * 0.5;
      while (t < Ln - ROW_END) {
        const Mood* mood = moodAt(ax + tx * t, az + tz * t);
        const PlotKind kind = pick(r, mood->w);
        const PlotOut pl = plot(kind, st.across, r, [&]() { return pick(r, mood->stone); });
        const double w = st.along != 0 ? st.along : pl.w;
        if (t + w > Ln - ROW_END + 0.3) break;
        const double tc = t + w / 2;
        t += w + (st.along != 0 ? 0 : range(r, st.gap[0], st.gap[1]));
        if (r() < st.empty) continue;
        const double x = ax + tx * tc + nx * off, z = az + tz * tc + nz * off;
        // the plate runs out under the alley to its middle, so the alley is gravel and not lawn
        lay(x, z, -nx, -nz, pl, w + st.gap[1] + 0.1, st.across + 2 * (ROW_HALF + ROW_FACE), (ROW_HALF + ROW_FACE) / 2);
      }
    }
  }
  // then rows square to the outline's longest side, in what the alleys left
  double best = 0, ux = 1, uz = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const XZ& a = ring[i]; const XZ& b = ring[(i + 1) % ring.size()];
    const double l = jsHypot({b.x - a.x, b.z - a.z});
    if (l > best) { best = l; ux = (b.x - a.x) / l; uz = (b.z - a.z) / l; }
  }
  const double vx = -uz, vz = ux;
  double u0 = INFINITY, u1 = -INFINITY, v0 = INFINITY, v1 = -INFINITY;
  for (const XZ& p : ring) {
    const double u = (p.x - cx) * ux + (p.z - cz) * uz, v = (p.x - cx) * vx + (p.z - cz) * vz;
    u0 = jsMin(u0, u); u1 = jsMax(u1, u); v0 = jsMin(v0, v); v1 = jsMax(v1, v);
  }
  int row = 0;
  const int pathEvery = (int)st.pathEvery;
  for (double v = v0 + EDGE + st.across / 2; v < v1 - EDGE; row++) {
    // a pair of rows back to back between paths: the first faces -v, the second +v
    const double face = pathEvery ? (row % 2 == 0 ? -1.0 : 1.0) : 1.0;
    Rand r = rng(seed * 31 + row);
    double u = u0 + EDGE + r() * 0.8;
    while (u < u1 - EDGE) {
      const Mood* mood = moodAt(cx + ux * u + vx * v, cz + uz * u + vz * v);
      const PlotKind kind = pick(r, mood->w);
      const PlotOut pl = plot(kind, st.across, r, [&]() { return pick(r, mood->stone); });
      const double w = st.along != 0 ? st.along : pl.w;
      double uc = u + w / 2;
      if (st.along == 0) { const double q = r(); uc = u + w / 2 + (q - 0.5) * st.jitter; }
      u += w + (st.along != 0 ? 0 : range(r, st.gap[0], st.gap[1]));
      if (r() < st.empty) continue;
      const double vc = v + (r() - 0.5) * st.jitter;
      const double x = cx + ux * uc + vx * vc, z = cz + uz * uc + vz * vc;
      // the plot's footprint corners must all be clear (the head and foot too, so a chapel never straddles a path), its footprint free of the alleys' plots;
      // its frame: +z (its face) toward the path at face * v
      const double h = jsAtan2(vx * face, vz * face) + (r() - 0.5) * 2 * st.turn;
      lay(x, z, jsSin(h), jsCos(h), pl, w + st.gap[1] + 0.1, st.across + 0.15 + 2 * st.path, 0);
    }
    v += st.across + (pathEvery && row % pathEvery == pathEvery - 1 ? st.path : 0.15);
  }
  return L;
}

// ── data (the manifest, the ways) ──
/** cemeteryManifest's JSON: [{name, osm, style, ring:[[lat,lon]], holes?}] */
inline std::vector<Spec> readSpecs(const Json& j) {
  std::vector<Spec> out;
  for (const Json& s : j.a) {
    Spec sp; sp.name = s["name"].s; sp.osm = s["osm"].s; sp.style = s["style"].s;
    for (const Json& p : s["ring"].a) sp.ring.emplace_back(p[0].n, p[1].n);
    if (s.has("holes")) for (const Json& h : s["holes"].a) { std::vector<std::pair<double, double>> hh; for (const Json& p : h.a) hh.emplace_back(p[0].n, p[1].n); sp.holes.push_back(std::move(hh)); }
    if (sp.ring.size() >= 4) out.push_back(std::move(sp));  // Cemeteries ctor: `s.ring.length >= 4`
  }
  return out;
}

/** The ways layout() reads (game.ts:1561): the edges of the tiles within the outline's box +/- WAYS_PAD, each once, as graph edges (width / 2 + the pavement for a street; an unnamed footway is `row`).
 *  `tileAt(key)` returns the TileData or nullptr. */
template <class TileAt> inline World worldFor(const Spec& spec, const Projection& proj, double TILE, TileAt tileAt) {
  World w;
  double x0, x1, z0, z1;
  outlineBox(spec, proj, x0, x1, z0, z1);
  std::unordered_set<double> seen;
  for (double tx = std::floor((x0 - WAYS_PAD) / TILE); tx <= std::floor((x1 + WAYS_PAD) / TILE); tx++) {
    for (double tz = std::floor((z0 - WAYS_PAD) / TILE); tz <= std::floor((z1 + WAYS_PAD) / TILE); tz++) {
      const TileData* t = tileAt(tileKeyStr(tx, tz));
      if (!t) continue;
      for (const PackedEdge& e : t->edges) {
        if (!seen.insert(e.id).second) continue;
        Way wy; wy.points = unpackPoints(e.points);
        wy.half = e.width / 2 + (e.foot ? 0 : jsMax(0, e.walk));
        wy.row = e.kind == "footway" && (!e.name || e.name->empty()) && !e.crossing;
        w.ways.push_back(std::move(wy));
      }
    }
  }
  return w;
}

}  // namespace cemeteries
}  // namespace geo
