// lmT6: paris/chapelle-pere-lachaise.ts (chapellePereLachaise, tombeThiers, mausoleePereLachaise: temple()). `// chapelle-pere-lachaise.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"

namespace geo {
namespace lmt6 {
namespace pere_ts {
// chapelle-pere-lachaise.ts:23
struct TempleP {
  double FRONT[2]; double PLINTH, PLINTH_OUT, WALL, PIL_W, PIL_OUT;
  double ARCH, FRIEZE, PANELS, CORNICE, CORN_OUT, DENTIL;
  double PED_RISE, RAKE, ROOF_OUT, DOOR_W, DOOR_H, DOOR_FRAME;
  double HEAD_H, HEAD_OUT, STEPS, RISER, TREAD, STEP_W;
  double CROSS_H, CROSS_ARM, CROSS_T;
  bool attic; double ATTIC;
  bool ARCHED; double COLS, COL_R;
  bool SHORT_FRONT;
};
// chapelle-pere-lachaise.ts:41
inline TempleP CHAPEL() {
  TempleP p{};
  p.FRONT[0] = 0; p.FRONT[1] = -1; p.PLINTH = 0.7; p.PLINTH_OUT = 0.12; p.WALL = 9.0; p.PIL_W = 1.0; p.PIL_OUT = 0.14;
  p.ARCH = 0.55; p.FRIEZE = 0.95; p.PANELS = 5; p.CORNICE = 0.5; p.CORN_OUT = 0.45; p.DENTIL = 0.16;
  p.PED_RISE = 2.5; p.RAKE = 0.42; p.ROOF_OUT = 0.25; p.DOOR_W = 2.5; p.DOOR_H = 5.4; p.DOOR_FRAME = 0.32;
  p.HEAD_H = 0.45; p.HEAD_OUT = 0.35; p.STEPS = 3; p.RISER = 0.17; p.TREAD = 0.42; p.STEP_W = 6.2;
  p.CROSS_H = 1.9; p.CROSS_ARM = 0.95; p.CROSS_T = 0.16;
  p.attic = false; p.ATTIC = 0; p.ARCHED = false; p.COLS = 0; p.COL_R = 0; p.SHORT_FRONT = false;
  return p;
}
// chapelle-pere-lachaise.ts:79
inline TempleP THIERS() {
  TempleP p = CHAPEL();
  p.PLINTH = 1.2; p.PLINTH_OUT = 0.15; p.WALL = 6.6; p.PIL_W = 1.1; p.ARCH = 0.6; p.FRIEZE = 0.8; p.PANELS = 0; p.CORNICE = 0.6; p.CORN_OUT = 0.5;
  p.DENTIL = 0.18; p.DOOR_W = 3.0; p.DOOR_H = 5.6; p.DOOR_FRAME = 0.4; p.HEAD_H = 0; p.STEPS = 4; p.RISER = 0.2; p.TREAD = 0.4; p.STEP_W = 6;
  p.CROSS_H = 0; p.attic = true; p.ATTIC = 1.8; p.ARCHED = true; p.COLS = 4; p.COL_R = 0.38;
  return p;
}
// chapelle-pere-lachaise.ts:92
inline TempleP TOMB() {
  TempleP p = CHAPEL();
  p.PLINTH = 0.35; p.PLINTH_OUT = 0.08; p.WALL = 2.6; p.PIL_W = 0.4; p.PIL_OUT = 0.06; p.ARCH = 0.22; p.FRIEZE = 0.3; p.PANELS = 0;
  p.CORNICE = 0.22; p.CORN_OUT = 0.18; p.DENTIL = 0.06; p.PED_RISE = 0.9; p.RAKE = 0.18; p.ROOF_OUT = 0.08; p.DOOR_W = 1.0; p.DOOR_H = 2.1;
  p.DOOR_FRAME = 0.15; p.HEAD_H = 0.15; p.HEAD_OUT = 0.12; p.STEPS = 1; p.RISER = 0.15; p.TREAD = 0.35; p.STEP_W = 1.6; p.CROSS_H = 0.8;
  p.CROSS_ARM = 0.45; p.CROSS_T = 0.08; p.SHORT_FRONT = true;
  return p;
}

using V3 = std::array<double, 3>;
// chapelle-pere-lachaise.ts:105
inline void temple(MeshBuilder& out, const Fit& fit, const TempleP& P) {
  const Rgb lime = hex("#ddd3bc"), limeL = hex("#e8dfca"), limeD = hex("#c4baa2"), plinthC = hex("#bdb39d"),
    roofC = hex("#7b8085"), door = hex("#33433c"), doorD = hex("#26312c"), iron = hex("#2e2f31"), step = hex("#c8bfa9");
  const double ASH = surfaceTag("ashlar"), STU = surfaceTag("stucco"), MET = surfaceTag("metal"), TIL = surfaceTag("tile");
  Ring r0;
  if (fit.ring) r0 = *fit.ring; else r0 = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double area = 0;
  for (size_t i = 0; i < r0.size(); i++) { const P2& p = r0[i]; const P2& q = r0[(i + 1) % r0.size()]; area += p.x * q.z - q.x * p.z; }
  const Ring ring = area < 0 ? Ring(r0.rbegin(), r0.rend()) : r0;
  const size_t n = ring.size();
  const double fl = jsHypot({P.FRONT[0], P.FRONT[1]});  // chapelle-pere-lachaise.ts:116
  size_t fi = 0;
  double fb = -INFINITY, longest = 0;
  for (size_t i = 0; i < n; i++) longest = jsMax(longest, jsHypot({ring[(i + 1) % n].x - ring[i].x, ring[(i + 1) % n].z - ring[i].z}));
  for (size_t i = 0; i < n; i++) {
    const P2 p = ring[i], q = ring[(i + 1) % n];
    double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L == 0) L = 1;
    const double dot = ((q.z - p.z) * P.FRONT[0] - (q.x - p.x) * P.FRONT[1]) / (L * fl);
    const double s = P.SHORT_FRONT ? (L < longest * 0.8 ? 10 + dot : dot - 10) : (dot > 0.5 ? L * dot : -1);
    if (s > fb) { fb = s; fi = i; }
  }
  const P2 pF = ring[fi], qF = ring[(fi + 1) % n];
  const double LF = jsHypot({qF.x - pF.x, qF.z - pF.z});
  const double ex = (qF.x - pF.x) / LF, ez = (qF.z - pF.z) / LF, nx = ez, nz = -ex;
  double umin = INFINITY, umax = -INFINITY, dmin = INFINITY;  // chapelle-pere-lachaise.ts:132
  const double mx = (pF.x + qF.x) / 2, mz = (pF.z + qF.z) / 2;
  for (const P2& p : ring) {
    const double u = (p.x - mx) * ex + (p.z - mz) * ez, d = (p.x - mx) * nx + (p.z - mz) * nz;
    umin = jsMin(umin, u); umax = jsMax(umax, u); dmin = jsMin(dmin, d);
  }
  const double uc = (umin + umax) / 2, hw = (umax - umin) / 2, D = -dmin;
  auto W = [&](double u, double y, double d) -> V3 { return {mx + ex * (u + uc) + nx * d, y, mz + ez * (u + uc) + nz * d}; };  // chapelle-pere-lachaise.ts:139
  auto quad = [&](std::array<V3, 4> p, const V3& o, const Rgb& col, double tag) {  // chapelle-pere-lachaise.ts:140
    const double ux = p[1][0] - p[0][0], uy = p[1][1] - p[0][1], uz = p[1][2] - p[0][2];
    const double vx = p[2][0] - p[0][0], vy = p[2][1] - p[0][1], vz = p[2][2] - p[0][2];
    const V3 c = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
    const std::array<V3, 4> pts = c[0] * o[0] + c[1] * o[1] + c[2] * o[2] > 0 ? std::array<V3, 4>{p[3], p[2], p[1], p[0]} : p;
    out.quad(pts, o, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, col, tag);
  };
  const V3 along = {ex, 0, ez}, outward = {nx, 0, nz}, up = {0, 1, 0};
  auto neg = [](const V3& v) -> V3 { return {-v[0], -v[1], -v[2]}; };
  auto boxF = [&](double u0, double u1, double y0, double y1, double d0, double d1, const Rgb& col, double tag) {  // chapelle-pere-lachaise.ts:150
    quad({W(u0, y0, d1), W(u1, y0, d1), W(u1, y1, d1), W(u0, y1, d1)}, outward, col, tag);
    quad({W(u0, y0, d0), W(u1, y0, d0), W(u1, y1, d0), W(u0, y1, d0)}, neg(outward), col, tag);
    quad({W(u1, y0, d0), W(u1, y0, d1), W(u1, y1, d1), W(u1, y1, d0)}, along, col, tag);
    quad({W(u0, y0, d0), W(u0, y0, d1), W(u0, y1, d1), W(u0, y1, d0)}, neg(along), col, tag);
    quad({W(u0, y1, d0), W(u1, y1, d0), W(u1, y1, d1), W(u0, y1, d1)}, up, col, tag);
  };
  auto band = [&](double y0, double y1, double o, const Rgb& col, double tag) { boxF(-hw - o, hw + o, y0, y1, -D - o, o, col, tag); };  // chapelle-pere-lachaise.ts:158
  const double g = jsMax(0, fit.grade ? *fit.grade : 0);  // chapelle-pere-lachaise.ts:159
  const double yP = g + P.PLINTH, yW = yP + P.WALL;
  const double yA = yW + P.ARCH, yF = yA + P.FRIEZE, yE = yF + P.CORNICE;
  band(0, yP, P.PLINTH_OUT, plinthC, ASH);  // chapelle-pere-lachaise.ts:163
  band(yP, yW, 0, lime, ASH);
  for (double su : {-1.0, 1.0}) {  // chapelle-pere-lachaise.ts:166
    for (double dd : {0.0, -D}) {
      const double u0 = su < 0 ? -hw - P.PIL_OUT : hw - P.PIL_W, u1 = su < 0 ? -hw + P.PIL_W : hw + P.PIL_OUT;
      const double d0 = dd == 0 ? -P.PIL_W : -D - P.PIL_OUT, d1 = dd == 0 ? P.PIL_OUT : -D + P.PIL_W;
      boxF(u0, u1, yP, yW, d0, d1, limeL, STU);
    }
  }
  band(yW, yA, P.PIL_OUT, limeL, STU);  // chapelle-pere-lachaise.ts:174
  band(yA, yF, P.PIL_OUT * 0.6, lime, STU);
  auto panel = [&](double u0, double u1, double d, const V3& face, bool side) {  // chapelle-pere-lachaise.ts:177
    const double y0 = yA + 0.18, y1 = yF - 0.18;
    if (side) quad({W(u0, y0, d), W(u0, y1, d), W(u0, y1, d + (u1 - u0)), W(u0, y0, d + (u1 - u0))}, face, limeD, STU);
    else quad({W(u0, y0, d), W(u1, y0, d), W(u1, y1, d), W(u0, y1, d)}, face, limeD, STU);
  };
  const double pitch = (2 * hw) / jsMax(1, P.PANELS), pw = pitch * 0.62;
  const double fo = P.PIL_OUT * 0.6 + 0.01;
  for (double k = 0; k < P.PANELS; k++) {  // chapelle-pere-lachaise.ts:183
    const double u = -hw + pitch * (k + 0.5);
    panel(u - pw / 2, u + pw / 2, fo, outward, false);
    panel(u - pw / 2, u + pw / 2, -D - fo, neg(outward), false);
  }
  const double sideN = P.PANELS > 0 ? jsMax(1, jsRound(D / pitch)) : 0, sp = D / jsMax(1, sideN);  // chapelle-pere-lachaise.ts:188
  for (double k = 0; k < sideN; k++) {
    const double d = -D + sp * (k + 0.5);
    panel(hw + fo, hw + fo, d - pw / 2, along, true);
    panel(-hw - fo, -hw - fo, d - pw / 2, neg(along), true);
  }
  band(yF, yF + P.DENTIL, P.PIL_OUT + 0.12, limeD, STU);  // chapelle-pere-lachaise.ts:194
  band(yF + P.DENTIL, yE, P.CORN_OUT, limeL, STU);
  const double colD = P.COL_R + 0.3;  // chapelle-pere-lachaise.ts:197
  if (P.COLS > 0) {
    for (double k = 0; k < P.COLS / 2; k++) {
      for (double s : {-1.0, 1.0}) {
        const double u = s * (hw - P.PIL_W * 0.5 - k * P.COL_R * 2.8);
        const V3 xyz = W(u, 0, colD);
        const double x = xyz[0], z = xyz[2];
        boxF(u - P.COL_R * 1.2, u + P.COL_R * 1.2, yP, yP + 0.35, colD - P.COL_R * 1.2, colD + P.COL_R * 1.2, limeL, STU);
        prism(out, x, z, yP + 0.35, yW - 0.45, P.COL_R, 12, lime, STU);
        boxF(u - P.COL_R * 1.25, u + P.COL_R * 1.25, yW - 0.45, yW, colD - P.COL_R * 1.25, colD + P.COL_R * 1.25, limeL, STU);
      }
    }
    boxF(-hw - P.PIL_OUT, hw + P.PIL_OUT, yW, yF, 0, colD + P.COL_R * 1.3, limeL, STU);
    boxF(-hw - P.CORN_OUT, hw + P.CORN_OUT, yF, yE, 0, colD + P.COL_R * 1.3 + P.CORN_OUT - P.PIL_OUT, limeL, STU);
  }
  const double ro = P.CORN_OUT + P.ROOF_OUT;  // chapelle-pere-lachaise.ts:211
  double yR = yE + P.PED_RISE;
  if (P.attic) {  // chapelle-pere-lachaise.ts:213
    const double front = P.COLS > 0 ? colD + P.COL_R * 1.3 : 0;
    boxF(-hw, hw, yE, yE + P.ATTIC, -D, front * 0.6, lime, STU);
    boxF(-hw, hw, yE + P.ATTIC, yE + P.ATTIC + 0.25, -D - 0.15, front * 0.6 + 0.15, limeL, STU);
    yR = yE + P.ATTIC + 0.25 + P.ATTIC * 0.5;
    boxF(-hw * 0.42, hw * 0.42, yE + P.ATTIC + 0.25, yR, -D * 0.6, front * 0.6, lime, STU);
    boxF(-hw * 0.42 - 0.1, hw * 0.42 + 0.1, yR, yR + 0.2, -D * 0.6 - 0.1, front * 0.6 + 0.1, limeL, STU);
    yR += 0.2;
  } else {
    auto slopeN = [&](double s) -> V3 { const double l = jsHypot({P.PED_RISE, hw + ro}); return {ex * s * P.PED_RISE / l, (hw + ro) / l, ez * s * P.PED_RISE / l}; };  // chapelle-pere-lachaise.ts:225
    for (double s : {-1.0, 1.0}) quad({W(s * (hw + ro), yE, -D - ro), W(s * (hw + ro), yE, 0), W(0, yR, 0), W(0, yR, -D - ro)}, slopeN(s), roofC, TIL);
    const double planes[2] = {P.CORN_OUT * 0.5, -D - P.CORN_OUT * 0.5};
    for (int pi = 0; pi < 2; pi++) {  // chapelle-pere-lachaise.ts:229
      const double dPlane = planes[pi];
      const V3 face = pi == 0 ? outward : neg(outward);
      const double w0 = hw + P.CORN_OUT * 0.5;
      quad({W(-w0, yE, dPlane), W(w0, yE, dPlane), W(0, yR, dPlane), W(0, yR, dPlane)}, face, lime, STU);
      const double sgn = dPlane > 0 ? 1 : -1, dr = dPlane + sgn * P.RAKE * 0.6;
      const double t = P.RAKE, k = P.PED_RISE / (hw + ro);
      for (double s : {-1.0, 1.0}) {
        const V3 a0 = W(s * (hw + ro), yE, dr), a1 = W(0, yR, dr), b1 = W(0, yR - t, dr), b0 = W(s * (hw + ro - t / k), yE, dr);
        quad({a0, a1, b1, b0}, face, limeL, STU);
        quad({a0, a1, W(0, yR, dPlane), W(s * (hw + ro), yE, dPlane)}, slopeN(s), limeL, STU);
        quad({b0, b1, W(0, yR - t, dPlane), W(s * (hw + ro - t / k), yE, dPlane)}, neg(slopeN(s)), limeD, STU);
      }
    }
  }
  const double dF = 0.02, dw = P.DOOR_W / 2, yS = yP + P.DOOR_H - (P.ARCHED ? dw : 0), dd = 0.1 + dF;  // chapelle-pere-lachaise.ts:246
  boxF(-dw - P.DOOR_FRAME, dw + P.DOOR_FRAME, yP - 0.02, yP + P.DOOR_H + P.DOOR_FRAME, 0, 0.1, limeL, STU);
  quad({W(-dw, yP, dd), W(dw, yP, dd), W(dw, yS, dd), W(-dw, yS, dd)}, outward, door, MET);
  if (P.ARCHED) {
    const int N = 8;
    for (int i = 0; i < N; i++) {
      const double a0 = (M_PI * i) / N, a1 = (M_PI * (i + 1)) / N;
      quad({W(0, yS, dd), W(dw * jsCos(a0), yS + dw * jsSin(a0), dd), W(dw * jsCos(a1), yS + dw * jsSin(a1), dd), W(0, yS, dd)}, outward, door, MET);
    }
  }
  const double ph = (yS - yP) / 5.4;  // chapelle-pere-lachaise.ts:257
  for (double s : {-1.0, 1.0}) {
    const double ys[2][2] = {{0.5, 2.3}, {2.7, 5.0}};
    for (const auto& yy : ys) {
      const double y0 = yy[0], y1 = yy[1];
      const double u0 = s < 0 ? -dw + 0.2 * jsMin(1, dw) : 0.12, u1 = s < 0 ? -0.12 : dw - 0.2 * jsMin(1, dw);
      quad({W(u0, yP + y0 * ph, dd + dF), W(u1, yP + y0 * ph, dd + dF), W(u1, yP + y1 * ph, dd + dF), W(u0, yP + y1 * ph, dd + dF)}, outward, doorD, MET);
    }
  }
  if (P.HEAD_H > 0) {  // chapelle-pere-lachaise.ts:264
    const double yH = yP + P.DOOR_H + P.DOOR_FRAME;
    boxF(-dw - P.DOOR_FRAME - 0.15, dw + P.DOOR_FRAME + 0.15, yH + 0.15, yH + 0.15 + P.HEAD_H, 0, P.HEAD_OUT, limeL, STU);
    boxF(-dw - P.DOOR_FRAME, dw + P.DOOR_FRAME, yH, yH + 0.15, 0, 0.16, limeD, STU);
  }
  for (double k = 0; k < P.STEPS; k++) {  // chapelle-pere-lachaise.ts:269
    const double y1 = yP - k * P.RISER;
    boxF(-P.STEP_W / 2, P.STEP_W / 2, jsMin(g, y1 - P.RISER) - 0.3, y1, 0, P.PLINTH_OUT + P.TREAD * (k + 1) + (P.COLS > 0 ? colD + P.COL_R : 0), step, ASH);
  }
  if (P.CROSS_H > 0) {  // chapelle-pere-lachaise.ts:273
    const double dC = P.attic ? -D * 0.2 : P.CORN_OUT * 0.5, bs = jsMin(0.35, P.CROSS_ARM * 0.4);
    boxF(-bs, bs, yR - 0.2, yR + bs, dC - bs, dC + bs * 0.7, limeL, STU);
    boxF(-P.CROSS_T / 2, P.CROSS_T / 2, yR + bs, yR + bs + P.CROSS_H, dC - P.CROSS_T / 2, dC + P.CROSS_T / 2, iron, MET);
    const double yX = yR + bs + P.CROSS_H * 0.68;
    boxF(-P.CROSS_ARM / 2, P.CROSS_ARM / 2, yX, yX + P.CROSS_T, dC - P.CROSS_T / 2, dC + P.CROSS_T / 2, iron, MET);
  }
}
}  // namespace pere_ts

// chapelle-pere-lachaise.ts:98
inline void chapellePereLachaise(MeshBuilder& out, const Fit& fit) { pere_ts::temple(out, fit, pere_ts::CHAPEL()); }
inline void tombeThiers(MeshBuilder& out, const Fit& fit) { pere_ts::temple(out, fit, pere_ts::THIERS()); }
inline void mausoleePereLachaise(MeshBuilder& out, const Fit& fit) { pere_ts::temple(out, fit, pere_ts::TOMB()); }

inline bool pereHas(const std::string& k) { return k == "chapellePereLachaise" || k == "tombeThiers" || k == "mausoleePereLachaise"; }
inline bool pereBuild(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "chapellePereLachaise") chapellePereLachaise(out, fit); else if (k == "tombeThiers") tombeThiers(out, fit); else if (k == "mausoleePereLachaise") mausoleePereLachaise(out, fit);
  else return false;
  return true;
}
}  // namespace lmt6
}  // namespace geo
