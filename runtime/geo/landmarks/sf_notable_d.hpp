// landmarks/sf/districts/notable.ts — churches, houses and small civic builders (lmT13). Line-by-line; `// notable.ts:N` tags. sign() is a documented no-op: omitted.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "sf_notable_b.hpp"

namespace geo {
namespace sf_notable_d_ts {

using sf_notable_b_ts::ringOf;
using sf_notable_b_ts::UVN;
using sf_notable_b_ts::ecInset;
using sf_ec4_ts::walls;
using std::array;

// notable.ts:9586
inline void stJohnEvangelist_15th(MeshBuilder& out, const Fit& fit) {
  const Rgb SHINGLE{0.27, 0.19, 0.14}, ROOF{0.36, 0.29, 0.24}, WHITE{0.88, 0.87, 0.83}, GLASS{0.55, 0.58, 0.6};
  const double SH = surfaceTag("clapboard"), TL = surfaceTag("tile"), GL = surfaceTag("glass"), CN = surfaceTag("concrete");
  const double hx = jsMax(8, fit.hx), hz = jsMax(5, fit.hz), E = 8, R = E + hz * 0.95;
  box(out, 0, 0.4, 0, hx, 0.4, hz, Rgb{0.36, 0.2, 0.16}, surfaceTag("brick"));
  box(out, 0, (E + 0.8) / 2, 0, hx, (E - 0.8) / 2, hz, SHINGLE, SH);
  for (double s : {-1.0, 1.0}) {
    out.quad({{{-hx - 0.4, E - 0.3, s * (hz + 0.6)}, {hx + 0.4, E - 0.3, s * (hz + 0.6)}, {hx + 0.4, R, 0}, {-hx - 0.4, R, 0}}}, V3{0, hz, s * (R - E)}, UVN, ROOF, TL);
    const double x = s * hx;
    out.quad({{{x, E, -hz}, {x, E, hz}, {x, R - 0.1, 0}, {x, R - 0.1, 0}}}, V3{s, 0, 0}, UVN, SHINGLE, SH);
    for (double sz : {-1.0, 1.0}) {
      const V3 a{x + s * 0.45, E - 0.2, sz * (hz + 0.5)}, b{x + s * 0.45, R + 0.15, 0};
      out.quad({{a, V3{a[0], a[1] + 0.35, a[2]}, V3{b[0], b[1] + 0.35, b[2]}, b}}, V3{s, 0, 0}, UVN, WHITE, CN);
    }
  }
  const double gx = -hx - 0.06, w = hz * 0.4, y0 = 2.2, ys = E + 0.6, yt = jsMin(R - 1.4, ys + w * 1.5);
  out.quad({{{gx - 0.02, y0 - 0.3, w + 0.35}, {gx - 0.02, y0 - 0.3, -w - 0.35}, {gx - 0.02, ys, -w - 0.35}, {gx - 0.02, ys, w + 0.35}}}, V3{-1, 0, 0}, UVN, WHITE, CN);
  out.quad({{{gx - 0.02, ys, w + 0.35}, {gx - 0.02, ys, -w - 0.35}, {gx - 0.02, yt + 0.4, 0}, {gx - 0.02, yt + 0.4, 0}}}, V3{-1, 0, 0}, UVN, WHITE, CN);
  out.quad({{{gx - 0.05, y0, w}, {gx - 0.05, y0, -w}, {gx - 0.05, ys, -w}, {gx - 0.05, ys, w}}}, V3{-1, 0, 0}, UVN, GLASS, GL);
  out.quad({{{gx - 0.05, ys, w}, {gx - 0.05, ys, -w}, {gx - 0.05, yt, 0}, {gx - 0.05, yt, 0}}}, V3{-1, 0, 0}, UVN, GLASS, GL);
  for (double z : {-w * 0.5, 0.0, w * 0.5}) box(out, gx - 0.08, (y0 + ys) / 2, z, 0.03, (ys - y0) / 2, 0.08, WHITE, CN);
  for (double y : {y0 + 2, y0 + 4, ys}) box(out, gx - 0.08, y, 0, 0.03, 0.06, w, WHITE, CN);
  for (double sz : {-1.0, 1.0}) {
    box(out, -hx - 0.1, E + 1.6, sz * (hz + 0.1), 0.3, 1.6, 0.3, SHINGLE, SH);
    prism(out, -hx - 0.1, sz * (hz + 0.1), E + 3.2, E + 5.2, 0.42, 4, WHITE, CN, 0.02);
  }
  box(out, -hx - 0.2, R + 1.2, 0, 0.08, 1.1, 0.08, WHITE, CN);
  box(out, -hx - 0.2, R + 1.6, 0, 0.08, 0.08, 0.45, WHITE, CN);
  for (double s : {-1.0, 1.0}) {
    const double z = s * (hz + 0.04), nz = s;
    for (double x = -hx + 3; x <= hx - 2.5; x += 4.2) {
      const double ww = 0.85, a0 = 1.8, a1 = 5.6, ap = 6.6;
      out.quad({{{x - ww - 0.2, a0 - 0.2, z}, {x + ww + 0.2, a0 - 0.2, z}, {x + ww + 0.2, a1, z}, {x - ww - 0.2, a1, z}}}, V3{0, 0, nz}, UVN, WHITE, CN);
      out.quad({{{x - ww - 0.2, a1, z}, {x + ww + 0.2, a1, z}, {x, ap + 0.25, z}, {x, ap + 0.25, z}}}, V3{0, 0, nz}, UVN, WHITE, CN);
      out.quad({{{x - ww, a0, z + s * 0.02}, {x + ww, a0, z + s * 0.02}, {x + ww, a1, z + s * 0.02}, {x - ww, a1, z + s * 0.02}}}, V3{0, 0, nz}, UVN, GLASS, GL);
      out.quad({{{x - ww, a1, z + s * 0.02}, {x + ww, a1, z + s * 0.02}, {x, ap, z + s * 0.02}, {x, ap, z + s * 0.02}}}, V3{0, 0, nz}, UVN, GLASS, GL);
      box(out, x, (a0 + a1) / 2, z + s * 0.04, 0.03, (a1 - a0) / 2, 0.02, WHITE, CN);
    }
    for (double x = -hx + 5.1; x < hx - 3; x += 8.4) {
      const double zf = s * (hz + 0.2), gw = 1.3, gb = E - 0.2, gt = E + 1.8;
      out.quad({{{x - gw, gb, zf}, {x + gw, gb, zf}, {x, gt, zf}, {x, gt, zf}}}, V3{0, 0, s}, UVN, WHITE, CN);
      out.quad({{{x - gw + 0.25, gb + 0.2, zf + s * 0.02}, {x + gw - 0.25, gb + 0.2, zf + s * 0.02}, {x, gt - 0.4, zf + s * 0.02}, {x, gt - 0.4, zf + s * 0.02}}}, V3{0, 0, s}, UVN, SHINGLE, SH);
      for (double sx : {-1.0, 1.0}) out.quad({{{x + sx * gw, gb, zf}, {x, gt, zf}, {x, gt - 0.2, s * (hz - 1.6)}, {x + sx * gw, gb, s * (hz - 0.4)}}}, V3{sx, 1, 0}, UVN, ROOF, TL);
    }
  }
}

// notable.ts:9648
inline void doelgerBuilding_320_Judah(MeshBuilder& out, const Fit& fit) {
  const Rgb WHITE{0.88, 0.87, 0.83}, BLACK{0.1, 0.1, 0.11}, STEEL{0.62, 0.63, 0.64};
  const Rgb BLOCK{0.7, 0.75, 0.76}, GLASS{0.3, 0.4, 0.45}, BLUE{0.25, 0.35, 0.85};
  const double ST = surfaceTag("stucco"), GL = surfaceTag("glass"), MT = surfaceTag("metal");
  const double hx = jsMax(6, fit.hx), hz = jsMax(6, fit.hz), zf = -hz;
  const double xs = -hx + 0.48 * 2 * hx;
  const double W = 7.2, T = 10.6;
  box(out, 0, W / 2, 0, hx, W / 2, hz, WHITE, ST);
  const double bd = jsMin(2 * hz, 13);
  box(out, (xs + hx) / 2, T / 2, zf + bd / 2, (hx - xs) / 2, T / 2, bd / 2, WHITE, ST);
  const double bw = hx - xs, bc = (xs + hx) / 2;
  const double steps[3][2] = {{bw / 2, T}, {bw * 0.38, T + 0.45}, {bw * 0.28, T + 0.9}};
  for (const auto& st : steps) {
    const double w = st[0], y = st[1];
    box(out, bc, y + 0.225, zf + 0.6, w, 0.225, 0.6, WHITE, ST);
    box(out, bc, y + 0.47, zf + 0.6, w + 0.04, 0.03, 0.62, BLACK, MT);
  }
  box(out, (-hx + xs) / 2, W + 0.03, zf + 0.5, (xs + hx) / 2, 0.04, 0.52, BLACK, MT);
  const double fx0 = xs + bw * 0.18, fx1 = hx - bw * 0.18, fm = (fx0 + fx1) / 2, fw = (fx1 - fx0) / 2;
  box(out, fx0 - 0.25, 4.6, zf - 0.35, 0.3, 4.6, 0.35, WHITE, ST);
  box(out, fx1 + 0.25, 4.6, zf - 0.35, 0.3, 4.6, 0.35, WHITE, ST);
  box(out, fm, 8.85, zf - 0.35, fw + 0.55, 0.35, 0.35, WHITE, ST);
  auto q = [&](double x0, double x1, double y0, double y1, double z, const Rgb& c, double tag) {
    out.quad({{{x1, y0, z}, {x0, y0, z}, {x0, y1, z}, {x1, y1, z}}}, V3{0, 0, -1}, UVN, c, tag);
  };
  auto discF = [&](double cx, double cy, double z, double r, const Rgb& c, double tag) {
    const int n = 16;
    for (int k = 0; k < n; k += 2) {
      auto p = [&](int m) -> V3 { const double a = ((double)m / n) * M_PI * 2; return {cx - std::cos(a) * r, cy + std::sin(a) * r, z}; };
      out.quad({{V3{cx, cy, z}, p(k), p(k + 1), p(k + 2)}}, V3{0, 0, -1}, UVN, c, tag);
    }
  };
  q(fx0 + 0.3, fx1 - 0.3, 2.6, 8.2, zf - 0.03, GLASS, GL);
  for (double x : {fm - fw * 0.55, fm - fw * 0.2, fm + fw * 0.2, fm + fw * 0.55}) q(x - 0.025, x + 0.025, 2.6, 8.2, zf - 0.05, BLACK, MT);
  for (double y : {3.4, 7.3, 7.7}) q(fx0 + 0.3, fx1 - 0.3, y - 0.025, y + 0.025, zf - 0.05, BLACK, MT);
  q(fm - 0.9, fm + 0.9, 0, 2.5, zf - 0.04, STEEL, MT);
  for (double s : {-0.45, 0.45}) discF(fm + s, 1.5, zf - 0.06, 0.28, GLASS, GL);
  for (double s : {-1.0, 1.0}) q(fm + s * 1.0, fm + s * (fw - 0.3), 0, 2.5, zf - 0.03, BLOCK, GL);
  const double wx0 = -hx, wx1 = xs - 0.6, wm = (wx0 + wx1) / 2;
  for (double y : {3.75, 3.95, 4.15}) box(out, (wx0 + wx1) / 2, y, zf - 0.12, (wx1 - wx0) / 2, 0.06, 0.12, BLACK, MT);
  q(wm - 0.2, wx1 - 0.3, 0.9, 3.5, zf - 0.03, BLOCK, GL);
  q(wm - 0.2, wx1 - 0.3, 4.9, 6.3, zf - 0.03, BLOCK, GL);
  box(out, wm + 1, 0.45, zf - 0.08, (wx1 - wm) / 2 + 0.3, 0.45, 0.08, BLACK, MT);
  q(wx0 + 0.3, wm - 0.4, 0, 3.4, zf - 0.04, BLACK, MT);
  for (double x = wx0 + 0.6; x < wm - 0.5; x += 0.5) q(x - 0.12, x + 0.12, 0.3, 3.1, zf - 0.06, Rgb{0.25, 0.25, 0.27}, MT);
  discF(wx0 + 1.2, 5.4, zf - 0.05, 0.55, BLUE, EMIT);
  discF(wx0 + 1.2, 5.4, zf - 0.07, 0.45, WHITE, ST);
  q(wx0 + 1.17, wx0 + 1.23, 5.37, 5.7, zf - 0.09, BLACK, MT);
  q(wx0 + 1.17, wx0 + 1.4, 5.37, 5.43, zf - 0.09, BLACK, MT);
}

// notable.ts:9709
inline void abnerPhelpsHouse_1111_Oak(MeshBuilder& out, const Fit& fit) {
  const Rgb WHITE{0.9, 0.9, 0.87}, ROOF{0.5, 0.49, 0.46}, GLASS{0.2, 0.23, 0.27}, BASE{0.78, 0.78, 0.75};
  const double CB = surfaceTag("clapboard"), TL = surfaceTag("tile"), GL = surfaceTag("glass");
  const double hx = jsMax(5, fit.hx), hz = jsMax(4, fit.hz), zf = -hz, V = 2.4, zw = zf + V;
  const double B = 1.7, P = 4.9, E = 5.4, R = E + (hz - V / 2) * 0.95;
  const double dz = (hz * 2 - V) / 2, cz = zw + dz;
  box(out, 0, B / 2, cz, hx, B / 2, dz, BASE, CB);
  box(out, 0, (B + E) / 2, cz, hx, (E - B) / 2, dz, WHITE, CB);
  for (double s : {-1.0, 1.0}) {
    out.quad({{{-hx - 0.3, E, cz + s * (dz + 0.35)}, {hx + 0.3, E, cz + s * (dz + 0.35)}, {hx + 0.3, R, cz}, {-hx - 0.3, R, cz}}}, V3{0, dz, s * (R - E)}, UVN, ROOF, TL);
    out.quad({{{s * hx, E, cz - dz}, {s * hx, E, cz + dz}, {s * hx, R, cz}, {s * hx, R, cz}}}, V3{s, 0, 0}, UVN, WHITE, CB);
  }
  const double slope = (R - E) / (dz + 0.35);
  struct Dm { double x, w; bool big; };
  const Dm dms[5] = {{-hx * 0.78, 1.0, false}, {-hx * 0.45, 1.0, false}, {0, 1.6, true}, {hx * 0.42, 1.0, false}, {hx * 0.78, 1.0, false}};
  for (const Dm& d : dms) {
    const double x = d.x, w = d.w;
    const double zF = zw - 0.05, h0 = E, h1 = E + (d.big ? 2.4 : 2.0), apex = h1 + w * 0.9, back = zw + (apex - E) / slope;
    box(out, x, (h0 + h1) / 2, (zF + back) / 2, w, (h1 - h0) / 2, (back - zF) / 2, WHITE, CB);
    out.quad({{{x + w, h1, zF}, {x - w, h1, zF}, {x, apex, zF}, {x, apex, zF}}}, V3{0, 0, -1}, UVN, WHITE, CB);
    for (double s : {-1.0, 1.0}) out.quad({{{x + s * (w + 0.15), h1 - 0.1, zF - 0.1}, {x, apex + 0.1, zF - 0.1}, {x, apex + 0.1, back}, {x + s * (w + 0.15), h1 - 0.1, back}}}, V3{s, 1, 0}, UVN, ROOF, TL);
    out.quad({{{x + w * 0.55, E + 0.4, zF - 0.02}, {x - w * 0.55, E + 0.4, zF - 0.02}, {x - w * 0.55, h1 - 0.15, zF - 0.02}, {x + w * 0.55, h1 - 0.15, zF - 0.02}}}, V3{0, 0, -1}, UVN, GLASS, GL);
    if (d.big) for (double s : {-1.0, 1.0}) out.quad({{{x + s * w * 0.95, h1 - 0.05, zF - 0.06}, {x + s * 0.15, apex - 0.3, zF - 0.06}, {x + s * 0.15, apex - 0.55, zF - 0.06}, {x + s * w * 0.75, h1 - 0.35, zF - 0.06}}}, V3{0, 0, -1}, UVN, WHITE, CB);
  }
  box(out, 0, B - 0.1, zf + V / 2, hx, 0.1, V / 2, WHITE, CB);
  box(out, 0, P - 0.15, zf + V / 2, hx + 0.1, 0.15, V / 2 + 0.1, WHITE, CB);
  for (int k = 0; k <= 5; k++) { const double x = -hx + 0.2 + k * ((2 * hx - 0.4) / 5); prism(out, x, zf + 0.25, B, P - 0.3, 0.12, 8, WHITE, CB); }
  box(out, 0, P + 0.95, zf + 0.08, hx, 0.05, 0.06, WHITE, CB);
  for (double x = -hx + 0.15; x <= hx; x += 0.22) box(out, x, P + 0.45, zf + 0.08, 0.025, 0.45, 0.025, WHITE, CB);
  for (double sx : {-1.0, 1.0}) box(out, sx * (hx - 0.05), P + 0.95, zf + V / 2, 0.06, 0.05, V / 2, WHITE, CB);
  for (double x : {-hx * 0.55, -hx * 0.05, hx * 0.5}) out.quad({{{x + 0.7, B + 0.4, zw - 0.03}, {x - 0.7, B + 0.4, zw - 0.03}, {x - 0.7, B + 2.5, zw - 0.03}, {x + 0.7, B + 2.5, zw - 0.03}}}, V3{0, 0, -1}, UVN, GLASS, GL);
  const double sx0 = -hx * 0.62;
  out.quad({{{sx0 + 0.7, 0, zf - 3.2}, {sx0 - 0.7, 0, zf - 3.2}, {sx0 - 0.7, B, zf}, {sx0 + 0.7, B, zf}}}, V3{0, 1, -0.5}, UVN, WHITE, CB);
  for (double s : {-1.0, 1.0}) out.quad({{{sx0 + s * 0.75, 0.9, zf - 3.2}, {sx0 + s * 0.75, B + 0.9, zf}, {sx0 + s * 0.75, B + 0.95, zf}, {sx0 + s * 0.75, 0.95, zf - 3.2}}}, V3{s, 0, 0}, UVN, WHITE, CB);
  box(out, -hx * 0.3, R + 0.3, cz + 0.6, 0.25, 0.9, 0.25, Rgb{0.45, 0.3, 0.25}, surfaceTag("brick"));
}

// notable.ts:9760
inline void batteryMarcusMiller(MeshBuilder& out, const Fit& fit) {
  const Rgb CONC{0.63, 0.61, 0.55}, DARK{0.2, 0.19, 0.18}, RAIL{0.35, 0.34, 0.32}, DECK{0.58, 0.56, 0.5};
  const double CN = surfaceTag("concrete"), MT = surfaceTag("metal");
  const Ring ring = ringOf(fit);
  const double D = 3.6, P = 1.9;
  walls(out, ring, 0, D, CONC, CN);
  capPolygonWithHoles(out, {ring}, D, DECK, CN);
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    if (L < 2) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx, h = std::atan2(nx, nz);
    auto P3 = [&](double u, double y, double o) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
    auto blk = [&](double u, double y, double o, double hw, double hh, double hd, const Rgb& c, double tag) {
      const V3 p = P3(u, y, o); boxAlong(out, p[0], p[1], p[2], hw, hh, hd, h, c, tag);
    };
    if (nz < -0.3) {
      blk(L / 2, D + P / 2, -0.5, L / 2, P / 2, 0.5, CONC, CN);
      continue;
    }
    blk(L / 2, D + 1.0, -0.15, L / 2, 0.03, 0.03, RAIL, MT);
    for (double u = 0.8; u < L - 0.3; u += 2.5) blk(u, D + 0.5, -0.15, 0.03, 0.5, 0.03, RAIL, MT);
    if (L < 5) continue;
    for (double u = 3; u < L - 2; u += 9) {
      out.quad({{P3(u - 0.9, 0, 0.03), P3(u + 0.9, 0, 0.03), P3(u + 0.9, 2.4, 0.03), P3(u - 0.9, 2.4, 0.03)}}, V3{nx, 0, nz}, UVN, DARK, 0);
      const double s0 = u + 1.6, s1 = jsMin(L - 0.4, s0 + 4.2);
      if (s1 - s0 < 2.5) continue;
      out.quad({{P3(s0, 0, 1.4), P3(s1, D, 1.4), P3(s1, D, 0.05), P3(s0, 0, 0.05)}}, V3{0, 1, 0}, UVN, DECK, CN);
      blk((s0 + s1) / 2, D / 2 - 0.2, 1.42, (s1 - s0) / 2, D / 2 - 0.2, 0.06, CONC, CN);
    }
  }
  struct Sea { P2 a, b; double L, nz; };
  std::vector<Sea> sea;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    const Sea e{a, b, L, -(b.x - a.x) / jsOr1(L)};
    if (e.nz < -0.3 && e.L > 6) sea.push_back(e);
  }
  std::stable_sort(sea.begin(), sea.end(), [](const Sea& p, const Sea& q) { return p.L > q.L; });
  if (sea.size() > 2) sea.resize(2);
  for (const Sea& e : sea) {
    const double tx = (e.b.x - e.a.x) / e.L, tz = (e.b.z - e.a.z) / e.L, r = jsMin(4, e.L * 0.3);
    const double cx = (e.a.x + e.b.x) / 2 - tz * (r + 1.2), cz = (e.a.z + e.b.z) / 2 + tx * (r + 1.2);
    const double base = std::atan2(tz, -tx);
    for (int k = 0; k < 7; k++) {
      const double a0 = base - M_PI / 2 + (k / 7.0) * M_PI, a1 = base - M_PI / 2 + ((k + 1) / 7.0) * M_PI;
      const double p0x = cx + std::cos(a0) * r, p0z = cz + std::sin(a0) * r, p1x = cx + std::cos(a1) * r, p1z = cz + std::sin(a1) * r;
      const double mx = (p0x + p1x) / 2, mz = (p0z + p1z) / 2, len = std::hypot(p1x - p0x, p1z - p0z);
      boxAlong(out, mx, D + P / 2, mz, len / 2 + 0.1, P / 2, 0.3, std::atan2(mx - cx, mz - cz), CONC, CN);
    }
  }
}

// notable.ts:9817
inline void hammettPlace_20(MeshBuilder& out, const Fit& fit) {
  const Rgb GREY{0.64, 0.67, 0.69}, BRICK{0.3, 0.17, 0.14}, DARK{0.17, 0.18, 0.2}, TRIM{0.84, 0.85, 0.86};
  const Rgb GLASS{0.22, 0.25, 0.28}, IRON{0.2, 0.2, 0.21};
  const double ST = surfaceTag("stucco"), BK = surfaceTag("brick"), GL = surfaceTag("glass"), MT = surfaceTag("metal");
  const Ring ring = ringOf(fit);
  const double G = 3.9, S = 3.2, H = G + 2 * S + 0.6;
  walls(out, ring, 0, G, BRICK, BK);
  walls(out, ring, G, H, GREY, ST);
  walls(out, ecInset(ring, -0.35), H - 0.1, H + 0.35, TRIM, ST);
  capPolygonWithHoles(out, {ecInset(ring, -0.35)}, H + 0.35, Rgb{0.42, 0.41, 0.4}, surfaceTag("concrete"));
  walls(out, ecInset(ring, -0.25), G - 0.25, G + 0.1, DARK, MT);
  int fi = 0; double best = INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z), nz = -(b.x - a.x) / jsOr1(L);
    if (L > 5 && nz * L < best) { best = nz * L; fi = (int)i; }
  }
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    if (L < 3) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx, h = std::atan2(nx, nz);
    auto P = [&](double u, double y, double o) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
    auto flat = [&](double u0, double u1, double y0, double y1, double o, const Rgb& c, double tag) {
      out.quad({{P(u0, y0, o), P(u1, y0, o), P(u1, y1, o), P(u0, y1, o)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    auto blk = [&](double u, double y, double o, double hw, double hh, double hd, const Rgb& c, double tag) {
      const V3 p = P(u, y, o); boxAlong(out, p[0], p[1], p[2], hw, hh, hd, h, c, tag);
    };
    auto sash = [&](double u, double y0, double w, double hh, double o) {
      flat(u - w / 2 - 0.08, u + w / 2 + 0.08, y0 - 0.08, y0 + hh + 0.08, o, TRIM, ST);
      flat(u - w / 2, u + w / 2, y0, y0 + hh, o + 0.02, GLASS, GL);
      for (double f : {-0.25, 0.25}) flat(u + f * w - 0.015, u + f * w + 0.015, y0, y0 + hh, o + 0.03, TRIM, ST);
      flat(u - w / 2, u + w / 2, y0 + hh * 0.55 - 0.02, y0 + hh * 0.55 + 0.02, o + 0.03, TRIM, ST);
    };
    if ((int)i != fi) {
      for (double u = 1.6; u < L - 1; u += 2.4) for (int k = 0; k < 2; k++) sash(u, G + k * S + 0.8, 0.9, 1.6, 0.03);
      continue;
    }
    for (double u : {0.25, L - 0.25}) for (double y = G + 0.2; y < H - 0.4; y += 0.6) blk(u, y + 0.13, 0.03, 0.28 + (std::fmod(jsRound(y / 0.6), 2.0)) * 0.1, 0.13, 0.04, TRIM, ST);
    const double doorU = 1.6;
    flat(doorU - 0.9, doorU + 0.9, 0, 2.7, 0.03, DARK, 0);
    out.quad({{P(doorU - 1.05, 2.7, 0.05), P(doorU + 1.05, 2.7, 0.05), P(doorU + 0.6, 3.35, 0.05), P(doorU - 0.6, 3.35, 0.05)}}, V3{nx, 0, nz}, UVN, TRIM, ST);
    flat(doorU + 1.6, L - 1.6, 0.25, G - 0.35, 0.03, GLASS, GL);
    for (double f : {0.33, 0.66}) { const double u = doorU + 1.6 + (L - 3.2 - doorU) * f; flat(u - 0.03, u + 0.03, 0.25, G - 0.35, 0.05, IRON, MT); }
    flat(doorU + 1.6, L - 1.6, G - 1.3, G - 1.25, 0.05, IRON, MT);
    flat(L - 1.3, L - 0.5, 0, 2.5, 0.03, Rgb{0.42, 0.45, 0.48}, 0);
    const double bays[2] = {L * 0.3, L * 0.78};
    for (double bu : bays) {
      const double w = jsMin(1.9, L * 0.12), d = 0.75;
      blk(bu, G + S, d / 2, w, S, d / 2, GREY, ST);
      for (int k : {0, 1}) {
        const double y0 = G + k * S + 0.75;
        sash(bu, y0, w * 1.2, 1.9, d + 0.01);
        for (double s : {-1.0, 1.0}) {
          const double cu = bu + s * (w + 0.01);
          out.quad({{P(cu, y0, 0.12), P(cu, y0, d - 0.12), P(cu, y0 + 1.9, d - 0.12), P(cu, y0 + 1.9, 0.12)}}, V3{tx * s, 0, tz * s}, UVN, GLASS, GL);
        }
        blk(bu, y0 + 2.15, d + 0.06, w * 0.55, 0.12, 0.06, DARK, ST);
        if (k == 0) blk(bu, G + S + 0.15, d + 0.02, w * 0.75, 0.32, 0.02, DARK, ST);
      }
      blk(bu, G + 2 * S + 0.1, d / 2 + 0.05, w + 0.1, 0.12, d / 2 + 0.05, TRIM, ST);
    }
    const double mid = (bays[0] + bays[1]) / 2;
    for (int k : {0, 1}) sash(mid, G + k * S + 0.85, 0.95, 1.7, 0.03);
    const double fu = jsMax(1.4, bays[0] - 2.9);
    for (int k : {0, 1}) {
      const double y = G + k * S + 0.1;
      blk(fu, y, 0.55, 1.1, 0.04, 0.55, IRON, MT);
      blk(fu, y + 0.9, 1.08, 1.1, 0.025, 0.025, IRON, MT);
    }
  }
}

// notable.ts:9897
inline void engineCo2_460_Bush(MeshBuilder& out, const Fit& fit) {
  const Rgb STONE{0.64, 0.63, 0.59}, SHADE{0.54, 0.53, 0.5}, DARK{0.13, 0.14, 0.15}, GLASS{0.2, 0.23, 0.26};
  const Rgb RED{0.85, 0.15, 0.15};
  const double AS = surfaceTag("ashlar"), GL = surfaceTag("glass"), MT = surfaceTag("metal");
  const Ring ring = ringOf(fit);
  const double G = 6.0, U = 11.6, H = 12.7;
  walls(out, ring, 0, U, STONE, AS);
  capPolygonWithHoles(out, {ring}, U, Rgb{0.42, 0.41, 0.4}, surfaceTag("concrete"));
  int fi = 0; double best = INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z), nz = -(b.x - a.x) / jsOr1(L);
    if (L > 4 && nz * L < best) { best = nz * L; fi = (int)i; }
  }
  const P2 a = ring[fi], b = ring[(fi + 1) % ring.size()];
  const double L = std::hypot(b.x - a.x, b.z - a.z);
  const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx, h = std::atan2(nx, nz);
  auto P = [&](double u, double y, double o) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
  auto flat = [&](double u0, double u1, double y0, double y1, double o, const Rgb& c, double tag) {
    out.quad({{P(u0, y0, o), P(u1, y0, o), P(u1, y1, o), P(u0, y1, o)}}, V3{nx, 0, nz}, UVN, c, tag);
  };
  auto blk = [&](double u, double y, double o, double hw, double hh, double hd, const Rgb& c, double tag) {
    const V3 p = P(u, y, o); boxAlong(out, p[0], p[1], p[2], hw, hh, hd, h, c, tag);
  };
  const double m = L / 2, r = jsMin(2.2, L * 0.28), spring = 3.4;
  for (double y = 0.45; y < G - 0.3; y += 0.62) {
    blk(m - (m + r + 0.15) / 2 - 0.05, y, 0.14, (m - r - 0.15) / 2, 0.27, 0.14, STONE, AS);
    blk(m + (m + r + 0.15) / 2 + 0.05, y, 0.14, (m - r - 0.15) / 2, 0.27, 0.14, STONE, AS);
    if (y + 0.3 > spring + r + 0.1) flat(0, L, y + 0.29, y + 0.33, 0.29, SHADE, AS);
    else { flat(0, m - r - 0.15, y + 0.29, y + 0.33, 0.29, SHADE, AS); flat(m + r + 0.15, L, y + 0.29, y + 0.33, 0.29, SHADE, AS); }
  }
  flat(m - r, m + r, 0, spring, 0.05, GLASS, GL);
  for (double f : {-0.5, 0.0, 0.5}) flat(m + f * r - 0.04, m + f * r + 0.04, 0, spring, 0.07, DARK, MT);
  flat(m - r, m + r, spring - 0.06, spring + 0.06, 0.07, DARK, MT);
  const int n = 12;
  for (int k = 0; k < n; k++) {
    const double a0 = M_PI - ((double)k / n) * M_PI, a1 = M_PI - ((double)(k + 1) / n) * M_PI;
    auto p = [&](double aa, double rr, double o) -> V3 { return P(m + std::cos(aa) * rr, spring + std::sin(aa) * rr, o); };
    out.quad({{P(m, spring, 0.05), p(a0, r, 0.05), p(a1, r, 0.05), p(a1, r, 0.05)}}, V3{nx, 0, nz}, UVN, GLASS, GL);
    out.quad({{p(a0, r, 0.3), p(a0, r + 0.75, 0.3), p(a1, r + 0.75, 0.3), p(a1, r, 0.3)}}, V3{nx, 0, nz}, UVN, STONE, AS);
    if (k % 3 == 0 && k > 0) out.quad({{p(a0 - 0.02, r * 0.3, 0.08), p(a0 + 0.02, r * 0.3, 0.08), p(a0 + 0.02, r, 0.08), p(a0 - 0.02, r, 0.08)}}, V3{nx, 0, nz}, UVN, DARK, MT);
  }
  out.quad({{P(m - 0.45, spring + r + 0.85, 0.34), P(m + 0.45, spring + r + 0.85, 0.34), P(m + 0.3, spring + r - 0.05, 0.34), P(m - 0.3, spring + r - 0.05, 0.34)}}, V3{nx, 0, nz}, UVN, STONE, AS);
  for (double s : {-1.0, 1.0}) {
    flat(m + s * (r + 1.0) - 0.4, m + s * (r + 1.0) + 0.4, 2.3, 3.1, 0.3, GLASS, GL);
    blk(m + s * (r + 0.9), 3.85, 0.55, 0.22, 0.22, 0.22, RED, EMIT);
  }
  blk(m, G + 0.15, 0.25, m, 0.2, 0.25, STONE, AS);
  for (double u : {0.45, L - 0.45}) blk(u, (G + U - 1.2) / 2 + 0.2, 0.18, 0.4, (U - 1.2 - G) / 2, 0.18, STONE, AS);
  const double cw = (L - 1.7) / 3;
  for (double s : {-1.0, 1.0}) {
    const double cu = m + s * cw / 2;
    blk(cu, (G + 0.35 + U - 1.6) / 2, 0.35, 0.24, (U - 1.95 - G) / 2, 0.24, STONE, AS);
    blk(cu, U - 1.45, 0.35, 0.4, 0.15, 0.3, STONE, AS);
  }
  for (double k : {-1.0, 0.0, 1.0}) {
    const double cu = m + k * cw, ww = cw * 0.36;
    flat(cu - ww - 0.08, cu + ww + 0.08, G + 0.5, U - 2.4, 0.03, DARK, MT);
    flat(cu - ww, cu + ww, G + 0.6, U - 2.5, 0.05, GLASS, GL);
    for (double f : {-0.33, 0.33}) flat(cu + f * ww - 0.025, cu + f * ww + 0.025, G + 0.6, U - 2.5, 0.06, DARK, MT);
    for (double y : {G + 2.0, G + 3.4}) flat(cu - ww, cu + ww, y - 0.025, y + 0.025, 0.06, DARK, MT);
  }
  blk(m, U - 2.0, 0.08, 0.75, 0.35, 0.08, SHADE, AS);
  { SignSpec ss; ss.type = "flat"; ss.text = "S.F. 2 F.D."; ss.h = 0.22; ss.w = 1.3; ss.face = "roman"; ss.colour = Rgb{0.45, 0.43, 0.38}; ss.lit = "none"; const V3 sp0 = P(m, 0, 0.17); sign(out, ss, signPoint(sp0[0], U - 2.0, sp0[2], h)); }  // notable.ts:9958
  blk(m, U - 0.75, 0.3, m, 0.45, 0.3, STONE, AS);
  for (double u = 0.6; u < L - 0.3; u += 0.55) blk(u, U - 0.38, 0.65, 0.09, 0.08, 0.08, SHADE, AS);
  blk(m, U - 0.1, 0.55, m + 0.1, 0.18, 0.55, STONE, AS);
  for (double u : {0.45, L - 0.45}) blk(u, U - 0.9, 0.5, 0.35, 0.6, 0.3, STONE, AS);
  const double posts[4] = {0.45, L * 0.36, L * 0.64, L - 0.45};
  for (double u : posts) {
    blk(u, (U + H) / 2, 0.2, 0.32, (H - U) / 2, 0.25, STONE, AS);
    const V3 p = P(u, 0, 0.2);
    prism(out, p[0], p[2], H, H + 0.55, 0.22, 8, STONE, AS, 0.06);
  }
  for (int k = 0; k + 1 < 4; k++) {
    for (double u = posts[k] + 0.5; u < posts[k + 1] - 0.4; u += 0.3) flat(u - 0.03, u + 0.03, U + 0.2, H - 0.2, 0.12, DARK, MT);
    flat(posts[k] + 0.32, posts[k + 1] - 0.32, (U + H) / 2 - 0.03, (U + H) / 2 + 0.03, 0.12, DARK, MT);
    blk((posts[k] + posts[k + 1]) / 2, H - 0.1, 0.2, (posts[k + 1] - posts[k]) / 2 - 0.3, 0.1, 0.22, STONE, AS);
  }
}

// notable.ts:9984
inline void flineShelter(MeshBuilder& out, const Fit&) {
  const Rgb STEEL{0.55, 0.57, 0.58}, DARK{0.16, 0.17, 0.18}, GLASS{0.6, 0.76, 0.72}, PANEL{0.5, 0.62, 0.66};
  const double MT = surfaceTag("metal"), GL = surfaceTag("glass");
  const double HL = 3.4, HD = 1.45, PX = 2.3, PZ = 0.95, POST = 2.55;
  auto roof = [&](double u, double v) -> double { return POST + 0.25 + 0.45 * std::cos((u / HL) * M_PI / 2) + 0.28 * std::cos((v / HD) * M_PI / 2); };
  const int NU = 12, NV = 5;
  for (int i = 0; i < NU; i++) for (int j = 0; j < NV; j++) {
    const double u0 = -HL + (2 * HL * i) / NU, u1 = -HL + (2 * HL * (i + 1)) / NU, v0 = -HD + (2 * HD * j) / NV, v1 = -HD + (2 * HD * (j + 1)) / NV;
    out.quad({{{u0, roof(u0, v0), v0}, {u1, roof(u1, v0), v0}, {u1, roof(u1, v1), v1}, {u0, roof(u0, v1), v1}}},
             V3{-(roof(u1, v0) - roof(u0, v0)) / (u1 - u0), 1, -(roof(u0, v1) - roof(u0, v0)) / (v1 - v0)}, UVN, GLASS, GL);
  }
  auto beamAlong = [&](double v) {
    for (int i = 0; i < NU; i++) {
      const double u0 = -HL + (2 * HL * i) / NU, u1 = u0 + (2 * HL) / NU;
      out.quad({{{u0, roof(u0, v) - 0.12, v}, {u1, roof(u1, v) - 0.12, v}, {u1, roof(u1, v) + 0.02, v}, {u0, roof(u0, v) + 0.02, v}}}, V3{0, 0, v > 0 ? 1.0 : (v < 0 ? -1.0 : v)}, UVN, STEEL, MT);
    }
  };
  beamAlong(-HD); beamAlong(HD);
  for (double u : {-HL, -PX, 0.0, PX, HL}) for (int j = 0; j < NV; j++) {
    const double v0 = -HD + (2 * HD * j) / NV, v1 = v0 + (2 * HD) / NV;
    out.quad({{{u - 0.04, roof(u, v0) - 0.14, v0}, {u - 0.04, roof(u, v1) - 0.14, v1}, {u - 0.04, roof(u, v1) + 0.01, v1}, {u - 0.04, roof(u, v0) + 0.01, v0}}}, V3{-1, 0, 0}, UVN, STEEL, MT);
  }
  for (double x : {-PX, PX}) for (double z : {-PZ, PZ}) box(out, x, (roof(x, z) - 0.1) / 2, z, 0.07, (roof(x, z) - 0.1) / 2, 0.07, STEEL, MT);
  box(out, -PX - 0.05, 1.25, 0, 0.05, 0.95, 0.75, STEEL, MT);
  box(out, -PX - 0.11, 1.25, 0, 0.01, 0.85, 0.65, PANEL, EMIT);
  box(out, -PX + 0.01, 1.25, 0, 0.01, 0.85, 0.65, PANEL, EMIT);
  box(out, 0, POST - 0.05, -PZ, 1.6, 0.1, 0.03, DARK, MT);
  for (double x : {-0.35, 0.35}) { box(out, x, 0.72, 0.6, 0.28, 0.05, 0.18, Rgb{0.78, 0.76, 0.7}, MT); box(out, x, 0.35, 0.6, 0.04, 0.35, 0.04, STEEL, MT); }
}

inline bool has(const std::string& key) {
  static const char* const K[] = {"stJohnEvangelist_15th", "doelgerBuilding_320_Judah", "abnerPhelpsHouse_1111_Oak", "batteryMarcusMiller", "hammettPlace_20", "engineCo2_460_Bush", "flineShelter"};
  for (const char* k : K) if (key == k) return true;
  return false;
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "stJohnEvangelist_15th") stJohnEvangelist_15th(out, fit);
  else if (key == "doelgerBuilding_320_Judah") doelgerBuilding_320_Judah(out, fit);
  else if (key == "abnerPhelpsHouse_1111_Oak") abnerPhelpsHouse_1111_Oak(out, fit);
  else if (key == "batteryMarcusMiller") batteryMarcusMiller(out, fit);
  else if (key == "hammettPlace_20") hammettPlace_20(out, fit);
  else if (key == "engineCo2_460_Bush") engineCo2_460_Bush(out, fit);
  else if (key == "flineShelter") flineShelter(out, fit);
  else return false;
  return true;
}

}  // namespace sf_notable_d_ts
}  // namespace geo
