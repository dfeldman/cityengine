// lmT17: sf/treasure-island.ts (tiBuildingOne, tiHangar). Line-by-line; `// treasure-island.ts:N`. File-local names in geo::sf_lmt17_ti_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_lmt17_ti_ts {

const Rgb CREAM{0.88, 0.84, 0.74}, GLASS{0.22, 0.27, 0.32}, PALE{0.84, 0.83, 0.79}, ROOF{0.55, 0.56, 0.56};  // :18

inline TowerFace blankFace(const Rgb& wall, const char* material) {
  TowerFace f; f.kind = FaceKind::blank; f.wall = wall; f.material = material;
  return f;
}
inline double ringArea2(const Ring& r) {
  double A = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2& p = r[i]; const P2& q = r[(i + 1) % r.size()]; A += p.x * q.z - q.x * p.z; }
  return A;
}

// :20
inline void tiBuildingOne(MeshBuilder& out, const Fit&) {
  const double stucco = surfaceTag("stucco"), glass = surfaceTag("glass");
  const double half = 60;
  const double TH = (50 * M_PI) / 180;
  const double D = 20, H = 14, HW = 9;
  const double R2 = (half - 14) / jsSin(TH), R1 = R2 - D;
  const double F = -1;
  const double cz = F * (R2 - (R2 - R1 * jsCos(TH)) / 2);
  const int N = 20;
  auto arc = [&](double R) {
    Ring pts;
    for (int i = 0; i <= N; i++) { const double t = -TH + (2 * TH * i) / N; pts.push_back({R * jsSin(t), cz - F * R * jsCos(t)}); }
    return pts;
  };
  const Ring front = arc(R1), back = arc(R2);
  Ring ring = front;
  for (auto it = back.rbegin(); it != back.rend(); ++it) ring.push_back(*it);
  if (ringArea2(ring) < 0) std::reverse(ring.begin(), ring.end());
  faceBand(out, ring, 0, H, blankFace(CREAM, "stucco"));
  faceBand(out, ring, H, H + 1, blankFace(CREAM, "stucco"));
  capPolygon(out, ring, H + 1, ROOF, stucco);
  for (int i = 0; i < N; i++) {
    const P2 p = front[i], q = front[i + 1];
    const double mx = (p.x + q.x) / 2, mz = (p.z + q.z) / 2, len = jsHypot({q.x - p.x, q.z - p.z});
    const double nx = -mx, nz = cz - mz, nl = jsHypot({nx, nz});
    const double hd = jsAtan2(nx / nl, nz / nl);
    auto at = [&](double o) -> std::array<double, 2> { return {mx + (nx / nl) * o, mz + (nz / nl) * o}; };
    const auto w = at(0.05);
    boxAlong(out, w[0], 7.5, w[1], len * 0.3, 5.5, 0.04, hd, GLASS, glass);
    const auto pp = at(0.3);
    const double ex = pp[0] + ((q.x - p.x) / len) * (len / 2), ez = pp[1] + ((q.z - p.z) / len) * (len / 2);
    boxAlong(out, ex, H / 2 + 0.5, ez, 0.45, H / 2 + 0.5, 0.35, hd, CREAM, stucco);
    boxAlong(out, ex, H / 2 + 0.5, ez, 0.12, H / 2, 0.45, hd, {0.8, 0.76, 0.66}, stucco);
  }
  for (int i = 0; i < N; i++) {
    const P2 p = back[i], q = back[i + 1];
    const double mx = (p.x + q.x) / 2, mz = (p.z + q.z) / 2;
    const double nx = mx, nz = mz - cz, nl = jsHypot({nx, nz});
    const double hd = jsAtan2(nx / nl, nz / nl);
    for (double y : {3.0, 7.0}) boxAlong(out, mx + (nx / nl) * 0.05, y, mz + (nz / nl) * 0.05, 1.1, 0.8, 0.04, hd, GLASS, glass);
  }
  for (double sgn : {-1.0, 1.0}) {
    const P2 tipF = front[sgn < 0 ? 0 : N], tipB = back[sgn < 0 ? 0 : N];
    const double ux = sgn * jsCos(TH), uz = F * jsSin(TH), WL = 10;
    Ring wing = {tipF, tipB, {tipB.x + ux * WL, tipB.z + uz * WL}, {tipF.x + ux * WL, tipF.z + uz * WL}};
    const double Aw = ringArea2(wing);
    Ring wr = wing;
    if (Aw < 0) std::reverse(wr.begin(), wr.end());
    TowerFace bf; bf.kind = FaceKind::bands; bf.wall = CREAM; bf.glass = GLASS; bf.floor = 4.5; bf.solid = 0.6; bf.material = "stucco";
    faceBand(out, wr, 0, HW, bf);
    capPolygon(out, wr, HW, ROOF, stucco);
  }
  const double cx = 0, cz2 = cz - (F * (R1 + R2)) / 2;
  prism(out, cx, cz2, H + 1, H + 3, 5, 8, CREAM, stucco);
  prism(out, cx, cz2, H + 3, H + 6.2, 4.2, 8, GLASS, glass);
  for (int k = 0; k < 8; k++) { const double t = ((double)k / 8) * M_PI * 2 + M_PI / 8; box(out, cx + jsCos(t) * 4.1, H + 4.6, cz2 + jsSin(t) * 4.1, 0.15, 1.6, 0.15, CREAM, stucco); }
  prism(out, cx, cz2, H + 6.2, H + 6.7, 4.8, 8, CREAM, stucco);
  box(out, cx, H + 9, cz2, 0.06, 2.3, 0.06, {0.8, 0.8, 0.8}, surfaceTag("metal"));
}

// :88
inline void tiHangar(MeshBuilder& out, const Fit& fit) {
  const double L = jsMax(fit.hx, fit.hz);
  const double W = jsMin(fit.hx, fit.hz);
  const bool alongX = fit.hx >= fit.hz;
  auto P = [&](double u, double y, double v) -> V3 { return alongX ? V3{u, y, v} : V3{v, y, u}; };
  const double H = 14;
  const double RISE = 6;
  const double metal = surfaceTag("metal");
  Ring ring;
  for (const V3& p : {P(-L, 0, -W), P(L, 0, -W), P(L, 0, W), P(-L, 0, W)}) ring.push_back({p[0], p[2]});
  faceBand(out, ring, 0, H, blankFace(PALE, "stucco"));
  const int N = 10;
  for (int i = 0; i < N; i++) {
    const double v0 = -W + (2 * W * i) / N, v1 = -W + (2 * W * (i + 1)) / N;
    const double y0 = H + RISE * (1 - std::pow(v0 / W, 2)), y1 = H + RISE * (1 - std::pow(v1 / W, 2));
    const double nv = -(y1 - y0) / (v1 - v0);
    const V3 n = alongX ? V3{0, 1, nv} : V3{nv, 1, 0};
    out.quad({{P(-L, y0, v0), P(L, y0, v0), P(L, y1, v1), P(-L, y1, v1)}}, n, UVQ, ROOF, metal);
    for (double e : {-1.0, 1.0}) {
      out.quad({{P(e * L, H, v0), P(e * L, H, v1), P(e * L, y1, v1), P(e * L, y0, v0)}}, alongX ? V3{e, 0, 0} : V3{0, 0, e}, UVQ, GLASS, surfaceTag("glass"));
    }
  }
  const double st = surfaceTag("stucco");
  const double BAYS = jsMax(8, jsRound((2 * L) / 9));
  for (double side : {-1.0, 1.0}) {
    for (int k = 0; k < (int)BAYS; k++) {
      const double u = -L + 8 + ((k + 0.5) * (2 * L - 16)) / BAYS;
      const V3 p = P(u, 0, side * (W + 0.05));
      box(out, p[0], H * 0.52, p[2], alongX ? (2 * L - 16) / BAYS / 2 - 1.4 : 0.08, H * 0.36, alongX ? 0.08 : (2 * L - 16) / BAYS / 2 - 1.4, GLASS, 0);
    }
    for (double end : {-1.0, 1.0}) {
      const double steps[3][3] = {{0, H + 2, 4}, {H + 2, H + RISE + 1, 3.2}, {H + RISE + 1, H + RISE + 3.5, 2.2}};
      for (const auto& s : steps) {
        const double y0 = s[0], y1 = s[1], half = s[2];
        const V3 p = P(end * (L - 4), 0, side * (W - half + 1.2));
        box(out, p[0], (y0 + y1) / 2, p[2], alongX ? half : half, (y1 - y0) / 2, alongX ? half : half, PALE, st);
      }
      for (double f : {-1.6, 0.0, 1.6}) {
        const V3 p = P(end * (L - 4) + f, 0, side * (W + 1.25));
        box(out, p[0], H * 0.6, p[2], alongX ? 0.25 : 0.05, H * 0.45, alongX ? 0.05 : 0.25, {0.62, 0.62, 0.6}, st);
      }
    }
  }
  for (int k = -6; k <= 6; k++) {
    const double u = ((double)k / 6) * L * 0.96;
    for (int i = 0; i < N; i++) {
      const double v = -W + (2 * W * (i + 0.5)) / N;
      const double y = H + RISE * (1 - std::pow(v / W, 2));
      const V3 p = P(u, 0, v);
      box(out, p[0], y + 0.15, p[2], alongX ? 0.2 : W / N, 0.15, alongX ? W / N : 0.2, PALE, metal);
    }
  }
}

}  // namespace sf_lmt17_ti_ts
}  // namespace geo
