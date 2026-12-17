// landmarks/paris/palaces/opera-comique.ts — the Opéra-Comique (Bernier, 1893–98): the Beaux-Arts street front on the Place Boieldieu
// (perron, rusticated ground floor with three doorways, the loggia of Corinthian columns, the attic with its caryatids and cornice),
// the blank flanks with their dormers, the stage house and the glass roof. Line-by-line; `// opera-comique.ts:N`.
#pragma once
#include <array>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "column.hpp"
#include "paris_palaces_common.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace opera_comique_ts {

// opera-comique.ts:5-14 — the stone, the gilt and the lantern glass, the design footprint, the front columns' radius
constexpr double FIXED = 0;
const char* const STONE = "#e6d8b0";
const Rgb GILT = {0.78, 0.62, 0.25};
const Rgb GLASS_LANTERN = {0.45, 0.58, 0.66};
constexpr double HX = 15.2;
constexpr double HZ = 28.5;
constexpr double COL_R = 0.45;

// opera-comique.ts:34 draw
inline void draw(MeshBuilder& out) {
  // opera-comique.ts:35-37
  const palaces::Pal p = palaces::palette(STONE, "#3f464b");
  const double eaves = 20.6;
  const Rgb dark = shade(p.dark, 1.5);
  // opera-comique.ts:39-43 the block, its flanks on the two streets: five storeys of windows, rusticated below, the mansard over
  palaces::RangeOpts ro;
  ro.eaves = eaves;
  ro.bay = 3.3;
  ro.win = 1.5;
  ro.faces = std::vector<palaces::F>{palaces::F::pz};
  ro.rustic = 0.6;
  ro.rusticTo = 7.6;
  ro.quoins = true;
  ro.cornice = 0.7;
  ro.storeys = {palaces::Storey{0, 3.6, false, 0.8}, palaces::Storey{4.6, 1.6, false, 0.3}, palaces::Storey{8.2, 3.2, false, 0.6},
                palaces::Storey{12.6, 2.6, false, 0.5}, palaces::Storey{16.4, 2.2, false, 0.5}};
  palaces::range(out, -15.2, 15.2, -25.6, 28.5, p, ro);
  palaces::mansard(out, -15.2, 15.2, -25.6, 28.5, eaves, 2.6, 1.4, p.slate, 1.6);
  // opera-comique.ts:44-60 the flanks on the two streets: mostly blank ashlar, a rusticated base with a door, one aedicule with its
  // statue near the front, and three tall windows high up, spaced wide
  for (int side = 0; side < 2; side++) {
    const palaces::F f = side == 0 ? palaces::F::mx : palaces::F::px;
    const double x = side == 0 ? -15.2 : 15.2;
    for (double y = 0.6; y < 7.4; y += 0.6) palaces::rectOn(out, f, x, -25.6, 28.5, y - 0.05, y + 0.05, p.deep, 0.035);
    palaces::slabOn(out, f, x, -25.9, 28.8, 7.4, 8.1, 0.45, p.trim);
    palaces::archOn(out, f, x, 14, 0.8, 2.4, 5.2, shade(p.dark, 1.5), 0.06);
    palaces::rectOn(out, f, x, -17.2, -13.8, 9.4, 15.2, shade(p.stone, 1.06), 0.12);
    palaces::archOn(out, f, x, -15.5, 10.0, 1.7, 3.6, shade(p.stone, 0.7), 0.16);
    palaces::statue(out, side == 0 ? x - 0.3 : x + 0.3, -15.5, 10.0, 2.6, p.trim);
    for (const double z : {-4.0, 6.0, 16.0}) {
      for (const auto& yy : std::array<std::array<double, 2>, 2>{{{9.0, 13.2}, {16.6, 18.6}}}) {
        palaces::rectOn(out, f, x, z - 0.9, z + 0.9, yy[0], yy[1], p.trim, 0.06);
        palaces::rectOn(out, f, x, z - 0.7, z + 0.7, yy[0] + 0.15, yy[1] - 0.15, p.glass, 0.1);
      }
    }
    palaces::DormOpts dm;
    dm.set = 0.9;
    dm.every = 3;
    dm.round = true;
    palaces::dormers(out, f, x, -22, 25, eaves, 4.4, p, dm);
  }
  // opera-comique.ts:61-64 the stage house toward the back, its roof over the mansard
  block(out, -11, 11, 6, 26, eaves, 24.4, shade(p.stone, 0.95));
  palaces::hipRoof(out, -11, 11, 6, 26, 24.4, 3.4, p.slate, 0.3);
  block(out, -5, 5, 12, 20, 27.4, 29.2, GLASS_LANTERN);   // the glass roof over the hall
  // opera-comique.ts:66-69 the front on the Place Boieldieu: the proud middle and the side bays
  const double fz = -27.4;
  const double RB = 25.6;   // the recessed loggia wall: the columns stand COL_D proud of it
  block(out, -10.2, 10.2, fz, -RB, 0, 8.1, p.stone);     // the base: rusticated ground floor
  block(out, -10.2, 10.2, fz, -RB, 16.2, eaves, p.stone);   // the attic, carried on the columns
  // opera-comique.ts:70 the perron
  for (int i = 0; i < 6; i++) block(out, -9.4 + i * 0.12, 9.4 - i * 0.12, fz - 2.4 + i * 0.4, fz, 0, 0.18 * (i + 1), shade(p.stone, 0.9 + (i % 2) * 0.05));
  // opera-comique.ts:72-78 the rusticated ground floor and its three doorways, the doors dark behind gilt-edged iron
  for (double y = 0.6; y < 7.4; y += 0.6) palaces::rectOn(out, palaces::F::mz, fz, -10.2, 10.2, y - 0.05, y + 0.05, p.deep, 0.035);
  for (const double x : {-5.4, 0.0, 5.4}) {
    palaces::archOn(out, palaces::F::mz, fz, x, 1.1, 3.4, 6.0, dark, 0.06);
    palaces::archOn(out, palaces::F::mz, fz, x, 1.1, 3.9, 6.3, p.trim, 0.04);
    palaces::rectOn(out, palaces::F::mz, fz, x - 1.5, x + 1.5, 0.6, 3.0, shade(p.dark, 0.7), 0.1);
    for (int k = -2; k <= 2; k++) palaces::rectOn(out, palaces::F::mz, fz, x + k * 0.62 - 0.05, x + k * 0.62 + 0.05, 0.6, 3.0, GILT, 0.14);
  }
  box(out, 0, 7.75, fz - 0.35, 10.6, 0.35, 0.35, p.trim, FIXED);   // the balcony's cornice, proud
  palaces::SideOpts bo;
  bo.sides = std::vector<palaces::F>{palaces::F::mz};
  bo.h = 0.9;
  palaces::balustrade(out, -10, 10, fz - 0.7, fz, 8.1, p, bo);
  box(out, 0, 8.14, (fz - 0.7 - RB) / 2, 10.2, 0.04, (-fz + 0.7 - RB) / 2, shade(p.stone, 0.92), FIXED);
  // opera-comique.ts:81-90 the first floor: the loggia. Three great arched openings in the recessed wall, deep dark, gilt-framed
  // windows in them, and between them four pairs of fat Corinthian columns standing on the balcony
  palaces::rectOn(out, palaces::F::mz, -RB, -10.2, 10.2, 8.1, 16.2, shade(p.stone, 0.8), 0.03);
  for (const double x : {-5.4, 0.0, 5.4}) {
    palaces::rectOn(out, palaces::F::mz, -RB, x - 2.1, x + 2.1, 8.1, 14.3, shade(p.dark, 0.6), 0.06);
    palaces::archOn(out, palaces::F::mz, -RB, x, 8.1, 4.2, 6.6, shade(p.dark, 0.6), 0.07);
    palaces::archOn(out, palaces::F::mz, -RB, x, 9.0, 3.5, 6.1, GILT, 0.1);
    palaces::archOn(out, palaces::F::mz, -RB, x, 9.4, 2.8, 5.6, p.glass, 0.13);
  }
  ColumnOpts co;
  co.order = ColumnOrder::corinthian;
  co.tier = ColumnTier::mid;
  co.tag = FIXED;
  co.trim = p.trim;
  for (const double x : {-8.1, -2.7, 2.7, 8.1}) {
    for (const double d : {-0.62, 0.62}) classicalColumn(out, x + d, fz - 0.4, 8.1, 15.2, COL_R, p.trim, co);
  }
  // opera-comique.ts:91-94 the entablature, deep and shadowing, the name band on it; the keystone masks over the arches
  box(out, 0, 15.7, (fz - 1.0 - RB) / 2, 10.8, 0.5, (-fz + 1.0 - RB) / 2, p.trim, FIXED);
  palaces::rectOn(out, palaces::F::mz, fz - 1.0, -6.5, 6.5, 15.45, 15.95, dark, 0.03);   // the name
  for (const double x : {-5.4, 0.0, 5.4}) box(out, x, 14.6, fz - 0.45, 0.4, 0.6, 0.25, p.deep, FIXED);
  // opera-comique.ts:96-104 the attic: six windows and six caryatids on their pilasters, the cornice and its acroteria
  for (int k = 0; k < 6; k++) {
    const double x = -8.75 + k * 3.5;
    palaces::rectOn(out, palaces::F::mz, fz, x - 0.6, x + 0.6, 16.9, 19.0, p.glass, 0.06);
    const double cx = x + 1.75;
    if (k < 5) {
      box(out, cx, 17.9, fz - 0.35, 0.35, 1.2, 0.25, shade(p.trim, 0.97), FIXED);
      box(out, cx, 19.35, fz - 0.35, 0.45, 0.15, 0.35, p.trim, FIXED);
    }
  }
  box(out, -10.25 + 0.3, 17.9, fz - 0.35, 0.35, 1.2, 0.25, shade(p.trim, 0.97), FIXED);
  palaces::slabOn(out, palaces::F::mz, fz, -10.8, 10.8, 19.6, eaves + 0.3, 1.1, p.trim);
  for (const double x : {-10.0, -3.4, 3.4, 10.0}) box(out, x, eaves + 1.0, fz - 0.4, 0.3, 0.5, 0.2, p.trim, FIXED);
  box(out, 0, eaves + 1.6, fz - 0.4, 1.1, 0.8, 0.18, p.trim, FIXED);   // the Republic's cartouche
  // opera-comique.ts:106-113 the side bays: a window over each door, the niches with Music and Poetry
  for (int s = -1; s <= 1; s += 2) {
    const double x = s * 12.7;
    palaces::archOn(out, palaces::F::mz, -25.6, x, 1.0, 2.0, 4.6, dark, 0.06);
    palaces::archOn(out, palaces::F::mz, -25.6, x, 8.8, 1.9, 4.6, shade(p.stone, 0.72), 0.06);
    palaces::statue(out, x, -26.0, 8.9, 3.2, p.trim);
    palaces::rectOn(out, palaces::F::mz, -25.6, x - 0.7, x + 0.7, 16.9, 19.0, p.glass, 0.06);
  }
}

}  // namespace opera_comique_ts

// opera-comique.ts:31 operaComique
inline void operaComique(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, opera_comique_ts::HX, opera_comique_ts::HZ, [](MeshBuilder& q) { opera_comique_ts::draw(q); });
}

}  // namespace geo
