// lmT6: paris/issy/*.ts (laBarge, dgac, aquaOffice, capgemini, mirrorPrism, boatWings, leLarge, leLargeMain, cirqueBormann, heliport, aquaboulevard).
// Line-by-line; `// file.ts:N` tags. Names live in geo::lmt6 so they cannot collide.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"

namespace geo {
namespace lmt6 {
namespace issy_ts {
using enframe::EN;
using enframe::ccwEN;
using enframe::registerRing;
using enframe::tools;
using enframe::Tools;
using enframe::Frame;
constexpr double PI = 3.141592653589793;
inline EN centroidOf(const std::vector<EN>& r) {
  double sx = 0, sy = 0;
  for (const EN& p : r) sx += p[0];
  for (const EN& p : r) sy += p[1];
  return {sx / r.size(), sy / r.size()};
}
inline std::vector<EN> shrinkAbout(const std::vector<EN>& r, double cx, double cy, double k) {
  std::vector<EN> o;
  for (const EN& p : r) o.push_back({cx + (p[0] - cx) * k, cy + (p[1] - cy) * k});
  return o;
}
}  // namespace issy_ts

// laBarge.ts:12
inline void laBarge(MeshBuilder& out, const Fit& fit) {
  using namespace issy_ts;
  static const std::vector<EN> PLAN = {{-660.6, -302.9}, {-649.4, -287.4}, {-643.2, -278.0}, {-640.2, -270.9}, {-646.0, -266.9}, {-657.0, -281.2}, {-668.0, -298.7}};  // laBarge.ts:9
  const double HULL_H = 1.6, DECK_H = 3.2, TOP_H = 7, SUPER_INSET = 0.12, GLASS_OFF = 0.1, GLASS_LO = 0.5, GLASS_H = 2.2;  // laBarge.ts:11
  const char* HULL = "#2f3a44"; const char* WALL = "#e8e6e0"; const char* GLASS = "#3f5568"; const char* ROOF = "#b9b9b4";
  Tools T = tools(out, registerRing(PLAN, fit));  // laBarge.ts:17
  const std::vector<EN> r = ccwEN(PLAN);
  const EN c = centroidOf(r);
  const double cx = c[0], cy = c[1];
  const double k = 1 - SUPER_INSET;
  const std::vector<EN> sup = shrinkAbout(r, cx, cy, k);  // laBarge.ts:20
  T.prism(r, 0, HULL_H, hex(HULL), hex(HULL));  // laBarge.ts:21
  T.prism(sup, HULL_H, TOP_H, hex(WALL), hex(ROOF), 8, 0.03);  // laBarge.ts:22
  for (size_t i = 0; i < sup.size(); i++) {  // laBarge.ts:23
    const EN a = sup[i], b = sup[(i + 1) % sup.size()];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 1) continue;
    const double nx = (b[1] - a[1]) / l * GLASS_OFF, ny = -(b[0] - a[0]) / l * GLASS_OFF;
    const EN A = {a[0] + nx, a[1] + ny}, B = {b[0] + nx, b[1] + ny};
    for (double y0 : {HULL_H, DECK_H}) T.wall(A, B, y0 + GLASS_LO, y0 + GLASS_LO + GLASS_H, hex(GLASS));  // laBarge.ts:28
  }
}

// dgac.ts:14
inline void dgac(MeshBuilder& out, const Fit& fit) {
  using namespace issy_ts;
  static const std::vector<EN> PLAN = {{128.8, 119}, {93.4, 121}, {54.2, 123.3}, {40.2, 124.1}, {49.5, 112}, {57.7, 106.1}, {67.6, 99}, {85.3, 86.1}, {78.3, 80.5}, {70.1, 75.7}, {84.6, 57}, {92.5, 46.8}, {98.6, 54}, {106.3, 59.5}, {111.3, 63.3}, {122.8, 70.8}, {138.2, 83.2}, {169.6, 106.2}, {182.3, 115.3}, {164.3, 116.9}};  // dgac.ts:9
  const double H = 27, FLOOR = 3.6, BASE = 4.5, BAND_OFF = 0.1, BAND_H = 1.7, BAND_LO = 0.9, PLANT_H = 3, PLANT_INSET = 0.35;  // dgac.ts:11
  const char* WALL = "#d9d5cb"; const char* GLASS = "#47596a"; const char* ROOF = "#8c8c88"; const char* PLANT = "#6c7074";
  Tools T = tools(out, registerRing(PLAN, fit));  // dgac.ts:18
  const std::vector<EN> r = ccwEN(PLAN);
  const Rgb wall = hex(WALL), glass = hex(GLASS);
  T.prism(r, 0, H, wall, hex(ROOF), 8, 0.03);  // dgac.ts:20
  for (size_t i = 0; i < r.size(); i++) {  // dgac.ts:21
    const EN a = r[i], b = r[(i + 1) % r.size()];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 1) continue;
    const double nx = (b[1] - a[1]) / l * BAND_OFF, ny = -(b[0] - a[0]) / l * BAND_OFF;
    const EN A = {a[0] + nx, a[1] + ny}, B = {b[0] + nx, b[1] + ny};
    T.wall(A, B, 0.3, BASE - 0.4, glass);  // dgac.ts:26
    for (double y = BASE; y + BAND_LO + BAND_H < H; y += FLOOR) T.wall(A, B, y + BAND_LO, y + BAND_LO + BAND_H, glass);  // dgac.ts:27
  }
  const EN c = centroidOf(r);  // dgac.ts:29
  const double k = 1 - PLANT_INSET;
  T.prism(shrinkAbout(r, c[0], c[1], k), H, H + PLANT_H, hex(PLANT), hex(ROOF));  // dgac.ts:31
}

// aquaOffice.ts:13
inline void aquaOffice(MeshBuilder& out, const Fit& fit) {
  using namespace issy_ts;
  static const std::vector<EN> PLAN = {{144, 155.9}, {146.7, 154.2}, {177.4, 134.8}, {204.4, 117.7}, {152.8, 38.9}, {140.4, 46.8}, {144, 52.3}, {108, 75.8}, {104.7, 70.8}, {92.8, 78.6}};  // aquaOffice.ts:6
  const double FLOOR = 3.7, LEVELS = 7, COURT_K = 0.5, FIN_STEP = 3.1, FIN_W = 0.22, FIN_OUT = 0.45, BAND_H = 1.8, BAND_LO = 0.9, ROOF_BOX_H = 2.5;  // aquaOffice.ts:9
  const char* GLASS = "#6d8396"; const char* BAND = "#3e5568"; const char* FIN = "#eef1f2"; const char* ROOF = "#8f9395"; const char* COURT = "#5f7f55"; const char* ROOF_BOX = "#7b8083";
  Tools T = tools(out, registerRing(PLAN, fit));  // aquaOffice.ts:14
  const std::vector<EN> r = ccwEN(PLAN);
  const double H = FLOOR * LEVELS;
  T.prism(r, 0, H, hex(GLASS), hex(ROOF), 8, 0.03);  // aquaOffice.ts:15
  for (size_t i = 0; i < r.size(); i++) {  // aquaOffice.ts:16
    const EN a = r[i], b = r[(i + 1) % r.size()];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 3) continue;
    const double ex = (b[0] - a[0]) / l, ey = (b[1] - a[1]) / l, nx = ey, ny = -ex;
    for (double y = BAND_LO; y + BAND_H < H; y += FLOOR) T.wall({a[0] + nx * 0.1, a[1] + ny * 0.1}, {b[0] + nx * 0.1, b[1] + ny * 0.1}, y, y + BAND_H, hex(BAND));  // aquaOffice.ts:20
    for (double d = FIN_STEP / 2; d < l; d += FIN_STEP) {  // aquaOffice.ts:21
      const double px = a[0] + ex * d + nx * FIN_OUT / 2, py = a[1] + ey * d + ny * FIN_OUT / 2;
      T.beam({px, py, 0.5}, {px, py, H}, FIN_W / 2, hex(FIN), FIN_OUT / 2);  // aquaOffice.ts:23
    }
  }
  const EN c = centroidOf(r);  // aquaOffice.ts:26
  T.cap(shrinkAbout(r, c[0], c[1], COURT_K), H + 0.08, hex(COURT));  // aquaOffice.ts:27
  const double cx = c[0], cy = c[1];
  T.prism({{cx - 6, cy - 5}, {cx + 6, cy - 5}, {cx + 6, cy + 5}, {cx - 6, cy + 5}}, H + 0.1, H + 0.1 + ROOF_BOX_H, hex(ROOF_BOX), hex(ROOF));  // aquaOffice.ts:28
}

// capgemini.ts:13
inline void capgemini(MeshBuilder& out, const Fit& fit) {
  using namespace issy_ts;
  static const std::vector<EN> PLAN = {{-643.9, -497.0}, {-625.3, -520.5}, {-628.1, -529.9}, {-619.7, -527.3}, {-601.9, -521.8}, {-597.5, -521.5}, {-596.0, -516.3}, {-584.8, -506.1}, {-553.5, -474.8}, {-582.5, -546.9}, {-592.0, -586.9}, {-613.0, -580.1}, {-642.9, -591.1}, {-644.6, -598.0}, {-655.8, -595.4}, {-667.0, -592.7}, {-663.2, -578.4}};  // capgemini.ts:6
  static const std::vector<EN> COURT_P = {{-633.9, -544.7}, {-640.7, -566.9}, {-610.8, -554.0}, {-604.1, -538.0}};  // capgemini.ts:7
  const double H = 36, FLOOR = 3.8, BASE = 5, BAND_OFF = 0.12, BAND_H = 2.3, BAND_LO = 0.7, PLANT_H = 3, PLANT_INSET = 0.4, COURT_H = 0.4;  // capgemini.ts:9
  const char* WALL = "#e2dfd6"; const char* GLASS = "#5d7585"; const char* ROOF = "#9a9a96"; const char* PLANT = "#7a7e82"; const char* COURT = "#3c4650";
  Tools T = tools(out, registerRing(PLAN, fit));  // capgemini.ts:14
  const std::vector<EN> r = ccwEN(PLAN);
  const Rgb wall = hex(WALL), glass = hex(GLASS);
  T.prism(r, 0, H, wall, hex(ROOF), 8, 0.03);  // capgemini.ts:16
  for (size_t i = 0; i < r.size(); i++) {  // capgemini.ts:17
    const EN a = r[i], b = r[(i + 1) % r.size()];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 1) continue;
    const double nx = (b[1] - a[1]) / l * BAND_OFF, ny = -(b[0] - a[0]) / l * BAND_OFF;
    const EN A = {a[0] + nx, a[1] + ny}, B = {b[0] + nx, b[1] + ny};
    T.wall(A, B, 0.3, BASE - 0.4, glass);  // capgemini.ts:22
    for (double y = BASE; y + BAND_LO + BAND_H < H; y += FLOOR) T.wall(A, B, y + BAND_LO, y + BAND_LO + BAND_H, glass);  // capgemini.ts:23
  }
  const EN c = centroidOf(r);  // capgemini.ts:25
  const double k = 1 - PLANT_INSET;
  T.prism(shrinkAbout(r, c[0], c[1], k), H, H + PLANT_H, hex(PLANT), hex(ROOF));  // capgemini.ts:27
  T.prism(ccwEN(COURT_P), H, H + COURT_H, hex(COURT), hex(COURT));  // capgemini.ts:28
}

// mirrorPrism.ts:20
inline void mirrorPrism(MeshBuilder& out, const Fit& fit) {
  using namespace issy_ts;
  static const std::vector<EN> PLAN = {{263.1, 113.7}, {266.4, 112.4}, {250.7, 55.5}, {244.3, 52}, {237.5, 52}, {230, 56.5}, {224.1, 62.4}};  // mirrorPrism.ts:13
  const double H_TALL = 45, H_LOW = 5, GRID = 1.8, GRID_SPREAD = 0.06, FOOT_H = 3, POLES = 4, POLE_H = 11, POLE_STEP = 3.2, POLE_OUT = 5, POLE_R = 0.07;  // mirrorPrism.ts:15
  const char* MIRROR = "#aebfcc"; const char* ROOF = "#c3ced6"; const char* FOOT = "#3a4650"; const char* POLE_COLOUR = "#d9dcdd";
  Tools T = tools(out, registerRing(PLAN, fit));  // mirrorPrism.ts:21
  const std::vector<EN> r = ccwEN(enframe::hull(PLAN));
  const EN a = PLAN[6], b = PLAN[0];
  const double L = jsHypot({b[0] - a[0], b[1] - a[1]});  // mirrorPrism.ts:22
  const double ux = (b[0] - a[0]) / L, uy = (b[1] - a[1]) / L;
  auto top = [&](double e, double n) -> double { return H_LOW + (H_TALL - H_LOW) * jsMax(0, jsMin(1, ((e - a[0]) * ux + (n - a[1]) * uy) / L)); };  // mirrorPrism.ts:24
  T.prism(r, 0, FOOT_H, hex(FOOT), std::nullopt);  // mirrorPrism.ts:25
  T.prism(r, FOOT_H, enframe::Hgt(top), hex(MIRROR), std::optional<Rgb>(hex(ROOF)), GRID, GRID_SPREAD);  // mirrorPrism.ts:26
  const double nx = uy, ny = -ux;  // mirrorPrism.ts:28
  for (int i = 0; i < POLES; i++) {
    const double s = L * 0.7 + i * POLE_STEP, px = a[0] + ux * s - nx * POLE_OUT, py = a[1] + uy * s - ny * POLE_OUT;
    T.beam({px, py, 0}, {px, py, POLE_H}, POLE_R, hex(POLE_COLOUR));  // mirrorPrism.ts:30
  }
}

// boatWings.ts:23
inline void boatWings(MeshBuilder& out, const Fit& fit) {
  using namespace issy_ts;
  static const std::vector<EN> A = {{76.9, -44.9}, {75.4, -38.2}, {73.6, -30.9}, {71.9, -24.4}, {69, -15.3}, {66.1, -7.7}, {62.6, -0.4}, {58.4, 6.6}, {53.6, 13.2}, {51.4, 15.5}, {50.2, 8.3}, {49.5, 0.2}, {49.6, -7.8}, {50.4, -15.9}, {51.7, -23.9}, {53.3, -31.8}, {55.3, -39.7}, {56.9, -44.9}, {59.1, -51.9}, {61.8, -59.9}, {63.2, -63.9}};  // boatWings.ts:6
  static const std::vector<EN> B = {{47.1, -82.3}, {42.9, -72.1}, {39.4, -65}, {35.8, -57.8}, {32.1, -50.5}, {28.4, -43.4}, {24.6, -36.2}, {20.6, -29.2}, {16.3, -22.3}, {11.4, -15.7}, {6.2, -9.7}, {0.3, -4.1}, {-5.3, 0.4}, {-5.4, -2.7}, {-4.6, -10.7}, {-3.2, -18.7}, {-0.9, -26.6}, {2, -34.3}, {5.2, -41.7}, {8.7, -49}, {12.5, -56.2}, {16.2, -63.3}, {19.9, -70.6}, {23.7, -77.7}, {27, -83.5}, {31.4, -90.7}, {36.1, -97.5}};  // boatWings.ts:7
  static const std::vector<EN> C = {{10.8, -132.5}, {21.2, -117.9}, {18.4, -112}, {14.9, -105.4}, {11, -99.1}, {4.6, -89.4}, {-0.2, -82.8}, {-3.7, -78.4}, {-7.9, -73.6}, {-13.8, -68}, {-20.1, -63}, {-26, -59}, {-25.9, -62.2}, {-24.4, -70}, {-22.2, -77.8}, {-19.3, -85.4}, {-15.8, -92.8}, {-9.9, -103.5}, {-3.3, -113.8}, {1, -119.9}, {4.2, -124.2}, {8.3, -129.5}};  // boatWings.ts:8
  static const std::vector<EN> S = {{-8.4, -132.1}, {2.6, -146.3}, {2.4, -146.4}, {2.9, -147.1}, {10.7, -136.3}, {21.8, -121.0}, {39.0, -97.1}, {50.2, -81.5}, {63.2, -63.5}, {62.7, -62.0}, {61.8, -59.5}, {61.0, -57.1}, {59.9, -54.0}, {59.1, -51.5}, {58.3, -49.2}, {57.4, -46.4}, {56.9, -44.6}, {56.2, -42.5}, {51.4, -49.1}, {45.0, -58.1}, {39.8, -65.2}, {41.3, -68.2}, {42.9, -71.7}, {44.3, -74.9}, {45.7, -78.4}, {47.1, -81.7}, {36.1, -96.9}, {34.7, -94.9}, {33.1, -92.9}, {31.4, -90.1}, {29.5, -87.0}, {28.6, -85.5}, {27.0, -82.9}, {20.0, -92.6}, {13.3, -101.9}, {14.9, -104.7}, {16.5, -107.5}, {18.4, -111.2}, {19.8, -114.1}, {21.2, -117.1}, {10.8, -131.6}, {9.5, -130.0}, {8.3, -128.6}, {6.8, -126.7}, {5.5, -125.1}, {4.2, -123.4}, {3.0, -121.7}, {1.0, -119.1}};  // boatWings.ts:12
  const double H = 43, FLOOR = 3.6, BASE = 5, PROW = 3.5, PROW_LEN = 14, BAND_OFF = 0.12, BAND_H = 0.9, SPINE_H = 25.5;  // boatWings.ts:14
  const char* SPINE_GLASS = "#9fb6c4"; const char* SPINE_BAND = "#e8ecee"; const char* GLASS = "#5f7f96"; const char* BAND = "#d7dde0"; const char* ROOF = "#9a9d9f"; const char* FOOT = "#3a4650";
  std::vector<EN> all;  // boatWings.ts:23
  for (const auto* v : {&A, &B, &C, &S}) all.insert(all.end(), v->begin(), v->end());
  Tools T = tools(out, registerRing(all, fit));
  const Rgb glass = hex(GLASS), band = hex(BAND), roof = hex(ROOF), foot = hex(FOOT);
  {  // boatWings.ts:25
    const std::vector<EN> r = ccwEN(S);
    T.prism(r, 0, BASE, foot, std::nullopt);
    T.prism(r, BASE, SPINE_H, hex(SPINE_GLASS), std::optional<Rgb>(roof), 6, 0.03);
    for (size_t i = 0; i < r.size(); i++) {
      const EN a = r[i], b = r[(i + 1) % r.size()];
      const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
      if (l < 0.5) continue;
      const double nx = (b[1] - a[1]) / l * BAND_OFF, ny = -(b[0] - a[0]) / l * BAND_OFF;
      for (double y = BASE + FLOOR; y < SPINE_H; y += FLOOR) T.wall({a[0] + nx, a[1] + ny}, {b[0] + nx, b[1] + ny}, y - BAND_H, y, hex(SPINE_BAND));  // boatWings.ts:33
    }
  }
  for (const auto* rawp : {&A, &B, &C}) {  // boatWings.ts:36
    const std::vector<EN> r = ccwEN(*rawp);
    EN p0 = r[0], p1 = r[0];
    double best = 0;  // boatWings.ts:39
    for (const EN& p : r) for (const EN& q : r) { const double d = jsHypot({p[0] - q[0], p[1] - q[1]}); if (d > best) { best = d; p0 = p; p1 = q; } }
    const double ux = (p1[0] - p0[0]) / best, uy = (p1[1] - p0[1]) / best;
    auto top = [&](double e, double n) -> double {  // boatWings.ts:41
      const double s = (e - p0[0]) * ux + (n - p0[1]) * uy;
      const double d = jsMin(s, best - s);
      return H + (d < PROW_LEN ? PROW * (1 - jsMax(0, d) / PROW_LEN) : 0);
    };
    T.prism(r, 0, BASE, foot, std::nullopt);  // boatWings.ts:46
    T.prism(r, BASE, H, glass, std::optional<Rgb>(roof), 6, 0.03);  // boatWings.ts:48
    for (size_t i = 0; i < r.size(); i++) {  // boatWings.ts:49
      const EN a = r[i], b = r[(i + 1) % r.size()];
      const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
      if (l < 0.5) continue;
      const double nx = (b[1] - a[1]) / l * BAND_OFF, ny = -(b[0] - a[0]) / l * BAND_OFF;
      const EN a2 = {a[0] + nx, a[1] + ny}, b2 = {b[0] + nx, b[1] + ny};
      for (double y = BASE + FLOOR; y < H - 0.5; y += FLOOR) T.wall(a2, b2, y - BAND_H, y, band);  // boatWings.ts:54
      T.wall(a2, b2, H, enframe::Hgt(top), band);  // boatWings.ts:55
    }
  }
}

namespace issy_ts {
// leLarge.ts:30
inline std::vector<EN> clip(const std::vector<EN>& r, double x, bool east) {
  std::vector<EN> out;
  auto inside = [&](const EN& p) -> bool { return east ? p[0] >= x : p[0] <= x; };
  for (size_t i = 0; i < r.size(); i++) {
    const EN a = r[i], b = r[(i + 1) % r.size()];
    if (inside(a)) out.push_back(a);
    if (inside(a) != inside(b)) { const double t = (x - a[0]) / (b[0] - a[0]); out.push_back({x, a[1] + t * (b[1] - a[1])}); }
  }
  return out;
}
// leLarge.ts:6 LE_LARGE
constexpr double LL_H = 25, LL_FIN = 2.2, LL_FIN_D = 0.25, LL_FIN_W = 0.3, LL_PLINTH = 6, LL_SLAB_D = 2.5, LL_LOUVRE_LO = 14, LL_LOUVRE_H = 5;
constexpr double LL_SPLIT_E = -2302, LL_HALL_LO = 16, LL_HALL_HI = 27, LL_HALL_POW = 0.8, LL_BOX_E = -2318, LL_BOX_N = -1258, LL_BOX_W = 12, LL_BOX_D = 9, LL_BOX_H = 5, LL_GARDEN_INSET = 0.25, LL_GARDEN_H = 0.6;
// leLarge.ts:39
inline void banded(Tools& T, const std::vector<EN>& ring, double H, double skipE = NAN) {
  const Rgb frame = hex("#6e4a36"), glass = hex("#4d5a62");
  T.prism(ring, 0, H, frame, hex("#8e8c86"), 6, 0.03);
  for (size_t i = 0; i < ring.size(); i++) {
    const EN a = ring[i], b = ring[(i + 1) % ring.size()];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 2 || (std::fabs(a[0] - skipE) < 0.01 && std::fabs(b[0] - skipE) < 0.01)) continue;
    const double ux = (b[0] - a[0]) / l, uy = (b[1] - a[1]) / l, nx = uy, ny = -ux, o = 0.1;
    const EN A = {a[0] + nx * o, a[1] + ny * o}, B = {b[0] + nx * o, b[1] + ny * o};
    for (double y = 4.5; y + 2.5 < H; y += 3.6) T.wall(A, B, y, y + 2.5, glass);
    T.wall(A, B, 0.3, 4, glass);
    for (double s = 1.6; s < l - 0.5; s += 1.6) {
      const EN p = {a[0] + ux * s + nx * 0.5, a[1] + uy * s + ny * 0.5}, q = {p[0] + ux * 0.25, p[1] + uy * 0.25};
      T.wall(p, q, 4, H - 0.3, frame);
    }
  }
}
// leLarge.ts:55
inline void finned(Tools& T, const std::vector<EN>& office, double H, double skipE = NAN) {
  const Rgb frame = hex("#2e2622"), glass = hex("#3c4448");
  T.prism(office, 0, H, frame, hex("#8e8c86"), 6, 0.03);
  for (size_t i = 0; i < office.size(); i++) {
    const EN a = office[i], b = office[(i + 1) % office.size()];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 2 || (std::fabs(a[0] - skipE) < 0.01 && std::fabs(b[0] - skipE) < 0.01)) continue;
    const double ux = (b[0] - a[0]) / l, uy = (b[1] - a[1]) / l, nx = uy, ny = -ux, o = 0.1;
    const EN A = {a[0] + nx * o, a[1] + ny * o}, B = {b[0] + nx * o, b[1] + ny * o};
    T.wall(A, B, 0, LL_PLINTH, hex("#b4b2ac"));
    const EN S = {a[0] + nx * LL_SLAB_D, a[1] + ny * LL_SLAB_D}, E = {b[0] + nx * LL_SLAB_D, b[1] + ny * LL_SLAB_D};
    T.wall(S, E, LL_PLINTH, LL_PLINTH + 0.6, hex("#b4b2ac"));
    T.wall(A, B, LL_PLINTH + 0.6, LL_LOUVRE_LO, glass);
    const double lh = jsMin(H, LL_LOUVRE_LO + LL_LOUVRE_H);
    T.wall({a[0] + nx * 0.3, a[1] + ny * 0.3}, {b[0] + nx * 0.3, b[1] + ny * 0.3}, LL_LOUVRE_LO, lh, hex("#a4624a"), 2, 0.05);
    if (H > lh + 1) T.wall(A, B, lh, H - 0.4, glass);
    for (double s = LL_FIN; s < l - 0.5; s += LL_FIN) {
      const EN p = {a[0] + ux * s + nx * LL_FIN_D, a[1] + uy * s + ny * LL_FIN_D}, q = {p[0] + ux * LL_FIN_W, p[1] + uy * LL_FIN_W};
      T.wall(p, q, LL_PLINTH + 0.6, LL_LOUVRE_LO, frame);
      if (H > lh + 1) T.wall(p, q, lh, H - 0.4, frame);
    }
  }
}
// leLarge.ts:80
inline std::function<double(double)> swell(Tools& T, const std::vector<EN>& ring, double from, double lo, double hi, double pw) {
  double far = from;
  for (const EN& p : ring) if (std::fabs(p[0] - from) > std::fabs(far - from)) far = p[0];
  auto h = [=](double e) -> double { return lo + (hi - lo) * std::pow(jsMin(1, jsMax(0, (e - from) / (far - from))), pw); };
  T.prism(ring, 0, enframe::Hgt([h](double e, double) { return h(e); }), hex("#9c5a3c"), std::optional<Rgb>(hex("#a8684a")), 4, 0.04);
  return h;
}
}  // namespace issy_ts

// leLarge.ts:87
inline void leLarge(MeshBuilder& out, const Fit& fit) {
  using namespace issy_ts;
  static const std::vector<EN> PLAN = {{-2335.4, -1264.9}, {-2333.4, -1270.3}, {-2324.5, -1284.2}, {-2318.5, -1285.7}, {-2310.7, -1282.3}, {-2296.9, -1269.0}, {-2289.4, -1267.9}, {-2253.6, -1268.7}, {-2246.9, -1262.0}, {-2246.3, -1257.7}, {-2321.9, -1240.1}, {-2335.4, -1263.8}};  // leLarge.ts:6
  Tools T = tools(out, registerRing(PLAN, fit));  // leLarge.ts:88
  const std::vector<EN> r = ccwEN(PLAN);
  const std::vector<EN> office = clip(r, LL_SPLIT_E, true);
  banded(T, office, LL_H, LL_SPLIT_E);  // leLarge.ts:90
  double sx = 0, sy = 0;
  for (const EN& p : office) sx += p[0];
  for (const EN& p : office) sy += p[1];
  const double cx = sx / office.size(), cy = sy / office.size(), k = 1 - LL_GARDEN_INSET;
  T.prism(shrinkAbout(office, cx, cy, k), LL_H, LL_H + LL_GARDEN_H, hex("#8e8c86"), hex("#6f8a4a"));  // leLarge.ts:92
  const auto hi = swell(T, clip(r, LL_SPLIT_E, false), LL_SPLIT_E, LL_HALL_LO, LL_HALL_HI, LL_HALL_POW);  // leLarge.ts:94
  const double bx = LL_BOX_E, bn = LL_BOX_N, w = LL_BOX_W / 2, d = LL_BOX_D / 2;
  T.prism({{bx - w, bn - d}, {bx + w, bn - d}, {bx + w, bn + d}, {bx - w, bn + d}}, hi(bx + w) - 1, hi(bx) + LL_BOX_H, hex("#dfe2dc"), hex("#8e8c86"));  // leLarge.ts:96
}

// leLarge.ts:99
inline void leLargeMain(MeshBuilder& out, const Fit& fit) {
  using namespace issy_ts;
  static const std::vector<EN> LARGE = {{-2495.8, -1262.9}, {-2481.7, -1269.4}, {-2457.7, -1277.7}, {-2433.4, -1282.8}, {-2403.7, -1285.4}, {-2364.5, -1284.2}, {-2360.4, -1278.8}, {-2353.1, -1281.3}, {-2349.4, -1274.7}, {-2353.2, -1273.0}, {-2330.9, -1233.5}, {-2359.8, -1217.4}, {-2363.8, -1223.7}, {-2371.2, -1229.8}, {-2388.2, -1216.6}, {-2420.1, -1193.0}, {-2420.9, -1194.4}, {-2431.8, -1186.4}, {-2445.5, -1171.3}, {-2457.0, -1193.3}, {-2387.9, -1239.8}, {-2403.2, -1246.0}, {-2407.0, -1250.7}, {-2408.4, -1264.0}, {-2421.8, -1262.9}, {-2419.8, -1245.6}, {-2453.0, -1221.5}, {-2470.8, -1217.8}};
  static const std::vector<EN> LARGE_COURT = {{-2468.8, -1256.5}, {-2459.4, -1240.0}, {-2437.7, -1255.3}, {-2438.6, -1265.2}};
  const double H = 22, ARM_H = 28, ARM_N = -1215, COPPER_E = -2462, COPPER_LO = 20, COPPER_HI = 30, COPPER_POW = 0.7, COURT_H = 0.6;  // leLarge.ts:107
  Tools T = tools(out, registerRing(LARGE, fit));  // leLarge.ts:112
  const std::vector<EN> r = ccwEN(LARGE);
  const std::vector<EN> body = clip(r, COPPER_E, true);
  const std::vector<EN> south = body;  // leLarge.ts:115 body.filter(() => true)
  finned(T, south, H, COPPER_E);
  std::vector<EN> sel;  // leLarge.ts:117
  for (const EN& p : body) if (p[1] > ARM_N - 30 && p[0] > -2460 && p[0] < -2370) sel.push_back(p);
  const std::vector<EN> arm = ccwEN(sel);
  if (arm.size() >= 3) finned(T, arm, ARM_H);
  swell(T, clip(r, COPPER_E, false), COPPER_E, COPPER_LO, COPPER_HI, COPPER_POW);  // leLarge.ts:119
  T.prism(ccwEN(LARGE_COURT), H, H + COURT_H, hex("#8e8c86"), hex("#6f8a4a"));  // leLarge.ts:120
}

// cirqueBormann.ts:17
inline void cirqueBormann(MeshBuilder& out, const Fit& fit) {
  using namespace issy_ts;
  const int STRIPES = 20; const char* CA = "#c9242d"; const char* CB = "#f3efe6";  // cirqueBormann.ts:7
  const double WALL_H = 4.5, PEAK_H = 15, SAG = 1.1, MAST_H = 4, ROOF_OVER = 1.04;
  const char* FLAG = "#f2c230";
  const double CARAVANS[5][3] = {{1.25, 0.2, 0}, {1.3, 0.6, 20}, {1.22, 1.0, -10}, {1.28, -0.5, 85}, {1.35, 3.8, 5}};
  const double CARAVAN_SIZE[3] = {7, 2.5, 2.6};
  const char* CARAVAN_C[3] = {"#f1f1ee", "#e9e2cf", "#d8dde0"};
  Frame F;  // cirqueBormann.ts:15
  F.p = [](double e, double n, double h) -> V3 { return {e, h, n}; };
  F.n = [](const V3& v) -> V3 { return {v[0], v[2], v[1]}; };
  F.xz = [](double e, double n) -> P2 { return {e, n}; };
  F.y0 = 0;
  Tools T = tools(out, F);
  static const Ring EMPTY;
  const Ring& ring = fit.ring ? *fit.ring : EMPTY;  // cirqueBormann.ts:19
  double sx = 0, sz = 0;
  for (const P2& p : ring) sx += p.x;
  for (const P2& p : ring) sz += p.z;
  const double cx = ring.size() ? sx / ring.size() : 0, cz = ring.size() ? sz / ring.size() : 0;
  double sr = 0;
  for (const P2& p : ring) sr += jsHypot({p.x - cx, p.z - cz});
  const double R = ring.size() ? sr / ring.size() : jsMin(fit.hx, fit.hz);  // cirqueBormann.ts:21
  auto pt = [&](double a, double r, double h) -> V3 { return {cx + jsCos(a) * r, cz + jsSin(a) * r, h}; };  // cirqueBormann.ts:22
  const int n = STRIPES;
  for (int i = 0; i < n; i++) {  // cirqueBormann.ts:24
    const double a0 = (double(i) / n) * PI * 2, a1 = (double(i + 1) / n) * PI * 2, am = (a0 + a1) / 2;
    const Rgb col = hex(i % 2 ? CB : CA);
    const V3 hint = {jsCos(am), jsSin(am), 0};
    T.poly({pt(a0, R, WALL_H), pt(a1, R, WALL_H), pt(a1, R, 0.2), pt(am, R, 0.2 - SAG * 0), pt(a0, R, 0.2)}, col, hint);  // cirqueBormann.ts:28
    const double ro = R * ROOF_OVER;
    T.poly({pt(a0, ro, WALL_H - 0.3), pt(a1, ro, WALL_H - 0.3), {cx, cz, PEAK_H}}, col, {hint[0], hint[1], 0.5});  // cirqueBormann.ts:31
    T.poly({pt(a0, ro, WALL_H - 0.3), pt(a1, ro, WALL_H - 0.3), pt(a1, ro, WALL_H - 0.3 - SAG * 0.2), pt(am, ro, WALL_H - 0.3 - SAG), pt(a0, ro, WALL_H - 0.3 - SAG * 0.2)}, col, hint);  // cirqueBormann.ts:33
  }
  T.beam({cx, cz, PEAK_H - 0.3}, {cx, cz, PEAK_H + MAST_H}, 0.15, hex("#8f9296"));  // cirqueBormann.ts:35
  T.poly({{cx, cz, PEAK_H + MAST_H}, {cx + 2.2, cz, PEAK_H + MAST_H - 0.5}, {cx, cz, PEAK_H + MAST_H - 1.2}}, hex(FLAG), {0, 1, 0});  // cirqueBormann.ts:36
  for (int i = 0; i < 5; i++) {  // cirqueBormann.ts:38
    const double rf = CARAVANS[i][0], ang = CARAVANS[i][1], hd = CARAVANS[i][2];
    const EN c = {cx + jsCos(ang) * R * rf + jsCos(ang) * 6, cz + jsSin(ang) * R * rf + jsSin(ang) * 6};
    const double h = (hd * PI) / 180 + ang + PI / 2;
    const double l = CARAVAN_SIZE[0], w = CARAVAN_SIZE[1], ht = CARAVAN_SIZE[2], cs = jsCos(h), sn = jsSin(h);
    auto q = [&](double a, double b) -> EN { return {c[0] + a * cs - b * sn, c[1] + a * sn + b * cs}; };
    T.prism({q(-l / 2, -w / 2), q(l / 2, -w / 2), q(l / 2, w / 2), q(-l / 2, w / 2)}, 0.5, ht, hex(CARAVAN_C[i % 3]), hex("#bfc3c5"));  // cirqueBormann.ts:43
  }
}

// heliport.ts:21
inline void heliport(MeshBuilder& out, const Fit& fit) {
  using namespace issy_ts;
  (void)fit;
  const EN ORIGIN = {-26, 170};
  static const std::vector<EN> APRON = {{-85, 215}, {-8, 232}, {30, 200}, {32, 128}, {-8, 118}, {-70, 140}};
  static const std::vector<EN> PADS = {{-27, 195}, {-10, 179}, {3, 160}, {-39, 151}, {-55, 168}};
  const double PAD_R = 11, RING_W = 1.3, H_W = 6, H_L = 7, H_BAR = 0.9, HANGAR_H = 6, HANGAR_ANGLE = -20, MAST_H = 7, Y = 0.3;
  const EN HANGAR = {-115, 88}, HANGAR_SIZE = {22, 10};
  static const std::vector<EN> SOCKS = {{-70, 150}, {20, 215}};
  const char* ASPHALT = "#7b7d80"; const char* DISC = "#6a6c70"; const char* ORANGE = "#e8801c"; const char* WHITE = "#f2f2ee"; const char* HANGAR_C = "#eceeee"; const char* HANGAR_ROOF = "#b9bcbe";
  Frame F;  // heliport.ts:19
  F.p = [](double e, double n, double h) -> V3 { return {-e, h, -n}; };
  F.n = [](const V3& v) -> V3 { return {-v[0], v[2], -v[1]}; };
  F.xz = [](double e, double n) -> P2 { return {-e, -n}; };
  F.y0 = 0;
  Tools T = tools(out, F);
  const EN o = ORIGIN;
  auto sh = [&](const EN& p) -> EN { return {p[0] - o[0], p[1] - o[1]}; };  // heliport.ts:23
  std::vector<EN> apron;
  for (const EN& p : APRON) apron.push_back(sh(p));
  T.prism(apron, 0, Y, hex(ASPHALT), hex(ASPHALT));  // heliport.ts:24
  auto disc = [&](const EN& c, double r, double h, const char* col) {  // heliport.ts:25
    std::vector<EN> ring;
    for (int i = 0; i < 20; i++) { const double a = (double(i) / 20) * PI * 2; ring.push_back({c[0] + jsCos(a) * r, c[1] + jsSin(a) * r}); }
    T.cap(ring, h, hex(col));
  };
  auto bar = [&](const EN& a, const EN& b, double w, double h) {  // heliport.ts:30
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]}), nx = -(b[1] - a[1]) / l * w / 2, ny = (b[0] - a[0]) / l * w / 2;
    T.cap({{a[0] + nx, a[1] + ny}, {b[0] + nx, b[1] + ny}, {b[0] - nx, b[1] - ny}, {a[0] - nx, a[1] - ny}}, h, hex(WHITE));
  };
  for (const EN& raw : PADS) {  // heliport.ts:34
    const EN c = sh(raw);
    disc(c, PAD_R, Y + 0.04, ORANGE);
    disc(c, PAD_R - RING_W, Y + 0.08, DISC);
    const double w = H_W / 2, l = H_L / 2, h = Y + 0.12;
    bar({c[0] - w, c[1] - l}, {c[0] - w, c[1] + l}, H_BAR, h);
    bar({c[0] + w, c[1] - l}, {c[0] + w, c[1] + l}, H_BAR, h);
    bar({c[0] - w, c[1]}, {c[0] + w, c[1]}, H_BAR, h);
  }
  const double ha = (HANGAR_ANGLE * PI) / 180;  // heliport.ts:43
  const EN hc = sh(HANGAR);
  const double cxh = jsCos(ha), sxh = jsSin(ha), hw = HANGAR_SIZE[0] / 2, hd = HANGAR_SIZE[1] / 2;
  auto hp = [&](double a, double b) -> EN { return {hc[0] + a * cxh - b * sxh, hc[1] + a * sxh + b * cxh}; };
  T.prism({hp(-hw, -hd), hp(hw, -hd), hp(hw, hd), hp(-hw, hd)}, 0, HANGAR_H, hex(HANGAR_C), hex(HANGAR_ROOF));  // heliport.ts:45
  for (const EN& raw : SOCKS) {  // heliport.ts:47
    const EN c = sh(raw);
    const V3 top = {c[0], c[1], MAST_H};
    T.beam({c[0], c[1], 0}, top, 0.12, hex("#9a9c9e"));
    for (int i = 0; i < 4; i++) T.beam({c[0] + i * 0.9, c[1], MAST_H - i * 0.12}, {c[0] + (i + 1) * 0.9, c[1], MAST_H - (i + 1) * 0.12}, 0.5 - i * 0.1, hex(i % 2 ? WHITE : ORANGE));
  }
}

namespace issy_ts {
// aquaboulevard.ts:49
inline std::vector<EN> clipStrip(const std::vector<EN>& ring, const EN& u, double s0, double s1) {
  auto cut = [&](const std::vector<EN>& pts, double sign, double lim) -> std::vector<EN> {
    auto d = [&](const EN& p) -> double { return sign * (p[0] * u[0] + p[1] * u[1] - lim); };
    std::vector<EN> res;
    for (size_t i = 0; i < pts.size(); i++) {
      const EN a = pts[i], b = pts[(i + 1) % pts.size()];
      const double da = d(a), db = d(b);
      if (da >= 0) res.push_back(a);
      if ((da >= 0) != (db >= 0)) { const double t = da / (da - db); res.push_back({a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t}); }
    }
    return res;
  };
  return cut(cut(ring, 1, s0), -1, s1);
}
}  // namespace issy_ts

// aquaboulevard.ts:63
inline void aquaboulevard(MeshBuilder& out, const Fit& fit) {
  using namespace issy_ts;
  static const std::vector<EN> MAIN = {{140, 159.1}, {140.3, 157.3}, {135, 149.2}, {132.1, 151.1}, {128.2, 145.2}, {125, 147.3}, {72.1, 67}, {82.8, 60.1}, {85.6, 53.6}, {103.1, 42.1}, {109.4, 51.5}, {142.8, 29.7}, {91.5, -48.9}, {84, -44.1}, {30.2, -127.6}, {-10.7, -100.7}, {-12.4, -103.3}, {-25.6, -94.5}, {-22.3, -89.7}, {-18.7, -79.7}, {-25.1, -75.5}, {-28.7, -81}, {-40.4, -73.4}, {-32.2, -60.5}, {-35.5, -58.4}, {-16.1, -28.8}, {-13.1, -30.7}, {-5.1, -18.4}, {-10, -13.2}, {-4.4, -4.7}, {-0.2, 1.8}, {3, 6.9}, {-4.3, 11.6}, {-7.3, 13.5}, {4.4, 31.6}, {12.1, 43.4}, {10.9, 47.9}, {15.6, 48.7}, {24.5, 62.5}, {34, 77.1}, {27.6, 81.5}, {25.3, 83.1}, {34.7, 97}, {50.4, 120.3}, {67.4, 109.8}, {71.3, 115.5}, {60, 122.7}, {63.6, 128}, {56.2, 132.7}, {93.1, 189.3}, {110, 178.4}, {130.9, 164.9}};  // aquaboulevard.ts:6
  static const std::vector<EN> PATHE = {{-20.7, -172}, {-10.3, -180.1}, {-5.9, -176.3}, {0.7, -170.5}, {8.3, -159.7}, {22.2, -144}, {14.6, -139}, {18.8, -135.2}, {4.4, -127.9}, {-5.1, -126.1}, {-12.4, -130.3}, {-10.8, -127.8}, {-16.7, -124.1}, {-14.4, -120.6}, {-11.8, -118.3}, {-16.3, -115.4}, {-19.9, -114.7}, {-22.5, -112.6}, {-25, -116.6}, {-28.1, -114.5}, {-47, -143.6}, {-36.9, -151.6}, {-25.6, -134.3}, {-17.5, -137.6}, {-5.5, -144.1}, {-2.8, -146.6}, {-5.4, -151.2}, {-8.1, -153.1}};  // aquaboulevard.ts:7
  static const std::vector<EN> ANNEX = {{-45.5, -103.6}, {-42, -98.9}, {-52, -92.5}, {-54.5, -96.3}, {-57.9, -94}, {-70.5, -113.6}, {-60.3, -121.5}, {-55.6, -114.4}, {-40.7, -124}, {-33.6, -113.1}, {-46.3, -105}};  // aquaboulevard.ts:8
  // aquaboulevard.ts:10 AQUA
  const double AXIS = 22;
  struct Zone { double s0, s1, h; const char* wc; const char* rc; };
  static const Zone ZONES[3] = {{-400, -45, 12, "#7d8183", "#6c6f71"}, {-45, 118, 15, "#6d7174", "#55595b"}, {118, 400, 32, "#3e9a96", "#8f9a9b"}};
  const double FLOOR = 3.5, SIGN_H[2] = {22, 24.6}, SIGN2_H[2] = {13.6, 15.6}, BAND_H = 1.4;
  const char* SIGN_C = "#f1f1ee"; const char* SIGN2_C = "#c8322d"; const char* SIGN_DARK = "#23262a"; const char* BAND_C = "#1f6f73";
  const double PATHE_H = 11, RED_S = -150, ANNEX_H = 7;
  const char* PATHE_C = "#85898b"; const char* PATHE_ROOF = "#6f7274"; const char* RED_ROOF = "#a85a4a"; const char* ANNEX_C = "#7a7d7f";
  const double PYRAMIDS[4][4] = {{54, 72, 110, 0.4}, {24, 22, 92, 0.42}, {-1, -28, 92, 0.42}, {-20, -64, 64, 0.42}};
  const double M_PX = 0.55, PYR_AXIS = 28.7, PYR_SCALE = 0.82, RIBS = 4, RIM = 1.4, SINK = 0.3;
  const char* GLASS = "#6f93a8"; const char* FRAME = "#e9eef1"; const char* RIM_C = "#c9c6bd";
  const double TOWERS[3][4] = {{-27, 8, 3.2, 20}, {-38, 30, 2.8, 15}, {-24, -18, 2.6, 12}};
  const double COIL_R = 5, COIL_TURNS = 2.5, COIL_TUBE = 0.9;
  const std::vector<V3> LONG = {{6, 42, 17}, {-22, 54, 13}, {-52, 58, 8}, {-82, 50, 3}};
  const double LONG_W = 3.4;
  const std::vector<std::vector<V3>> TUBES = {{{4, 20, 13}, {-14, 4, 4}, {-30, -2, 1.2}}, {{8, 0, 11}, {-12, -14, 4}, {-24, -34, 1.2}}, {{10, 56, 13}, {-6, 74, 6}, {-18, 88, 1.2}}};
  const char* TEAL = "#1fa5a8"; const char* ORANGE = "#e8741a"; const char* BLUE = "#2e86d6"; const char* GREY = "#9aa2a8"; const char* TOWER_C = "#d9dbdc";
  std::vector<EN> all = MAIN;  // aquaboulevard.ts:64
  all.insert(all.end(), PATHE.begin(), PATHE.end());
  all.insert(all.end(), ANNEX.begin(), ANNEX.end());
  Tools T = tools(out, registerRing(all, fit));
  const double ar = (AXIS * PI) / 180;  // aquaboulevard.ts:65
  const EN u = {jsSin(ar), jsCos(ar)};
  const std::vector<EN> main = ccwEN(MAIN);
  auto zoneH = [&](double s) -> double { for (const Zone& z : ZONES) if (s >= z.s0 && s < z.s1) return z.h; return ZONES[2].h; };  // aquaboulevard.ts:67
  for (const Zone& z : ZONES) {  // aquaboulevard.ts:69
    const double h = z.h;
    const std::vector<EN> r = clipStrip(main, u, z.s0, z.s1);
    if (r.size() < 3) continue;
    const bool tall = h > 20;
    T.prism(r, 0, h, hex(z.wc), hex(z.rc), tall ? 3.5 : 10, tall ? 0.05 : 0.03);
    if (tall) {  // aquaboulevard.ts:74
      const std::vector<EN> rr = ccwEN(r);
      const EN se = {u[1], -u[0]};
      for (size_t i = 0; i < rr.size(); i++) {
        const EN a = rr[i], b = rr[(i + 1) % rr.size()];
        const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
        if (l < 5) continue;
        const double nx = (b[1] - a[1]) / l, ny = -(b[0] - a[0]) / l;
        if (nx * se[0] + ny * se[1] < 0.8) continue;
        const double o = 0.15;
        const EN A = {a[0] + nx * o, a[1] + ny * o}, B = {b[0] + nx * o, b[1] + ny * o};
        for (double y = FLOOR + 1; y + BAND_H < h - 1; y += FLOOR) T.wall(A, B, y, y + BAND_H, hex(BAND_C));  // aquaboulevard.ts:82
        const double o2 = 0.3;
        const EN A2 = {a[0] + nx * o2, a[1] + ny * o2}, B2 = {b[0] + nx * o2, b[1] + ny * o2};
        T.wall(A2, B2, SIGN_H[0], SIGN_H[1], hex(SIGN_C));  // aquaboulevard.ts:84
        T.wall(A2, B2, SIGN2_H[0], SIGN2_H[1], hex(SIGN2_C));
        T.wall(A2, B2, 0.5, 5, hex(SIGN_DARK));
      }
    }
  }
  const std::vector<EN> pr = ccwEN(PATHE);  // aquaboulevard.ts:90
  const std::vector<EN> red = clipStrip(pr, u, -400, RED_S);
  T.prism(pr, 0, PATHE_H, hex(PATHE_C), hex(PATHE_ROOF), 10);  // aquaboulevard.ts:91
  if (red.size() >= 3) T.cap(ccwEN(red), PATHE_H + 0.06, hex(RED_ROOF));  // aquaboulevard.ts:92
  T.prism(ANNEX, 0, ANNEX_H, hex(ANNEX_C), hex(PATHE_ROOF), 8);  // aquaboulevard.ts:93
  const Rgb glass = hex(GLASS), frameC = hex(FRAME);  // aquaboulevard.ts:95
  const double pa = (PYR_AXIS * PI) / 180, ux = jsSin(pa), uy = jsCos(pa);
  for (int pi = 0; pi < 4; pi++) {
    const double e = PYRAMIDS[pi][0], n = PYRAMIDS[pi][1], b0 = PYRAMIDS[pi][2], hf = PYRAMIDS[pi][3];
    const EN c = {e, n};
    const double b = b0 * PYR_SCALE, s = (b * M_PX) / 2, h = b * M_PX * hf;
    const double base = zoneH(e * u[0] + n * u[1]) - SINK;
    std::vector<EN> cs;
    for (int i = 0; i < 4; i++) {
      const double sx = (i == 0 || i == 3) ? -1 : 1, sy = i < 2 ? -1 : 1;
      cs.push_back({c[0] + ux * sy * s + uy * sx * s, c[1] + uy * sy * s - ux * sx * s});
    }
    std::vector<EN> rim;
    for (const EN& q : cs) rim.push_back({c[0] + (q[0] - c[0]) * 1.03, c[1] + (q[1] - c[1]) * 1.03});
    T.prism(rim, base, base + RIM + SINK, hex(RIM_C), std::nullopt);  // aquaboulevard.ts:105
    const V3 apex = {c[0], c[1], base + RIM + h};
    for (int i = 0; i < 4; i++) {
      const EN a = cs[i], d = cs[(i + 1) % 4];
      const double z0 = base + RIM;
      T.poly({{a[0], a[1], z0}, {d[0], d[1], z0}, apex}, glass, {(a[0] + d[0]) / 2 - c[0], (a[1] + d[1]) / 2 - c[1], 0.6});  // aquaboulevard.ts:109
      T.beam({a[0], a[1], z0}, apex, 0.25, frameC);
      for (int r = 1; r <= (int)RIBS; r++) {
        const double t = r / (RIBS + 1);
        auto q = [&](const EN& p) -> V3 { return {p[0] + (c[0] - p[0]) * t, p[1] + (c[1] - p[1]) * t, z0 + h * t}; };
        T.beam(q(a), q(d), 0.12, frameC);
      }
    }
  }
  const char* cols[3] = {TEAL, ORANGE, BLUE};  // aquaboulevard.ts:119
  for (int k = 0; k < 3; k++) {
    const double e = TOWERS[k][0], n = TOWERS[k][1], r = TOWERS[k][2], h = TOWERS[k][3];
    std::vector<EN> oct;
    for (int i = 0; i < 8; i++) oct.push_back({e + jsCos((i * PI) / 4) * r, n + jsSin((i * PI) / 4) * r});
    T.prism(oct, 0, h, hex(TOWER_C), hex(GREY));  // aquaboulevard.ts:122
    const double phases[2] = {0, PI};
    const char* pcol[2] = {cols[k % 3], cols[(k + 1) % 3]};
    for (int q = 0; q < 2; q++) {
      const double phase = phases[q];
      const int steps = (int)jsRound(COIL_TURNS * 14);
      bool havePrev = false;
      V3 prev = {0, 0, 0};
      for (int i = 0; i <= steps; i++) {
        const double t = double(i) / steps, a = phase + t * COIL_TURNS * PI * 2, z = h - 1 - t * (h - 2.5);
        const V3 p = {e + jsCos(a) * (r + COIL_R - 2), n + jsSin(a) * (r + COIL_R - 2), z};
        if (havePrev) T.beam(prev, p, COIL_TUBE / 2, hex(pcol[q]));
        prev = p; havePrev = true;
      }
    }
  }
  auto chain = [&](const std::vector<V3>& pts, double w, const char* col) {  // aquaboulevard.ts:137
    for (size_t i = 0; i + 1 < pts.size(); i++) T.beam(pts[i], pts[i + 1], w / 2, hex(col));
    for (size_t i = 1; i + 1 < pts.size(); i++) T.beam({pts[i][0], pts[i][1], 0}, {pts[i][0], pts[i][1], pts[i][2]}, 0.3, frameC);
  };
  chain(LONG, LONG_W, BLUE);  // aquaboulevard.ts:141
  for (size_t i = 0; i < TUBES.size(); i++) chain(TUBES[i], 1.6, i % 2 ? GREY : TEAL);
}

// dispatch for this header
inline bool issyHas(const std::string& k) {
  return k == "laBarge" || k == "dgac" || k == "aquaOffice" || k == "capgemini" || k == "mirrorPrism" || k == "boatWings" || k == "leLarge" || k == "leLargeMain" || k == "cirqueBormann" || k == "heliport" || k == "aquaboulevard";
}
inline bool issyBuild(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "laBarge") laBarge(out, fit); else if (k == "dgac") dgac(out, fit); else if (k == "aquaOffice") aquaOffice(out, fit);
  else if (k == "capgemini") capgemini(out, fit); else if (k == "mirrorPrism") mirrorPrism(out, fit); else if (k == "boatWings") boatWings(out, fit);
  else if (k == "leLarge") leLarge(out, fit); else if (k == "leLargeMain") leLargeMain(out, fit); else if (k == "cirqueBormann") cirqueBormann(out, fit);
  else if (k == "heliport") heliport(out, fit); else if (k == "aquaboulevard") aquaboulevard(out, fit);
  else return false;
  return true;
}
}  // namespace lmt6
}  // namespace geo
