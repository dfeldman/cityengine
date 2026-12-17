// landmarks/paris/worship.ts — cremationPereLachaise (:3397). Line-by-line; `// worship.ts:N`.
#pragma once
#include "paris_worship_n.hpp"

namespace geo {
namespace worship_more_ts {
// worship.ts:3375-3396 constants (CRE_*)
constexpr double CRE_FRONT[2] = {-0.48, -0.88};
constexpr double CRE_WALL = 11.0, CRE_COURSE = 0.62, CRE_PLINTH = 1.1, CRE_LOGGIA_HW = 3.7, CRE_LOGGIA_D = 2.4, CRE_OPEN_H = 7.4, CRE_STEPS = 6,
                 CRE_RISER = 0.2, CRE_TREAD = 0.46, CRE_GABLE_H = 4.2, CRE_ARM = 9.5, CRE_DOME_R = 6.4, CRE_DRUM_H = 3.2, CRE_DOME_H = 6.2, CRE_DOME_SEG = 16,
                 CRE_CHIMNEY_H = 31, CRE_CHIMNEY_R = 1.15, CRE_CHIMNEY_U = 0.3, CRE_CHIMNEY_D = -0.55;
}  // namespace worship_more_ts

// worship.ts:3397 cremationPereLachaise
inline void cremationPereLachaise(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb light = hex("#d8d0bb"), grey = hex("#8d8b86"), pale = hex("#cfc7b0"), black = hex("#15161a"), lead = hex("#6a6d70"),
            tan = hex("#c3a870"), tanL = hex("#dccb9c"), chim = hex("#a8a193"), relief = hex("#bdb49c");
  const double STU = surfaceTag("stucco"), MET = surfaceTag("metal");
  using V = V3;
  const Ring ring = swOrientedRing(fit);  // worship.ts:3402-3406
  const int n = (int)ring.size();
  OutQuad quad{out};
  const double fl = jsHypot({CRE_FRONT[0], CRE_FRONT[1]});  // worship.ts:3416
  int fi = 0; double fb = -INFINITY;
  for (int i = 0; i < n; i++) {
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; double L = jsHypot({q.x - p.x, q.z - p.z}); if (L == 0 || std::isnan(L)) L = 1;
    const double dot = ((q.z - p.z) * CRE_FRONT[0] - (q.x - p.x) * CRE_FRONT[1]) / (L * fl);
    const double s = dot > 0.5 ? L * dot : -1;
    if (s > fb) { fb = s; fi = i; }
  }
  const P2 pF = ring[fi], qF = ring[(fi + 1) % n]; const double L = jsHypot({qF.x - pF.x, qF.z - pF.z});
  const double ex = (qF.x - pF.x) / L, ez = (qF.z - pF.z) / L, nx = ez, nz = -ex;
  const V o = {nx, 0, nz};
  double cx = 0, cz = 0;
  for (const P2& p : ring) { cx += p.x / n; cz += p.z / n; }
  double umin = INFINITY, umax = -INFINITY, dmin = INFINITY, dmax = -INFINITY;  // worship.ts:3431
  for (const P2& p : ring) {
    const double u = (p.x - cx) * ex + (p.z - cz) * ez, d = (p.x - cx) * nx + (p.z - cz) * nz;
    umin = jsMin(umin, u); umax = jsMax(umax, u); dmin = jsMin(dmin, d); dmax = jsMax(dmax, d);
  }
  (void)umin; (void)dmax;
  const double mx = (pF.x + qF.x) / 2, mz = (pF.z + qF.z) / 2;  // worship.ts:3438
  auto W = [&](double u, double y, double d) -> V { return {mx + ex * u + nx * d, y, mz + ez * u + nz * d}; };
  auto FF = [&](double u0, double u1, double y0, double y1, double d, const Rgb& col, double tag = -1e30) { quad({W(u0, y0, d), W(u1, y0, d), W(u1, y1, d), W(u0, y1, d)}, o, col, tag == -1e30 ? STU : tag); };  // tag = -1e30 stands for the TS default `tag = STU`
  auto band = [&](double u0, double u1, double y0, double y1, double d) {
    int k = 0;
    for (double y = y0; y < y1 - 1e-6; y += CRE_COURSE, k++) FF(u0, u1, y, jsMin(y + CRE_COURSE, y1), d, k % 2 ? grey : light);
  };
  auto boxF = [&](double u0, double u1, double d0, double d1, double y0, double y1, const Rgb& col, double tag = -1e30) {
    if (tag == -1e30) tag = STU;
    FF(u0, u1, y0, y1, d1, col, tag);
    quad({W(u0, y1, d1), W(u1, y1, d1), W(u1, y1, d0), W(u0, y1, d0)}, V{0, 1, 0}, col, tag);
    quad({W(u0, y0, d0), W(u0, y0, d1), W(u0, y1, d1), W(u0, y1, d0)}, V{-ex, 0, -ez}, col, tag);
    quad({W(u1, y0, d0), W(u1, y0, d1), W(u1, y1, d1), W(u1, y1, d0)}, V{ex, 0, ez}, col, tag);
  };
  for (int i = 0; i < n; i++) {  // worship.ts:3455
    if (i == fi) continue;
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double l = jsHypot({q.x - p.x, q.z - p.z});
    if (l < 0.05) continue;
    const V oo = {(q.z - p.z) / l, 0, -(q.x - p.x) / l};
    {
      int k = 0;
      for (double y = 0; y < CRE_WALL - 1e-6; y += CRE_COURSE, k++) {
        const double y1 = jsMin(y + CRE_COURSE, CRE_WALL); const Rgb col = y < CRE_PLINTH ? pale : k % 2 ? grey : light;
        quad({V{p.x, y, p.z}, V{q.x, y, q.z}, V{q.x, y1, q.z}, V{p.x, y1, p.z}}, oo, col, STU);
      }
    }
    if (l > 8) for (const double f : {0.3, 0.5, 0.7}) {
      const double ux = p.x + (q.x - p.x) * f, uz = p.z + (q.z - p.z) * f, ax = (q.x - p.x) / l, az = (q.z - p.z) / l;
      const double hw = 0.45;
      quad({V{ux - ax * hw + oo[0] * 0.05, 3.2, uz - az * hw + oo[2] * 0.05}, V{ux + ax * hw + oo[0] * 0.05, 3.2, uz + az * hw + oo[2] * 0.05},
            V{ux + ax * hw + oo[0] * 0.05, 7.4, uz + az * hw + oo[2] * 0.05}, V{ux - ax * hw + oo[0] * 0.05, 7.4, uz - az * hw + oo[2] * 0.05}}, oo, black, 0);
    }
  }
  capPolygon(out, ring, CRE_WALL, lead, MET);  // worship.ts:3475
  for (int i = 0; i < n; i++) {
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double l = jsHypot({q.x - p.x, q.z - p.z});
    if (l < 0.05) continue;
    const V oo = {(q.z - p.z) / l, 0, -(q.x - p.x) / l}; const double k = 0.35;
    quad({V{p.x + oo[0] * k, CRE_WALL - 0.45, p.z + oo[2] * k}, V{q.x + oo[0] * k, CRE_WALL - 0.45, q.z + oo[2] * k},
          V{q.x + oo[0] * k, CRE_WALL + 0.15, q.z + oo[2] * k}, V{p.x + oo[0] * k, CRE_WALL + 0.15, p.z + oo[2] * k}}, oo, pale, STU);
  }
  const double hw = CRE_LOGGIA_HW;  // worship.ts:3486
  band(-L / 2, -hw, 0, CRE_WALL, 0); band(hw, L / 2, 0, CRE_WALL, 0);
  band(-hw, hw, CRE_OPEN_H + 0.6, CRE_WALL, 0);
  boxF(-hw - 0.5, hw + 0.5, 0, 0.55, CRE_OPEN_H, CRE_OPEN_H + 0.6, pale);
  band(-hw, hw, 0, CRE_OPEN_H, -CRE_LOGGIA_D);
  for (const double s : {-1.0, 1.0}) {
    const double u = s * hw;
    int k = 0;
    for (double y = 0; y < CRE_OPEN_H - 1e-6; y += CRE_COURSE, k++)
      quad({W(u, y, 0), W(u, y, -CRE_LOGGIA_D), W(u, jsMin(y + CRE_COURSE, CRE_OPEN_H), -CRE_LOGGIA_D), W(u, jsMin(y + CRE_COURSE, CRE_OPEN_H), 0)}, V{-s * ex, 0, -s * ez}, k % 2 ? grey : light, STU);
  }
  for (const double c : {-2.4, 0.0, 2.4}) {  // worship.ts:3499
    FF(c - 0.95, c + 0.95, 0, 5.0, -CRE_LOGGIA_D + 0.06, black, MET);
    FF(c - 0.8, c + 0.8, 5.4, 6.6, -CRE_LOGGIA_D + 0.06, black, MET);
    FF(c - 0.04, c + 0.04, 0, 5.0, -CRE_LOGGIA_D + 0.1, grey, MET);
  }
  for (const double c : {-1.25, 1.25}) {  // worship.ts:3504
    const double seg = 8, r = 0.42, d0 = -0.9;
    for (int i = 0; i < seg; i++) {
      const double a0 = (i / seg) * M_PI * 2, a1 = ((i + 1) / seg) * M_PI * 2, am = (a0 + a1) / 2;
      quad({W(c + jsCos(a0) * r, 0.9, d0 + jsSin(a0) * r), W(c + jsCos(a1) * r, 0.9, d0 + jsSin(a1) * r),
            W(c + jsCos(a1) * r, CRE_OPEN_H - 0.5, d0 + jsSin(a1) * r), W(c + jsCos(a0) * r, CRE_OPEN_H - 0.5, d0 + jsSin(a0) * r)},
           V{ex * jsCos(am) + nx * jsSin(am), 0, ez * jsCos(am) + nz * jsSin(am)}, light, STU);
    }
    boxF(c - 0.6, c + 0.6, d0 - 0.6, d0 + 0.6, CRE_OPEN_H - 0.5, CRE_OPEN_H, pale);
    boxF(c - 0.55, c + 0.55, d0 - 0.55, d0 + 0.55, 0.3, 0.9, pale);
  }
  for (int k = 0; k < (int)CRE_STEPS; k++) boxF(-hw - 1.6, hw + 1.6, 0, 0.35 + (CRE_STEPS - k) * CRE_TREAD, 0, (k + 1) * CRE_RISER, pale);  // worship.ts:3517
  const double gu0 = -L * 0.42, gu1 = L * 0.42, apex = CRE_WALL + CRE_GABLE_H;  // worship.ts:3519
  quad({W(gu0, CRE_WALL, 0.02), W(gu1, CRE_WALL, 0.02), W(0, apex, 0.02), W(0, apex, 0.02)}, o, light, STU);
  for (const double s : {-1.0, 1.0}) {
    const double ue = s * L * 0.42;
    quad({W(ue, CRE_WALL, 0.02), W(0, apex, 0.02), W(0, apex + 0.35, 0.5), W(ue, CRE_WALL + 0.35, 0.5)}, V{0, 1, 0}, pale, STU);
    quad({W(ue, CRE_WALL, -CRE_ARM), W(0, apex, -CRE_ARM), W(0, apex, 0.02), W(ue, CRE_WALL, 0.02)}, V{s * 0.35 * ex, 1, s * 0.35 * ez}, lead, MET);
  }
  boxF(-2.2, 2.2, 0.02, 0.4, CRE_WALL + 0.5, CRE_WALL + 2.4, relief);
  boxF(-3.4, 3.4, 0.02, 0.3, CRE_WALL + 0.3, CRE_WALL + 0.5, pale);
  const double dcx = cx, dcz = cz, y0 = CRE_WALL;  // worship.ts:3530
  const double drum = 8, rd = CRE_DOME_R + 0.4;
  for (int i = 0; i < drum; i++) {
    const double a0 = ((i + 0.5) / drum) * M_PI * 2, a1 = ((i + 1.5) / drum) * M_PI * 2, am = (a0 + a1) / 2;
    const V P0 = {dcx + jsCos(a0) * rd, y0, dcz + jsSin(a0) * rd}, P1 = {dcx + jsCos(a1) * rd, y0, dcz + jsSin(a1) * rd};
    const V oo = {jsCos(am), 0, jsSin(am)};
    {
      int k = 0;
      for (double y = y0; y < y0 + CRE_DRUM_H - 1e-6; y += CRE_COURSE, k++) {
        const double yy = jsMin(y + CRE_COURSE, y0 + CRE_DRUM_H);
        quad({V{P0[0], y, P0[2]}, V{P1[0], y, P1[2]}, V{P1[0], yy, P1[2]}, V{P0[0], yy, P0[2]}}, oo, k % 2 ? grey : light, STU);
      }
    }
    const double mx2 = (P0[0] + P1[0]) / 2, mz2 = (P0[2] + P1[2]) / 2, tx = (P1[0] - P0[0]) / 2 * 0.22, tz = (P1[2] - P0[2]) / 2 * 0.22;
    quad({V{mx2 - tx + oo[0] * 0.05, y0 + 0.8, mz2 - tz + oo[2] * 0.05}, V{mx2 + tx + oo[0] * 0.05, y0 + 0.8, mz2 + tz + oo[2] * 0.05},
          V{mx2 + tx + oo[0] * 0.05, y0 + 2.5, mz2 + tz + oo[2] * 0.05}, V{mx2 - tx + oo[0] * 0.05, y0 + 2.5, mz2 - tz + oo[2] * 0.05}}, oo, black, 0);
  }
  {
    Ring dr;
    for (int i = 0; i < drum; i++) dr.push_back({dcx + jsCos(((i + 0.5) / drum) * M_PI * 2) * rd, dcz + jsSin(((i + 0.5) / drum) * M_PI * 2) * rd});
    capPolygon(out, dr, y0 + CRE_DRUM_H, pale, STU);
  }
  const double yd = y0 + CRE_DRUM_H, rings = 7;  // worship.ts:3552
  auto prof = [&](double k) -> std::array<double, 2> { const double t = (k / rings) * (M_PI / 2) * 0.93; return {CRE_DOME_R * jsCos(t), yd + CRE_DOME_H * jsSin(t)}; };
  for (int k = 0; k < rings; k++) {
    const auto pa = prof(k), pb = prof(k + 1);
    const double r1 = pa[0], h1 = pa[1], r2 = pb[0], h2 = pb[1];
    for (int i = 0; i < CRE_DOME_SEG; i++) {
      const double a0 = (i / CRE_DOME_SEG) * M_PI * 2, a1 = ((i + 1) / CRE_DOME_SEG) * M_PI * 2, am = (a0 + a1) / 2;
      quad({V{dcx + jsCos(a0) * r1, h1, dcz + jsSin(a0) * r1}, V{dcx + jsCos(a1) * r1, h1, dcz + jsSin(a1) * r1},
            V{dcx + jsCos(a1) * r2, h2, dcz + jsSin(a1) * r2}, V{dcx + jsCos(a0) * r2, h2, dcz + jsSin(a0) * r2}},
           V{jsCos(am), 0.6, jsSin(am)}, i % 2 ? tan : tanL, MET);
    }
  }
  {
    const auto pt = prof(rings); const double rt = pt[0], ht = pt[1];
    Ring dr;
    for (int i = 0; i < (int)CRE_DOME_SEG; i++) dr.push_back({dcx + jsCos((i / CRE_DOME_SEG) * M_PI * 2) * rt, dcz + jsSin((i / CRE_DOME_SEG) * M_PI * 2) * rt});
    capPolygon(out, dr, ht, tan, MET);
    auto lant = [&](double r, double ya, double yb, const Rgb& col) {  // worship.ts:3567
      for (int i = 0; i < 8; i++) {
        const double a0 = (i / 8.0) * M_PI * 2, a1 = ((i + 1) / 8.0) * M_PI * 2, am = (a0 + a1) / 2;
        quad({V{dcx + jsCos(a0) * r, ya, dcz + jsSin(a0) * r}, V{dcx + jsCos(a1) * r, ya, dcz + jsSin(a1) * r},
              V{dcx + jsCos(a1) * r, yb, dcz + jsSin(a1) * r}, V{dcx + jsCos(a0) * r, yb, dcz + jsSin(a0) * r}}, V{jsCos(am), 0, jsSin(am)}, col, MET);
      }
    };
    lant(0.9, ht, ht + 1.5, pale); lant(0.55, ht + 1.5, ht + 2.4, tan); lant(0.18, ht + 2.4, ht + 3.2, tan);
  }
  const double chu = umax * CRE_CHIMNEY_U;  // worship.ts:3575
  const double chx = cx + ex * chu + nx * (dmin * std::fabs(CRE_CHIMNEY_D)), chz = cz + ez * chu + nz * (dmin * std::fabs(CRE_CHIMNEY_D));
  auto shaft = [&](double r0_, double r1_, double ya, double yb, const Rgb& col) {
    for (int i = 0; i < 8; i++) {
      const double a0 = (i / 8.0) * M_PI * 2, a1 = ((i + 1) / 8.0) * M_PI * 2, am = (a0 + a1) / 2;
      quad({V{chx + jsCos(a0) * r0_, ya, chz + jsSin(a0) * r0_}, V{chx + jsCos(a1) * r0_, ya, chz + jsSin(a1) * r0_},
            V{chx + jsCos(a1) * r1_, yb, chz + jsSin(a1) * r1_}, V{chx + jsCos(a0) * r1_, yb, chz + jsSin(a0) * r1_}}, V{jsCos(am), 0, jsSin(am)}, col, STU);
    }
  };
  shaft(CRE_CHIMNEY_R * 1.5, CRE_CHIMNEY_R * 1.2, CRE_WALL, CRE_WALL + 4, chim);
  shaft(CRE_CHIMNEY_R * 1.2, CRE_CHIMNEY_R * 0.85, CRE_WALL + 4, CRE_CHIMNEY_H - 2.4, chim);
  shaft(CRE_CHIMNEY_R * 1.1, CRE_CHIMNEY_R * 1.1, CRE_WALL + 13, CRE_WALL + 13.6, pale);
  shaft(CRE_CHIMNEY_R * 1.2, CRE_CHIMNEY_R * 1.2, CRE_CHIMNEY_H - 2.4, CRE_CHIMNEY_H - 1.6, pale);
  shaft(CRE_CHIMNEY_R * 1.0, CRE_CHIMNEY_R * 1.0, CRE_CHIMNEY_H - 1.6, CRE_CHIMNEY_H, black);
}
}  // namespace geo
