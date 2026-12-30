// landmarks/paris/palaces/observatoire.ts — the Observatoire de Paris (Perrault, 1667–72): the range between the octagonal south
// towers, the north block and the square tower on the avenue, the Arago dome on the east tower, the lower wings with their round
// towers and little domes. Line-by-line; `// observatoire.ts:N`.
#pragma once
#include <array>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace observatoire_ts {

// observatoire.ts:5-6 — the design footprint
constexpr double FIXED = 0;
constexpr double HX = 47.7;
constexpr double HZ = 23.1;

// observatoire.ts:28 — an octagonal tower, faces square to the axes: walls with three storeys of windows, cornice, balustraded top
inline void octagon(MeshBuilder& out, double cx, double cz, double half, double top, const palaces::Pal& p) {
  // observatoire.ts:82-83
  const double R = half / jsCos(M_PI / 8);
  Ring ring;
  for (int k = 0; k < 8; k++) {
    const double a = ((double)k / 8) * M_PI * 2 + M_PI / 8;
    ring.push_back(P2{cx + jsCos(a) * R, cz + jsSin(a) * R});
  }
  // observatoire.ts:84
  palaces::slab(out, ring, 0, top, p.stone, p.stone);
  // observatoire.ts:85-95
  for (int i = 0; i < 8; i++) {
    const EdgeAt e = edgeAt(ring, i);
    auto P = [&e](double u, double y, double dd) -> V3 { return {e.a.x + e.tx * u + e.nx * dd, y, e.a.z + e.tz * u + e.nz * dd}; };
    // (the ring runs anticlockwise, so the edge normal points out)
    auto q = [&](double u0, double u1, double y0, double y1, double dd, const Rgb& c) -> void {
      out.quad({P(u0, y0, dd), P(u1, y0, dd), P(u1, y1, dd), P(u0, y1, dd)}, V3{e.nx, 0, e.nz}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, FIXED);
    };
    const double m = e.L / 2;
    for (const auto& yh : std::array<std::array<double, 2>, 3>{{{1.0, 3.4}, {8.0, 4.0}, {15.4, 3.6}}}) {
      const double y = yh[0];
      const double h = yh[1];
      q(m - 1.0, m + 1.0, y - 0.2, y + h + 0.2, 0.05, p.trim);
      q(m - 0.75, m + 0.75, y, y + h, 0.09, p.glass);
    }
    q(-0.1, e.L + 0.1, top - 0.7, top, 0.4, p.trim);
  }
  // observatoire.ts:96-104 the top: leads and a balustrade round the eight edges, as short straight runs
  for (int i = 0; i < 8; i++) {
    const EdgeAt e = edgeAt(ring, i);
    const double x0 = jsMin(e.a.x, e.b.x);
    const double x1 = jsMax(e.a.x, e.b.x);
    const double z0 = jsMin(e.a.z, e.b.z);
    const double z1 = jsMax(e.a.z, e.b.z);
    if (x1 - x0 > z1 - z0 + 1) block(out, x0, x1, (z0 + z1) / 2 - 0.2, (z0 + z1) / 2 + 0.2, top, top + 1.0, p.trim);
    else if (z1 - z0 > x1 - x0 + 1) block(out, (x0 + x1) / 2 - 0.2, (x0 + x1) / 2 + 0.2, z0, z1, top, top + 1.0, p.trim);
    else block(out, (x0 + x1) / 2 - 0.9, (x0 + x1) / 2 + 0.9, (z0 + z1) / 2 - 0.9, (z0 + z1) / 2 + 0.9, top, top + 1.0, p.trim);
  }
}

// observatoire.ts:21 draw
inline void draw(MeshBuilder& out) {
  // observatoire.ts:22
  const palaces::Pal p = palaces::palette("#ddd3bd", "#4f565b");
  // observatoire.ts:23-24
  const double top = 22;
  const std::vector<palaces::Storey> st = {palaces::Storey{0, 3.4, false, 1.0}, palaces::Storey{7.2, 4.0, false, 0.8}, palaces::Storey{14.6, 3.6, false, 0.8}};
  // observatoire.ts:25-29 Perrault's block: the range between the towers, the north block, the square tower on the avenue
  palaces::RangeOpts r1;
  r1.eaves = top;
  r1.bay = 4.2;
  r1.win = 1.6;
  r1.faces = std::vector<palaces::F>{palaces::F::mz};
  r1.storeys = st;
  r1.cornice = 0.5;
  palaces::range(out, -12.2, 12.6, -11.7, -1.9, p, r1);
  palaces::RangeOpts r2;
  r2.eaves = top;
  r2.bay = 4.2;
  r2.win = 1.6;
  r2.faces = std::vector<palaces::F>{palaces::F::pz, palaces::F::mx, palaces::F::px};
  r2.storeys = st;
  r2.cornice = 0.5;
  palaces::range(out, -15, 15.8, -1.9, 14.9, p, r2);
  palaces::RangeOpts r3;
  r3.eaves = top + 1.2;
  r3.bay = 4.0;
  r3.win = 1.7;
  r3.faces = std::vector<palaces::F>{palaces::F::pz, palaces::F::mx, palaces::F::px};
  r3.storeys = st;
  r3.cornice = 0.5;
  r3.quoins = true;
  palaces::range(out, -5.9, 6.5, 14.9, 23.1, p, r3);
  // observatoire.ts:30-33 the balustrades
  palaces::SideOpts bx;
  bx.sides = std::vector<palaces::F>{palaces::F::mx, palaces::F::px};
  bx.h = 1.0;
  palaces::balustrade(out, -15, 15.8, -1.9, 14.9, top, p, bx);
  palaces::SideOpts bh;
  bh.h = 1.0;
  palaces::balustrade(out, -5.9, 6.5, 14.9, 23.1, top + 1.2, p, bh);
  palaces::SideOpts bz;
  bz.sides = std::vector<palaces::F>{palaces::F::pz};
  bz.h = 1.0;
  palaces::balustrade(out, -15, -5.9, -1.9, 14.9, top, p, bz);
  palaces::balustrade(out, 6.5, 15.8, -1.9, 14.9, top, p, bz);
  // observatoire.ts:34 the two bas-reliefs of the south front, globes and instruments, over the middle windows
  for (const double x : {-6.0, 6.4}) palaces::rectOn(out, palaces::F::mz, -11.7, x - 1.6, x + 1.6, 12.4, 14.0, shade(p.stone, 0.88), 0.1);
  // observatoire.ts:36-38 the octagonal towers at the south corners, the terrace over all, the Arago dome on the east one
  octagon(out, -18.3, -8.2, 6.4, top, p);
  octagon(out, 18.8, -8.3, 6.4, top, p);
  const double dx = 18.8;
  const double dz = -8.3;
  prism(out, dx, dz, top, top + 1.8, 6.0, 20, shade(p.stone, 0.92), FIXED);
  const Rgb metal = {0.56, 0.6, 0.6};
  dome(out, dx, dz, top + 1.8, 6.0, 6.2, metal, 20);
  // observatoire.ts:41-50 the shutter slit, a dark band over the crown, turned to the south
  for (int k = 0; k < 6; k++) {
    const double a0 = ((double)k / 6) * (M_PI / 2);
    const double a1 = ((double)(k + 1) / 6) * (M_PI / 2);
    const double y0 = top + 1.8 + jsSin(a0) * 6.2;
    const double y1 = top + 1.8 + jsSin(a1) * 6.2;
    const double r0 = jsCos(a0) * 6.06;
    const double r1v = jsCos(a1) * 6.06;
    out.quad({V3{dx - 0.6, y0, dz - r0}, V3{dx + 0.6, y0, dz - r0}, V3{dx + 0.6, y1, dz - r1v}, V3{dx - 0.6, y1, dz - r1v}}, V3{0, 0.6, -0.8},
              {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, p.dark, FIXED);
  }
  // observatoire.ts:52-64 the wings, lower, each ending in a round tower under its little dome
  const std::vector<palaces::Storey> ws = {palaces::Storey{0, 3.0, false, 0.9}, palaces::Storey{5.6, 3.2, false, 0.8}};
  palaces::RangeOpts rw;
  rw.eaves = 11.4;
  rw.bay = 3.6;
  rw.win = 1.5;
  rw.storeys = ws;
  rw.cornice = 0.45;
  palaces::range(out, -43.4, -25.4, -22.3, -3.4, p, rw);
  palaces::hipRoof(out, -43.4, -25.4, -22.3, -3.4, 11.4, 2.6, p.slate, 0.3);
  palaces::range(out, 26.2, 44, -23, -3.7, p, rw);
  palaces::hipRoof(out, 26.2, 44, -23, -3.7, 11.4, 2.6, p.slate, 0.3);
  for (const auto& t : std::array<std::array<double, 3>, 2>{{{-44, -8.0, 3.9}, {44, -9.2, 3.7}}}) {
    const double x = t[0];
    const double z = t[1];
    const double r = t[2];
    prism(out, x, z, 0, 12.6, r, 16, p.stone, FIXED);
    for (int k = 0; k < 4; k++) {
      const double a = ((double)k / 4) * M_PI * 2 + M_PI / 4;
      block(out, x + jsSin(a) * r - 0.5, x + jsSin(a) * r + 0.5, z + jsCos(a) * r - 0.5, z + jsCos(a) * r + 0.5, 6.4, 9.4, p.glass);
    }
    prism(out, x, z, 12.4, 12.9, r + 0.3, 16, p.trim, FIXED);
    dome(out, x, z, 12.9, r - 0.2, r * 0.95, metal, 16);
  }
}

}  // namespace observatoire_ts

// observatoire.ts:15 observatoire
inline void observatoire(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, observatoire_ts::HX, observatoire_ts::HZ, [](MeshBuilder& q) { observatoire_ts::draw(q); });
}

}  // namespace geo
