// lmF2: paris/minor/halle-pajol.ts and paris/montmartre/maison-rose.ts. `// file.ts:N` tags. Names in geo::lmf2.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "paris_monuments_common.hpp"
#include "signage.hpp"

namespace geo {
namespace lmf2 {
namespace a_ts {
using geo::block; using geo::beam; using geo::hex; using geo::shade; using geo::pane; using geo::box;
inline const std::array<V2, 4> UVQ = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
}  // namespace a_ts

// halle-pajol.ts:19
inline void hallePajol(MeshBuilder& out, const Fit& fit) {
  using namespace a_ts;
  const double FIXED_ = 0;
  const double g = fit.grade.value_or(0.5);
  const double HX = 20.55, HZ = 70.3;
  const double X0 = -HX, X1 = HX, XM = 2.05;
  const Rgb STEEL = hex("#24272a"), CEDAR = hex("#a9663c"), CEDAR2 = hex("#94552f"), PV = hex("#2d3a4d"), GLASS = hex("#6f8591"), DARK = hex("#27303a"), RAIL = hex("#9aa0a0"), DECK = hex("#6e6a64");
  const double gl = surfaceTag("glass"), wood = surfaceTag("planks");
  auto q = [&](const std::array<V3, 4>& p, const V3& n, const Rgb& c, double tag = 0) { out.quad(p, n, UVQ, c, tag); };
  const double yE = g + 9.6, yR = g + 13.2;
  const double ZL = -57;
  const int rows = 12;
  const double pitch = (HZ - ZL) / rows;
  auto bay = [&](double z0, double z1, double x0, double x1) {
    const double zr = z0 + (z1 - z0) * 0.3;
    q({{V3{x0, yE, z0}, V3{x1, yE, z0}, V3{x1, yR, zr}, V3{x0, yR, zr}}}, {0, 0.7, -0.7}, GLASS, gl);
    q({{V3{x0, yR, zr}, V3{x1, yR, zr}, V3{x1, yE, z1}, V3{x0, yE, z1}}}, {0, 0.9, 0.3}, PV, gl);
    const double xs[2] = {x0, x1}; const double ss[2] = {-1, 1};
    for (int k = 0; k < 2; k++) {
      const double x = xs[k], s = ss[k];
      q({{V3{x, yE, z0}, V3{x, yE, z1}, V3{x, yR, zr}, V3{x, yR, zr}}}, {s, 0, 0}, GLASS, gl);
    }
    beam(out, {x0, yR + 0.02, zr}, {x1, yR + 0.02, zr}, 0.07, STEEL);
    const int n = (int)jsRound((x1 - x0) / 3);
    for (int i = 1; i < n; i++) {
      const double x = x0 + ((x1 - x0) * i) / n;
      beam(out, {x, yE + 0.02, z0}, {x, yR + 0.02, zr}, 0.03, STEEL);
    }
  };
  for (int i = 0; i < rows; i++) {
    const double z0 = ZL + i * pitch, z1 = z0 + pitch;
    bay(z0, z1, X0, XM);
    bay(z0, z1, XM, X1);
  }
  for (int i = 0; i <= rows; i++) {
    const double z = ZL + i * pitch;
    for (double x : {X0, XM, X1}) block(out, x - 0.18, x + 0.18, z - 0.18, z + 0.18, 0, yE + 0.1, STEEL);
    beam(out, {X0, yE, z}, {X1, yE, z}, 0.14, STEEL, 0.32);
    if (i < rows) beam(out, {X0, g + 6.2, z}, {XM, g + 6.2, z}, 0.04, STEEL);
  }
  for (double x : {X0, XM, X1}) beam(out, {x, yE, ZL}, {x, yE, HZ}, 0.14, STEEL, 0.28);
  for (double x : {X0, XM}) beam(out, {x, g + 6.2, ZL}, {x, g + 6.2, HZ}, 0.09, STEEL);

  const double cx0 = XM + 0.3, cx1 = X1 - 0.3, cz0 = ZL, cz1 = HZ - 0.3;
  const double yTop = g + 8;
  block(out, cx0, cx1, cz0, cz1, 0, yTop, CEDAR);
  q({{V3{cx0, yTop + 0.01, cz0}, V3{cx1, yTop + 0.01, cz0}, V3{cx1, yTop + 0.01, cz1}, V3{cx0, yTop + 0.01, cz1}}}, {0, 1, 0}, shade(DECK, 0.9));
  {
    const double xs[2] = {cx0, cx1}; const double ss[2] = {-1, 1};
    for (int k = 0; k < 2; k++) {
      const double x = xs[k], s = ss[k];
      const int n = (int)jsRound((cz1 - cz0) / 3.9);
      for (int i = 0; i < n; i++) {
        const double z = cz0 + ((cz1 - cz0) * (i + 0.5)) / n;
        q({{V3{x + s * 0.04, g + 0.2, z - 1.9}, V3{x + s * 0.04, g + 0.2, z + 1.9}, V3{x + s * 0.04, yTop, z + 1.9}, V3{x + s * 0.04, yTop, z - 1.9}}}, {s, 0, 0}, (i % 2) ? CEDAR : CEDAR2, wood);
        const double wins[2][3] = {{g + 0.3, 3.1, (i % 3 == 0) ? 1.5 : 1.2}, {g + 4.4, 2.6, 1.2}};
        for (int wI = 0; wI < 2; wI++) {
          const double y0 = wins[wI][0], h = wins[wI][1], w = wins[wI][2];
          q({{V3{x + s * 0.08, y0, z - w}, V3{x + s * 0.08, y0, z + w}, V3{x + s * 0.08, y0 + h, z + w}, V3{x + s * 0.08, y0 + h, z - w}}}, {s, 0, 0}, DARK, gl);
        }
      }
    }
  }
  block(out, cx0 - 1.7, cx0, cz0 + 3, cz1, g + 3.85, g + 4.05, DECK);
  beam(out, {cx0 - 1.7, g + 5.05, cz0 + 3}, {cx0 - 1.7, g + 5.05, cz1}, 0.03, RAIL);
  for (int i = 0; i < 44; i++) {
    const double z = cz0 + 3 + ((cz1 - cz0 - 3) * i) / 44;
    block(out, cx0 - 1.72, cx0 - 1.68, z - 0.02, z + 0.02, g + 4.05, g + 5.05, RAIL);
    if (i % 4 == 0) block(out, cx0 - 1.75, cx0 - 1.65, z - 0.05, z + 0.05, g, g + 3.85, STEEL);
  }
  q({{V3{cx0 + 2, g + 0.3, cz1 + 0.04}, V3{cx1 - 2, g + 0.3, cz1 + 0.04}, V3{cx1 - 2, yTop - 1, cz1 + 0.04}, V3{cx0 + 2, yTop - 1, cz1 + 0.04}}}, {0, 0, 1}, DARK, gl);

  const double lz0 = -HZ, lz1 = ZL;
  const double ly = g + 8.2, lr = g + 14.6;
  const double lx0 = -16.5;
  block(out, lx0, X1, lz0, lz1, 0, ly, CEDAR);
  const double zm = (lz0 + lz1) / 2;
  q({{V3{lx0, ly, lz0}, V3{X1, ly, lz0}, V3{X1, lr, zm}, V3{lx0, lr, zm}}}, {0, 0.7, -0.7}, shade(CEDAR, 0.9), wood);
  q({{V3{lx0, lr, zm}, V3{X1, lr, zm}, V3{X1, ly, lz1}, V3{lx0, ly, lz1}}}, {0, 0.7, 0.7}, shade(CEDAR, 0.84), wood);
  {
    const double xs[2] = {lx0, X1}; const double ss[2] = {-1, 1};
    for (int k = 0; k < 2; k++) {
      const double x = xs[k], s = ss[k];
      q({{V3{x, ly, lz0}, V3{x, ly, lz1}, V3{x, lr, zm}, V3{x, lr, zm}}}, {s, 0, 0}, s < 0 ? CEDAR : CEDAR2, wood);
    }
  }
  beam(out, {X1 + 0.1, ly + 0.05, lz0}, {X1 + 0.1, ly + 0.05, lz1}, 0.14, STEEL, 0.2);
  beam(out, {X1 + 0.1, g + 4.2, lz0}, {X1 + 0.1, g + 4.2, lz1}, 0.08, STEEL);
  for (double z : {lz0, zm, lz1}) block(out, X1 - 0.02, X1 + 0.3, z - 0.16, z + 0.16, 0, ly, STEEL);
  auto ww = [&](double z, double y0, double h, double w, const Rgb& c) {
    q({{V3{X1 + 0.04, y0, z + w}, V3{X1 + 0.04, y0, z - w}, V3{X1 + 0.04, y0 + h, z - w}, V3{X1 + 0.04, y0 + h, z + w}}}, {1, 0, 0}, c, gl);
  };
  ww(zm + 3.4, g + 4.6, 2.4, 2.1, DARK);
  ww(zm - 3.2, g + 4.6, 2.4, 1.5, DARK);
  ww(zm, g + 0.2, 3.2, 3.2, DARK);
  for (int i = 0; i < 8; i++) {
    const double x = lx0 + 3 + i * 4.6;
    q({{V3{x - 1.3, g + 0.6, lz0 - 0.04}, V3{x + 1.3, g + 0.6, lz0 - 0.04}, V3{x + 1.3, g + 3.4, lz0 - 0.04}, V3{x - 1.3, g + 3.4, lz0 - 0.04}}}, {0, 0, -1}, DARK, gl);
    q({{V3{x - 1.3, g + 4.6, lz0 - 0.04}, V3{x + 1.3, g + 4.6, lz0 - 0.04}, V3{x + 1.3, g + 7, lz0 - 0.04}, V3{x - 1.3, g + 7, lz0 - 0.04}}}, {0, 0, -1}, DARK, gl);
    block(out, x - 0.03, x + 0.03, lz0 - 0.03, lz0 + 0.03, ly + 1.0, ly + 2.0, RAIL);
  }
  signText(out, "BIBLIOTH\xC3\x88QUE", X1 + 0.12, g + 9.3, zm, 0.72, Rgb{0.93, 0.93, 0.9}, M_PI / 2);  // halle-pajol.ts:120
  signText(out, "V\xC3\x81""CLAV HAVEL", X1 + 0.12, g + 8.4, zm, 0.72, Rgb{0.93, 0.93, 0.9}, M_PI / 2);  // :121
}

// maison-rose.ts:36
inline void maisonRose(MeshBuilder& out, const Fit&) {
  using namespace a_ts;
  const double W = 9.5, D = 7, GROUND_H = 3.0, UPPER_H = 2.9, EAVES_OVER = 0.35, RIDGE_H = 2.2, BAY = 2.6, WIN_W = 1.0, WIN_H = 1.5;
  const double SHUTTER_W = 0.5, DOOR_W = 1.1, DOOR_H = 2.2, TERRACE_D = 3.0;
  const int TABLES = 4;
  const std::string WALL = "#e8a5ab", TRIM = "#f1e4d8", SHUTTER = "#3f7a4a", GLASS = "#34404a", ROOF = "#a8553c", CHIMNEY = "#c9b8a4", DECK = "#7a6a58", PLANT = "#3b6f3a", TABLE = "#2c2c2c";
  const double FIXED_ = 0;
  const double stucco = surfaceTag("stucco");
  const double tile = surfaceTag("tile");
  const double hw = W / 2;
  const double hd = D / 2;
  const double H = GROUND_H + UPPER_H;
  const Rgb wall = hex(WALL);
  box(out, 0, H / 2, 0, hw, H / 2, hd, wall, stucco);
  box(out, 0, 0.3, 0, hw + 0.03, 0.3, hd + 0.03, hex(TRIM), stucco);
  box(out, 0, GROUND_H, 0, hw + 0.04, 0.07, hd + 0.04, hex(TRIM), stucco);
  auto face = [&](Face f, double len, double plane, bool door) {
    const int n = (int)jsMax(1, jsRound(len / BAY));
    const double step = len / n;
    for (int i = 0; i < n; i++) {
      const double t = -len / 2 + step * (i + 0.5);
      const bool isDoor = door && i == n - 1;
      if (isDoor) {
        pane(out, f, plane, t, 0.1, DOOR_W, DOOR_H, hex(SHUTTER), 0.06);
        pane(out, f, plane, t, 1.2, DOOR_W * 0.6, 0.9, hex(GLASS), 0.09);
      } else {
        pane(out, f, plane, t, 0.9, WIN_W, WIN_H, hex(GLASS), 0.05);
        for (double s : {-1.0, 1.0}) pane(out, f, plane, t + s * (WIN_W / 2 + SHUTTER_W / 2 + 0.03), 0.8, SHUTTER_W, WIN_H + 0.2, hex(SHUTTER), 0.07);
      }
      pane(out, f, plane, t, GROUND_H + 0.7, WIN_W, WIN_H, hex(GLASS), 0.05);
      for (double s : {-1.0, 1.0}) pane(out, f, plane, t + s * (WIN_W / 2 + SHUTTER_W / 2 + 0.03), GROUND_H + 0.6, SHUTTER_W, WIN_H + 0.2, hex(SHUTTER), 0.07);
    }
  };
  face(Face::mz, W, -hd, true);
  face(Face::pz, W, hd, false);
  face(Face::mx, D, -hw, false);
  face(Face::px, D, hw, false);
  const double rx = hw + EAVES_OVER;
  const double rz = hd + EAVES_OVER;
  const double ry = H - 0.1;
  const double top = ry + RIDGE_H;
  const Rgb rc = hex(ROOF);
  const double sl = RIDGE_H / rz;
  out.quad({{V3{-rx, ry, -rz}, V3{rx, ry, -rz}, V3{rx, top, 0}, V3{-rx, top, 0}}}, {0, 1, -sl}, UVQ, rc, tile);
  out.quad({{V3{rx, ry, rz}, V3{-rx, ry, rz}, V3{-rx, top, 0}, V3{rx, top, 0}}}, {0, 1, sl}, UVQ, rc, tile);
  for (double s : {-1.0, 1.0}) {
    const double x = s * (hw + 0.02);
    if (s < 0) out.quad({{V3{x, H, hd}, V3{x, H, -hd}, V3{x, top - 0.1, 0}, V3{x, top - 0.1, 0}}}, {s, 0, 0}, UVQ, wall, stucco);
    else out.quad({{V3{x, H, -hd}, V3{x, H, hd}, V3{x, top - 0.1, 0}, V3{x, top - 0.1, 0}}}, {s, 0, 0}, UVQ, wall, stucco);
  }
  box(out, hw * 0.45, top + 0.2, 0.4, 0.35, 0.9, 0.35, hex(CHIMNEY), stucco);
  const double dz = -hd - TERRACE_D / 2;
  box(out, 0, 0.06, dz, hw + 0.5, 0.06, TERRACE_D / 2, hex(DECK), FIXED_);
  for (double x : {-hw - 0.3, -hw * 0.3, hw * 0.4, hw + 0.3}) box(out, x, 0.45, -hd - TERRACE_D + 0.15, 0.4, 0.4, 0.25, hex(PLANT), FIXED_);
  for (int i = 0; i < TABLES; i++) {
    const double x = -hw + 1.2 + i * ((W - 2.4) / (TABLES - 1));
    const double z = -hd - TERRACE_D * ((i % 2) ? 0.7 : 0.4);
    box(out, x, 0.72, z, 0.4, 0.03, 0.4, hex(TABLE), FIXED_);
    box(out, x, 0.36, z, 0.04, 0.36, 0.04, hex(TABLE), FIXED_);
    for (double s : {-1.0, 1.0}) box(out, x + s * 0.65, 0.45, z, 0.22, 0.04, 0.22, hex(TABLE), FIXED_);
  }
}
}  // namespace lmf2
}  // namespace geo
