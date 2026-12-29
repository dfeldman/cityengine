// landmarks/paris/invalides-dome.ts — the Dome des Invalides and its church. Line-by-line; `// invalides-dome.ts:N`.
#pragma once
#include "paris_palaces_common.hpp"
#include "paris_minor_sculpt.hpp"

namespace geo {
namespace invalides_dome_ts {
using namespace palaces;
using minor_sculpt::Relief;
using minor_sculpt::V;

inline const Rgb STONE = hex("#bcb092");   // :21
inline const Rgb TRIM = shade(STONE, 1.08);
inline const Rgb BAND = shade(STONE, 0.9);
inline const Rgb LEAD = hex("#333d3e");
inline const Rgb ROOF = hex("#4e5659");
inline const Rgb GOLD{0.78, 0.59, 0.19};
inline const Rgb DARK{0.13, 0.14, 0.14};
inline const double plain = surfaceTag("stucco");
constexpr double X0 = -27.5, X1 = 27.5, S = -20, N = 29;

// :31 The dome's section: t 0...1 from the spring to the lantern's foot.
inline double DR(double t) { return 12.6 * jsCos(t * M_PI * 0.44) + 0.1; }
inline double DY(double t) { return 48.1 + 12.2 * jsSin(t * M_PI * 0.5); }

// :34
inline void church(MeshBuilder& out) {
  // ---- the body: walls to the cornice, the balustrade, the lead roof falling from the drum
  block(out, X0, X1, S, N, -2, 22.2, STONE);
  block(out, X0 - 0.6, X1 + 0.6, S - 0.6, N + 0.6, 21.4, 23.4, TRIM);
  roof(out, X0 + 0.3, X1 - 0.3, S + 0.3, N - 0.3, 23.4, 6.8, 12, 11, ROOF);
  // the south front's two side bays: the arched window over a door, the niched relief, the corner pilasters
  for (double s : {-1.0, 1.0}) {
    const double x = s * 19.5;
    rectOn(out, Face::mz, S, x - 1.8, x + 1.8, 13.6, 17.4, DARK, 0.05);
    for (int i = 0; i < 6; i++) {
      const double a0 = ((double)i / 6) * M_PI, a1 = (((double)i + 1) / 6) * M_PI;
      out.quad({{{x, 17.4, S - 0.05}, {x + jsCos(a1) * 1.8, 17.4 + jsSin(a1) * 1.8, S - 0.05}, {x + jsCos(a0) * 1.8, 17.4 + jsSin(a0) * 1.8, S - 0.05}, {x, 17.4, S - 0.05}}}, {0, 0, -1}, UVQ, DARK, FIXED);
    }
    archRing(out, S, x, 17.4, 1.8, 2.25, 0.14, TRIM, BAND, 6);
    rectOn(out, Face::mz, S, x - 1.5, x + 1.5, 1.8, 7.4, DARK, 0.05);
    slabOn(out, Face::mz, S, x - 2, x + 2, 7.4, 8.1, 0.25, TRIM);
    rectOn(out, Face::mz, S, s * 11.5 - 1.3, s * 11.5 + 1.3, 14, 19.4, BAND, 0.06);
    { Relief r(out, s * 11.5, 16.7, S - 0.07, TRIM, 0.3); r.lump({0, 0, 0.1}, 0.85, 2, 0.22, 4, true, 2); }
    for (double u : {15.4, 23.8}) {
      slabOn(out, Face::mz, S, s * u - 0.5, s * u + 0.5, 11.5, 21.4, 0.28, TRIM);
      slabOn(out, Face::mz, S, s * u - 0.6, s * u + 0.6, 1.2, 10.6, 0.3, TRIM);
    }
    // the balustrade
    const double a = std::min(s * 15, s * 28), b = std::max(s * 15, s * 28);
    block(out, a, b, S - 0.4, S + 1, 23.4, 23.65, TRIM);
    block(out, a, b, S - 0.3, S + 1, 24.65, 24.9, TRIM);
    for (double x2 = a + 0.25; x2 < b; x2 += 0.62) block(out, x2 - 0.07, x2 + 0.07, S - 0.2, S + 0.1, 23.65, 24.65, TRIM);
  }
  slabOn(out, Face::mz, S, X0, X1, 10.6, 11.5, 0.6, TRIM);
  // the sides and back of the square: pilasters and windows, in the same rhythm and less of it
  for (Face f : {Face::mx, Face::px, Face::pz}) {
    const double plane = f == Face::mx ? X0 : f == Face::px ? X1 : N;
    const double a = f == Face::pz ? X0 : S, b = f == Face::pz ? X1 : N;
    for (double u : {-16.0, 0.0, 16.0}) {
      const double c = (a + b) / 2 + u;
      rectOn(out, f, plane, c - 1.8, c + 1.8, 13.6, 19, DARK, 0.05);
      rectOn(out, f, plane, c - 1.5, c + 1.5, 2, 7.6, DARK, 0.05);
    }
    for (double u : {-23.0, -8.0, 8.0, 23.0}) slabOn(out, f, plane, (a + b) / 2 + u - 0.5, (a + b) / 2 + u + 0.5, 1.2, 21.4, 0.28, TRIM);
  }
  for (const auto& xz : {std::array<double, 2>{-22, 13}, {-23, -4}, {-10.4, -19}, {8, -20}, {24, 10}, {22, -8}}) {
    prism(out, xz[0], xz[1], 23.4, 26.6, 2.3, 10, ROOF, FIXED);
    column_ts::lathe(out, xz[0], xz[1], {{2.4, 26.6}, {2, 27.6}, {1.1, 28.4}, {0.15, 28.9}, {0.05, 29.5}}, 10, LEAD);
  }
  // the chancel on the north, round, and the lead half-dome over it (the aerial's dark disc)
  prism(out, 1, 32, -2, 20, 11, 18, STONE, FIXED);
  prism(out, 1, 32, 20, 21, 11.4, 18, TRIM, FIXED);
  column_ts::lathe(out, 1, 32, {{11.2, 21}, {10.2, 23.5}, {7.5, 25.8}, {4, 27.4}, {0.3, 28}}, 18, ROOF);

  // ---- the porch of two orders, x +-15.2, standing out to z = -28, up three flights of steps
  const double Z = -28;
  for (int i = 0; i < 6; i++) block(out, -17 - (5 - i) * 0.4, 17 + (5 - i) * 0.4, Z - 3 + i * 0.5, Z + 0.5, -2, 0.1 + i * 0.3, shade(STONE, 0.86));
  block(out, -15.2, 15.2, Z + 1.2, S, -2, 11, STONE);
  block(out, -15.2, 15.2, Z + 3, S, 11, 23.2, STONE);
  for (double x : {-14.6, -9.3, -7.3, -3.9, 3.9, 7.3, 9.3, 14.6}) {
    { ColumnOpts co; co.order = ColumnOrder::tuscan; co.tier = ColumnTier::mid; co.tag = plain; co.trim = TRIM; classicalColumn(out, x, Z + 0.7, 1.6, 10.6, 0.62, shade(STONE, 1.1), co); }
    { ColumnOpts co; co.order = ColumnOrder::corinthian; co.tier = ColumnTier::mid; co.tag = plain; co.trim = TRIM; classicalColumn(out, x, Z + 2.4, 11.5, 22.6, 0.58, shade(STONE, 1.1), co); }
  }
  // the door and the great arched window, in their reveals
  rectOn(out, Face::mz, Z + 1.2, -2.4, 2.4, 1.6, 8.6, DARK, 0.06);
  slabOn(out, Face::mz, Z + 1.2, -3.1, 3.1, 8.6, 9.4, 0.3, TRIM);
  rectOn(out, Face::mz, Z + 3, -2.5, 2.5, 12.2, 17.6, DARK, 0.06);
  for (int i = 0; i < 8; i++) {
    const double a0 = ((double)i / 8) * M_PI, a1 = (((double)i + 1) / 8) * M_PI;
    out.quad({{{0, 17.6, Z + 2.95}, {jsCos(a1) * 2.5, 17.6 + jsSin(a1) * 2.5, Z + 2.95}, {jsCos(a0) * 2.5, 17.6 + jsSin(a0) * 2.5, Z + 2.95}, {0, 17.6, Z + 2.95}}}, {0, 0, -1}, UVQ, DARK, FIXED);
  }
  archRing(out, Z + 3, 0, 17.6, 2.5, 3.1, 0.2, TRIM, BAND, 8);
  // the statues of Saint Louis and Charlemagne at the door
  for (double x : {-5.6, 5.6}) { prism(out, x, Z + 0.9, 1.6, 5.8, 0.55, 6, TRIM, plain, 0.4); prism(out, x, Z + 0.9, 5.8, 6.7, 0.28, 6, TRIM, plain, 0.22); }
  // the entablatures, the pediment, its figures
  block(out, -15.8, 15.8, Z, S, 10.6, 11.5, TRIM);
  block(out, -15.8, 15.8, Z + 1.6, S, 22.6, 24.6, TRIM);
  block(out, -9, 9, Z + 1.4, S, 24.6, 25.9, STONE);
  const double zP = Z + 1.5;
  out.quad({{{-8.6, 25.9, zP}, {8.6, 25.9, zP}, {0, 29.6, zP}, {0, 29.6, zP}}}, {0, 0, -1}, UVQ, TRIM, FIXED);
  for (double s : {-1.0, 1.0}) {
    const V3 a{s * 9.3, 25.7, zP - 0.5}, b{0, 29.9, zP - 0.5};
    out.quad({{a, b, {b[0], b[1] + 0.5, b[2]}, {a[0], a[1] + 0.5, a[2]}}}, {0, 0, -1}, UVQ, TRIM, FIXED);
    out.quad({{{a[0], a[1] + 0.5, a[2]}, {b[0], b[1] + 0.5, b[2]}, {b[0], b[1] + 0.5, S}, {a[0], a[1] + 0.5, S}}}, {s * 0.36, 0.93, 0}, UVQ, ROOF, FIXED);
  }
  { Relief r(out, 0, 26, zP - 0.02, BAND, 0.3); r.disc({0, 1.3, 0}, 1.1, 0.3, 8); }
}

// :115
inline void drum(MeshBuilder& out) {
  // ---- the drum on its square plinth, forty columns, the tall windows
  prism(out, 0, 0, 24, 27.4, 15.4, 32, STONE, FIXED);
  prism(out, 0, 0, 26.6, 27.4, 15.9, 32, TRIM, FIXED);
  prism(out, 0, 0, 27.4, 37.8, 13.4, 32, shade(STONE, 0.92), FIXED);
  for (int i = 0; i < 20; i++) {
    const double a = (((double)i + 0.5) / 20) * M_PI * 2;
    for (double d : {-0.05, 0.05}) {
      ColumnOpts co; co.order = ColumnOrder::corinthian; co.tier = ColumnTier::far; co.tag = plain; co.trim = TRIM;
      classicalColumn(out, jsSin(a + d) * 15, jsCos(a + d) * 15, 27.4, 37.6, 0.42, shade(STONE, 1.1), co);
    }
    if (i % 2 == 0) {
      const double w = a + M_PI / 20;
      const double nx = jsSin(w), nz = jsCos(w);
      const double tx = nz, tz = -nx;
      const double R = 13.46;
      auto Q = [&](double u, double y) -> V3 { return {nx * R + tx * u, y, nz * R + tz * u}; };
      out.quad({{Q(-1.35, 28.4), Q(1.35, 28.4), Q(1.35, 35.6), Q(-1.35, 35.6)}}, {nx, 0, nz}, UVQ, DARK, FIXED);
      out.quad({{Q(-1.35, 35.6), Q(1.35, 35.6), Q(0, 37), Q(0, 37)}}, {nx, 0, nz}, UVQ, DARK, FIXED);
    }
  }
  // the entablature with its breaks, the balustrade
  prism(out, 0, 0, 37.6, 39.2, 15.9, 32, TRIM, FIXED);
  prism(out, 0, 0, 39.2, 40.4, 15.1, 32, shade(STONE, 0.8), FIXED);
  prism(out, 0, 0, 40.4, 40.6, 15.3, 32, TRIM, FIXED);
  for (int i = 0; i < 40; i++) {
    const double a = ((double)i / 40) * M_PI * 2;
    if (i % 5 == 0) box(out, jsSin(a) * 15.15, 39.8, jsCos(a) * 15.15, 0.4, 0.8, 0.4, TRIM, FIXED);
  }
  // ---- the attic: its windows, the scrolls between them, the urns on them
  prism(out, 0, 0, 40.4, 47, 13.2, 32, STONE, FIXED);
  prism(out, 0, 0, 47, 48.1, 13.7, 32, TRIM, FIXED);
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2;
    const double nx = jsSin(a), nz = jsCos(a);
    const double tx = nz, tz = -nx;
    const double R = 13.25;
    auto Q = [&](double u, double y) -> V3 { return {nx * R + tx * u, y, nz * R + tz * u}; };
    out.quad({{Q(-1.2, 41.8), Q(1.2, 41.8), Q(1.2, 44.5), Q(-1.2, 44.5)}}, {nx, 0, nz}, UVQ, DARK, FIXED);
    for (int k = 0; k < 4; k++) {
      const double b0 = ((double)k / 4) * M_PI, b1 = (((double)k + 1) / 4) * M_PI;
      out.quad({{Q(0, 44.5), Q(jsCos(b1) * 1.2, 44.5 + jsSin(b1) * 1.2), Q(jsCos(b0) * 1.2, 44.5 + jsSin(b0) * 1.2), Q(0, 44.5)}}, {nx, 0, nz}, UVQ, DARK, FIXED);
    }
    // the scroll between this and the next, sloping from the attic's top to the balustrade
    const double m = a + M_PI / 8;
    const double mx = jsSin(m), mz = jsCos(m);
    beam(out, {mx * 13.2, 47, mz * 13.2}, {mx * 15, 40.6, mz * 15}, 0.5, TRIM, 0.6);
    prism(out, mx * 14.8, mz * 14.8, 40.6, 42.2, 0.42, 6, BAND, plain, 0.12);
  }
}

// :155
inline void dome(MeshBuilder& out) {
  // the lead, then the gold: ribs, a band at the spring, the trophies and garlands in each bay
  LatheProfile prof;
  for (int i = 0; i <= 12; i++) prof.push_back({DR(i / 12.0), DY(i / 12.0)});
  column_ts::lathe(out, 0, 0, prof, 36, LEAD);
  prism(out, 0, 0, 47.9, 48.5, 13, 36, GOLD, FIXED, 12.75, false);
  const int n = 12;
  for (int i = 0; i < n; i++) {
    const double a = ((double)i / n) * M_PI * 2;
    const double w = 0.09;
    for (int k = 0; k < 10; k++) {
      const double t0 = k / 10.0, t1 = (k + 1) / 10.0;
      const double r0 = DR(t0) + 0.12, r1 = DR(t1) + 0.12;
      const V3 n0{jsSin(a) * jsCos(t0 * 1.3), jsSin(t0 * 1.3), jsCos(a) * jsCos(t0 * 1.3)};
      out.quad({{{jsSin(a - w) * r0, DY(t0), jsCos(a - w) * r0}, {jsSin(a + w) * r0, DY(t0), jsCos(a + w) * r0},
                 {jsSin(a + w) * r1, DY(t1), jsCos(a + w) * r1}, {jsSin(a - w) * r1, DY(t1), jsCos(a - w) * r1}}}, n0, UVQ, GOLD, FIXED);
    }
    // the trophy in the bay's lower half, the garland over it, the pot at the top: gilt lumps on the lead
    const double m = a + M_PI / n;
    auto Pt = [&](double t, double off, double d) -> V3 {
      const double r = DR(t) + d;
      return {jsSin(m + off) * r, DY(t), jsCos(m + off) * r};
    };
    const V3 c0 = Pt(0.16, 0, 0.1), c1 = Pt(0.42, 0, 0.1), c2 = Pt(0.62, 0, 0.08);
    prism(out, c0[0], c0[2], c0[1], c0[1] + 2.4, 0.72, 6, GOLD, FIXED, 0.42);
    prism(out, c1[0], c1[2], c1[1], c1[1] + 1.2, 0.62, 6, GOLD, FIXED, 0.28);
    for (double s : {-1.0, 1.0}) {
      beam(out, Pt(0.72, 0, 0.1), Pt(0.5, s * 0.17, 0.18), 0.16, GOLD);
      beam(out, Pt(0.3, s * 0.15, 0.18), Pt(0.52, s * 0.17, 0.18), 0.1, GOLD);
    }
    prism(out, c2[0], c2[2], c2[1], c2[1] + 0.7, 0.34, 5, GOLD, FIXED, 0.14);
  }
  // ---- the lantern: the gold ring and its rail, the arches, the cap, the spire and the cross
  column_ts::lathe(out, 0, 0, {{DR(1) + 0.3, 60.2}, {4.3, 61}, {4.1, 62}, {3.2, 62.6}, {3.3, 64.3}}, 16, GOLD);
  prism(out, 0, 0, 64.3, 64.7, 3.6, 16, GOLD, FIXED);
  for (int i = 0; i < 16; i++) {
    const double a = ((double)i / 16) * M_PI * 2;
    beam(out, {jsSin(a) * 3.5, 64.7, jsCos(a) * 3.5}, {jsSin(a) * 3.5, 65.4, jsCos(a) * 3.5}, 0.035, GOLD);
  }
  prism(out, 0, 0, 65.35, 65.45, 3.55, 16, GOLD, FIXED, 3.55, false);
  prism(out, 0, 0, 64.7, 69.2, 1.5, 10, DARK, FIXED);
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2;
    prism(out, jsSin(a) * 2.3, jsCos(a) * 2.3, 64.7, 69.2, 0.3, 6, GOLD, FIXED, 0.24);
    prism(out, jsSin(a) * 2.3, jsCos(a) * 2.3, 69.2, 70.4, 0.2, 5, GOLD, FIXED, 0.03);
  }
  column_ts::lathe(out, 0, 0, {{2.75, 69.2}, {2.6, 69.8}, {1.5, 70.6}, {0.9, 72}, {0.7, 73.2}}, 10, GOLD);
  prism(out, 0, 0, 73.2, 81.6, 0.66, 8, GOLD, FIXED, 0.06);
  prism(out, 0, 0, 74.4, 75, 0.95, 8, GOLD, FIXED, 0.5);
  prism(out, 0, 0, 81.4, 85.4, 0.07, 4, GOLD, FIXED);
  box(out, 0, 84.4, 0, 0.55, 0.06, 0.06, GOLD, FIXED);
}

}  // namespace invalides_dome_ts

// invalides-dome.ts:224
inline void invalidesDome(MeshBuilder& out) {
  invalides_dome_ts::church(out);
  invalides_dome_ts::drum(out);
  invalides_dome_ts::dome(out);
}

}  // namespace geo
