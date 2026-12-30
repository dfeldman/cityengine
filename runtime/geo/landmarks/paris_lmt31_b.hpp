// lmT31 (b): paris/monuments/fontaine-chateau-eau.ts and paris/museums/credit-municipal.ts. Line-by-line; `// file.ts:N` tags.
// sittingLion (plaza-common.ts:101) and civic.ts stack are ported here; bands/rustic come from paris_extras.hpp, circle/basin/spout from paris_lmt4_kit.hpp.
// the MONT DE PIETE board is a real sign() call. Names live in geo::lmt31::b_ts.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "paris_lmt4_kit.hpp"
#include "paris_extras.hpp"
#include "paris_monuments_plaza_common.hpp"
#include "paris_palaces_common.hpp"
#include "column.hpp"
#include "models.hpp"
#include "kit.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt31 {
namespace b_ts {
using palaces::archOn;
using palaces::pedimentOn;
using palaces::rectOn;
using palaces::slabOn;

// ================================================================ fontaine-chateau-eau.ts
namespace fce {
constexpr double G = plaza_common_ts::G;
inline const Rgb STONE = hex("#d6d0c1");  // :13
inline const Rgb PALE = hex("#e1dccf");   // :14
inline const Rgb BRONZE = hex("#47635a");
inline const Rgb WATER = hex("#5f8a9a");
inline const Rgb SPRAY = hex("#dbe8ec");
constexpr double R = 15.2;

// plaza-common.ts:101 A seated lion, 1 unit tall.
inline void sittingLion(MeshBuilder& q, const Rgb& c) {
  using plaza_common_ts::blob;
  blob(q, 0, 0.26, -0.3, 0.2, 0.25, 0.28, c, 7, 4);
  beam(q, {0, 0.34, -0.25}, {0, 0.66, 0.08}, 0.14, c, 0.17);
  blob(q, 0, 0.73, 0.12, 0.2, 0.22, 0.2, c, 8, 5);
  blob(q, 0, 0.82, 0.25, 0.1, 0.11, 0.12, c, 6, 4);
  beam(q, {0, 0.77, 0.33}, {0, 0.76, 0.4}, 0.05, c);
  for (const int s : {-1, 1}) {
    beam(q, {s * 0.1, 0.55, 0.15}, {s * 0.1, 0, 0.26}, 0.05, c);
    beam(q, {s * 0.1, 0.03, 0.2}, {s * 0.1, 0.03, 0.34}, 0.055, c, 0.03);
    beam(q, {s * 0.19, 0.08, -0.2}, {s * 0.15, 0.04, 0.08}, 0.06, c, 0.04);
  }
  beam(q, {0.14, 0.06, -0.48}, {0.26, 0.04, -0.12}, 0.025, c);
}
}  // namespace fce

namespace fce {
inline void pier(MeshBuilder& q) {  // :24
  block(q, -2.1, 2.1, 5.4, 8.4, 0, G + 1.9, STONE);
  block(q, -2.3, 2.3, 5.2, 8.6, G + 1.9, G + 2.15, PALE);
  q.quad({{{-1.6, 0, 8.4}, {1.6, 0, 8.4}, {1.6, G + 1.7, 8.4}, {-1.6, G + 1.7, 8.4}}}, {0, 0, 1}, UVQ, shade(STONE, 0.95), FIXED);
  block(q, -1.5, 1.5, 8.4, 9.2, 0, G + 0.7, shade(STONE, 0.92));
  for (const int s : {-1, 1}) {
    plaza_common_ts::set(q, s * 1.1, G + 2.15, 6.9, s * 0.42, 2.45, [](MeshBuilder& m) { sittingLion(m, BRONZE); });
    const double dx = jsSin(s * 0.42);
    const double dz = jsCos(s * 0.42);
    mk_ts::spout(q, {s * 1.1 + dx * 1.0, G + 4.0, 6.9 + dz * 1.0}, {s * 1.1 + dx * 6.4, G + 0.25, 6.9 + dz * 6.4}, 0.65, 0.05, SPRAY);
  }
}

inline void draw(MeshBuilder& q) {  // :37
  mk_ts::basin(q, mk_ts::circle(R, 40), mk_ts::circle(R - 0.5, 40), 0, G + 0.42, STONE, WATER);
  column_ts::lathe(q, 0, 0, {{6.2, 0}, {6.2, G + 0.72}, {5.2, G + 0.72}, {5.2, G + 1.34}, {4.2, G + 1.34}, {4.2, G + 1.96}, {3.2, G + 1.96}, {3.2, G + 2.5}, {0.01, G + 2.5}}, 28, STONE);
  const double y0 = G + 2.5;
  column_ts::lathe(q, 0, 0, {{1.7, y0}, {1.7, y0 + 1.9}}, 16, shade(STONE, 0.82));
  for (int i = 0; i < 8; i++) {
    const double a = ((i + 0.5) / 8) * M_PI * 2;
    column_ts::lathe(q, jsSin(a) * 2.25, jsCos(a) * 2.25, {{0.26, y0}, {0.16, y0 + 0.4}, {0.17, y0 + 1.6}, {0.3, y0 + 1.9}}, 8, PALE);
  }
  const double y1 = y0 + 1.9;
  column_ts::lathe(q, 0, 0, {{0.5, y1}, {2.8, y1 + 0.05}, {3.1, y1 + 0.55}, {3.1, y1 + 0.75}}, 28, PALE);
  column_ts::lathe(q, 0, 0, {{2.85, y1 + 0.68}, {0.01, y1 + 0.68}}, 24, WATER);
  column_ts::lathe(q, 0, 0, {{0.62, y1 + 0.68}, {0.34, y1 + 1.0}, {0.48, y1 + 1.35}, {0.26, y1 + 1.65}, {0.22, y1 + 2.35}, {0.42, y1 + 2.75}}, 12, STONE);
  const double y2 = y1 + 2.75;
  column_ts::lathe(q, 0, 0, {{0.42, y2}, {1.05, y2 + 0.05}, {1.3, y2 + 0.42}, {1.3, y2 + 0.55}}, 20, PALE);
  column_ts::lathe(q, 0, 0, {{1.1, y2 + 0.5}, {0.01, y2 + 0.5}}, 16, WATER);
  column_ts::lathe(q, 0, 0, {{0.2, y2 + 0.5}, {0.14, y2 + 0.9}, {0.28, y2 + 1.15}, {0.05, y2 + 1.5}}, 8, STONE);
  column_ts::lathe(q, 0, 0, {{0.05, y2 + 1.5}, {0.18, y2 + 2.1}, {0.13, y2 + 2.9}, {0.02, y2 + 3.4}}, 8, SPRAY);
  for (int k = 0; k < 4; k++) plaza_common_ts::set(q, 0, 0, 0, M_PI / 4 + (k * M_PI) / 2, 1, pier);
}
}  // namespace fce
inline void fontaineChateauEau(MeshBuilder& out, const Fit& fit) {  // :67
  palaces::fitted(out, fit, fce::R, fce::R, fce::draw);
}

// ================================================================ credit-municipal.ts
namespace cm {
constexpr double HX = 48;  // :9
constexpr double HZ = 38.2;
inline const Ring& OUTER() {  // :12
  static const Ring r = palaces::pts({-40.8, -38.2, -33.6, -35.5, -3.5, -28.6, 42, -22.6, 43.5, -16.2, 40.2, 14.2, 38.4, 25.3, 47.4, 24.4, 48, 35.6, -39.9, 38.2, -39, 26.1, -11.7, 25.5, -10.7, 17.7, -35.3, 13.8, -37.8, 23.2,
    -48, 21.3, -46, 21.2, -38.3, -12.6, -47.9, -15.1});
  return r;
}
inline const std::vector<Ring>& COURTS() {
  static const std::vector<Ring> c = {
    palaces::pts({-25.2, -22.2, -29.2, -3.7, -10.4, -0.8, -7.9, -18.5}),
    palaces::pts({3.7, -17, 2, -4, 19.9, -0.2, 23.5, -14.6}),
    palaces::pts({0, 9.5, -1.7, 22.5, 16.9, 26.7, 20, 11.6}),
  };
  return c;
}
constexpr double DOOR_X = 8;
constexpr double DOOR_Z = -27.1;

// civic.ts:69 A chimney stack on a roof.
inline void stack(MeshBuilder& out, double x, double z, double y0, double y1, double hw, double hd, const Rgb& c, const Rgb& pot) {
  out.quad({{{x - hw, y0, z - hd}, {x + hw, y0, z - hd}, {x + hw, y1, z - hd}, {x - hw, y1, z - hd}}}, {0, 0, -1}, UVQ, c, FIXED);
  out.quad({{{x + hw, y0, z + hd}, {x - hw, y0, z + hd}, {x - hw, y1, z + hd}, {x + hw, y1, z + hd}}}, {0, 0, 1}, UVQ, c, FIXED);
  out.quad({{{x - hw, y0, z + hd}, {x - hw, y0, z - hd}, {x - hw, y1, z - hd}, {x - hw, y1, z + hd}}}, {-1, 0, 0}, UVQ, c, FIXED);
  out.quad({{{x + hw, y0, z - hd}, {x + hw, y0, z + hd}, {x + hw, y1, z + hd}, {x + hw, y1, z - hd}}}, {1, 0, 0}, UVQ, c, FIXED);
  out.quad({{{x - hw, y1, z - hd}, {x + hw, y1, z - hd}, {x + hw, y1, z + hd}, {x - hw, y1, z + hd}}}, {0, 1, 0}, UVQ, c, FIXED);
  for (const double s : {-0.5, 0.5}) prism(out, x + s * hw, z, y1, y1 + 0.5, 0.14, 6, pot, FIXED, 0.11);
}

inline void draw(MeshBuilder& out) {  // :54
  const palaces::Pal p = palaces::palette("#d3c7ad", "#4f565b");
  const double E = 18;
  palaces::ExtrudeOpts eo;
  eo.eaves = E; eo.bay = 3.6; eo.win = 1.5; eo.rise = 4; eo.inset = 2; eo.dormers = true;
  eo.storeys = {palaces::Storey{0, 2.8, false, 1.2}, palaces::Storey{5, 3, false, 0.8}, palaces::Storey{9.4, 2.8, false, 0.8}, palaces::Storey{13.6, 2.4, false, 0.7}};
  std::vector<Ring> rings{OUTER()};
  for (const Ring& c : COURTS()) rings.push_back(c);
  palaces::extrude(out, rings, p, eo);
  extras_ts::rustic(out, OUTER(), 0.2, 4.8, 0.55, p.deep, 5);
  extras_ts::bands(out, OUTER(), {4.8}, 0.28, 0.14, p.trim, 5);
  extras_ts::bands(out, OUTER(), {9.2}, 0.18, 0.1, p.trim, 5);

  const double f = DOOR_Z - 0.8;
  const double m = DOOR_X;
  const double w = 5.2;
  block(out, m - w, m + w, f, DOOR_Z + 1.6, 0, 13.8, p.stone);
  for (double y = 0.6; y < 9.4; y += 0.55) rectOn(out, Face::mz, f, m - w, m + w, y - 0.04, y + 0.04, p.deep, 0.03);
  rectOn(out, Face::mz, f, m - 3.6, m + 3.6, 0.2, 9.1, shade(p.stone, 1.03), 0.04);
  archOn(out, Face::mz, f, m, 0, 5.4, 8.9, shade(p.stone, 0.78), 0.06);
  rectOn(out, Face::mz, f, m - 2.7, m + 2.7, 0, 4.5, Rgb{0.13, 0.26, 0.19}, 0.09);
  rectOn(out, Face::mz, f, m - 0.05, m + 0.05, 0, 4.5, Rgb{0.07, 0.15, 0.11}, 0.11);
  rectOn(out, Face::mz, f, m - 2.5, m + 2.5, 4.75, 5.45, Rgb{0.2, 0.21, 0.22}, 0.09);
  rectOn(out, Face::mz, f, m - 1.05, m + 1.05, 6.2, 8.5, p.glass, 0.08);
  slabOn(out, Face::mz, f, m - w - 0.2, m + w + 0.2, 9.3, 9.6, 0.2, p.trim);
  for (const int s : {-1, 1}) block(out, m + s * 3.3 - 0.45, m + s * 3.3 + 0.45, f - 0.3, f, 9.6, 11.2, p.trim);
  for (int i = 0; i < 7; i++) {
    const double t = i / 6.0;
    const double y = 10.9 - 0.8 * (1 - (2 * t - 1) * (2 * t - 1));
    block(out, m - 2.9 + 5.8 * t - 0.42, m - 2.9 + 5.8 * t + 0.42, f - 0.22, f, y - 0.16, y + 0.16, shade(p.trim, 1.02));
  }
  slabOn(out, Face::mz, f, m - w - 0.3, m + w + 0.3, 11.3, 11.75, 0.45, p.trim);
  pedimentOn(out, Face::mz, f - 0.2, m - w - 0.3, m + w + 0.3, 11.75, 2, 0.5, p.trim);
  rectOn(out, Face::mz, f - 0.2, m - 3.6, m + 3.6, 11.8, 12.1, shade(p.stone, 0.92), 0.07);

  const double st[5][2] = {{-30, 32}, {20, 32}, {-20, -29}, {28, -18}, {-42, 2}};
  for (const auto& s : st) stack(out, s[0], s[1], E + 2, E + 6, 0.7, 1.4, shade(p.stone, 0.9), p.lead);
}
}  // namespace cm
inline void creditMunicipal(MeshBuilder& out, const Fit& fit) {  // :38
  palaces::fitted(out, fit, cm::HX, cm::HZ, cm::draw);
  // credit-municipal.ts:40 the MONT DE PIETE board
  SignSpec sp; sp.type = "flat"; sp.text = "MONT DE PI\u00c9T\u00c9"; sp.h = 0.34; sp.face = "roman"; sp.colour = Rgb{0.86, 0.84, 0.76}; sp.tracking = 0.14; sp.lit = "none"; sp.w = 3.2;
  sign(out, sp, signPoint(cm::DOOR_X * fit.hx / cm::HX, 5.1, (cm::DOOR_Z - 0.95) * fit.hz / cm::HZ, SIGN_PI));
}

}  // namespace b_ts
}  // namespace lmt31
}  // namespace geo
