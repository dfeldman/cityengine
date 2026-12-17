// lmT5b batch 6: sf/kezar.ts (kezarNorthStand, kezarSouthStand = kezarStands, kezarField), sf/lone-mountain.ts (loneMountainMain, loneMountainGate).
// `// file.ts:N`. out.grounds.push is the documented no-op.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "sf_lmt1.hpp"
#include "sf_recipes.hpp"

namespace geo {
namespace sf_lmt5_b6_ts {

// ---- kezar.ts
namespace kz {
constexpr Rgb CONCRETE{0.7, 0.68, 0.64};  // kezar.ts:14
constexpr Rgb SEAT{0.58, 0.29, 0.11};
constexpr Rgb RAIL{0.25, 0.27, 0.28};
}  // namespace kz

// kezar.ts:19
inline void kezarStands(MeshBuilder& out, const Fit& fit) {
  using namespace kz;
  const double hx = fit.hx, hz = jsMax(5, fit.hz);
  const double conc = surfaceTag("concrete");
  const int ROWS = 18;
  const double front = 1.2, top = 8;
  const double z0 = hz - 0.6, z1 = -hz + 0.6;
  const double d = (z0 - z1) / ROWS;
  box(out, 0, front / 2, hz - 0.3, hx, front / 2, 0.3, CONCRETE, conc);
  for (int k = 0; k < ROWS; k++) {
    const double y = front + ((top - front) * (k + 1)) / ROWS;
    const double zf = z0 - k * d;
    box(out, 0, y / 2, (zf + z1) / 2 - 0.3, hx - 0.01 * k, y / 2, (zf - z1) / 2 + 0.3, CONCRETE, conc);
    const double SEC = 12, aisle = 1.4;
    const double n = jsMax(1, std::floor((2 * hx) / SEC + 0.5));
    const double w = (2 * hx) / n;
    for (int s = 0; s < n; s++) {
      const double cx = -hx + (s + 0.5) * w;
      box(out, cx, y + 0.22, zf - d * 0.35, (w - aisle) / 2, 0.2, d * 0.22, SEAT, 0);
    }
  }
  box(out, 0, top + 0.5, z1 - 0.3, hx, 0.5, 0.3, CONCRETE, conc);
  strut(out, {-hx, top + 1.1, z1 - 0.3}, {hx, top + 1.1, z1 - 0.3}, 0.04, 0.04, RAIL);
  strut(out, {-hx, front + 0.9, hz - 0.3}, {hx, front + 0.9, hz - 0.3}, 0.04, 0.04, RAIL);
  for (double x = -hx; x <= hx + 0.01; x += 6) strut(out, {x, front, hz - 0.3}, {x, front + 0.9, hz - 0.3}, 0.03, 0.03, RAIL);
}

// kezar.ts:50
inline void kezarField(MeshBuilder& out, const Fit&) {
  const double S = 42.2, R0 = 36.5, LW = 1.22;
  const int LANES = 8;
  const double R1 = R0 + LANES * LW;
  auto oval = [&](double r, int n = 24) -> std::vector<P2> {
    std::vector<P2> pts;
    for (int i = 0; i <= n; i++) { const double a = -M_PI / 2 + ((double)i / n) * M_PI; pts.push_back({S + jsCos(a) * r, jsSin(a) * r}); }
    for (int i = 0; i <= n; i++) { const double a = M_PI / 2 + ((double)i / n) * M_PI; pts.push_back({-S + jsCos(a) * r, jsSin(a) * r}); }
    pts.push_back(pts[0]);
    return pts;
  };
  { std::vector<P2> g = oval(R1 + 0.8); g.pop_back(); out.grounds.push_back(g); }  // kezar.ts:60
  const Rgb RED{0.38, 0.14, 0.12}, GRASS{0.21, 0.3, 0.18}, LINE{0.94, 0.94, 0.92};
  const V3 up = {0, 1, 0};
  auto band = [&](double ri, double ro, double y, const Rgb& c) {
    const auto a = oval(ri), b = oval(ro);
    for (size_t i = 0; i + 1 < a.size(); i++) out.quad({{V3{a[i].x, y, a[i].z}, V3{b[i].x, y, b[i].z}, V3{b[i + 1].x, y, b[i + 1].z}, V3{a[i + 1].x, y, a[i + 1].z}}}, up, UVQ, c, 0);
  };
  band(R0, R1, 0.06, RED);
  for (int k = 1; k < LANES; k++) band(R0 + k * LW - 0.04, R0 + k * LW + 0.04, 0.13, LINE);
  const auto inner = oval(R0);
  for (size_t i = 0; i + 1 < inner.size(); i++) out.quad({{V3{0, 0.1, 0}, V3{inner[i].x, 0.1, inner[i].z}, V3{inner[i + 1].x, 0.1, inner[i + 1].z}, V3{0, 0.1, 0}}}, up, UVQ, GRASS, 0);
  const double L = 52, W = 33, t = 0.06, y = 0.14;
  double lift = 0;
  auto line = [&](double x0, double z0, double x1, double z1) {
    lift += 0.025;
    box(out, (x0 + x1) / 2, y + lift, (z0 + z1) / 2, jsMax(t, std::fabs(x1 - x0) / 2), 0.01, jsMax(t, std::fabs(z1 - z0) / 2), LINE, 0);
  };
  line(-L, -W, L, -W); line(-L, W, L, W); line(-L, -W, -L, W); line(L, -W, L, W); line(0, -W, 0, W);
  for (const double s : {-1.0, 1.0}) {
    line(s * L, -20, s * (L - 16.5), -20); line(s * L, 20, s * (L - 16.5), 20); line(s * (L - 16.5), -20, s * (L - 16.5), 20);
    for (const double g : {-3.66, 3.66}) strut(out, {s * L, 0, g}, {s * L, 2.44, g}, 0.12, 0.12, LINE);
    strut(out, {s * L, 2.44, -3.66}, {s * L, 2.44, 3.66}, 0.12, 0.12, LINE);
  }
  for (int i = 0; i < 32; i++) {
    const double a0 = ((double)i / 32) * M_PI * 2, a1 = ((double)(i + 1) / 32) * M_PI * 2, yc = y + 0.01;
    auto p = [&](double a, double r) -> V3 { return {jsCos(a) * r, yc, jsSin(a) * r}; };
    out.quad({{p(a0, 9.1), p(a0, 9.2), p(a1, 9.2), p(a1, 9.1)}}, up, UVQ, LINE, 0);
  }
}

// ---- lone-mountain.ts
namespace lm {
constexpr Rgb CREAM{0.9, 0.84, 0.7};  // lone-mountain.ts:17
constexpr Rgb TRIM{0.84, 0.74, 0.6};
constexpr Rgb TILE{0.5, 0.24, 0.16};
constexpr Rgb COPPER{0.36, 0.56, 0.48};
constexpr Rgb DARK{0.2, 0.22, 0.24};

// lone-mountain.ts:28
inline void pyramid(MeshBuilder& out, double cx, double cz, double h, double y0, double y1, const Rgb& c, double tag) {
  const double k[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  const std::array<V2, 4> UVT = {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}};
  for (int i = 0; i < 4; i++) {
    const double ax = k[i][0], az = k[i][1], bx = k[(i + 1) % 4][0], bz = k[(i + 1) % 4][1];
    const double mx = (ax + bx) / 2, mz = (az + bz) / 2;
    const double ny = h / jsMax(0.1, y1 - y0), L = jsHypot({mx, ny, mz});
    const V3 n = {mx / L, ny / L, mz / L};
    out.quad({{V3{cx + ax * h, y0, cz + az * h}, V3{cx + bx * h, y0, cz + bz * h}, V3{cx, y1, cz}, V3{cx, y1, cz}}}, n, UVT, c, tag);
  }
}
}  // namespace lm

// lone-mountain.ts:38
inline void loneMountainMain(MeshBuilder& out, const Fit& fit) {
  using namespace lm;
  {
    sf_recipes::RecipeOverrides o;
    o.height = 15; o.wall = CREAM; o.glass = Rgb{0.24, 0.27, 0.28}; o.base = 0.0; o.baseWall = CREAM;
    Crown c = lmt1::mkCrown("hip", 3.5, TILE, "tile"); c.inset = 0.6;
    o.crown = c;
    sf_recipes::fromRecipe("edwardian-terracotta", o)(out, fit);
  }
  const Ring ring = towerRing(fit);
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const P2& p : ring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
  const double tx = (x0 + x1) / 2 - 30.5, tz = (z0 + z1) / 2 - 35.5;
  const double st = surfaceTag("stucco");
  const double W = 5.5, top = 30;
  box(out, tx, top / 2, tz, W, top / 2, W, CREAM, st);
  for (const double sx : {-1.0, 1.0}) for (const double sz : {-1.0, 1.0}) {  // :55
    const double bx = tx + sx * (W - 0.3), bz = tz + sz * (W - 0.3);
    box(out, bx, 11, bz, 1.2, 11, 1.2, TRIM, st);
    box(out, bx, 26, bz, 0.95, 4, 0.95, TRIM, st);
    box(out, bx, 33, bz, 0.7, 3, 0.7, TRIM, st);
    const double dd[5][2] = {{0, 0}, {0.45, 0.45}, {-0.45, 0.45}, {0.45, -0.45}, {-0.45, -0.45}};
    for (const auto& q : dd) {
      const double dx = q[0], dz = q[1];
      pyramid(out, bx + dx, bz + dz, dx == 0 ? 0.42 : 0.22, 36, dx == 0 ? 39.5 : 37.6, TRIM, st);
    }
  }
  box(out, tx, top + 3, tz, W - 0.4, 3, W - 0.4, CREAM, st);  // :65
  for (const double s : {-1.0, 1.0}) {
    for (int k = -2; k <= 2; k++) {
      const double u = (k / 2.5) * (W - 1.2);
      pyramid(out, tx + u, tz + s * (W - 0.4), 0.2, 36, 37.4, TRIM, st);
      pyramid(out, tx + s * (W - 0.4), tz + u, 0.2, 36, 37.4, TRIM, st);
    }
  }
  pyramid(out, tx, tz, W - 0.6, 36, 41, TILE, surfaceTag("tile"));
  const double cs[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (const auto& q : cs) strut(out, {tx + q[0] * (W - 0.6), 36.05, tz + q[1] * (W - 0.6)}, {tx, 41.05, tz}, 0.18, 0.18, COPPER);
  strut(out, {tx, 41, tz}, {tx, 44.5, tz}, 0.16, 0.16, COPPER);
  strut(out, {tx - 0.8, 43.6, tz}, {tx + 0.8, 43.6, tz}, 0.14, 0.14, COPPER);
  const double faces[4][2] = {{0, -1}, {0, 1}, {1, 0}, {-1, 0}};
  for (const auto& q : faces) {  // :80
    const double nx = q[0], nz = q[1];
    const double fx = tx + nx * (W + 0.02), fz = tz + nz * (W + 0.02);
    const double ux = -nz, uz = nx;
    for (const double s : {-0.85, 0.85}) {
      const double cx = fx + ux * s, cz = fz + uz * s;
      box(out, cx, 24, cz, std::fabs(ux) * 0.65 + 0.03, 4.2, std::fabs(uz) * 0.65 + 0.03, DARK, surfaceTag("glass"));
      pyramid(out, cx, cz, 0.62, 28.2, 29.6, DARK, surfaceTag("glass"));
    }
    box(out, fx + nx * 0.08, 30.1, fz + nz * 0.08, std::fabs(ux) * 2.2 + 0.08, 0.2, std::fabs(uz) * 2.2 + 0.08, TRIM, st);
    box(out, fx, 13, fz, std::fabs(ux) * 0.9 + 0.03, 3.5, std::fabs(uz) * 0.9 + 0.03, DARK, surfaceTag("glass"));
    if (nz == -1) box(out, fx, 2.6, fz, 1.6, 2.6, 0.06, Rgb{0.3, 0.2, 0.14}, 0);
  }
}

// lone-mountain.ts:96
inline void loneMountainGate(MeshBuilder& out, const Fit&) {
  using namespace lm;
  const double st = surfaceTag("stucco");
  const double R = 1.6, spring = 4, D = 0.75;
  for (const double s : {-1.0, 1.0}) {
    box(out, s * (R + 0.8), 2.4, 0, 0.8, 2.4, D, CREAM, st);
    for (const double k : {0.25, 1.35}) box(out, s * (R + k), 2.6, -D - 0.1, 0.18, 2.6, 0.12, TRIM, st);
    box(out, s * (R + 0.8), 0.3, 0, 0.95, 0.3, D + 0.15, TRIM, st);
    box(out, s * (R + 0.8), 5.3, 0, 0.95, 0.12, D + 0.15, TRIM, st);
  }
  const int n = 16;
  for (int i = 0; i < n; i++) {
    const double x0 = -R + (2 * R * i) / n, x1 = -R + (2 * R * (i + 1)) / n, xm = (x0 + x1) / 2;
    const double under = spring + std::sqrt(jsMax(0, R * R - xm * xm));
    const double topY = 6.4;
    box(out, xm, (under + topY) / 2, 0, (x1 - x0) / 2 + 0.005, (topY - under) / 2, D, CREAM, st);
  }
  box(out, 0, 6.6, 0, R + 1.75, 0.2, D + 0.15, TRIM, st);
  for (int k = 0; k < 4; k++) box(out, 0, 7.0 + k * 0.45, 0, (R + 1.2) * (1 - k * 0.22), 0.23, D * 0.8, CREAM, st);
  box(out, 0, 7.6, -D * 0.8 - 0.06, 0.55, 0.65, 0.06, TRIM, st);
  box(out, 0, 9.0, 0, 0.3, 0.35, 0.3, TRIM, st);
  for (const double s : {-1.0, 1.0}) {
    const double a = R + 1.75, b = a + 6;
    box(out, s * (a + b) / 2, 0.15, 0, (b - a) / 2, 0.15, 0.25, CREAM, st);
    box(out, s * (a + b) / 2, 1.0, 0, (b - a) / 2, 0.08, 0.28, CREAM, st);
    for (double x = a + 0.3; x < b; x += 0.32) box(out, s * x, 0.6, 0, 0.07, 0.32, 0.07, CREAM, st);
    {
      const double x = b;
      box(out, s * x, 0.6, 0, 0.3, 0.6, 0.3, CREAM, st);
      box(out, s * x, 1.45, 0, 0.22, 0.25, 0.22, TRIM, st);
      box(out, s * x, 1.8, 0, 0.12, 0.12, 0.12, TRIM, st);
    }
  }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "kezarNorthStand" || k == "kezarSouthStand") kezarStands(out, f);
  else if (k == "kezarField") kezarField(out, f);
  else if (k == "loneMountainMain") loneMountainMain(out, f);
  else if (k == "loneMountainGate") loneMountainGate(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "kezarNorthStand" || k == "kezarSouthStand" || k == "kezarField" || k == "loneMountainMain" || k == "loneMountainGate"; }

}  // namespace sf_lmt5_b6_ts
}  // namespace geo
