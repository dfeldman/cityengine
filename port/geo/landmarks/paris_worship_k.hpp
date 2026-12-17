// landmarks/paris/worship.ts — templeAntoiniste17 (:2217), templeAntoiniste19 (:2341). Line-by-line; `// worship.ts:N`.
#pragma once
#include "paris_worship_j.hpp"

namespace geo {
namespace worship_more_ts {
// worship.ts:2200-2216 constants (ATN17_*)
constexpr double ATN17_EAVES = 6.0, ATN17_RIDGE = 9.2, ATN17_LOW = 4.0, ATN17_HW = 3.9, ATN17_OVER = 0.3, ATN17_FRONT_X = 0.3, ATN17_FRONT_Z = -0.95,
                 ATN17_ARCH_W = 2.55, ATN17_ARCH_Y0 = 2.9, ATN17_ARCH_TOP = 8.3, ATN17_ARCH_PW = 1.45, ATN17_BAR = 0.45, ATN17_DOOR_W = 1.1,
                 ATN17_DOOR_H = 2.6, ATN17_FENCE_D = 1.3, ATN17_FENCE_H = 1.15;
// worship.ts:2321-2340 constants (ATN19_*)
constexpr double ATN19_STREET_X = 0, ATN19_STREET_Z = 1, ATN19_EAVES = 7.3, ATN19_RIDGE = 9.0, ATN19_ATTIC = 8.8, ATN19_PLINTH = 0.8, ATN19_BAYS = 5,
                 ATN19_PIL_W = 0.5, ATN19_PIL_D = 0.14, ATN19_STRING_Y = 3.5, ATN19_WIN_W = 1.05, ATN19_WIN_LO_Y = 1.2, ATN19_WIN_LO_H = 1.6,
                 ATN19_WIN_UP_Y = 4.4, ATN19_WIN_UP_H = 1.9, ATN19_DOOR_W = 1.7, ATN19_DOOR_H = 3.0, ATN19_SIGN_Y = 3.75, ATN19_SIGN_W = 3.0;

// the minimum-area-rectangle search both builders open with (worship.ts:2229 / :2362)
inline double swMinAreaTheta(const Ring& wring) {
  double th = 0, best = INFINITY;
  for (double a = 0; a < 90; a += 1) {
    const double r = (a * M_PI) / 180, c = jsCos(r), s = jsSin(r);
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (const P2& p : wring) { const double x = p.x * c + p.z * s, z = -p.x * s + p.z * c; x0 = jsMin(x0, x); x1 = jsMax(x1, x); z0 = jsMin(z0, z); z1 = jsMax(z1, z); }
    if ((x1 - x0) * (z1 - z0) < best) { best = (x1 - x0) * (z1 - z0); th = r; }
  }
  return th;
}
// min x, max x, min z, max z
inline std::array<double, 4> swExt4(const Ring& rg) {
  double a = INFINITY, b = -INFINITY, c = INFINITY, d = -INFINITY;
  for (const P2& p : rg) { a = jsMin(a, p.x); b = jsMax(b, p.x); c = jsMin(c, p.z); d = jsMax(d, p.z); }
  return {a, b, c, d};
}
}  // namespace worship_more_ts

// worship.ts:2217 templeAntoiniste17
inline void templeAntoiniste17(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb brick = hex("#a8503a"), cream = hex("#eadfc4"), slate = hex("#3f434b"), glass = hex("#2d333b"), wood = hex("#6a3f1e"),
            iron = hex("#1c1c1f"), tar = hex("#55565a");
  const double BRK = surfaceTag("brick"), STU = surfaceTag("stucco"), MET = surfaceTag("metal");
  using V = V3;
  const Ring wring = swOrientedRing(fit);  // worship.ts:2222-2226
  const int n = (int)wring.size();
  double th = swMinAreaTheta(wring);  // worship.ts:2228
  auto frame = [&](double t) -> Ring { Ring r2; for (const P2& r : wring) r2.push_back({r.x * jsCos(t) + r.z * jsSin(t), -r.x * jsSin(t) + r.z * jsCos(t)}); return r2; };
  Ring ring = frame(th);
  auto e0 = swExt4(ring);
  double umin = e0[0], umax = e0[1], vmin = e0[2], vmax = e0[3];
  if (vmax - vmin > umax - umin) { th += M_PI / 2; ring = frame(th); e0 = swExt4(ring); umin = e0[0]; umax = e0[1]; vmin = e0[2]; vmax = e0[3]; }
  const double ct = jsCos(th), st = jsSin(th);
  RotQuad quad{out, ct, st};
  const auto toW = [&](double a, double b) { return quad.toW(a, b); };
  const double vc = (vmin + vmax) / 2;
  const auto d0 = toW(1, 0); const double dx = d0[0], dz = d0[1];
  const double fs = dx * ATN17_FRONT_X + dz * ATN17_FRONT_Z >= 0 ? 1 : -1;  // worship.ts:2243
  const double uF = fs > 0 ? umax : umin, uB = fs > 0 ? umin : umax;
  const double hw = jsMin(ATN17_HW, (vmax - vmin) * 0.45);
  auto bx = [&](double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& col, double tag) {  // worship.ts:2255
    quad({V{u0, y0, v1}, V{u1, y0, v1}, V{u1, y1, v1}, V{u0, y1, v1}}, V{0, 0, 1}, col, tag);
    quad({V{u0, y0, v0}, V{u1, y0, v0}, V{u1, y1, v0}, V{u0, y1, v0}}, V{0, 0, -1}, col, tag);
    quad({V{u1, y0, v0}, V{u1, y0, v1}, V{u1, y1, v1}, V{u1, y1, v0}}, V{1, 0, 0}, col, tag);
    quad({V{u0, y0, v0}, V{u0, y0, v1}, V{u0, y1, v1}, V{u0, y1, v0}}, V{-1, 0, 0}, col, tag);
    quad({V{u0, y1, v0}, V{u1, y1, v0}, V{u1, y1, v1}, V{u0, y1, v1}}, V{0, 1, 0}, col, tag);
  };
  for (int i = 0; i < n; i++) {  // worship.ts:2263
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.05) continue;
    quad({V{p.x, 0, p.z}, V{q.x, 0, q.z}, V{q.x, ATN17_LOW, q.z}, V{p.x, ATN17_LOW, p.z}}, V{(q.z - p.z) / L, 0, -(q.x - p.x) / L}, brick, BRK);
  }
  capPolygon(out, wring, ATN17_LOW, tar, MET);
  const double u0 = jsMin(uF, uB), u1 = jsMax(uF, uB), vl = vc - hw, vr = vc + hw;  // worship.ts:2270
  for (const std::array<double, 2> vo : {std::array<double, 2>{vl, -1}, std::array<double, 2>{vr, 1}}) { const double v = vo[0], o = vo[1]; quad({V{u0, 0, v}, V{u1, 0, v}, V{u1, ATN17_EAVES, v}, V{u0, ATN17_EAVES, v}}, V{0, 0, o}, brick, BRK); }
  auto gable = [&](double u, double o, const Rgb& col, double tag) {
    quad({V{u, 0, vl}, V{u, 0, vr}, V{u, ATN17_EAVES, vr}, V{u, ATN17_EAVES, vl}}, V{o, 0, 0}, col, tag);
    quad({V{u, ATN17_EAVES, vl}, V{u, ATN17_EAVES, vr}, V{u, ATN17_RIDGE, vc}, V{u, ATN17_RIDGE, vc}}, V{o, 0, 0}, col, tag);
  };
  gable(uF, fs, brick, BRK); gable(uB, -fs, brick, BRK);
  const double hwr = hw + ATN17_OVER, slope = jsHypot({ATN17_RIDGE - ATN17_EAVES, hwr}), sy = hwr / slope, sz = (ATN17_RIDGE - ATN17_EAVES) / slope;
  const double ru0 = u0 - ATN17_OVER, ru1 = u1 + ATN17_OVER;
  quad({V{ru0, ATN17_EAVES - 0.25, vc - hwr}, V{ru1, ATN17_EAVES - 0.25, vc - hwr}, V{ru1, ATN17_RIDGE, vc}, V{ru0, ATN17_RIDGE, vc}}, V{0, sy, -sz}, slate, MET);
  quad({V{ru0, ATN17_EAVES - 0.25, vc + hwr}, V{ru1, ATN17_EAVES - 0.25, vc + hwr}, V{ru1, ATN17_RIDGE, vc}, V{ru0, ATN17_RIDGE, vc}}, V{0, sy, sz}, slate, MET);
  auto F = [&](double s0, double s1, double y0, double y1, double d, const Rgb& col, double tag = 0) {  // worship.ts:2283
    quad({V{uF + fs * d, y0, vc + s0}, V{uF + fs * d, y0, vc + s1}, V{uF + fs * d, y1, vc + s1}, V{uF + fs * d, y1, vc + s0}}, V{fs, 0, 0}, col, tag);
  };
  auto aw = [&](double y) -> double {
    if (y <= ATN17_ARCH_Y0 + 1.2) return ATN17_ARCH_W;
    const double t = jsMin(1, (y - ATN17_ARCH_Y0 - 1.2) / (ATN17_ARCH_TOP - ATN17_ARCH_Y0 - 1.2));
    return ATN17_ARCH_W * std::pow(jsMax(0, 1 - std::pow(t, ATN17_ARCH_PW)), 0.7);
  };
  const double dy = 0.25;
  for (double y = ATN17_ARCH_Y0; y < ATN17_ARCH_TOP; y += dy) {  // worship.ts:2291
    const double w = aw(y + dy * 0.5);
    if (w < 0.05) continue;
    F(-w - 0.28, w + 0.28, y, y + dy, 0.04, cream, STU);
    F(-w, w, y, y + dy, 0.07, glass);
  }
  for (double s = -ATN17_ARCH_W + ATN17_BAR / 2; s < ATN17_ARCH_W; s += ATN17_BAR) {
    double top = ATN17_ARCH_Y0;
    while (top + dy < ATN17_ARCH_TOP && aw(top + dy * 0.5) > std::fabs(s)) top += dy;
    if (top > ATN17_ARCH_Y0 + 0.2) F(s - 0.05, s + 0.05, ATN17_ARCH_Y0, top, 0.11, cream, STU);
  }
  for (double y = ATN17_ARCH_Y0 + ATN17_BAR / 2; y < ATN17_ARCH_TOP - 0.4; y += ATN17_BAR) { const double w = aw(y); if (w > 0.1) F(-w, w, y - 0.05, y + 0.05, 0.11, cream, STU); }
  F(-ATN17_DOOR_W - 0.35, ATN17_DOOR_W + 0.35, 0, ATN17_DOOR_H + 0.3, 0.05, cream, STU);  // worship.ts:2309
  F(-ATN17_DOOR_W, ATN17_DOOR_W, 0, ATN17_DOOR_H, 0.1, wood);
  F(-ATN17_DOOR_W + 0.15, ATN17_DOOR_W - 0.15, ATN17_DOOR_H - 0.9, ATN17_DOOR_H - 0.15, 0.12, glass);
  F(-0.03, 0.03, 0, ATN17_DOOR_H - 0.9, 0.12, iron);
  F(-hw, hw, 0, 0.5, 0.03, hex("#7d3f2c"), BRK);
  const double rv0 = vc - hw - 0.6, rv1 = vc + hw + 0.6, du = ATN17_FENCE_D, uf = uF + fs * du;
  for (double v = rv0; v <= rv1 + 0.01; v += 0.2) bx(uf - 0.015, uf + 0.015, v - 0.012, v + 0.012, 0, ATN17_FENCE_H, iron, MET);
  bx(uf - 0.02, uf + 0.02, rv0, rv1, ATN17_FENCE_H - 0.06, ATN17_FENCE_H, iron, MET);
  bx(uf - 0.02, uf + 0.02, rv0, rv1, 0.12, 0.17, iron, MET);
}

// worship.ts:2341 templeAntoiniste19
inline void templeAntoiniste19(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb buff = hex("#c9a468"), cream = hex("#ebe3cd"), redbrick = hex("#9a4a35"), slate = hex("#4f5560"), glass = hex("#2b3036"),
            wood = hex("#2f4a40"), dark = hex("#3a3a3c"), plinth = hex("#a79c86");
  const double BRK = surfaceTag("brick"), STU = surfaceTag("stucco"), MET = surfaceTag("metal");
  using V = V3;
  const Ring wring = swOrientedRing(fit);  // worship.ts:2346-2350
  const int n = (int)wring.size();
  const double th0 = swMinAreaTheta(wring);
  double th = th0, bd = -INFINITY;  // worship.ts:2360
  for (int k = 0; k < 4; k++) {
    const double t = th0 + (k * M_PI) / 2, d = jsSin(t) * ATN19_STREET_X - jsCos(t) * ATN19_STREET_Z;
    if (d > bd) { bd = d; th = t; }
  }
  const double ct = jsCos(th), st = jsSin(th);
  RotQuad quad{out, ct, st};
  Ring ring;
  for (const P2& r : wring) ring.push_back({r.x * ct + r.z * st, -r.x * st + r.z * ct});
  const auto e0 = swExt4(ring);
  const double umin = e0[0], umax = e0[1], vmin = e0[2], vmax = e0[3];
  const double W = umax - umin, vc = (vmin + vmax) / 2;
  for (int i = 0; i < n; i++) {  // worship.ts:2381
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.05) continue;
    const V o = {(q.z - p.z) / L, 0, -(q.x - p.x) / L}; const double k = 0.05;
    quad({V{p.x, 0, p.z}, V{q.x, 0, q.z}, V{q.x, ATN19_EAVES, q.z}, V{p.x, ATN19_EAVES, p.z}}, o, buff, BRK);
    quad({V{p.x + o[0] * k, 0, p.z + o[2] * k}, V{q.x + o[0] * k, 0, q.z + o[2] * k}, V{q.x + o[0] * k, ATN19_PLINTH, q.z + o[2] * k}, V{p.x + o[0] * k, ATN19_PLINTH, p.z + o[2] * k}}, o, plinth, STU);
  }
  const double ov = 0.3, hv = (vmax - vmin) / 2 + ov;  // worship.ts:2390
  const double run = hv, rise = ATN19_RIDGE - ATN19_EAVES, ln = jsHypot({run, rise});
  for (const double sg : {-1.0, 1.0}) {
    quad({V{umin - ov, ATN19_EAVES - 0.15, vc + sg * hv}, V{umax + ov, ATN19_EAVES - 0.15, vc + sg * hv}, V{umax + ov, ATN19_RIDGE, vc}, V{umin - ov, ATN19_RIDGE, vc}}, V{0, run / ln, sg * rise / ln}, slate, MET);
  }
  for (const std::array<double, 2> uo : {std::array<double, 2>{umin, -1}, std::array<double, 2>{umax, 1}}) {
    const double u = uo[0], o = uo[1];
    quad({V{u, ATN19_EAVES, vmin}, V{u, ATN19_EAVES, vmax}, V{u, ATN19_RIDGE, vc}, V{u, ATN19_RIDGE, vc}}, V{o, 0, 0}, buff, BRK);
  }
  const double vF = vmin;  // worship.ts:2399
  auto F = [&](double u0, double u1, double y0, double y1, double d, const Rgb& col, double tag = 0) {
    quad({V{u0, y0, vF - d}, V{u1, y0, vF - d}, V{u1, y1, vF - d}, V{u0, y1, vF - d}}, V{0, 0, -1}, col, tag);
  };
  auto arch = [&](double cx, double w, double y0, double h, double d, const Rgb& col, double tag = 0) {
    const double r = w / 2, yb = y0 + h - r;
    F(cx - r, cx + r, y0, yb, d, col, tag);
    const int m = 10;
    for (int i = 0; i < m; i++) {
      const double x0 = -r + (2 * r * i) / m, x1 = -r + (2 * r * (i + 1)) / m, xm = std::fabs((x0 + x1) / 2);
      F(cx + x0, cx + x1, yb, yb + std::sqrt(jsMax(r * r - xm * xm, 0)), d, col, tag);
    }
  };
  const double bw = (W - ATN19_PIL_W) / ATN19_BAYS;  // worship.ts:2413
  auto bayC = [&](double b) -> double { return umin + ATN19_PIL_W / 2 + bw * (b + 0.5); };
  F(umin, umax, 0, ATN19_PLINTH, 0.06, plinth, STU);
  F(umin, umax, ATN19_PLINTH, ATN19_PLINTH + 0.2, 0.05, redbrick, BRK);
  F(umin, umax, ATN19_STRING_Y - 0.15, ATN19_STRING_Y + 0.15, 0.1, cream, STU);
  F(umin - 0.1, umax + 0.1, ATN19_EAVES - 0.45, ATN19_EAVES, 0.22, cream, STU);
  for (int b = 0; b <= (int)ATN19_BAYS; b++) {  // worship.ts:2421
    const double uc2 = umin + ATN19_PIL_W / 2 + bw * b;
    F(uc2 - ATN19_PIL_W / 2, uc2 + ATN19_PIL_W / 2, ATN19_PLINTH, ATN19_EAVES - 0.45, ATN19_PIL_D, cream, STU);
  }
  const int mid = (int)std::floor(ATN19_BAYS / 2);
  auto win = [&](double cx, double y0, double h, double w) {  // worship.ts:2426
    F(cx - w / 2 - 0.12, cx + w / 2 + 0.12, y0 - 0.12, y0 + h + 0.12, 0.05, cream, STU);
    F(cx - w / 2, cx + w / 2, y0, y0 + h, 0.09, glass);
    F(cx - 0.025, cx + 0.025, y0, y0 + h, 0.11, cream);
    F(cx - w / 2, cx + w / 2, y0 + h * 0.62, y0 + h * 0.62 + 0.05, 0.11, cream);
    F(cx - w / 2 - 0.2, cx + w / 2 + 0.2, y0 - 0.2, y0 - 0.1, 0.18, cream, STU);
  };
  for (int b = 0; b < (int)ATN19_BAYS; b++) {
    const double cx = bayC(b);
    if (b == mid) continue;
    const bool edge = b == 0 || b == (int)ATN19_BAYS - 1;
    const std::vector<double> lo = edge ? std::vector<double>{0} : std::vector<double>{-0.7, 0.7};
    for (const double dx : lo) win(cx + dx * 1.0, ATN19_WIN_LO_Y, ATN19_WIN_LO_H, edge ? ATN19_WIN_W : ATN19_WIN_W * 0.8);
    const std::vector<double> up = edge ? std::vector<double>{-0.5, 0.5} : std::vector<double>{-0.8, 0.8};
    for (const double dx : up) win(cx + dx, ATN19_WIN_UP_Y, ATN19_WIN_UP_H, ATN19_WIN_W * 0.72);
  }
  const double cx = bayC(mid);  // worship.ts:2441
  arch(cx, ATN19_DOOR_W + 1.0, 0, ATN19_DOOR_H + 0.5, 0.06, cream, STU);
  arch(cx, ATN19_DOOR_W + 0.7, 0, ATN19_DOOR_H + 0.35, 0.08, redbrick, BRK);
  arch(cx, ATN19_DOOR_W, 0, ATN19_DOOR_H, 0.12, wood);
  const double dyb = ATN19_DOOR_H - ATN19_DOOR_W / 2;
  F(cx - ATN19_DOOR_W / 2, cx + ATN19_DOOR_W / 2, dyb - 0.08, dyb, 0.15, dark);
  F(cx - 0.03, cx + 0.03, 0, dyb, 0.15, dark);
  F(cx - ATN19_SIGN_W / 2, cx + ATN19_SIGN_W / 2, ATN19_SIGN_Y, ATN19_SIGN_Y + 0.5, 0.11, cream, STU);
  F(cx - ATN19_SIGN_W / 2 + 0.2, cx + ATN19_SIGN_W / 2 - 0.2, ATN19_SIGN_Y + 0.17, ATN19_SIGN_Y + 0.33, 0.13, dark);
  for (const double dx : {-1.15, 0.0, 1.15}) win(cx + dx, ATN19_WIN_UP_Y + 0.5, ATN19_WIN_UP_H - 0.2, ATN19_WIN_W * 0.7);
  const double aw = bw * 1.1;  // worship.ts:2455
  for (const std::array<double, 2> uo : {std::array<double, 2>{cx - aw / 2, -1}, std::array<double, 2>{cx + aw / 2, 1}}) {
    const double u = uo[0], o = uo[1];
    quad({V{u, ATN19_EAVES, vF}, V{u, ATN19_EAVES, vF + 0.5}, V{u, ATN19_ATTIC, vF + 0.5}, V{u, ATN19_ATTIC, vF}}, V{o, 0, 0}, cream, STU);
  }
  F(cx - aw / 2, cx + aw / 2, ATN19_EAVES, ATN19_ATTIC, 0.18, cream, STU);
  quad({V{cx - aw / 2, ATN19_ATTIC, vF - 0.18}, V{cx + aw / 2, ATN19_ATTIC, vF - 0.18}, V{cx + aw / 2, ATN19_ATTIC, vF + 0.5}, V{cx - aw / 2, ATN19_ATTIC, vF + 0.5}}, V{0, 1, 0}, cream, STU);
  F(cx - aw / 2 + 0.3, cx + aw / 2 - 0.3, ATN19_EAVES + 0.3, ATN19_ATTIC - 0.3, 0.2, buff, BRK);
}
}  // namespace geo
