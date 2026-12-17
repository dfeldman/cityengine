// lmF4 (m): paris/montmartre/apartments-78006277.ts (artDecoApartments78006277). Line-by-line; `// apartments-78006277.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <vector>
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "js_tan.hpp"
#include "js_atrig.hpp"
#include "kit.hpp"
#include "fit.hpp"
#include "tower.hpp"

namespace geo {
namespace lmf4 {
namespace apt78_ts {
constexpr int STOREYS = 11;  // :6
constexpr double BASE_H = 4.4;
constexpr double FLOOR_H = 3.0;
constexpr double TOP_INSET = 1.6;
constexpr double MAIN_H = BASE_H + (STOREYS - 2) * FLOOR_H;
constexpr double HEIGHT = MAIN_H + FLOOR_H;
constexpr double ROUND_R = 4.5;
constexpr double ARC_STEP = 1.7;
constexpr double SLAB_T = 0.2;
constexpr double SLAB_OUT = 0.9;
constexpr double SLAB_RUN = 5.0;
constexpr double STRIP_W = 16;
constexpr double GARDEN_PODIUM_H = 3.5;

struct Fillet { Ring ring, arc; int iA; };
using Score = std::function<double(const P2&)>;

// apartments-78006277.ts:40
inline std::optional<Fillet> fillet(const Ring& ring, const Score& score) {
  const int n = (int)ring.size();
  int best = -1;
  double bestAng = M_PI;
  double bestScore = -INFINITY;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[(i + n - 1) % n], b = ring[i], c = ring[(i + 1) % n];
    const double ux = a.x - b.x, uz = a.z - b.z, vx = c.x - b.x, vz = c.z - b.z;
    const double lu = jsHypot({ux, uz}), lv = jsHypot({vx, vz});
    if (std::min(lu, lv) < 2 * ROUND_R * 0.5) continue;
    if (ux * vz - uz * vx > 0) continue;
    const double ang = jsAcos((ux * vx + uz * vz) / (lu * lv));
    if (ang <= 0.5 || ang >= 2.6) continue;
    if (score) { const double sc = score(b); if (sc > bestScore) { bestScore = sc; bestAng = ang; best = i; } }
    else if (ang < bestAng) { bestAng = ang; best = i; }
  }
  if (best < 0) return std::nullopt;
  const P2 a = ring[(best + n - 1) % n], b = ring[best], c = ring[(best + 1) % n];
  const double lu = jsHypot({a.x - b.x, a.z - b.z}), lv = jsHypot({c.x - b.x, c.z - b.z});
  const double ux = (a.x - b.x) / lu, uz = (a.z - b.z) / lu, vx = (c.x - b.x) / lv, vz = (c.z - b.z) / lv;
  const double t0 = ROUND_R / jsTan(bestAng / 2);
  const double t = std::min(t0, 0.45 * std::min(lu, lv));
  const double r = t * jsTan(bestAng / 2);
  const double bx = ux + vx, bz = uz + vz, bl = jsHypot({bx, bz});
  const double h = r / jsSin(bestAng / 2);
  const double cx = b.x + bx / bl * h, cz = b.z + bz / bl * h;
  const double s = jsAtan2(b.z + uz * t - cz, b.x + ux * t - cx);
  const double e = jsAtan2(b.z + vz * t - cz, b.x + vx * t - cx);
  double d = e - s;
  while (d > M_PI) d -= 2 * M_PI;
  while (d < -M_PI) d += 2 * M_PI;
  const double segs = std::max(3.0, jsRound(std::fabs(d) * r / ARC_STEP));
  Ring arc;
  for (int k = 0; k <= (int)segs; k++) { const double an = s + d * k / segs; arc.push_back({cx + jsCos(an) * r, cz + jsSin(an) * r}); }
  Ring out(ring.begin(), ring.begin() + best);
  for (const P2& p : arc) out.push_back(p);
  for (size_t i = best + 1; i < ring.size(); i++) out.push_back(ring[i]);
  return Fillet{out, arc, best};
}

// apartments-78006277.ts:80
inline void slabs(MeshBuilder& out, const Ring& ring, const Ring& arc, int iA) {
  const Rgb SLAB_COLOUR = hex("#e4e0d4");
  const int n = (int)ring.size();
  const int k = (int)arc.size();
  const P2 prev = ring[(iA + n - 1) % n], next = ring[(iA + k) % n];
  auto walk = [&](const P2& from, const P2& to, double dist) -> P2 {
    const double l = jsHypot({to.x - from.x, to.z - from.z});
    const double f = std::min(1.0, dist / l);
    return {from.x + (to.x - from.x) * f, from.z + (to.z - from.z) * f};
  };
  Ring pts = {walk(arc[0], prev, SLAB_RUN)};
  for (const P2& p : arc) pts.push_back(p);
  pts.push_back(walk(arc[k - 1], next, SLAB_RUN));
  const int m = (int)pts.size();
  Ring outer;
  for (int i = 0; i < m; i++) {
    const P2 p = pts[i];
    const P2 a = pts[std::max(0, i - 1)], b = pts[std::min(m - 1, i + 1)];
    const double dx = b.x - a.x, dz = b.z - a.z, l = jsHypot({dx, dz});
    outer.push_back({p.x + dz / l * SLAB_OUT, p.z - dx / l * SLAB_OUT});
  }
  for (int f = 0; f < STOREYS - 1; f++) {
    const double y1 = BASE_H + f * FLOOR_H + 0.15, y0 = y1 - SLAB_T;
    for (int i = 0; i < m - 1; i++) {
      const P2 a = pts[i], b = pts[i + 1], A = outer[i], B = outer[i + 1];
      out.quad({{{a.x, y1, a.z}, {b.x, y1, b.z}, {B.x, y1, B.z}, {A.x, y1, A.z}}}, {0, 1, 0}, UVQ, SLAB_COLOUR, 0);
      out.quad({{{A.x, y0, A.z}, {B.x, y0, B.z}, {b.x, y0, b.z}, {a.x, y0, a.z}}}, {0, -1, 0}, UVQ, SLAB_COLOUR, 0);
      const double dx = B.x - A.x, dz = B.z - A.z, l = jsHypot({dx, dz});
      out.quad({{{A.x, y0, A.z}, {B.x, y0, B.z}, {B.x, y1, B.z}, {A.x, y1, A.z}}}, {dz / l, 0, -dx / l}, UVQ, SLAB_COLOUR, 0);
    }
    for (int e = 0; e < 2; e++) {
      const P2 q = e == 0 ? pts[0] : pts[m - 1];
      const P2 Q = e == 0 ? outer[0] : outer[m - 1];
      const int sgn = e == 0 ? -1 : 1;
      const P2 a = sgn < 0 ? pts[1] : pts[m - 2];
      const double dx = q.x - a.x, dz = q.z - a.z, l = jsHypot({dx, dz});
      out.quad({{{q.x, y0, q.z}, {Q.x, y0, Q.z}, {Q.x, y1, Q.z}, {q.x, y1, q.z}}}, {dx / l, 0, dz / l}, UVQ, SLAB_COLOUR, 0);
    }
  }
}

// apartments-78006277.ts:121
inline Ring clipRing(const Ring& ring, const std::function<double(const P2&)>& d) {
  Ring out;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double da = d(a), db = d(b);
    if (da <= 0) out.push_back(a);
    if ((da < 0 && db > 0) || (da > 0 && db < 0)) { const double t = da / (da - db); out.push_back({a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t}); }
  }
  return out;
}

// apartments-78006277.ts:166
inline void buildTower(MeshBuilder& out, const Fit& fit) {
  const Rgb WHITE = hex("#cfcabd"), BRICK = hex("#8c4a34"), GLASS = hex("#4a5560"), ROOF = hex("#7a7874");
  TowerSpec sp;
  sp.height = HEIGHT;
  sp.roof = hex("#7a7874");
  (void)ROOF;
  BaseSpec bs;
  bs.height = BASE_H;
  bs.face.kind = FaceKind::bands; bs.face.wall = WHITE; bs.face.glass = GLASS; bs.face.pitch = 3.0; bs.face.solid = 0.4; bs.face.floor = BASE_H / 2;
  sp.base = bs;
  Tier t1;
  t1.to = MAIN_H;
  t1.face.kind = FaceKind::punched; t1.face.material = "brick"; t1.face.wall = BRICK; t1.face.glass = GLASS; t1.face.pitch = 3.0; t1.face.solid = 0.55; t1.face.floor = FLOOR_H;
  t1.cornice = TierCornice{0.45, 0.3, std::nullopt};
  Tier t2;
  t2.to = HEIGHT; t2.inset = TOP_INSET;
  t2.face.kind = FaceKind::punched; t2.face.material = "brick"; t2.face.wall = BRICK; t2.face.glass = GLASS; t2.face.pitch = 3.0; t2.face.solid = 0.55; t2.face.floor = FLOOR_H;
  sp.tiers = {t1, t2};
  Crown cr;
  cr.kind = "parapet"; cr.height = 0.5; cr.colour = WHITE;
  sp.crown = cr;
  tower(out, fit, sp);
}

// apartments-78006277.ts:128
inline void artDecoApartments78006277(MeshBuilder& out, const Fit& fit0) {
  Fit fit = fit0;
  std::optional<Fillet> round;
  if (fit0.ring && fit0.ring->size() >= 3) {
    Ring ring = simplifyRing(*fit0.ring);
    double area = 0;
    for (size_t i = 0; i < ring.size(); i++) { const P2 a = ring[i], b = ring[(i + 1) % ring.size()]; area += a.x * b.z - b.x * a.z; }
    if (area < 0) ring = Ring(ring.rbegin(), ring.rend());
    Score score;
    if (fit0.toLocal) {
      const P2 o = fit0.toLocal(0, 0), ex = fit0.toLocal(1, 0), nz = fit0.toLocal(0, 1);
      const double a = ex.x - o.x, d = ex.z - o.z, b = nz.x - o.x, f = nz.z - o.z;
      auto E = [=](const P2& p) { return a * p.x + d * p.z; };
      double e0 = E(ring[0]);
      for (const P2& p : ring) e0 = std::min(e0, E(p));
      const double cut = e0 + STRIP_W;
      const Ring strip = clipRing(ring, [&](const P2& p) { return E(p) - cut; });
      const Ring rest = clipRing(ring, [&](const P2& p) { return cut - E(p); });
      if (strip.size() >= 3 && rest.size() >= 3) {
        ring = strip;
        score = [=](const P2& p) { return (b * p.x + f * p.z) - E(p); };
        Fit lowFit = fit0;
        lowFit.ring = rest;
        TowerSpec sp;
        sp.height = GARDEN_PODIUM_H;
        sp.roof = hex("#5e7a45");
        BaseSpec bs;
        bs.height = GARDEN_PODIUM_H;
        bs.face.kind = FaceKind::bands; bs.face.wall = hex("#a8a294"); bs.face.glass = hex("#4a5560"); bs.face.pitch = 3.0; bs.face.solid = 0.9; bs.face.floor = GARDEN_PODIUM_H;
        sp.base = bs;
        tower(out, lowFit, sp);
      }
    }
    round = fillet(ring, score);
    fit = fit0;
    fit.ring = round ? round->ring : ring;
  }
  buildTower(out, fit);
  if (round) slabs(out, round->ring, round->arc, round->iA);
}
}  // namespace apt78_ts
}  // namespace lmf4
}  // namespace geo
