// lmT16: sf/de-young-garden.ts (threeGems, pomodoroSphere). Line-by-line; `// de-young-garden.ts:N` tags. Names live in geo::lmt16::gems_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt16 {
namespace gems_ts {

inline const Rgb GRASS{0.32, 0.45, 0.20};  // de-young-garden.ts:10
inline const Rgb CONCRETE{0.70, 0.69, 0.66};
inline const Rgb INTERIOR{0.50, 0.47, 0.43};
inline const Rgb FLOOR_C{0.34, 0.33, 0.32};
inline const Rgb BENCH{0.52, 0.50, 0.47};
inline constexpr double RI = 3.6, SPRING = 0.5, OCULUS = 0.75, RO = 5.8, TOP = 4.9, TW = 0.8, TH = 2.3, WALL = 0.5, PORTAL = 7.2, BEARING = 112;
inline constexpr int N = 28;

// de-young-garden.ts:30
inline double mound(double r) { return TOP * std::pow(jsMax(0, 1 - std::pow(r / RO, 2)), 0.7); }

// de-young-garden.ts:32
inline void threeGems(MeshBuilder& out, const Fit& fit) {
  const double g = fit.groundAt ? fit.groundAt(0, 0) : 0.5;
  const double concrete = surfaceTag("concrete"), plaster = surfaceTag("stucco");
  const double b0 = (BEARING * M_PI) / 180;
  const auto az = [&](double i) -> double { return b0 + (i * 2 * M_PI) / N; };
  const auto door = [&](int i) -> bool { return i == 0 || i == N - 1; };
  const auto at = [&](double a, double r, double y) -> V3 { return {jsSin(a) * r, g + y, jsCos(a) * r}; };
  const auto inside = [&](const std::array<V3, 4>& p, const V3& n, const Rgb& c, double tag) {
    out.quad(p, n, UVQ, c, tag);
    const V3 l{0, 1, 0};
    for (size_t v = out.normals.size() - 12; v < out.normals.size(); v += 3) { out.normals[v] = l[0]; out.normals[v + 1] = l[1]; out.normals[v + 2] = l[2]; }
  };

  std::vector<double> EL;
  for (double d : {0.0, 15.0, 30.0, 45.0, 58.0, 68.0, 78.0}) EL.push_back((d * M_PI) / 180);
  EL[EL.size() - 1] = jsAcos(OCULUS / RI);
  for (int i = 0; i < N; i++) {
    const double a0 = az(i), a1 = az(i + 1), am = (a0 + a1) / 2;
    if (!door(i)) {
      inside({{at(a0, RI, 0), at(a1, RI, 0), at(a1, RI, SPRING), at(a0, RI, SPRING)}}, {-jsSin(am), 0, -jsCos(am)}, INTERIOR, plaster);
      inside({{at(a0, RI - 0.01, SPRING - 0.08), at(a1, RI - 0.01, SPRING - 0.08), at(a1, RI - 0.01, SPRING), at(a0, RI - 0.01, SPRING)}}, {-jsSin(am), 0, -jsCos(am)}, {0.95, 0.85, 0.70}, EMIT);
      const double rb = RI - 0.45;
      out.quad({{at(a0, rb, 0.45), at(a1, rb, 0.45), at(a1, RI, 0.45), at(a0, RI, 0.45)}}, {0, 1, 0}, UVQ, BENCH, concrete);
      out.quad({{at(a0, rb, 0), at(a1, rb, 0), at(a1, rb, 0.45), at(a0, rb, 0.45)}}, {-jsSin(am), 0, -jsCos(am)}, UVQ, BENCH, concrete);
    }
    for (size_t k = 0; k + 1 < EL.size(); k++) {
      if (door(i) && EL[k + 1] <= (30 * M_PI) / 180 + 1e-6) continue;
      const auto P = [&](double a, double e) -> V3 { return at(a, RI * jsCos(e), SPRING + RI * jsSin(e)); };
      const double em = (EL[k] + EL[k + 1]) / 2;
      inside({{P(a0, EL[k]), P(a1, EL[k]), P(a1, EL[k + 1]), P(a0, EL[k + 1])}}, {-jsSin(am) * jsCos(em), -jsSin(em), -jsCos(am) * jsCos(em)}, INTERIOR, plaster);
    }
    const double yi = SPRING + RI * jsSin(EL[EL.size() - 1]), yo = mound(OCULUS);
    inside({{at(a0, OCULUS, yi), at(a1, OCULUS, yi), at(a1, OCULUS, yo), at(a0, OCULUS, yo)}}, {-jsSin(am), 0, -jsCos(am)}, INTERIOR, plaster);
    out.quad({{at(a0, RI, 0.02), at(a1, RI, 0.02), at(am, 0, 0.02), at(am, 0, 0.02)}}, {0, 1, 0}, UVQ, FLOOR_C, concrete);
  }

  const std::vector<double> RS = {OCULUS, 1.7, 2.5, 3.2, 3.9, 4.5, 5.0, 5.4, RO};
  for (int i = 0; i < N; i++) {
    const double a0 = az(i), a1 = az(i + 1), am = (a0 + a1) / 2;
    for (size_t k = 0; k + 1 < RS.size(); k++) {
      const double r0 = RS[k], r1 = RS[k + 1], y0 = mound(r0), y1 = mound(r1);
      if (door(i) && y1 < TH + WALL + 0.1) continue;
      const double slope = (y0 - y1) / (r1 - r0);
      const double len = jsHypot({1, slope});
      const V3 n{jsSin(am) * slope / len, 1 / len, jsCos(am) * slope / len};
      out.quad({{at(a0, r0, y0), at(a1, r0, y0), at(a1, r1, y1), at(a0, r1, y1)}}, n, UVQ, k == 0 ? CONCRETE : GRASS, k == 0 ? concrete : surfaceTag("foliage"));
    }
  }

  const double dx = jsSin(b0), dz = jsCos(b0), sx = dz, sz = -dx;
  const auto T = [&](double along, double side, double y) -> V3 { return {dx * along + sx * side, g + y, dz * along + sz * side}; };
  const double r0 = RI * jsCos(M_PI / 6) - 0.05;
  const auto inQ = [&](const V3& a, const V3& b, const V3& c, const V3& d, const V3& n, const Rgb& col) { out.quad({{a, b, c, d}}, n, UVQ, col, concrete); };
  inQ(T(r0, -TW, 0), T(PORTAL, -TW, 0), T(PORTAL, -TW, TH), T(r0, -TW, TH), {sx, 0, sz}, INTERIOR);
  inQ(T(PORTAL, TW, 0), T(r0, TW, 0), T(r0, TW, TH), T(PORTAL, TW, TH), {-sx, 0, -sz}, INTERIOR);
  inQ(T(r0, -TW, TH), T(PORTAL, -TW, TH), T(PORTAL, TW, TH), T(r0, TW, TH), {0, -1, 0}, INTERIOR);
  inQ(T(r0, -TW, 0.02), T(PORTAL, -TW, 0.02), T(PORTAL, TW, 0.02), T(r0, TW, 0.02), {0, 1, 0}, FLOOR_C);
  const double W = TW + WALL, Y = TH + WALL, from = 3.6;
  inQ(T(from, -W, 0), T(PORTAL, -W, 0), T(PORTAL, -W, Y), T(from, -W, Y), {-sx, 0, -sz}, CONCRETE);
  inQ(T(PORTAL, W, 0), T(from, W, 0), T(from, W, Y), T(PORTAL, W, Y), {sx, 0, sz}, CONCRETE);
  out.quad({{T(from, -W, Y), T(PORTAL, -W, Y), T(PORTAL, W, Y), T(from, W, Y)}}, {0, 1, 0}, UVQ, GRASS, surfaceTag("foliage"));
  const V3 f{dx, 0, dz};
  double rhv = 0;
  for (double r : RS) if (mound(r) < TH + WALL + 0.1) { rhv = r; break; }
  const double rh = rhv - 0.6;
  inQ(T(rh, -W, Y), T(rh, W, Y), T(rh, W, mound(rh) + 0.1), T(rh, -W, mound(rh) + 0.1), f, GRASS);
  inQ(T(PORTAL, -W, 0), T(PORTAL, -TW, 0), T(PORTAL, -TW, Y), T(PORTAL, -W, Y), f, CONCRETE);
  inQ(T(PORTAL, TW, 0), T(PORTAL, W, 0), T(PORTAL, W, Y), T(PORTAL, TW, Y), f, CONCRETE);
  inQ(T(PORTAL, -TW, TH), T(PORTAL, TW, TH), T(PORTAL, TW, Y), T(PORTAL, -TW, Y), f, CONCRETE);
}

inline constexpr double RIFT = 150, R = 0.62;  // de-young-garden.ts:105
inline const Rgb BRONZE{0.66, 0.45, 0.24};
inline const Rgb DARK{0.20, 0.15, 0.10};
inline const Rgb STONE{0.48, 0.49, 0.50};

// de-young-garden.ts:185
inline double dot(const V3& a, const V3& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline V3 cross(const V3& a, const V3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
inline V3 normv(const V3& a) { const double l = jsOr1(jsHypot({a[0], a[1], a[2]})); return {a[0] / l, a[1] / l, a[2] / l}; }

// de-young-garden.ts:112
inline void pomodoroSphere(MeshBuilder& out, const Fit& fit) {
  const double g = fit.groundAt ? fit.groundAt(0, 0) : 0.5;
  box(out, 0, g + 0.04, 0, 1.15, 0.06, 1.15, {0.62, 0.60, 0.56}, surfaceTag("concrete"));
  box(out, 0, g + 0.1 + 0.55, 0, 0.72, 0.55, 0.72, STONE, FIXED);
  const double cy = g + 1.2 + R - 0.06;
  const double b = (RIFT * M_PI) / 180;
  const V3 ax = normv({jsSin(b), 0.25, jsCos(b)});
  const V3 ux = normv(cross(ax, {0, 1, 0})), vx = cross(ux, ax);
  const auto reach = [&](const V3& d) -> double {
    const double psi = jsAtan2(dot(d, vx), dot(d, ux));
    return 0.72 + 0.16 * jsCos(2 * psi) + 0.07 * jsSin(5 * psi + 1.3) + 0.05 * jsSin(11 * psi + 0.4);
  };
  const auto torn = [&](const V3& d) -> bool { return jsAcos(jsMax(-1, jsMin(1, dot(d, ax)))) < reach(d); };
  const double LAT = 18, LON = 32;
  const auto dir = [&](double i, double j) -> V3 {
    const double th = (i / LAT) * M_PI, ph = (j / LON) * M_PI * 2;
    return {jsSin(th) * jsSin(ph), jsCos(th), jsSin(th) * jsCos(ph)};
  };
  const auto pt = [&](const V3& d, double r) -> V3 { return {d[0] * r, cy + d[1] * r, d[2] * r}; };
  const double metal = surfaceTag("metal");
  const auto smooth = [&](const std::array<V3, 4>& c) {
    const size_t v0 = out.normals.size() - 12;
    for (size_t k = 0; k < 4; k++) { out.normals[v0 + k * 3] = c[k][0]; out.normals[v0 + k * 3 + 1] = c[k][1]; out.normals[v0 + k * 3 + 2] = c[k][2]; }
  };
  double seed = 7;
  const auto rnd = [&]() -> double { seed = std::fmod(seed * 16807, 2147483647); return seed / 2147483647; };
  const auto mapPt = [&](const std::array<V3, 4>& c, double r) -> std::array<V3, 4> { return {{pt(c[0], r), pt(c[1], r), pt(c[2], r), pt(c[3], r)}}; };
  for (int i = 0; i < LAT; i++) {
    for (int j = 0; j < LON; j++) {
      const std::array<V3, 4> c = {{dir(i, j), dir(i, j + 1), dir(i + 1, j + 1), dir(i + 1, j)}};
      const V3 m = normv({c[0][0] + c[2][0], c[0][1] + c[2][1], c[0][2] + c[2][2]});
      if (!torn(m)) {
        out.quad(mapPt(c, R), m, UVQ, BRONZE, metal);
        smooth(c);
        out.quad(mapPt(c, R * 0.74), m, UVQ, DARK, FIXED);
        out.quad(mapPt(c, R * 0.985), {-m[0], -m[1], -m[2]}, UVQ, DARK, FIXED);
        continue;
      }
      const double ri = R * 0.74;
      out.quad(mapPt(c, ri), m, UVQ, DARK, metal);
      smooth(c);
      const std::array<V3, 4> es = {{dir(i, j - 1), dir(i, j + 2), dir(jsMax(0, i - 1), j), dir(jsMin(LAT, i + 2), j)}};
      bool edge = false;
      for (const V3& d : es) if (!torn(d)) { edge = true; break; }
      const int teeth = edge ? 2 : 1;
      for (int t = 0; t < teeth; t++) {
        const double r0 = rnd(), r1 = rnd(), r2 = rnd();
        const V3 d = normv({m[0] + (r0 - 0.5) * 0.12, m[1] + (r1 - 0.5) * 0.12, m[2] + (r2 - 0.5) * 0.12});
        const double len = edge ? R * (0.18 + 0.06 * rnd()) : R * (0.05 + 0.1 * rnd());
        strut(out, pt(d, ri), pt(d, ri + len), 0.028, 0.04, edge ? BRONZE : DARK, metal);
      }
    }
  }
}

}  // namespace gems_ts

inline bool hasGems(const std::string& k) { return k == "threeGems" || k == "pomodoroSphere"; }
inline bool buildGems(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "threeGems") gems_ts::threeGems(out, fit);
  else if (k == "pomodoroSphere") gems_ts::pomodoroSphere(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
