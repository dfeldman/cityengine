// lmT31 (a): paris/monuments/chapelle-expiatoire.ts, memorial-deportation.ts, sainte-trinite.ts. Line-by-line; `// file.ts:N` tags.
// signText is a documented no-op (parts.hpp). Names live in geo::lmt31::a_ts.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "paris_monuments_churches.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"
#include "column.hpp"
#include "models.hpp"
#include "kit.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt31 {
namespace a_ts {
using palaces::archOn;
using palaces::pedimentOn;
using palaces::rectOn;

// ================================================================ chapel-expiatoire.ts
namespace ce {
constexpr double HX = 18.55;  // :18
constexpr double HZ = 31.85;
inline void expiatoire(MeshBuilder& out) {  // :25
  const palaces::Pal p = monuments::pal("#ddd4c1", "#59636a");
  const Rgb green = hex("#7fae98");
  const double cx = -0.25;
  const double cz = 17.05;
  // THE GALLERIES down both sides of the garden
  for (const int s : {-1, 1}) {
    const double xo = s * 17.9;
    const double xi = s * 13.6;
    block(out, std::min(xo, xi), std::max(xo, xi), -29.5, 9.0, 0, 4.2, p.stone);
    for (double z = -28.0; z < 8.5; z += 3.1) {
      archOn(out, s < 0 ? Face::px : Face::mx, xi, z + 1.55, 0.8, 2.0, 2.8, p.dark);
      auto P = [&](double u, double y) -> V3 { return {xi - s * 0.04, y, z + 1.55 + u}; };
      out.quad({{P(-1.5, 4.2), P(1.5, 4.2), P(0, 5.7), P(0, 5.7)}}, {(double)-s, 0, 0}, UVQ, p.trim, FIXED);
      roof(out, std::min(xo, xi) - 0.1, std::max(xo, xi) + 0.1, z + 0.05, z + 3.05, 4.2, 1.5, 0.01, 1.5, p.stone);
      box(out, xi - s * 0.25, 5.9, z + 1.55, 0.3, 0.25, 0.3, p.trim, FIXED);
    }
  }
  // the porter's pavilion at the far end
  block(out, -6.5, 6.5, -31.85, -24.5, 0, 8.5, p.stone);
  roof(out, -6.8, 6.8, -32.1, -24.3, 8.5, 2.2, 3.2, 3.2, p.slate);
  archOn(out, Face::mz, -31.85, 0, 0.3, 2.6, 4.6, p.dark);
  pedimentOn(out, Face::mz, -31.85, -3.0, 3.0, 5.6, 1.4, 0.3, p.trim);
  archOn(out, Face::pz, -24.5, 0, 0.3, 2.6, 4.6, p.dark);
  for (const int s : {-1, 1}) block(out, s < 0 ? -17.9 : 6.5, s < 0 ? -6.5 : 17.9, -31.6, -29.5, 0, 4.2, p.stone);

  // THE CHAPEL
  block(out, cx - 9.4, cx + 9.4, cz - 13.5, cz + 12.4, 0, 1.6, p.deep);
  for (int k = 0; k < 6; k++) block(out, cx - 4.6, cx + 4.6, cz - 17.0 + k * 0.6, cz - 13.4, 0, 0.27 * (k + 1), p.trim);
  const double y0 = 1.6;
  block(out, cx - 5.3, cx + 5.3, cz - 12.0, cz - 0.6, y0, 12.0, p.stone);
  block(out, cx - 5.5, cx + 5.5, cz - 12.2, cz - 0.4, 11.4, 12.6, p.trim);
  archOn(out, Face::mz, cz - 12.0, cx, y0, 1.8, 3.6, p.dark);
  const double zp = cz - 15.6;
  for (const double x : {-3.3, -1.1, 1.1, 3.3}) classicalColumn(out, cx + x, zp + 0.5, y0, y0 + 6.2, 0.42, p.stone, monuments::colOpts(ColumnOrder::doric, ColumnTier::mid, M_PI));
  block(out, cx - 4.1, cx + 4.1, zp, cz - 12.0, y0 + 6.2, y0 + 7.4, p.trim);
  pedimentOn(out, Face::mz, zp, cx - 4.2, cx + 4.2, y0 + 7.4, 1.9, 0.4, p.trim);
  roof(out, cx - 4.2, cx + 4.2, zp, cz - 12.0, y0 + 7.4, 1.9, 4.2, 0.01, p.slate);
  // the domed square
  const double dz = cz + 3.0;
  block(out, cx - 5.3, cx + 5.3, dz - 3.6, dz + 3.6, y0, 10.0, p.stone);
  const double apses[3][2] = {{cx - 5.3, dz}, {cx + 5.3, dz}, {cx, dz + 3.6}};
  for (const auto& a : apses) {
    const double ax = a[0], az = a[1];
    prism(out, ax, az, y0, 8.0, 3.5, 16, p.stone, FIXED);
    prism(out, ax, az, 8.0, 8.6, 3.75, 16, p.trim, FIXED);
    monuments::DomeOpts o; o.sides = 16; o.steps = 5;
    monuments::domeOf(out, ax, az, 8.6, 3.5, 2.6, green, monuments::quarter, o);
  }
  prism(out, cx, dz, 10.0, 12.6, 5.0, 24, p.stone, FIXED);
  prism(out, cx, dz, 12.6, 13.1, 5.3, 24, p.trim, FIXED);
  monuments::DomeOpts o2; o2.sides = 24; o2.steps = 8;
  monuments::domeOf(out, cx, dz, 13.1, 5.0, 4.3, green, [](double t) { return std::pow(jsCos(std::asin(std::min(1.0, t))), 0.85); }, o2);
  prism(out, cx, dz, 16.9, 18.3, 1.6, 12, hex("#9fb3b5"), FIXED);
  prism(out, cx, dz, 18.3, 18.7, 1.8, 12, green, FIXED, 1.2);
  prism(out, cx, dz, 18.7, 19.4, 0.25, 8, p.gold, FIXED, 0.15);
}
}  // namespace ce
inline void chapelleExpiatoire(MeshBuilder& out, const Fit& fit) {  // :22
  monuments::graded(out, fit, ce::HX, ce::HZ, [](MeshBuilder& q) { ce::expiatoire(q); });
}

// ================================================================ memorial-deportation.ts
namespace md {
inline const Rgb WALL = hex("#9c9788");  // :13
inline const Rgb TERRACE = hex("#99948a");
inline const Rgb FLAG = hex("#8a867b");
inline const Rgb COURT = hex("#6f6c64");
inline const Rgb IRON = hex("#17181a");
inline const Rgb CUT = hex("#7a6230");
constexpr double G = 0;
constexpr double TOP = 1.35;
inline const Ring& OUTER() {
  static const Ring r = monuments::ring({-14.2, 11.7, -8.3, -12.6, -6.6, -14.7, -4.9, -15.3, -3.5, -15.4, -2.0, -15.2, 0.0, -13.6, 14.2, 6.3, 9.6, 9.4, 1.2, 15.4, -8.5, 13.0, -13.1, 11.9});
  return r;
}
inline const Ring& COURT_RING() {
  static const Ring r = monuments::ring({-9.7, 4.1, -7.6, 4.6, -7.4, 9.8, -6.3, 10.0, -6.5, 4.9, -0.8, 6.5, 2.2, 4.3, 5.9, 8.5, 6.8, 7.7, 3.1, 3.6, 4.3, 2.7, 6.3, 1.2, -2.8, -11.5, -3.6, -11.9, -4.5, -11.9, -5.3, -11.3, -5.8, -10.6});
  return r;
}
// :84 The treads of a narrow stair from the terrace to the court.
inline void stair(MeshBuilder& out, const P2& top, const P2& foot, double w) {
  const int n = 7;
  const double dx = foot.x - top.x;
  const double dz = foot.z - top.z;
  const double L = std::hypot(dx, dz);
  const double tx = dx / L;
  const double tz = dz / L;
  const double nx = -tz;
  const double nz = tx;
  for (int k = 0; k < n; k++) {
    const double u0 = ((double)k / n) * L;
    const double u1 = ((double)(k + 1) / n) * L;
    const double y = TOP - 0.02 - (((k + 1) * (TOP - G - 0.12)) / n);
    auto P = [&](double u, double s, double yy) -> V3 { return {top.x + tx * u + nx * s * w / 2, yy, top.z + tz * u + nz * s * w / 2}; };
    out.quad({{P(u0, -1, y), P(u0, 1, y), P(u1, 1, y), P(u1, -1, y)}}, {0, 1, 0}, UVQ, k % 2 ? shade(TERRACE, 0.9) : shade(TERRACE, 0.82), FIXED);
    out.quad({{P(u1, -1, y), P(u1, 1, y), P(u1, 1, y - (TOP - G - 0.12) / n), P(u1, -1, y - (TOP - G - 0.12) / n)}}, {tx, 0, tz}, UVQ, shade(TERRACE, 0.62), FIXED);
  }
}
}  // namespace md
inline void memorialDeportation(MeshBuilder& out, const Fit&) {  // :35
  using namespace md;
  const Ring outer = monuments::ccw(OUTER());
  Ring hole = monuments::ccw(COURT_RING());
  std::reverse(hole.begin(), hole.end());
  capPolygonWithHoles(out, {monuments::ccw(offsetRing(outer, 1.5)), Ring(outer.rbegin(), outer.rend())}, G + 0.06, FLAG, FIXED);
  monuments::walls(out, outer, 0, TOP, WALL);
  capPolygonWithHoles(out, {outer, hole}, TOP, TERRACE, FIXED);
  capPolygonWithHoles(out, {monuments::ccw(COURT_RING())}, G + 0.1, COURT, FIXED);
  for (size_t i = 0; i < hole.size(); i++) {
    const P2 a = hole[i];
    const P2 b = hole[(i + 1) % hole.size()];
    const double dx = b.x - a.x;
    const double dz = b.z - a.z;
    double L = std::hypot(dx, dz);
    if (L == 0) L = 1;
    out.quad({{{a.x, G, a.z}, {b.x, G, b.z}, {b.x, TOP, b.z}, {a.x, TOP, a.z}}}, {dz / L, 0, -dx / L}, UVQ, shade(WALL, 0.78), FIXED);
  }
  stair(out, {-6.95, 9.9}, {-7.05, 4.9}, 1.1);
  stair(out, {6.35, 8.1}, {2.65, 3.95}, 1.05);
  const double planes[2][2] = {{-11.86, 1}, {-15.4, -1}};
  for (const auto& ps : planes) {
    const double plane = ps[0];
    const Face f = ps[1] > 0 ? Face::pz : Face::mz;
    rectOn(out, f, plane, -5.2, -2.9, G + 0.05, TOP - 0.1, IRON, 0.05);
    for (int i = 1; i < 4; i++) rectOn(out, f, plane, -5.2 + i * 0.58 - 0.04, -5.2 + i * 0.58 + 0.04, G + 0.05, TOP - 0.1, shade(WALL, 0.8), 0.08);
    for (int i = 1; i < 3; i++) rectOn(out, f, plane, -5.2, -2.9, G + i * 0.4 - 0.03, G + i * 0.4 + 0.03, shade(WALL, 0.8), 0.08);
  }
  block(out, 0.5, 1.25, 4.68, 5.6, G + 0.1, TOP - 0.25, IRON);
  {  // memorial-deportation.ts:68 the dates cut in the two long flanks
    std::vector<EdgeAt> edges;
    for (size_t i = 0; i < outer.size(); i++) edges.push_back(edgeAt(outer, (int)i));
    std::stable_sort(edges.begin(), edges.end(), [](const EdgeAt& a, const EdgeAt& b) { return b.L - a.L < 0; });
    signText(out, "1940", edges[0].mid.x + edges[0].nx * 0.05, G + 0.72, edges[0].mid.z + edges[0].nz * 0.05, 0.55, CUT, edges[0].heading);
    signText(out, "1945", edges[1].mid.x + edges[1].nx * 0.05, G + 0.72, edges[1].mid.z + edges[1].nz * 0.05, 0.55, CUT, edges[1].heading);
  }
}

// ================================================================ sainte-trinite.ts
namespace st {
constexpr double HX = 11.45;  // :20
constexpr double HZ = 11.55;
inline const Rgb STONE = hex("#dfd8c8");
inline const Rgb GOLD = hex("#f5d67c");
inline const Rgb CROSS = hex("#e8d9a6");
inline const Rgb DOOR = hex("#4d3a2a");
inline const Rgb SLIT = hex("#1d1f24");
constexpr double BAY = 9.7;
constexpr double CORNER = 3.8;
constexpr double EAVES = 17.8;
constexpr double CORNER_TOP = 19.6;
inline const double STRATA[][3] = {
  {0.5, 1.1, 0.86}, {1.5, 1.7, 1.05}, {2.3, 2.5, 0.84}, {3.0, 3.6, 1.04}, {4.0, 4.15, 0.82}, {4.8, 5.3, 0.88}, {5.9, 6.05, 1.05},
  {6.6, 6.8, 0.84}, {7.5, 8.2, 1.04}, {8.7, 8.85, 0.82}, {9.4, 9.9, 0.88}, {10.5, 10.65, 0.83}, {11.2, 11.9, 1.05}, {12.4, 12.6, 0.84},
  {13.3, 13.5, 1.05}, {14.1, 14.7, 0.87}, {15.3, 15.45, 0.82}, {16.1, 16.6, 1.04}, {17.2, 17.4, 0.84}, {18.1, 18.8, 0.88},
};
inline void bulb(MeshBuilder& out, double x, double z, double y0, double r, double h, double cross) {  // :88
  prism(out, x, z, y0, y0 + 0.2, r * 0.8, 20, shade(GOLD, 0.78), FIXED, r * 0.76, false);
  monuments::DomeOpts o; o.sides = r > 4 ? 28 : 20; o.steps = 16;
  monuments::domeOf(out, x, z, y0 + 0.2, r, h - 0.2, GOLD, monuments::onion, o);
  monuments::orthodoxCross(out, x, z, y0 + h - 0.15, cross, CROSS);
}
inline void trinite(MeshBuilder& out) {  // :47
  block(out, -BAY, BAY, -BAY, BAY, 0, EAVES, STONE);
  for (const int sx : {-1, 1}) {
    for (const int sz : {-1, 1}) {
      const double x0 = std::min(sx * CORNER, sx * HX);
      const double x1 = std::max(sx * CORNER, sx * HX);
      const double z0 = std::min(sz * CORNER, sz * HX);
      const double z1 = std::max(sz * CORNER, sz * HX);
      block(out, x0, x1, z0, z1, 0, CORNER_TOP, STONE);
      block(out, x0 - 0.06, x1 + 0.06, z0 - 0.06, z1 + 0.06, CORNER_TOP - 0.22, CORNER_TOP, shade(STONE, 1.04));
      for (const auto& s : STRATA) {
        const double y0 = s[0], y1 = s[1];
        const Rgb c = shade(STONE, s[2]);
        rectOn(out, sz < 0 ? Face::mz : Face::pz, sz * HX, x0, x1, y0, y1, c, 0.05);
        rectOn(out, sx < 0 ? Face::mx : Face::px, sx * HX, z0, z1, y0, y1, c, 0.05);
        rectOn(out, sz < 0 ? Face::mz : Face::pz, sz * CORNER, x0, x1, y0, y1, c, 0.05);
        rectOn(out, sx < 0 ? Face::mx : Face::px, sx * CORNER, z0, z1, y0, y1, c, 0.05);
      }
    }
  }
  for (const Face f : palaces::ALL) {
    const int s = f == Face::mz || f == Face::mx ? -1 : 1;
    const double plane = s * BAY;
    rectOn(out, f, plane, -CORNER, CORNER, EAVES - 0.25, EAVES, shade(STONE, 1.04), 0.08);
    archOn(out, f, plane, 0, 0, 3.0, 5.2, shade(STONE, 0.82), 0.06);
    archOn(out, f, plane, 0, 0, 2.5, 4.8, DOOR, 0.09);
    for (const double t : {-1.25, 0.0, 1.25}) rectOn(out, f, plane, t - 0.16, t + 0.16, 7.8, 15.2, SLIT, 0.06);
  }
  prism(out, 0, 0, EAVES, 23.0, 5.5, 24, STONE, 0, 5.5, false);
  prism(out, 0, 0, 22.8, 23.2, 5.75, 24, shade(STONE, 1.04), 0, 5.75, true);
  bulb(out, 0, 0, 23.2, 5.2, 9.6, 4.2);
  for (const int sx : {-1, 1}) {
    for (const int sz : {-1, 1}) bulb(out, sx * 7.65, sz * 7.65, CORNER_TOP, 2.55, 5.6, 2.6);
  }
}
}  // namespace st
inline void sainteTrinite(MeshBuilder& out, const Fit& fit) {  // :43
  palaces::fitted(out, fit, st::HX, st::HZ, [](MeshBuilder& q) { st::trinite(q); });
}

}  // namespace a_ts
}  // namespace lmt31
}  // namespace geo
