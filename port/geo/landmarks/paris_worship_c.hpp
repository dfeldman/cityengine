// landmarks/paris/worship.ts — synagogueMichkenot (:663). Line-by-line; `// worship.ts:N`.
#pragma once
#include "paris_worship_helpers.hpp"

namespace geo {
namespace worship_more_ts {
// worship.ts:655-669 constants
constexpr double MI_YAW = 37.6, MI_ANNEX_H = 3.8, MI_BASE_H = 2.6, MI_WALL_H = 3.6, MI_BAR_LEN = 11.0, MI_STRIPE = 0.62, MI_SMALL_W = 7.0,
                 MI_SMALL_LEN = 7.0, MI_SMALL_DROP = 1.6, MI_DRUM_R = 3.6, MI_DRUM_H = 5.2, MI_RIB = 0.38, MI_OCULUS_R = 0.8;
constexpr int MI_FACETS = 16;
}  // namespace worship_more_ts

// worship.ts:663 synagogueMichkenot
inline void synagogueMichkenot(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb white = hex("#dcdedb"), grey = hex("#8f9496"), base = hex("#7a7b7a"), dark = hex("#23262a"), roofc = hex("#6c7072"),
            drumA = hex("#d3d5d1"), drumB = hex("#a9adad");
  const double STU = surfaceTag("stucco"), CON = surfaceTag("concrete"), MET = surfaceTag("metal");
  using V = V3;
  auto face = [&](const std::array<V, 4>& p, const V& outward, const Rgb& col, double tag) {  // worship.ts:669
    const double ux = p[1][0] - p[0][0], uy = p[1][1] - p[0][1], uz = p[1][2] - p[0][2];
    const double vx = p[2][0] - p[0][0], vy = p[2][1] - p[0][1], vz = p[2][2] - p[0][2];
    const V c = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
    const std::array<V, 4> pts = c[0] * outward[0] + c[1] * outward[1] + c[2] * outward[2] > 0 ? std::array<V, 4>{p[3], p[2], p[1], p[0]} : p;
    const double L = jsOr1(jsHypot({outward[0], outward[1], outward[2]}));
    out.quad(pts, {outward[0] / L, outward[1] / L, outward[2] / L}, UVQ, col, tag);
  };
  const Ring ring = fit.ring ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};  // worship.ts:679
  {  // worship.ts:681 the low annex
    double a = 0;
    for (size_t i = 0; i < ring.size(); i++) { const P2& p = ring[i]; const P2& q = ring[(i + 1) % ring.size()]; a += p.x * q.z - q.x * p.z; }
    const Ring r = a < 0 ? Ring(ring.rbegin(), ring.rend()) : ring;
    for (size_t i = 0; i < r.size(); i++) {
      const P2& p = r[i]; const P2& q = r[(i + 1) % r.size()];
      const double L = jsHypot({q.x - p.x, q.z - p.z});
      if (L < 0.05) continue;
      face({{{p.x, 0, p.z}, {q.x, 0, q.z}, {q.x, MI_ANNEX_H, q.z}, {p.x, MI_ANNEX_H, p.z}}}, {(q.z - p.z) / L, 0, -(q.x - p.x) / L}, base, CON);
    }
    capPolygon(out, r, MI_ANNEX_H, roofc, MET);
  }
  double ex = 0, ez = -1, mx = 0, mz = -fit.hz + 14.9, W = 10.7;  // worship.ts:694
  {
    double a = 0;
    for (size_t i = 0; i < ring.size(); i++) { const P2& p = ring[i]; const P2& q = ring[(i + 1) % ring.size()]; a += p.x * q.z - q.x * p.z; }
    const double sg = a < 0 ? -1 : 1;
    double bestErr = 1e9;
    for (size_t i = 0; i < ring.size(); i++) {
      const P2& p = ring[i]; const P2& q = ring[(i + 1) % ring.size()];
      const double L = jsHypot({q.x - p.x, q.z - p.z});
      if (L < 10 || L > 11.5) continue;
      const double nx = (sg * (q.z - p.z)) / L, nz = (-sg * (q.x - p.x)) / L;
      const double ang = (jsAtan2(nx, -nz) * 180) / M_PI;
      const double err = std::fabs(std::fabs(ang) - MI_YAW);
      if (err < bestErr) { bestErr = err; ex = nx; ez = nz; mx = (p.x + q.x) / 2; mz = (p.z + q.z) / 2; W = L; }
    }
  }
  const double ax = -ez, az = ex;  // worship.ts:711
  auto P = [&](double a, double y, double b) -> V { return {mx + ax * a - ex * b, y, mz + az * a - ez * b}; };
  auto D = [&](double a, double y, double b) -> V { return {ax * a - ex * b, y, az * a - ez * b}; };
  auto F = [&](const std::array<V, 4>& pts, const V& outward, const Rgb& col, double tag) {  // worship.ts:714
    face({P(pts[0][0], pts[0][1], pts[0][2]), P(pts[1][0], pts[1][1], pts[1][2]), P(pts[2][0], pts[2][1], pts[2][2]), P(pts[3][0], pts[3][1], pts[3][2])},
         D(outward[0], outward[1], outward[2]), col, tag);
  };
  auto barrel = [&](double a0, double a1, double b0, double b1, double y0, double yw, bool rear) {  // worship.ts:717
    const double R = (a1 - a0) / 2, c = (a0 + a1) / 2;
    const int n = (int)jsMax(6, jsRound((M_PI * R) / MI_STRIPE));
    const int m = (int)jsMax(2, jsRound((b1 - b0) / (MI_STRIPE * 3)));
    for (const double sx : {-1.0, 1.0}) for (int j = 0; j < m; j++) {
      const double bb0 = b0 + ((b1 - b0) * j) / m, bb1 = b0 + ((b1 - b0) * (j + 1)) / m;
      F({{{c + sx * R, y0, bb0}, {c + sx * R, y0, bb1}, {c + sx * R, yw, bb1}, {c + sx * R, yw, bb0}}}, {sx, 0, 0}, j % 2 ? grey : white, STU);
    }
    for (int i = 0; i < n; i++) {  // worship.ts:725
      const double t0 = M_PI * ((double)i / n), t1 = M_PI * ((double)(i + 1) / n), mid = (t0 + t1) / 2;
      const double xa = c + jsCos(t0) * R, xb = c + jsCos(t1) * R, ya = yw + jsSin(t0) * R, yb = yw + jsSin(t1) * R;
      const Rgb col = i % 2 ? grey : white;
      F({{{xa, ya, b0}, {xa, ya, b1}, {xb, yb, b1}, {xb, yb, b0}}}, {jsCos(mid), jsSin(mid), 0}, col, STU);
      F({{{xa, y0, b0}, {xb, y0, b0}, {xb, yb, b0}, {xa, ya, b0}}}, {0, 0, -1}, col, STU);
      if (rear) F({{{xa, y0, b1}, {xb, y0, b1}, {xb, yb, b1}, {xa, ya, b1}}}, {0, 0, 1}, col, STU);
    }
  };
  auto box3 = [&](double a0, double a1, double b0, double b1, double y0, double y1, const Rgb& col, double tag) {  // worship.ts:736
    F({{{a0, y0, b0}, {a1, y0, b0}, {a1, y1, b0}, {a0, y1, b0}}}, {0, 0, -1}, col, tag);
    F({{{a0, y0, b1}, {a1, y0, b1}, {a1, y1, b1}, {a0, y1, b1}}}, {0, 0, 1}, col, tag);
    F({{{a0, y0, b0}, {a0, y0, b1}, {a0, y1, b1}, {a0, y1, b0}}}, {-1, 0, 0}, col, tag);
    F({{{a1, y0, b0}, {a1, y0, b1}, {a1, y1, b1}, {a1, y1, b0}}}, {1, 0, 0}, col, tag);
    F({{{a0, y1, b0}, {a1, y1, b0}, {a1, y1, b1}, {a0, y1, b1}}}, {0, 1, 0}, col, tag);
  };
  auto discO = [&](double ca, double cy, double r, double bb, const Rgb& col) {  // worship.ts:743
    const int k = 9;
    for (int i = 0; i < k; i++) {
      const double y0 = -r + (2 * r * i) / k, y1 = -r + (2 * r * (i + 1)) / k, w = std::sqrt(jsMax(0, r * r - std::pow((y0 + y1) / 2, 2)));
      F({{{ca - w, cy + y0, bb}, {ca + w, cy + y0, bb}, {ca + w, cy + y1, bb}, {ca - w, cy + y1, bb}}}, {0, 0, -1}, col, 0);
    }
  };
  const double yWall = MI_BASE_H + MI_WALL_H;  // worship.ts:750
  const double hw = W / 2;
  box3(-hw, hw, 0.0, MI_BAR_LEN, 0, MI_BASE_H, base, CON);
  barrel(-hw, hw, 0.0, MI_BAR_LEN, MI_BASE_H, yWall, true);
  const double gy = yWall + hw - 2.0;
  discO(0, gy, MI_OCULUS_R + 0.15, -0.04, white);
  discO(0, gy, MI_OCULUS_R, -0.08, dark);
  F({{{-0.45, MI_BASE_H + 0.8, -0.08}, {0.45, MI_BASE_H + 0.8, -0.08}, {0.45, MI_BASE_H + 6.0, -0.08}, {-0.45, MI_BASE_H + 6.0, -0.08}}}, {0, 0, -1}, dark, 0);  // worship.ts:757
  for (int j = 0; j < 8; j++) F({{{-0.45, MI_BASE_H + 1.2 + j * 0.6, -0.12}, {0.45, MI_BASE_H + 1.2 + j * 0.6, -0.12}, {0.45, MI_BASE_H + 1.26 + j * 0.6, -0.12}, {-0.45, MI_BASE_H + 1.26 + j * 0.6, -0.12}}}, {0, 0, -1}, grey, 0);
  for (const double s : {-1.0, 1.0}) F({{{s * hw * 0.56 - 0.7, 0, -0.06}, {s * hw * 0.56 + 0.7, 0, -0.06}, {s * hw * 0.56 + 0.7, 2.2, -0.06}, {s * hw * 0.56 - 0.7, 2.2, -0.06}}}, {0, 0, -1}, dark, 0);
  double side = 1;  // worship.ts:760
  {
    const V pl = P(-hw - 3, 0, -3), pr = P(hw + 3, 0, -3);
    auto inside = [&](double x, double z) -> bool {
      bool c = false;
      for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
        const P2& p = ring[i]; const P2& q = ring[j];
        if ((p.z > z) != (q.z > z) && x < ((q.x - p.x) * (z - p.z)) / (q.z - p.z) + p.x) c = !c;
      }
      return c;
    };
    side = inside(pl[0], pl[2]) && !inside(pr[0], pr[2]) ? -1 : 1;
  }
  double br = 2.5, aEdge = side * hw;  // worship.ts:775
  for (int k = 0; k < 2; k++) {
    const double a0 = side < 0 ? aEdge - MI_SMALL_W - 0.3 : aEdge + 0.3, a1 = a0 + MI_SMALL_W;
    const double yw = yWall - MI_SMALL_DROP * (k + 1), y0 = MI_ANNEX_H - 0.2;
    box3(a0, a1, br, br + MI_SMALL_LEN, 0, y0 + 0.2, base, CON);
    barrel(a0, a1, br, br + MI_SMALL_LEN, y0, yw, true);
    discO((a0 + a1) / 2, yw + MI_SMALL_W * 0.2, 0.6, br - 0.04, dark);
    br += MI_SMALL_LEN * 0.55; aEdge = side < 0 ? a0 : a1;
  }
  {  // worship.ts:785 the ribbed drum
    const double da = side * (hw + MI_DRUM_R + 0.2), db = MI_DRUM_R + 0.6;
    const int m = (int)jsRound(MI_DRUM_H / MI_RIB);
    Ring top;
    for (int i = 0; i < MI_FACETS; i++) { const double t = (M_PI * 2 * i) / MI_FACETS; const V q = P(da + jsCos(t) * MI_DRUM_R, 0, db + jsSin(t) * MI_DRUM_R); top.push_back({q[0], q[2]}); }
    for (int j = 0; j < m; j++) for (int i = 0; i < MI_FACETS; i++) {
      const double t0 = (M_PI * 2 * i) / MI_FACETS, t1 = (M_PI * 2 * (i + 1)) / MI_FACETS, mid = (t0 + t1) / 2;
      const double y0 = MI_ANNEX_H * 0.5 + j * MI_RIB, y1 = y0 + MI_RIB;
      const double a0 = da + jsCos(t0) * MI_DRUM_R, b0 = db + jsSin(t0) * MI_DRUM_R, a1 = da + jsCos(t1) * MI_DRUM_R, b1 = db + jsSin(t1) * MI_DRUM_R;
      F({{{a0, y0, b0}, {a1, y0, b1}, {a1, y1, b1}, {a0, y1, b0}}}, {jsCos(mid), 0, jsSin(mid)}, j % 2 ? drumB : drumA, MET);
    }
    capPolygon(out, top, MI_ANNEX_H * 0.5 + m * MI_RIB, roofc, MET);
  }
}

}  // namespace geo
