// lmF2: paris/rivegauche/cinematheque.ts and rivegauche/rotonde.ts (grandeRotonde). `// file.ts:N` tags. Names in geo::lmf2::c_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "paris_palaces_common.hpp"
#include "signage.hpp"
#include "paris_palaces_wall.hpp"
#include "paris_museums_modern.hpp"
#include "paris_rivegauche_common.hpp"
#include "paris_lmt33_rg.hpp"

namespace geo {
namespace lmf2 {
namespace c_ts {
using geo::hex; using geo::shade; using geo::offsetRing;
using palaces::pts; using palaces::wallOn; using palaces::Wall;
using modern_ts::wound; using modern_ts::hull;
using rivegauche_ts::centroid; using rivegauche_ts::panel; using rivegauche_ts::arc; using rivegauche_ts::stripWall; using rivegauche_ts::hipFan;
using lmt29::rg::cap; using lmt29::rg::loft;
inline const std::array<V2, 4> UVQ = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// cinematheque.ts:5
constexpr double HX = 28.4;
constexpr double HZ = 35.9;
inline const Rgb STONE = hex("#d8cdb0");
inline const Rgb STONE_DEEP = hex("#c7ba9b");
inline const Rgb ZINC = hex("#6b747b");
inline const Rgb GLASS = hex("#26333a");
inline const Rgb LOBBY = hex("#c3d4db");
inline const Rgb MULLION = hex("#44565b");
constexpr double PLAIN = 0;
inline const double METAL = surfaceTag("metal");
inline const double GLAZED = surfaceTag("glass");
inline const Ring MAIN = pts({-16, 25.5, -14, 22, -12, 20, -10, 17, 1, 17, 1, -2, -15, -2, -17.5, -13, -19.5, -26, -6.5, -25.5, -1.4, -20, 24.5, 1.8, -3.8, 35.9});
inline const Ring STRIP = pts({28.4, -2.8, 24.5, 1.8, -1.4, -20, -6.5, -25.5, -19.5, -26, -11, -35.9});
inline const Ring FOYER = pts({-19, -19.8, -18.5, -19.5, -17.5, -13, -15, -2, 1, -2, 1, 17, -10, 17, -12, 20, -14, 22, -16, 25.5, -17.5, 24.5, -20.4, 23.1, -23, 14, -20.5, 9.5, -21, 7, -21.5, 2, -22, -3.5, -21.5, -9, -20.5, -15.5});
inline const Ring G = pts({-23.3, -20, -25, -15.5, -26.6, -9, -27.2, -3.5, -26.8, 2, -26, 7, -25.3, 9.5});
inline const Ring E = pts({-24.9, -20.6, -26.6, -15.9, -28.2, -9.2, -28.8, -3.5, -28.4, 2.2, -27.6, 7.3, -26.9, 9.9});
inline const Ring I = pts({-19, -19.8, -20.5, -15.5, -21.5, -9, -22, -3.5, -21.5, 2, -21, 7, -20.5, 9.5});
inline const double I_Y[7] = {10, 10.8, 12, 13, 13.5, 14, 14};

// cinematheque.ts:36
inline void cprism(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& c, double tag) {
  const Ring r = wound({ring})[0];
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    out.quad({{V3{e.a.x, y0, e.a.z}, V3{e.b.x, y0, e.b.z}, V3{e.b.x, y1, e.b.z}, V3{e.a.x, y1, e.a.z}}}, {e.nx, 0, e.nz}, UVQ, c, tag);
  }
  cap(out, r, y1, shade(c, 0.9), tag);
}

// cinematheque.ts:46
inline void loftTo(MeshBuilder& out, const Ring& a, double ya, const Ring& b, const std::vector<double>& yb, const Rgb& c, double tag) {
  const P2 m = centroid(a);
  const V3 inner = {m.x, ya, m.z};
  for (size_t i = 0; i < a.size(); i++) {
    const size_t j = (i + 1) % a.size();
    panel(out, {{V3{a[i].x, ya, a[i].z}, V3{a[j].x, ya, a[j].z}, V3{b[j].x, yb[j], b[j].z}, V3{b[i].x, yb[i], b[i].z}}}, inner, c, tag);
  }
  const P2 t = centroid(b);
  double ty = 0;
  for (double y : yb) ty = ty + y;
  ty = ty / yb.size();
  for (size_t i = 0; i < b.size(); i++) {
    const size_t j = (i + 1) % b.size();
    panel(out, {{V3{b[i].x, yb[i], b[i].z}, V3{b[j].x, yb[j], b[j].z}, V3{t.x, ty, t.z}, V3{t.x, ty, t.z}}}, {t.x, ty - 3, t.z}, shade(c, 0.9), tag);
  }
}

// cinematheque.ts:67
inline void windowOn(MeshBuilder& out, const Ring& a, double ya, const Ring& b, const std::vector<double>& yb, double s0, double s1, double v0, double v1, const Rgb& c) {
  const P2 m = centroid(a);
  auto at = [&](double s, double v) -> V3 {
    const int i = (int)std::min((double)(a.size() - 1), std::floor(s));
    const int j = (int)((i + 1) % a.size());
    const double t = s - i;
    const double ax = a[i].x + (a[j].x - a[i].x) * t, az = a[i].z + (a[j].z - a[i].z) * t;
    const double bx = b[i].x + (b[j].x - b[i].x) * t, bz = b[i].z + (b[j].z - b[i].z) * t;
    const double by = yb[i] + (yb[j] - yb[i]) * t;
    const double x = ax + (bx - ax) * v, z = az + (bz - az) * v;
    const double nx = x - m.x, nz = z - m.z;
    const double nlh = jsHypot({nx, nz});
    const double nl = nlh == 0 ? 1.0 : nlh;
    return {x + (nx / nl) * 0.12, ya + (by - ya) * v, z + (nz / nl) * 0.12};
  };
  panel(out, {{at(s0, v0), at(s1, v0), at(s1, v1), at(s0, v1)}}, {m.x, ya, m.z}, c);
}

// cinematheque.ts:82
inline Ring dee(double cx, double cz, double r, double a0, double a1, int n, double back) {
  Ring bow = arc(cx, cz, r, a0, a1, n);
  Ring out = bow;
  out.push_back({back, bow[n].z});
  out.push_back({back, bow[0].z});
  return out;
}
inline double rad(double deg) { return (deg * M_PI) / 180; }

// cinematheque.ts:107
inline void drawCinematheque(MeshBuilder& out) {
  cprism(out, MAIN, 0, 28.5, STONE, PLAIN);
  const Ring strip = wound({STRIP})[0];
  const P2 sc = centroid(strip);
  stripWall(out, pts({24.5, 1.8, 28.4, -2.8, -11, -35.9, -19.5, -26}), 0, 18, sc, STONE, PLAIN);
  cap(out, strip, 18, shade(STONE, 0.9), PLAIN);
  {
    const std::vector<double> rows1 = {5.5, 8.8, 12.1, 15.4, 18.7, 22, 25.3};
    const std::vector<double> rows2 = {8.8, 12.1, 15.4, 18.7, 22, 25.3};
    for (int k = 0; k < 2; k++) {
      const P2& p = k == 0 ? MAIN[11] : MAIN[12];
      const P2& q = k == 0 ? MAIN[12] : MAIN[0];
      const std::vector<double>& rows = k == 0 ? rows1 : rows2;
      const Wall w = wallOn(out, p, q);
      const int n = (int)jsRound(w.L / 3.3);
      for (int j = 0; j < n; j++) {
        const double u = (w.L * (j + 0.5)) / n;
        for (double y : rows) w.rect(u - 0.8, u + 0.8, y, y + 2.1, GLASS, 0.07);
      }
      w.rect(0, w.L, 28.1, 28.5, shade(STONE, 1.05), 0.1);
    }
  }
  {
    const Wall w = wallOn(out, STRIP[5], STRIP[0]);
    for (double u = 4; u < w.L - 3; u += 6) for (double y : {8.0, 13.0}) w.rect(u - 0.7, u + 0.7, y, y + 1.6, GLASS, 0.07);
    const Wall b = wallOn(out, MAIN[10], MAIN[11]);
    const int n = (int)jsRound(b.L / 3.3);
    for (int j = 0; j < n; j++) {
      const double u = (b.L * (j + 0.5)) / n;
      for (double y : {20.2, 23.8}) b.rect(u - 0.8, u + 0.8, y, y + 2.1, GLASS, 0.07);
    }
  }
  {
    const Wall s = wallOn(out, STRIP[4], STRIP[5]);
    for (double u : {3.5, 8.5}) s.rect(u - 1.1, u + 1.1, 0.4, 8.5, LOBBY, 0.1);
    const Wall w = wallOn(out, MAIN[7], MAIN[8]);
    w.rect(1.2, 2.8, 9, 27, LOBBY, 0.1);
    w.rect(1.2, 2.8, 0.4, 8.5, LOBBY, 0.1);
  }
  cprism(out, pts({-7, 22, -3, 22, -3, 26, -7, 26}), 28.5, 30.2, STONE_DEEP, PLAIN);
  cprism(out, pts({0, 23.5, 4, 23.5, 4, 26.5, 0, 26.5}), 28.5, 29.8, STONE_DEEP, PLAIN);
  cap(out, wound({FOYER})[0], 10, shade(STONE, 0.86), PLAIN);
  cprism(out, pts({-6, 3, 1, 3, 1, 9, -6, 9}), 11, 22, STONE_DEEP, PLAIN);

  {
    const Ring a = dee(-15, 14, 11.5, rad(143), rad(217), 7, -12);
    const Ring b = dee(-16.2, 14.3, 12.1, rad(143), rad(217), 7, -12.6);
    std::vector<double> ys;
    for (const P2& p : b) ys.push_back(25.5 - (p.z - 14) * 0.21);
    loftTo(out, a, 0, b, ys, STONE, PLAIN);
    for (double y : {9.5, 12.8, 16.1, 19.4, 22.7}) {
      for (double s : {1.0, 3.0, 5.0}) windowOn(out, a, 0, b, ys, s + 0.12, s + 0.88, (y - 1) / 25.5, (y + 1) / 25.5, GLASS);
      windowOn(out, a, 0, b, ys, 7.3, 7.42, (y - 1) / 25.5, (y + 1.2) / 25.5, GLASS);
    }
  }
  {
    const Ring a = pts({-21, -14, -11, -14, -11, -2, -21, -2});
    const Ring b = pts({-22.3, -14.3, -11.9, -14.3, -11.9, -1.7, -22.3, -1.7});
    const std::vector<double> ys = {32.4, 28.6, 29.6, 33.4};
    loftTo(out, a, 0, b, ys, shade(STONE, 1.03), PLAIN);
    windowOn(out, a, 0, b, ys, 3.1, 3.24, 11.0 / 32, 30.0 / 32, GLASS);
    for (double y : {14.0, 18.0, 22.0, 26.0}) windowOn(out, a, 0, b, ys, 2.45, 2.6, (y - 1.2) / 32, (y + 1.2) / 32, GLASS);
  }
  {
    auto sail = [&](double cx, double r, double spread, double back) -> Ring {
      const Ring bow = arc(cx, -3.8, r, rad(180 - spread), rad(180 + spread), 8);
      Ring o = bow;
      o.push_back({back, bow[8].z});
      o.push_back({back, bow[0].z});
      return o;
    };
    const Ring r0 = sail(-14.5, 9.5, 36, -17.5), r1 = sail(-15.5, 11.5, 36, -18.5), r2 = sail(-16, 13, 34, -19.5), r3 = sail(-16.5, 12, 30, -19.5);
    auto flat = [&](const Ring& ring, double y) { return std::vector<double>(ring.size(), y); };
    loftTo(out, r0, 7, r1, flat(r1, 12), STONE, PLAIN);
    loftTo(out, r1, 12, r2, flat(r2, 16), STONE, PLAIN);
    std::vector<double> y3;
    for (const P2& p : r3) y3.push_back(17.6 + (p.z + 3.8) * 0.08);
    loftTo(out, r2, 16, r3, y3, STONE, PLAIN);
  }
  {
    const Ring a = dee(-9, -20.5, 13, rad(160), rad(200), 5, -18.3);
    const Ring b = dee(-10, -20.5, 13.3, rad(160), rad(200), 5, -18.3);
    std::vector<double> ys;
    for (const P2& p : b) ys.push_back(21.5 + (p.z + 20.5) * 0.38);
    loftTo(out, a, 0, b, ys, STONE_DEEP, PLAIN);
    for (double y : {12.0, 16.0}) windowOn(out, a, 0, b, ys, 2.2, 2.8, (y - 0.9) / 21.5, (y + 0.9) / 21.5, GLASS);
  }

  const P2 inner = {-12, -5};
  Ring panes;
  for (size_t i = 0; i + 1 < G.size(); i++) {
    const P2& a = G[i]; const P2& b = G[i + 1];
    const int n = (int)jsMax(1, jsRound(jsHypot({b.x - a.x, b.z - a.z}) / 1.6));
    for (int k = 0; k < n; k++) panes.push_back({a.x + ((b.x - a.x) * k) / n, a.z + ((b.z - a.z) * k) / n});
  }
  panes.push_back(G.back());
  stripWall(out, panes, 0.15, 6.5, inner, LOBBY, GLAZED);
  stripWall(out, G, 0, 0.15, inner, shade(STONE, 0.7), PLAIN);
  stripWall(out, G, 3.25, 3.4, inner, MULLION);
  for (const P2& p : panes) {
    panel(out, {{V3{p.x - 0.08, 0, p.z - 0.08}, V3{p.x + 0.08, 0, p.z + 0.08}, V3{p.x + 0.08, 6.5, p.z + 0.08}, V3{p.x - 0.08, 6.5, p.z - 0.08}}}, {inner.x, 3, inner.z}, MULLION);
    panel(out, {{V3{p.x - 0.08, 0, p.z + 0.08}, V3{p.x + 0.08, 0, p.z - 0.08}, V3{p.x + 0.08, 6.5, p.z - 0.08}, V3{p.x - 0.08, 6.5, p.z + 0.08}}}, {inner.x, 3, inner.z}, MULLION);
  }
  {
    const Wall w = wallOn(out, G[3], G[4]);
    for (double u : {0.9, 2.7, 4.5}) {
      w.rect(u - 0.85, u + 0.85, 0.15, 2.7, MULLION, 0.1);
      w.rect(u - 0.7, u + 0.7, 0.2, 2.6, shade(LOBBY, 0.8), 0.12);
    }
  }
  {
    const Ring run(G.begin() + 2, G.begin() + 6);
    Ring outer;
    for (const P2& p : run) outer.push_back({p.x - 2.2, p.z});
    for (size_t i = 0; i + 1 < run.size(); i++) {
      const P2& a = run[i]; const P2& b = run[i + 1]; const P2& c = outer[i + 1]; const P2& d = outer[i];
      panel(out, {{V3{a.x, 3.72, a.z}, V3{b.x, 3.72, b.z}, V3{c.x, 3.62, c.z}, V3{d.x, 3.62, d.z}}}, {inner.x, -10, inner.z}, hex("#8a9ca4"));
      panel(out, {{V3{a.x, 3.6, a.z}, V3{b.x, 3.6, b.z}, V3{c.x, 3.5, c.z}, V3{d.x, 3.5, d.z}}}, {inner.x, 30, inner.z}, hex("#6f7f86"));
      panel(out, {{V3{d.x, 3.5, d.z}, V3{c.x, 3.5, c.z}, V3{c.x, 3.62, c.z}, V3{d.x, 3.62, d.z}}}, {inner.x, 3.5, inner.z}, MULLION);
    }
  }
  {  // cinematheque.ts:234 the name on the glass, in pale capitals, facing the park
    SignSpec ss; ss.type = "flat"; ss.text = "LA CIN\u00C9MATH\u00C8QUE FRAN\u00C7AISE"; ss.h = 0.8; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = hex("#e9eff1"); ss.lit = "none"; ss.w = 24;
    sign(out, ss, signPoint(-27.4, 5.1, -4.5, -SIGN_PI / 2));
  }

  stripWall(out, E, 6.5, 7.2, inner, shade(ZINC, 0.9), METAL);
  for (size_t i = 0; i + 1 < E.size(); i++) {
    panel(out, {{V3{E[i].x, 6.5, E[i].z}, V3{E[i + 1].x, 6.5, E[i + 1].z}, V3{G[i + 1].x, 6.5, G[i + 1].z}, V3{G[i].x, 6.5, G[i].z}}}, {inner.x, 20, inner.z}, shade(ZINC, 0.8), METAL);
    panel(out, {{V3{E[i].x, 7.2, E[i].z}, V3{E[i + 1].x, 7.2, E[i + 1].z}, V3{I[i + 1].x, I_Y[i + 1], I[i + 1].z}, V3{I[i].x, I_Y[i], I[i].z}}}, {inner.x, 2, inner.z}, ZINC, METAL);
  }
}

// rotonde.ts:5
constexpr double RHX = 17.05;
constexpr double RHZ = 16.4;
inline const Ring DRUM = pts({8.7, 1.2, 6.7, 6.2, 2.4, 9.1, -3.3, 8.8, -7.1, 5.8, -8.8, 0.0, -7.0, -4.5, -2.4, -7.7, 3.2, -7.4, 5.2, -5.7, 7.2, -4.1});
inline const std::vector<Ring>& PAVILIONS() {
  static const std::vector<Ring> P = {
    pts({11.3, 13.7, 11.3, 8.7, 6.7, 6.2, 2.4, 9.1, 2.3, 14.2, 7.0, 16.4}),
    pts({-3.3, 8.8, -7.1, 5.8, -12.0, 7.3, -13.0, 12.4, -8.9, 15.8, -4.1, 13.9}),
    pts({5.6, -11.6, 3.2, -7.4, -2.4, -7.7, -4.6, -12.1, -1.8, -16.4, 3.4, -16.1}),
    pts({-7.0, -4.5, -8.8, 0.0, -13.7, 1.4, -17.1, -2.8, -15.1, -7.8, -10.1, -8.6}),
    pts({17.1, -1.1, 15.7, -6.2, 10.9, -7.6, 7.2, -4.1, 8.7, 1.2, 13.5, 2.4}),
  };
  return P;
}
constexpr double EAVES = 7.6;
constexpr double DRUM_EAVES = 11.4;
inline const Rgb BRICK = hex("#a8503c");
inline const Rgb RSTONE = hex("#d8cba8");
inline const Rgb RSTONE_DEEP = shade(RSTONE, 0.86);
inline const Rgb TILE = hex("#8c5240");
inline const Rgb LEAD = hex("#6e7477");
inline const Rgb RGLASS = hex("#27323a");
inline const Rgb FRAME = hex("#3f4a48");

// rotonde.ts:46
inline void rface(const Wall& w, double y0, double y1, bool plinth) {
  const double pier = std::min(0.75, w.L * 0.13);
  if (plinth) w.rect(0, w.L, y0, y0 + 0.75, RSTONE_DEEP, 0.09);
  w.slab(0, pier, y0, y1, 0.14, RSTONE, 0);
  w.slab(w.L - pier, w.L, y0, y1, 0.14, RSTONE, 0);
  w.rect(pier, w.L - pier, y1 - 0.75, y1, RSTONE, 0.1);
  w.rect(pier, w.L - pier, y0 + (plinth ? 0.75 : 0), y1 - 0.75, BRICK, 0.06);
}

// rotonde.ts:74
inline void ringStone(const Wall& w, double u, double spring, double r, double R, double a0, double a1, const Rgb& c) {
  const double m = (a0 + a1) / 2;
  const double cu = u + jsCos(m) * (r + R) / 2;
  const double cy = spring + jsSin(m) * (r + R) / 2;
  const double half = std::max(0.16, ((a1 - a0) * (r + R)) / 4);
  w.rect(cu - half, cu + half, cy - half, cy + half, c, 0.09);
}
// rotonde.ts:57
inline void rwindow(const Wall& w, double u, double y0, double width, double h) {
  const double r = width / 2;
  const double spring = y0 + h - r;
  const int n = 9;
  for (int i = 0; i < n; i++) {
    const double a0 = M_PI * ((double)i / n), a1 = M_PI * ((double)(i + 1) / n);
    const double R = r + 0.42;
    const Rgb c = i % 2 == 0 ? RSTONE : BRICK;
    ringStone(w, u, spring, r, R, a0, a1, c);
  }
  for (int k = 0; k < 3; k++) {
    const double ya = y0 + (k * (spring - y0)) / 3, yb = y0 + ((k + 1) * (spring - y0)) / 3;
    const Rgb c = k % 2 == 0 ? RSTONE : shade(RSTONE, 0.92);
    w.rect(u - r - 0.26, u - r, ya, yb, c, 0.1);
    w.rect(u + r, u + r + 0.26, ya, yb, c, 0.1);
  }
  w.arch(u, y0, width, h, RGLASS, 0.11);
  w.rect(u - 0.03, u + 0.03, y0, y0 + h - 0.02, FRAME, 0.13);
  w.rect(u - r, u + r, spring - 0.03, spring + 0.03, FRAME, 0.13);
  w.rect(u - r - 0.3, u + r + 0.3, y0 - 0.14, y0, RSTONE, 0.14);
}

// rotonde.ts:94
inline void drawRotonde(MeshBuilder& out) {
  const Ring drum = wound({DRUM})[0];
  hull(out, {drum}, 0, DRUM_EAVES, BRICK, RSTONE_DEEP);
  const P2 drumM = centroid(drum);
  const std::vector<Ring>& PAV = PAVILIONS();
  auto touching = [&](const P2& ea, const P2& eb) -> bool {
    const double mx = (ea.x + eb.x) / 2, mz = (ea.z + eb.z) / 2;
    for (const Ring& p : PAV) {
      for (size_t i = 0; i < p.size(); i++) {
        const P2& v = p[i]; const P2& w = p[(i + 1) % p.size()];
        if (jsHypot({(v.x + w.x) / 2 - mx, (v.z + w.z) / 2 - mz}) < 1) return true;
      }
    }
    return false;
  };
  for (size_t i = 0; i < drum.size(); i++) {
    const P2& a = drum[i]; const P2& b = drum[(i + 1) % drum.size()];
    const Wall w = wallOn(out, a, b);
    if (w.L < 1.4) continue;
    const bool low = !touching(a, b);
    rface(w, EAVES + 2, DRUM_EAVES, false);
    w.rect(0, w.L, EAVES + 1.8, EAVES + 2.05, RSTONE, 0.12);
    if (w.L > 3) {
      w.disc(w.L / 2, EAVES + 2 + (DRUM_EAVES - EAVES - 2.75) / 2, 0.72, RSTONE, 0.1);
      w.disc(w.L / 2, EAVES + 2 + (DRUM_EAVES - EAVES - 2.75) / 2, 0.5, RGLASS, 0.12);
    }
    if (low) {
      rface(w, 0, EAVES + 1.8, true);
      if (w.L > 3.2) {
        w.rect(w.L / 2 - 1.4, w.L / 2 + 1.4, 0, 4.3, RSTONE, 0.11);
        w.rect(w.L / 2 - 1.1, w.L / 2 + 1.1, 0, 4.1, RGLASS, 0.13);
        w.rect(w.L / 2 - 0.04, w.L / 2 + 0.04, 0, 4.1, FRAME, 0.14);
        rwindow(w, w.L / 2, 4.6, std::min(2.6, w.L * 0.45), 1.5);
      }
    }
  }
  const Ring eave = offsetRing(drum, 0.75);
  palaces::slab(out, eave, DRUM_EAVES - 0.32, DRUM_EAVES, RSTONE, shade(RSTONE, 0.66));
  Ring lantern;
  for (const P2& p : drum) lantern.push_back({drumM.x + (p.x - drumM.x) * 0.5, drumM.z + (p.z - drumM.z) * 0.5});
  const double skirtTop = DRUM_EAVES + 1.9;
  loft(out, eave, DRUM_EAVES, lantern, skirtTop, TILE);
  const double LANTERN_TOP = skirtTop + 1.7;
  hull(out, {lantern}, skirtTop, LANTERN_TOP, RSTONE, RSTONE);
  for (size_t i = 0; i < lantern.size(); i++) {
    const Wall w = wallOn(out, lantern[i], lantern[(i + 1) % lantern.size()]);
    if (w.L < 1) continue;
    w.rect(w.L * 0.22, w.L * 0.78, skirtTop + 0.4, LANTERN_TOP - 0.4, RGLASS, 0.07);
    w.rect(w.L / 2 - 0.03, w.L / 2 + 0.03, skirtTop + 0.4, LANTERN_TOP - 0.4, FRAME, 0.09);
  }
  const Ring capEave = offsetRing(lantern, 0.4);
  palaces::slab(out, capEave, LANTERN_TOP - 0.18, LANTERN_TOP, RSTONE, shade(RSTONE, 0.66));
  Ring capTop;
  for (const P2& p : lantern) capTop.push_back({drumM.x + (p.x - drumM.x) * 0.45, drumM.z + (p.z - drumM.z) * 0.45});
  loft(out, capEave, LANTERN_TOP, capTop, LANTERN_TOP + 0.7, LEAD);
  cap(out, capTop, LANTERN_TOP + 0.7, shade(LEAD, 1.08));

  for (const Ring& p : PAV) {
    const Ring r = wound({p})[0];
    hull(out, {r}, 0, EAVES, BRICK, RSTONE_DEEP);
    for (size_t i = 0; i < r.size(); i++) {
      const P2& a = r[i]; const P2& b = r[(i + 1) % r.size()];
      const double mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2;
      bool inner = false;
      for (size_t k = 0; k < DRUM.size(); k++) {
        const P2& v = DRUM[k]; const P2& w = DRUM[(k + 1) % DRUM.size()];
        if (jsHypot({(v.x + w.x) / 2 - mx, (v.z + w.z) / 2 - mz}) < 1) { inner = true; break; }
      }
      if (inner) continue;
      const Wall w = wallOn(out, a, b);
      rface(w, 0, EAVES, true);
      rwindow(w, w.L / 2, 1.5, std::min(2.2, w.L * 0.42), std::min(4.1, EAVES - 2.8));
    }
    palaces::slab(out, offsetRing(r, 0.85), EAVES - 0.3, EAVES, RSTONE, shade(RSTONE, 0.62));
    hipFan(out, r, EAVES, 2.3, TILE, 0.85);
  }
}
}  // namespace c_ts

// cinematheque.ts:104
inline void cinematheque(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, c_ts::HX, c_ts::HZ, [](MeshBuilder& q) { c_ts::drawCinematheque(q); }); }
// rotonde.ts:33
inline void grandeRotonde(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, c_ts::RHX, c_ts::RHZ, [](MeshBuilder& q) { c_ts::drawRotonde(q); }); }
}  // namespace lmf2
}  // namespace geo
