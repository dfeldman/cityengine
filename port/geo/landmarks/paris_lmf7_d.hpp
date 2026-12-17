// lmF7 (d): paris/gabriel-palaces.ts (gabrielPalaces). Line-by-line; `// gabriel-palaces.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "column.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"
#include "paris_minor_sculpt.hpp"
#include "paris_louvre_palace.hpp"

namespace geo {
namespace lmf4 {
namespace gabriel_ts {
using louvre_palace_ts::along;
using louvre_palace_ts::cornice;
using louvre_palace_ts::fin;
using minor_sculpt::Pose;
using minor_sculpt::Relief;
using minor_sculpt::figure;
constexpr double FIXED_ = 0;
inline const Rgb STONE = hex("#c7b9a0");  // :23
inline const Rgb TRIM = shade(STONE, 1.08);
inline const Rgb BAND = shade(STONE, 0.88);
inline const Rgb DEEP = shade(STONE, 0.62);
inline const Rgb GLASS = {0.15, 0.17, 0.19};
inline const double plain = surfaceTag("stucco");
inline palaces::Pal mkP() {
  palaces::Pal p = palaces::palette("#c7b9a0", "#505860");
  p.stone = STONE; p.trim = TRIM; p.deep = BAND;
  return p;
}
constexpr double G = 7.1;  // :32
constexpr double CAP = 18.4;
constexpr double ENT = 20.7;
constexpr double TOP = 22.6;

// :37
inline void pavilion(MeshBuilder& q, double x0) {
  const palaces::Pal P = mkP();
  const double PR = 1.3;
  block(q, x0, x0 + 23, -PR, 8, G, ENT, STONE);
  const double c = x0 + 11.5;
  auto at = [&](double x) { return x0 + x; };
  auto face = [&](double u0, double u1, double y0, double y1, const Rgb& col, double d) {
    q.quad({{{at(u0), y0, -PR - d}, {at(u1), y0, -PR - d}, {at(u1), y1, -PR - d}, {at(u0), y1, -PR - d}}}, {0, 0, -1}, UVQ, col, FIXED_);
  };
  for (const double u : {1.3, 5.7, 10.0, 14.4, 18.8}) {
    classicalColumn(q, at(u), -PR - 0.15, G + 0.9, CAP, 0.5, TRIM, monuments::colOpts(ColumnOrder::corinthian, ColumnTier::mid, std::nullopt, plain, TRIM));
    block(q, at(u) - 0.7, at(u) + 0.7, -PR - 0.8, -PR, G, G + 0.9, TRIM);
  }
  for (const double u : {3.5, 7.85, 12.2, 16.6}) {
    face(u - 1.05, u + 1.05, G + 1.3, 12.8, GLASS, 0.05);
    face(u - 0.8, u + 0.8, 14.4, 17.4, GLASS, 0.05);
    face(u - 1.3, u + 1.3, 13, 13.5, TRIM, 0.1);
    face(u - 0.04, u + 0.04, G + 1.3, 12.8, {0.3, 0.32, 0.34}, 0.08);
  }
  const double u = 21;
  {
    Relief r(q, at(u), 0, -PR - 0.02, TRIM, 0.3);
    r.disc({0, 15.3, 0}, 1, 0.26, 8);
    r.lump({0, 15.3, 0.25}, 0.42, 0.56, 0.16, 4, true, 2);
  }
  face(u - 0.75, u + 0.75, G + 1.5, 12, GLASS, 0.05);
  block(q, x0 - 0.1, x0 + 23.1, -PR - 0.6, 8, CAP, ENT, TRIM);
  fin(q, x0 - 0.1, x0 + 23.1, ENT - 0.3, ENT + 0.1, PR + 0.9, TRIM);
  const double b0 = c - 7.7 - 0.7, b1 = c + 7.7 - 0.7;
  const double m = (b0 + b1) / 2;
  q.quad({{{b0, ENT + 0.1, -PR - 0.3}, {b1, ENT + 0.1, -PR - 0.3}, {m, ENT + 4.1, -PR - 0.3}, {m, ENT + 4.1, -PR - 0.3}}}, {0, 0, -1}, UVQ, TRIM, FIXED_);
  for (const double s : {-1.0, 1.0}) {
    const V3 a = {m + s * 8.2, ENT, -PR - 0.8}, t = {m, ENT + 4.4, -PR - 0.8};
    q.quad({{a, t, {t[0], t[1] + 0.5, t[2]}, {a[0], a[1] + 0.5, a[2]}}}, {0, 0, -1}, UVQ, TRIM, FIXED_);
    q.quad({{{a[0], a[1] + 0.5, a[2]}, {t[0], t[1] + 0.5, t[2]}, {t[0], t[1] + 0.5, 6}, {a[0], a[1] + 0.5, 6}}}, {s * 0.45, 0.89, 0}, UVQ, shade(P.slate, 1), FIXED_);
  }
  Relief rel(q, m, ENT + 0.1, -PR - 0.33, TRIM, 0.4);
  {
    Pose p; p.k = 0.32; p.coarse = true; p.hip = {-1.6, 0.6, 0.18}; p.chest = {-0.9, 1.25, 0.2}; p.head = {-0.5, 1.95, 0.22};
    p.armL = std::array<V3, 2>{V3{-1.7, 1.5, 0.22}, V3{-2.5, 1, 0.22}}; p.armR = std::array<V3, 2>{V3{0, 1.5, 0.22}, V3{0.5, 1.2, 0.22}};
    figure(rel, p);
  }
  {
    Pose p; p.k = 0.32; p.coarse = true; p.hip = {1.7, 0.6, 0.18}; p.chest = {1, 1.25, 0.2}; p.head = {0.6, 1.95, 0.22};
    p.armL = std::array<V3, 2>{V3{1.7, 1.5, 0.22}, V3{2.6, 1, 0.22}}; p.armR = std::array<V3, 2>{V3{0.2, 1.5, 0.22}, V3{-0.3, 1.1, 0.22}};
    figure(rel, p);
  }
  for (const double u2 : {3.6, 19.4 - 0.7 + 3.2}) {
    block(q, at(u2) - 1.2, at(u2) + 1.2, -PR + 0.2, 1.4, ENT, TOP, TRIM);
    prism(q, at(u2), 0.3, TOP, TOP + 1.4, 1.1, 6, BAND, plain, 0.5);
    prism(q, at(u2), 0.3, TOP + 1.4, TOP + 2.8, 0.55, 5, TRIM, plain, 0.15);
    Relief tr(q, at(u2), TOP, -0.9, BAND, 0.4);
    tr.lump({-0.75, 0.8, 0.1}, 0.42, 0.7, 0.32, 4, true, 2);
    tr.lump({0.75, 0.8, 0.1}, 0.42, 0.7, 0.32, 4, true, 2);
  }
}

// :87
inline void front(MeshBuilder& q, double L, bool flag) {
  const double PW = 23;
  const int n = 11;
  const double span = L - 2 * PW - 3;
  std::vector<double> centres;
  for (int i = 0; i < n; i++) centres.push_back(PW + 1.5 + (i + 0.5) * (span / n));
  palaces::arcade(q, 0, PW, L - PW, 0, G, centres, 3.2, 5.3, 0.9, STONE, DEEP, GLASS, 8);
  for (const double s : {0.0, L - PW}) {
    block(q, s, s + PW, -1.3, 8, 0, G, STONE);
    auto u = [&](double t) { return s + t; };
    const double door = 11.5;
    auto rect = [&](double t0, double t1, double y0, double y1, const Rgb& c) {
      q.quad({{{u(t0), y0, -1.34}, {u(t1), y0, -1.34}, {u(t1), y1, -1.34}, {u(t0), y1, -1.34}}}, {0, 0, -1}, UVQ, c, FIXED_);
    };
    rect(door - 1.5, door + 1.5, 0.3, 5.4, GLASS);
    rect(door - 2, door + 2, 5.4, 5.9, TRIM);
    for (const double t : {3.0, 7.0, 16.0, 20.0}) rect(t - 0.8, t + 0.8, 1.2, 4.7, GLASS);
  }
  for (double y = 0.9; y < G - 0.6; y += 0.72) {
    q.quad({{{PW, y, -0.03}, {L - PW, y, -0.03}, {L - PW, y + 0.05, -0.03}, {PW, y + 0.05, -0.03}}}, {0, 0, -1}, UVQ, BAND, FIXED_);
    for (const double s : {0.0, L - PW}) q.quad({{{s, y, -1.33}, {s + PW, y, -1.33}, {s + PW, y + 0.05, -1.33}, {s, y + 0.05, -1.33}}}, {0, 0, -1}, UVQ, BAND, FIXED_);
  }
  for (const double c : centres) {
    for (int k = 0; k < 5; k++) {
      const double a = M_PI * (0.18 + 0.16 * k);
      q.quad({{{c + jsCos(a) * 1.6, 3.7 + jsSin(a) * 1.6, -0.05}, {c + jsCos(a + 0.05) * 2.2, 3.7 + jsSin(a + 0.05) * 2.2, -0.05},
               {c + jsCos(a + 0.2) * 2.2, 3.7 + jsSin(a + 0.2) * 2.2, -0.05}, {c + jsCos(a + 0.2) * 1.6, 3.7 + jsSin(a + 0.2) * 1.6, -0.05}}},
             {0, 0, -1}, UVQ, (k % 2) ? BAND : TRIM, FIXED_);
    }
  }
  cornice(q, 0, L, G - 0.5, G, 1.5, TRIM);

  const double LZ = 2.6;
  block(q, PW, L - PW, LZ, LZ + 1, G, CAP, BAND);
  q.quad({{{PW, G + 0.02, -0.4}, {L - PW, G + 0.02, -0.4}, {L - PW, G + 0.02, LZ}, {PW, G + 0.02, LZ}}}, {0, 1, 0}, UVQ, BAND, FIXED_);
  const double cs = 4.33;
  const double c0 = (L - 11 * cs) / 2;
  for (int i = 0; i < 12; i++) {
    const double x = c0 + i * cs;
    classicalColumn(q, x, 0.1, G + 0.9, CAP, 0.5, shade(STONE, 1.1), monuments::colOpts(ColumnOrder::corinthian, ColumnTier::near, std::nullopt, plain, TRIM));
    block(q, x - 0.7, x + 0.7, -0.6, 0.8, G, G + 0.9, TRIM);
    if (i < 11) {
      const double m = x + cs / 2;
      auto f = [&](double u0, double u1, double y0, double y1, const Rgb& c, double d = 0.03) {
        q.quad({{{u0, y0, LZ - d}, {u1, y0, LZ - d}, {u1, y1, LZ - d}, {u0, y1, LZ - d}}}, {0, 0, -1}, UVQ, c, FIXED_);
      };
      f(m - 1, m + 1, G + 1, 12.8, GLASS);
      f(m - 1.3, m + 1.3, 13, 13.45, TRIM);
      f(m - 0.8, m + 0.8, 14.3, 17.3, GLASS);
      f(m - 0.03, m + 0.03, G + 1, 12.8, {0.32, 0.34, 0.36}, 0.06);
      auto bal = [&](double u) { block(q, u - 0.05, u + 0.05, 0.05, 0.15, G, G + 0.82, TRIM); };
      for (int k = 0; k < 6; k++) bal(m - 1.15 + (k * 2.3) / 5);
      block(q, m - 1.5, m + 1.5, 0, 0.2, G + 0.82, G + 0.95, TRIM);
    }
  }
  q.quad({{{PW, CAP, -0.45}, {L - PW, CAP, -0.45}, {L - PW, CAP, LZ}, {PW, CAP, LZ}}}, {0, -1, 0}, UVQ, DEEP, FIXED_);
  block(q, PW, L - PW, -0.45, LZ + 1, CAP, ENT, TRIM);
  q.quad({{{PW, CAP + 0.8, -0.47}, {L - PW, CAP + 0.8, -0.47}, {L - PW, CAP + 1.5, -0.47}, {PW, CAP + 1.5, -0.47}}}, {0, 0, -1}, UVQ, STONE, FIXED_);
  fin(q, 0, L, ENT - 0.25, ENT + 0.1, 0.8, TRIM);
  {
    const double y = ENT + 0.1;
    block(q, PW, L - PW, 0, 1.6, y, y + 0.3, TRIM);
    const double m = jsRound((L - 2 * PW) / 0.85);
    for (int i = 0; i < (int)m; i++) { const double x = PW + ((i + 0.5) * (L - 2 * PW)) / m; prism(q, x, 0.4, y + 0.3, y + 1.35, 0.13, 4, TRIM, plain, 0.08); }
    block(q, PW, L - PW, 0, 0.9, y + 1.35, y + 1.6, TRIM);
    for (double x = PW; x <= L - PW + 0.01; x += (L - 2 * PW) / 6) block(q, x - 0.4, x + 0.4, 0, 0.9, y, y + 1.7, TRIM);
  }
  pavilion(q, 0);
  pavilion(q, L - PW);
  block(q, 0, L, 1.6, 8, ENT + 0.1, ENT + 0.5, hex("#5e6467"));
  if (flag) {
    prism(q, L / 2, 3, TOP, TOP + 11, 0.09, 5, {0.22, 0.22, 0.24}, FIXED_, 0.05);
    const Rgb c[3] = {hex("#1d3f8c"), hex("#eeeeee"), hex("#c8202f")};
    for (int i = 0; i < 3; i++) {
      q.quad({{{L / 2 + 0.1 + i * 1.1, TOP + 8, 3}, {L / 2 + 1.2 + i * 1.1, TOP + 8.1, 3}, {L / 2 + 1.2 + i * 1.1, TOP + 10.8, 3}, {L / 2 + 0.1 + i * 1.1, TOP + 10.7, 3}}}, {0, 0, -1}, UVQ, c[i], FIXED_);
      q.quad({{{L / 2 + 1.2 + i * 1.1, TOP + 8.1, 3}, {L / 2 + 0.1 + i * 1.1, TOP + 8, 3}, {L / 2 + 0.1 + i * 1.1, TOP + 10.7, 3}, {L / 2 + 1.2 + i * 1.1, TOP + 10.8, 3}}}, {0, 0, 1}, UVQ, c[i], FIXED_);
    }
  }
  for (const double x : {0.0, L}) {
    const double s = x == 0 ? -1 : 1;
    if (s < 0) q.quad({{{x, 0, 8}, {x, 0, -1.3}, {x, ENT, -1.3}, {x, ENT, 8}}}, {s, 0, 0}, UVQ, STONE, FIXED_);
    else q.quad({{{x, 0, -1.3}, {x, 0, 8}, {x, ENT, 8}, {x, ENT, -1.3}}}, {s, 0, 0}, UVQ, STONE, FIXED_);
  }
}

// :182
inline void gabrielPalaces(MeshBuilder& out, const Fit&) {
  const palaces::Pal P = mkP();
  palaces::ExtrudeOpts opts;
  opts.eaves = 19.5;
  opts.storeys = {{1, 3.8, true, 0.2}, {7.8, 4.2, false, std::nullopt}, {13.2, 3, false, std::nullopt}};
  opts.bay = 4.3; opts.win = 1.7; opts.rise = 3; opts.inset = 1.6; opts.frames = false;
  using palaces::pts;
  palaces::extrude(out, {pts({-1, 227, -7, 215, -13.4, 208.4, -9.4, 204.4, 15.6, 194.4, 52, 269, 23, 282})}, P, opts);
  palaces::extrude(out, {pts({15.6, 194.4, 50.6, 176.4, 61, 204, 50, 209, 65, 238, 48, 247, 47, 245, 42, 248, 31, 226, 35, 224, 34, 221, 29, 223})}, P, opts);
  palaces::extrude(out, {pts({61, 204, 50.6, 176.4, 65.6, 167.4, 71.6, 167.4, 79, 182, 77, 184, 82, 196})}, P, opts);
  palaces::extrude(out, {pts({119, 208, 91.6, 157.4, 95.6, 153.4, 176.6, 116.4, 180, 124, 178, 125, 199, 168, 172, 181, 169, 174, 155, 181, 159, 189}),
                         pts({120, 181, 158, 163, 149, 144, 111, 162}), pts({167, 159, 181, 152, 171, 133, 158, 139})}, P, opts);
  along(out, {-16, 203}, {69, 162}, [](MeshBuilder& q, double L) { front(q, L, false); });
  along(out, {89, 152}, {174, 111}, [](MeshBuilder& q, double L) { front(q, L, true); });
}
}  // namespace gabriel_ts
}  // namespace lmf4
}  // namespace geo
