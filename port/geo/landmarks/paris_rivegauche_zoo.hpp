// landmarks/paris/rivegauche/zoo.ts — fauverie, singerie, reptiles, vivarium, menagerieHouse. Line-by-line; `// zoo.ts:N`.
// File-local names in geo::zoo_ts. The TS `sign(...)` call (FAUVERIE lettering) is real (signage.hpp).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "signage.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"
#include "paris_rivegauche_common.hpp"

namespace geo {
namespace zoo_ts {
using namespace geo::palaces;
using namespace geo::rivegauche_ts;
inline constexpr double FIXED_ = 0;
// zoo.ts:11
inline const Rgb CONCRETE = hex("#bdb6a3");
inline const Rgb SLATE = hex("#555b60");
inline const Rgb GLASS = hex("#232b30");

// zoo.ts:19
inline constexpr double FAUVERIE_HX = 20.2;
inline constexpr double FAUVERIE_HZ = 24.6;
inline const Ring& RANGE() { static const Ring r = pts({18.7, 14.3, 18.4, 8.3, 7.4, 8.8, -6.5, 9.4, -17.7, 9.8, -17.5, 15.8, -14.5, 15.7, -13.6, 20.4, -12.8, 21.1, -11.8, 21.5, -9.1, 21.5, -9.0, 24.6, 11.0, 23.5, 10.9, 20.6, 12.8, 20.5, 13.8, 20.2, 14.6, 19.7, 15.2, 19.0, 15.9, 17.7, 15.7, 14.4}); return r; }

// zoo.ts:35
inline void drawFauverie(MeshBuilder& out) {
  const Rgb brick = hex("#4f3b34");
  const Rgb stone = hex("#c8bfa8");
  const Rgb iron = hex("#2a2e2f");
  const P2 CENTRE = {0, 2};
  const double A0 = M_PI * 1.02;
  const double A1 = M_PI * 1.98;
  const int SEGS = 16;
  // zoo.ts:42 — the rings: outer radius, the height of its eave
  const double RINGS[4][2] = {{21.5, 5.6}, {17.2, 7.5}, {12.2, 9.3}, {7.4, 11}};
  auto line = [&](double r) -> Ring { return arc(CENTRE.x, CENTRE.z, r, A0, A1, SEGS); };
  block(out, -21.5, 21.5, 2, 9, 0, 5.2, shade(iron, 1.2));
  stripWall(out, line(16.8), 0, 5.6, CENTRE, hex("#544f47"));
  const Ring cageFloor = line(21.5);
  stripSlope(out, cageFloor, 0.08, line(16.8), 0.08, V3{0, -2, 2}, hex("#8f8676"));
  for (int k = 0; k < 4; k++) {
    const double r = RINGS[k][0], y = RINGS[k][1];
    const bool hasNext = k + 1 < 4;
    const double rr = hasNext ? RINGS[k + 1][0] : 0.1;
    const double yy = hasNext ? y + 0.8 : y + 1.2;
    // zoo.ts:55 — the lid of this ring, and the riser up to the next
    stripSlope(out, line(r), y, line(rr), yy, V3{CENTRE.x, y - 3, CENTRE.z}, k % 2 ? hex("#7d7a70") : hex("#8a867a"));
    if (hasNext) stripWall(out, line(rr), yy, RINGS[k + 1][1], CENTRE, hex("#6d6a61"));
    stripWall(out, line(r), y - 0.3, y, CENTRE, shade(stone, 0.8));
  }
  // zoo.ts:61 — the bars
  const Ring outer = line(21.3);
  for (size_t i = 0; i < outer.size(); i++) {
    prism(out, outer[i].x, outer[i].z, 0, 5.4, 0.13, 4, iron, FIXED_);
    if (i == outer.size() - 1) break;
    const P2 a = outer[i], b = outer[i + 1];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double n = jsRound(L / 0.9);
    const double dx = (b.x - a.x) / L, dz = (b.z - a.z) / L;
    for (int j = 1; j < n; j++) {
      const double u = (L * j) / n;
      const double px = a.x + dx * u, pz = a.z + dz * u;
      out.quad({{V3{px - dx * 0.025, 0.6, pz - dz * 0.025}, V3{px + dx * 0.025, 0.6, pz + dz * 0.025}, V3{px + dx * 0.025, 5.4, pz + dz * 0.025}, V3{px - dx * 0.025, 5.4, pz - dz * 0.025}}},
               V3{dz, 0, -dx}, UVQ, iron, FIXED_);
    }
  }
  stripWall(out, outer, 0, 0.6, CENTRE, stone);
  for (double y : {2.6, 5.2}) stripWall(out, outer, y, y + 0.08, CENTRE, iron);
  // zoo.ts:80 — the rockwork behind the bars
  const double rocks[6][4] = {{-11, -9, 2.6, 1.4}, {-5, -12, 3.4, 1.7}, {3, -12, 2.8, 1.5}, {9, -10, 3.6, 1.8}, {14, -5, 2.4, 1.2}, {-15, -4, 2.2, 1.3}};
  for (const auto& rk : rocks) {
    const double x = rk[0], z = rk[1], r = rk[2], h = rk[3];
    prism(out, x, z, 0, h, r, 6, hex("#8d8576"), FIXED_, r * 0.7);
    prism(out, x + 0.5, z + 0.4, h, h + 0.9, r * 0.6, 5, hex("#9a9281"), FIXED_, r * 0.3);
  }
  // zoo.ts:85 — the range to the north
  const Ring range = wound({RANGE()})[0];
  hull(out, {range}, 0, 11.6, brick, hex("#6d6a61"));
  ribbons(out, {range}, {{4.9, 5.25}, {10.8, 11.6}}, stone, 0.1, 0.1, 2);
  for (size_t i = 0; i < range.size(); i++) {
    const Wall w = wallOn(out, range[i], range[(i + 1) % range.size()]);
    if (w.L < 5) continue;
    const double n = jsRound(w.L / 3.4);
    for (int j = 0; j < n; j++) {
      const double u = (w.L * (j + 0.5)) / n;
      w.rect(u - 0.7, u + 0.7, 6.4, 9.7, shade(stone, 0.9), 0.06);
      w.rect(u - 0.56, u - 0.04, 6.55, 9.55, GLASS, 0.08);
      w.rect(u + 0.04, u + 0.56, 6.55, 9.55, GLASS, 0.08);
      if (j % 2 == 0) w.rect(u - 1.1, u + 1.1, 3.4, 4.5, stone, 0.08);
      else w.rect(u - 0.8, u + 0.8, 0.5, 3.2, GLASS, 0.08);
    }
  }
  block(out, -9, 11, 23.5, 24.9, 9.2, 11.2, stone);
  {  // zoo.ts:103
    SignSpec ss; ss.type = "flat"; ss.text = "FAUVERIE"; ss.h = 0.8; ss.face = "engraved"; ss.tracking = 0.2; ss.colour = hex("#4a4338"); ss.lit = "none";
    sign(out, ss, signPoint(1, 10.2, 24.95, 0));
  }
}

// zoo.ts:117
inline constexpr double SINGERIE_HX = 14.4;
inline constexpr double SINGERIE_HZ = 14.5;
inline const Ring& SINGERIE() { static const Ring r = pts({14.4, -2.3, 13.9, -0.2, 13.3, 0.8, 11.7, 2.5, 10.4, 3.2, 11.7, 6.0, 13.0, 8.8, 6.7, 11.6, 0.3, 14.5, -1.1, 11.5, -2.4, 9.3, -3.7, 9.8, -6.3, 10.0, -10.5, 7.7, -14.4, -0.9, -14.4, -2.9, -12.1, -7.2, 4.0, -14.4, 6.1, -14.5, 8.3, -14.0, 9.3, -13.4, 10.8, -12.1, 11.4, -11.3, 14.2, -4.9, 14.4, -3.6}); return r; }

// zoo.ts:128
inline void drawSingerie(MeshBuilder& q) {
  const Ring r = wound({SINGERIE()})[0];
  const Rgb wall = hex("#d9cfb6");
  hull(q, {r}, 0, 9.6, wall, hex("#8e8a7d"));
  ribbons(q, {r}, {{0, 0.7}, {8.7, 9.6}}, CONCRETE, 0.08, 0.1, 2);
  for (size_t i = 0; i < r.size(); i++) {
    const Wall w = wallOn(q, r[i], r[(i + 1) % r.size()]);
    if (w.L < 3.5) continue;
    const double n = jsMax(1, jsRound(w.L / 3.8));
    for (int j = 0; j < n; j++) {
      const double u = (w.L * (j + 0.5)) / n;
      w.rect(u - 1.2, u + 1.2, 1.2, 7.8, GLASS, 0.06);
      for (int k = 1; k < 4; k++) w.rect(u - 1.2, u + 1.2, 1.2 + k * 1.65 - 0.04, 1.2 + k * 1.65 + 0.04, hex("#6c6f6c"), 0.09);
      w.rect(u - 0.04, u + 0.04, 1.2, 7.8, hex("#6c6f6c"), 0.09);
    }
  }
  const P2 m = centroid(r);
  block(q, m.x - 5.5, m.x + 5.5, m.z - 2.2, m.z + 2.2, 9.6, 10.6, hex("#8d989c"));
  block(q, m.x - 5.7, m.x + 5.7, m.z - 2.4, m.z + 2.4, 10.6, 10.8, CONCRETE);
}

// zoo.ts:155
inline constexpr double REPTILES_HX = 21.85;
inline constexpr double REPTILES_HZ = 18.9;
inline const Ring& REPTILES() { static const Ring r = pts({21.8, 7.0, 16.1, 2.7, 16.8, -1.0, 15.3, -4.4, -1.0, -16.1, -1.8, -16.4, -4.3, -16.7, -7.5, -14.9, -9.6, -16.5, -12.7, -18.9, -21.8, -7.3, 13.2, 18.9}); return r; }
inline const Ring& REPTILES_UP() { static const Ring r = pts({11.5, 11.8, 6.2, 3.4, -13.6, -11.4, -21.8, -7.3, 13.2, 18.9, 19, 11}); return r; }

// zoo.ts:168
inline void drawReptiles(MeshBuilder& q) {
  const Rgb stone = hex("#e2d9c4");
  const Rgb trim = shade(stone, 1.04);
  const Ring r = wound({REPTILES()})[0];
  const double EAVE = 6.2;
  hull(q, {r}, 0, EAVE, stone, hex("#8f8a7d"));
  for (size_t i = 0; i < r.size(); i++) {
    const Wall w = wallOn(q, r[i], r[(i + 1) % r.size()]);
    if (w.L < 3) continue;
    const double n = jsMax(1, jsRound(w.L / 3.4));
    for (int j = 0; j < n; j++) {
      const double u = (w.L * (j + 0.5)) / n;
      const double half = (w.L / n) / 2 - 0.42;
      w.rect(u - half, u + half, 0.8, 5.1, GLASS, 0.06);
      for (double k : {-0.33, 0.33}) w.rect(u + half * k - 0.04, u + half * k + 0.04, 0.8, 5.1, hex("#4b5350"), 0.08);
      w.rect(u - half, u + half, 3.5, 3.58, hex("#4b5350"), 0.08);
      w.slab(u + w.L / n / 2 - 0.3, u + w.L / n / 2 + 0.3, 0, EAVE - 0.5, 0.24, trim, 0);
    }
  }
  slab(q, offsetRing(r, 0.45), EAVE - 0.5, EAVE, trim, shade(stone, 0.7));
  // zoo.ts:190 — the balustrade
  const Ring rail = offsetRing(r, 0.2);
  for (size_t i = 0; i < rail.size(); i++) {
    const P2 a = rail[i], b = rail[(i + 1) % rail.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 2) continue;
    const Wall w = wallOn(q, a, b);
    w.slab(0, L, EAVE + 0.75, EAVE + 0.95, 0.12, trim, 0.12);
    const double n = jsRound(L / 0.6);
    for (int j = 0; j <= n; j += 1) w.rect((L * j) / n - 0.05, (L * j) / n + 0.05, EAVE, EAVE + 0.75, shade(stone, 0.86), 0.02);
    for (int j = 0; j <= jsRound(L / 7); j++) {
      const double u = (L * j) / jsMax(1, jsRound(L / 7));
      w.slab(jsMax(0, u - 0.3), jsMin(L, u + 0.3), EAVE, EAVE + 1.25, 0.2, trim, 0.2);
    }
  }
  // zoo.ts:204 — the plain range above and behind
  const Ring up = wound({REPTILES_UP()})[0];
  const double TOP = 11.6;
  hull(q, {up}, 0, TOP, stone, hex("#6c7277"));
  for (size_t i = 0; i < up.size(); i++) {
    const Wall w = wallOn(q, up[i], up[(i + 1) % up.size()]);
    if (w.L < 5) continue;
    const double n = jsRound(w.L / 3.2);
    for (int j = 0; j < n; j++) {
      const double u = (w.L * (j + 0.5)) / n;
      w.rect(u - 0.72, u + 0.72, 8, 10.4, trim, 0.05);
      w.rect(u - 0.58, u + 0.58, 8.1, 10.3, GLASS, 0.07);
    }
  }
  hipFan(q, up, TOP, 1.6, SLATE, 0.55);
}

// zoo.ts:219
inline constexpr double VIVARIUM_HX = 13.8;
inline constexpr double VIVARIUM_HZ = 13.3;
inline const Ring& VIVARIUM() { static const Ring r = pts({13.8, 7.9, 12.4, 6.5, 13.7, 5.1, 11.4, 3.0, 8.9, 0.8, 8.3, 1.4, -2.1, -8.6, -1.5, -9.4, -5.3, -13.0, -7.5, -10.6, -10.4, -13.3, -13.8, -9.9, -10.8, -7.0, -13.0, -4.7, -9.2, -1.1, -8.5, -1.8, 5.9, 13.3, 7.2, 12.0, 8.6, 13.3}); return r; }

// zoo.ts:230
inline void drawVivarium(MeshBuilder& q) {
  const Ring r = wound({VIVARIUM()})[0];
  const Rgb wall = hex("#d3c9af");
  hull(q, {r}, 0, 6.4, wall, hex("#807c71"));
  ribbons(q, {r}, {{3.6, 5.3}}, GLASS, 0.06, 0.25, 2.5);
  ribbons(q, {r}, {{5.5, 6.4}, {0, 0.5}}, CONCRETE, 0.1, 0, 1);
  // zoo.ts:235 — the roof light along the spine
  const P2 A = {-7.5, -8}, B = {6.5, 7};
  const double L = jsHypot({B.x - A.x, B.z - A.z});
  const double nx = -(B.z - A.z) / L * 1.6, nz = (B.x - A.x) / L * 1.6;
  const Ring light = {{A.x - nx, A.z - nz}, {B.x - nx, B.z - nz}, {B.x + nx, B.z + nz}, {A.x + nx, A.z + nz}};
  hull(q, {light}, 6.4, 7.5, hex("#8d989c"), hex("#a3adb1"));
}

// zoo.ts:245
inline Rgb colourOf(double a) {
  const Rgb cs[4] = {hex("#c9b48c"), hex("#b8987a"), hex("#a58a6a"), hex("#cdbf9e")};
  return cs[(long long)(std::fabs(jsRound(a))) % 4];
}
}  // namespace zoo_ts

// zoo.ts:30
inline void fauverie(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, zoo_ts::FAUVERIE_HX, zoo_ts::FAUVERIE_HZ, [](MeshBuilder& q) { zoo_ts::drawFauverie(q); }); }
// zoo.ts:117
inline void singerie(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, zoo_ts::SINGERIE_HX, zoo_ts::SINGERIE_HZ, [](MeshBuilder& q) { zoo_ts::drawSingerie(q); }); }
// zoo.ts:155
inline void reptiles(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, zoo_ts::REPTILES_HX, zoo_ts::REPTILES_HZ, [](MeshBuilder& q) { zoo_ts::drawReptiles(q); }); }
// zoo.ts:219
inline void vivarium(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, zoo_ts::VIVARIUM_HX, zoo_ts::VIVARIUM_HZ, [](MeshBuilder& q) { zoo_ts::drawVivarium(q); }); }

// zoo.ts:245 — the Menagerie's other houses
inline void menagerieHouse(MeshBuilder& out, const Fit& fit) {
  using namespace zoo_ts;
  const Ring base = (fit.ring && fit.ring->size() >= 3) ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const Ring ring = wound({base})[0];
  const double footprint = 4 * fit.hx * fit.hz;
  const bool small = footprint < 120;
  const Rgb wall = colourOf(footprint);
  const double eaves = small ? jsMin(2.8, fit.height * 0.6) : jsMin(fit.height - 1.2, jsMax(3.4, fit.height * 0.72));
  const double rise = small ? jsMax(1.1, jsMin(fit.hx, fit.hz) * 0.75) : jsMax(1, jsMin(fit.hx, fit.hz) * 0.35);
  hull(out, {ring}, 0, eaves, small ? hex("#8c6f4f") : wall, shade(wall, 0.7));
  size_t longest = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 p = ring[i], q = ring[(i + 1) % ring.size()];
    if (jsHypot({q.x - p.x, q.z - p.z}) > jsHypot({ring[(longest + 1) % ring.size()].x - ring[longest].x, ring[(longest + 1) % ring.size()].z - ring[longest].z})) longest = i;
  }
  for (size_t i = 0; i < ring.size(); i++) {
    const Wall w = wallOn(out, ring[i], ring[(i + 1) % ring.size()]);
    if (w.L < 2.4) continue;
    w.rect(0, w.L, 0, 0.35, small ? hex("#5e5245") : hex("#857a68"), 0.04);
    if (small) {
      if (i == longest) w.rect(w.L / 2 - 0.65, w.L / 2 + 0.65, 0, jsMin(2.1, eaves - 0.3), hex("#2e2a26"), 0.05);
      continue;
    }
    const double n = jsMax(1, jsRound(w.L / 3.4));
    for (int j = 0; j < n; j++) {
      const double u = (w.L * (j + 0.5)) / n;
      w.rect(u - 0.55, u + 0.55, eaves * 0.42, eaves * 0.42 + jsMin(1.5, eaves * 0.38), GLASS, 0.05);
    }
  }
  hipFan(out, ring, eaves, rise, small ? hex("#4d4238") : SLATE, small ? 0.6 : 0.35);
}

}  // namespace geo
