// lmF4 (k): paris/ecole-militaire.ts (ecoleMilitairePortico) and paris/temple-front.ts assembleePortico (temple() is in paris_temple_front.hpp).
// Line-by-line; `// ecole-militaire.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "column.hpp"
#include "gothic.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "paris_temple_front.hpp"

namespace geo {
namespace lmf4 {
namespace ecolemil_ts {
constexpr double ZC = 15.65;  // :29
inline double Z(double z) { return z - ZC; }
constexpr double COL_R = 0.68;  // :33
constexpr double COL_H = 14;
constexpr double COL_X[8] = {-16.2, -11.1, -9.0, -3.6, 3.6, 9.0, 11.1, 16.2};
constexpr double COL_Z = 2.9;
constexpr double WALL_Z = 4.6;
constexpr double BASE_Y = 0.9;
constexpr double ENT_TOP = 17.4;
constexpr double PED_RISE = 4.8;
constexpr double PED_HALF = 11.8;
constexpr double ATTIC_TOP = 24.6;
constexpr double ATTIC_HALF = 10.6;
constexpr double DOME_H = 9.2;
constexpr double DOME_R0 = 10.1;
constexpr double DOME_R1 = 2.2;

// ecole-militaire.ts:50 a quadrangular dome: rounded-square rings from the base, closing to the lantern's foot
inline void quadDome(MeshBuilder& out, double cx, double cz, double y0, double h, double r0, double r1, const Rgb& slate) {
  const int rings = 8, per = 32;
  auto w = [&](double t) { return r1 + (r0 - r1) * std::pow(jsCos((t * M_PI) / 2), 1.15); };
  auto ring = [&](double t) {
    const double n = 5.2 - 2.6 * t;
    std::vector<V3> pts;
    for (int i = 0; i < per; i++) {
      const double a = ((double)i / per) * M_PI * 2;
      const double c = jsCos(a), s = jsSin(a);
      const double k = std::pow(std::pow(std::fabs(c), n) + std::pow(std::fabs(s), n), -1 / n) * w(t);
      pts.push_back({cx + c * k, y0 + h * t, cz + s * k});
    }
    return pts;
  };
  std::vector<V3> prev = ring(0);
  for (int k = 1; k <= rings; k++) {
    const double t = (double)k / rings;
    const std::vector<V3> cur = ring(t);
    const Rgb lit = shade(slate, 0.88 + 0.22 * t);
    for (int i = 0; i < per; i++) {
      const int j = (i + 1) % per;
      const double mx = (prev[i][0] + prev[j][0]) / 2 - cx, mz = (prev[i][2] + prev[j][2]) / 2 - cz;
      const double l = jsOr1(jsHypot({mx, mz}));
      out.quad({{prev[i], prev[j], cur[j], cur[i]}}, {mx / l, 0.6, mz / l}, UVQ, lit, 0);
    }
    prev = cur;
  }
}

// ecole-militaire.ts:78 a clock face on a frame: dark rim, pale dial, twelve marks, two hands
inline void clockOn(const gothic::Frame& fr, double u, double y, double r, double d) {
  const int n = 16;
  auto pts = [&](double rr, double dd) {
    std::vector<V3> v;
    for (int i = 0; i < n; i++) v.push_back(fr.P(u + jsCos(((double)i / n) * M_PI * 2) * rr, y + jsSin(((double)i / n) * M_PI * 2) * rr, dd));
    return v;
  };
  auto fan = [&](double rr, double dd, const Rgb& c) {
    const std::vector<V3> p = pts(rr, dd);
    const V3 ce = fr.P(u, y, dd);
    for (int i = 0; i < n; i += 2) fr.out->quad({{ce, p[i], p[(i + 1) % n], p[(i + 2) % n]}}, fr.n, UVQ, c, 0);
  };
  fan(r, d, hex("#7a6a40"));
  fan(r * 0.86, d + 0.04, hex("#efe8d2"));
  gothic::boxOn(fr, u - 0.07, u + 0.07, y, y + r * 0.7, d + 0.04, d + 0.1, hex("#25252a"));
  gothic::boxOn(fr, u, u + r * 0.5, y - 0.07, y + 0.07, d + 0.04, d + 0.1, hex("#25252a"));
  for (int i = 0; i < 4; i++) {
    const double a = (i * M_PI) / 2;
    gothic::boxOn(fr, u + jsCos(a) * r * 0.72 - 0.08, u + jsCos(a) * r * 0.72 + 0.08, y + jsSin(a) * r * 0.72 - 0.08, y + jsSin(a) * r * 0.72 + 0.08, d + 0.04, d + 0.09, hex("#25252a"));
  }
}

// ecole-militaire.ts:95
inline void ecoleMilitairePortico(MeshBuilder& out, const Fit&) {
  const double SMOOTH = surfaceTag("stucco");
  const Rgb stone = hex("#d3c5a3");
  const Rgb lightStone = shade(stone, 1.05);
  const Rgb deep = shade(stone, 0.78);
  const Rgb dark = hex("#2c2b2d");
  const Rgb slate = hex("#3a3f48");
  const Rgb gold = hex("#a88a3c");
  block(out, -19.5, 19.5, Z(0.8), Z(WALL_Z), -0.6, 0.35, shade(stone, 0.92));
  block(out, -19, 19, Z(1.5), Z(WALL_Z), -0.6, 0.65, shade(stone, 0.96));
  block(out, -18.4, 18.4, Z(2.1), Z(WALL_Z), -0.6, BASE_Y, stone);
  block(out, -18.2, 18.2, Z(WALL_Z), Z(WALL_Z + 2), BASE_Y - 0.2, ENT_TOP, stone);
  block(out, -ATTIC_HALF, ATTIC_HALF, Z(WALL_Z), Z(26.4), ENT_TOP - 0.5, ATTIC_TOP, stone);
  for (const double x : {-13.6, -6.3, 0.0, 6.3, 13.6}) {
    pane(out, Face::mz, Z(WALL_Z), x, BASE_Y + 0.5, x == 0 ? 3.2 : 2.0, 4.6, dark, 0.06);
    pane(out, Face::mz, Z(WALL_Z), x, 8.2, 1.9, 5.0, dark, 0.06);
    block(out, x - 1.3, x + 1.3, Z(WALL_Z - 0.25), Z(WALL_Z), 7.2, 7.5, lightStone);
  }
  block(out, -18.2, 18.2, Z(WALL_Z - 0.18), Z(WALL_Z), 6.9, 7.2, lightStone);
  for (const double x : COL_X) {
    ColumnOpts co;
    co.order = ColumnOrder::corinthian; co.tier = ColumnTier::near; co.tag = SMOOTH; co.flutes = true; co.trim = lightStone;
    classicalColumn(out, x, Z(COL_Z), BASE_Y, BASE_Y + COL_H, COL_R, stone, co);
  }
  const double ex = 18.2, z0 = Z(COL_Z - 1.0);
  const double top = BASE_Y + COL_H;
  block(out, -ex, ex, z0, Z(WALL_Z), top, top + 0.9, shade(stone, 1.02));
  block(out, -ex, ex, z0, Z(WALL_Z), top + 0.9, top + 1.7, deep);
  block(out, -ex - 0.4, ex + 0.4, z0 - 0.4, Z(WALL_Z), top + 1.7, ENT_TOP, lightStone);
  for (const double s : {-1.0, 1.0}) block(out, std::min(s * PED_HALF, s * 18.2), std::max(s * PED_HALF, s * 18.2), z0 - 0.1, Z(WALL_Z), ENT_TOP, ENT_TOP + 1.0, shade(stone, 0.98));
  {
    gothic::PedOpts po;
    po.relief = 19; po.reliefC = lightStone;
    gothic::pedimentFront(gothic::faceFrame(out, Face::mz, Z(WALL_Z)), -PED_HALF, PED_HALF, ENT_TOP, PED_RISE, WALL_Z - (COL_Z - 1.0), stone, po);
  }
  block(out, -ATTIC_HALF - 0.45, ATTIC_HALF + 0.45, Z(WALL_Z - 0.45), Z(26.4 + 0.45), ATTIC_TOP - 1.0, ATTIC_TOP, lightStone);
  const double corners[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
  for (const auto& c : corners) {
    const double sx = c[0], sz = c[1];
    block(out, sx * 9.9 - 0.45, sx * 9.9 + 0.45, Z(15.65 + sz * 10.2) - 0.45, Z(15.65 + sz * 10.2) + 0.45, ATTIC_TOP, ATTIC_TOP + 1.2, lightStone);
    gothic::statue(out, sx * 9.9, ATTIC_TOP + 1.2, Z(15.65 + sz * 10.2), 2.0, shade(stone, 1.06));
  }
  for (const double x : {-7.5, 7.5}) pane(out, Face::mz, Z(WALL_Z - 0.0), x, ENT_TOP + 1.8, 1.4, 3.4, dark, 0.06);
  quadDome(out, 0, 0, ATTIC_TOP, DOME_H, DOME_R0, DOME_R1, slate);
  const double yl = ATTIC_TOP + DOME_H;
  auto dormer = [&](Face face) {
    const double plane = face == Face::mz ? Z(ZC - 4) : face == Face::pz ? Z(ZC + 4) : face == Face::mx ? -4.0 : 4.0;
    const gothic::Frame fr = gothic::faceFrame(out, face, plane);
    gothic::boxOn(fr, -2.6, 2.6, ATTIC_TOP + 0.8, ATTIC_TOP + 5.6, 0, 4.4, lightStone);
    gothic::pedimentFront(fr, -2.9, 2.9, ATTIC_TOP + 5.6, 1.5, 4.4, lightStone, gothic::PedOpts{});
    clockOn(fr, 0, ATTIC_TOP + 3.2, 1.75, 4.45);
  };
  for (const Face f : {Face::mz, Face::pz, Face::mx, Face::px}) dormer(f);
  block(out, -1.5, 1.5, -1.5, 1.5, yl - 0.1, yl + 2.0, lightStone);
  for (const Face f : {Face::mz, Face::pz, Face::mx, Face::px}) pane(out, f, (f == Face::mz || f == Face::mx) ? -1.5 : 1.5, 0, yl + 0.3, 1.0, 1.4, dark, 0.05);
  block(out, -1.9, 1.9, -1.9, 1.9, yl + 2.0, yl + 2.3, lightStone);
  quadDome(out, 0, 0, yl + 2.3, 1.5, 1.6, 0.25, shade(slate, 0.9));
  block(out, -0.12, 0.12, -0.12, 0.12, yl + 3.8, yl + 5.4, gold);
}
}  // namespace ecolemil_ts

// temple-front.ts:137 The Palais Bourbon's portico to the Seine: twelve columns and a pediment, across the Pont de la Concorde.
inline void assembleePortico(MeshBuilder& out, const Fit& fit) { temple_front::temple(out, fit, {false, 12, 16, 5, 48.0}); }
}  // namespace lmf4
}  // namespace geo
