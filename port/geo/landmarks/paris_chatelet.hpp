// landmarks/paris/palaces/chatelet.ts — Gabriel Davioud's twin theatres on the Place du Chatelet: the Theatre du Chatelet
// (chateletTheatre) and the Theatre de la Ville (theatreDeLaVille). Line-by-line; `// chatelet.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace chatelet_ts {

// chatelet.ts:7
constexpr double FIXED = 0;

// chatelet.ts:118 — a Storey literal ({ y, h, sill })
inline palaces::Storey storey(double y, double h, double sill) {
  palaces::Storey s;
  s.y = y;
  s.h = h;
  s.sill = sill;
  return s;
}

// chatelet.ts:118 — a SideOpts literal ({ sides, h })
inline palaces::SideOpts sideOpts(std::vector<palaces::F> sides, double h) {
  palaces::SideOpts o;
  o.sides = std::move(sides);
  o.h = h;
  return o;
}

// chatelet.ts:50 — Plan type
struct Plan {
  double x0, x1, z0, z1;
  std::array<double, 4> hall;
  std::array<double, 2> lantern;
};

// chatelet.ts:52 — the theatre's shape: block, front pavilion, drum, roofs, lantern
inline void theatre(MeshBuilder& out, const palaces::Pal& p, const Plan& o) {
  // chatelet.ts:53
  const double x0 = o.x0, x1 = o.x1, z0 = o.z0, z1 = o.z1;
  // chatelet.ts:54
  const double eaves = 15.2;
  // chatelet.ts:55
  const Rgb dark = shade(p.dark, 1.5);
  // chatelet.ts:56-60 the block: arcaded at street level all round, two storeys over, the cornice and the hipped slate roof
  palaces::RangeOpts ro;
  ro.eaves = eaves;
  ro.bay = 3.8;
  ro.win = 1.6;
  ro.faces = std::vector<palaces::F>{palaces::F::pz, palaces::F::mx, palaces::F::px};
  ro.quoins = true;
  ro.cornice = 0.7;
  ro.storeys = {storey(7.0, 2.9, 0.6), storey(11.0, 2.2, 0.4)};
  palaces::range(out, x0, x1, z0, z1, p, ro);
  // chatelet.ts:61-66
  for (int side = 0; side < 2; side++) {
    const palaces::F f = side == 0 ? palaces::F::mx : palaces::F::px;
    const double x = side == 0 ? x0 : x1;
    const double n = std::floor((z1 - z0 - 6) / 3.8 + 0.5);
    const double step = (z1 - z0 - 6) / n;
    for (int k = 0; k < (int)n; k++) palaces::archOn(out, f, x, z0 + 3 + step * ((double)k + 0.5), 0, 2.4, 5.0, dark, 0.07);
    palaces::slabOn(out, f, x, z0, z1, 6.3, 6.9, 0.3, p.trim);
  }
  // chatelet.ts:67
  palaces::hipRoof(out, x0, x1, z0, z1, eaves, 3.2, p.slate, 0.4);
  // chatelet.ts:68 the front on the place, a pavilion standing a little proud and taller: arcade, terrace, loggia, attic
  // chatelet.ts:69
  const double fz = z0 - 0.8;
  // chatelet.ts:70
  const double fx0 = x0 + 4;
  // chatelet.ts:71
  const double fx1 = x1 - 4;
  // chatelet.ts:72
  const double fm = (fx0 + fx1) / 2;
  // chatelet.ts:73
  const double fw = fx1 - fx0;
  // chatelet.ts:74
  block(out, fx0, fx1, fz, z0 + 4, 0, 18.4, p.stone);
  // chatelet.ts:75 the porch: five round arches, open, the vaults dark behind
  // chatelet.ts:76
  const double bay = fw / 5;
  // chatelet.ts:77
  for (int k = 0; k < 5; k++) {
    // chatelet.ts:78
    const double x = fx0 + bay * ((double)k + 0.5);
    // chatelet.ts:79
    palaces::archOn(out, palaces::F::mz, fz, x, 0, bay * 0.62, 6.0, dark, 0.06);
    // chatelet.ts:80
    palaces::rectOn(out, palaces::F::mz, fz, x - bay * 0.5 + 0.2, x - bay * 0.31, 0, 6.2, p.deep, 0.03);
  }
  // chatelet.ts:82
  for (double y = 0.6; y < 6.4; y += 0.6) palaces::rectOn(out, palaces::F::mz, fz, fx0, fx1, y - 0.05, y + 0.05, p.deep, 0.035);
  // chatelet.ts:83 the terrace over the porch, its balustrade
  // chatelet.ts:84
  block(out, fx0 - 0.3, fx1 + 0.3, fz - 1.6, fz, 6.6, 7.2, p.trim);
  // chatelet.ts:85
  palaces::balustrade(out, fx0, fx1, fz - 1.6, fz, 7.2, p, sideOpts({palaces::F::mz}, 1.0));
  // chatelet.ts:86 the loggia: five tall round-headed windows between paired pilasters
  // chatelet.ts:87
  for (int k = 0; k < 5; k++) {
    // chatelet.ts:88
    const double x = fx0 + bay * ((double)k + 0.5);
    // chatelet.ts:89
    palaces::archOn(out, palaces::F::mz, fz, x, 7.6, bay * 0.5, 6.2, p.glass, 0.06);
    // chatelet.ts:90
    palaces::rectOn(out, palaces::F::mz, fz, x - bay * 0.5 + 0.25, x - bay * 0.5 + 0.75, 7.4, 14.2, p.trim, 0.12);
  }
  // chatelet.ts:92
  palaces::rectOn(out, palaces::F::mz, fz, fx1 - 0.75, fx1 - 0.25, 7.4, 14.2, p.trim, 0.12);
  // chatelet.ts:93 the entablature
  palaces::slabOn(out, palaces::F::mz, fz, fx0 - 0.4, fx1 + 0.4, 14.3, 15.1, 0.6, p.trim);
  // chatelet.ts:94 the attic: the panel with the allegories, statues over its piers, the pavilion's roof
  // chatelet.ts:95
  palaces::rectOn(out, palaces::F::mz, fz, fm - 5, fm + 5, 15.8, 17.6, p.deep, 0.06);
  // chatelet.ts:96
  palaces::slabOn(out, palaces::F::mz, fz, fx0 - 0.5, fx1 + 0.5, 18.0, 18.6, 0.7, p.trim);
  // chatelet.ts:97
  for (const double x : {fx0 + 1, fx0 + bay * 2, fx1 - bay * 2, fx1 - 1}) palaces::statue(out, x, fz - 0.4, 18.6, 2.6, p.trim);
  // chatelet.ts:98
  palaces::PavOpts po;
  po.top = 2.4;
  po.crest = false;
  palaces::pavilionRoof(out, fx0, fx1, fz, z0 + 4, 18.6, 3.0, p, po);
  // chatelet.ts:99 the auditorium: its drum of wall rising out of the block, the round-hipped slate roof, the lantern
  // chatelet.ts:100
  const double hx0 = o.hall[0], hx1 = o.hall[1], hz0 = o.hall[2], hz1 = o.hall[3];
  // chatelet.ts:101
  block(out, hx0, hx1, hz0, hz1, eaves, 20.8, shade(p.stone, 0.96));
  // chatelet.ts:102
  for (int side = 0; side < 2; side++) {
    const palaces::F f = side == 0 ? palaces::F::mx : palaces::F::px;
    const double x = side == 0 ? hx0 : hx1;
    for (double z = hz0 + 3; z < hz1 - 2; z += 4.2) palaces::archOn(out, f, x, z, 16.4, 1.4, 3.0, p.glass, 0.05);
  }
  // chatelet.ts:105
  block(out, hx0 - 0.4, hx1 + 0.4, hz0 - 0.4, hz1 + 0.4, 20.6, 21.2, p.trim);
  // chatelet.ts:106 round-hipped: a hipped roof whose slopes curve, drawn as two stacked hips, the steep lower one first
  // chatelet.ts:107
  palaces::hipRoof(out, hx0, hx1, hz0, hz1, 21.2, 2.4, p.slate, 0.2);
  // chatelet.ts:108
  const double ins = 3.4;
  // chatelet.ts:109
  palaces::hipRoof(out, hx0 + ins, hx1 - ins, hz0 + ins, hz1 - ins, 23.4, 1.6, shade(p.slate, 0.94), 0);
  // chatelet.ts:110
  const double lx = o.lantern[0], lz = o.lantern[1];
  // chatelet.ts:111
  prism(out, lx, lz, 24.8, 27.6, 2.3, 8, p.stone, FIXED);
  // chatelet.ts:112
  for (int k = 0; k < 8; k++) {
    // chatelet.ts:113
    const double a = ((double)k / 8) * M_PI * 2 + M_PI / 8;
    // chatelet.ts:114
    block(out, lx + jsSin(a) * 2.25 - 0.3, lx + jsSin(a) * 2.25 + 0.3, lz + jsCos(a) * 2.25 - 0.3, lz + jsCos(a) * 2.25 + 0.3, 25.3, 27.2, p.glass);
  }
  // chatelet.ts:116
  dome(out, lx, lz, 27.6, 2.5, 1.6, p.lead, 8);
  // chatelet.ts:117
  prism(out, lx, lz, 29.1, 30.2, 0.12, 6, p.gold, FIXED, 0.03);
}

}  // namespace chatelet_ts

// chatelet.ts:27 — Theatre du Chatelet: way 53574718's box turned to its axes (local -z faces bearing 112.5, the place)
inline void chateletTheatre(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, 23.1, 45.75, [](MeshBuilder& q) {
    // chatelet.ts:29
    const palaces::Pal p = palaces::palette("#e3d9c3", "#4d5459");
    // chatelet.ts:30
    chatelet_ts::Plan plan{-21.2, 19.5, -42.5, 45.5, {-15.1, 11.4, -29.4, 26.5}, {-2.05, -1.15}};
    chatelet_ts::theatre(q, p, plan);
    // chatelet.ts:31 the low corner block on the avenue side of the front (way 248804634), a terrace over it
    palaces::range(q, 11.5, 23.1, -45.8, -25.3, p, [] {
      palaces::RangeOpts ro;
      ro.eaves = 5.2;
      ro.bay = 3.2;
      ro.win = 1.6;
      ro.faces = std::vector<palaces::F>{palaces::F::mz, palaces::F::px};
      ro.courses = false;
      ro.storeys = {chatelet_ts::storey(0, 3.2, 0.4)};
      return ro;
    }());
    palaces::balustrade(q, 11.5, 23.1, -45.8, -25.3, 5.2, p, chatelet_ts::sideOpts({palaces::F::mz, palaces::F::px}, 0.9));
  });
}

// chatelet.ts:38 — Theatre de la Ville: way 53582122's box turned to its axes (local -z faces bearing 292.5, the place)
inline void theatreDeLaVille(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, 23.0, 24.1, [](MeshBuilder& q) {
    // chatelet.ts:40
    const palaces::Pal p = palaces::palette("#e3d9c3", "#4d5459");
    // chatelet.ts:41
    chatelet_ts::Plan plan{-20.3, 21.6, -21.0, 24.1, {-12.3, 13.0, -13.8, 24.0}, {1.3, 3.2}};
    chatelet_ts::theatre(q, p, plan);
    // chatelet.ts:42 the low corner blocks either side of the front (ways 248804662/663)
    const std::array<std::array<double, 4>, 2> corners = {{{13.3, 23.0, -22.6, -9.1}, {-23.0, -12.2, -24.1, -12.9}}};
    for (const auto& c : corners) {
      const double x0 = c[0], x1 = c[1], z0 = c[2], z1 = c[3];
      const palaces::F side = x0 > 0 ? palaces::F::px : palaces::F::mx;
      palaces::RangeOpts ro;
      ro.eaves = 5.2;
      ro.bay = 3.2;
      ro.win = 1.6;
      ro.faces = std::vector<palaces::F>{palaces::F::mz, side};
      ro.courses = false;
      ro.storeys = {chatelet_ts::storey(0, 3.2, 0.4)};
      palaces::range(q, x0, x1, z0, z1, p, ro);
      palaces::balustrade(q, x0, x1, z0, z1, 5.2, p, chatelet_ts::sideOpts({palaces::F::mz, side}, 0.9));
    }
  });
}

}  // namespace geo
