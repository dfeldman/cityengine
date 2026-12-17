// landmarks/paris/vincennes/enceinte.ts + agronomie.ts — the Chateau de Vincennes enceinte (curtain walls, towers, Tour du Village, Tour du Bois) and
// the Jardin d'Agronomie Tropicale (Porte Chinoise, Temple indochinois, Pavillon de l'Indochine). Complete line-by-line port;
// `// enceinte.ts:N` / `// agronomie.ts:N` tags. Names live in geo::vincennes_ea_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_venues_bowl.hpp"

namespace geo {
namespace vincennes_ea_ts {

using bowl_ts::quadN;
using palaces::archOn;
using palaces::rectOn;

// enceinte.ts:19
inline const Rgb STONE = hex("#d8cfbb"), STONE_D = hex("#c4baa4"), SLATE = hex("#4a5058"), DARK = hex("#2e2c2a");
// enceinte.ts:22-28
constexpr double OX = 97, OZ = 17;
constexpr double W_W = 8.5 - OX, W_E = 183.5 - OX, W_S = -147.6 - OZ, W_N = 183.2 - OZ;
constexpr double W_T = 3.2, W_H = 9.5, W_CORNICE = 0.6;
constexpr double CHEMISE_Z0 = -31.3 - OZ, CHEMISE_Z1 = 23.4 - OZ;
using Box4 = std::array<double, 4>;
// enceinte.ts:30-42 towers (x0 x1 z0 z1 h) in the donjon frame, then shifted
inline const std::array<std::array<double, 5>, 7> TOWERS_RAW = {{
  {180.5, 194.3, 6.2, 26.5, 11}, {174.6, 191.2, -159.8, -140.6, 11.2}, {0.4, 16.8, 176.2, 195.2, 10.5}, {174.8, 191.0, 177.0, 196.3, 10.5},
  {1.4, 17.6, -160.1, -141.0, 9.8}, {180.5, 193.3, -74.1, -60.4, 10.7}, {179.9, 192.7, 94.0, 107.7, 10.5}}};
inline Box4 sh(const Box4& r) { return {r[0] - OX, r[1] - OX, r[2] - OZ, r[3] - OZ}; }
constexpr double BOIS_H = 12.5, BOIS_ROOF = 3;
constexpr double V_H = 40, V_BUTT = 1.0, V_STOREY = 7.5;

// enceinte.ts:48
inline void tower(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double h) {
  block(out, x0, x1, z0, z1, y, y + h, STONE);
  block(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, y + h - W_CORNICE, y + h, STONE_D);
  block(out, x0 - 0.4, x1 + 0.4, z0 - 0.4, z1 + 0.4, y, y + 2.5, STONE_D);
  const double cx = (x0 + x1) / 2, cz = (z0 + z1) / 2;
  rectOn(out, Face::mz, z0, cx - 0.3, cx + 0.3, y + h * 0.5, y + h * 0.5 + 1.6, DARK, 0.04);
  rectOn(out, Face::pz, z1, cx - 0.3, cx + 0.3, y + h * 0.5, y + h * 0.5 + 1.6, DARK, 0.04);
  rectOn(out, Face::mx, x0, cz - 0.3, cz + 0.3, y + h * 0.5, y + h * 0.5 + 1.6, DARK, 0.04);
  rectOn(out, Face::px, x1, cz - 0.3, cz + 0.3, y + h * 0.5, y + h * 0.5 + 1.6, DARK, 0.04);
}

// enceinte.ts:58
inline void walls(MeshBuilder& out, double y) {
  const std::array<Box4, 5> runs = {{{W_W, W_E, W_N - W_T, W_N}, {W_W, W_E, W_S, W_S + W_T}, {W_E - W_T, W_E, W_S, W_N},
                                     {W_W, W_W + W_T, W_S, CHEMISE_Z0}, {W_W, W_W + W_T, CHEMISE_Z1, W_N}}};
  for (const Box4& r : runs) {
    const double x0 = r[0], x1 = r[1], z0 = r[2], z1 = r[3];
    block(out, x0, x1, z0, z1, y, y + W_H, STONE);
    block(out, x0 - 0.25, x1 + 0.25, z0 - 0.25, z1 + 0.25, y + W_H - W_CORNICE, y + W_H, STONE_D);
  }
}

// enceinte.ts:69
inline void village(MeshBuilder& out, double y) {
  const Box4 v = sh({83.3, 109.8, 178.0, 193.9});
  const double x0 = v[0], x1 = v[1], z0 = v[2], z1 = v[3], cx = (x0 + x1) / 2;
  block(out, x0, x1, z0, z1, y, y + V_H, STONE);
  block(out, x0 - 0.4, x1 + 0.4, z0 - 0.4, z1 + 0.4, y + V_H - 1, y + V_H, STONE_D);
  for (const double x : {x0, x0 + 7, x1 - 7 - V_BUTT * 2, x1 - V_BUTT * 2}) for (const auto& zz : {std::array<double, 2>{z0 - V_BUTT, z0}, std::array<double, 2>{z1, z1 + V_BUTT}})
    block(out, x, x + V_BUTT * 2, zz[0], zz[1], y, y + V_H - 1, STONE_D);
  for (const double xa : {x0 - V_BUTT, x1}) for (const double z : {z0, z1 - V_BUTT * 2})
    block(out, xa, xa + V_BUTT, z, z + V_BUTT * 2, y, y + V_H - 1, STONE_D);
  archOn(out, Face::mz, z0 - V_BUTT, cx, y, 4.2, 6.5, DARK);
  archOn(out, Face::pz, z1 + V_BUTT, cx, y, 4.2, 6.5, DARK);
  for (int s = 1; s < 5; s++) for (const double t : {-5.5, 5.5}) {
    const double ys = y + 4 + s * V_STOREY;
    archOn(out, Face::mz, z0, cx + t, ys, 1.8, 3.6, DARK, 0.12);
    archOn(out, Face::pz, z1, cx + t, ys, 1.8, 3.6, DARK, 0.12);
  }
}

// enceinte.ts:86
inline void bois(MeshBuilder& out, double y) {
  const Box4 v = sh({85.5, 106.2, -159.7, -147.5});
  const double x0 = v[0], x1 = v[1], z0 = v[2], z1 = v[3], cx = (x0 + x1) / 2;
  block(out, x0, x1, z0, z1, y, y + BOIS_H, STONE);
  block(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, y + BOIS_H - W_CORNICE, y + BOIS_H, STONE_D);
  for (int i = 0; i < 3; i++) {
    const double d = 1.6 * i + 0.4;
    block(out, x0 + d, x1 - d, z0 + d, z1 - d, y + BOIS_H + i * (BOIS_ROOF / 3), y + BOIS_H + (i + 1) * (BOIS_ROOF / 3), SLATE);
  }
  archOn(out, Face::mz, z0, cx, y, 4.5, 7, DARK);
  archOn(out, Face::pz, z1, cx, y, 4.5, 7, DARK);
}

// enceinte.ts:99
inline void enceinteVincennes(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  walls(out, y);
  for (const auto& t : TOWERS_RAW) {
    const Box4 s = sh({t[0], t[1], t[2], t[3]});
    tower(out, s[0], s[1], s[2], s[3], y, t[4]);
  }
  village(out, y);
  bois(out, y);
}

// agronomie.ts:19-25
inline const Rgb LACQUER = hex("#a3262a"), FADED = hex("#a86a62"), PANEL = hex("#c4b2a8"), TILE = hex("#5c625a"),
  TILE_D = hex("#4a4f49"), GOLD = hex("#d4a640"), A_STONE = hex("#b9b2a4"), RAIL = hex("#6c7270"),
  WHITE = hex("#e8e2d4"), BAND = hex("#9a5040"), A_DARK = hex("#3a4048"), ZINC = hex("#8a9094"), GLASS = hex("#a4b0b2");
inline const double STUCCO = surfaceTag("stucco");   // agronomie.ts:26

// agronomie.ts:29 A hip roof whose eave corners curl up by `lift`
inline void curledRoof(MeshBuilder& out, double cx, double hx, double hz, double yE, double yR, double hl, double lift, const Rgb& c, const Rgb& c2) {
  auto e = [&](double sx, double sz) -> V3 { return {cx + sx * hx, yE + lift, sz * hz}; };
  auto m = [&](double sx, double sz, double f) -> V3 { return {cx + sx * hx * f, yE, sz * hz}; };
  const V3 ra{cx - hl, yR, 0}, rb{cx + hl, yR, 0};
  for (const double sz : {-1.0, 1.0}) {
    const Rgb& cc = sz < 0 ? c : c2;
    quadN(out, {{e(-1, sz), m(-1, sz, 0.4), ra, ra}}, {0, 1, sz}, cc);
    quadN(out, {{m(-1, sz, 0.4), m(1, sz, 0.4), rb, ra}}, {0, 1, sz}, cc);
    quadN(out, {{m(1, sz, 0.4), e(1, sz), rb, rb}}, {0, 1, sz}, cc);
  }
  for (const double sx : {-1.0, 1.0}) quadN(out, {{e(sx, -1), e(sx, 1), sx < 0 ? ra : rb, sx < 0 ? ra : rb}}, {sx, 1, 0}, c2);
  block(out, cx - hl - 0.1, cx + hl + 0.1, -0.15, 0.15, yR - 0.1, yR + 0.3, TILE_D);
}

// agronomie.ts:46-47
constexpr double G_POSTS[4] = {-3.5, -1.4, 1.4, 3.5};
constexpr double G_POST_R = 0.2, G_SIDE_H = 5.2, G_MID_H = 6.6;
constexpr double G_MID_ROOF[3] = {2.4, 6.9, 7.9}, G_SIDE_ROOF[3] = {1.5, 5.4, 6.2};

// agronomie.ts:49
inline void porteChinoise(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  for (const double x : G_POSTS) {
    const double h = std::fabs(x) < 2 ? G_MID_H : G_SIDE_H;
    block(out, x - 0.35, x + 0.35, -0.35, 0.35, y, y + 0.5, A_STONE);
    prism(out, x, 0, y + 0.5, y + h + 0.4, G_POST_R, 8, FADED);
  }
  block(out, -1.6, 1.6, -0.18, 0.18, y + 4.0, y + 4.3, FADED);
  block(out, -1.4, 1.4, -0.12, 0.12, y + 4.3, y + 5.4, PANEL);
  block(out, -1.6, 1.6, -0.2, 0.2, y + 5.4, y + 5.7, FADED);
  block(out, -0.9, 0.9, -0.14, 0.14, y + 5.7, y + 6.6, PANEL);
  for (const double s : {-1.0, 1.0}) {
    block(out, s * 1.4, s * 3.6, -0.16, 0.16, y + 3.4, y + 3.65, FADED);
    block(out, s * 1.4, s * 3.5, -0.1, 0.1, y + 3.65, y + 4.5, PANEL);
    block(out, s * 1.4, s * 3.7, -0.18, 0.18, y + 4.5, y + 4.8, FADED);
    curledRoof(out, s * 2.45, G_SIDE_ROOF[0], 0.75, y + G_SIDE_ROOF[1], y + G_SIDE_ROOF[2], 0.9, 0.35, TILE, TILE_D);
  }
  curledRoof(out, 0, G_MID_ROOF[0], 0.9, y + G_MID_ROOF[1], y + G_MID_ROOF[2], 1.4, 0.4, TILE, TILE_D);
}

// agronomie.ts:72
constexpr double T_POD = 1.2, T_POD_H = 5, T_CELL = 2.8, T_COL = 3.9, T_WALL = 3.6, T_EAVE = 4.1, T_RIDGE = 6.4, T_OVER = 4.9;

// agronomie.ts:74
inline void templeIndochinois(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0), yt = y + T_POD;
  box(out, 0, y + T_POD / 2, 0, T_POD_H, T_POD / 2, T_POD_H, A_STONE, STUCCO);
  for (int i = 0; i < 5; i++) {
    const double t = (i + 1) / 5.0;
    box(out, 0, y + T_POD * t / 2, -T_POD_H - 2.0 + i * 0.4, 3.2, T_POD * t / 2, 0.2 + (4 - i) * 0.2 + 0.01, A_STONE, STUCCO);
  }
  for (const auto& xx : {std::array<double, 2>{-T_POD_H, -3.3}, std::array<double, 2>{3.3, T_POD_H}}) block(out, xx[0], xx[1], -T_POD_H, -T_POD_H + 0.1, yt, yt + 1, RAIL);
  for (const double s : {-1.0, 1.0}) block(out, s * T_POD_H - 0.05, s * T_POD_H + 0.05, -T_POD_H, T_POD_H, yt, yt + 1, RAIL);
  block(out, -T_CELL, T_CELL, -T_CELL, T_CELL, yt, yt + T_WALL, LACQUER);
  box(out, 0, yt + 1.9, -T_CELL - 0.04, 1.0, 1.0, 0.04, GOLD);
  box(out, 0, yt + 1.9, -T_CELL - 0.06, 0.75, 0.12, 0.03, LACQUER);
  for (const double dy : {-0.45, 0.45}) box(out, 0, yt + 1.9 + dy, -T_CELL - 0.06, 0.55, 0.08, 0.03, LACQUER);
  for (const double a : {-T_COL, -T_COL / 3, T_COL / 3, T_COL}) for (const double b : {-T_COL, T_COL}) {
    prism(out, a, b, yt, yt + T_WALL + 0.4, 0.2, 8, LACQUER);
    if (std::fabs(a) > T_COL - 0.1) prism(out, b, a, yt, yt + T_WALL + 0.4, 0.2, 8, LACQUER);
  }
  block(out, -T_COL - 0.2, T_COL + 0.2, -T_COL - 0.2, T_COL + 0.2, yt + T_WALL + 0.2, yt + T_EAVE, LACQUER);
  curledRoof(out, 0, T_OVER, T_OVER, yt + T_EAVE, y + T_POD + T_RIDGE, 1.6, 0.6, TILE, TILE_D);
}

// agronomie.ts:101
constexpr double V_WALL = 6.5, V_BAND = 0.9, V_ROOF = 8, V_BAY = 9, V_BAY_H = 8, V_DOME_R = 4.2, V_DRUM = 1.6, V_DOME_H = 4;

// agronomie.ts:103
inline void pavillonIndochine(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0), hx = fit.hx, hz = fit.hz, bx = hx - V_BAY / 2;
  box(out, 0, y + V_WALL / 2, 0, hx, V_WALL / 2, hz, WHITE, STUCCO);
  box(out, bx, y + V_BAY_H / 2, 0, V_BAY / 2 + 0.3, V_BAY_H / 2, hz + 0.3, WHITE, STUCCO);
  for (int b = 1; b * V_BAND < V_WALL; b++) {
    const double yy = y + b * V_BAND;
    block(out, -hx - 0.04, hx + 0.04, -hz - 0.04, hz + 0.04, yy, yy + 0.1, BAND);
    block(out, bx - V_BAY / 2 - 0.34, bx + V_BAY / 2 + 0.34, -hz - 0.34, hz + 0.34, yy, yy + 0.1, BAND);
  }
  for (double x = -hx + 2.5; x < bx - V_BAY / 2 - 1; x += 3.2) for (const double s : {-1.0, 1.0}) {
    block(out, x - 0.7, x + 0.7, s * (hz + 0.06) - 0.03, s * (hz + 0.06) + 0.03, y + 1.2, y + 4.6, A_DARK);
    prism(out, x, s * (hz + 0.06), y + 4.6, y + 4.7, 0.7, 10, A_DARK);
  }
  block(out, bx - 1.4, bx + 1.4, -hz - 0.36, -hz - 0.3, y, y + 5, A_DARK);
  auto r = [&](double hx2, double cx, double y0, double y1, double hz2) {
    quadN(out, {{{cx - hx2, y0, -hz2}, {cx + hx2, y0, -hz2}, {cx + hx2 - (y1 - y0), y1, 0}, {cx - hx2 + (y1 - y0), y1, 0}}}, {0, 1, -1}, ZINC);
    quadN(out, {{{cx - hx2, y0, hz2}, {cx + hx2, y0, hz2}, {cx + hx2 - (y1 - y0), y1, 0}, {cx - hx2 + (y1 - y0), y1, 0}}}, {0, 1, 1}, ZINC);
    for (const double s : {-1.0, 1.0}) quadN(out, {{{cx + s * hx2, y0, -hz2}, {cx + s * hx2, y0, hz2},
      {cx + s * (hx2 - (y1 - y0)), y1, 0}, {cx + s * (hx2 - (y1 - y0)), y1, 0}}}, {s, 1, 0}, ZINC);
  };
  r(hx + 0.4, 0, y + V_WALL, y + V_ROOF, hz + 0.4);
  prism(out, bx, 0, y + V_BAY_H, y + V_BAY_H + V_DRUM, V_DOME_R + 0.3, 8, WHITE, STUCCO, V_DOME_R + 0.3, true, M_PI / 8);
  dome(out, bx, 0, y + V_BAY_H + V_DRUM, V_DOME_R, V_DOME_H, GLASS, 16, &ZINC);
}

}  // namespace vincennes_ea_ts

inline void enceinteVincennes(MeshBuilder& out, const Fit& fit) { vincennes_ea_ts::enceinteVincennes(out, fit); }
inline void porteChinoise(MeshBuilder& out, const Fit& fit) { vincennes_ea_ts::porteChinoise(out, fit); }
inline void templeIndochinois(MeshBuilder& out, const Fit& fit) { vincennes_ea_ts::templeIndochinois(out, fit); }
inline void pavillonIndochine(MeshBuilder& out, const Fit& fit) { vincennes_ea_ts::pavillonIndochine(out, fit); }

}  // namespace geo
