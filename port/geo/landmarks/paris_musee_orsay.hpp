// landmarks/paris/musee-orsay.ts — the Musee d'Orsay (river front with seven arches, two clock pavilions, hotel front, great vault).
// Line-by-line; `// musee-orsay.ts:N`.
#pragma once
#include "paris_palaces_common.hpp"
#include "paris_minor_sculpt.hpp"
#include "parts.hpp"

namespace geo {
namespace orsay_ts {
using namespace palaces;
using minor_sculpt::Relief;
using minor_sculpt::V;

constexpr double HX = 94.15;   // musee-orsay.ts:28
constexpr double HZ = 38.85;
inline const Rgb STONE = hex("#cdc1a8");
inline const Rgb TRIM = shade(STONE, 1.07);
inline const Rgb BAND = shade(STONE, 0.9);
inline const Rgb DEEP = shade(STONE, 0.6);
inline const Rgb SLATE = hex("#3d4348");
inline const Rgb HIP = hex("#8d9498");
inline const Rgb ZINC = hex("#808789");
inline const Rgb GLASS{0.3, 0.4, 0.44};
inline const Rgb DARK{0.13, 0.14, 0.15};
inline const Rgb IRON = hex("#2f3534");
inline const Rgb VAULT = hex("#5d7b84");
inline const double plain = surfaceTag("stucco");
inline const Pal P = [] { Pal p = palette("#cdc1a8", "#3d4348"); p.stone = STONE; p.trim = TRIM; p.deep = BAND; return p; }();   // :42

constexpr double F = -HZ;
inline const double ARCHES[7] = {-64.3, -49.8, -35.2, -20.6, -6.3, 8.1, 22.7};
constexpr double PAV[2] = {-82.3, 39.8};
constexpr double PW = 11;

// :50 One bay of the great arcade's glazing: the fan of the head, the mullions, the canopy.
inline void glazing(MeshBuilder& q, double cx) {
  const double z = F + 1.3;
  const double r = 4.55;
  const double yc = 5.1;
  beam(q, {cx - r, yc, z}, {cx + r, yc, z}, 0.07, IRON);
  for (double s : {-0.66, -0.33, 0.0, 0.33, 0.66}) {
    const double h = std::sqrt(1 - s * s) * r;
    beam(q, {cx + s * r, 0.9, z}, {cx + s * r, yc + h, z}, 0.06, IRON);
  }
  beam(q, {cx - r * 0.72, yc + r * 0.69, z}, {cx + r * 0.72, yc + r * 0.69, z}, 0.05, IRON);
  // the canopy across the foot, dark iron and glass, and its stays
  block(q, cx - r - 0.2, cx + r + 0.2, F - 1.2, F + 1.3, 2.6, 3, IRON);
  block(q, cx - r - 0.2, cx + r + 0.2, F + 1, F + 1.3, 0.6, 2.6, DARK);
}

// :66
inline void front(MeshBuilder& q) {
  const double TOP = 20.4;
  // ---- the arcade storey, with the arches cut true
  const std::vector<double> arches(ARCHES, ARCHES + 7);
  arcade(q, F, PAV[0] + PW, PAV[1] - PW, 0, 13.4, arches, 9.1, 9.6, 1.4, STONE, DEEP, GLASS, 10);
  const double yArch = 9.6 - 4.55;
  for (double c : ARCHES) {
    archRing(q, F, c, yArch, 4.55, 5.2, 0.22, TRIM, BAND, 10);
    glazing(q, c);
  }
  // the piers' coupled pilasters
  for (int i = 0; i < 6; i++) {
    const double m = (ARCHES[i] + ARCHES[i + 1]) / 2;
    for (double s : {-1.05, 1.05}) slabOn(q, Face::mz, F, m + s - 0.35, m + s + 0.35, 0.6, 13.4, 0.22, BAND);
    // the carved panel over the pier
    rectOn(q, Face::mz, F, m - 1.9, m + 1.9, 10.4, 12.8, TRIM, 0.05);
  }
  // ---- the frieze: the string, the panels of relief and garland, the figures on the piers
  slabOn(q, Face::mz, F, PAV[0] + PW, PAV[1] - PW, 13.2, 13.9, 0.55, TRIM);
  block(q, PAV[0] + PW, PAV[1] - PW, F, F + 16, 13.9, TOP, STONE);
  Relief r(q, 0, 0, F - 0.03, TRIM, 0.5);
  for (int i = 0; i < 7; i++) {
    const double c = ARCHES[i];
    // the wreath in the middle of the bay and the swags away from it
    r.disc({c, 16.4, 0.02}, 1, 0.26, 10);
    for (double s : {-1.0, 1.0}) {
      const double a0 = 0.6, a1 = 1.2;
      r.tube({c + s * 1.1, 17.2, 0.1}, {c + s * 3.6, 16.3, 0.22}, a0 * 0.4, a1 * 0.3, 3, 0.8, true);
      r.tube({c + s * 3.6, 16.3, 0.22}, {c + s * 6.2, 17.3, 0.1}, a1 * 0.3, a0 * 0.4, 3, 0.8, true);
    }
    if (i < 6) {
      const double m = (c + ARCHES[i + 1]) / 2;
      slabOn(q, Face::mz, F, m - 1.05, m + 1.05, 13.9, 18.9, 0.3, BAND);
      // the reclining figures of the reliefs, one each side of every other pier
      if (i % 2 == 0) {
        Relief fr(q, m, 13.9, F - 0.33, TRIM, 0.5);
        minor_sculpt::Pose p; p.hip = {0, 1.55, 0.15}; p.chest = {0, 2.7, 0.18}; p.head = {0, 3.55, 0.2}; p.k = 0.42; p.coarse = true;
        p.armL = std::array<V, 2>{V{-0.55, 2.8, 0.2}, V{-0.5, 3.65, 0.2}}; p.armR = std::array<V, 2>{V{0.6, 2.7, 0.2}, V{0.65, 1.8, 0.2}};
        p.skirt = minor_sculpt::Skirt{{0, 0.1, 0.15}, 0.7};
        minor_sculpt::figure(fr, p);
      }
    }
  }
  // the cornice, its balustrade, its three statues on their plinths
  slabOn(q, Face::mz, F, PAV[0] + PW, PAV[1] - PW, 18.9, TOP, 0.9, TRIM);
  q.quad({{{PAV[0] + PW, 18.9, F - 0.9}, {PAV[1] - PW, 18.9, F - 0.9}, {PAV[1] - PW, 18.9, F}, {PAV[0] + PW, 18.9, F}}}, {0, -1, 0}, UVQ, DEEP, FIXED);
  for (double x : {-49.3, -20.6, 7.9}) {
    block(q, x - 1.2, x + 1.2, F - 0.3, F + 2, TOP, TOP + 1.2, TRIM);
    prism(q, x, F + 0.7, TOP + 1.2, TOP + 3.4, 0.62, 6, TRIM, plain, 0.42);
    prism(q, x, F + 0.7, TOP + 3.4, TOP + 4.2, 0.26, 6, TRIM, plain, 0.2);
    box(q, x - 0.75, TOP + 2, F + 0.8, 0.28, 0.75, 0.32, TRIM, FIXED);
  }
  // the long slate roof
  roof(q, PAV[0] + PW, PAV[1] - PW, F + 0.5, F + 14, TOP, 4.4, 0.01, 4.4, SLATE);
  block(q, PAV[0] + PW, PAV[1] - PW, F + 4.9, F + 14, TOP + 4.3, TOP + 4.45, HIP);

  // ---- the clock pavilions
  for (double c : PAV) {
    const double x0 = c - PW;
    const double x1 = c + PW;
    block(q, x0, x1, F - 0.9, F + 16, 0, TOP, STONE);
    // the pilasters at the corners, the arched window, the door, the cornice
    for (double s : {-1.0, 1.0}) {
      slabOn(q, Face::mz, F - 0.9, c + s * 9.8 - 0.8, c + s * 9.8 + 0.8, 0.5, TOP - 2, 0.3, BAND);
      slabOn(q, Face::mz, F - 0.9, c + s * 7.5 - 0.5, c + s * 7.5 + 0.5, 0.5, 14, 0.25, BAND);
    }
    archOn(q, Face::mz, F - 0.9, c, 5.8, 4.4, 6.2, GLASS, 0.06);
    archRing(q, F - 0.9, c, 9.8, 2.2, 2.75, 0.2, TRIM, BAND, 8);
    rectOn(q, Face::mz, F - 0.9, c - 1.9, c + 1.9, 0.6, 4.5, hex("#4a3a2c"), 0.06);
    slabOn(q, Face::mz, F - 0.9, c - 2.4, c + 2.4, 4.5, 5.1, 0.3, TRIM);
    slabOn(q, Face::mz, F - 0.9, x0 - 0.2, x1 + 0.2, 13.4, 14, 0.4, TRIM);
    // the great arched frame of the clock, going up through the cornice, and the carved spandrels
    const double yC = 20.2;
    const double R = 5.6;
    block(q, c - R - 0.8, c + R + 0.8, F - 1.5, F + 7, 15, yC, TRIM);
    for (int i = 0; i < 10; i++) {
      const double a0 = ((double)i / 10) * M_PI, a1 = (((double)i + 1) / 10) * M_PI;
      auto Pt = [&](double a, double rr, double z) -> V3 { return {c + jsCos(a) * rr, yC + jsSin(a) * rr, z}; };
      const double am = (a0 + a1) / 2;
      q.quad({{Pt(a0, 0, F - 1.5), Pt(a0, R + 0.8, F - 1.5), Pt(a1, R + 0.8, F - 1.5), Pt(a1, 0, F - 1.5)}}, {0, 0, -1}, UVQ, TRIM, FIXED);
      q.quad({{Pt(a0, R + 0.8, F - 1.5), Pt(a1, R + 0.8, F - 1.5), Pt(a1, R + 0.8, F + 7), Pt(a0, R + 0.8, F + 7)}}, {jsCos(am), jsSin(am), 0}, UVQ, HIP, FIXED);
    }
    archRing(q, F - 1.5, c, yC, 3.6, 4.2, 0.25, BAND, TRIM, 12);
    for (double s : {-1.0, 1.0}) {
      q.quad({{{c + s * 3.9, yC - 4.1, F - 1.65}, {c + s * 6, yC - 4.1, F - 1.65}, {c + s * 6, yC - 1, F - 1.65}, {c + s * 4.2, yC - 1, F - 1.65}}}, {0, 0, -1}, UVQ, BAND, FIXED);
    }
    prism(q, c, F - 1.54, yC - 3.6, yC + 3.6, 0.01, 3, TRIM, FIXED);
    // (the face itself a working clock: the real time)
    { ClockOpts co; co.dial = Rgb{0.93, 0.92, 0.87}; co.rim = Rgb{0.72, 0.58, 0.26}; co.marks = DARK; co.hands = DARK; clockFace(q, c, yC, F - 1.62, 0, -1, 3.3, co); }
    // the roof: steep, its hips pale zinc, a lantern and the finial
    const double RY = TOP;
    const double RT = 30.7;
    roof(q, x0 - 0.3, x1 + 0.3, F - 1.2, F + 16, RY, RT - RY, 6.5, 6, SLATE);
    for (double s : {-1.0, 1.0}) {
      beam(q, {c + s * (PW + 0.3), RY, F - 1.2}, {c + s * (PW - 6.2), RT, F + 4.8}, 0.14, HIP);
      beam(q, {c + s * (PW + 0.3), RY, F + 16}, {c + s * (PW - 6.2), RT, F + 10}, 0.14, HIP);
    }
    block(q, c - PW + 6.2, c + PW - 6.2, F + 4.8, F + 10, RT, RT + 0.4, HIP);
    const double cz = F + 7.4;
    column_ts::lathe(q, c, cz, {{3.2, RT + 0.4}, {3, RT + 1.2}, {2, RT + 2}, {1, RT + 3.2}, {0.55, RT + 4.2}, {0.9, RT + 5}, {0.3, RT + 6.4}, {0.06, RT + 8}}, 8, hex("#4b5256"));
  }

  // ---- the hotel's front, past the western pavilion: a rusticated ground floor, three more, a mansard, the little dome
  const double xh0 = PAV[1] + PW;
  const double xh1 = HX - 14.4;
  block(q, xh0, xh1, F, F + 18, 0, 19.6, STONE);
  const int n = 6;
  const double b = (xh1 - xh0) / n;
  for (int i = 0; i < n; i++) {
    const double x = xh0 + (i + 0.5) * b;
    rectOn(q, Face::mz, F, x - 1.05, x + 1.05, 1, 7.4, GLASS, 0.06);
    rectOn(q, Face::mz, F, x - 1.05, x + 1.05, 9.1, 13.2, GLASS, 0.06);
    slabOn(q, Face::mz, F, x - 1.4, x + 1.4, 9, 9.2, 0.35, TRIM);
    if (i % 2) pedimentOn(q, Face::mz, F, x - 1.5, x + 1.5, 13.3, 0.7, 0.2, TRIM);
    rectOn(q, Face::mz, F, x - 0.95, x + 0.95, 14.9, 17.7, GLASS, 0.06);
    for (double y = 1.2; y < 8; y += 0.9) rectOn(q, Face::mz, F, xh0, xh1, y, y + 0.06, BAND, 0.02);
  }
  slabOn(q, Face::mz, F, xh0 - 0.2, xh1 + 0.2, 8, 8.5, 0.35, TRIM);
  slabOn(q, Face::mz, F, xh0 - 0.2, xh1 + 0.2, 13.9, 14.3, 0.3, TRIM);
  slabOn(q, Face::mz, F, xh0 - 0.2, xh1 + 0.2, 18.6, 19.6, 0.7, TRIM);
  roof(q, xh0 - 0.2, xh1 + 0.2, F - 0.2, F + 18, 19.6, 3.4, 2.2, 2.2, SLATE);
  for (int i = 0; i < n; i++) {
    const double x = xh0 + (i + 0.5) * b;
    block(q, x - 0.9, x + 0.9, F + 1, F + 2.4, 20, 22.1, TRIM);
    rectOn(q, Face::mz, F + 1, x - 0.6, x + 0.6, 20.3, 21.8, GLASS, 0.03);
  }
  const double dx = (xh0 + xh1) / 2;
  prism(q, dx, F + 8, 23, 25, 1.5, 10, TRIM, FIXED);
  column_ts::lathe(q, dx, F + 8, {{1.7, 25}, {1.6, 25.7}, {1.1, 26.4}, {0.3, 27}, {0.04, 27.8}}, 10, hex("#7a8284"));
}

// :190
inline void rest(MeshBuilder& q) {
  // ---- the Rue de Lille range and the flanks
  const std::vector<palaces::Storey> storeys = {{1, 5.4, true, 0.2}, {8.4, 4.3, false, std::nullopt}, {14, 3.2, false, std::nullopt}};
  {
    RangeOpts o; o.eaves = 20; o.storeys = storeys; o.bay = 6.3; o.win = 2.4; o.faces = std::vector<Face>{Face::pz}; o.courses = true; o.frames = true; o.cornice = 0.7;
    range(q, -93.3, HX - 14.4, 26, HZ, P, o);
  }
  block(q, -93.3, HX - 14.4, 26, HZ, 19.9, 20.1, hex("#b1b0a9"));
  {
    RangeOpts o; o.eaves = 20; o.storeys = storeys; o.bay = 6.3; o.win = 2.4; o.faces = std::vector<Face>{Face::mx}; o.courses = true; o.frames = false;
    range(q, -93.3, -70, F + 16, 26, P, o);
  }
  // the annexe's walls and roof to the parvis on the west: the museum's entrance
  {
    RangeOpts o; o.eaves = 20; o.storeys = storeys; o.bay = 6.3; o.win = 2.4; o.faces = std::vector<Face>{Face::px, Face::mz}; o.courses = true; o.frames = true; o.cornice = 0.7;
    range(q, HX - 14.4, HX, -8.2, 26.9, P, o);
  }
  roof(q, HX - 14.4, HX + 0.2, -8.4, 27.1, 20, 3, 2.4, 2.4, SLATE);
  block(q, PAV[1] - 8, HX - 14.4, F + 18, 26, 0, 18, STONE);
  block(q, PAV[1] - 8.1, HX - 14.3, F + 18, 26, 18, 18.2, hex("#9d9e98"));
  // the entrance's glass canopy over the steps on the parvis
  const double cz = 8;
  block(q, HX, HX + 16, cz - 15, cz + 15, 7.6, 7.85, {0.42, 0.52, 0.55});
  for (double z : {cz - 14, cz - 7, cz, cz + 7, cz + 14}) block(q, HX + 15.4, HX + 15.7, z - 0.15, z + 0.15, 0, 7.6, IRON);

  // ---- the great vault: from above, half zinc, half glass, on its ribs; the glazed gallery down the river side
  const double z0 = F + 14;
  const double z1 = 26;
  const double x0 = PAV[0] + 8;
  const double x1 = PAV[1] - 8;
  const double zc = (z0 + z1) / 2;
  const double hw = (z1 - z0) / 2;
  block(q, x0, x1, z0, z1, 0, 20.2, BAND);
  const int n = 10;
  auto Y = [&](double a) -> double { return 20.2 + jsSin(a) * 8.5; };
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI, a1 = (((double)i + 1) / n) * M_PI, am = (a0 + a1) / 2;
    const bool glass = i >= 3 && i < 7;
    q.quad({{{x0, Y(a0), zc - jsCos(a0) * hw}, {x1, Y(a0), zc - jsCos(a0) * hw}, {x1, Y(a1), zc - jsCos(a1) * hw}, {x0, Y(a1), zc - jsCos(a1) * hw}}},
           {0, jsSin(am), -jsCos(am)}, UVQ, glass ? VAULT : ZINC, FIXED);
    for (double x = x0; x <= x1 + 0.01; x += (x1 - x0) / 18) {
      q.quad({{{x - 0.14, Y(a0) + 0.06, zc - jsCos(a0) * hw}, {x + 0.14, Y(a0) + 0.06, zc - jsCos(a0) * hw}, {x + 0.14, Y(a1) + 0.06, zc - jsCos(a1) * hw}, {x - 0.14, Y(a1) + 0.06, zc - jsCos(a1) * hw}}},
             {0, jsSin(am), -jsCos(am)}, UVQ, IRON, FIXED);
    }
  }
  // its gable ends behind the pavilions
  for (int e = 0; e < 2; e++) {
    const double x = e == 0 ? x0 : x1;
    const double nx = e == 0 ? -1 : 1;
    for (int i = 0; i < n; i++) {
      const double a0 = ((double)i / n) * M_PI, a1 = (((double)i + 1) / n) * M_PI;
      q.quad({{{x, 20, zc - jsCos(a0) * hw}, {x, Y(a0), zc - jsCos(a0) * hw}, {x, Y(a1), zc - jsCos(a1) * hw}, {x, 20, zc - jsCos(a1) * hw}}}, {nx, 0, 0}, UVQ, BAND, FIXED);
    }
  }
}

}  // namespace orsay_ts

// musee-orsay.ts:236
inline void museeOrsay(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, orsay_ts::HX, orsay_ts::HZ, [](MeshBuilder& q) { orsay_ts::front(q); orsay_ts::rest(q); });
}

}  // namespace geo
