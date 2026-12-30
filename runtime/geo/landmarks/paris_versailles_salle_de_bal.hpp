// landmarks/paris/versailles/salle-de-bal.ts — the Bosquet de la Salle de Bal: sunken oval amphitheatre with turf gradins, hedge, east cascade of rockwork
// and gilded torcheres. Complete line-by-line port; `// salle-de-bal.ts:N` tags. Names live in geo::salle_de_bal_ts. `out.water.push` (pools, sheets,
// splashes) goes to MeshBuilder.water.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_batch3_parks.hpp"
#include "paris_lmt3_common.hpp"

namespace geo {
namespace salle_de_bal_ts {

using lmt3::tblock;

// salle-de-bal.ts:22
inline double hash(double a, double b) { const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453; return v - std::floor(v); }

// salle-de-bal.ts:24-37 SALLE
constexpr int TIERS = 5;
constexpr double RISER = 0.5, FLOOR = 0.5, SEG = 5, GAP = 7, RIMINSET = 1.8;
constexpr int C_TIERS = 5;
constexpr double C_RISE = 0.85, C_DEPTH = 2.7, C_START = 0.32, C_HALF = 17, C_SECTOR = 56, C_TROUGH = 0.5, C_WALL = 0.9;
constexpr double CR_PER = 0.55, CR_SIZE = 0.95, CR_SHELL = 0.25;
constexpr double V_EVERY = 3.6, V_PED = 0.8, V_R = 0.32;
constexpr int V_TIERS = 2;
constexpr double HEDGE_H = 2.4, HEDGE_W = 1.1;

// salle-de-bal.ts:40 how far from c along angle a the ring's edge is (the nearest crossing)
inline double rayHit(const Ring& r, const P2& c, double a) {
  const double dx = jsCos(a), dz = jsSin(a);
  double best = INFINITY;
  for (size_t i = 0; i < r.size(); i++) {
    const P2& p = r[i]; const P2& q = r[(i + 1) % r.size()];
    const double ex = q.x - p.x, ez = q.z - p.z;
    const double den = dx * ez - dz * ex;
    if (std::fabs(den) < 1e-9) continue;
    const double t = ((p.x - c.x) * ez - (p.z - c.z) * ex) / den, u = ((p.x - c.x) * dz - (p.z - c.z) * dx) / den;
    if (t > 0 && u >= 0 && u <= 1 && t < best) best = t;
  }
  return best;
}

// salle-de-bal.ts:54
inline void versaillesSalleDeBal(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  const Rgb ROCK = hex("#7b6248"), SHELL = hex("#e7ddc8"), STONE = hex("#cdc4ae"), TURF = hex("#4f7634"), GRAVEL = hex("#c6b794"), GOLD = hex("#cfa83c");
  Ring ring;
  if (fit.ring && fit.ring->size() > 2) ring = *fit.ring;
  else for (int k = 0; k < 40; k++) ring.push_back({jsCos(((double)k / 40) * M_PI * 2) * 29.5, jsSin(((double)k / 40) * M_PI * 2) * 22.5});
  double xmin = INFINITY, xmax = -INFINITY, zmin = INFINITY, zmax = -INFINITY;
  for (const P2& p : ring) { xmin = jsMin(xmin, p.x); xmax = jsMax(xmax, p.x); zmin = jsMin(zmin, p.z); zmax = jsMax(zmax, p.z); }
  const P2 c{(xmin + xmax) / 2, (zmin + zmax) / 2};
  const double A = (xmax - xmin) / 2, B = (zmax - zmin) / 2;
  auto Rr = [&](double a) -> double { const double r = rayHit(ring, c, a); return std::isfinite(r) ? r : jsHypot({jsCos(a) * A, jsSin(a) * B}); };
  auto Rs = [&](double a) -> double { return jsMin(Rr(a), (A * B) / jsHypot({B * jsCos(a), A * jsSin(a)}) * 1.02) - 0.3; };
  const int N = (int)jsRound(360 / SEG);
  const double sector = (C_SECTOR * M_PI) / 180, gap = (GAP * M_PI) / 180;
  auto ang = [&](int k) -> double { return ((double)k / N) * M_PI * 2 - M_PI; };
  auto inCascade = [&](double a) -> bool { return std::fabs(a) < sector; };
  auto inGap = [&](double a) -> bool { return M_PI - std::fabs(a) < gap; };
  auto pt = [&](double a, double f) -> P2 { const double r = Rs(a) * f; return {c.x + jsCos(a) * r, c.z + jsSin(a) * r}; };
  const double ash = surfaceTag("ashlar"), fol = surfaceTag("foliage"), rockT = surfaceTag("rock");

  // salle-de-bal.ts:75 the dance floor
  const double f0 = FLOOR;
  for (int k = 0; k < N; k++) {
    const double a0 = ang(k), a1 = ang(k + 1);
    const P2 p0 = pt(a0, f0), p1 = pt(a1, f0);
    out.quad({{{c.x, y + 0.04, c.z}, {p1.x, y + 0.04, p1.z}, {p0.x, y + 0.04, p0.z}, {p0.x, y + 0.04, p0.z}}}, {0, 1, 0}, UVQ, GRAVEL, 0);
    if (inCascade((a0 + a1) / 2)) continue;
    const P2 q0 = pt(a0, f0 + 0.02), q1 = pt(a1, f0 + 0.02);
    out.quad({{{q0.x, y + 0.04, q0.z}, {q1.x, y + 0.04, q1.z}, {q1.x, y + 0.3, q1.z}, {q0.x, y + 0.3, q0.z}}}, {-jsCos((a0 + a1) / 2), 0, -jsSin((a0 + a1) / 2)}, UVQ, STONE, ash);
  }

  // salle-de-bal.ts:86 the gradins
  const double rim = (Rs(0) - RIMINSET) / Rs(0);
  for (int k = 0; k < N; k++) {
    const double a0 = ang(k), a1 = ang(k + 1), am = (a0 + a1) / 2;
    if (inCascade(am) || inGap(am)) continue;
    const double nx = -jsCos(am), nz = -jsSin(am);
    for (int j = 0; j < TIERS; j++) {
      const double fa = f0 + (rim - f0) * ((double)j / TIERS), fb = f0 + (rim - f0) * ((double)(j + 1) / TIERS);
      const double yb = y + j * RISER, yt = y + (j + 1) * RISER;
      const P2 a = pt(a0, fa), b = pt(a1, fa), d = pt(a1, fb), e = pt(a0, fb);
      out.quad({{{a.x, yb, a.z}, {b.x, yb, b.z}, {b.x, yt, b.z}, {a.x, yt, a.z}}}, {nx, 0, nz}, UVQ, shade(STONE, 0.95 + hash(k, j) * 0.1), ash);
      out.quad({{{a.x, yt, a.z}, {b.x, yt, b.z}, {d.x, yt, d.z}, {e.x, yt, e.z}}}, {0, 1, 0}, UVQ, shade(TURF, 0.9 + hash(j, k) * 0.2), fol);
    }
    const P2 m = pt(am, rim + 0.5 * (1 - rim)), n = pt(a1, rim + 0.5 * (1 - rim));
    const double l = jsHypot({n.x - m.x, n.z - m.z});
    boxAlong(out, (m.x + n.x) / 2, y + TIERS * RISER + HEDGE_H / 2, (m.z + n.z) / 2, l / 2 + 0.05, HEDGE_H / 2, HEDGE_W / 2, jsAtan2(-(n.z - m.z), n.x - m.x), shade(hex("#3e5f2d"), 0.9 + hash(k, 5) * 0.2), fol);
  }

  // salle-de-bal.ts:104 the cascade
  const double cx0 = c.x + A * C_START;
  auto chord = [&](double x) -> double { return B * std::sqrt(jsMax(0, 1 - std::pow((x - c.x) / A, 2))) - 1.4; };
  int seed = 0;
  auto edgeX = [&](int j) -> double { return cx0 + j * C_DEPTH; };
  const double hw0 = jsMin(C_HALF, chord(edgeX(0)));
  auto rectPool = [&](double x0, double x1, double hz, double yy) {  // :100
    out.water.push_back(water::poolF({{x0, c.z - hz}, {x1, c.z - hz}, {x1, c.z + hz}, {x0, c.z + hz}}, yy, {0.34, 0.45, 0.43}));
  };
  tblock(out, edgeX(0) - 3.4, edgeX(0) - 2.6, c.z - hw0 - 0.4, c.z + hw0 + 0.4, y - 0.4, y + 0.35, STONE, ash);
  tblock(out, edgeX(0) - 3.4, edgeX(0), c.z - hw0 - 0.4, c.z - hw0, y - 0.4, y + 0.35, STONE, ash);
  tblock(out, edgeX(0) - 3.4, edgeX(0), c.z + hw0, c.z + hw0 + 0.4, y - 0.4, y + 0.35, STONE, ash);
  rectPool(edgeX(0) - 2.6, edgeX(0), hw0, y + 0.22);  // :109
  for (int j = 0; j < C_TIERS; j++) {
    const double x0 = edgeX(j), x1 = j == C_TIERS - 1 ? jsMax(x0 + C_DEPTH, c.x + A - 1.5) : edgeX(j + 1);
    const double hw = jsMin(C_HALF, chord(x1 - 0.3)), top = (j + 1) * C_RISE;
    tblock(out, x0, x1, c.z - hw, c.z + hw, y - 0.4, y + top, shade(ROCK, 0.7), rockT);
    tblock(out, x0 - 0.35, x0 + 0.3, c.z - hw, c.z + hw, y + top - 0.25, y + top + 0.08, shade(ROCK, 1.1), rockT);
    for (const double s : {-1.0, 1.0}) tblock(out, x0 - 0.2, x1, c.z + s * hw - (s > 0 ? 0 : C_WALL * 0.8), c.z + s * hw + (s > 0 ? C_WALL * 0.8 : 0), y - 0.4, y + top + 0.7 + (hash(j, s) * 0.3), shade(ROCK, 0.85), rockT);
    rectPool(x0 + C_TROUGH, x1 - 0.2, hw - C_TROUGH, y + top + 0.03);  // :116 the trough on top
    const double hwl = hw - 0.2;
    out.water.push_back(water::sheetF({x0 - 0.3, y + top + 0.03, c.z + hwl}, {x0 - 0.3, y + top + 0.03, c.z - hwl}, 0.3, C_RISE + (j == 0 ? 0.1 : 0.03)));
    out.water.push_back(water::splashF({x0 - 0.8, y + (j == 0 ? 0.22 : j * C_RISE + 0.03), c.z}, jsMin(hwl, 6) * 0.35));
    const int n = (int)jsMax(2, jsRound(2 * hw * CR_PER));
    for (int i = 0; i < n; i++) {
      const double zz = c.z - hw + 0.4 + ((double)i / (n - 1)) * (2 * hw - 0.8) + (hash(i, j) - 0.5) * 0.6;
      const bool shell = hash(i + 7, j) < CR_SHELL;
      const double yb = y + (j == 0 ? -0.2 : j * C_RISE - 0.1);
      const double rx = CR_SIZE * 0.55 + hash(j, i) * 0.3, ry = C_RISE * (1.1 + hash(i, 3) * 0.5), rz = CR_SIZE * (shell ? 0.5 : 0.8) + hash(i, j) * 0.3;
      const double sd = seed++ * 1.37;
      batch3_parks::crag(out, x0 - 0.15, yb, zz, rx, ry, rz, sd, shade(shell ? SHELL : ROCK, 0.85 + hash(seed, 2) * 0.3));
    }
    if (j % V_TIERS == V_TIERS - 1 || j == C_TIERS - 1) {
      const int m = (int)jsMax(2, jsRound((2 * hw) / V_EVERY));
      for (int i = 0; i <= m; i++) {
        const double zz = c.z - hw + 0.5 + ((double)i / m) * (2 * hw - 1), px = x0 + 0.5;
        tblock(out, px - 0.25, px + 0.25, zz - 0.25, zz + 0.25, y + top, y + top + V_PED, STONE, ash);
        dome(out, px, zz, y + top + V_PED, V_R, V_R * 1.1, GOLD, 8);
        const Rgb g2 = shade(GOLD, 1.25);
        dome(out, px, zz, y + top + V_PED + V_R * 1.1, V_R * 0.4, V_R * 1.2, g2, 6);
      }
    }
  }
}

}  // namespace salle_de_bal_ts

inline void versaillesSalleDeBal(MeshBuilder& out, const Fit& fit) { salle_de_bal_ts::versaillesSalleDeBal(out, fit); }

}  // namespace geo
