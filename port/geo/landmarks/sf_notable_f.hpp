// landmarks/sf/districts/notable.ts — the Emanu-El helper family (emBlock, emHip, emOpening, emRow) and the builders that use it (lmT13).
// Line-by-line; `// notable.ts:N` tags.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "sf_notable_b.hpp"

namespace geo {
namespace sf_notable_f_ts {

using sf_notable_b_ts::ringOf;
using sf_notable_b_ts::UVN;
using sf_notable_b_ts::Place;
using sf_notable_b_ts::uberCopy;
using std::array;

inline const Rgb EM_WALL{0.91, 0.86, 0.776}, EM_TRIM{0.84, 0.78, 0.68}, EM_RECESS{0.7, 0.64, 0.56}, EM_TILE{0.612, 0.322, 0.212}, EM_GLASS{0.15, 0.16, 0.19};

// notable.ts:160 emBlock
inline void emBlock(MeshBuilder& m, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& c, double tag) {
  box(m, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, std::fabs(x1 - x0) / 2, std::fabs(y1 - y0) / 2, std::fabs(z1 - z0) / 2, c, tag);
}
// notable.ts:165 emHip
inline void emHip(MeshBuilder& m, double x0, double x1, double z0, double z1, double y0, double h, double ix, double iz, const Rgb& c) {
  const double TL = surfaceTag("tile");
  const double y1 = y0 + h;
  const double a = x0 + ix, b = x1 - ix, p = z0 + iz, q = z1 - iz;
  m.quad({{{x0, y0, z0}, {x1, y0, z0}, {b, y1, p}, {a, y1, p}}}, V3{0, iz / jsMax(h, 0.01), -1}, UVN, c, TL);
  m.quad({{{x1, y0, z1}, {x0, y0, z1}, {a, y1, q}, {b, y1, q}}}, V3{0, iz / jsMax(h, 0.01), 1}, UVN, c, TL);
  m.quad({{{x0, y0, z1}, {x0, y0, z0}, {a, y1, p}, {a, y1, q}}}, V3{-1, ix / jsMax(h, 0.01), 0}, UVN, c, TL);
  m.quad({{{x1, y0, z0}, {x1, y0, z1}, {b, y1, q}, {b, y1, p}}}, V3{1, ix / jsMax(h, 0.01), 0}, UVN, c, TL);
  if (b - a > 0.01 && q - p > 0.01) m.quad({{{a, y1, p}, {b, y1, p}, {b, y1, q}, {a, y1, q}}}, V3{0, 1, 0}, UVN, c, TL);
}
// notable.ts:181 emOpening
inline void emOpening(MeshBuilder& m, double cx, double cz, double tx, double tz, double nx, double nz, double y0, double spring, double halfW, double rise,
                      const Rgb& c, double tag, double proud = 0.06, int seg = 6) {
  auto P = [&](double u, double y) -> V3 { return {cx + tx * u + nx * proud, y, cz + tz * u + nz * proud}; };
  const V3 n{nx, 0, nz};
  if (spring > y0) m.quad({{P(-halfW, y0), P(halfW, y0), P(halfW, spring), P(-halfW, spring)}}, n, UVN, c, tag);
  if (rise <= 0) return;
  for (int k = 0; k < seg; k++) {
    const double a0 = M_PI * ((double)k / seg), a1 = M_PI * ((double)(k + 1) / seg);
    m.quad({{P(-halfW * std::cos(a0), spring), P(-halfW * std::cos(a1), spring), P(-halfW * std::cos(a1), spring + rise * std::sin(a1)), P(-halfW * std::cos(a0), spring + rise * std::sin(a0))}}, n, UVN, c, tag);
  }
}
// notable.ts:196 emRow
inline void emRow(MeshBuilder& m, const P2& a, const P2& b, double nx, double nz, double y0, double spring, double halfW, double rise, double bay, const Rgb& c, double tag) {
  const double L = std::hypot(b.x - a.x, b.z - a.z);
  const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
  const double k = jsMax(1, std::floor(L / bay));
  for (int i = 0; i < k; i++) {
    const double u = (L * (i + 0.5)) / k;
    emOpening(m, a.x + tx * u, a.z + tz * u, tx, tz, nx, nz, y0, spring, halfW, rise, c, tag);
  }
}

// ---- St. Joseph's Hospital (notable.ts:2896-3088) ----
inline const Rgb SJ_WALL{0.85, 0.75, 0.69}, SJ_WALL_LO{0.8, 0.71, 0.64}, SJ_TRIM{0.937, 0.902, 0.855}, SJ_TILE{0.6, 0.3, 0.21}, SJ_GLASS{0.13, 0.14, 0.16}, SJ_TAR{0.42, 0.4, 0.38};
inline const Ring& SJ_RING() {
  static const Ring r = {{-30.6, -23.2}, {-27.6, -23.6}, {-27.7, -25.6}, {-26.1, -27.6}, {-21.5, -28.2}, {-19.5, -26.9}, {-19.2, -25.4},
    {-16.1, -25.8}, {-14.5, -17.1}, {-11.0, -17.7}, {-11.5, -20.6}, {-7.1, -21.4}, {-7.4, -23.2}, {3.6, -25.2}, {3.3, -26.9}, {8.9, -27.8},
    {9.5, -23.5}, {10.8, -23.3}, {11.8, -22.7}, {12.8, -21.8}, {13.9, -20.5}, {14.3, -19.8}, {14.3, -18.7}, {14.3, -17.7}, {14.0, -16.9},
    {13.6, -15.4}, {12.7, -14.8}, {11.4, -14.0}, {12.0, -9.7}, {6.6, -8.8}, {6.3, -10.4}, {-4.7, -8.4}, {-4.6, -8.0}, {-8.9, -7.2}, {-9.4, -10.1},
    {-13.1, -9.4}, {-4.5, 37.6}, {2.7, 48.2}, {20.0, 59.1}, {19.0, 60.9}, {21.0, 62.2}, {22.0, 64.4}, {19.7, 68.0}, {17.0, 68.2}, {15.3, 67.3},
    {12.4, 72.3}, {-7.5, 60.0}, {-19.9, 42.4}};
  return r;
}
// notable.ts:2914
inline Place sjPlace(const std::optional<Ring>& ringOpt) {
  if (!ringOpt) return {1, 0, 0, 0, 0};
  Ring R = *ringOpt;
  if (R.size() > 1 && std::hypot(R[0].x - R.back().x, R[0].z - R.back().z) < 0.3) R.pop_back();
  const Ring& SJ = SJ_RING();
  const int n = (int)SJ.size();
  if ((int)R.size() != n) {
    double x0 = -INFINITY, x1 = INFINITY, z0 = -INFINITY, z1 = INFINITY;
    for (const P2& p : R) { x0 = std::max(x0, p.x); x1 = std::min(x1, p.x); z0 = std::max(z0, p.z); z1 = std::min(z1, p.z); }
    return {1, 0, (x0 + x1) / 2, (z0 + z1) / 2, 0};
  }
  double sbx = 0, sbz = 0, sax = 0, saz = 0;
  for (const P2& p : R) { sbx += p.x; sbz += p.z; }
  for (const P2& p : SJ) { sax += p.x; saz += p.z; }
  const P2 cb{sbx / n, sbz / n}, ca{sax / n, saz / n};
  Place best{1, 0, cb.x - ca.x, cb.z - ca.z, INFINITY};
  for (int rev = 0; rev < 2; rev++) {
    Ring Q = SJ; if (rev) std::reverse(Q.begin(), Q.end());
    for (int o = 0; o < n; o++) {
      double sn = 0, cs = 0;
      for (int i = 0; i < n; i++) {
        const P2 a = Q[(i + o) % n];
        const double ax = a.x - ca.x, az = a.z - ca.z, bx = R[i].x - cb.x, bz = R[i].z - cb.z;
        cs += ax * bx + az * bz;
        sn += ax * bz - az * bx;
      }
      const double th = std::atan2(sn, cs), c = std::cos(th), s = std::sin(th);
      double e = 0;
      for (int i = 0; i < n; i++) {
        const P2 a = Q[(i + o) % n];
        const double ax = a.x - ca.x, az = a.z - ca.z;
        const double d1 = ax * c - az * s - (R[i].x - cb.x), d2 = ax * s + az * c - (R[i].z - cb.z);
        e += d1 * d1 + d2 * d2;
      }
      if (e < best.res) best = {c, s, cb.x - (ca.x * c - ca.z * s), cb.z - (ca.x * s + ca.z * c), e};
    }
  }
  return best;
}

// notable.ts:2965
inline void stJosephsHospital_355_BuenaVista(MeshBuilder& out, const Fit& fit) {
  const double ST = surfaceTag("stucco"), GL = surfaceTag("glass");
  MeshBuilder m;
  const Place T = sjPlace(fit.ring);
  const double fgrade = fit.grade ? *fit.grade : 0;
  auto gAt = [&](double x, double z) -> double { return jsMax(0, fit.groundAt ? fit.groundAt(x * T.c - z * T.s + T.tx, x * T.s + z * T.c + T.tz) : fgrade); };
  const Ring& ring = SJ_RING();
  const size_t n = ring.size();
  const double Y_E = 21.6 + jsMin(4, fgrade);
  for (size_t i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double l = std::hypot(b.x - a.x, b.z - a.z);
    if (l < 0.3) continue;
    const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l, nx = tz, nz = -tx, h = std::atan2(nx, nz);
    const double mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2;
    const double gE = jsMin(Y_E - 9, gAt(mx + nx * 1.5, mz + nz * 1.5));
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      m.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    auto slab = [&](double u0, double u1, double y0, double y1, double pr0, double pr1, const Rgb& c, double tag) {
      const V3 w = P((u0 + u1) / 2, (y0 + y1) / 2, (pr0 + pr1) / 2);
      boxAlong(m, w[0], w[1], w[2], (u1 - u0) / 2, (y1 - y0) / 2, (pr1 - pr0) / 2, h, c, tag);
    };
    auto open = [&](double u, double y0, double spring, double hw, double rise, const Rgb& c, double tag, double proud) {
      const V3 w = P(u, 0, 0);
      emOpening(m, w[0], w[2], tx, tz, nx, nz, y0, spring, hw, rise, c, tag, proud, 5);
    };
    const double yB = gE + 4.9;
    panel(0, l, -3, gE + 1.0, 0.03, SJ_WALL_LO, ST);
    panel(0, l, gE + 1.0, yB, 0, SJ_WALL, ST);
    panel(0, l, yB, Y_E, 0, SJ_WALL, ST);
    if (l < 1.2) continue;
    slab(-0.05, l + 0.05, yB, yB + 0.4, 0, 0.3, SJ_TRIM, ST);
    slab(-0.1, l + 0.1, Y_E - 0.7, Y_E, 0, 0.55, SJ_TRIM, ST);
    slab(-0.1, l + 0.1, Y_E - 1.05, Y_E - 0.7, 0, 0.3, SJ_WALL_LO, ST);
    if (l < 2.6) continue;
    const double k = jsMax(1, std::floor((l - 1.4) / 3.5));
    const double nF = jsMax(1, std::floor((Y_E - 1.4 - (yB + 0.9)) / 3.15));
    const double pitch = (Y_E - 1.4 - (yB + 0.9)) / nF;
    for (int j = 0; j < k; j++) {
      const double u = 0.7 + ((l - 1.4) * (j + 0.5)) / k;
      open(u, gE + 0.9, gE + 3.2, 1.05, 1.05, SJ_TRIM, ST, 0.07);
      open(u, gE + 0.95, gE + 3.2, 0.9, 0.9, SJ_GLASS, GL, 0.1);
      open(u, gE + 0.95, gE + 4.1, 0.03, 0, SJ_TRIM, ST, 0.13);
      for (int r = 0; r < nF; r++) {
        const double y0 = yB + 0.9 + pitch * r;
        open(u, y0, y0 + 1.85, 0.6, 0, SJ_TRIM, ST, 0.05);
        open(u, y0 + 0.07, y0 + 1.8, 0.5, 0, SJ_GLASS, GL, 0.09);
      }
    }
  }
  { Ring rv = ring; std::reverse(rv.begin(), rv.end()); capPolygonWithHoles(m, {rv}, Y_E, SJ_TAR, surfaceTag("concrete")); }
  auto wingRoof = [&](double cx, double cz, double dx, double dz, double hl, double hw, double y0, double rise, double over) {
    MeshBuilder sub;
    const double iz = hw + over - 0.3;
    emHip(sub, -hl - over, hl + over, -hw - over, hw + over, y0, rise, iz, iz, SJ_TILE);
    uberCopy(m, sub, Place{dx, dz, cx, cz, 0});
  };
  auto pavilion = [&](double cx, double cz, double dx, double dz, double hl, double hw, double hStage) {
    MeshBuilder sub;
    emBlock(sub, -hl, hl, -hw, hw, Y_E - 0.05, Y_E + hStage, SJ_WALL, ST);
    emBlock(sub, -hl - 0.3, hl + 0.3, -hw - 0.3, hw + 0.3, Y_E + hStage - 0.5, Y_E + hStage, SJ_TRIM, ST);
    struct C { P2 p, q; double nx, nz; };
    const C cs[4] = {{{-hl, -hw}, {hl, -hw}, 0, -1}, {{hl, -hw}, {hl, hw}, 1, 0}, {{hl, hw}, {-hl, hw}, 0, 1}, {{-hl, hw}, {-hl, -hw}, -1, 0}};
    for (const C& c : cs) emRow(sub, c.p, c.q, c.nx, c.nz, Y_E + 0.7, Y_E + 2.4, 0.5, 0.5, 3.4, SJ_GLASS, GL);
    emHip(sub, -hl - 1.0, hl + 1.0, -hw - 1.0, hw + 1.0, Y_E + hStage, 4.6, hw + 0.7, hw + 0.7, SJ_TILE);
    uberCopy(m, sub, Place{dx, dz, cx, cz, 0});
  };
  const P2 dB{0.182, 0.983}, dD{0.846, 0.533}, dA{0.985, -0.174};
  const double rise = 4.2;
  wingRoof(-0.2, -16.9, dA.x, dA.z, 14.2, 7.4, Y_E + 0.1, rise, 1.1);
  wingRoof(-16.08, 20.64, dB.x, dB.z, 27.0, 6.9, Y_E + 0.1, rise, 1.1);
  wingRoof(5.16, 58.84, dD.x, dD.z, 15.7, 7.6, Y_E + 0.1, rise, 1.1);
  pavilion(-22.75, -15.34, dB.x, dB.z, 9.4, 6.6, 3.0);
  const double CH[4][3] = {{-14, 12, 4.8}, {-10.5, 30, 4.4}, {4, 60, 4.2}, {-2, -18, 4.6}};
  for (const auto& ch : CH) {
    const double x = ch[0], z = ch[1], top = ch[2];
    emBlock(m, x - 0.6, x + 0.6, z - 0.5, z + 0.5, Y_E + 2, Y_E + 2 + top, SJ_WALL_LO, ST);
    emBlock(m, x - 0.75, x + 0.75, z - 0.65, z + 0.65, Y_E + 2 + top, Y_E + 2.3 + top, SJ_TRIM, ST);
  }
  uberCopy(out, m, T);
}

// ---- Paige Motor Car Company (notable.ts:3397-3563) ----
inline const Rgb PG_TC{0.85, 0.79, 0.64}, PG_TC_LT{0.9, 0.84, 0.7}, PG_TC_DK{0.74, 0.68, 0.54}, PG_WHITE{0.94, 0.94, 0.91}, PG_GLASS{0.13, 0.15, 0.18}, PG_INFILL{0.17, 0.18, 0.2}, PG_ROOF{0.4, 0.38, 0.36};
// notable.ts:3419
inline void paigeMotorCar_1699_VanNess(MeshBuilder& out, const Fit& fit) {
  const double CN = surfaceTag("concrete"), ST = surfaceTag("stucco"), GL = surfaceTag("glass");
  const Ring ring = ringOf(fit);
  const int n = (int)ring.size();
  const double TOP = 16, Y_SP = 4.3, Y_BELT = 7.2, Y_W0 = 8.1, Y_W1 = 14.0, Y_FR = 14.2;
  struct Info { int i; P2 a, b; double l, nx, nz; };
  std::vector<Info> info;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double l = jsOr1(std::hypot(b.x - a.x, b.z - a.z));
    info.push_back({i, a, b, l, (b.z - a.z) / l, -(b.x - a.x) / l});
  }
  for (const Info& e : info) {
    const P2 a = e.a, b = e.b; const double l = e.l, nx = e.nx, nz = e.nz;
    if (l < 0.5) continue;
    const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l;
    const double h = std::atan2(nx, nz);
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    auto slab = [&](double u0, double u1, double y0, double y1, double pr0, double pr1, const Rgb& c) {
      boxAlong(out, a.x + tx * (u0 + u1) / 2 + nx * (pr0 + pr1) / 2, (y0 + y1) / 2, a.z + tz * (u0 + u1) / 2 + nz * (pr0 + pr1) / 2,
               (u1 - u0) / 2, (y1 - y0) / 2, (pr1 - pr0) / 2, h, c, CN);
    };
    auto op = [&](double u, double y0, double y1, double hw, double rise, const Rgb& c, double tag, double proud, int seg) {
      emOpening(out, a.x + tx * u, a.z + tz * u, tx, tz, nx, nz, y0, y1, hw, rise, c, tag, proud, seg);
    };
    const bool isStreet = e.l > 12 && (e.nz < -0.85 || e.nx > 0.85);
    if (!isStreet) {
      panel(0, l, -3, TOP, 0, PG_TC_DK, CN);
      slab(-0.1, l + 0.1, TOP - 1.4, TOP, 0, 0.9, PG_TC);
      continue;
    }
    panel(0, l, -3, TOP, 0, PG_TC, CN);
    slab(-0.1, l + 0.1, 0, 0.45, 0, 0.3, PG_TC_DK);
    const double kb = jsMax(3, jsRound(l / 5.2));
    const double w = l / kb;
    const double hw = w / 2 - 0.62;
    for (int j = 0; j <= kb; j++) {
      const double u = w * j, u0 = jsMax(0, u - 0.62), u1 = jsMin(l, u + 0.62);
      slab(u0, u1, 0.45, Y_SP, 0, 0.3, PG_TC);
      slab(u0 - 0.06, u1 + 0.06, Y_SP, Y_SP + 0.22, 0, 0.36, PG_TC_LT);
    }
    for (int j = 0; j < kb; j++) {
      const double uc = w * (j + 0.5);
      op(uc, 0.45, Y_SP, hw + 0.32, hw + 0.32, PG_TC_LT, CN, 0.12, 10);
      op(uc, 0.45, Y_SP, hw, hw, PG_INFILL, GL, 0.22, 10);
      op(uc, 0.7, 2.4, hw - 0.1, 0, PG_GLASS, GL, 0.26, 8);
      op(uc, 2.9, Y_SP + 0.8, hw - 0.3, 0, PG_GLASS, GL, 0.26, 8);
      for (double s : {-1.0, 0.0, 1.0}) op(uc + s * hw * 0.55, 0.7, Y_SP + 0.8, 0.04, 0, Rgb{0.3, 0.31, 0.33}, ST, 0.3, 8);
      slab(uc - 0.14, uc + 0.14, Y_SP + hw + 0.3, Y_SP + hw + 0.85, 0.08, 0.3, PG_TC_LT);
      if (j > 0) {
        const double um = w * j, yc = Y_SP + 2.35;
        for (int k = 0; k < 8; k++) {
          const double a0 = (k / 8.0) * M_PI * 2, a1 = ((k + 1) / 8.0) * M_PI * 2, r = 0.38;
          out.quad({{P(um + std::cos(a0) * r, yc + std::sin(a0) * r, 0.2), P(um + std::cos(a1) * r, yc + std::sin(a1) * r, 0.2),
                     P(um + std::cos(a1) * r * 0.55, yc + std::sin(a1) * r * 0.55, 0.2), P(um + std::cos(a0) * r * 0.55, yc + std::sin(a0) * r * 0.55, 0.2)}},
                   V3{nx, 0, nz}, UVN, PG_TC_DK, CN);
        }
        slab(um - 0.22, um + 0.22, yc - 0.22, yc + 0.22, 0.04, 0.2, PG_TC_LT);
      }
    }
    slab(-0.1, l + 0.1, Y_BELT - 0.5, Y_BELT + 0.15, 0, 0.5, PG_TC_LT);
    slab(-0.1, l + 0.1, Y_BELT + 0.15, Y_BELT + 0.4, 0, 0.35, PG_TC);
    for (int j = 0; j <= kb; j++) {
      const double u = w * j, u0 = jsMax(0, u - 0.5), u1 = jsMin(l, u + 0.5);
      slab(u0, u1, Y_BELT + 0.4, Y_FR, 0, 0.3, PG_TC_LT);
      slab(u0 - 0.06, u1 + 0.06, Y_FR - 0.35, Y_FR, 0, 0.36, PG_TC);
      slab(u0 - 0.06, u1 + 0.06, Y_BELT + 0.4, Y_BELT + 0.6, 0, 0.36, PG_TC);
    }
    const double whw = w / 2 - 0.55;
    for (int j = 0; j < kb; j++) {
      const double uc = w * (j + 0.5);
      op(uc, Y_W0, Y_W1, whw + 0.1, 0, PG_TC_DK, CN, 0.06, 8);
      op(uc, Y_W0, Y_W1, whw, 0, PG_GLASS, GL, 0.14, 8);
      for (double s : {-1.0, 1.0}) op(uc + s * whw / 3, Y_W0, Y_W1, 0.04, 0, PG_WHITE, ST, 0.2, 8);
      for (double y : {Y_W0, 9.1, 10.1, 11.0, 11.5, 12.5, 13.5, Y_W1 - 0.08}) panel(uc - whw, uc + whw, y, y + 0.08, 0.2, PG_WHITE, ST);
      for (double s : {-1.0, 1.0}) panel(uc + s * whw - 0.04, uc + s * whw + 0.04, Y_W0, Y_W1, 0.2, PG_WHITE, ST);
    }
    panel(0, l, Y_FR, TOP - 1.0, 0.06, PG_TC, CN);
    slab(-0.15, l + 0.15, Y_FR, Y_FR + 0.25, 0, 0.5, PG_TC_LT);
    for (double u = 0.15; u < l - 0.15; u += 0.55) slab(u, u + 0.28, Y_FR + 0.25, Y_FR + 0.6, 0.3, 0.55, PG_TC_DK);
    for (double u = 0.3; u < l - 0.3; u += 1.5) slab(u, u + 0.4, Y_FR + 0.6, TOP - 0.45, 0.4, 0.95, PG_TC_LT);
    slab(-0.4, l + 0.4, TOP - 0.55, TOP, 0, 1.2, PG_TC);
  }
  capPolygonWithHoles(out, {ring}, TOP - 0.2, PG_ROOF, CN);
}

// ---- Rialto Building (notable.ts:3072-3247) ----
inline const Rgb RB_BRICK{0.69, 0.53, 0.38}, RB_BRICK_LT{0.74, 0.58, 0.42}, RB_BRICK_DK{0.62, 0.47, 0.34}, RB_STONE{0.74, 0.69, 0.6}, RB_CORN{0.78, 0.72, 0.62},
  RB_GLASS{0.13, 0.16, 0.19}, RB_SHOP{0.1, 0.13, 0.15}, RB_FRAME{0.72, 0.68, 0.6}, RB_ROOF{0.4, 0.38, 0.36};
// notable.ts:3089
inline void rialtoBuilding_116_NewMontgomery(MeshBuilder& out, const Fit& fit) {
  const double BK = surfaceTag("brick"), ST = surfaceTag("stucco"), GL = surfaceTag("glass");
  const Ring ring = ringOf(fit);
  const int n = (int)ring.size();
  const double TOP = 34, Y_BASE = 7.6, Y_FR = 30.6, Y_FRT = 32.4;
  struct Info { int i; P2 a, b; double l, nx, nz; };
  std::vector<Info> info;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double l = jsOr1(std::hypot(b.x - a.x, b.z - a.z));
    info.push_back({i, a, b, l, (b.z - a.z) / l, -(b.x - a.x) / l});
  }
  auto isFront = [](const Info& e) { return e.l > 12 && e.nz < -0.85; };
  auto isMission = [](const Info& e) { return e.l > 12 && e.nx > 0.85; };
  int entr = -1; double entrL = 0; bool any = false;
  for (const Info& e : info) if (isFront(e)) { if (!any || e.l > entrL) { entr = e.i; entrL = e.l; } any = true; }
  for (const Info& e : info) {
    const P2 a = e.a, b = e.b; const double l = e.l, nx = e.nx, nz = e.nz;
    if (l < 0.5) continue;
    const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l;
    const double h = std::atan2(nx, nz);
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    auto slab = [&](double u0, double u1, double y0, double y1, double pr0, double pr1, const Rgb& c) {
      boxAlong(out, a.x + tx * (u0 + u1) / 2 + nx * (pr0 + pr1) / 2, (y0 + y1) / 2, a.z + tz * (u0 + u1) / 2 + nz * (pr0 + pr1) / 2,
               (u1 - u0) / 2, (y1 - y0) / 2, (pr1 - pr0) / 2, h, c, ST);
    };
    auto op = [&](double u, double y0, double y1, double hw, double rise, const Rgb& c, double tag, double proud, int seg = 6) {
      emOpening(out, a.x + tx * u, a.z + tz * u, tx, tz, nx, nz, y0, y1, hw, rise, c, tag, proud, seg);
    };
    const bool street = isFront(e) || isMission(e);
    if (!street) {
      panel(0, l, -3, TOP, 0, RB_BRICK_DK, BK);
      for (double y = 2; y < TOP - 1; y += 3.2) panel(0, l, y, y + 0.06, 0.015, RB_BRICK, BK);
      if (l > 4) {
        const double k = std::floor((l - 1.5) / 3.4);
        for (int j = 0; j < k; j++) {
          const double u = 0.75 + ((l - 1.5) * (j + 0.5)) / k;
          for (int r = 0; r < 8; r++) {
            const double y0 = 3.2 + 3.35 * r;
            panel(u - 0.55, u + 0.55, y0, y0 + 1.7, 0.06, RB_GLASS, GL);
          }
        }
      }
      slab(-0.1, l + 0.1, TOP - 1.0, TOP, 0, 0.45, RB_CORN);
      continue;
    }
    panel(0, l, -3, TOP, 0, RB_BRICK, BK);
    for (double y = 8.2; y < Y_FR; y += 1.6) panel(0, l, y, y + 0.05, 0.015, RB_BRICK_LT, BK);
    panel(0, l, -3, Y_BASE, 0.1, RB_STONE, BK);
    slab(-0.1, l + 0.1, Y_BASE, Y_BASE + 0.55, 0, 0.4, RB_STONE);
    slab(-0.1, l + 0.1, 0, 0.5, 0, 0.3, RB_STONE);
    const double kb = jsMax(2, jsRound(l / 5.0));
    const double w = l / kb;
    const int door = e.i == entr ? (int)std::floor(kb / 2) : -1;
    for (int j = 0; j <= kb; j++) {
      const double u = w * j;
      const double u0 = jsMax(0, u - 0.62), u1 = jsMin(l, u + 0.62);
      slab(u0, u1, 0.5, Y_BASE, 0, 0.28, RB_STONE);
      for (double y = 1.4; y < Y_BASE; y += 0.95) panel(u0, u1, y, y + 0.07, 0.29, RB_FRAME, ST);
    }
    for (int j = 0; j < kb; j++) {
      const double uc = w * (j + 0.5), hw = w / 2 - 0.85;
      if (j == door) {
        op(uc, 0, 3.6, hw + 0.2, hw + 0.2, RB_STONE, BK, 0.34, 10);
        op(uc, 0, 3.4, hw - 0.25, hw - 0.25, RB_SHOP, GL, 0.4, 10);
        op(uc, 0, 3.4, 0.05, hw - 0.25, RB_FRAME, ST, 0.44, 10);
        slab(uc - hw - 0.5, uc + hw + 0.5, 0.5, 0.75, 0, 0.7, RB_STONE);
        slab(uc - 0.45, uc + 0.45, 3.4 + hw + 0.1, 3.4 + hw + 1.1, 0.34, 0.6, RB_STONE);
        slab(uc - hw - 0.3, uc + hw + 0.3, 6.0, 7.0, 0.28, 0.5, RB_CORN);
        panel(uc - hw, uc + hw, 6.25, 6.7, 0.51, Rgb{0.42, 0.38, 0.33}, ST);
        continue;
      }
      op(uc, 0.9, 3.3, hw, 0, RB_SHOP, GL, 0.16);
      op(uc, 0.9, 3.3, 0.05, 0, RB_FRAME, ST, 0.2);
      op(uc, 4.0, 6.6, hw, 0, RB_SHOP, GL, 0.16);
      op(uc, 4.0, 6.6, 0.05, 0, RB_FRAME, ST, 0.2);
      slab(uc - hw - 0.15, uc + hw + 0.15, 3.3, 4.0, 0.08, 0.3, RB_STONE);
      slab(uc - hw - 0.15, uc + hw + 0.15, 6.6, 6.9, 0.08, 0.32, RB_STONE);
    }
    for (int j = 0; j < kb; j++) {
      const double uc = w * (j + 0.5), hw = jsMin(w / 2 - 0.75, 2.0);
      for (int r = 0; r < 7; r++) {
        const double y0 = 8.8 + 3.2 * r, y1 = y0 + 2.0;
        op(uc, y0 - 0.2, y1 + 0.25, hw + 0.18, 0, RB_STONE, BK, 0.1);
        op(uc, y0, y1, hw, 0, RB_GLASS, GL, 0.18);
        for (double s : {-1.0, 1.0}) op(uc + s * hw / 3, y0, y1, 0.06, 0, RB_FRAME, ST, 0.22);
        slab(uc - hw - 0.3, uc + hw + 0.3, y0 - 0.38, y0 - 0.2, 0, 0.26, RB_STONE);
      }
    }
    panel(0, l, Y_FR, Y_FRT, 0.05, RB_CORN, ST);
    for (int j = 0; j < kb; j++) {
      const double uc = w * (j + 0.5);
      for (double s : {-1.0, 1.0}) {
        op(uc + s * 0.85, 30.95, 32.05, 0.4, 0, RB_STONE, BK, 0.12);
        op(uc + s * 0.85, 31.05, 31.95, 0.3, 0, RB_GLASS, GL, 0.18);
      }
      slab(uc - 0.3, uc + 0.3, Y_FR + 0.1, Y_FRT - 0.1, 0.05, 0.2, RB_STONE);
    }
    slab(-0.1, l + 0.1, Y_FR - 0.35, Y_FR, 0, 0.5, RB_STONE);
    slab(-0.2, l + 0.2, Y_FRT, Y_FRT + 0.4, 0, 0.7, RB_CORN);
    for (double u = 0.2; u < l - 0.2; u += 1.0) slab(u, u + 0.5, Y_FRT + 0.4, Y_FRT + 0.8, 0.3, 0.75, RB_CORN);
    slab(-0.4, l + 0.4, Y_FRT + 0.8, TOP - 0.35, 0, 1.45, RB_CORN);
    slab(-0.5, l + 0.5, TOP - 0.35, TOP, 0, 1.6, RB_STONE);
  }
  capPolygonWithHoles(out, {ring}, TOP - 0.2, RB_ROOF, surfaceTag("concrete"));
}

inline bool has(const std::string& key) { return key == "stJosephsHospital_355_BuenaVista" || key == "paigeMotorCar_1699_VanNess" || key == "rialtoBuilding_116_NewMontgomery"; }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "stJosephsHospital_355_BuenaVista") stJosephsHospital_355_BuenaVista(out, fit);
  else if (key == "paigeMotorCar_1699_VanNess") paigeMotorCar_1699_VanNess(out, fit);
  else if (key == "rialtoBuilding_116_NewMontgomery") rialtoBuilding_116_NewMontgomery(out, fit);
  else return false;
  return true;
}

}  // namespace sf_notable_f_ts
}  // namespace geo
