// landmarks/paris/monuments/montmartre.ts — Saint-Pierre de Montmartre and the two windmills (Moulin de la Galette, Moulin Radet).
// Line-by-line; `// montmartre.ts:N`. File-local names live in geo::monuments_montmartre_ts. Uses churches.ts pal/roseOn
// (paris_monuments_churches.hpp, paris_monuments_churches_builders.hpp) and monuments::{graded, ring, walls}.
#pragma once
#include <array>
#include <vector>
#include "paris_monuments_churches_builders.hpp"

namespace geo {
namespace monuments_montmartre_ts {
using palaces::Pal;

// ---------------------------------------------------------------------------------------------------------------
// montmartre.ts:15 SAINT-PIERRE DE MONTMARTRE: the plain west front, the nave and aisles under tile, the apse, the bell tower to 26 m.
constexpr double SPX = 15.55;   // :25
constexpr double SPZ = 27.1;
inline const Ring& SP_PLAN() {   // :27
  static const Ring r = monuments::ring({
    -4.8, -26.5, 9.9, -27.0, 15.4, -25.9, 15.5, 13.1, 14.7, 17.2, 14.0, 21.7, 9.8, 22.1, 7.5, 25.2, 3.3, 25.6, 0.1, 23.1,
    -0.6, 21.1, -4.0, 21.2, -4.5, 18.7, -5.2, 12.6, -7.0, 6.6, -15.5, 6.6, -15.5, -2.5, -5.0, -2.5,
  });
  return r;
}

// montmartre.ts:36
inline void saintPierre(MeshBuilder& out) {
  const Pal p = monuments::pal("#d8ccb0");
  const Rgb tile = hex("#7a5f4f");
  const double cx = 4.9;
  // the low walls all round (the chapels, sacristy), the aisles' broad roof, the nave over it
  const Rgb lid = shade(tile, 0.95);
  monuments::walls(out, SP_PLAN(), 0, 6.5, p.stone, &lid);
  roof(out, cx - 10.0, cx + 10.0, -25.8, 12.7, 7.0, 6.0, 10.0, 0.01, tile);
  block(out, cx - 10.0, cx + 10.0, -25.8, 12.7, 6.4, 7.0, p.stone);
  block(out, cx - 5.6, cx + 5.6, -25.8, 12.7, 7.0, 12.5, p.stone);
  roof(out, cx - 5.9, cx + 5.9, -26.0, 12.9, 12.5, 3.8, 5.9, 0.01, tile);
  for (double z = -22; z < 11; z += 4.4) {
    for (double s : {-1.0, 1.0}) {
      palaces::archOn(out, s < 0 ? Face::mx : Face::px, cx + s * 5.6, z, 9.0, 1.0, 2.2, p.glass);
      palaces::archOn(out, s < 0 ? Face::mx : Face::px, s < 0 ? -4.8 : 15.5, z, 1.6, 1.2, 3.4, p.glass);
    }
  }
  // the Romanesque apse: half-round, its tall arched windows between buttresses, the conical roof
  const double az = 15.0;
  const int n = 10;
  for (int i = 0; i < n; i++) {   // :55
    const double a0 = -M_PI / 2 + ((double)i / n) * M_PI;
    const double a1 = -M_PI / 2 + ((double)(i + 1) / n) * M_PI;
    const double r = 5.3;
    auto P = [&](double a, double rr, double y) -> V3 { return {cx + jsSin(a) * rr, y, az + jsCos(a) * rr + 5}; };
    const double am = (a0 + a1) / 2;
    out.quad({{P(a0, r, 0), P(a1, r, 0), P(a1, r, 10), P(a0, r, 10)}}, {jsSin(am), 0, jsCos(am)}, UVQ, p.stone, FIXED);
    out.quad({{P(a0, r + 0.5, 10), P(a1, r + 0.5, 10), P(a1, 0, 13.4), P(a0, 0, 13.4)}}, {jsSin(am), 0.8, jsCos(am)}, UVQ, tile, FIXED);
    if (i % 3 == 1) {
      const double ex = jsCos(am) * 0.55;
      const double ez = -jsSin(am) * 0.55;
      const V3 m = P(am, r + 0.05, 0);
      out.quad({{V3{m[0] - ex, 3.0, m[2] - ez}, V3{m[0] + ex, 3.0, m[2] + ez}, V3{m[0] + ex, 7.6, m[2] + ez}, V3{m[0] - ex, 7.6, m[2] - ez}}}, {jsSin(am), 0, jsCos(am)}, UVQ, p.glass, FIXED);
    }
  }
  block(out, cx - 5.3, cx + 5.3, 12.5, 20, 0, 10, p.stone);
  // the bell tower over the north side of the choir: plain to 17, the belfry's paired arches, the pyramid roof to 26
  const double tx = -2.2;
  const double tz = 15.6;
  block(out, tx - 2.95, tx + 2.95, tz - 3.1, tz + 3.1, 0, 17.0, p.stone);
  block(out, tx - 3.1, tx + 3.1, tz - 3.25, tz + 3.25, 16.6, 17.0, p.trim);
  block(out, tx - 2.85, tx + 2.85, tz - 3.0, tz + 3.0, 17.0, 22.0, p.stone);
  for (Face f : {Face::mz, Face::pz, Face::mx, Face::px}) {
    const double plane = f == Face::mz ? tz - 3.0 : f == Face::pz ? tz + 3.0 : f == Face::mx ? tx - 2.85 : tx + 2.85;
    const double t = f == Face::mz || f == Face::pz ? tx : tz;
    for (double d : {-1.05, 1.05}) palaces::archOn(out, f, plane, t + d, 17.6, 1.1, 3.4, p.dark);
  }
  block(out, tx - 3.2, tx + 3.2, tz - 3.35, tz + 3.35, 21.8, 22.3, p.trim);
  roof(out, tx - 3.3, tx + 3.3, tz - 3.45, tz + 3.45, 22.3, 3.8, 3.3, 3.45, tile);
  box(out, tx, 26.8, tz, 0.05, 0.7, 0.05, p.dark, FIXED);
  box(out, tx, 27.1, tz, 0.35, 0.05, 0.05, p.dark, FIXED);
  // the west front: the gable of the nave, its round window, the three doors, the aisles' half-gables
  const double zf = -26.6;
  block(out, -4.8, 15.5, zf, -25.6, 0, 7.0, p.stone);
  block(out, cx - 5.6, cx + 5.6, zf, -25.6, 7.0, 12.5, p.stone);
  palaces::pedimentOn(out, Face::mz, zf, cx - 5.9, cx + 5.9, 12.5, 3.8, 0.4, p.trim);
  monuments::roseOn(out, Face::mz, zf, cx, 9.4, 1.2, p.glass, p.trim);
  palaces::archOn(out, Face::mz, zf, cx, 0.2, 2.2, 4.2, p.dark);
  for (double s : {-1.0, 1.0}) palaces::archOn(out, Face::mz, zf, cx + s * 6.2, 0.2, 1.4, 3.2, p.dark);
}

// ---------------------------------------------------------------------------------------------------------------
inline const Rgb& WOOD() { static const Rgb c = hex("#5a3d2b"); return c; }    // :97
inline const Rgb& PLANK() { static const Rgb c = hex("#6b4a33"); return c; }   // :98
inline const Rgb& SAIL() { static const Rgb c = hex("#d9d2c2"); return c; }    // :99

// montmartre.ts:105 A post mill's BODY: the weatherboarded box, its gabled roof, and its four lattice SAILS on the front (-z) about the hub.
inline void postMill(MeshBuilder& out, double w, double d, double y0, double eaves, double hub, double len, double turn) {
  block(out, -w / 2, w / 2, -d / 2, d / 2, y0, eaves, PLANK());
  // the weatherboards: thin dark lines across the sides
  for (double y = y0 + 0.45; y < eaves; y += 0.45) {
    for (double s : {-1.0, 1.0}) box(out, s * (w / 2 + 0.02), y, 0, 0.02, 0.03, d / 2, WOOD(), FIXED);
  }
  roof(out, -w / 2 - 0.3, w / 2 + 0.3, -d / 2 - 0.2, d / 2 + 0.2, eaves, 1.8, w / 2 + 0.3, 0.01, shade(WOOD(), 0.8));
  box(out, 0, y0 + 2.2, -d / 2 - 0.05, 0.25, 0.3, 0.05, hex("#2a2a2a"), FIXED);
  // the windshaft and the cross of the four sails, each a whip with its lattice of bars
  beam(out, {0, hub, -d / 2 + 0.5}, {0, hub + 0.15, -d / 2 - 0.7}, 0.22, WOOD());
  const double zc = -d / 2 - 0.75;
  for (int k = 0; k < 4; k++) {
    const double a = turn + (k * M_PI) / 2;
    const double ux = jsCos(a);
    const double uy = jsSin(a);
    beam(out, {0, hub, zc}, {ux * len, hub + uy * len, zc}, 0.13, WOOD());
    // the lattice: a frame along one side of the whip, from 1.2 m out to the tip
    const double vx = -uy;
    const double vy = ux;
    const double wd = len * 0.24;
    for (double f : {0.18, 1.0}) beam(out, {ux * len * f + vx * wd, hub + uy * len * f + vy * wd, zc}, {ux * len * f, hub + uy * len * f, zc}, 0.05, SAIL());
    beam(out, {ux * len * 0.18 + vx * wd, hub + uy * len * 0.18 + vy * wd, zc}, {ux * len + vx * wd, hub + uy * len + vy * wd, zc}, 0.05, SAIL());
    for (int j = 1; j < 9; j++) {
      const double f = 0.18 + (0.82 * j) / 9;
      beam(out, {ux * len * f, hub + uy * len * f, zc}, {ux * len * f + vx * wd, hub + uy * len * f + vy * wd, zc}, 0.035, SAIL());
    }
  }
}

}  // namespace monuments_montmartre_ts

// montmartre.ts:32
inline void saintPierreMontmartre(MeshBuilder& out, const Fit& fit) {
  monuments::graded(out, fit, monuments_montmartre_ts::SPX, monuments_montmartre_ts::SPZ, [](MeshBuilder& q) { monuments_montmartre_ts::saintPierre(q); });
}

// montmartre.ts:140 THE MOULIN DE LA GALETTE (the Blute-Fin, 1622): a post mill on a timber trestle over the garden, sails to ~19 m.
inline void moulinGalette(MeshBuilder& out, const Fit& fit) {
  using namespace monuments_montmartre_ts;
  monuments::graded(out, fit, 4.1, 4.1, [](MeshBuilder& q) {
    // the trestle: four raking corner posts, braces, a deck at 6 m
    for (const auto& xz : std::vector<std::array<double, 2>>{{-1, -1}, {1, -1}, {-1, 1}, {1, 1}}) beam(q, {xz[0] * 3.6, 0, xz[1] * 3.6}, {xz[0] * 1.6, 6.2, xz[1] * 1.6}, 0.22, WOOD());
    for (double y : {1.8, 4.0}) {
      const double r = 3.6 - (y / 6.2) * 2.0;
      const double segs[4][2][2] = {{{-r, -r}, {r, -r}}, {{r, -r}, {r, r}}, {{r, r}, {-r, r}}, {{-r, r}, {-r, -r}}};
      for (const auto& ab : segs) {
        beam(q, {ab[0][0], y, ab[0][1]}, {ab[1][0], y, ab[1][1]}, 0.1, WOOD());
      }
    }
    block(q, -2.1, 2.1, -2.1, 2.1, 6.0, 6.4, WOOD());
    prism(q, 0, 0, 0, 6.2, 0.35, 8, WOOD(), FIXED);
    // the body on its post, the sails turned a little off the cross, the tail pole and ladder down behind
    postMill(q, 3.4, 4.6, 6.4, 11.6, 10.4, 8.6, 0.35);
    beam(q, {0, 7.0, 2.3}, {0, 1.0, 6.2}, 0.12, WOOD());
    for (int k = 0; k < 9; k++) beam(q, {-0.4, 7.0 - k * 0.65, 2.4 + k * 0.42}, {0.4, 7.0 - k * 0.65, 2.4 + k * 0.42}, 0.04, WOOD());
  });
}

// montmartre.ts:165 THE MOULIN RADET (1717): a smaller post mill standing on the restaurant's roof, on a 4 m base.
inline void moulinRadet(MeshBuilder& out, const Fit& fit) {
  using namespace monuments_montmartre_ts;
  monuments::graded(out, fit, 2.8, 2.8, [](MeshBuilder& q) {
    const Rgb stone = hex("#cfc6b4");
    block(q, -2.6, 2.6, -2.6, 2.6, 0, 4.4, stone);
    block(q, -2.8, 2.8, -2.8, 2.8, 4.4, 4.7, shade(stone, 0.9));
    prism(q, 0, 0, 4.7, 6.2, 0.6, 8, WOOD(), FIXED, 0.35);
    postMill(q, 3.0, 4.0, 6.2, 10.6, 9.4, 6.4, 0.6);
  });
}

}  // namespace geo
