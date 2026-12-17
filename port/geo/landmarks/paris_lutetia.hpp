// landmarks/paris/palaces/lutetia.ts — lutetia (l'Hotel Lutetia: the round corner with its arched pediment, the long fronts, the dormers).
// Line-by-line; `// lutetia.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"
#include "paris_bon_marche.hpp"

namespace geo {
namespace lutetia_ts {

// lutetia.ts:8-19
constexpr double FIXED_ = 0;
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
inline const Rgb STONE = hex("#e4dcc8");
inline const Rgb NAVY = hex("#1f2a44");
inline const Rgb SLATE = hex("#4d5358");
constexpr double R = 18;
constexpr double HX = 48.5;
constexpr double HZ = 24.75;
// lutetia.ts:21 The way's outline, its first corner the one on the crossing, drawn sharp here and rounded below.
inline Ring OUTER() { return palaces::pts({-34.8, -24.5, 36.1, -24.6, 48.5, -16.1, 38.1, -0.2, 31.2, -4.6, 28.6, 1.6, 21.3, -1.3, 17.8, 8.9, 11.9, 6.5, 9, 14.3, 16.9, 17.3, 14.1, 24.8, -24.5, 10.6, -21.5, 3.1, -48.5, -5.7}); }

// lutetia.ts:144 A pane on the drum, centred on angle `a`.
inline void pane(MeshBuilder& out, double cx, double cz, double r, double a, double y0, double y1, double hw, const Rgb& c) {
  const double sx = jsSin(a);
  const double sz = -jsCos(a);
  auto P = [&](double u, double y, double d) -> V3 { return {cx + sx * (r + d) + jsCos(a) * u, y, cz + sz * (r + d) + jsSin(a) * u}; };
  out.quad({{P(-hw - 0.14, y0 - 0.12, 0.02), P(hw + 0.14, y0 - 0.12, 0.02), P(hw + 0.14, y1 + 0.12, 0.02), P(-hw - 0.14, y1 + 0.12, 0.02)}}, {sx, 0, sz}, UV, shade(STONE, 1.05), FIXED_);
  out.quad({{P(-hw, y0, 0.05), P(hw, y0, 0.05), P(hw, y1, 0.05), P(-hw, y1, 0.05)}}, {sx, 0, sz}, UV, c, FIXED_);
}

// lutetia.ts:151
inline void band(MeshBuilder& out, double cx, double cz, double r, double a0, double a1, double y0, double y1, const Rgb& c) {
  auto A = [&](double a, double y) -> V3 { return {cx + jsSin(a) * r, y, cz - jsCos(a) * r}; };
  const double m = (a0 + a1) / 2;
  out.quad({{A(a0, y0), A(a1, y0), A(a1, y1), A(a0, y1)}}, {jsSin(m), 0, -jsCos(m)}, UV, c, FIXED_);
}

// lutetia.ts:158
inline void flag(MeshBuilder& out, double x, double z, double y) {
  static const char* cols[3] = {"#23408e", "#f2f2f2", "#d0232b"};
  for (int i = 0; i < 3; i++) {
    const double u0 = i * 0.5;
    out.quad({{{x + u0, y, z}, {x + u0 + 0.5, y, z}, {x + u0 + 0.5, y + 1, z}, {x + u0, y + 1, z}}}, {0, 0, -1}, UV, hex(cols[i]), FIXED_);
    out.quad({{{x + u0, y, z}, {x + u0 + 0.5, y, z}, {x + u0 + 0.5, y + 1, z}, {x + u0, y + 1, z}}}, {0, 0, 1}, UV, hex(cols[i]), FIXED_);
  }
}

// lutetia.ts:95 One long front's dressing, walked from a to b.
inline void front(MeshBuilder& out, const P2& a, const P2& b, double L, const palaces::Pal& p, double eaves) {
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const double nx = tz;
  const double nz = -tx;
  auto A = [&](double u, double y, double d) -> V3 { return {a.x + tx * u + nx * d, y, a.z + tz * u + nz * d}; };
  auto Q = [&](double u0, double u1, double y0, double y1, double d, const Rgb& c) {
    out.quad({{A(u0, y0, d), A(u1, y0, d), A(u1, y1, d), A(u0, y1, d)}}, {nx, 0, nz}, UV, c, FIXED_);
  };
  // lutetia.ts:104-107 the street storey's band, the balcony lines
  Q(0, L, 4.3, 5.2, 0.14, shade(STONE, 1.03));
  Q(0, L, 21.05, 21.25, 0.3, p.dark);
  Q(0, L, 8.3, 8.4, 0.25, p.dark);
  const int bays = (int)jsRound((L - 1.2) / 3.6);
  const double step = (L - 1.2) / bays;
  // lutetia.ts:110-140
  for (int i = 0; i < bays; i++) {
    const double u = 0.6 + step * (i + 0.5);
    for (const double y : {14.65, 11.35}) Q(u + step / 2 - 0.34, u + step / 2 + 0.34, y - 1.8, y, 0.08, shade(STONE, 1.08));
    for (const double y : {12.2, 15.6}) Q(u - 0.82, u + 0.82, y + 0.45, y + 0.53, 0.2, p.dark);
    if (i % 2 == 0) {
      out.quad({{A(u - 1.3, 2.7, 0.9), A(u + 1.3, 2.7, 0.9), A(u + 1.3, 3.9, 0.05), A(u - 1.3, 3.9, 0.05)}}, {nx * 0.6, 0.8, nz * 0.6}, UV, NAVY, FIXED_);
    }
    if (i % 2 == 0) {
      const double d = -0.5;
      const double y0 = eaves + 0.05;
      Q(u - 1.5, u + 1.5, y0, y0 + 2.1, d, STONE);
      Q(u - 0.8, u + 0.8, y0 + 0.4, y0 + 2.2, d + 0.05, p.glass);
      const int m = 7;
      for (int k = 0; k < m; k++) {
        const double b0 = ((double)k / m) * M_PI;
        const double b1 = ((double)(k + 1) / m) * M_PI;
        out.quad({{A(u, y0 + 2.1, d), A(u + jsCos(b0) * 1.8, y0 + 2.1 + jsSin(b0) * 1.7, d), A(u + jsCos(b1) * 1.8, y0 + 2.1 + jsSin(b1) * 1.7, d), A(u, y0 + 2.1, d)}}, {nx, 0, nz}, UV, shade(STONE, 1.04), FIXED_);
      }
      out.quad({{A(u - 1.5, y0, d), A(u - 1.5, y0 + 2.1, d), A(u - 1.5, y0 + 2.1, d - 1.5), A(u - 1.5, y0, d - 1.5)}}, {-tx, 0, -tz}, UV, shade(STONE, 0.84), FIXED_);
      out.quad({{A(u + 1.5, y0, d), A(u + 1.5, y0 + 2.1, d), A(u + 1.5, y0 + 2.1, d - 1.5), A(u + 1.5, y0, d - 1.5)}}, {tx, 0, tz}, UV, shade(STONE, 0.84), FIXED_);
    } else {
      const double cx = a.x + tx * u - nx * 2;
      const double cz = a.z + tz * u - nz * 2;
      block(out, cx - 0.45, cx + 0.45, cz - 0.45, cz + 0.45, eaves, eaves + 4.1, shade(STONE, 0.98));
      block(out, cx - 0.6, cx + 0.6, cz - 0.6, cz + 0.6, eaves + 4.1, eaves + 4.4, shade(STONE, 1.03));
    }
  }
}

// lutetia.ts:29 draw
inline void draw(MeshBuilder& out) {
  const palaces::Pal p = palaces::palette("#e4dcc8", "#4d5358");
  const double eaves = 24.5;
  const Ring OUT = OUTER();
  const int n = (int)OUT.size();
  // lutetia.ts:33-35
  const bon_marche_ts::Rounded c = bon_marche_ts::rounded(OUT[n - 1], OUT[0], OUT[1], R);
  Ring ring;
  ring.push_back(c.q);
  for (int i = 1; i < n; i++) ring.push_back(OUT[i]);
  ring.push_back(c.p);
  palaces::ExtrudeOpts eo;
  eo.eaves = eaves;
  eo.bay = 3.6;
  eo.win = 1.55;
  eo.rise = 3.2;
  eo.inset = 1.7;
  eo.dormers = false;
  eo.storeys = {{0, 3.6, false, 0.3}, {5.4, 2.3}, {8.7, 2.3}, {12, 2.3}, {15.3, 2.2}, {18.5, 2.1}, {21.5, 1.8, false, 0.5}};
  palaces::extrude(out, std::vector<Ring>{ring}, p, eo);
  // lutetia.ts:38-47 the two street fronts' dressing
  double area = 0;
  for (size_t i = 0; i < ring.size(); i++) area = area + (ring[i].x * ring[(i + 1) % ring.size()].z - ring[(i + 1) % ring.size()].x * ring[i].z);
  const double s = area > 0 ? 1 : -1;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 15) continue;
    front(out, s > 0 ? a : b, s > 0 ? b : a, L, p, eaves);
  }
  // lutetia.ts:49-61 the round corner: its drum, windows, pediment
  const double cx = c.cx, cz = c.cz, a0 = c.a0, a1 = c.a1;
  prism(out, cx, cz, 0, eaves, R, 40, STONE, FIXED_, R, false);
  prism(out, cx, cz, eaves - 0.7, eaves + 0.05, R + 0.5, 40, shade(STONE, 1.04), FIXED_, R + 0.6);
  prism(out, cx, cz, eaves, eaves + 3.2, R + 0.1, 40, SLATE, FIXED_, R - 1.8, false);
  prism(out, cx, cz, eaves + 3.2, eaves + 3.4, R - 1.8, 40, shade(SLATE, 0.9), FIXED_, 1);
  const double mid = (a0 + a1) / 2;
  const double span = a1 - a0;
  struct YH { double y, h; };
  for (int i = 0; i < 5; i++) {
    const double a = a0 + (span * (i + 0.5)) / 5;
    for (const YH& yh : {YH{5.8, 2.5}, YH{9.1, 2.5}, YH{12.4, 2.5}, YH{15.7, 2.4}, YH{18.9, 2.3}, YH{21.8, 1.8}}) pane(out, cx, cz, R, a, yh.y, yh.y + yh.h, 0.85, p.glass);
    if (i != 2) pane(out, cx, cz, R, a, 0.6, 4.2, 1.15, NAVY);
    else pane(out, cx, cz, R, a, 0, 4.4, 1.3, hex("#2b2826"));
    for (const double y : {5.7, 9.0, 15.6}) band(out, cx, cz, R + 0.32, a - 0.055, a + 0.055, y, y + 0.08, p.dark);
  }
  // lutetia.ts:62-70 the great arched pediment in the corner's roof
  auto P = [&](double u, double y, double d) -> V3 { return {cx + jsSin(mid) * (R + d) + jsCos(mid) * u, y, cz - jsCos(mid) * (R + d) + jsSin(mid) * u}; };
  const V3 N{jsSin(mid), 0, -jsCos(mid)};
  const double y0 = eaves;
  const double hw = 5.4;
  out.quad({{P(-hw, y0, 0.1), P(hw, y0, 0.1), P(hw, y0 + 3.4, 0.1), P(-hw, y0 + 3.4, 0.1)}}, N, UV, STONE, FIXED_);
  const int m = 12;
  for (int k = 0; k < m; k++) {
    const double b0 = ((double)k / m) * M_PI;
    const double b1 = ((double)(k + 1) / m) * M_PI;
    out.quad({{P(0, y0 + 3.4, 0.1), P(jsCos(b0) * hw, y0 + 3.4 + jsSin(b0) * 4.2, 0.1), P(jsCos(b1) * hw, y0 + 3.4 + jsSin(b1) * 4.2, 0.1), P(0, y0 + 3.4, 0.1)}}, N, UV, STONE, FIXED_);
    out.quad({{P(jsCos(b0) * (hw - 0.45), y0 + 3.4 + jsSin(b0) * 3.75, 0.13), P(jsCos(b0) * hw, y0 + 3.4 + jsSin(b0) * 4.2, 0.13), P(jsCos(b1) * hw, y0 + 3.4 + jsSin(b1) * 4.2, 0.13), P(jsCos(b1) * (hw - 0.45), y0 + 3.4 + jsSin(b1) * 3.75, 0.13)}}, N, UV, shade(STONE, 1.06), FIXED_);
  }
  // lutetia.ts:79-80 cheeks back into the slates, a round lucarne at the crown
  for (const double s2 : {-1.0, 1.0}) out.quad({{P(s2 * hw, y0, 0.1), P(s2 * hw, y0 + 3.4, 0.1), P(s2 * hw * 0.7, y0 + 4.6, -2.6), P(s2 * hw * 0.7, y0, -2.6)}}, {jsCos(mid) * s2, 0, jsSin(mid) * s2}, UV, shade(STONE, 0.85), FIXED_);
  out.quad({{P(-1.5, y0 + 5.2, 0.14), P(1.5, y0 + 5.2, 0.14), P(1.5, y0 + 6.5, 0.14), P(-1.5, y0 + 6.5, 0.14)}}, N, UV, p.glass, FIXED_);
  // lutetia.ts:82-85 the name
  MeshBuilder name;
  palaces::lettersOn(name, Face::mz, 0, 0, y0 + 3.3, "LVTETIA", palaces::LetterOpts{1.05, shade(STONE, 0.58), 0.66, 0.14, 0.2, std::nullopt, 0});
  const V3 at = P(0, 0, 0.16);
  placed(out, name, -mid, at[0], at[2]);
  for (int k = 0; k < 3; k++) {
    const double u = (k - 1) * 3.2;
    out.quad({{P(u - 1.1, y0 + 0.6, 0.14), P(u + 1.1, y0 + 0.6, 0.14), P(u + 1.1, y0 + 2.8, 0.14), P(u - 1.1, y0 + 2.8, 0.14)}}, N, UV, p.glass, FIXED_);
  }
  const double fx = cx + jsSin(mid) * (R + 0.1);
  const double fz = cz - jsCos(mid) * (R + 0.1);
  prism(out, fx, fz, y0 + 7.5, y0 + 11.3, 0.05, 6, p.dark, FIXED_, 0.03, false);
  flag(out, fx, fz, y0 + 10.2);
}

}  // namespace lutetia_ts

// lutetia.ts:25 lutetia
inline void lutetia(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, lutetia_ts::HX, lutetia_ts::HZ, [](MeshBuilder& q) { lutetia_ts::draw(q); });
}

}  // namespace geo
