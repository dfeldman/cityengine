// landmarks/sf/districts/notable.ts — block-scale mid-rises (lmT13). Line-by-line; `// notable.ts:N` tags.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "sf_notable_b.hpp"
#include "../building_ivy.hpp"

namespace geo {
namespace sf_notable_e_ts {

using sf_notable_b_ts::ringOf;
using sf_notable_b_ts::UVN;
using sf_notable_b_ts::ecInset;
using sf_notable_b_ts::ecSoffit;
using sf_notable_b_ts::frontEdge;
using sf_ec4_ts::walls;
using std::array;

// notable.ts:7350
inline const Rgb VN_SAND{0.7, 0.64, 0.52}, VN_TAN{0.62, 0.5, 0.35}, VN_SPAN{0.5, 0.44, 0.34}, VN_GLASS{0.13, 0.15, 0.18}, VN_STORE{0.23, 0.24, 0.25};

// notable.ts:7368
inline void decoBlock_1015_VanNess(MeshBuilder& out, const Fit& fit) {
  const double CN = surfaceTag("concrete"), ST = surfaceTag("stucco"), GL = surfaceTag("glass");
  const Ring ring = ringOf(fit);
  const size_t n = ring.size();
  const double TOP = 25, Y_G = 4.4, Y_B = 10.4, FL = 2.9;
  for (size_t i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double l = std::hypot(b.x - a.x, b.z - a.z);
    if (l < 0.5) continue;
    const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l, nx = tz, nz = -tx;
    const double h = std::atan2(nx, nz);
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    auto slab = [&](double u0, double u1, double y0, double y1, double pr0, double pr1, const Rgb& c) {
      boxAlong(out, a.x + tx * (u0 + u1) / 2 + nx * (pr0 + pr1) / 2, (y0 + y1) / 2, a.z + tz * (u0 + u1) / 2 + nz * (pr0 + pr1) / 2,
               (u1 - u0) / 2, (y1 - y0) / 2, (pr1 - pr0) / 2, h, c, CN);
    };
    const bool street = l > 8 && (nz < -0.7 || nx > 0.7);
    panel(0, l, -3, TOP, 0, street ? VN_SPAN : VN_SAND, CN);
    if (!street) {
      for (double u = 2; u < l - 1.2; u += 3.4) for (int f = 0; f < 8; f++) {
        const double y = f == 0 ? 1.2 : Y_G + (f - 1) * FL + 0.7;
        panel(u, u + 1.2, y, y + 1.5, 0.05, VN_GLASS, GL);
      }
      slab(-0.1, l + 0.1, TOP - 0.5, TOP, 0, 0.3, VN_TAN);
      continue;
    }
    const double kb = jsMax(3, jsRound(l / 2.9)), w = l / kb;
    panel(0, l, -3, Y_B, 0.02, VN_TAN, CN);
    panel(0, l, 0.3, Y_G - 0.5, 0.06, VN_STORE, ST);
    for (int j = 0; j < kb; j++) {
      const double uc = w * (j + 0.5);
      panel(uc - w * 0.36, uc + w * 0.36, 0.6, Y_G - 0.7, 0.1, VN_GLASS, GL);
      for (int f = 0; f < 2; f++) {
        const double y0 = Y_G + f * 3.0 + 0.6;
        panel(uc - w * 0.3, uc + w * 0.3, y0, y0 + 1.6, 0.08, VN_GLASS, GL);
        slab(uc - w * 0.33, uc + w * 0.33, y0 + 1.6, y0 + 1.85, 0, 0.18, VN_SAND);
      }
    }
    for (int j = 0; j <= kb; j++) {
      const double u = w * j;
      slab(jsMax(0, u - 0.35), jsMin(l, u + 0.35), 0, Y_B, 0, 0.22, VN_TAN);
    }
    slab(-0.05, l + 0.05, Y_G - 0.5, Y_G - 0.1, 0, 0.3, VN_SAND);
    slab(-0.05, l + 0.05, Y_B - 0.25, Y_B + 0.15, 0, 0.45, VN_SAND);
    for (int j = 0; j < kb; j++) {
      const double uc = w * (j + 0.5);
      for (int f = 0; f < 5; f++) {
        const double y0 = Y_B + 0.15 + f * FL;
        panel(uc - w * 0.2, uc + w * 0.2, y0 + 0.85, y0 + 2.35, 0.07, VN_GLASS, GL);
      }
      slab(uc - w * 0.3, uc + w * 0.3, TOP - 0.5, TOP - 0.1, 0, 0.35, VN_SAND);
    }
    for (int j = 0; j <= kb; j++) {
      const double u = w * j, u0 = jsMax(0, u - 0.8), u1 = jsMin(l, u + 0.8);
      slab(u0, u1, Y_B + 0.15, TOP, 0, 0.4, VN_SAND);
      const bool tall = j % 2 == 0; const double H = TOP + (tall ? 2.6 : 1.6);
      slab(u0 + 0.1, u1 - 0.1, TOP, H - 0.7, 0, 0.4, VN_SAND);
      slab(u0 - 0.08, u1 + 0.08, H - 0.7, H, -0.05, 0.48, VN_TAN);
      slab(u0 + 0.12, u1 - 0.12, H, H + 0.25, 0, 0.36, VN_SAND);
    }
  }
  capPolygonWithHoles(out, {ring}, TOP - 0.2, Rgb{0.45, 0.43, 0.4}, CN);
}

// notable.ts:7964
inline void hotelVia_138_King(MeshBuilder& out, const Fit& fit) {
  const double CN = surfaceTag("concrete"), GL = surfaceTag("glass");
  const Rgb WALL{0.6, 0.36, 0.24}, BAND{0.86, 0.85, 0.82}, GLZ{0.2, 0.25, 0.29}, LOBBY{0.15, 0.17, 0.19};
  const Ring ring = ringOf(fit);
  const double LOB = 8, FL = 3.1, ROOMS = 10, ROOF = LOB + ROOMS * FL, TOP = ROOF + 4.2;
  const int fi = frontEdge(ring);
  const int nr = (int)ring.size();
  for (int i = 0; i < nr; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % nr];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    if (L < 0.5) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx, h = std::atan2(nx, nz);
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    const bool street = i == fi || i == (fi + nr - 1) % nr;
    panel(0, L, 0, LOB, -0.4, LOBBY, GL);
    for (double u = 0; u <= L + 0.01; u += L / jsMax(2, jsRound(L / 7))) {
      boxAlong(out, a.x + tx * u + nx * 0.05, LOB / 2, a.z + tz * u + nz * 0.05, 0.45, LOB / 2, 0.45, h, WALL, CN);
    }
    if (i == fi) boxAlong(out, a.x + tx * L * 0.55 + nx * 1.6, LOB * 0.5, a.z + tz * L * 0.55 + nz * 1.6, 4, 0.15, 1.6, h, LOBBY, CN);
    panel(0, L, LOB, ROOF, 0, WALL, CN);
    const double n = jsMax(1, jsRound(L / 3.4)), w = L / n;
    for (int k = 0; k < n; k++) {
      const double u = (k + 0.5) * w;
      if (street || k % 2 == 0) {
        if (street && k % 3 != 1) panel(u - 1.15, u + 1.15, LOB, ROOF, 0.05, BAND, CN);
        for (int f = 0; f < ROOMS; f++) panel(u - 0.65, u + 0.65, LOB + f * FL + 0.9, LOB + f * FL + 2.6, 0.08, GLZ, GL);
      }
    }
    boxAlong(out, a.x + tx * L / 2 + nx * 0.25, LOB + 0.25, a.z + tz * L / 2 + nz * 0.25, L / 2 + 0.25, 0.25, 0.25, h, BAND, CN);
    boxAlong(out, a.x + tx * L / 2 + nx * 0.2, ROOF + 0.3, a.z + tz * L / 2 + nz * 0.2, L / 2 + 0.2, 0.3, 0.2, h, WALL, CN);
    panel(1.5, L - 1.5, ROOF, TOP, -1.5, Rgb{0.5, 0.33, 0.24}, CN);
    for (double u = 0.3; u < L; u += 1.6) boxAlong(out, a.x + tx * u + nx * 0.1, ROOF + 1.05, a.z + tz * u + nz * 0.1, 0.03, 0.45, 0.03, h, Rgb{0.3, 0.3, 0.32}, CN);
    boxAlong(out, a.x + tx * L / 2 + nx * 0.1, ROOF + 1.5, a.z + tz * L / 2 + nz * 0.1, L / 2, 0.03, 0.03, h, Rgb{0.3, 0.3, 0.32}, CN);
  }
  capPolygonWithHoles(out, {ring}, ROOF + 0.05, Rgb{0.42, 0.4, 0.38}, CN);
  P2 c{0, 0};
  for (const P2& p : ring) c = {c.x + p.x / ring.size(), c.z + p.z / ring.size()};
  Ring inner;
  for (const P2& p : ring) { const double d = jsOr1(std::hypot(p.x - c.x, p.z - c.z)), k = jsMax(0, d - 2.1) / d; inner.push_back({c.x + (p.x - c.x) * k, c.z + (p.z - c.z) * k}); }
  capPolygonWithHoles(out, {inner}, TOP, Rgb{0.36, 0.35, 0.34}, CN);
  const P2 a0 = ring[fi], b0 = ring[(fi + 1) % nr];
  const double L0 = std::hypot(b0.x - a0.x, b0.z - a0.z);
  const double tx0 = (b0.x - a0.x) / L0, tz0 = (b0.z - a0.z) / L0, h0 = std::atan2(tz0, -tx0);
  const double bx = a0.x + tx0 * 2.2 + tz0 * 0.6, bz = a0.z + tz0 * 2.2 - tx0 * 0.6;
  for (int f = 0; f < ROOMS; f++) boxAlong(out, bx, LOB + f * FL + 1.6, bz, 1.9, 1.2, 1.0, h0, GLZ, GL);
  boxAlong(out, bx - tz0 * 1.5, ROOF + 2.2, bz + tx0 * 1.5, 2.2, 2.2, 2.2, h0, GLZ, GL);
  boxAlong(out, bx - tz0 * 1.5, ROOF + 4.6, bz + tx0 * 1.5, 2.6, 0.2, 2.6, h0, Rgb{0.3, 0.3, 0.32}, CN);
}

// notable.ts:8043
inline void websterBridge_Geary(MeshBuilder& out, const Fit&) {
  const double ST = surfaceTag("metal"), CN = surfaceTag("concrete");
  const Rgb RED{0.66, 0.24, 0.14}, BLACK{0.09, 0.09, 0.1}, DECK{0.62, 0.6, 0.56}, LAMP{0.95, 0.9, 0.78};
  const double HL = 30, HW = 1.8;
  box(out, 0, -0.25, 0, HW + 0.15, 0.25, HL, DECK, CN);
  auto depth = [&](double z) -> double { return 0.6 + 1.3 * std::pow(z / HL, 2); };
  for (double sx : {-1.0, 1.0}) {
    const double x = sx * (HW + 0.2);
    for (double z = -HL; z < HL - 0.01; z += 2) {
      const double z1 = jsMin(HL, z + 2), b0 = -depth(z), b1 = -depth(z1);
      out.quad({{{x, b0, z}, {x, b1, z1}, {x, 0.3, z1}, {x, 0.3, z}}}, V3{sx, 0, 0}, UVN, RED, ST);
      out.quad({{{x - sx * 0.25, b1, z1}, {x - sx * 0.25, b0, z}, {x - sx * 0.25, 0.3, z}, {x - sx * 0.25, 0.3, z1}}}, V3{-sx, 0, 0}, UVN, RED, ST);
      out.quad({{{x, b0, z}, {x - sx * 0.25, b0, z}, {x - sx * 0.25, b1, z1}, {x, b1, z1}}}, V3{0, -1, 0}, UVN, Rgb{0.5, 0.18, 0.11}, ST);
    }
    box(out, x - sx * 0.12, 0.35, 0, 0.14, 0.05, HL, RED, ST);
    for (double z = -HL; z <= HL; z += 1.5) box(out, x - sx * 0.12, 0.95, z, 0.03, 0.55, 0.03, BLACK, ST);
    box(out, x - sx * 0.12, 1.5, 0, 0.04, 0.04, HL, BLACK, ST);
    box(out, x - sx * 0.12, 0.95, 0, 0.02, 0.02, HL, BLACK, ST);
    for (double z = -HL + 4; z <= HL - 4; z += 8) {
      box(out, x - sx * 0.12, 1.4, z, 0.07, 1.05, 0.07, RED, ST);
      box(out, x - sx * 0.12, 2.6, z, 0.2, 0.18, 0.2, LAMP, 0);
      box(out, x - sx * 0.12, 2.83, z, 0.28, 0.05, 0.28, BLACK, ST);
    }
  }
  for (double z : {-17.0, 4.0, 18.0}) for (double sx : {-1.0, 1.0}) {
    const double x = sx * 1.1, top = -depth(z), bot = -9;
    out.quad({{{x - 0.25, bot, z - 0.25}, {x + 0.25, bot, z - 0.25}, {x + 0.45, top, z - 0.45}, {x - 0.45, top, z - 0.45}}}, V3{0, 0.03, -1}, UVN, RED, ST);
    out.quad({{{x + 0.25, bot, z + 0.25}, {x - 0.25, bot, z + 0.25}, {x - 0.45, top, z + 0.45}, {x + 0.45, top, z + 0.45}}}, V3{0, 0.03, 1}, UVN, RED, ST);
    out.quad({{{x + 0.25, bot, z - 0.25}, {x + 0.25, bot, z + 0.25}, {x + 0.45, top, z + 0.45}, {x + 0.45, top, z - 0.45}}}, V3{1, 0.03, 0}, UVN, RED, ST);
    out.quad({{{x - 0.25, bot, z + 0.25}, {x - 0.25, bot, z - 0.25}, {x - 0.45, top, z - 0.45}, {x - 0.45, top, z + 0.45}}}, V3{-1, 0.03, 0}, UVN, RED, ST);
    box(out, x, bot + 1.2, z, 0.34, 1.2, 0.34, BLACK, ST);
  }
}

// notable.ts:7475
inline void marltonManor_Jones_Eddy(MeshBuilder& out, const Fit& fit) {
  const Rgb MM_WALL{0.47, 0.52, 0.45}, MM_TRIM{0.82, 0.82, 0.78}, MM_CORN{0.6, 0.63, 0.58}, MM_BASE{0.185, 0.19, 0.2}, MM_BAND{0.3, 0.34, 0.31};
  const Rgb MM_GLASS{0.17, 0.21, 0.25}, MM_SHOP{0.24, 0.3, 0.32}, MM_AWN{0.2, 0.34, 0.3};
  const double ST = surfaceTag("stucco"), MT = surfaceTag("metal"), GL = surfaceTag("glass");
  const Ring ring = ringOf(fit);
  const int n = (int)ring.size();
  const double Y0 = -3, YB = 4.6, FL = 2.8, YT = YB + 7 * FL, YC = YT + 0.2, YF = YC + 1.0, YTOP = YC + 2.3;
  struct Info { P2 a, b; double l, tx, tz, nx, nz; };
  std::vector<Info> info;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double hh = std::hypot(b.x - a.x, b.z - a.z);
    const double l = hh == 0 ? 1e-6 : hh;
    info.push_back({a, b, l, (b.x - a.x) / l, (b.z - a.z) / l, (b.z - a.z) / l, -(b.x - a.x) / l});
  }
  std::vector<P2> vo;
  for (int k = 0; k < n; k++) {
    const Info& e0 = info[(k + n - 1) % n]; const Info& e1 = info[k];
    const double kk = jsMax(0.35, 1 + e0.nx * e1.nx + e0.nz * e1.nz);
    vo.push_back({(e0.nx + e1.nx) / kk, (e0.nz + e1.nz) / kk});
  }
  int eddy = -1;
  for (int i = 0; i < n; i++) {
    const Info& e = info[i];
    if (e.l > 10 && e.nz < -0.7 && (eddy < 0 || (e.a.z + e.b.z) < (info[eddy].a.z + info[eddy].b.z))) eddy = i;
  }
  if (eddy < 0) eddy = 0;
  const int nxt = (eddy + 1) % n, prv = (eddy + n - 1) % n;
  const int jones = info[nxt].l >= info[prv].l ? nxt : prv;
  const bool cornerAtEnd = jones == nxt;
  for (int ei = 0; ei < n; ei++) {
    const Info& I = info[ei];
    const P2 a = I.a, b = I.b; const double l = I.l, tx = I.tx, tz = I.tz, nx = I.nx, nz = I.nz;
    if (l < 0.5) continue;
    const double h = std::atan2(nx, nz);
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      if (u1 - u0 < 0.01) return;
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    auto slab = [&](double u0, double u1, double y0, double y1, double pr0, double pr1, const Rgb& c, double tag) {
      boxAlong(out, a.x + tx * (u0 + u1) / 2 + nx * (pr0 + pr1) / 2, (y0 + y1) / 2, a.z + tz * (u0 + u1) / 2 + nz * (pr0 + pr1) / 2,
               (u1 - u0) / 2, (y1 - y0) / 2, (pr1 - pr0) / 2, h, c, tag);
    };
    const bool isEddy = ei == eddy, isJones = ei == jones;
    const bool street = isEddy || isJones;
    const P2 va = vo[ei], vb = vo[(ei + 1) % n];
    auto A = [&](double y, double off) -> V3 { return {a.x + va.x * off, y, a.z + va.z * off}; };
    auto B = [&](double y, double off) -> V3 { return {b.x + vb.x * off, y, b.z + vb.z * off}; };
    panel(0, l, Y0, YC, 0, MM_WALL, ST);
    out.quad({{A(YC, 0), B(YC, 0), B(YF, 1.4), A(YF, 1.4)}}, V3{nx * 0.72, -0.69, nz * 0.72}, UVN, MM_CORN, ST);
    out.quad({{A(YF, 1.4), B(YF, 1.4), B(YTOP, 1.4), A(YTOP, 1.4)}}, V3{nx, 0, nz}, UVN, MM_CORN, ST);
    out.quad({{A(YTOP, 1.4), B(YTOP, 1.4), B(YTOP + 0.35, -0.8), A(YTOP + 0.35, -0.8)}}, V3{nx * 0.5, 0.85, nz * 0.5}, UVN, MM_CORN, ST);
    if (l < 3) continue;
    if (!street) {
      if (I.l < 8 || (std::fabs(nx) > 0.7 && nx > 0)) continue;
      const double cols = jsMax(1, jsRound(l / 4.5));
      for (int c = 0; c < cols; c++) {
        const double uc = l * (c + 0.5) / cols;
        for (int f = 0; f < 7; f++) panel(uc - 0.55, uc + 0.55, YB + f * FL + 0.7, YB + f * FL + 2.1, 0.05, MM_GLASS, GL);
      }
      continue;
    }
    panel(0, l, Y0, YB, 0.12, MM_BASE, ST);
    const double nw = jsMax(2, jsRound((l - 2) / 4)), pw = (l - 2) / nw;
    for (int k = 0; k < nw; k++) {
      const double u0 = 1 + k * pw + 0.25;
      panel(u0, u0 + pw - 0.5, 0.4, 3.5, 0.15, MM_SHOP, GL);
      slab(u0 - 0.3, u0 + 0.0, 0, 3.7, 0.12, 0.3, MM_BAND, ST);
    }
    slab(0, l, 3.7, YB + 0.15, 0.1, 0.32, MM_BAND, ST);
    if (isEddy) { for (double f : {0.3, 0.7}) slab(l * f, l * f + 4, 3.0, 3.4, 0.12, 1.3, MM_AWN, MT); }
    else slab(l * 0.55, l * 0.55 + 4, 3.0, 3.4, 0.12, 1.3, MM_AWN, MT);
    slab(0, l, YB + FL + 0.95, YB + FL + 1.2, 0, 0.22, MM_BAND, ST);
    slab(0, l, YT - 0.45, YT - 0.2, 0, 0.3, MM_TRIM, ST);
    slab(0, l, YC - 0.25, YC + 0.05, 0, 0.45, MM_BAND, ST);
    auto du = [&](double d) -> double { return cornerAtEnd == isEddy ? l - d : d; };
    const double bayC[3] = {du(2.3), du(12.0), du(20.5)};
    const double bw = 4.2, pr = 0.65;
    for (double bc : bayC) {
      if (bc - bw / 2 < 0.2 || bc + bw / 2 > l - 0.2) continue;
      const double y0 = YB + 0.5, y1 = YT - 0.4;
      slab(bc - bw / 2, bc + bw / 2, y0, y1, 0.02, pr, MM_WALL, ST);
      for (int f = 0; f < 7; f++) {
        const double yf = YB + f * FL;
        slab(bc - bw / 2 - 0.1, bc + bw / 2 + 0.1, yf - 0.05, yf + 0.2, 0, pr + 0.1, MM_TRIM, ST);
        for (int w = 0; w < 3; w++) {
          const double uc = bc - bw / 2 + bw * (w + 0.5) / 3;
          panel(uc - 0.46, uc + 0.46, yf + 0.65, yf + 2.2, pr + 0.02, MM_GLASS, GL);
          panel(uc - 0.55, uc + 0.55, yf + 0.55, yf + 0.65, pr + 0.04, MM_TRIM, ST);
          panel(uc - 0.04, uc + 0.04, yf + 0.65, yf + 2.2, pr + 0.04, MM_TRIM, ST);
        }
      }
      slab(bc - bw / 2 - 0.1, bc + bw / 2 + 0.1, y1 - 0.1, y1 + 0.2, 0, pr + 0.15, MM_TRIM, ST);
    }
    const double nc = jsMax(2, jsRound((l - 1.6) / 3.0)), pit = (l - 1.6) / nc;
    for (int c = 0; c < nc; c++) {
      const double uc = 0.8 + pit * (c + 0.5);
      bool near = false;
      for (double bc : bayC) if (std::fabs(uc - bc) < bw / 2 + 0.9) near = true;
      if (near) continue;
      for (int f = 0; f < 7; f++) {
        const double yf = YB + f * FL;
        panel(uc - 0.75, uc + 0.75, yf + 0.55, yf + 2.25, 0.06, MM_TRIM, ST);
        panel(uc - 0.62, uc + 0.62, yf + 0.65, yf + 2.15, 0.09, MM_GLASS, GL);
        panel(uc - 0.04, uc + 0.04, yf + 0.65, yf + 2.15, 0.11, MM_TRIM, ST);
      }
    }
  }
  Ring top;
  for (int k = 0; k < n; k++) top.push_back({ring[k].x - vo[k].x * 1.0, ring[k].z - vo[k].z * 1.0});
  capPolygonWithHoles(out, {top}, YTOP + 0.3, MM_CORN, ST);
}

// ec4-podium.ts:80 onEdge / :102 piers
inline void ecOnEdge(MeshBuilder& out, const Ring& ring, int i, double t, double off, double w, double d, double y0, double y1, const Rgb& c, double tag) {
  const P2 a = ring[i], b = ring[(i + 1) % ring.size()], o = sf_ec4_ts::outward(ring, i);
  const double tx = b.x - a.x, tz = b.z - a.z, L = jsOr1(std::hypot(tx, tz)), ux = tx / L, uz = tz / L;
  const double cx = a.x + tx * t + o.x * off, cz = a.z + tz * t + o.z * off;
  sf_ec4_ts::orientedBox(out, cx, (y0 + y1) / 2, cz, w / 2, (y1 - y0) / 2, d / 2, ux, uz, c, tag);
}
inline void ecPiers(MeshBuilder& out, const Ring& ring, double pitch, double y0, double y1, double size, const Rgb& c, double tag) {
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    const double n = jsMax(1, jsRound(L / pitch));
    for (int k = 0; k <= n; k++) ecOnEdge(out, ring, (int)i, k / n, size / 2 - 0.05, size, size, y0, y1, c, tag);
  }
}

// notable.ts:7617
inline void ecPodium_Davis(MeshBuilder& out, const Fit& fit) {
  const double conc = surfaceTag("concrete"), glass = surfaceTag("glass");
  const Ring ring = ringOf(fit);
  const Rgb CONC{0.78, 0.75, 0.69}, CONC_DK{0.62, 0.6, 0.56}, SHOP{0.26, 0.3, 0.31}, GLZ{0.2, 0.24, 0.27};
  const double G = 4.6, W = 10.6, P = 13.4, TOP = 14.2;
  const Ring shop = ecInset(ring, 1.0);
  walls(out, shop, 0, G, SHOP, glass);
  ecSoffit(out, ring, shop, G - 0.25, CONC_DK, conc);
  ecPiers(out, ring, 6.5, 0, G, 0.9, CONC, conc);
  walls(out, ring, G, W, CONC, conc);
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsOr1(std::hypot(b.x - a.x, b.z - a.z));
    geo::ivy::IvyOpts o; o.fromGround = false; o.y = W + 0.2; o.reach = 2.4; o.vary = 1.3; o.max = W - G - 0.4; o.seed = (double)i * 17 + 3;
    geo::ivy::ivyWall(out, a, b, P2{(b.z - a.z) / L, -(b.x - a.x) / L}, o);
  }
  capPolygonWithHoles(out, {ring}, W, Rgb{0.5, 0.48, 0.45}, conc);
  const Ring top = ecInset(ring, 2.6);
  walls(out, top, W, P, GLZ, glass);
  capPolygonWithHoles(out, {top}, P, Rgb{0.45, 0.43, 0.4}, conc);
  ecPiers(out, ring, 6.5, W, P, 0.45, CONC, conc);
  const Ring rim = ecInset(ring, -1.2), rimIn = ecInset(ring, 0.2);
  ecSoffit(out, rim, rimIn, P, CONC, conc);
  walls(out, rim, P, TOP, CONC, conc);
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    const double n = std::floor(L / 1.6);
    for (int k = 1; k < n; k++) ecOnEdge(out, ring, (int)i, k / n, -1.1, 0.25, 4.6, P + 0.3, TOP, CONC, conc);
  }
}

inline bool has(const std::string& key) {
  static const char* const K[] = {"decoBlock_1015_VanNess", "hotelVia_138_King", "websterBridge_Geary", "marltonManor_Jones_Eddy", "ecPodium_Davis"};
  for (const char* k : K) if (key == k) return true;
  return false;
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "decoBlock_1015_VanNess") decoBlock_1015_VanNess(out, fit);
  else if (key == "hotelVia_138_King") hotelVia_138_King(out, fit);
  else if (key == "websterBridge_Geary") websterBridge_Geary(out, fit);
  else if (key == "marltonManor_Jones_Eddy") marltonManor_Jones_Eddy(out, fit);
  else if (key == "ecPodium_Davis") ecPodium_Davis(out, fit);
  else return false;
  return true;
}

}  // namespace sf_notable_e_ts
}  // namespace geo
