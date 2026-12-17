// landmarks/paris/vincennes/donjon.ts — the Donjon de Vincennes (keep, chemise, Chatelet). Complete line-by-line port; `// donjon.ts:N` tags.
// Names live in geo::donjon_vincennes_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_venues_bowl.hpp"

namespace geo {
namespace donjon_vincennes_ts {

using bowl_ts::quadN;
using palaces::rectOn;
using Q4 = std::array<double, 4>;

// donjon.ts:19-41
inline const Rgb STONE = hex("#d8cfbb"), STONE_D = hex("#c4baa4"), SLATE = hex("#4a5058"), DARK = hex("#2e2c2a"), WOOD = hex("#6e5a44");
constexpr double DX = 0, DZ = -3.6, DH = 7.6;
constexpr double D_GALLERY = 44, D_PARAPET = 48.5;
constexpr double T_R = 3.2, T_TOP = 52, T_CORBEL = 47.5;
constexpr double BUTT_W = 2.4, BUTT_D = 0.6;
constexpr Q4 LAT = {-6.5, -1.5, DZ + DH, 12};
constexpr double LAT_H = 41;
constexpr Q4 STAIR = {4, 0, 1.5, 51.5};
constexpr Q4 C = {-26.3, 29.4, -31.3, 23.4};
constexpr double C_H = 15, C_T = 2.6, C_ROOF = 2.4, C_TR = 3.6, C_TH = 18, C_CONE = 7;
constexpr Q4 G = {24, 33, -12, 3};
constexpr double G_H = 20, G_TR = 3.4, G_TH = 23;
constexpr double G_TOWERS[2][2] = {{34.5, -9.5}, {34.5, 0.5}};
constexpr Q4 BELL = {24.7, -7.8, 2.0, 27};
constexpr int SIDES = 20;

// donjon.ts:44
inline void roundCrenels(MeshBuilder& out, double x, double z, double r, double y, double h, int n = 10) {
  for (int i = 0; i < n; i++) {
    const double a = ((double)i / n) * M_PI * 2;
    block(out, x + jsSin(a) * r - 0.45, x + jsSin(a) * r + 0.45, z + jsCos(a) * r - 0.45, z + jsCos(a) * r + 0.45, y, y + h, STONE);
  }
}

// donjon.ts:52
inline void crenels(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double h, double step = 1.6) {
  const double len = jsHypot({x1 - x0, z1 - z0});
  const int n = (int)jsMax(1, std::floor(len / step));
  for (int i = 0; i <= n; i += 2) {
    const double t = (double)i / n, x = x0 + (x1 - x0) * t, z = z0 + (z1 - z0) * t;
    block(out, x - 0.4, x + 0.4, z - 0.4, z + 0.4, y, y + h, STONE);
  }
}

// donjon.ts:61
inline void machicolations(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double proj) {
  block(out, x0 - proj, x1 + proj, z0 - proj, z1 + proj, y, y + 0.5, STONE_D);
  for (double x = x0; x <= x1; x += 1.2) for (const double z : {z0 - proj / 2, z1 + proj / 2}) block(out, x - 0.2, x + 0.2, z - proj / 2, z + proj / 2, y - 1.2, y, STONE_D);
  for (double z = z0; z <= z1; z += 1.2) for (const double x : {x0 - proj / 2, x1 + proj / 2}) block(out, x - proj / 2, x + proj / 2, z - 0.2, z + 0.2, y - 1.2, y, STONE_D);
}

// donjon.ts:67
inline void keep(MeshBuilder& out, double y) {
  const double x0 = DX - DH, x1 = DX + DH, z0 = DZ - DH, z1 = DZ + DH;
  block(out, x0, x1, z0, z1, y, y + D_PARAPET, STONE);
  machicolations(out, x0, x1, z0, z1, y + D_GALLERY, 0.7);
  block(out, x0 - 0.7, x1 + 0.7, z0 - 0.7, z1 + 0.7, y + D_GALLERY + 0.5, y + D_PARAPET, STONE);
  block(out, x0 + 0.3, x1 - 0.3, z0 + 0.3, z1 - 0.3, y + D_PARAPET, y + D_PARAPET + 0.05, STONE_D);
  const Q4 cr[4] = {{x0 - 0.7, x1 + 0.7, z0 - 0.7, z0 - 0.7}, {x0 - 0.7, x1 + 0.7, z1 + 0.7, z1 + 0.7}, {x0 - 0.7, x0 - 0.7, z0 - 0.7, z1 + 0.7}, {x1 + 0.7, x1 + 0.7, z0 - 0.7, z1 + 0.7}};
  for (const Q4& q : cr) crenels(out, q[0], q[1], q[2], q[3], y + D_PARAPET, 1.2);
  block(out, DX - BUTT_W / 2, DX + BUTT_W / 2, z0 - BUTT_D, z0, y, y + D_GALLERY - 1.2, STONE_D);
  block(out, DX - BUTT_W / 2, DX + BUTT_W / 2, z1, z1 + BUTT_D, y, y + D_GALLERY - 1.2, STONE_D);
  block(out, x0 - BUTT_D, x0, DZ - BUTT_W / 2, DZ + BUTT_W / 2, y, y + D_GALLERY - 1.2, STONE_D);
  block(out, x1, x1 + BUTT_D, DZ - BUTT_W / 2, DZ + BUTT_W / 2, y, y + D_GALLERY - 1.2, STONE_D);
  for (int s = 0; s < 6; s++) {
    const double ys = y + 6 + s * 6.4, w = s == 0 ? 0.35 : 1.0, h = s == 0 ? 2.2 : 2.0;
    for (const double t : {-3.6, 3.6}) {
      rectOn(out, Face::mz, z0, DX + t - w / 2, DX + t + w / 2, ys, ys + h, DARK, 0.04);
      rectOn(out, Face::pz, z1, DX + t - w / 2, DX + t + w / 2, ys, ys + h, DARK, 0.04);
      rectOn(out, Face::mx, x0, DZ + t - w / 2, DZ + t + w / 2, ys, ys + h, DARK, 0.04);
      rectOn(out, Face::px, x1, DZ + t - w / 2, DZ + t + w / 2, ys, ys + h, DARK, 0.04);
    }
  }
  const double cc[4][2] = {{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}};
  for (const auto& xz : cc) {
    const double x = xz[0], z = xz[1];
    prism(out, x, z, y, y + T_CORBEL, T_R, SIDES, STONE);
    prism(out, x, z, y + T_CORBEL - 1.2, y + T_CORBEL, T_R, SIDES, STONE_D, FIXED, T_R + 0.5);
    prism(out, x, z, y + T_CORBEL, y + T_TOP - 1.1, T_R + 0.5, SIDES, STONE);
    roundCrenels(out, x, z, T_R + 0.1, y + T_TOP - 1.1, 1.1);
    for (int s = 1; s < 7; s++) {
      const double ys = y + s * 6.5, sx = jsSign(x - DX), sz = jsSign(z - DZ);
      block(out, x + sx * T_R * 0.7 - 0.15, x + sx * T_R * 0.7 + 0.15, z + sz * T_R * 0.7 - 0.15, z + sz * T_R * 0.7 + 0.15, ys, ys + 1.8, DARK);
    }
  }
  const double sx = STAIR[0], sz = STAIR[1], sr = STAIR[2], st = STAIR[3];
  prism(out, sx, sz, y + D_PARAPET, y + st, sr, 12, STONE);
  roundCrenels(out, sx, sz, sr, y + st, 0.9, 6);
  const double lx0 = LAT[0], lx1 = LAT[1], lz0 = LAT[2], lz1 = LAT[3];
  block(out, lx0, lx1, lz0, lz1, y, y + LAT_H, STONE);
  machicolations(out, lx0, lx1, lz0, lz1, y + LAT_H - 1, 0.5);
  crenels(out, lx0 - 0.5, lx1 + 0.5, lz1 + 0.5, lz1 + 0.5, y + LAT_H - 0.5, 1.1);
  for (int s = 1; s < 6; s++) rectOn(out, Face::pz, lz1, (lx0 + lx1) / 2 - 0.4, (lx0 + lx1) / 2 + 0.4, y + s * 6.5, y + s * 6.5 + 1.6, DARK, 0.04);
}

// donjon.ts:116
inline void chemise(MeshBuilder& out, double y) {
  const double x0 = C[0], x1 = C[1], z0 = C[2], z1 = C[3], t = C_T / 2;
  const Q4 runs[4] = {{x0, x1, z0 - t, z0 + t}, {x0, x1, z1 - t, z1 + t}, {x0 - t, x0 + t, z0, z1}, {x1 - t, x1 + t, z0, z1}};
  for (const Q4& r : runs) {
    const double a = r[0], b = r[1], c = r[2], d = r[3];
    block(out, a, b, c, d, y, y + C_H, STONE);
    block(out, a - 0.4, b + 0.4, c - 0.4, d + 0.4, y + C_H - 0.6, y + C_H, STONE_D);
    const bool along = b - a > d - c;
    const double cy = y + C_H;
    if (along) {
      const double zm = (c + d) / 2;
      quadN(out, {{{a, cy, c - 0.4}, {b, cy, c - 0.4}, {b, cy + C_ROOF, zm}, {a, cy + C_ROOF, zm}}}, {0, 0.7, -0.7}, SLATE);
      quadN(out, {{{b, cy, d + 0.4}, {a, cy, d + 0.4}, {a, cy + C_ROOF, zm}, {b, cy + C_ROOF, zm}}}, {0, 0.7, 0.7}, SLATE);
    } else {
      const double xm = (a + b) / 2;
      quadN(out, {{{a - 0.4, cy, d}, {a - 0.4, cy, c}, {xm, cy + C_ROOF, c}, {xm, cy + C_ROOF, d}}}, {-0.7, 0.7, 0}, SLATE);
      quadN(out, {{{b + 0.4, cy, c}, {b + 0.4, cy, d}, {xm, cy + C_ROOF, d}, {xm, cy + C_ROOF, c}}}, {0.7, 0.7, 0}, SLATE);
    }
  }
  const double cc[4][2] = {{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}};
  for (const auto& xz : cc) {
    const double x = xz[0], z = xz[1];
    prism(out, x, z, y, y + C_TH, C_TR, SIDES, STONE);
    prism(out, x, z, y + C_TH - 1, y + C_TH, C_TR, SIDES, STONE_D, FIXED, C_TR + 0.4);
    prism(out, x, z, y + C_TH, y + C_TH + C_CONE, C_TR + 0.6, SIDES, SLATE, FIXED, 0.05);
  }
}

// donjon.ts:146
inline void chatelet(MeshBuilder& out, double y) {
  const double x0 = G[0], x1 = G[1], z0 = G[2], z1 = G[3];
  block(out, x0, x1, z0, z1, y, y + G_H, STONE);
  machicolations(out, x0, x1, z0, z1, y + G_H - 2, 0.5);
  block(out, x0 - 0.5, x1 + 0.5, z0 - 0.5, z1 + 0.5, y + G_H - 1.5, y + G_H, STONE);
  for (int s = 0; s < 3; s++) for (const double t : {-8.0, -1.5}) rectOn(out, Face::mx, x0, t - 0.6, t + 0.6, y + 3 + s * 5.5, y + 5 + s * 5.5, DARK, 0.04);
  for (const auto& xz : G_TOWERS) {
    const double x = xz[0], z = xz[1];
    prism(out, x, z, y, y + G_TH - 2, G_TR, SIDES, STONE);
    prism(out, x, z, y + G_TH - 3, y + G_TH - 2, G_TR, SIDES, STONE_D, FIXED, G_TR + 0.4);
    prism(out, x, z, y + G_TH - 2, y + G_TH, G_TR + 0.4, SIDES, STONE);
    for (int s = 1; s < 4; s++) block(out, x + G_TR - 0.2, x + G_TR + 0.05, z - 0.15, z + 0.15, y + s * 5.5, y + s * 5.5 + 1.6, DARK);
  }
  const double gz = (G_TOWERS[0][1] + G_TOWERS[1][1]) / 2;
  rectOn(out, Face::px, x1, gz - 1.4, gz + 1.4, y, y + 4.2, DARK, 0.05);
  block(out, x1, x1 + 9, gz - 1.2, gz + 1.2, y + 0.2, y + 0.6, WOOD);
  const double bx = BELL[0], bz = BELL[1], br = BELL[2], bt = BELL[3];
  prism(out, bx, bz, y + G_H, y + bt, br, 12, STONE);
  prism(out, bx, bz, y + bt, y + bt + 0.6, br + 0.3, 12, STONE_D);
}

}  // namespace donjon_vincennes_ts

// donjon.ts:177
inline void donjonVincennes(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  donjon_vincennes_ts::keep(out, y);
  donjon_vincennes_ts::chemise(out, y);
  donjon_vincennes_ts::chatelet(out, y);
}

}  // namespace geo
