// landmarks/paris/worship.ts — chapelleHumanite (:3168), synagogueCopernic (:3272), theatreTourEiffel (:4073). Line-by-line; `// worship.ts:N`.
#pragma once
#include "paris_worship_m.hpp"

namespace geo {
namespace worship_more_ts {
// worship.ts:3150-3167 constants (CH_*)
constexpr double CH_EAVES = 10.2, CH_GROUND_H = 3.5, CH_WIN_W = 2.0, CH_WIN_Y0 = 4.35, CH_WIN_H = 3.0, CH_WIN_GAP = 0.3, CH_NICHE_W = 1.0, CH_NICHE_Y0 = 5.0,
                 CH_NICHE_H = 2.6, CH_TEXT_Y = 8.6, CH_TITLE_Y = 9.35, CH_DOORS = 3;
// worship.ts:3248-3271 constants (CPN_*)
constexpr double CPN_STREET_DOT = 0.85, CPN_H = 19.5, CPN_STONE_H = 14.2, CPN_PLINTH_H = 1.0, CPN_GROUND_H = 4.7, CPN_QUOIN_W = 1.0, CPN_QUOIN_R = 0.45,
                 CPN_QUOIN_COURSE = 0.55, CPN_DOOR_U0 = 0.14, CPN_DOOR_U1 = 0.31, CPN_DOOR_H = 3.7, CPN_WIN_W = 1.2;
constexpr double CPN_FLOORS[3][2] = {{5.4, 7.7}, {8.5, 10.7}, {11.4, 13.4}};
constexpr double CPN_ATTIC[2][2] = {{15.0, 16.9}, {17.7, 19.0}};
constexpr double CPN_WIN_U[4] = {0.22, 0.44, 0.64, 0.84};
constexpr int CPN_LEFT_IS_START = 1;
// worship.ts:4054-4072 constants (TTE_*)
constexpr double TTE_EAVES = 18.0, TTE_MANSARD = 4.0, TTE_MANSARD_K = 0.88, TTE_BASE_H = 7.3, TTE_WIN_Y0 = 8.4, TTE_STOREY = 2.9, TTE_WIN_W = 1.05,
                 TTE_WIN_H = 1.9, TTE_BAYS = 4, TTE_LOZ = 1.25, TTE_DOOR_FROM_E = 3.4, TTE_ARCH_FROM_W = 2.3, TTE_ORIEL_FROM_E = 1.3, TTE_ORIEL_W = 1.5,
                 TTE_ORIEL_D = 0.85, TTE_ORIEL_Y0 = 4.4, TTE_DORMER_PITCH = 3.0;

// worship.ts:4115 frame of theatreTourEiffel: edge p->q, outward normal o = (uz, 0, -ux)
struct TteFrame {
  MeshBuilder* out;
  double px, pz, L, ux, uz;
  V3 o;
  V3 T(double s, double y, double d) const { return {px + ux * s + o[0] * d, y, pz + uz * s + o[2] * d}; }
  void F(double s0, double s1, double y0, double y1, double d, const Rgb& col, double tag = 0) const {
    OutQuad{*out}({T(s0, y0, d), T(s1, y0, d), T(s1, y1, d), T(s0, y1, d)}, o, col, tag);
  }
};
inline TteFrame tteFrame(MeshBuilder& out, const P2& p, const P2& q) {
  const double L = jsHypot({q.x - p.x, q.z - p.z}), ux = (q.x - p.x) / L, uz = (q.z - p.z) / L;
  return TteFrame{&out, p.x, p.z, L, ux, uz, V3{uz, 0, -ux}};
}
}  // namespace worship_more_ts

// worship.ts:3168 chapelleHumanite
inline void chapelleHumanite(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb stucco = hex("#ece6d6"), buff = hex("#d9c08a"), dark = hex("#33383a"), glass = hex("#1f2a30"), iron = hex("#26282a"),
            bronze = hex("#6b5a3c"), slate = hex("#555a62"), side = hex("#d8cfbb"), ink = hex("#4a4a46");
  const double STU = surfaceTag("stucco"), MET = surfaceTag("metal"), BRK = surfaceTag("brick");
  using V = V3;
  const Ring ring = swOrientedRing(fit);  // worship.ts:3173-3177
  const int n = (int)ring.size();
  OutQuad quad{out};
  int fi = 0; double fb = -INFINITY;  // worship.ts:3187
  for (int i = 0; i < n; i++) {
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.5) continue;
    const double sc = q.x - p.x;
    if (-sc > fb) { fb = -sc; fi = i; }
  }
  for (int i = 0; i < n; i++) {  // worship.ts:3195
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.05) continue;
    const V o = {(q.z - p.z) / L, 0, -(q.x - p.x) / L};
    if (i == fi) continue;
    quad({V{p.x, 0, p.z}, V{q.x, 0, q.z}, V{q.x, CH_EAVES, q.z}, V{p.x, CH_EAVES, p.z}}, o, side, STU);
  }
  capPolygon(out, ring, CH_EAVES + 0.05, slate, MET);
  const P2 p = ring[fi], q = ring[(fi + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});  // worship.ts:3204
  const double ex = (q.x - p.x) / L, ez = (q.z - p.z) / L, nx = ez, nz2 = -ex;
  const V o = {nx, 0, nz2};
  auto P = [&](double u, double y, double d) -> V { return {p.x + ex * u + nx * d, y, p.z + ez * u + nz2 * d}; };
  auto F = [&](double u0, double u1, double y0, double y1, double d, const Rgb& col, double tag = 0) { quad({P(u0, y0, d), P(u1, y0, d), P(u1, y1, d), P(u0, y1, d)}, o, col, tag); };
  const double cx = L / 2;
  F(0, L, 0, CH_EAVES, 0, stucco, STU);
  F(0, L, 0, CH_GROUND_H, 0.03, buff, BRK);
  for (double y = 0.9; y < CH_GROUND_H; y += 0.9) F(0, L, y - 0.02, y + 0.02, 0.05, ink, BRK);
  F(-0.1, L + 0.1, CH_GROUND_H, CH_GROUND_H + 0.3, 0.2, stucco, STU);
  F(-0.15, L + 0.15, CH_EAVES - 0.4, CH_EAVES, 0.3, stucco, STU);
  const double aw = jsMin(2.0, L / (CH_DOORS + 1) * 0.8);  // worship.ts:3217
  for (int k = 0; k < (int)CH_DOORS; k++) {
    const double c = L * (k + 0.5) / CH_DOORS, r = aw / 2, yb = 2.4 - r;
    F(c - r, c + r, 0, yb, 0.08, dark);
    const int m = 8;
    for (int i = 0; i < m; i++) {
      const double a0 = -r + (2 * r * i) / m, a1 = -r + (2 * r * (i + 1)) / m, am = std::fabs((a0 + a1) / 2);
      F(c + a0, c + a1, yb, yb + std::sqrt(jsMax(r * r - am * am, 0)), 0.08, dark);
    }
  }
  for (const double sg : {-1.0, 1.0}) {  // worship.ts:3226
    const double c = cx + sg * L * CH_WIN_GAP, w = CH_WIN_W;
    F(c - w / 2 - 0.1, c + w / 2 + 0.1, CH_WIN_Y0 - 0.1, CH_WIN_Y0 + CH_WIN_H + 0.1, 0.06, stucco, STU);
    F(c - w / 2, c + w / 2, CH_WIN_Y0, CH_WIN_Y0 + CH_WIN_H, 0.1, glass);
    F(c - 0.025, c + 0.025, CH_WIN_Y0, CH_WIN_Y0 + CH_WIN_H, 0.12, stucco);
    F(c - w / 2, c + w / 2, CH_WIN_Y0 + CH_WIN_H * 0.62, CH_WIN_Y0 + CH_WIN_H * 0.62 + 0.04, 0.12, stucco);
    F(c - w / 2 - 0.25, c + w / 2 + 0.25, CH_WIN_Y0 - 0.02, CH_WIN_Y0 + 0.08, 0.3, iron, MET);
    F(c - w / 2 - 0.25, c + w / 2 + 0.25, CH_WIN_Y0 + 0.9, CH_WIN_Y0 + 0.96, 0.3, iron, MET);
    for (double u = c - w / 2 - 0.2; u <= c + w / 2 + 0.2; u += 0.16) F(u - 0.015, u + 0.015, CH_WIN_Y0, CH_WIN_Y0 + 0.9, 0.3, iron, MET);
  }
  {  // worship.ts:3236
    const double r = CH_NICHE_W / 2, yb = CH_NICHE_Y0 + CH_NICHE_H - r * 1.5, ya = CH_NICHE_Y0 + CH_NICHE_H;
    F(cx - r - 0.12, cx + r + 0.12, CH_NICHE_Y0 - 0.2, yb, 0.07, stucco, STU);
    F(cx - r, cx + r, CH_NICHE_Y0, yb, 0.1, side, STU);
    quad({P(cx - r - 0.12, yb, 0.07), P(cx + r + 0.12, yb, 0.07), P(cx, ya + 0.15, 0.07), P(cx, ya + 0.15, 0.07)}, o, stucco, STU);
    quad({P(cx - r, yb, 0.1), P(cx + r, yb, 0.1), P(cx, ya, 0.1), P(cx, ya, 0.1)}, o, side, STU);
    F(cx - r - 0.15, cx + r + 0.15, CH_NICHE_Y0 - 0.12, CH_NICHE_Y0, 0.28, stucco, STU);
    F(cx - 0.12, cx + 0.12, CH_NICHE_Y0, CH_NICHE_Y0 + 0.4, 0.22, bronze, MET);
    F(cx - 0.09, cx + 0.09, CH_NICHE_Y0 + 0.4, CH_NICHE_Y0 + 0.62, 0.24, bronze, MET);
  }
  F(cx - L * 0.43, cx + L * 0.43, CH_TEXT_Y, CH_TEXT_Y + 0.14, 0.12, ink);
  F(cx - L * 0.36, cx + L * 0.36, CH_TITLE_Y, CH_TITLE_Y + 0.26, 0.12, ink);
}

// worship.ts:3272 synagogueCopernic
inline void synagogueCopernic(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb stone = hex("#cfc7b2"), stoneD = hex("#b9b09a"), cream = hex("#ece4cc"), navy = hex("#1d2766"), shut = hex("#d9d8cf"),
            glass = hex("#2a3036"), granite = hex("#6e4a44"), gold = hex("#c9a24a"), iron = hex("#26282a"), side = hex("#e3dcc6"), roofc = hex("#6c6e70");
  const double STU = surfaceTag("stucco"), MET = surfaceTag("metal");
  using V = V3;
  const Ring ring = swOrientedRing(fit);  // worship.ts:3277-3281
  const int n = (int)ring.size();
  OutQuad quad{out};
  auto nrm = [&](int i) -> double { const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; double L = jsHypot({q.x - p.x, q.z - p.z}); if (L == 0 || std::isnan(L)) L = 1; return -(q.x - p.x) / L; };  // worship.ts:3291
  int fi = 0; double fb = -INFINITY;
  for (int i = 0; i < n; i++) {
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L * nrm(i) > fb) { fb = L * nrm(i); fi = i; }
  }
  int a = fi, b = fi;
  while (nrm((a + n - 1) % n) > CPN_STREET_DOT && (a + n - 1) % n != b) a = (a + n - 1) % n;
  while (nrm((b + 1) % n) > CPN_STREET_DOT && (b + 1) % n != a) b = (b + 1) % n;
  auto inChain = [&](int i) -> bool { for (int k = a;; k = (k + 1) % n) { if (k == i) return true; if (k == b) return false; } };
  for (int i = 0; i < n; i++) {  // worship.ts:3302
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.05 || inChain(i)) continue;
    const V o = {(q.z - p.z) / L, 0, -(q.x - p.x) / L};
    quad({V{p.x, 0, p.z}, V{q.x, 0, q.z}, V{q.x, CPN_H, q.z}, V{p.x, CPN_H, p.z}}, o, side, STU);
  }
  capPolygon(out, ring, CPN_H, roofc, MET);
  const P2 p = ring[a], q = ring[(b + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});  // worship.ts:3309
  const double ex = (q.x - p.x) / L, ez = (q.z - p.z) / L, nx = ez, nz = -ex;
  const V o = {nx, 0, nz};
  const int flip = CPN_LEFT_IS_START ? 0 : 1;
  auto P = [&](double u, double y, double d) -> V { const double uu = flip ? L - u : u; return {p.x + ex * uu + nx * d, y, p.z + ez * uu + nz * d}; };
  auto F = [&](double u0, double u1, double y0, double y1, double d, const Rgb& col, double tag = 0) { quad({P(u0, y0, d), P(u1, y0, d), P(u1, y1, d), P(u0, y1, d)}, o, col, tag); };
  F(0, L, 0, CPN_H, 0, cream, STU);
  F(0, L, 0, CPN_STONE_H, 0.04, stone, STU);
  F(0, L, 0, CPN_PLINTH_H, 0.1, stoneD, STU);
  for (double y = 1.3; y < CPN_STONE_H - 0.5; y += 1.0) F(0, L, y - 0.012, y + 0.012, 0.055, stoneD, STU);
  F(-0.05, L + 0.05, CPN_STONE_H - 0.9, CPN_STONE_H - 0.5, 0.25, stone, STU);
  F(-0.1, L + 0.1, CPN_STONE_H - 0.5, CPN_STONE_H, 0.5, stone, STU);
  F(-0.1, L + 0.1, CPN_STONE_H, CPN_STONE_H + 0.12, 0.55, stoneD, STU);
  F(0, L, 4.55, CPN_GROUND_H, 0.12, stoneD, STU);
  const double qlh = CPN_QUOIN_COURSE;  // worship.ts:3326
  {
    int k = 0;
    for (double y = CPN_PLINTH_H; y < CPN_STONE_H - 0.9; y += qlh, k++) {
      F(0, CPN_QUOIN_W - (k % 2) * 0.25, y, jsMin(y + qlh - 0.02, CPN_STONE_H - 0.9), 0.2, stone, STU);
      F(L - CPN_QUOIN_R + (k % 2) * 0.12, L, y, jsMin(y + qlh - 0.02, CPN_STONE_H - 0.9), 0.14, stone, STU);
    }
  }
  const double du0 = L * CPN_DOOR_U0, du1 = L * CPN_DOOR_U1, dm = (du0 + du1) / 2;  // worship.ts:3332
  F(du0 - 0.35, du1 + 0.35, 0, CPN_DOOR_H + 0.45, 0.26, stone, STU);
  F(du0 - 0.1, du1 + 0.1, 0, CPN_DOOR_H + 0.1, 0.18, hex("#12162f"), STU);
  F(du0, dm - 0.01, 0, CPN_DOOR_H, 0.28, navy, MET);
  F(dm + 0.01, du1, 0, CPN_DOOR_H, 0.28, navy, MET);
  for (const std::array<double, 2> xx : {std::array<double, 2>{du0, dm - 0.01}, std::array<double, 2>{dm + 0.01, du1}}) {
    const double x0 = xx[0], x1 = xx[1];
    F(x0 + 0.18, x1 - 0.18, 0.4, 1.75, 0.31, hex("#2a3580"), MET);
    F(x0 + 0.18, x1 - 0.18, 2.0, CPN_DOOR_H - 0.3, 0.31, hex("#2a3580"), MET);
  }
  F(du0 - 0.6, du1 + 0.6, CPN_DOOR_H + 0.45, CPN_DOOR_H + 0.75, 0.5, stone, STU);
  F(du0 - 0.5, du1 + 0.5, CPN_DOOR_H + 0.75, CPN_DOOR_H + 0.85, 0.45, stoneD, STU);
  F(dm - 1.25, dm + 1.25, CPN_DOOR_H + 0.9, CPN_DOOR_H + 1.28, 0.3, granite, STU);
  F(dm - 1.0, dm + 1.0, CPN_DOOR_H + 1.0, CPN_DOOR_H + 1.04, 0.31, gold, MET);
  F(dm - 0.8, dm + 0.8, CPN_DOOR_H + 1.12, CPN_DOOR_H + 1.16, 0.31, gold, MET);
  auto win = [&](double c, double y0, double y1, double w, bool sh) {  // worship.ts:3349
    F(c - w / 2 - 0.25, c + w / 2 + 0.25, y0 - 0.2, y1 + 0.25, 0.1, stoneD, STU);
    F(c - w / 2, c + w / 2, y0, y1, 0.05, sh ? shut : glass, sh ? MET : 0);
    if (sh) { for (double y = y0 + 0.1; y < y1; y += 0.14) F(c - w / 2 + 0.03, c + w / 2 - 0.03, y, y + 0.03, 0.12, stoneD, MET); }
    else { F(c - 0.02, c + 0.02, y0, y1, 0.1, iron, MET); F(c - w / 2, c + w / 2, (y0 + y1) / 2, (y0 + y1) / 2 + 0.04, 0.1, iron, MET); }
  };
  for (int fi2 = 1; fi2 < 4; fi2++) {
    const double c = L * CPN_WIN_U[fi2];
    win(c, 1.3, 4.3, CPN_WIN_W, true);
    F(c - CPN_WIN_W / 2 - 0.35, c + CPN_WIN_W / 2 + 0.35, 4.3, 4.55, 0.3, stone, STU);
  }
  for (const auto& yy : CPN_FLOORS) for (const double f : CPN_WIN_U) win(L * f, yy[0], yy[1], CPN_WIN_W, true);
  F(0.0, L, CPN_FLOORS[0][0] - 0.45, CPN_FLOORS[0][0] - 0.35, 0.14, stoneD, STU);
  for (const auto& yy : CPN_ATTIC) for (const double f : {0.3, 0.55, 0.8}) {  // worship.ts:3367
    const double c = L * f, w = 1.3, y0 = yy[0], y1 = yy[1];
    F(c - w / 2 - 0.12, c + w / 2 + 0.12, y0 - 0.1, y1 + 0.1, 0.06, hex("#f4efe0"), STU);
    F(c - w / 2, c + w / 2, y0, y1, 0.09, glass);
    F(c - 0.02, c + 0.02, y0, y1, 0.11, hex("#f4efe0"), MET);
  }
  for (const double f : {0.44, 0.64, 0.84}) F(L * f - 0.5, L * f + 0.5, 0.35, 0.8, 0.12, iron, MET);
}

// worship.ts:4073 theatreTourEiffel
inline void theatreTourEiffel(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb brick = hex("#bf6a3a"), loz = hex("#e2b183"), stone = hex("#d8cdb2"), stoneD = hex("#b9ad92"), glass = hex("#35404c"),
            slate = hex("#55595f"), dormer = hex("#c0693a"), wood = hex("#5a3a22"), iron = hex("#26272a"),
            black = hex("#15151a"), banner = hex("#3a2a2a"), chim = hex("#a95b36");
  const double BRK = surfaceTag("brick"), STU = surfaceTag("stucco"), MET = surfaceTag("metal");
  using V = V3;
  const Ring ring = swOrientedRing(fit);  // worship.ts:4078-4082
  const int n = (int)ring.size();
  double cx = 0, cz = 0;
  for (const P2& p : ring) { cx += p.x / n; cz += p.z / n; }
  Ring inset;
  for (const P2& p : ring) inset.push_back({cx + (p.x - cx) * TTE_MANSARD_K, cz + (p.z - cz) * TTE_MANSARD_K});
  OutQuad quad{out};
  int bi = 0; double bs = -1;  // worship.ts:4095
  for (int i = 0; i < n; i++) {
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});
    const double d = (q.x - p.x) / L;
    const double s = d > 0.5 ? L * d : 0;
    if (s > bs) { bs = s; bi = i; }
  }
  const TteFrame fc = tteFrame(out, ring[bi], ring[(bi + 1) % n]); const double L = fc.L;  // worship.ts:4115
  const double sDoor = TTE_DOOR_FROM_E, sArch = L - TTE_ARCH_FROM_W, sOr = TTE_ORIEL_FROM_E;
  std::vector<double> bayS;
  for (int k = 0; k < (int)TTE_BAYS; k++) { const double a0 = sOr + TTE_ORIEL_W / 2 + 1.2 + 0.5, a1 = sArch - 2.4; bayS.push_back(a0 + ((a1 - a0) * k) / jsMax(1, TTE_BAYS - 1)); }
  auto onWin = [&](double s, double y) -> bool {
    for (const double bs2 : bayS) if (std::fabs(s - bs2) < TTE_WIN_W / 2 + 0.3) for (int k = 0; TTE_WIN_Y0 + k * TTE_STOREY + TTE_WIN_H < TTE_EAVES - 0.4; k++) {
      const double yy = TTE_WIN_Y0 + k * TTE_STOREY;
      if (y > yy - 0.4 && y < yy + TTE_WIN_H + 0.4) return true;
    }
    return (std::fabs(s - sArch) < 1.6 && y > TTE_BASE_H - 0.3 && y < TTE_BASE_H + 7.3) || std::fabs(s - sOr) < TTE_ORIEL_W / 2 + 0.5;
  };
  for (int i = 0; i < n; i++) {  // worship.ts:4134
    if (i == bi) continue;
    const TteFrame f = tteFrame(out, ring[i], ring[(i + 1) % n]);
    if (f.L < 0.05) continue;
    f.F(0, f.L, 0, TTE_EAVES, 0, brick, BRK);
    f.F(0, f.L, 0, TTE_BASE_H, 0.06, stone, STU);
    f.F(0, f.L, TTE_EAVES - 0.4, TTE_EAVES, 0.22, stone, STU);
  }
  fc.F(0, L, 0, TTE_EAVES, 0, brick, BRK);  // worship.ts:4143
  {
    int j = 0; double y = TTE_BASE_H + 0.9;
    for (; y < TTE_EAVES - 1; j++, y += TTE_LOZ * 0.5) {
      for (double s = TTE_LOZ * (j % 2 ? 0.5 : 1); s < L - 0.6; s += TTE_LOZ) {
        if (onWin(s, y)) continue;
        const double h = TTE_LOZ * 0.28;
        quad({fc.T(s - h, y, 0.03), fc.T(s, y - h, 0.03), fc.T(s + h, y, 0.03), fc.T(s, y + h, 0.03)}, fc.o, loz, BRK);
      }
    }
  }
  fc.F(0, L, 0, TTE_BASE_H, 0.1, stone, STU);  // worship.ts:4153
  for (double y = 0.7; y < TTE_BASE_H; y += 0.7) fc.F(0, L, y - 0.015, y + 0.015, 0.115, stoneD, STU);
  fc.F(0, L, TTE_BASE_H, TTE_BASE_H + 0.3, 0.22, stone, STU);
  fc.F(0, L, TTE_EAVES - 0.45, TTE_EAVES, 0.3, stone, STU);
  fc.F(0, L, TTE_EAVES - 0.9, TTE_EAVES - 0.5, 0.15, stoneD, STU);
  for (int k = 1; TTE_WIN_Y0 + k * TTE_STOREY < TTE_EAVES - 1; k++) fc.F(0, L, TTE_WIN_Y0 + k * TTE_STOREY - 0.55, TTE_WIN_Y0 + k * TTE_STOREY - 0.4, 0.14, stone, STU);
  fc.F(sOr + TTE_ORIEL_W / 2 + 0.3, L - 1.0, 4.6, 6.4, 0.14, banner, 0);
  fc.F(sDoor - 1.15, sDoor + 1.15, 0, 3.0, 0.14, wood, STU);
  for (const double sd : {-0.55, 0.55}) for (int k = 0; k < 3; k++) fc.F(sDoor + sd - 0.3, sDoor + sd + 0.3, 0.8 + k * 0.7, 1.35 + k * 0.7, 0.17, glass, 0);
  fc.F(sDoor - 1.35, sDoor + 1.35, 3.0, 3.25, 0.18, stoneD, STU);
  fc.F(sDoor - 1.6, sDoor + 1.6, 3.4, 4.2, 0.2, black, MET);
  const double sBar = sDoor + 3.2;  // worship.ts:4170
  fc.F(sBar - 0.6, sBar + 0.6, 0.9, 3.9, 0.14, glass, 0);
  for (int k = -2; k <= 2; k++) fc.F(sBar + k * 0.22 - 0.025, sBar + k * 0.22 + 0.025, 0.9, 3.9, 0.18, iron, MET);
  fc.F(sBar - 0.7, sBar + 0.7, 3.9, 4.1, 0.16, stoneD, STU);
  fc.F(sBar + 1.1, sBar + 1.9, 1.6, 2.6, 0.14, glass, 0);
  for (int k = 0; k < 3; k++) fc.F(sBar + 1.1 + k * 0.27, sBar + 1.1 + k * 0.27 + 0.03, 1.6, 2.6, 0.18, iron, MET);
  const double sDia = sBar + 3.0;
  auto dia = [&](double s, double y, double h) { quad({fc.T(s - h, y, 0.16), fc.T(s, y - h, 0.16), fc.T(s + h, y, 0.16), fc.T(s, y + h, 0.16)}, fc.o, stoneD, STU); };
  dia(sDia, 2.6, 0.7);
  for (const double s : {bayS[0], bayS[(int)std::floor(TTE_BAYS / 2)]}) {  // worship.ts:4182
    fc.F(s - 0.5, s + 0.5, 4.6 > 0 ? 6.4 : 0, 7.1, 0.14, glass, 0);
  }
  fc.F(sArch - 1.45, sArch + 1.45, TTE_BASE_H + 0.9, TTE_BASE_H + 7.0, 0.12, stone, STU);  // worship.ts:4186
  fc.F(sArch - 1.2, sArch + 1.2, TTE_BASE_H + 1.1, TTE_BASE_H + 6.4, 0.18, glass, 0);
  fc.F(sArch - 1.2, sArch + 1.2, TTE_BASE_H + 6.4, TTE_BASE_H + 6.6, 0.2, stoneD, STU);
  for (const double f : {-0.4, 0.4}) fc.F(sArch + f * 1.2 - 0.04, sArch + f * 1.2 + 0.04, TTE_BASE_H + 1.1, TTE_BASE_H + 6.4, 0.22, stone, STU);
  for (const double s : bayS) for (int k = 0; TTE_WIN_Y0 + k * TTE_STOREY + TTE_WIN_H < TTE_EAVES - 0.4; k++) {  // worship.ts:4192
    const double y = TTE_WIN_Y0 + k * TTE_STOREY;
    fc.F(s - TTE_WIN_W / 2 - 0.12, s + TTE_WIN_W / 2 + 0.12, y - 0.1, y + TTE_WIN_H + 0.14, 0.05, stone, STU);
    fc.F(s - TTE_WIN_W / 2, s + TTE_WIN_W / 2, y, y + TTE_WIN_H, 0.09, glass, 0);
    fc.F(s - TTE_WIN_W / 2 - 0.08, s + TTE_WIN_W / 2 + 0.08, y + 0.35, y + 0.45, 0.2, iron, MET);
  }
  {  // worship.ts:4199
    const double so = sOr, w = TTE_ORIEL_W / 2, D = TTE_ORIEL_D, top = TTE_EAVES + 1.4;
    fc.F(so - w, so + w, TTE_ORIEL_Y0 - 0.7, TTE_ORIEL_Y0, D * 0.4, stoneD, STU);
    fc.F(so - w * 0.7, so + w * 0.7, TTE_ORIEL_Y0 - 1.3, TTE_ORIEL_Y0 - 0.7, D * 0.2, stoneD, STU);
    fc.F(so - w, so + w, TTE_ORIEL_Y0, top, D, stone, STU);
    for (const double sg : {-1.0, 1.0}) {
      const double sx = so + sg * w; const V a = fc.T(sx, TTE_ORIEL_Y0, 0), b = fc.T(sx, TTE_ORIEL_Y0, D), c2 = fc.T(sx, top, D), d2 = fc.T(sx, top, 0);
      quad({a, b, c2, d2}, V{fc.ux * sg, 0, fc.uz * sg}, stone, STU);
    }
    for (double y = TTE_ORIEL_Y0 + 0.8; y < top - 1.4; y += 1.5) {
      fc.F(so - 0.28, so + 0.28, y, y + 0.9, D + 0.03, glass, 0);
      fc.F(so - 0.36, so + 0.36, y + 0.9, y + 1.0, D + 0.05, stoneD, STU);
    }
    fc.F(so - w - 0.1, so + w + 0.1, top - 0.1, top + 0.15, D + 0.1, stoneD, STU);
    const V pp = fc.T(so, 0, D * 0.5);
    prism(out, pp[0], pp[2], top + 0.15, top + 2.0, w * 0.8, 4, slate, MET, 0.05);
  }
  for (int i = 0; i < n; i++) {  // worship.ts:4217
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const P2& p2 = inset[i]; const P2& q2 = inset[(i + 1) % n];
    const double Li = jsHypot({q.x - p.x, q.z - p.z});
    if (Li < 0.05) continue;
    const V o = {(q.z - p.z) / Li, 0.55, -(q.x - p.x) / Li};
    const double m = jsHypot({o[0], o[1], o[2]});
    const V on = {o[0] / m, o[1] / m, o[2] / m};
    quad({V{p.x, TTE_EAVES, p.z}, V{q.x, TTE_EAVES, q.z}, V{q2.x, TTE_EAVES + TTE_MANSARD, q2.z}, V{p2.x, TTE_EAVES + TTE_MANSARD, p2.z}}, on, slate, MET);
    if (Li < 3.5 || i != bi) continue;
    for (double t = TTE_DORMER_PITCH * 0.6; t < Li - 1; t += TTE_DORMER_PITCH) {
      const double f = t / Li, hx = p.x + (q.x - p.x) * f, hz = p.z + (q.z - p.z) * f, ix = p2.x + (q2.x - p2.x) * f, iz = p2.z + (q2.z - p2.z) * f;
      const double k = 0.38, ox = hx + (ix - hx) * k - on[0] * 0.5, oz = hz + (iz - hz) * k - on[2] * 0.5;
      const double ux = (q.x - p.x) / Li, uz = (q.z - p.z) / Li, y0 = TTE_EAVES + TTE_MANSARD * k, w = 0.65;
      const V A = {ox - ux * w, y0, oz - uz * w}, B = {ox + ux * w, y0, oz + uz * w};
      const V nrm = {on[0], 0, on[2]};
      quad({A, B, V{B[0], y0 + 1.55, B[2]}, V{A[0], y0 + 1.55, A[2]}}, nrm, dormer, BRK);
      quad({V{A[0] + ux * 0.2 + on[0] * 0.03, y0 + 0.3, A[2] + uz * 0.2 + on[2] * 0.03}, V{B[0] - ux * 0.2 + on[0] * 0.03, y0 + 0.3, B[2] - uz * 0.2 + on[2] * 0.03},
            V{B[0] - ux * 0.2 + on[0] * 0.03, y0 + 1.35, B[2] - uz * 0.2 + on[2] * 0.03}, V{A[0] + ux * 0.2 + on[0] * 0.03, y0 + 1.35, A[2] + uz * 0.2 + on[2] * 0.03}}, nrm, glass, 0);
      quad({V{A[0] - ux * 0.1, y0 + 1.55, A[2] - uz * 0.1}, V{B[0] + ux * 0.1, y0 + 1.55, B[2] + uz * 0.1},
            V{B[0] - on[0] * 0.9 + ux * 0.1, y0 + 2.0, B[2] - on[2] * 0.9 + uz * 0.1}, V{A[0] - on[0] * 0.9 - ux * 0.1, y0 + 2.0, A[2] - on[2] * 0.9 - uz * 0.1}}, V{0, 1, 0}, slate, MET);
    }
  }
  capPolygon(out, inset, TTE_EAVES + TTE_MANSARD, slate, MET);  // worship.ts:4239
  for (const std::array<double, 2> ff : {std::array<double, 2>{0.3, 0.2}, std::array<double, 2>{-0.2, 0.5}, std::array<double, 2>{0.0, -0.3}}) {
    const double x = cx + ff[0] * fit.hx * 0.6 * TTE_MANSARD_K, z = cz + ff[1] * fit.hz * 0.6 * TTE_MANSARD_K;
    block(out, x - 0.5, x + 0.5, z - 0.35, z + 0.35, TTE_EAVES + TTE_MANSARD - 0.1, TTE_EAVES + TTE_MANSARD + 1.3, chim);
  }
}
}  // namespace geo
