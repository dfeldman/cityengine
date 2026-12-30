// lmT16: sf/clarke-mansion.ts (clarkeMansion_250_Douglass). Line-by-line; `// clarke-mansion.ts:N` tags. Names live in geo::lmt16::clarke_ts.
// spireOn is lmt1::spireOn (sf_lmt1.hpp); lathe is column.ts's (column_ts::lathe); railing 'posts' is emb_ts::railingPosts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "column.hpp"
#include "parts.hpp"
#include "sf_lmt1.hpp"
#include "sf_lmt16_emb.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt16 {
namespace clarke_ts {

inline const Rgb WALL{0.84, 0.85, 0.87};  // clarke-mansion.ts:11
inline const Rgb SHINGLE{0.8, 0.82, 0.84};
inline const Rgb TRIM{0.95, 0.95, 0.94};
inline const Rgb STRIPE{0.43, 0.45, 0.46};
inline const Rgb BASE{0.36, 0.38, 0.39};
inline const Rgb SLATE{0.28, 0.29, 0.31};
inline const Rgb LEAD{0.55, 0.56, 0.53};
inline const Rgb CONE{0.62, 0.63, 0.62};
inline const Rgb GOLD{0.85, 0.68, 0.25};
inline const Rgb BRICK{0.61, 0.29, 0.22};
inline const Rgb GLASS{0.16, 0.18, 0.22};
inline const Rgb IRON{0.17, 0.18, 0.2};
inline double CB() { return surfaceTag("clapboard"); }
inline double TL() { return surfaceTag("tile"); }
inline double GL() { return surfaceTag("glass"); }
inline double ST() { return surfaceTag("ashlar"); }
inline double MT() { return surfaceTag("metal"); }
inline double BK() { return surfaceTag("brick"); }

inline constexpr double Y_BURIED = -3.0, Y_MAIN = 2.6, Y_SECOND = 7.0, Y_EAVE = 10.8, RISE = 6.6, OVER = 0.5;  // clarke-mansion.ts:30
struct Box4 { double x0, x1, z0, z1; };
inline constexpr Box4 MAIN{-10.0, 7.4, -6.2, 7.8};
inline constexpr Box4 ANNEX{7.4, 10.4, -0.3, 7.8};
inline const P2 BAY_E{-8.3, -4.4}, BAY_W{7.4, -3.5};
inline constexpr double BAY_R = 2.6;
inline const P2 TOWER{-8.9, 5.8};
inline constexpr double TOWER_R = 2.7;
inline constexpr double PORCH_x0 = -3.8, PORCH_x1 = 3.8, PORCH_z = -8.6;

// clarke-mansion.ts:46
inline void plaque(MeshBuilder& out, double cx, double cy, double cz, double hw, double hh, double heading, double proud, const Rgb& c, double tag) {
  const double nx = jsSin(heading), nz = jsCos(heading), tx = nz, tz = -nx;
  const double x = cx + nx * proud, z = cz + nz * proud;
  out.quad({{{x - tx * hw, cy - hh, z - tz * hw}, {x + tx * hw, cy - hh, z + tz * hw}, {x + tx * hw, cy + hh, z + tz * hw}, {x - tx * hw, cy + hh, z - tz * hw}}},
    {nx, 0, nz}, UVQ, c, tag);
}

// clarke-mansion.ts:52
inline void sash(MeshBuilder& out, double cx, double cz, double heading, double y0, double y1, double hw = 0.55) {
  const double ym = (y0 + y1) / 2, hh = (y1 - y0) / 2;
  plaque(out, cx, ym, cz, hw + 0.12, hh + 0.12, heading, 0.04, TRIM, CB());
  plaque(out, cx, ym, cz, hw, hh, heading, 0.07, GLASS, GL());
  plaque(out, cx, ym, cz, 0.03, hh, heading, 0.08, TRIM, CB());
  const double nx = jsSin(heading), nz = jsCos(heading);
  boxAlong(out, cx + nx * 0.1, y0 - 0.06, cz + nz * 0.1, hw + 0.2, 0.05, 0.1, heading, TRIM, CB());
}

// clarke-mansion.ts:60
inline void hip(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double rise, const Rgb& c, double tag) {
  const double ex = (x1 - x0) / 2, ez = (z1 - z0) / 2, cx = (x0 + x1) / 2, cz = (z0 + z1) / 2;
  const bool alongX = ex >= ez;
  const double r = std::fabs(ex - ez), s = jsMin(ex, ez);
  const V3 A = alongX ? V3{cx - r, y + rise, cz} : V3{cx, y + rise, cz - r}, B = alongX ? V3{cx + r, y + rise, cz} : V3{cx, y + rise, cz + r};
  const auto P = [&](double x, double z) -> V3 { return {x, y, z}; };
  const double n = jsHypot({rise, s});
  if (alongX) {
    out.quad({{P(x0, z0), P(x1, z0), B, A}}, {0, s / n, -rise / n}, UVQ, c, tag);
    out.quad({{P(x1, z1), P(x0, z1), A, B}}, {0, s / n, rise / n}, UVQ, c, tag);
    out.quad({{P(x1, z0), P(x1, z1), B, B}}, {rise / n, s / n, 0}, UVQ, c, tag);
    out.quad({{P(x0, z1), P(x0, z0), A, A}}, {-rise / n, s / n, 0}, UVQ, c, tag);
  } else {
    out.quad({{P(x1, z0), P(x1, z1), B, A}}, {rise / n, s / n, 0}, UVQ, c, tag);
    out.quad({{P(x0, z1), P(x0, z0), A, B}}, {-rise / n, s / n, 0}, UVQ, c, tag);
    out.quad({{P(x0, z0), P(x1, z0), A, A}}, {0, s / n, -rise / n}, UVQ, c, tag);
    out.quad({{P(x1, z1), P(x0, z1), B, B}}, {0, s / n, rise / n}, UVQ, c, tag);
  }
}

// clarke-mansion.ts:79
inline void wallsOf(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& c, double tag) {
  const Ring ring = {{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}};
  for (int i = 0; i < 4; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % 4];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}}}, {(b.z - a.z) / L, 0, -(b.x - a.x) / L}, UVQ, c, tag);
  }
}

// clarke-mansion.ts:87
inline void roundBay(MeshBuilder& out, const P2& at, double r, double yTop, double outward, double span, const std::vector<std::array<double, 2>>& storeys, int sides = 16) {
  prism(out, at.x, at.z, Y_BURIED, Y_MAIN, r, sides, BASE, ST());
  prism(out, at.x, at.z, Y_MAIN, Y_SECOND, r, sides, WALL, CB());
  prism(out, at.x, at.z, Y_SECOND, yTop, r, sides, SHINGLE, CB());
  prism(out, at.x, at.z, yTop - 0.1, yTop + 0.55, r + 0.3, sides, TRIM, CB());
  Ring ring;
  for (int k = 0; k < sides; k++) {
    const double a = ((k + 0.5) / sides) * M_PI * 2;
    ring.push_back({at.x + jsSin(a) * (r + 0.3), at.z + jsCos(a) * (r + 0.3)});
  }
  dentilCourse(out, ring, yTop - 0.4, 0.3, 0.2, TRIM, "clapboard", "dentil");
  for (const auto& y01 : storeys) for (double k = -1.5; k <= 1.5; k++) {
    const double y0 = y01[0], y1 = y01[1];
    const double a = outward + k * (span / 3);
    const double fa = jsRound((a / (M_PI * 2)) * sides - 0.5) + 0.5;
    const double h = (fa / sides) * M_PI * 2;
    sash(out, at.x + jsSin(h) * r, at.z + jsCos(h) * r, h, y0, y1, 0.42);
  }
}

// clarke-mansion.ts:104
inline void bellDome(MeshBuilder& out, const P2& at, double y, double r) {
  const LatheProfile prof = {{r, y}, {r + 0.05, y + 0.45}, {r * 0.93, y + 1.1}, {r * 0.72, y + 1.75}, {r * 0.44, y + 2.3},
    {r * 0.24, y + 2.75}, {r * 0.14, y + 3.15}, {0.02, y + 3.4}};
  column_ts::lathe(out, at.x, at.z, prof, 20, LEAD, MT());
  for (int i = 0; i < 12; i++) {
    const double a = ((double)i / 12) * M_PI * 2, sx = jsSin(a), cz = jsCos(a), px = jsCos(a), pz = -jsSin(a);
    for (size_t k = 0; k + 2 < prof.size(); k++) {
      const double r0 = prof[k].first, y0 = prof[k].second, r1 = prof[k + 1].first, y1 = prof[k + 1].second;
      const double w = 0.05;
      out.quad({{{at.x + sx * (r0 + 0.04) - px * w, y0, at.z + cz * (r0 + 0.04) - pz * w}, {at.x + sx * (r0 + 0.04) + px * w, y0, at.z + cz * (r0 + 0.04) + pz * w},
        {at.x + sx * (r1 + 0.04) + px * w, y1, at.z + cz * (r1 + 0.04) + pz * w}, {at.x + sx * (r1 + 0.04) - px * w, y1, at.z + cz * (r1 + 0.04) - pz * w}}},
        {sx, 0.5, cz}, UVQ, {0.6, 0.61, 0.58}, MT());
    }
  }
  column_ts::lathe(out, at.x, at.z, {{0.02, y + 3.35}, {0.2, y + 3.45}, {0.34, y + 3.7}, {0.2, y + 3.95}, {0.02, y + 4.05}}, 10, GOLD, 0);
  box(out, at.x, y + 4.4, at.z, 0.03, 0.4, 0.03, GOLD, 0);
}

// clarke-mansion.ts:122
inline void balustrade(MeshBuilder& out, const P2& a, const P2& b, double y, double h = 0.9) {
  const double L = jsHypot({b.x - a.x, b.z - a.z}), tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, heading = jsAtan2(tz, -tx);
  boxAlong(out, (a.x + b.x) / 2, y + h - 0.05, (a.z + b.z) / 2, L / 2 + 0.05, 0.05, 0.08, heading, TRIM, CB());
  boxAlong(out, (a.x + b.x) / 2, y + 0.06, (a.z + b.z) / 2, L / 2 + 0.05, 0.06, 0.08, heading, TRIM, CB());
  const double n = jsMax(2, jsRound(L / 0.3));
  for (int k = 0; k <= n; k++) {
    const double u = (k / n) * L;
    box(out, a.x + tx * u, y + h / 2, a.z + tz * u, 0.045, h / 2 - 0.08, 0.045, TRIM, CB());
  }
}

// clarke-mansion.ts:133
inline void urn(MeshBuilder& out, double x, double z, double y) {
  box(out, x, y + 0.22, z, 0.17, 0.22, 0.17, TRIM, 0);
  column_ts::lathe(out, x, z, {{0.12, y + 0.44}, {0.08, y + 0.5}, {0.24, y + 0.75}, {0.3, y + 0.95}, {0.22, y + 1.08}, {0.08, y + 1.14}, {0.02, y + 1.25}}, 8, TRIM, 0);
}

// clarke-mansion.ts:138
inline void clarkeMansion_250_Douglass(MeshBuilder& out, const Fit& fit) {
  const auto ground = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0; };
  const double EX = (MAIN.x1 - MAIN.x0) / 2 + OVER, EZ = (MAIN.z1 - MAIN.z0) / 2 + OVER, CX = (MAIN.x0 + MAIN.x1) / 2, CZ = (MAIN.z0 + MAIN.z1) / 2;
  const auto roofY = [&](double x, double z) -> double { return Y_EAVE + 0.25 + RISE * (1 - jsMax(std::fabs(z - CZ), std::fabs(x - CX) - (EX - EZ)) / EZ); };

  wallsOf(out, MAIN.x0, MAIN.x1, MAIN.z0, MAIN.z1, Y_BURIED, Y_MAIN + 0.02, BASE, ST());
  wallsOf(out, ANNEX.x0, ANNEX.x1, ANNEX.z0, ANNEX.z1, Y_BURIED, Y_MAIN + 0.02, BASE, ST());
  box(out, (PORCH_x0 + PORCH_x1) / 2, (Y_BURIED + Y_MAIN) / 2, (PORCH_z + MAIN.z0) / 2, (PORCH_x1 - PORCH_x0) / 2, (Y_MAIN - Y_BURIED) / 2, (MAIN.z0 - PORCH_z) / 2, BASE, ST());
  for (double x : {-5.2, -1.5, 1.5, 5.0}) {
    const double z = std::fabs(x) < 3.8 ? PORCH_z : MAIN.z0;
    plaque(out, x, 1.5, z, 0.45, 0.45, M_PI, 0.03, GLASS, GL());
    for (double dx : {-0.2, 0.0, 0.2}) box(out, x + dx, 1.5, z - 0.06, 0.02, 0.45, 0.02, IRON, MT());
  }
  boxAlong(out, (MAIN.x0 + MAIN.x1) / 2, Y_MAIN, (MAIN.z0 + MAIN.z1) / 2, (MAIN.x1 - MAIN.x0) / 2 + 0.12, 0.1, (MAIN.z1 - MAIN.z0) / 2 + 0.12, 0, TRIM, CB());

  wallsOf(out, MAIN.x0, MAIN.x1, MAIN.z0, MAIN.z1, Y_MAIN, Y_SECOND, WALL, CB());
  wallsOf(out, MAIN.x0, MAIN.x1, MAIN.z0, MAIN.z1, Y_SECOND, Y_EAVE + 0.2, SHINGLE, CB());
  boxAlong(out, (MAIN.x0 + MAIN.x1) / 2, Y_SECOND, (MAIN.z0 + MAIN.z1) / 2, (MAIN.x1 - MAIN.x0) / 2 + 0.08, 0.07, (MAIN.z1 - MAIN.z0) / 2 + 0.08, 0, TRIM, CB());
  const Ring mainRing = {{MAIN.x0, MAIN.z0}, {MAIN.x1, MAIN.z0}, {MAIN.x1, MAIN.z1}, {MAIN.x0, MAIN.z1}};
  boxAlong(out, (MAIN.x0 + MAIN.x1) / 2, Y_EAVE + 0.05, (MAIN.z0 + MAIN.z1) / 2, (MAIN.x1 - MAIN.x0) / 2 + OVER, 0.22, (MAIN.z1 - MAIN.z0) / 2 + OVER, 0, TRIM, CB());
  dentilCourse(out, mainRing, Y_EAVE - 0.45, 0.3, 0.25, TRIM, "clapboard", "dentil");
  const std::array<double, 2> S1{Y_MAIN + 0.9, Y_MAIN + 3.4}, S2{Y_SECOND + 0.7, Y_SECOND + 2.9};
  for (const auto& yy : {S1, S2}) {
    const double y0 = yy[0], y1 = yy[1];
    for (double x : {-5.0, 4.4}) sash(out, x, MAIN.z0, M_PI, y0, y1, 0.5);
    for (double z : {-0.9, 1.7}) sash(out, MAIN.x0, z, -M_PI / 2, y0, y1);
    for (double x : {4.8, 1.6, -1.6, -4.8}) sash(out, x, MAIN.z1, 0, y0, y1);
  }
  for (double x : {-1.0, 1.0}) sash(out, x, MAIN.z0, M_PI, Y_SECOND + 0.7, Y_SECOND + 2.8, 0.5);
  for (double k = -3.5; k <= 3.5; k++) {
    plaque(out, k * 0.95, Y_SECOND + 3.25, MAIN.z0, 0.22, 0.22, M_PI, 0.05, STRIPE, CB());
    plaque(out, k * 0.95, Y_SECOND + 3.25, MAIN.z0, 0.12, 0.12, M_PI, 0.06, TRIM, CB());
  }
  for (double x : {-3.0, 3.0}) for (double dy : {0.6, 2.0}) plaque(out, x, Y_SECOND + dy + 0.6, MAIN.z0, 0.16, 0.5, M_PI, 0.05, STRIPE, CB());

  const double Y_PORCH = Y_MAIN + 0.35;
  box(out, 0, (Y_MAIN + Y_PORCH) / 2, (PORCH_z + MAIN.z0) / 2, (PORCH_x1 - PORCH_x0) / 2 + 0.3, (Y_PORCH - Y_MAIN) / 2, (MAIN.z0 - PORCH_z) / 2 + 0.3, TRIM, CB());
  {
    ColonnadeOpts co; co.radius = 0.3; co.out = 0; co.colour = TRIM; co.material = "clapboard"; co.entablature = 0.8; co.order = ColumnOrder::corinthian; co.flutes = true; co.frieze = "modillion";
    colonnade(out, P2{PORCH_x0, PORCH_z}, P2{PORCH_x1, PORCH_z}, Y_PORCH, Y_SECOND - Y_PORCH - 1.0, 4, co);
  }
  for (double x : {PORCH_x0, PORCH_x1}) box(out, x, (Y_PORCH + Y_SECOND) / 2, (PORCH_z + MAIN.z0) / 2, 0.08, (Y_SECOND - Y_PORCH) / 2, (MAIN.z0 - PORCH_z) / 2, TRIM, CB());
  box(out, 0, Y_SECOND + 0.1, (PORCH_z + MAIN.z0) / 2 - 0.25, (PORCH_x1 - PORCH_x0) / 2 + 0.45, 0.22, (MAIN.z0 - PORCH_z) / 2 + 0.5, TRIM, CB());
  for (double k = -3; k <= 3; k++) box(out, k * 1.1, Y_SECOND - 0.55, PORCH_z - 0.45, 0.14, 0.3, 0.3, TRIM, CB());
  const double colX[4] = {-2.85, -0.95, 0.95, 2.85};
  balustrade(out, {PORCH_x0 + 0.1, PORCH_z}, {colX[0] - 0.35, PORCH_z}, Y_PORCH);
  balustrade(out, {colX[0] + 0.35, PORCH_z}, {colX[1] - 0.35, PORCH_z}, Y_PORCH);
  balustrade(out, {colX[2] + 0.35, PORCH_z}, {colX[3] - 0.35, PORCH_z}, Y_PORCH);
  balustrade(out, {colX[3] + 0.35, PORCH_z}, {PORCH_x1 - 0.1, PORCH_z}, Y_PORCH);
  for (double x : {PORCH_x0, PORCH_x1}) balustrade(out, {x, PORCH_z + 0.1}, {x, MAIN.z0 - 0.3}, Y_PORCH);
  plaque(out, 0, Y_PORCH + 1.5, MAIN.z0, 0.9, 1.5, M_PI, 0.03, TRIM, CB());
  plaque(out, 0, Y_PORCH + 1.4, MAIN.z0, 0.7, 1.4, M_PI, 0.06, {0.12, 0.11, 0.1}, 0);
  for (double x : {-2.4, 2.4}) sash(out, x, MAIN.z0, M_PI, Y_PORCH + 0.5, Y_PORCH + 3.0, 0.5);
  const double Y_BALC = Y_SECOND + 0.32;
  balustrade(out, {PORCH_x0 + 0.1, PORCH_z - 0.1}, {PORCH_x1 - 0.1, PORCH_z - 0.1}, Y_BALC, 0.95);
  for (double x : {PORCH_x0, PORCH_x1}) balustrade(out, {x, PORCH_z - 0.1}, {x, MAIN.z0 - 0.2}, Y_BALC, 0.95);
  for (double x : {PORCH_x0, colX[1] - 0.2, colX[2] + 0.2, PORCH_x1}) urn(out, x, PORCH_z - 0.1, Y_BALC);

  const double Y_BAYTOP = Y_EAVE + 0.55;
  roundBay(out, BAY_E, BAY_R, Y_BAYTOP, M_PI * 1.2, M_PI * 0.9, {S1, S2});
  roundBay(out, BAY_W, BAY_R, Y_BAYTOP, M_PI * 0.8, M_PI * 0.9, {S1, S2});
  for (const P2& at : {BAY_E, BAY_W}) bellDome(out, at, Y_BAYTOP + 0.55, BAY_R + 0.2);

  const double Y_TOWERTOP = Y_EAVE + 0.8, Y_BELV = Y_TOWERTOP + 0.6, Y_CONE = Y_BELV + 2.2;
  roundBay(out, TOWER, TOWER_R, Y_TOWERTOP, -M_PI * 0.6, M_PI * 1.0, {S1, S2});
  prism(out, TOWER.x, TOWER.z, Y_TOWERTOP + 0.4, Y_BELV, TOWER_R - 0.2, 16, TRIM, CB());
  prism(out, TOWER.x, TOWER.z, Y_BELV, Y_CONE, TOWER_R - 0.35, 16, TRIM, CB());
  for (int k = 0; k < 16; k++) {
    const double h = ((k + 0.5) / 16) * M_PI * 2;
    plaque(out, TOWER.x + jsSin(h) * (TOWER_R - 0.35), Y_BELV + 1.15, TOWER.z + jsCos(h) * (TOWER_R - 0.35), 0.36, 0.75, h, 0.04, GLASS, GL());
  }
  prism(out, TOWER.x, TOWER.z, Y_CONE, Y_CONE + 0.5, TOWER_R + 0.1, 16, TRIM, CB());
  prism(out, TOWER.x, TOWER.z, Y_CONE + 0.5, Y_CONE + 7.0, TOWER_R + 0.25, 16, CONE, TL(), 0.04);
  column_ts::lathe(out, TOWER.x, TOWER.z, {{0.03, Y_CONE + 6.95}, {0.22, Y_CONE + 7.1}, {0.36, Y_CONE + 7.35}, {0.22, Y_CONE + 7.6}, {0.02, Y_CONE + 7.7}}, 10, GOLD, 0);
  box(out, TOWER.x, Y_CONE + 8.1, TOWER.z, 0.03, 0.45, 0.03, GOLD, 0);

  hip(out, MAIN.x0 - OVER, MAIN.x1 + OVER, MAIN.z0 - OVER, MAIN.z1 + OVER, Y_EAVE + 0.25, RISE, SLATE, TL());
  {
    const double gx = 3.9, gz = MAIN.z0 - OVER, yA = Y_EAVE + 6.1;
    const double zBack = (MAIN.z0 + MAIN.z1) / 2 - ((Y_EAVE + RISE + 0.25) - yA) / (RISE / ((MAIN.z1 - MAIN.z0) / 2 + OVER));
    out.quad({{{-gx, Y_EAVE + 0.2, MAIN.z0}, {gx, Y_EAVE + 0.2, MAIN.z0}, {0, yA - 0.35, MAIN.z0}, {0, yA - 0.35, MAIN.z0}}}, {0, 0, -1}, UVQ, SHINGLE, CB());
    for (double s : {-1.0, 1.0}) {
      out.quad({{{s * gx, Y_EAVE + 0.25, gz}, {0, yA, gz}, {0, yA, zBack}, {0, yA, zBack}}}, {s * 0.8, 0.55, 0}, UVQ, SLATE, TL());
      beam(out, {s * (gx + 0.1), Y_EAVE + 0.15, gz - 0.15}, {0, yA + 0.1, gz - 0.15}, 0.14, TRIM);
    }
    for (double x : {-0.6, 0.6}) sash(out, x, MAIN.z0, M_PI, Y_EAVE + 0.9, Y_EAVE + 2.9, 0.42);
    for (double x : {-2.4, -1.75, 1.75, 2.4}) plaque(out, x, Y_EAVE + 1.9, MAIN.z0, 0.09, 1.0, M_PI, 0.05, STRIPE, CB());
    for (double x : {-0.45, 0.45}) plaque(out, x, Y_EAVE + 3.6, MAIN.z0, 0.08, 0.4, M_PI, 0.05, STRIPE, CB());
    balustrade(out, {-1.9, gz - 0.1}, {1.9, gz - 0.1}, Y_EAVE + 0.3, 0.8);
    box(out, 0, yA + 0.55, gz + 0.3, 0.03, 0.45, 0.03, TRIM, CB());
  }
  {
    const double dx = -6.4, dz = MAIN.z0 - OVER + 0.9;
    box(out, dx, Y_EAVE + 1.35, dz + 0.6, 1.3, 1.1, 0.7, TRIM, CB());
    prism(out, dx, dz + 0.6, Y_EAVE + 2.45, Y_EAVE + 2.9, 1.35, 12, TRIM, CB(), 0.9);
    plaque(out, dx, Y_EAVE + 1.5, dz - 0.1, 0.9, 0.6, M_PI, 0.02, GLASS, GL());
  }
  for (const auto& xs : {std::array<double, 2>{MAIN.x0 - OVER + 1.2, -1}, std::array<double, 2>{MAIN.x1 + OVER - 1.2, 1}}) {
    const double x = xs[0], s = xs[1];
    const double z = 1.2;
    box(out, x, Y_EAVE + 1.3, z, 0.9, 1.05, 1.0, TRIM, CB());
    const auto P = [&](double px, double py, double pz) -> V3 { return {px, py, pz}; };
    out.quad({{P(x - 0.9 * s, Y_EAVE + 2.35, z - 1.0), P(x - 0.9 * s, Y_EAVE + 2.35, z + 1.0), P(x - 0.9 * s, Y_EAVE + 3.3, z), P(x - 0.9 * s, Y_EAVE + 3.3, z)}}, {s, 0, 0}, UVQ, TRIM, CB());
    out.quad({{P(x - 0.9 * s, Y_EAVE + 2.3, z - 1.1), P(x - 0.9 * s, Y_EAVE + 3.35, z), P(x + 1.0 * s, Y_EAVE + 3.35, z), P(x + 1.0 * s, Y_EAVE + 2.3, z - 1.1)}}, {0, 0.7, -0.7}, UVQ, SLATE, TL());
    out.quad({{P(x - 0.9 * s, Y_EAVE + 3.35, z), P(x - 0.9 * s, Y_EAVE + 2.3, z + 1.1), P(x + 1.0 * s, Y_EAVE + 2.3, z + 1.1), P(x + 1.0 * s, Y_EAVE + 3.35, z)}}, {0, 0.7, 0.7}, UVQ, SLATE, TL());
    plaque(out, x - 0.92 * s, Y_EAVE + 1.4, z, 0.55, 0.65, s > 0 ? M_PI / 2 : -M_PI / 2, 0.02, GLASS, GL());
  }
  for (double x : {2.3, 3.5}) out.quad({{{x - 0.45, roofY(x, -3.9) + 0.03, -3.9}, {x + 0.45, roofY(x, -3.9) + 0.03, -3.9}, {x + 0.45, roofY(x, -2.2) + 0.03, -2.2}, {x - 0.45, roofY(x, -2.2) + 0.03, -2.2}}}, {0, 0.7, -0.7}, UVQ, GLASS, GL());
  {
    const double cx = 0.3, cz = 0.9, yc = roofY(cx + 1.1, cz + 1.1) - 0.6;
    box(out, cx, yc + 0.6, cz, 1.15, 0.6, 1.15, TRIM, CB());
    lmt1::SpireOpts so; so.colour = TRIM; so.spireColour = SLATE; so.material = "clapboard"; so.spireMaterial = "tile"; so.sides = 4; so.belfry = false;
    lmt1::spireOn(out, P2{cx, cz}, yc + 1.2, 1.1, 2.2, 1.6, so);
    for (int k = 0; k < 4; k++) {
      const double h = ((double)k / 4) * M_PI * 2;
      for (double dy : {0.5, 0.95, 1.4, 1.85}) plaque(out, cx + jsSin(h) * 0.78, yc + 1.2 + dy, cz + jsCos(h) * 0.78, 0.42, 0.14, h, 0.04, STRIPE, CB());
    }
    box(out, cx, yc + 5.3, cz, 0.03, 0.4, 0.03, TRIM, CB());
  }
  {
    const double cx = 4.6, cz = 0.6;
    const double ry = roofY(cx + 0.55, cz);
    box(out, cx, ry - 2.0 + 2.7, cz, 0.55, 2.7, 0.75, BRICK, BK());
    box(out, cx, ry + 3.45, cz, 0.65, 0.08, 0.85, TRIM, CB());
    for (double dz : {-0.5, -0.17, 0.17, 0.5}) prism(out, cx, cz + dz, ry + 3.5, ry + 4.1, 0.13, 8, {0.3, 0.3, 0.32}, MT());
  }
  box(out, -4.0, roofY(-4.0, 5.3) + 0.3, 5.0, 0.3, 1.2, 0.3, TRIM, CB());

  const double Y_ANNEX = Y_SECOND + 2.4;
  wallsOf(out, ANNEX.x0, ANNEX.x1, ANNEX.z0, ANNEX.z1, Y_MAIN, Y_SECOND, WALL, CB());
  wallsOf(out, ANNEX.x0, ANNEX.x1, ANNEX.z0, ANNEX.z1, Y_SECOND, Y_ANNEX, SHINGLE, CB());
  boxAlong(out, (ANNEX.x0 + ANNEX.x1) / 2, Y_ANNEX, (ANNEX.z0 + ANNEX.z1) / 2, (ANNEX.x1 - ANNEX.x0) / 2 + 0.35, 0.16, (ANNEX.z1 - ANNEX.z0) / 2 + 0.35, 0, TRIM, CB());
  hip(out, ANNEX.x0 - 0.35, ANNEX.x1 + 0.35, ANNEX.z0 - 0.35, ANNEX.z1 + 0.35, Y_ANNEX + 0.16, 1.9, SLATE, TL());
  for (const auto& yy : {std::array<double, 2>{Y_MAIN + 0.9, Y_MAIN + 2.9}, std::array<double, 2>{Y_SECOND + 0.6, Y_SECOND + 2.0}}) {
    const double y0 = yy[0], y1 = yy[1];
    sash(out, 8.9, ANNEX.z0, M_PI, y0, y1, 0.45);
    for (double z : {1.6, 4.4, 6.6}) sash(out, ANNEX.x1, z, M_PI / 2, y0, y1, 0.42);
  }

  {
    const double zw = MAIN.z0 - 4.0, top = jsMax(ground(0, MAIN.z0 - 0.5), ground(0, zw)) + 0.5;
    const double xs[7] = {-11.8, -8, -4, 0, 4, 8, 11.2};
    for (int i = 0; i < 6; i++) {
      const double x0 = xs[i], x1 = xs[i + 1], foot = jsMin(ground(x0, zw), ground(x1, zw)) - 0.6;
      box(out, (x0 + x1) / 2, (foot + top) / 2, zw, (x1 - x0) / 2, (top - foot) / 2, 0.3, BASE, ST());
    }
    emb_ts::railingPosts(out, {{xs[0], zw}, {xs[6], zw}}, top, 1.1, IRON, 1.2);
    for (double x : {-11.6, -10.4}) box(out, x, top + 0.75, zw, 0.25, 0.75, 0.3, TRIM, 0);
    const double steps = 12, zs = MAIN.z0 - 1.5, xFoot = -9.6, xHead = -4.4;
    for (int k = 0; k < steps; k++) {
      const double t = (k + 0.5) / steps, y = top + ((k + 1) / steps) * (Y_PORCH - top), x = xFoot + t * (xHead - xFoot);
      const double foot = ground(x, zs) - 0.6;
      box(out, x, (foot + y) / 2, zs, (xHead - xFoot) / steps / 2 + 0.01, (y - foot) / 2, 0.75, {0.66, 0.66, 0.64}, ST());
    }
    box(out, (xHead + PORCH_x0) / 2, (ground(-4, zs) - 0.6 + Y_PORCH) / 2, zs, (PORCH_x0 - xHead) / 2 + 0.3, (Y_PORCH - ground(-4, zs) + 0.6) / 2, 0.75, {0.66, 0.66, 0.64}, ST());
    emb_ts::railingPosts(out, {{xFoot, zs - 0.75}, {PORCH_x0 + 0.3, zs - 0.75}}, Y_PORCH, 1.0, IRON, 1.0);
  }
}

}  // namespace clarke_ts

inline bool hasClarke(const std::string& k) { return k == "clarkeMansion_250_Douglass"; }
inline bool buildClarke(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "clarkeMansion_250_Douglass") clarke_ts::clarkeMansion_250_Douglass(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
