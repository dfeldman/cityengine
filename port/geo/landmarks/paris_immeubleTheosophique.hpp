// landmarks/paris/worship.ts — immeubleTheosophique (Societe theosophique, 4 square Rapp: ochre lozenge-brick front, pointed great window,
// corbelled turret, slate mansard with brick dormers). Line-by-line; `// worship.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "kit.hpp"
#include "jsnum.hpp"

namespace geo {
namespace immeubleTheosophique_ts {

// worship.ts:3807-3828 — constants
constexpr double THS_STREET_X = 0;
constexpr double THS_STREET_Z = -1;
constexpr double THS_EAVES = 17.8;         // cornice height
constexpr double THS_MANSARD = 4.2;        // mansard rise
constexpr double THS_MANSARD_K = 0.88;     // mansard top ring: footprint scaled towards its centroid
constexpr double THS_BASE_H = 4.4;         // cream stone base
constexpr double THS_STOREY = 2.9;
constexpr double THS_WIN_Y0 = 5.4;         // first upper window sill
constexpr double THS_WIN_PITCH = 2.7;
constexpr double THS_WIN_W = 1.0;
constexpr double THS_WIN_H = 1.9;
constexpr double THS_LOZ = 1.25;           // lozenge pitch on the front
constexpr double THS_ARCH_S = 0.62;        // great window centre along the front chain (fraction)
constexpr double THS_ARCH_W = 4.6;
constexpr double THS_ARCH_Y0 = 4.6;
constexpr double THS_ARCH_YS = 7.0;        // springing
constexpr double THS_TURRET_S = 0.27;      // turret position along the chain (fraction)
constexpr double THS_TURRET_R = 0.95;
constexpr double THS_DOOR_S = 0.1;         // entrance bay west of the turret (fraction)
constexpr double THS_DORMER_PITCH = 3.0;

}  // namespace immeubleTheosophique_ts

// worship.ts:3830 immeubleTheosophique
inline void immeubleTheosophique(MeshBuilder& out, const Fit& fit) {
  using namespace immeubleTheosophique_ts;
  const Rgb brick = hex("#bf6a3a"), loz = hex("#e2b183"), stone = hex("#d8cdb2"), stoneD = hex("#b9ad92"), glass = hex("#35404c"),
            slate = hex("#55595f"), dormer = hex("#c0693a"), dark = hex("#2e2219"), gold = hex("#c9a24a"), iron = hex("#26272a"), chim = hex("#a95b36");
  const double BRK = surfaceTag("brick"), STU = surfaceTag("stucco"), MET = surfaceTag("metal");
  using V = V3;
  const Ring ring0 = fit.ring ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};  // worship.ts:3834
  double area = 0;
  for (size_t i = 0; i < ring0.size(); i++) { const P2& p = ring0[i]; const P2& q = ring0[(i + 1) % ring0.size()]; area += p.x * q.z - q.x * p.z; }
  const Ring ring = area < 0 ? Ring(ring0.rbegin(), ring0.rend()) : ring0;
  const int n = (int)ring.size();
  double cx = 0, cz = 0;
  for (const P2& p : ring) { cx += p.x / n; cz += p.z / n; }
  Ring inset;
  for (const P2& p : ring) inset.push_back({cx + (p.x - cx) * THS_MANSARD_K, cz + (p.z - cz) * THS_MANSARD_K});
  // worship.ts:3842
  auto quad = [&](const std::array<V, 4>& p, const V& o, const Rgb& col, double tag) {
    const double ux = p[1][0] - p[0][0], uy = p[1][1] - p[0][1], uz = p[1][2] - p[0][2];
    const double vx = p[2][0] - p[0][0], vy = p[2][1] - p[0][1], vz = p[2][2] - p[0][2];
    const V c = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
    const std::array<V, 4> pts = c[0] * o[0] + c[1] * o[1] + c[2] * o[2] > 0 ? std::array<V, 4>{p[3], p[2], p[1], p[0]} : p;
    out.quad(pts, o, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, col, tag);
  };
  // worship.ts:3849 the street chain: the edge with most length facing the street, grown along while it stays straight
  int bi = 0;
  double bs = -1;
  for (int i = 0; i < n; i++) {
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n];
    const double L = jsHypot({q.x - p.x, q.z - p.z});
    const double d = ((q.z - p.z) * THS_STREET_X - (q.x - p.x) * THS_STREET_Z) / L;
    const double s = d > 0.5 ? L * d : 0;
    if (s > bs) { bs = s; bi = i; }
  }
  auto dirOf = [&](int i) -> std::array<double, 2> {
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n];
    const double L = jsOr1(jsHypot({q.x - p.x, q.z - p.z}));
    return {(q.x - p.x) / L, (q.z - p.z) / L};
  };
  const std::array<double, 2> d0 = dirOf(bi);
  int a = bi, b = bi;
  for (int k = 0; k < n; k++) { const int j = (a + n - 1) % n; const auto dj = dirOf(j); if (dj[0] * d0[0] + dj[1] * d0[1] > 0.995 && j != b) a = j; else break; }
  for (int k = 0; k < n; k++) { const int j = (b + 1) % n; const auto dj = dirOf(j); if (dj[0] * d0[0] + dj[1] * d0[1] > 0.995 && j != a) b = j; else break; }
  auto inChain = [&](int i) -> bool { int j = a; for (int k = 0; k < n; k++) { if (j == i) return true; if (j == b) return false; j = (j + 1) % n; } return false; };
  const P2 P = ring[a]; const P2 Q = ring[(b + 1) % n];

  // worship.ts:3877 a wall frame: u along p->q, outward normal o; F lays a layer d proud of the wall, T(s, y, d) a point
  struct Frm {
    double L = 0;
    V o{};
    std::function<V(double, double, double)> T;
    std::function<void(double, double, double, double, double, const Rgb&, double)> F;
  };
  auto frame = [&](const P2& p, const P2& q) -> Frm {
    Frm f;
    const double L = jsHypot({q.x - p.x, q.z - p.z}), ux = (q.x - p.x) / L, uz = (q.z - p.z) / L;
    const V o = {uz, 0, -ux};
    f.L = L; f.o = o;
    f.T = [=](double s, double y, double d) -> V { return {p.x + ux * s + o[0] * d, y, p.z + uz * s + o[2] * d}; };
    const auto T = f.T;
    f.F = [=, &quad](double s0, double s1, double y0, double y1, double d, const Rgb& col, double tag) {
      quad({{T(s0, y0, d), T(s1, y0, d), T(s1, y1, d), T(s0, y1, d)}}, o, col, tag);
    };
    return f;
  };
  // worship.ts:3886
  auto windows = [&](const Frm& fr, double s0, double s1, const std::function<bool(double)>& skip) {
    for (double s = s0 + THS_WIN_PITCH / 2; s < s1 - THS_WIN_W; s += THS_WIN_PITCH) {
      if (skip(s)) continue;
      for (int k = 0; THS_WIN_Y0 + k * THS_STOREY + THS_WIN_H < THS_EAVES - 0.4; k++) {
        const double y = THS_WIN_Y0 + k * THS_STOREY;
        fr.F(s - THS_WIN_W / 2 - 0.12, s + THS_WIN_W / 2 + 0.12, y - 0.1, y + THS_WIN_H + 0.12, 0.05, stone, STU);
        fr.F(s - THS_WIN_W / 2, s + THS_WIN_W / 2, y, y + THS_WIN_H, 0.09, glass, 0);
        fr.F(s - THS_WIN_W / 2 - 0.08, s + THS_WIN_W / 2 + 0.08, y + 0.35, y + 0.45, 0.2, iron, MET);  // balcony rail
      }
    }
  };
  // worship.ts:3898 1 - walls: the other edges in plain brick over a stone base; the chain handled below
  for (int i = 0; i < n; i++) {
    if (inChain(i)) continue;
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n];
    const Frm fr = frame(p, q);
    if (fr.L < 0.05) continue;
    fr.F(0, fr.L, 0, THS_EAVES, 0, brick, BRK);
    fr.F(0, fr.L, 0, THS_BASE_H, 0.06, stone, STU);
    fr.F(0, fr.L, THS_EAVES - 0.4, THS_EAVES, 0.22, stone, STU);
    if (fr.L > 3) windows(fr, 0, fr.L, [](double) { return false; });
  }
  // worship.ts:3907 2 - the street front
  const Frm fc = frame(P, Q);
  const double LCf = fc.L;
  fc.F(0, LCf, 0, THS_EAVES, 0, brick, BRK);
  // worship.ts:3910 does a window stand here (to keep lozenges off the glass)?
  auto winS = [&](double s, double y) -> bool {
    for (double sx = THS_WIN_PITCH / 2; sx < LCf - THS_WIN_W; sx += THS_WIN_PITCH) {
      if (std::fabs(s - sx) < THS_WIN_W / 2 + 0.3) for (int k = 0; THS_WIN_Y0 + k * THS_STOREY + THS_WIN_H < THS_EAVES - 0.4; k++) {
        const double yy = THS_WIN_Y0 + k * THS_STOREY;
        if (y > yy - 0.4 && y < yy + THS_WIN_H + 0.4) return true;
      }
    }
    return false;
  };
  const double sArch = THS_ARCH_S * LCf, sTur = THS_TURRET_S * LCf, sDoor = THS_DOOR_S * LCf;
  auto inArch = [&](double s, double y) -> bool { return std::fabs(s - sArch) < THS_ARCH_W / 2 + 0.9 && y < THS_ARCH_YS + 5.5 && y > THS_ARCH_Y0 - 0.3; };  // worship.ts:3919
  auto nearTur = [&](double s) -> bool { return std::fabs(s - sTur) < THS_TURRET_R + 0.5; };
  // worship.ts:3921 lozenges: a pale diamond in every other lattice cell
  {
    int j = 0;
    for (double y = THS_BASE_H + 0.9; y < THS_EAVES - 1; j++, y += THS_LOZ * 0.5) {
      for (double s = THS_LOZ * (j % 2 ? 0.5 : 1); s < LCf - 0.6; s += THS_LOZ) {
        if (winS(s, y) || inArch(s, y) || nearTur(s)) continue;
        const double h = THS_LOZ * 0.28;
        quad({{fc.T(s - h, y, 0.03), fc.T(s, y - h, 0.03), fc.T(s + h, y, 0.03), fc.T(s, y + h, 0.03)}}, fc.o, loz, BRK);
      }
    }
  }
  // worship.ts:3929 stone base, plinth lines, cornice, stringcourse
  fc.F(0, LCf, 0, THS_BASE_H, 0.1, stone, STU);
  for (double y = 0.7; y < THS_BASE_H; y += 0.7) fc.F(0, LCf, y - 0.015, y + 0.015, 0.115, stoneD, STU);
  fc.F(0, LCf, THS_BASE_H, THS_BASE_H + 0.3, 0.2, stone, STU);
  fc.F(0, LCf, THS_EAVES - 0.45, THS_EAVES, 0.3, stone, STU);
  fc.F(0, LCf, THS_EAVES - 0.9, THS_EAVES - 0.5, 0.15, stoneD, STU);
  windows(fc, 0, LCf, [&](double s) { return std::fabs(s - sArch) < THS_ARCH_W / 2 + 0.9 || nearTur(s); });
  // worship.ts:3936 ground storey: small arched lights under the great window and an entrance bay beside the turret
  for (double sw : {-1.4, -0.7, 0.7, 1.4}) {
    const double s = sArch + sw * 1.1;
    fc.F(s - 0.4, s + 0.4, 1.9, 3.5, 0.14, glass, 0);
    fc.F(s - 0.5, s + 0.5, 3.5, 3.6, 0.16, stoneD, STU);
  }
  fc.F(sDoor - 1.1, sDoor + 1.1, 0, 3.1, 0.14, dark, 0);
  fc.F(sDoor - 1.3, sDoor + 1.3, 3.1, 3.4, 0.18, stoneD, STU);
  fc.F(sDoor - 1.0, sDoor + 1.0, 3.55, 4.05, 0.16, gold, MET);  // name board
  fc.F(sArch - 1.4, sArch + 1.4, 0, 2.7, 0.14, dark, 0);        // second door
  fc.F(sArch - 1.4, sArch + 1.4, 2.7, 2.8, 0.18, gold, MET);
  // worship.ts:3948 the pointed great window in a moulded surround
  auto pointed = [&](double w, double y0, double ys, double d, const Rgb& col, double tag) {
    const int M = 12;
    auto top = [&](double x) -> double { const double t = std::fabs(x) + w / 2; return ys + std::sqrt(jsMax(w * w - t * t, 0)); };
    for (int i = 0; i < M; i++) {
      const double xa = -w / 2 + (w * i) / M, xb = -w / 2 + (w * (i + 1)) / M;
      const double ya = jsMin(top(xa), top(xb)) * 0.5 + jsMax(top(xa), top(xb)) * 0.5;
      quad({{fc.T(sArch + xa, y0, d), fc.T(sArch + xb, y0, d), fc.T(sArch + xb, ya, d), fc.T(sArch + xa, ya, d)}}, fc.o, col, tag);
    }
  };
  pointed(THS_ARCH_W + 1.6, THS_ARCH_Y0 - 0.5, THS_ARCH_YS - 0.2, 0.12, stone, STU);
  pointed(THS_ARCH_W + 0.7, THS_ARCH_Y0 - 0.3, THS_ARCH_YS - 0.1, 0.17, stoneD, STU);
  pointed(THS_ARCH_W, THS_ARCH_Y0, THS_ARCH_YS, 0.22, glass, 0);
  for (double f : {-0.5, -0.17, 0.17, 0.5}) {  // tracery mullions
    const double s = sArch + f * THS_ARCH_W * 0.5 * (std::fabs(f) > 0.3 ? 1.55 : 0.9);
    fc.F(s - 0.05, s + 0.05, THS_ARCH_Y0, THS_ARCH_YS + 2.5 - std::fabs(f) * 4, 0.26, stone, STU);
  }
  fc.F(sArch - THS_ARCH_W / 2, sArch + THS_ARCH_W / 2, THS_ARCH_YS - 0.05, THS_ARCH_YS + 0.05, 0.26, stone, STU);  // transom
  // worship.ts:3967 3 - the turret on corbels, conical slate cap
  {
    const V tw = fc.T(sTur, 0, THS_TURRET_R * 0.45);
    const double tx = tw[0], tz = tw[2];
    prism(out, tx, tz, THS_BASE_H + 0.6, THS_EAVES + 1.2, THS_TURRET_R, 8, brick, BRK, THS_TURRET_R);
    prism(out, tx, tz, THS_BASE_H - 0.4, THS_BASE_H + 0.6, THS_TURRET_R * 0.7, 8, stone, STU, THS_TURRET_R);
    prism(out, tx, tz, THS_EAVES + 1.0, THS_EAVES + 1.3, THS_TURRET_R * 1.15, 8, stone, STU, THS_TURRET_R * 1.15);
    prism(out, tx, tz, THS_EAVES + 1.3, THS_EAVES + THS_MANSARD + 0.6, THS_TURRET_R * 1.1, 8, slate, MET, 0.05);
    for (double y = THS_WIN_Y0; y < THS_EAVES - 1; y += THS_STOREY) {
      const V ww = fc.T(sTur, y, THS_TURRET_R * 0.45 + THS_TURRET_R + 0.04);
      const double wx = ww[0], wz = ww[2];
      quad({{V{wx - 0.18, y, wz}, V{wx + 0.18, y, wz}, V{wx + 0.18, y + 1.5, wz}, V{wx - 0.18, y + 1.5, wz}}}, fc.o, glass, 0);
    }
  }
  // worship.ts:3977 4 - mansard: a sloping skirt to a flat zinc top, brick dormers on the outward slopes
  for (int i = 0; i < n; i++) {
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const P2& p2 = inset[i]; const P2& q2 = inset[(i + 1) % n];
    const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.05) continue;
    const V o = {(q.z - p.z) / L, 0.55, -(q.x - p.x) / L};
    const double m = jsHypot({o[0], o[1], o[2]});
    const V on = {o[0] / m, o[1] / m, o[2] / m};
    quad({{V{p.x, THS_EAVES, p.z}, V{q.x, THS_EAVES, q.z}, V{q2.x, THS_EAVES + THS_MANSARD, q2.z}, V{p2.x, THS_EAVES + THS_MANSARD, p2.z}}}, on, slate, MET);
    if (L < 3.5) continue;
    for (double t = THS_DORMER_PITCH * 0.6; t < L - 1; t += THS_DORMER_PITCH) {
      const double f = t / L, hx = p.x + (q.x - p.x) * f, hz = p.z + (q.z - p.z) * f, ix = p2.x + (q2.x - p2.x) * f, iz = p2.z + (q2.z - p2.z) * f;
      const double k = 0.38, ox = hx + (ix - hx) * k - on[0] * 0.5, oz = hz + (iz - hz) * k - on[2] * 0.5;
      const double ux = (q.x - p.x) / L, uz = (q.z - p.z) / L, y0 = THS_EAVES + THS_MANSARD * k, w = 0.65;
      const V A = {ox - ux * w, y0, oz - uz * w}, B = {ox + ux * w, y0, oz + uz * w};
      const V nrm = {on[0], 0, on[2]};
      quad({{A, B, V{B[0], y0 + 1.55, B[2]}, V{A[0], y0 + 1.55, A[2]}}}, nrm, dormer, BRK);
      quad({{V{A[0] + ux * 0.2 + on[0] * 0.03, y0 + 0.3, A[2] + uz * 0.2 + on[2] * 0.03}, V{B[0] - ux * 0.2 + on[0] * 0.03, y0 + 0.3, B[2] - uz * 0.2 + on[2] * 0.03},
        V{B[0] - ux * 0.2 + on[0] * 0.03, y0 + 1.35, B[2] - uz * 0.2 + on[2] * 0.03}, V{A[0] + ux * 0.2 + on[0] * 0.03, y0 + 1.35, A[2] + uz * 0.2 + on[2] * 0.03}}}, nrm, glass, 0);
      const double rh = 0.45;  // pent roof back to the slope
      quad({{V{A[0] - ux * 0.1, y0 + 1.55, A[2] - uz * 0.1}, V{B[0] + ux * 0.1, y0 + 1.55, B[2] + uz * 0.1},
        V{B[0] + on[2] * 0 + (-on[0]) * 0.9 + ux * 0.1, y0 + 1.55 + rh, B[2] + (-on[2]) * 0.9 + uz * 0.1}, V{A[0] + (-on[0]) * 0.9 - ux * 0.1, y0 + 1.55 + rh, A[2] + (-on[2]) * 0.9 - uz * 0.1}}}, V{0, 1, 0}, slate, MET);
    }
  }
  capPolygon(out, inset, THS_EAVES + THS_MANSARD, slate, MET);
  for (const auto& ff : std::array<std::array<double, 2>, 4>{{{0.3, 0.2}, {-0.2, 0.5}, {0.6, -0.3}, {-0.5, -0.4}}}) {
    const double x = cx + ff[0] * fit.hx * 0.6 * THS_MANSARD_K, z = cz + ff[1] * fit.hz * 0.6 * THS_MANSARD_K;
    block(out, x - 0.5, x + 0.5, z - 0.35, z + 0.35, THS_EAVES + THS_MANSARD - 0.1, THS_EAVES + THS_MANSARD + 1.3, chim);
  }
}

}  // namespace geo
