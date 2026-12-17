// landmarks/paris/worship.ts — cathedraleArmenienne (:1616). Line-by-line; `// worship.ts:N`.
#pragma once
#include "paris_worship_g.hpp"

namespace geo {
namespace worship_more_ts {
// worship.ts:1585-1615 constants (ARM_*)
constexpr double ARM_H_WING = 6.0, ARM_H_NAVE = 8.8, ARM_H_RIDGE = 11.6, ARM_Q_GABLE0 = 7.1, ARM_Q_GABLE1 = 13.8, ARM_FRONT_SET = 2.1,
                 ARM_NAVE_BACK = 0.4, ARM_PORCH_W = 3.6, ARM_PORCH_OUT = 1.9, ARM_COL_R = 0.3, ARM_COL_H = 4.1, ARM_DOOR_W = 1.5, ARM_DOOR_H = 3.1,
                 ARM_LOGGIA_W = 2.7, ARM_LOGGIA_Y0 = 6.4, ARM_LOGGIA_Y1 = 8.5, ARM_LOGGIA_TOP = 9.9, ARM_TOWER_Q = 8.4, ARM_TOWER_T = 6.6,
                 ARM_TOWER_R = 1.95, ARM_DRUM_Y0 = 8.8, ARM_DRUM_Y1 = 13.3, ARM_CONE_TOP = 17.6, ARM_FENCE_OUT = 1.0, ARM_FENCE_H = 1.45,
                 ARM_FENCE_POST = 1.5, ARM_NEAR_END = 7;
}  // namespace worship_more_ts

// worship.ts:1616 cathedraleArmenienne
inline void cathedraleArmenienne(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb stone = hex("#d9c7a1"), stoneD = hex("#c3ae84"), carve = hex("#cdb88e"), granite = hex("#4f4a4d"), dark = hex("#2a2623"),
            slate = hex("#5d6268"), patina = hex("#5f9a86"), gold = hex("#d9b13a"), iron = hex("#26262a"), wingRoof = hex("#6a8a7c");
  const double MET = surfaceTag("metal"), CON = surfaceTag("concrete");
  using V = V3;
  const Ring ring = swOrientedRing(fit);  // worship.ts:1620
  const int n = (int)ring.size();
  OutQuad quad{out};
  double c4 = 0, s4 = 0;  // worship.ts:1635
  for (int i = 0; i < n; i++) {
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n];
    const double a = jsAtan2(q.z - p.z, q.x - p.x), L = jsHypot({q.x - p.x, q.z - p.z});
    c4 += L * jsCos(4 * a); s4 += L * jsSin(4 * a);
  }
  const double th = jsAtan2(s4, c4) / 4;
  double dx = jsCos(th), dz = jsSin(th);
  auto ext = [&](double ax, double az) -> std::array<double, 2> {
    double lo = 1e9, hi = -1e9;
    for (const P2& r : ring) { const double v = r.x * ax + r.z * az; lo = jsMin(lo, v); hi = jsMax(hi, v); }
    return {lo, hi};
  };
  {
    const auto ab = ext(dx, dz), bb = ext(-dz, dx);
    if (bb[1] - bb[0] > ab[1] - ab[0]) { const double t = dx; dx = -dz; dz = t; }
  }
  double px = -dz, pz = dx;  // worship.ts:1642
  auto width = [&](double sgn) -> double {
    const auto t01 = ext(dx, dz); const double tt = sgn > 0 ? t01[1] : t01[0];
    double lo = 1e9, hi = -1e9;
    for (const P2& r : ring) { const double t = r.x * dx + r.z * dz, s = r.x * px + r.z * pz; if (std::fabs(t - tt) < ARM_NEAR_END) { lo = jsMin(lo, s); hi = jsMax(hi, s); } }
    return hi - lo;
  };
  if (width(1) > width(-1)) { dx = -dx; dz = -dz; px = -px; pz = -pz; }
  double tFront = 1e9, sAtFront = 0;  // worship.ts:1649
  for (const P2& r : ring) { const double t = r.x * dx + r.z * dz; if (t < tFront) { tFront = t; sAtFront = r.x * px + r.z * pz; } }
  auto sls = ext(px, pz);
  double sLo = sls[0], sHi = sls[1];
  if (sAtFront < (sLo + sHi) / 2) { px = -px; pz = -pz; sls = ext(px, pz); sLo = sls[0]; sHi = sls[1]; }
  const double tBack = ext(dx, dz)[1];
  const double tF = tFront + ARM_FRONT_SET, W = sHi - sLo;
  auto X = [&](double q, double t) -> double { return px * (sHi - q) + dx * (tF + t); };  // worship.ts:1656
  auto Z = [&](double q, double t) -> double { return pz * (sHi - q) + dz * (tF + t); };
  auto Pq = [&](double q, double y, double t) -> V { return {X(q, t), y, Z(q, t)}; };
  const V oFront = {-dx, 0, -dz}, oQ = {-px, 0, -pz};
  auto neg = [](const V& o) -> V { return {-o[0], 0, -o[2]}; };
  auto Fq = [&](double q0, double q1, double y0, double y1, double t, const Rgb& col, double tag) {  // worship.ts:1662
    quad({Pq(q0, y0, t), Pq(q1, y0, t), Pq(q1, y1, t), Pq(q0, y1, t)}, oFront, col, tag);
  };
  auto archQ = [&](double qc, double y0, double w, double h, double t, const Rgb& col, double tag) {  // worship.ts:1664
    const double r = w / 2, yb = y0 + h - r;
    Fq(qc - r, qc + r, y0, yb, t, col, tag);
    const int m = 6;
    for (int i = 0; i < m; i++) {
      const double a = -r + (2 * r * i) / m, b = -r + (2 * r * (i + 1)) / m, xm = std::fabs((a + b) / 2);
      Fq(qc + a, qc + b, yb, yb + std::sqrt(jsMax(r * r - xm * xm, 0)), t, col, tag);
    }
  };
  auto discQ = [&](double qc, double yc, double t, double r, const Rgb& col, double tag) {  // worship.ts:1673
    const int m = 10;
    for (int i = 0; i < m; i++) {
      const double a0 = ((double)i / m) * M_PI * 2, a1 = ((double)(i + 1) / m) * M_PI * 2;
      const V A = Pq(qc, yc, t), B = Pq(qc + jsCos(a0) * r, yc + jsSin(a0) * r, t), C = Pq(qc + jsCos(a1) * r, yc + jsSin(a1) * r, t);
      quad({A, B, C, C}, oFront, col, tag);
    }
  };
  auto boxQ = [&](double q0, double q1, double t0, double t1, double y0, double y1, const Rgb& col, double tag) {  // worship.ts:1681
    quad({Pq(q0, y0, t0), Pq(q1, y0, t0), Pq(q1, y1, t0), Pq(q0, y1, t0)}, oFront, col, tag);
    quad({Pq(q0, y0, t1), Pq(q1, y0, t1), Pq(q1, y1, t1), Pq(q0, y1, t1)}, neg(oFront), col, tag);
    quad({Pq(q0, y0, t0), Pq(q0, y0, t1), Pq(q0, y1, t1), Pq(q0, y1, t0)}, neg(oQ), col, tag);
    quad({Pq(q1, y0, t0), Pq(q1, y0, t1), Pq(q1, y1, t1), Pq(q1, y1, t0)}, oQ, col, tag);
    quad({Pq(q0, y1, t0), Pq(q1, y1, t0), Pq(q1, y1, t1), Pq(q0, y1, t1)}, {0, 1, 0}, col, tag);
  };
  for (int i = 0; i < n; i++) {  // worship.ts:1689
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n];
    const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.05) continue;
    const V o = {(q.z - p.z) / L, 0, -(q.x - p.x) / L}; const double k = 0.14;
    quad({{{p.x, 0, p.z}, {q.x, 0, q.z}, {q.x, ARM_H_WING, q.z}, {p.x, ARM_H_WING, p.z}}}, o, stone, 0);
    quad({{{p.x + o[0] * k, ARM_H_WING - 0.4, p.z + o[2] * k}, {q.x + o[0] * k, ARM_H_WING - 0.4, q.z + o[2] * k}, {q.x + o[0] * k, ARM_H_WING + 0.08, q.z + o[2] * k}, {p.x + o[0] * k, ARM_H_WING + 0.08, p.z + o[2] * k}}}, o, stoneD, CON);
  }
  capPolygon(out, ring, ARM_H_WING + 0.08, wingRoof, MET);  // worship.ts:1696
  Fq(0, W, 0, 0.55, 0.05, stoneD, CON);
  Fq(0.2, W, 3.9, 4.25, 0.07, carve, CON);
  for (double q = 2.6; q < W - 0.4; q += 0.9) if (q < ARM_Q_GABLE0 - 0.5 || q > ARM_Q_GABLE1 + 0.5) Fq(q, q + 0.45, 4.3, 4.9, 0.09, stoneD, CON);
  for (const double qc : {3.6, 16.2}) if (qc < W - 0.5) Fq(qc - 0.22, qc + 0.22, 3.0, 4.1, 0.06, dark, 0);
  boxQ(0.1, 2.2, -0.2, 1.7, ARM_H_WING, ARM_H_WING + 0.9, carve, CON);  // worship.ts:1704
  prism(out, X(1.15, 0.7), Z(1.15, 0.7), ARM_H_WING + 0.9, ARM_H_WING + 1.9, 0.55, 8, stone, 0, 0.3);
  const double depth = jsMax(4, tBack - tF - ARM_NAVE_BACK);  // worship.ts:1708
  const double qa = ARM_Q_GABLE0, qb = jsMin(ARM_Q_GABLE1, W - 0.3), qm = (qa + qb) / 2;
  {
    const std::array<std::pair<double, V>, 2> sides = {{{qa, neg(oQ)}, {qb, oQ}}};
    for (const auto& qo : sides) quad({Pq(qo.first, 0, 0), Pq(qo.first, 0, depth), Pq(qo.first, ARM_H_NAVE, depth), Pq(qo.first, ARM_H_NAVE, 0)}, qo.second, stone, 0);
  }
  quad({Pq(qa, 0, depth), Pq(qb, 0, depth), Pq(qb, ARM_H_NAVE, depth), Pq(qa, ARM_H_NAVE, depth)}, neg(oFront), stone, 0);
  Fq(qa, qb, ARM_H_WING, ARM_H_NAVE, 0.02, stone, 0);  // worship.ts:1715
  quad({Pq(qa, ARM_H_NAVE, 0.02), Pq(qb, ARM_H_NAVE, 0.02), Pq(qm, ARM_H_RIDGE, 0.02), Pq(qm, ARM_H_RIDGE, 0.02)}, oFront, stone, 0);
  quad({Pq(qa, ARM_H_NAVE, depth), Pq(qb, ARM_H_NAVE, depth), Pq(qm, ARM_H_RIDGE, depth), Pq(qm, ARM_H_RIDGE, depth)}, neg(oFront), stone, 0);
  {
    const std::array<std::pair<double, V>, 2> sides = {{{qa, neg(oQ)}, {qb, oQ}}};
    for (const auto& qo : sides) {  // worship.ts:1718
      const double q0 = qo.first; const V& o = qo.second;
      const double sl = jsHypot({qm - q0, ARM_H_RIDGE - ARM_H_NAVE});
      const V ro = {o[0] * (ARM_H_RIDGE - ARM_H_NAVE) / sl, (qm - q0 != 0 ? std::fabs(qm - q0) / sl : 1), o[2] * (ARM_H_RIDGE - ARM_H_NAVE) / sl};
      quad({Pq(q0, ARM_H_NAVE, 0), Pq(q0, ARM_H_NAVE, depth), Pq(qm, ARM_H_RIDGE, depth), Pq(qm, ARM_H_RIDGE, 0)}, ro, slate, MET);
      quad({Pq(q0, ARM_H_NAVE - 0.25, -0.12), Pq(q0 + (qm - q0) * 0.5, ARM_H_NAVE + (ARM_H_RIDGE - ARM_H_NAVE) * 0.5 - 0.25, -0.12), Pq(q0 + (qm - q0) * 0.5, ARM_H_NAVE + (ARM_H_RIDGE - ARM_H_NAVE) * 0.5 + 0.1, -0.12), Pq(q0, ARM_H_NAVE + 0.1, -0.12)}, oFront, carve, CON);
    }
  }
  Fq(qa - 0.12, qb + 0.12, ARM_H_NAVE - 0.3, ARM_H_NAVE + 0.05, -0.1, carve, CON);  // worship.ts:1724
  for (double t = 2.6; t < jsMin(depth - 1, 9); t += 1.15) {  // worship.ts:1726
    const double w = 0.5, y0 = ARM_H_WING + 0.6, y1 = ARM_H_NAVE - 0.4;
    quad({Pq(qa - 0.02, y0, t), Pq(qa - 0.02, y0, t + w), Pq(qa - 0.02, y1, t + w), Pq(qa - 0.02, y1, t)}, neg(oQ), dark, 0);
  }
  const double pc = qm - 0.5, pa = pc - ARM_PORCH_W / 2, pb = pc + ARM_PORCH_W / 2;  // worship.ts:1731
  archQ(pc, 0, ARM_PORCH_W - 0.4, ARM_COL_H + 0.1, 0.06, carve, CON);
  archQ(pc, 0.0, ARM_DOOR_W + 1.4, ARM_DOOR_H + 1.5, 0.1, stoneD, CON);
  archQ(pc, 0.0, ARM_DOOR_W, ARM_DOOR_H, 0.14, dark, 0);
  for (const double qc : {pa + 0.15, pb - 0.15}) {  // worship.ts:1735
    prism(out, X(qc, -ARM_PORCH_OUT), Z(qc, -ARM_PORCH_OUT), 0.35, ARM_COL_H, ARM_COL_R, 10, granite, 0);
    prism(out, X(qc, -ARM_PORCH_OUT), Z(qc, -ARM_PORCH_OUT), 0, 0.35, ARM_COL_R + 0.25, 8, carve, CON);
    prism(out, X(qc, -ARM_PORCH_OUT), Z(qc, -ARM_PORCH_OUT), ARM_COL_H, ARM_COL_H + 0.4, ARM_COL_R + 0.22, 8, carve, CON);
  }
  boxQ(pa - 0.3, pb + 0.3, -ARM_PORCH_OUT - 0.3, 0.0, ARM_COL_H + 0.4, ARM_COL_H + 1.0, carve, CON);  // worship.ts:1740
  quad({Pq(pa - 0.3, ARM_COL_H + 1.0, -ARM_PORCH_OUT - 0.3), Pq(pb + 0.3, ARM_COL_H + 1.0, -ARM_PORCH_OUT - 0.3), Pq(pc, ARM_COL_H + 1.9, -ARM_PORCH_OUT - 0.3), Pq(pc, ARM_COL_H + 1.9, -ARM_PORCH_OUT - 0.3)}, oFront, stoneD, CON);
  boxQ(pc - ARM_LOGGIA_W / 2 - 0.15, pc + ARM_LOGGIA_W / 2 + 0.15, -1.1, 0.2, ARM_LOGGIA_Y0 - 0.3, ARM_LOGGIA_Y0, carve, CON);  // worship.ts:1743
  for (int i = 0; i < 4; i++) { const double qc = pc - ARM_LOGGIA_W / 2 + 0.2 + (i * (ARM_LOGGIA_W - 0.4)) / 3; prism(out, X(qc, -0.9), Z(qc, -0.9), ARM_LOGGIA_Y0, ARM_LOGGIA_Y1, 0.11, 6, granite, 0); }
  boxQ(pc - ARM_LOGGIA_W / 2, pc + ARM_LOGGIA_W / 2, -0.95, 0.1, ARM_LOGGIA_Y0 + 0.2, ARM_LOGGIA_Y1, dark, 0);
  boxQ(pc - ARM_LOGGIA_W / 2 - 0.1, pc + ARM_LOGGIA_W / 2 + 0.1, -1.05, 0.2, ARM_LOGGIA_Y1, ARM_LOGGIA_Y1 + 0.25, carve, CON);
  prism(out, X(pc, -0.4), Z(pc, -0.4), ARM_LOGGIA_Y1 + 0.25, ARM_LOGGIA_TOP, 1.75, 4, slate, MET, 0.12, true, M_PI / 4 + jsAtan2(px, pz));
  for (const double sgn : {-1.0, 1.0}) discQ(pc + sgn * 2.45, 7.1, -0.08, 0.68, carve, CON);
  const double tqx = X(ARM_TOWER_Q, ARM_TOWER_T), tqz = Z(ARM_TOWER_Q, ARM_TOWER_T);  // worship.ts:1750
  boxQ(ARM_TOWER_Q - 2.2, ARM_TOWER_Q + 2.2, ARM_TOWER_T - 2.2, ARM_TOWER_T + 2.2, ARM_H_WING - 0.5, ARM_DRUM_Y0, stone, 0);
  const double ph = M_PI / 8 + jsAtan2(px, pz);
  prism(out, tqx, tqz, ARM_DRUM_Y0, ARM_DRUM_Y1, ARM_TOWER_R, 8, stone, 0, ARM_TOWER_R, true, ph);
  prism(out, tqx, tqz, ARM_DRUM_Y1 - 0.5, ARM_DRUM_Y1 + 0.15, ARM_TOWER_R + 0.28, 8, carve, CON, ARM_TOWER_R + 0.28, true, ph);
  prism(out, tqx, tqz, ARM_DRUM_Y1 + 0.15, ARM_CONE_TOP, ARM_TOWER_R + 0.15, 8, patina, MET, 0.1, true, ph);
  prism(out, tqx, tqz, ARM_CONE_TOP, ARM_CONE_TOP + 0.65, 0.34, 8, gold, MET, 0.34, true, ph);
  boxQ(ARM_TOWER_Q - 0.06, ARM_TOWER_Q + 0.06, ARM_TOWER_T - 0.06, ARM_TOWER_T + 0.06, ARM_CONE_TOP + 0.6, ARM_CONE_TOP + 2.2, gold, MET);
  boxQ(ARM_TOWER_Q - 0.45, ARM_TOWER_Q + 0.45, ARM_TOWER_T - 0.05, ARM_TOWER_T + 0.05, ARM_CONE_TOP + 1.5, ARM_CONE_TOP + 1.65, gold, MET);
  const double dqt[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
  for (const auto& d : dqt) {  // worship.ts:1762
    const double dq = d[0], dt = d[1];
    const double qx = ARM_TOWER_Q + dq * (ARM_TOWER_R * 0.93), tz = ARM_TOWER_T + dt * (ARM_TOWER_R * 0.93);
    const V o = {oQ[0] * dq + oFront[0] * -dt, 0, oQ[2] * dq + oFront[2] * -dt};
    const V c0 = Pq(qx, 0, tz); const double tx = -o[2], tzz = o[0];
    const double y0 = ARM_DRUM_Y0 + 1.0, y1 = ARM_DRUM_Y1 - 0.8, w = 0.4;
    quad({{{c0[0] - tx * w, y0, c0[2] - tzz * w}, {c0[0] + tx * w, y0, c0[2] + tzz * w}, {c0[0] + tx * w, y1, c0[2] + tzz * w}, {c0[0] - tx * w, y1, c0[2] - tzz * w}}}, o, dark, 0);
  }
  auto fence = [&](double q0, double q1) {  // worship.ts:1771
    for (const double y : {0.3, ARM_FENCE_H - 0.12}) Fq(q0, q1, y, y + 0.07, -ARM_FENCE_OUT, iron, MET);
    for (double q = q0; q <= q1 + 0.01; q += ARM_FENCE_POST) Fq(jsMin(q, q1) - 0.03, jsMin(q, q1) + 0.03, 0, ARM_FENCE_H, -ARM_FENCE_OUT, iron, MET);
    for (double q = q0; q <= q1; q += 0.18) Fq(q, q + 0.025, 0.3, ARM_FENCE_H - 0.1, -ARM_FENCE_OUT, iron, MET);
  };
  fence(2.4, pa - 0.5);  // worship.ts:1776
  fence(pb + 0.5, W - 0.3);
}

}  // namespace geo
