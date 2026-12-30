// lmF11 (a): paris/monuments notre-dame-de-lorette.ts, saint-ambroise.ts, saint-francois-xavier.ts, saint-laurent.ts, saint-nicolas-des-champs.ts.
// Line-by-line; `// file.ts:N`. Names live in geo::lmf11; file-local helpers in <file>_ts. signText is a documented no-op (geo::signText).
#pragma once
#include <array>
#include <cmath>
#include <tuple>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "column.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"
#include "paris_monuments_churches_builders.hpp"

namespace geo {
namespace lmf11 {

// ---- notre-dame-de-lorette.ts
namespace ndl_ts {
using palaces::Pal;
constexpr double HX = 16.35;  // :12
constexpr double HZ = 34.65;

// notre-dame-de-lorette.ts:19
inline void ndl(MeshBuilder& out) {
  const Pal p = monuments::pal("#c6baa0", "#50565a");
  const Rgb white = hex("#ece7da");
  const Rgb bronze = hex("#3d5a55");
  const double t = 1.6;
  for (int k = 0; k < 6; k++) block(out, -8.2 + k * 0.04, 7.4 - k * 0.04, -34.65 + k * 0.28, -29, 0, (t * (k + 1)) / 6, k % 2 ? p.deep : shade(p.deep, 1.08));
  block(out, -16.3, 16.2, -26.3, 19.2, 0, 14.0, p.stone);
  block(out, -12.6, 12.0, -29.2, -26.2, 0, 14.0, p.stone);
  block(out, -13.6, 14.0, 19, 29.4, 0, 14.0, p.stone);
  block(out, -16.5, 16.4, -26.5, 19.4, 14.0, 14.5, p.trim);
  block(out, -13.8, 14.2, 19.2, 29.6, 14.0, 14.5, p.trim);
  for (const auto& r : std::vector<std::array<double, 4>>{{-16.4, -9.0, -26.4, 19.3}, {8.4, 16.3, -26.4, 19.3}, {-13.7, -9.0, 19.3, 29.5}, {8.4, 14.1, 19.3, 29.5}}) {
    roof(out, r[0], r[1], r[2], r[3], 14.5, 1.8, 0.01, 0.01, p.slate);
  }
  for (const Face f : {Face::mx, Face::px}) {
    const double pl = f == Face::mx ? -16.3 : 16.2;
    for (double y = 0.6; y < 5.4; y += 0.7) palaces::rectOn(out, f, pl, -26.2, 19.2, y, y + 0.07, shade(p.stone, 0.82), 0.03);
    for (double z = -22; z < 18; z += 6.2) {
      palaces::archOn(out, f, pl, z, 6.2, 2.5, 5.6, p.glass);
      palaces::rectOn(out, f, pl, z - 1.6, z + 1.6, 12.0, 12.25, p.trim, 0.1);
    }
  }
  block(out, -9.0, 8.4, -29.2, 29.4, 14.0, 20.3, p.stone);
  block(out, -9.2, 8.6, -29.4, 29.6, 20.3, 20.8, p.trim);
  roof(out, -9.2, 8.6, -29.4, 29.6, 20.8, 4.6, 8.9, 0.01, p.slate);
  for (double z = -22; z < 26; z += 6.2) {
    for (const auto& e : std::vector<std::pair<Face, double>>{{Face::mx, -9.0}, {Face::px, 8.4}}) palaces::archOn(out, e.first, e.second, z, 15.4, 2.0, 3.8, p.glass);
  }
  monuments::apseWall(out, -0.3, 29.4, 5.0, 0, 12, 15, p.stone, p.slate, p.glass, 8);

  const double zf = -29.2;
  block(out, -7.6, 6.8, -34.6, zf, 0, t, p.deep);
  palaces::rectOn(out, Face::mz, zf, -7.4, 6.6, t, 18.0, shade(p.stone, 0.68), 0.04);
  for (double y = t + 0.7; y < 16; y += 0.9) palaces::rectOn(out, Face::mz, zf, -7.4, 6.6, y, y + 0.06, shade(p.stone, 0.5), 0.05);
  palaces::rectOn(out, Face::mz, zf, -2.4, 1.6, t, 10.3, shade(p.stone, 0.85), 0.07);
  palaces::rectOn(out, Face::mz, zf, -1.75, 0.95, t, 9.4, bronze, 0.1);
  for (const double x : {-10.3, 9.7}) {
    palaces::rectOn(out, Face::mz, zf, x - 1.2, x + 1.2, 0, 4.6, p.dark, 0.05);
    palaces::pedimentOn(out, Face::mz, zf, x - 1.7, x + 1.7, 4.7, 0.9, 0.2, p.trim);
  }
  for (const double x : {-6.1, -2.1, 1.3, 5.3}) classicalColumn(out, x, -33.6, t, 18.0, 0.92, white, monuments::colOpts(ColumnOrder::corinthian, ColumnTier::near, M_PI));
  for (const double x : {-6.1, 5.3}) block(out, x - 0.75, x + 0.75, -30.6, zf, t, 18.0, shade(p.stone, 0.9));
  block(out, -7.7, 6.9, -34.7, zf, 18.0, 20.3, p.trim);
  block(out, -8.0, 7.2, -35.0, zf, 20.3, 20.75, shade(p.trim, 1.03));
  signText(out, "BEATAE MARIAE VIRGINI LAURETANAE", -0.4, 19.15, -34.76, 0.46, shade(p.stone, 0.6), M_PI);
  palaces::pedimentOn(out, Face::mz, -35.0, -8.0, 7.2, 20.75, 4.3, 0.5, p.trim);
  roof(out, -8.0, 7.2, -35.0, zf, 20.75, 4.3, 7.6, 0.01, p.slate);
  for (const auto& e : std::vector<std::array<double, 2>>{{-5.3, 0.9}, {-3.8, 1.5}, {-2.2, 2.1}, {-0.4, 2.7}, {1.4, 2.1}, {3.0, 1.5}, {4.5, 0.9}}) monuments::figure(out, e[0], 20.8, -35.1, e[1], shade(p.trim, 0.88));
  monuments::figure(out, -0.4, 25.05, -34.6, 2.5, white);
  monuments::figure(out, -7.5, 20.75, -34.6, 2.3, white);
  monuments::figure(out, 6.7, 20.75, -34.6, 2.3, white);

  const double bx0 = -15.4;
  const double bx1 = -8.7;
  const double bz0 = 19.6;
  const double bz1 = 26.3;
  block(out, bx0, bx1, bz0, bz1, 14.0, 24.0, p.stone);
  block(out, bx0 - 0.2, bx1 + 0.2, bz0 - 0.2, bz1 + 0.2, 24.0, 24.45, p.trim);
  block(out, bx0 + 0.3, bx1 - 0.3, bz0 + 0.3, bz1 - 0.3, 24.45, 30.2, p.stone);
  block(out, bx0 - 0.1, bx1 + 0.1, bz0 - 0.1, bz1 + 0.1, 30.2, 30.8, p.trim);
  const double cx = (bx0 + bx1) / 2;
  const double cz = (bz0 + bz1) / 2;
  palaces::archOn(out, Face::mz, bz0 + 0.3, cx, 25.1, 3.5, 4.5, p.glass);
  palaces::archOn(out, Face::pz, bz1 - 0.3, cx, 25.1, 3.5, 4.5, p.glass);
  palaces::archOn(out, Face::mx, bx0 + 0.3, cz, 25.1, 3.5, 4.5, p.glass);
  palaces::archOn(out, Face::px, bx1 - 0.3, cz, 25.1, 3.5, 4.5, p.glass);
  prism(out, cx, cz, 30.8, 31.6, 1.4, 4, p.lead, FIXED, 0.4, true);
  block(out, cx - 0.05, cx + 0.05, cz - 0.05, cz + 0.05, 31.4, 33.2, p.dark);
  block(out, cx - 0.35, cx + 0.35, cz - 0.05, cz + 0.05, 32.4, 32.5, p.dark);
  palaces::SideOpts so;
  so.sides = std::vector<Face>{Face::mz};
  so.h = 0.1;
  palaces::balustrade(out, -7.4, 6.6, -29.2, -28.8, 20.8, p, so);
}
}  // namespace ndl_ts

// notre-dame-de-lorette.ts:15
inline void notreDameDeLorette(MeshBuilder& out, const Fit& fit) {
  monuments::graded(out, fit, ndl_ts::HX, ndl_ts::HZ, [](MeshBuilder& q) { ndl_ts::ndl(q); });
}

// ---- saint-ambroise.ts
namespace ambroise_ts {
using palaces::Pal;
constexpr double HZ = 43.8;  // :9
inline const Pal P = monuments::pal("#e4dcc6", "#5e656a");
inline const Rgb GLASS = hex("#242a33");
inline const Rgb DOOR = hex("#2a2520");
inline const Ring PLAN = monuments::ring({19.1, -1.1, 18.4, 28.5, 15.8, 28.2, 14.5, 29.7, 14.1, 28.2, 11.6, 28.6, 12.8, 30.3, 11.8, 33.6, 8.6, 35.2, 6.2, 34.3, 6.9, 37.6, 5.0, 41.7, 1.4, 43.8, 1.0, 42.7, -2.4, 43.6, -5.6, 40.8, -6.8, 37.6,
  -6.0, 33.9, -8.1, 35.4, -11.6, 33.7, -12.7, 30.4, -11.4, 28.6, -18.3, 28.6, -18.8, -1.0, -13.0, -1.6, -12.9, -11.6, -16.1, -13.8, -16.1, -16.6, -12.8, -18.9, -12.7, -28.9, 13.1, -28.9, 13.0, -19.1,
  16.0, -16.8, 16.0, -13.8, 12.9, -11.8, 12.9, -1.8});

// saint-ambroise.ts:60
inline void crossOn(MeshBuilder& out, double z) {
  block(out, -0.12, 0.12, z + 0.3, z + 0.55, 35.4, 38.0, P.trim);
  block(out, -0.75, 0.75, z + 0.3, z + 0.55, 36.7, 37.0, P.trim);
}

// saint-ambroise.ts:65
inline void tower(MeshBuilder& out, double x) {
  const double h = 3.45;
  const double z0 = -36.9;
  const double z1 = -29.6;
  const double zc = (z0 + z1) / 2;
  block(out, x - h, x + h, z0, z1, 0, 37.5, P.stone);
  for (const double y : {13.0, 26.4, 37.4}) block(out, x - h - 0.22, x + h + 0.22, z0 - 0.22, z1 + 0.22, y, y + 0.55, P.trim);
  block(out, x - h - 0.45, x + h + 0.45, z0 - 0.45, z1 + 0.45, 37.95, 38.65, shade(P.trim, 1.03));
  for (const auto& e : std::vector<std::tuple<Face, double, double>>{{Face::mz, z0, x}, {Face::pz, z1, x}, {Face::mx, x - h, zc}, {Face::px, x + h, zc}}) {
    const Face f = std::get<0>(e);
    const double pl = std::get<1>(e);
    const double t = std::get<2>(e);
    for (const double u : {-1.05, 1.05}) palaces::archOn(out, f, pl, t + u, 16.0, 1.2, 5.6, GLASS);
    palaces::clockOn(out, f, pl, t, 24.1, 1.35, P);
    for (const double u : {-1.05, 1.05}) palaces::archOn(out, f, pl, t + u, 28.0, 1.5, 7.8, GLASS);
    palaces::rectOn(out, f, pl, t - 0.18, t + 0.18, 28, 35.2, P.trim, 0.1);
  }
  prism(out, x, zc, 38.65, 66.5, 3.4, 8, P.slate, FIXED, 0.3, true);
  for (int i = 0; i < 4; i++) {
    const double a = ((i + 0.5) / 4) * M_PI * 2;
    monuments::pinnacle(out, x + jsSin(a) * 3.8, zc + jsCos(a) * 3.8, 38.65, 6.6, 1.5, P.slate);
  }
  for (const auto& e : std::vector<std::array<double, 2>>{{0, -1}, {0, 1}, {-1, 0}, {1, 0}}) {
    const double nx = e[0], nz = e[1];
    block(out, x + nx * 2.6 - (nz != 0 ? 0.8 : 0.18), x + nx * 2.6 + (nz != 0 ? 0.8 : 0.18), zc + nz * 2.6 - (nx != 0 ? 0.8 : 0.18), zc + nz * 2.6 + (nx != 0 ? 0.8 : 0.18), 42.2, 45.6, shade(P.slate, 1.08));
  }
  block(out, x - 0.05, x + 0.05, zc - 0.05, zc + 0.05, 66.3, 68.0, P.dark);
  block(out, x - 0.45, x + 0.45, zc - 0.05, zc + 0.05, 67.1, 67.2, P.dark);
}

// saint-ambroise.ts:27
inline void ambroise(MeshBuilder& out) {
  monuments::walls(out, PLAN, 0, 13, P.stone, &P.slate);
  monuments::band(out, PLAN, 12.6, 0.4, 0.2, P.trim);
  monuments::archesOn(out, PLAN, 5.0, 2.0, 5.6, 5.0, GLASS, 4.0);
  block(out, -7.6, 7.6, -37, 28, 13, 24, P.stone);
  block(out, -7.9, 7.9, -37.2, 28.2, 24, 24.5, P.trim);
  roof(out, -7.9, 7.9, -37.2, 28.2, 24.5, 6.4, 7.9, 0.01, P.slate);
  for (const auto& e : std::vector<std::pair<Face, double>>{{Face::mx, -7.6}, {Face::px, 7.6}}) {
    for (double z = -26; z < 26; z += 5.0) palaces::archOn(out, e.first, e.second, z, 15.5, 2.4, 6.2, GLASS);
  }
  monuments::apseWall(out, 0, 28, 7.4, 13, 22, 29, P.stone, P.slate, GLASS, 8);

  const double z = -HZ + 0.65;
  const double w = 11.8;
  block(out, -w, w, z, -28, 0, 28, P.stone);
  for (const auto& e : std::vector<std::array<double, 3>>{{0, 3.1, 9.6}, {-7.3, 2.3, 7.8}, {7.3, 2.3, 7.8}}) {
    const double x = e[0], r = e[1], h = e[2];
    block(out, x - r - 0.8, x + r + 0.8, z - 0.8, z, 0, h + 1.7, P.trim);
    palaces::pedimentOn(out, Face::mz, z - 0.8, x - r - 1.0, x + r + 1.0, h + 1.7, 1.2, 0.3, P.trim);
    palaces::archOn(out, Face::mz, z - 0.8, x, 0, r * 2 + 0.9, h + 0.6, P.deep, 0.05);
    palaces::archOn(out, Face::mz, z - 0.8, x, 0, r * 2, h, DOOR, 0.1);
  }
  block(out, -w - 0.2, w + 0.2, z - 0.35, z, 12.5, 13.0, P.trim);
  for (int i = 0; i < 12; i++) palaces::archOn(out, Face::mz, z, -w + (2 * w * (i + 0.5)) / 12, 13.1, 1.15, 3.1, GLASS);
  block(out, -w - 0.2, w + 0.2, z - 0.3, z, 16.5, 16.85, P.trim);
  monuments::roseOn(out, Face::mz, z, 0, 21.6, 3.6, GLASS, P.trim);
  for (int i = 0; i < 12; i++) {
    const double a = (i / 12.0) * M_PI * 2;
    palaces::rectOn(out, Face::mz, z, jsCos(a) * 2.9 - 0.14, jsCos(a) * 2.9 + 0.14, 21.6 + jsSin(a) * 2.9 - 0.14, 21.6 + jsSin(a) * 2.9 + 0.14, P.trim, 0.14);
  }
  for (const double x : {-7.4, 7.4}) {
    palaces::archOn(out, Face::mz, z, x, 18.0, 1.3, 4.4, P.deep, 0.06);
    prism(out, x, z - 0.2, 18.0, 21.8, 0.32, 6, P.trim, FIXED, 0.24, true);
  }
  block(out, -w - 0.1, w + 0.1, z - 0.3, z, 26.2, 26.6, P.trim);
  for (const double x : {-2.2, 0.0, 2.2}) palaces::archOn(out, Face::mz, z, x, 27.0, 1.1, 2.6, GLASS);
  palaces::pedimentOn(out, Face::mz, z, -w, w, 28, 7.6, 2.0, P.trim);
  roof(out, -w, w, z + 2, -28, 28, 7.6, w, 0.01, P.slate);
  crossOn(out, z);
  for (const double x : {-w + 0.2, w - 0.2}) {
    block(out, x - 0.55, x + 0.55, z - 0.3, z + 0.8, 0, 28, P.trim);
    monuments::pinnacle(out, x, z + 0.25, 28, 6.0, 1.4, P.trim);
  }
  for (const double s : {-1.0, 1.0}) tower(out, s * 15.7);
}
}  // namespace ambroise_ts

// saint-ambroise.ts:26
inline void saintAmbroise(MeshBuilder& out, const Fit& fit) {
  monuments::graded(out, fit, 19.1, ambroise_ts::HZ, [](MeshBuilder& q) { ambroise_ts::ambroise(q); });
}

// ---- saint-francois-xavier.ts
namespace sfx_ts {
using palaces::Pal;
constexpr double HX = 16.3;  // :10
constexpr double HZ = 47.0;

// saint-francois-xavier.ts:17
inline void sfx(MeshBuilder& out) {
  const Pal p = monuments::pal("#d8ccb2", "#535d64");
  block(out, -15.3, 15.3, -40, 33, 0, 14, p.stone);
  roof(out, -15.6, 15.6, -40, 33, 14, 2.6, 5.0, 0.01, p.slate);
  block(out, -8.0, 8.0, -40, 33, 14, 22, p.stone);
  roof(out, -8.4, 8.4, -40, 33.2, 22, 7.5, 8.4, 0.01, p.slate);
  block(out, -16.3, 16.3, -12.4, 5.0, 0, 22, p.stone);
  roof(out, -16.6, 16.6, -12.6, 5.2, 22, 7.5, 0.01, 8.9, p.slate);
  for (const double s : {-1.0, 1.0}) {
    const double x = s * 16.3;
    out.quad({{{x + s * 0.02, 22, -12.4}, {x + s * 0.02, 22, 5.0}, {x + s * 0.02, 29.5, -3.7}, {x + s * 0.02, 29.5, -3.7}}}, {s, 0, 0}, UVQ, p.stone, FIXED);
    monuments::roseOn(out, s < 0 ? Face::mx : Face::px, x, -3.7, 15.5, 2.6, p.glass, p.trim);
    palaces::archOn(out, s < 0 ? Face::mx : Face::px, x, -3.7, 1.0, 2.6, 6.0, p.dark);
  }
  for (double z = -36; z < 31; z += 4.8) {
    if (z > -14 && z < 7) continue;
    for (const double s : {-1.0, 1.0}) {
      palaces::archOn(out, s < 0 ? Face::mx : Face::px, s * 8.0, z, 15.5, 1.8, 5.0, p.glass);
      palaces::archOn(out, s < 0 ? Face::mx : Face::px, s * 15.3, z, 3.5, 1.8, 6.5, p.glass);
    }
  }
  monuments::apseWall(out, 0, 33, 8.0, 14, 22, 29.5, p.stone, p.slate, p.glass, 8);
  monuments::apseWall(out, 0, 33, 13.5, 0, 14, 16.5, p.stone, p.slate, p.glass, 10);
  const double dz = -3.7;
  block(out, -8.4, 8.4, dz - 8.4, dz + 8.4, 22, 26.5, p.stone);
  prism(out, 0, dz, 26.5, 33.5, 7.2, 24, p.stone, FIXED);
  monuments::drumArches(out, 0, dz, 7.2, 27.6, 12, 1.4, 4.6, p.glass, &p.trim);
  prism(out, 0, dz, 33.5, 34.3, 7.7, 24, p.trim, FIXED);
  {
    monuments::DomeOpts o;
    o.sides = 24; o.steps = 8; o.ribs = 12;
    monuments::domeOf(out, 0, dz, 34.3, 7.1, 7.4, p.lead, monuments::quarter, o);
  }
  prism(out, 0, dz, 41.6, 44.4, 1.2, 8, p.stone, FIXED);
  monuments::drumArches(out, 0, dz, 1.2, 41.9, 6, 0.5, 1.8, p.dark);
  {
    monuments::DomeOpts o;
    o.sides = 8; o.steps = 4;
    monuments::domeOf(out, 0, dz, 44.4, 1.3, 1.3, p.lead, monuments::quarter, o);
  }
  box(out, 0, 46.3, dz, 0.06, 0.6, 0.06, p.gold, FIXED);

  const double zf = -45.4;
  block(out, -8.8, 8.8, zf, -39.9, 0, 23.2, p.stone);
  block(out, -8.8, 8.8, -47.0, zf, 0, 0.6, p.trim);
  palaces::archOn(out, Face::mz, zf, 0, 0.6, 3.4, 8.6, p.dark);
  for (const double s : {-1.0, 1.0}) palaces::archOn(out, Face::mz, zf, s * 5.0, 0.6, 2.0, 5.8, p.dark);
  for (const double s : {-1.0, 1.0}) palaces::rectOn(out, Face::mz, zf, s * 7.0 - 0.4, s * 7.0 + 0.4, 0.6, 22.0, p.trim, 0.25);
  block(out, -14.9, 14.9, zf - 0.4, zf + 0.4, 11.4, 12.2, p.trim);
  monuments::roseOn(out, Face::mz, zf, 0, 16.6, 3.1, p.glass, p.trim);
  for (const double s : {-1.0, 1.0}) palaces::archOn(out, Face::mz, zf, s * 4.6, 13.8, 1.4, 3.8, p.deep);
  block(out, -9.2, 9.2, zf - 0.5, zf + 0.4, 22.2, 23.6, p.trim);
  palaces::pedimentOn(out, Face::mz, zf - 0.5, -9.4, 9.4, 23.6, 4.6, 0.6, p.trim);
  roof(out, -9.0, 9.0, zf, -39.9, 23.6, 4.6, 9.0, 0.01, p.slate);
  box(out, 0, 29.4, zf + 0.2, 0.08, 1.0, 0.08, p.stone, FIXED);
  box(out, 0, 29.8, zf + 0.2, 0.45, 0.08, 0.08, p.stone, FIXED);
  for (const double s : {-1.0, 1.0}) {
    const double tx = s * 11.7;
    const double tz = -42.6;
    block(out, tx - 2.9, tx + 2.9, tz - 2.8, tz + 2.8, 0, 25.0, p.stone);
    palaces::archOn(out, Face::mz, tz - 2.8, tx, 2.0, 1.4, 4.2, p.glass);
    palaces::archOn(out, Face::mz, tz - 2.8, tx, 15.0, 1.4, 3.6, p.glass);
    block(out, tx - 3.2, tx + 3.2, tz - 3.1, tz + 3.1, 25.0, 25.9, p.trim);
    block(out, tx - 2.5, tx + 2.5, tz - 2.5, tz + 2.5, 25.9, 35.2, p.stone);
    for (const Face f : {Face::mz, Face::pz, Face::mx, Face::px}) {
      const double plane = f == Face::mz ? tz - 2.5 : f == Face::pz ? tz + 2.5 : f == Face::mx ? tx - 2.5 : tx + 2.5;
      const double u = f == Face::mz || f == Face::pz ? tx : tz;
      palaces::archOn(out, f, plane, u, 29.4, 2.4, 4.4, p.deep);
      for (const double d : {-0.6, 0.6}) palaces::archOn(out, f, plane, u + d, 29.8, 0.9, 3.4, p.dark, 0.1);
      if (f == Face::mz) {
        prism(out, u, plane - 0.05, 27.0, 27.1, 0.7, 16, p.trim, FIXED);
        box(out, u, 27.0, plane - 0.08, 0.6, 0.6, 0.03, p.trim, FIXED);
      }
    }
    block(out, tx - 2.9, tx + 2.9, tz - 2.9, tz + 2.9, 35.2, 36.4, p.trim);
    prism(out, tx, tz, 36.4, 37.4, 2.4, 16, p.stone, FIXED);
    {
      monuments::DomeOpts o;
      o.sides = 16; o.steps = 5;
      monuments::domeOf(out, tx, tz, 37.4, 2.4, 3.2, p.lead, [](double t) { return std::pow(jsCos(std::asin(std::min(1.0, t))), 0.7); }, o);
    }
    prism(out, tx, tz, 40.4, 41.4, 0.35, 8, p.lead, FIXED, 0.2);
    box(out, tx, 42.6, tz, 0.07, 1.2, 0.07, p.dark, FIXED);
    box(out, tx, 43.0, tz, 0.45, 0.07, 0.07, p.dark, FIXED);
  }
}
}  // namespace sfx_ts

// saint-francois-xavier.ts:13
inline void saintFrancoisXavier(MeshBuilder& out, const Fit& fit) {
  monuments::graded(out, fit, sfx_ts::HX, sfx_ts::HZ, [](MeshBuilder& q) { sfx_ts::sfx(q); });
}

// ---- saint-laurent.ts
namespace laurent_ts {
using palaces::Pal;
constexpr double HX = 24;  // :10
constexpr double HZ = 35.3;
inline const Pal P = monuments::pal("#9a9480", "#474d52");
inline const Rgb GLASS = hex("#20242c");
inline const Rgb LEAD = hex("#34393d");
constexpr double AX = -7.75;
constexpr double FZ = -31.5;
constexpr double NW = 7.6;
constexpr double EAVES = 21;
constexpr double RIDGE = 29;
inline const Ring PLAN = monuments::ring({24.0, 21.8, 17.2, 24.8, 16.6, 23.4, 13.3, 23.5, 10.9, 27.6, 7.1, 27.4, 4.6, 23.6, 1.4, 23.6, -2.3, 27.5, -1.2, 31.0, -3.2, 34.1, -7.4, 35.3, -11.6, 33.8, -13.6, 30.6, -12.2, 27.1, -15.9, 23.5, -17.0, 19.5, -22.7, 19.6,
  -23.7, -31.5, 8.2, -31.4, 8.2, -8.3, 21.5, -8.4, 21.6, -0.7, 16.0, -0.6, 18.6, 12.1, 21.8, 11.4});

// saint-laurent.ts:33
inline void laurent(MeshBuilder& out) {
  using monuments::pointedOn;
  monuments::walls(out, PLAN, 0, 11.5, P.stone, &P.slate);
  monuments::band(out, PLAN, 11.2, 0.35, 0.2, P.trim);
  block(out, AX - NW, AX + NW, FZ, 22, 11.5, EAVES, P.stone);
  block(out, AX - NW - 0.3, AX + NW + 0.3, FZ, 22.2, EAVES, EAVES + 0.5, P.trim);
  roof(out, AX - NW - 0.3, AX + NW + 0.3, FZ, 22.2, EAVES + 0.5, RIDGE - EAVES - 0.5, NW + 0.3, 0.01, P.slate);
  roof(out, -23.7, AX - NW, FZ + 8, 19.6, 11.5, 3.2, 0.01, 0.01, P.slate);
  block(out, AX + NW, 21.4, -8.3, 11.0, 11.5, 18.5, P.stone);
  roof(out, AX + NW, 21.6, -8.5, 11.2, 18.5, 5.5, 0.01, 9.8, P.slate);
  pointedOn(out, Face::px, 21.4, 1.3, 8.4, 5.0, 8.4, GLASS);
  monuments::apseWall(out, AX, 22, 8.0, 11.5, 19.5, 24, P.stone, P.slate, GLASS, 8);
  for (double z = -25; z < 16; z += 6.6) {
    pointedOn(out, Face::mx, -23.7, z + 3.3, 3.2, 3.6, 7.2, GLASS);
    block(out, -24.7, -23.7, z - 0.55, z + 0.55, 0, 10.4, P.trim);
    monuments::pinnacle(out, -24.2, z, 10.4, 3.0, 0.8, P.trim);
    pointedOn(out, Face::mx, AX - NW, z + 3.3, 13.4, 3.4, 6.4, GLASS);
    pointedOn(out, Face::px, AX + NW, z + 3.3, 13.4, 3.4, 6.4, GLASS);
    if (z < -9) {
      pointedOn(out, Face::px, 8.2, z + 3.3, 3.2, 3.6, 7.2, GLASS);
      block(out, 8.2, 9.2, z - 0.55, z + 0.55, 0, 10.4, P.trim);
      monuments::pinnacle(out, 8.7, z, 10.4, 3.0, 0.8, P.trim);
    }
  }

  block(out, AX - 5.4, AX + 5.4, FZ - 1.9, FZ, 0, 11.2, P.stone);
  pointedOn(out, Face::mz, FZ - 1.9, AX, 0, 6.4, 9.7, shade(P.stone, 0.62), 0.05);
  pointedOn(out, Face::mz, FZ - 1.9, AX, 0, 5.2, 8.7, hex("#2b2a2c"), 0.09);
  palaces::rectOn(out, Face::mz, FZ - 1.9, AX - 2.5, AX + 2.5, 4.6, 6.2, hex("#7a6a4c"), 0.12);
  block(out, AX - 5.9, AX + 5.9, FZ - 2.1, FZ, 11.2, 11.65, P.trim);
  monuments::roseOn(out, Face::mz, FZ, AX, 16.0, 3.6, GLASS, P.trim);
  block(out, AX - NW, AX + NW, FZ - 0.25, FZ, 20.0, 20.6, P.trim);
  const double W = NW + 0.1;
  const double xa = AX - W;
  const double xb = AX + W;
  out.quad({{{xb, EAVES - 0.3, FZ - 0.06}, {xa, EAVES - 0.3, FZ - 0.06}, {AX, RIDGE + 0.8, FZ - 0.06}, {AX, RIDGE + 0.8, FZ - 0.06}}}, {0, 0, -1}, UVQ, P.stone, FIXED);
  for (const auto& e : std::vector<std::array<double, 2>>{{AX - 2.4, 3.6}, {AX, 5.0}, {AX + 2.4, 3.6}}) pointedOn(out, Face::mz, FZ, e[0], EAVES + 0.4, 1.5, e[1], GLASS, 0.1);
  block(out, AX - 0.1, AX + 0.1, FZ - 0.1, FZ + 0.1, RIDGE + 0.6, RIDGE + 2.8, P.trim);
  block(out, AX - 0.6, AX + 0.6, FZ - 0.1, FZ + 0.1, RIDGE + 1.9, RIDGE + 2.15, P.trim);
  for (const double x : {AX - 8.3, AX + 8.3}) {
    block(out, x - 0.85, x + 0.85, FZ - 1.2, FZ + 0.4, 0, 24, P.trim);
    monuments::pinnacle(out, x, FZ - 0.4, 24, 6.5, 1.4, P.trim);
  }
  pointedOn(out, Face::mz, FZ, -19.8, 3.6, 3.6, 6.8, GLASS);

  const double tx = 3.6;
  const double tz = -26.6;
  const double h = 4.6;
  block(out, tx - h, tx + h, tz - h, tz + h, 0, 30, P.stone);
  for (const double y : {11.5, 20.5, 29.8}) block(out, tx - h - 0.2, tx + h + 0.2, tz - h - 0.2, tz + h + 0.2, y, y + 0.5, P.trim);
  for (const auto& e : std::vector<std::tuple<Face, double, double>>{{Face::mz, tz - h, tx}, {Face::pz, tz + h, tx}, {Face::px, tx + h, tz}, {Face::mx, tx - h, tz}}) {
    const Face f = std::get<0>(e);
    const double pl = std::get<1>(e);
    const double t = std::get<2>(e);
    for (const double u : {-1.3, 1.3}) pointedOn(out, f, pl, t + u, 22.0, 1.7, 6.8, GLASS);
    pointedOn(out, f, pl, t, 13.0, 2.2, 6.4, GLASS);
  }
  for (const auto& e : std::vector<std::array<double, 2>>{{-1, -1}, {1, -1}, {-1, 1}, {1, 1}}) monuments::pinnacle(out, tx + e[0] * (h - 0.3), tz + e[1] * (h - 0.3), 30.2, 5, 0.9, P.trim);
  prism(out, tx, tz, 30.2, 37.5, 3.2, 8, LEAD, FIXED, 1.75, true);
  for (int i = 0; i < 8; i++) {
    const double a = ((i + 0.5) / 8) * M_PI * 2;
    block(out, tx + jsSin(a) * 2.35 - 0.25, tx + jsSin(a) * 2.35 + 0.25, tz + jsCos(a) * 2.35 - 0.25, tz + jsCos(a) * 2.35 + 0.25, 33.0, 35.0, shade(P.trim, 0.85));
  }
  prism(out, tx, tz, 37.5, 51, 1.75, 8, LEAD, FIXED, 0.08, true);
  block(out, tx - 0.05, tx + 0.05, tz - 0.05, tz + 0.05, 50.6, 53.0, P.dark);
}
}  // namespace laurent_ts

// saint-laurent.ts:29
inline void saintLaurent(MeshBuilder& out, const Fit& fit) {
  monuments::graded(out, fit, laurent_ts::HX, laurent_ts::HZ, [](MeshBuilder& q) { laurent_ts::laurent(q); });
}

// ---- saint-nicolas-des-champs.ts
namespace nicolas_ts {
using palaces::Pal;
constexpr double HX = 20.65;  // :10
constexpr double HZ = 46.3;
inline const Pal P = monuments::pal("#c6b793", "#4a5054");
inline const Rgb GLASS = hex("#22262c");
inline const Rgb DARK = hex("#2d2823");
inline const Ring PLAN = monuments::ring({20.7, -18.9, 15.3, -18.5, 15.3, -26.4, 18.4, -26.4, 18.7, -30.5, 15.4, -30.5, 15.4, -34.4, 19.0, -34.4, 19.2, -38.9, 11.5, -39.2, 11.5, -42.6, -20.3, -46.3, -20.0, 23.9, -17.6, 31.8, -11.0, 38.1,
  -12.4, 40.0, -14.5, 39.2, -14.8, 40.8, -10.7, 44.2, -7.2, 39.6, -5.6, 40.2, -6.2, 43.2, -4.8, 46.1, -1.1, 46.1, 0.5, 43.2, -0.1, 40.3, 9.7, 36.4, 14.0, 31.3, 15.5, 24.3, 15.4, -12.2, 20.5, -13.0});
constexpr double AX = -2.5;
constexpr double NW = 7.2;
constexpr double EAVES = 19;
constexpr double RIDGE = 27.5;

// saint-nicolas-des-champs.ts:96
inline void front(MeshBuilder& q) {
  using monuments::pointedOn;
  const double hw = 16;
  block(q, -hw, hw, 0, 2, 0, 11, P.stone);
  auto gable = [&](double x0, double x1, double y, double r) {
    const double m = (x0 + x1) / 2;
    q.quad({{{x1, y, -0.04}, {x0, y, -0.04}, {m, y + r, -0.04}, {m, y + r, -0.04}}}, {0, 0, -1}, UVQ, P.stone, 0);
    block(q, m - 0.1, m + 0.1, -0.12, 0.08, y + r - 0.2, y + r + 1.5, P.trim);
  };
  block(q, -NW - 0.3, NW + 0.3, 0, 1.6, 11, EAVES, P.stone);
  gable(-NW - 0.3, NW + 0.3, EAVES, RIDGE - EAVES + 1);
  gable(-hw, -NW - 0.3, 11, 5.2);
  gable(NW + 0.3, hw - 8, 11, 4.2);
  pointedOn(q, Face::mz, 0, 0, 0, 5.0, 7.6, shade(P.stone, 0.62), 0.05);
  pointedOn(q, Face::mz, 0, 0, 0, 3.8, 6.8, DARK, 0.09);
  pointedOn(q, Face::mz, 0, 0, 9.6, 5.4, 10.6, GLASS);
  for (const double x : {-11.5, 7.0}) {
    pointedOn(q, Face::mz, 0, x, 0, 2.2, 4.2, DARK);
    pointedOn(q, Face::mz, 0, x, 5.4, 3.2, 6.2, GLASS);
  }
  for (const double x : {-NW - 0.5, NW + 0.5, -hw + 0.5}) {
    block(q, x - 0.5, x + 0.5, -0.7, 0.3, 0, 12.5, P.trim);
    monuments::pinnacle(q, x, -0.2, 12.5, 3.2, 0.9, P.trim);
  }
}

// saint-nicolas-des-champs.ts:32
inline void nicolas(MeshBuilder& out) {
  using monuments::pointedOn;
  monuments::walls(out, PLAN, 0, 11, P.stone, &P.slate);
  monuments::band(out, PLAN, 10.7, 0.3, 0.2, P.trim);
  roof(out, -20.3, AX - NW, -44, 30, 11, 5, 0.01, 0.01, P.slate);
  roof(out, AX + NW, 15.5, -36, 30, 11, 5, 0.01, 0.01, P.slate);
  block(out, AX - NW, AX + NW, -43, 34, 11, EAVES, P.stone);
  block(out, AX - NW - 0.25, AX + NW + 0.25, -43, 34.2, EAVES, EAVES + 0.45, P.trim);
  roof(out, AX - NW - 0.25, AX + NW + 0.25, -43, 34.2, EAVES + 0.45, RIDGE - EAVES - 0.45, NW + 0.25, 0.01, P.slate);
  monuments::apseWall(out, AX, 34, 7.2, 11, 18.5, 24, P.stone, P.slate, GLASS, 8);

  for (double z = -30; z < 26; z += 6.4) {
    pointedOn(out, Face::mx, -20.2, z + 3.2, 3.0, 3.6, 6.8, GLASS);
    block(out, -21.1, -20.2, z - 0.5, z + 0.5, 0, 10.2, P.trim);
    monuments::pinnacle(out, -20.65, z, 10.2, 3.0, 0.8, P.trim);
    pointedOn(out, Face::mx, AX - NW, z + 3.2, 12.8, 3.0, 5.4, GLASS);
    pointedOn(out, Face::px, AX + NW, z + 3.2, 12.8, 3.0, 5.4, GLASS);
    monuments::pinnacle(out, AX - NW - 1.1, z, 15.6, 4.0, 0.7, P.trim);
    monuments::pinnacle(out, AX + NW + 1.1, z, 15.6, 4.0, 0.7, P.trim);
    if (z > -13 && z < 22) {
      pointedOn(out, Face::px, 15.4, z + 3.2, 3.0, 3.6, 6.8, GLASS);
      block(out, 15.4, 16.3, z - 0.5, z + 0.5, 0, 10.2, P.trim);
      monuments::pinnacle(out, 15.85, z, 10.2, 3.0, 0.8, P.trim);
    }
  }
  palaces::rectOn(out, Face::mz, -18.75, 16.2, 19.8, 0, 6.5, P.trim, 0.06);
  palaces::rectOn(out, Face::mz, -18.75, 17.0, 19.0, 0, 4.6, DARK, 0.1);
  pointedOn(out, Face::mz, -39.0, 15.3, 3.0, 2.6, 5.4, GLASS);

  MeshBuilder q;
  nicolas_ts::front(q);
  placed(out, q, -0.1158, -4.4, -44.45);

  const double tx = 6.9;
  const double tz = -38.5;
  const double h = 4.6;
  block(out, tx - h, tx + h, tz - h, tz + h, 0, 36.2, P.stone);
  for (const double y : {11.2, 22.0, 29.2}) block(out, tx - h - 0.15, tx + h + 0.15, tz - h - 0.15, tz + h + 0.15, y, y + 0.35, P.trim);
  block(out, tx - h - 0.3, tx + h + 0.3, tz - h - 0.3, tz + h + 0.3, 36.2, 36.8, P.trim);
  block(out, tx - h - 0.15, tx + h + 0.15, tz - h - 0.15, tz + h + 0.15, 36.8, 37.8, shade(P.stone, 1.03));
  block(out, tx - h + 0.25, tx + h - 0.25, tz - h + 0.25, tz + h - 0.25, 37.7, 37.85, P.lead);
  for (const auto& e : std::vector<std::tuple<Face, double, double>>{{Face::mz, tz - h, tx}, {Face::pz, tz + h, tx}, {Face::px, tx + h, tz}, {Face::mx, tx - h, tz}}) {
    const Face f = std::get<0>(e);
    const double pl = std::get<1>(e);
    const double t = std::get<2>(e);
    for (const double u : {-1.3, 1.3}) {
      pointedOn(out, f, pl, t + u, 22.9, 1.35, 5.7, GLASS);
      pointedOn(out, f, pl, t + u, 30.0, 1.35, 5.7, GLASS);
    }
    pointedOn(out, f, pl, t, 13.0, 1.8, 6.0, GLASS);
  }
  for (const auto& e : std::vector<std::array<double, 2>>{{-1, -1}, {1, -1}, {-1, 1}, {1, 1}}) monuments::pinnacle(out, tx + e[0] * (h - 0.1), tz + e[1] * (h - 0.1), 37.8, 3.2, 1.0, P.trim);
}
}  // namespace nicolas_ts

// saint-nicolas-des-champs.ts:28
inline void saintNicolasDesChamps(MeshBuilder& out, const Fit& fit) {
  monuments::graded(out, fit, nicolas_ts::HX, nicolas_ts::HZ, [](MeshBuilder& q) { nicolas_ts::nicolas(q); });
}

}  // namespace lmf11
}  // namespace geo
