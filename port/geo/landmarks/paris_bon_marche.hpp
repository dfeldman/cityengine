// landmarks/paris/palaces/bon-marche.ts — bonMarche (le Bon Marche: long iron-and-glass fronts, round corner drums with slate domes) and `rounded`.
// Line-by-line; `// bon-marche.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "js_tan.hpp"
#include "js_atrig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"

namespace geo {
namespace bon_marche_ts {

// bon-marche.ts:9-18
constexpr double FIXED_ = 0;
constexpr double HX = 96.65;
constexpr double HZ = 71.55;
inline const Rgb CREAM = hex("#dcd7c6");
inline const Rgb VERDIGRIS = hex("#6f9c8c");
inline const Rgb SLATE = hex("#4e565d");
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// bon-marche.ts:23 The main store, relation 10166422's eastern ring, without the rounding of its four corners.
inline Ring STORE() { return palaces::pts({29.8, 71, -9.5, -66.6, 70.3, -66.6, 96.7, 33.3}); }
// bon-marche.ts:25 The radius of the round corners.
constexpr double R = 7.6;
// bon-marche.ts:26 The second store on the Rue de Sevres.
inline Ring ANNEX() { return palaces::pts({-68, -4.3, -83.1, -39.4, -75.2, -41.7, -80, -58.3, -82.1, -60.9, -90, -60.5, -92.7, -61.7, -96.6, -71.5, -33.8, -66.4, -27.7, -63, -23.5, -57, -7, 0.2, -52.1, 2.3, -52, -4.6}); }

// bon-marche.ts:28 A round corner at c between neighbours a and b: its centre, and where the walls come to it.
struct Rounded { double cx, cz; P2 p, q; double a0, a1; };
inline Rounded rounded(const P2& a, const P2& c, const P2& b, double r) {
  const double ul = jsHypot({a.x - c.x, a.z - c.z});
  const double vl = jsHypot({b.x - c.x, b.z - c.z});
  const double ux = (a.x - c.x) / ul;
  const double uz = (a.z - c.z) / ul;
  const double vx = (b.x - c.x) / vl;
  const double vz = (b.z - c.z) / vl;
  const double half = jsAcos(ux * vx + uz * vz) / 2;
  const double t = r / jsTan(half);
  const double bx = ux + vx;
  const double bz = uz + vz;
  const double bl = jsHypot({bx, bz});
  const double d = r / jsSin(half);
  const double cx = c.x + (bx / bl) * d;
  const double cz = c.z + (bz / bl) * d;
  const P2 p{c.x + ux * t, c.z + uz * t};
  const P2 q{c.x + vx * t, c.z + vz * t};
  auto ang = [&](const P2& o) { return jsAtan2(o.x - cx, -(o.z - cz)); };
  double a0 = ang(p);
  double a1 = ang(q);
  // bon-marche.ts:48-54 the short way round, through the corner
  const double mid = jsAtan2(c.x - cx, -(c.z - cz));
  while (a0 > mid) a0 -= 2 * M_PI;
  while (a0 < mid - M_PI) a0 += 2 * M_PI;
  while (a1 < mid) a1 += 2 * M_PI;
  while (a1 > mid + M_PI) a1 -= 2 * M_PI;
  return {cx, cz, p, q, a0, a1};
}

// bon-marche.ts:134
inline double area(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) a += r[i].x * r[(i + 1) % r.size()].z - r[(i + 1) % r.size()].x * r[i].z;
  return a;
}

// bon-marche.ts:141 One long wall's bars and dormers.
inline void wallDress(MeshBuilder& out, const P2& a, const P2& b, double L, const palaces::Pal& p, double eaves) {
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const double nx = tz;
  const double nz = -tx;
  auto P = [&](double u, double y, double d) -> V3 { return {a.x + tx * u + nx * d, y, a.z + tz * u + nz * d}; };
  auto Q = [&](double u0, double u1, double y0, double y1, double d, const Rgb& c) {
    out.quad({{P(u0, y0, d), P(u1, y0, d), P(u1, y1, d), P(u0, y1, d)}}, {nx, 0, nz}, UV, c, FIXED_);
  };
  const int bays = (int)jsMax(1, jsRound((L - 1.2) / 5.2));
  const double step = (L - 1.2) / bays;
  const Rgb iron = shade(p.dark, 1.3);
  // bon-marche.ts:152-174
  for (int j = 0; j < bays; j++) {
    const double u = 0.6 + step * (j + 0.5);
    for (const double t : {-0.52, 0.52}) Q(u + t - 0.04, u + t + 0.04, 6.5, 13.8, 0.12, iron);
    Q(u - 1.55, u + 1.55, 15.3, 15.75, 0.13, iron);
    if (j % 2 == 0) {
      const double d = -0.6;
      const double y0 = eaves + 0.15;
      const double h = 2.6;
      Q(u - 1.45, u + 1.45, y0, y0 + h, d, CREAM);
      Q(u - 1, u + 1, y0 + 0.35, y0 + h - 0.1, d + 0.06, p.glass);
      const int m = 6;
      for (int k = 0; k < m; k++) {
        const double a0 = ((double)k / m) * M_PI;
        const double a1 = ((double)(k + 1) / m) * M_PI;
        out.quad({{P(u, y0 + h, d), P(u + jsCos(a0) * 1.6, y0 + h + jsSin(a0) * 1.2, d), P(u + jsCos(a1) * 1.6, y0 + h + jsSin(a1) * 1.2, d), P(u, y0 + h, d)}}, {nx, 0, nz}, UV, CREAM, FIXED_);
      }
      out.quad({{P(u - 1.45, y0, d), P(u - 1.45, y0 + h, d), P(u - 1.45, y0 + h, d - 1.2), P(u - 1.45, y0, d - 1.2)}}, {-tx, 0, -tz}, UV, shade(CREAM, 0.86), FIXED_);
      out.quad({{P(u + 1.45, y0, d), P(u + 1.45, y0 + h, d), P(u + 1.45, y0 + h, d - 1.2), P(u + 1.45, y0, d - 1.2)}}, {tx, 0, tz}, UV, shade(CREAM, 0.86), FIXED_);
    }
  }
}

// bon-marche.ts:205 A pane on the drum, centred on angle `a`.
inline void pane(MeshBuilder& out, double cx, double cz, double r, double a, double y0, double y1, double hw, const Rgb& c) {
  const double sx = jsSin(a);
  const double sz = -jsCos(a);
  auto P = [&](double u, double y, double d) -> V3 { return {cx + sx * (r + d) + jsCos(a) * u, y, cz + sz * (r + d) + jsSin(a) * u}; };
  out.quad({{P(-hw - 0.16, y0 - 0.14, 0.02), P(hw + 0.16, y0 - 0.14, 0.02), P(hw + 0.16, y1 + 0.14, 0.02), P(-hw - 0.16, y1 + 0.14, 0.02)}}, {sx, 0, sz}, UV, shade(CREAM, 1.05), FIXED_);
  out.quad({{P(-hw, y0, 0.05), P(hw, y0, 0.05), P(hw, y1, 0.05), P(-hw, y1, 0.05)}}, {sx, 0, sz}, UV, c, FIXED_);
}

// bon-marche.ts:167 A round corner's drum and its dome: three rows of tall windows, its canopy and entrance at the foot, the slate bell.
inline void cornerDrum(MeshBuilder& out, const Rounded& c, const palaces::Pal& p, double eaves) {
  const double cx = c.cx, cz = c.cz, a0 = c.a0, a1 = c.a1;
  prism(out, cx, cz, 0, eaves, R, 24, CREAM, FIXED_, R, false);
  prism(out, cx, cz, eaves - 0.75, eaves + 0.05, R + 0.45, 24, shade(CREAM, 1.04), FIXED_, R + 0.55);
  // bon-marche.ts:172-181 windows on the visible arc
  const double span = a1 - a0;
  const int m = 4;
  for (int i = 0; i < m; i++) {
    const double a = a0 + (span * (i + 0.5)) / m;
    pane(out, cx, cz, R, a, 6.4, 10.1, 1.2, p.glass);
    pane(out, cx, cz, R, a, 11.2, 14, 1.15, p.glass);
    pane(out, cx, cz, R, a, 15.2, 16.4, 0.9, p.glass);
  }
  // bon-marche.ts:182-186 at the foot, the stone entrance
  for (int i = 0; i < 3; i++) pane(out, cx, cz, R, a0 + (span * (i + 0.5)) / 3, 0.1, 3.3, 1, hex("#58432d"));
  palaces::BandOpts b8; b8.segs = 8;
  palaces::BandOpts b10; b10.segs = 10;
  palaces::bandRound(out, cx, cz, R + 0.03, R + 0.03, a0, a1, 3.75, 4.7, shade(CREAM, 0.94), b8);
  palaces::lettersRound(out, cx, cz, R + 0.03, R + 0.03, (a0 + a1) / 2, 3.9, "LE BON MARCHE", palaces::LetterOpts{0.55, hex("#9a8450"), 0.66, 0.08, 0.08, std::nullopt, 0.04});
  // bon-marche.ts:187-189 the canopy round the drum
  palaces::bandRound(out, cx, cz, R + 1.7, R + 1.7, a0, a1, 4.75, 5.3, VERDIGRIS, b10);
  palaces::capRound(out, cx, cz, R + 1.7, R + 1.7, a0, a1, 5.3, VERDIGRIS, true, 10);
  palaces::capRound(out, cx, cz, R + 1.7, R + 1.7, a0, a1, 4.75, hex("#b9b0a0"), false, 10);
  // bon-marche.ts:190-196 the bell
  const double y = eaves + 0.05;
  prism(out, cx, cz, y, y + 3.8, R + 0.25, 24, SLATE, FIXED_, R - 0.6, false);
  prism(out, cx, cz, y + 3.8, y + 7, R - 0.6, 24, shade(SLATE, 0.95), FIXED_, R - 3.1, false);
  prism(out, cx, cz, y + 7, y + 9.6, R - 3.1, 24, shade(SLATE, 0.9), FIXED_, 1);
  prism(out, cx, cz, y + 9.5, y + 11.3, 0.18, 6, p.gold, FIXED_, 0.03);
  for (int i = 0; i < 6; i++) {
    const double a = ((double)i / 6) * M_PI * 2 + 0.26;
    const double sx = jsSin(a);
    const double sz = -jsCos(a);
    const double tx = jsCos(a);
    const double tz = jsSin(a);
    const double rr = R - 0.1;
    auto P = [&](double u, double yy, double d) -> V3 { return {cx + sx * (rr + d) + tx * u, yy, cz + sz * (rr + d) + tz * u}; };
    out.quad({{P(-0.9, y + 0.2, 0), P(0.9, y + 0.2, 0), P(0.9, y + 2.5, 0), P(-0.9, y + 2.5, 0)}}, {sx, 0, sz}, UV, CREAM, FIXED_);
    out.quad({{P(-0.6, y + 0.45, 0.04), P(0.6, y + 0.45, 0.04), P(0.6, y + 2.2, 0.04), P(-0.6, y + 2.2, 0.04)}}, {sx, 0, sz}, UV, p.glass, FIXED_);
    out.quad({{P(-1.05, y + 2.5, 0), P(1.05, y + 2.5, 0), P(0, y + 3.3, 0), P(0, y + 3.3, 0)}}, {sx, 0, sz}, UV, CREAM, FIXED_);
    // bon-marche.ts:199 the oculus higher up, a small pale ring
    const double rr2 = R - 1.95;
    auto O = [&](double u, double yy) -> V3 { return {cx + sx * rr2 + tx * u, yy, cz + sz * rr2 + tz * u}; };
    const double yy = y + 5.4;
    out.quad({{O(-0.42, yy - 0.42), O(0.42, yy - 0.42), O(0.42, yy + 0.42), O(-0.42, yy + 0.42)}}, {sx, 0.35, sz}, UV, CREAM, FIXED_);
    auto O2 = [&](double u, double yy2) -> V3 { return {cx + sx * (rr2 + 0.03) + tx * u, yy2, cz + sz * (rr2 + 0.03) + tz * u}; };
    out.quad({{O2(-0.24, yy - 0.24), O2(0.24, yy - 0.24), O2(0.24, yy + 0.24), O2(-0.24, yy + 0.24)}}, {sx, 0.35, sz}, UV, p.glass, FIXED_);
  }
}

// bon-marche.ts:57 draw
inline void draw(MeshBuilder& out) {
  const palaces::Pal p = palaces::palette("#dcd7c6", "#4e565d");
  // bon-marche.ts:58-69 the store, its corners cut to chords for the drums to stand on
  const Ring STORE_ = STORE();
  const int n = (int)STORE_.size();
  std::vector<Rounded> corners;
  for (int i = 0; i < n; i++) corners.push_back(rounded(STORE_[(i + n - 1) % n], STORE_[i], STORE_[(i + 1) % n], R));
  Ring ring;
  for (const Rounded& c : corners) { ring.push_back(c.p); ring.push_back(c.q); }
  const double eaves = 17.4;
  const double rise = 4.2;
  palaces::ExtrudeOpts eo;
  eo.eaves = eaves;
  eo.bay = 5.2;
  eo.win = 3.1;
  eo.rise = rise;
  eo.inset = 2.4;
  eo.dormers = false;
  eo.storeys = {{0, 3.9, false, 0.3}, {6, 3.9, false, 0.5}, {10.9, 3, false, 0.4}, {15, 1.3, false, 0.25}};
  palaces::extrude(out, std::vector<Ring>{ring}, p, eo);
  // bon-marche.ts:70-79 the bars of the frame up the glass of each wall, and the big dormers
  const Ring ccw = area(ring) > 0 ? ring : Ring(ring.rbegin(), ring.rend());
  for (size_t i = 0; i < ccw.size(); i++) {
    const P2 a = ccw[i];
    const P2 b = ccw[(i + 1) % ccw.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 20) continue;
    wallDress(out, a, b, L, p, eaves);
  }
  // bon-marche.ts:80-85 the green canopy round the whole store at the first floor
  const Ring out1 = offsetRing(ccw, 1.7);
  palaces::slab(out, out1, 5, 5.3, VERDIGRIS, hex("#b9b0a0"));
  const Ring out2 = offsetRing(ccw, 0.18);
  palaces::slab(out, out2, 10.6, 10.85, shade(CREAM, 1.03));
  for (const Rounded& c : corners) cornerDrum(out, c, p, eaves);
  // bon-marche.ts:87-98 the lattice on the roof toward the square, the name on it
  const double y = eaves + rise + 0.2;
  const double z = -63.4;
  const double cx = 30;
  for (double x = cx - 15; x <= cx + 15; x += 3) {
    strut(out, {x, y, z + 1.6}, {x, y + 3.7, z}, 0.08, 0.08, p.dark, FIXED_, false);
    strut(out, {x, y, z - 0.6}, {x, y + 3.7, z}, 0.08, 0.08, p.dark, FIXED_, false);
    strut(out, {x, y, z}, {x + 3, y + 3.7, z}, 0.05, 0.05, p.dark, FIXED_, false);
  }
  for (const double yy : {y + 0.7, y + 3.7}) strut(out, {cx - 15.5, yy, z}, {cx + 15.5, yy, z}, 0.09, 0.09, p.dark, FIXED_, false);
  palaces::LetterOpts lo{2.4, hex("#b4aea4"), 0.62, 0.3, 0.65, EMIT, 0.08};
  lo.both = true;
  palaces::lettersOn(out, Face::mz, z, cx, y + 0.9, "LE BON MARCHE", lo);
  // bon-marche.ts:99-103 the second store
  const palaces::Pal q = palaces::palette("#d6ccb4", "#585f64");
  palaces::ExtrudeOpts e2;
  e2.eaves = 16.5;
  e2.bay = 4.6;
  e2.win = 2.6;
  e2.rise = 2.4;
  e2.inset = 1.6;
  e2.dormers = false;
  e2.storeys = {{0, 3.9, false, 0.3}, {5.6, 3.2, false, 0.5}, {9.6, 2.8, false, 0.4}, {13.4, 1.8, false, 0.3}};
  const Ring annex = ANNEX();
  palaces::extrude(out, std::vector<Ring>{annex}, q, e2);
  const Ring aOut = offsetRing(area(annex) > 0 ? annex : Ring(annex.rbegin(), annex.rend()), 1.7);
  palaces::slab(out, aOut, 4.8, 5.05, VERDIGRIS, hex("#b9b0a0"));
}

}  // namespace bon_marche_ts

// bon-marche.ts:55 bonMarche
inline void bonMarche(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, bon_marche_ts::HX, bon_marche_ts::HZ, [](MeshBuilder& q) { bon_marche_ts::draw(q); });
}

}  // namespace geo
