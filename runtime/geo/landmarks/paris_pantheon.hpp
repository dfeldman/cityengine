// landmarks/paris/monuments/pantheon.ts — the Pantheon (portico, Greek cross, dome). Line-by-line; `// pantheon.ts:N`.
// The inscription on the frieze is a `signText` (a sign: no geometry here).
#pragma once
#include "paris_monuments_common.hpp"

namespace geo {
namespace pantheon_ts {
using namespace palaces;
using monuments::archesOn;
using monuments::band;
using monuments::colOpts;
using monuments::domeOf;
using monuments::figure;
using monuments::peristyle;
using monuments::quarter;
using monuments::ring;
using monuments::roundBalustrade;
using monuments::walls;

constexpr double HX = 42.5;   // pantheon.ts:10 the design footprint: OSM way 16407465's box turned to the church's axis
constexpr double HZ = 56.1;

// :18 The plan, OSM way 16407465 in this frame, simplified to 30 cm.
inline const Ring PLAN = ring({
  20.8, -56.1, 20.8, -40.6, 17.2, -40.6, 17.2, -34.6, 18.9, -34.6, 19.0, -30.9, 18.5, -30.8, 18.5, -28.9, 17.9, -28.9,
  18.0, -15.7, 20.8, -13.0, 33.8, -13.0, 33.8, -13.5, 35.8, -13.5, 35.8, -14.1, 39.4, -14.1, 39.5, -5.2, 42.3, -5.2,
  42.5, 15.0, 39.6, 15.0, 39.6, 23.9, 36.0, 23.9, 36.0, 23.2, 34.1, 23.2, 34.0, 22.8, 20.7, 22.7, 18.0, 25.5, 18.0, 38.7,
  25.8, 38.7, 25.8, 48.5, 16.4, 48.5, 16.2, 56.1, -16.3, 56.0, -16.2, 48.4, -25.6, 48.4, -25.6, 38.6, -18.0, 38.6,
  -18.0, 25.5, -20.9, 22.6, -34.0, 22.7, -34.0, 23.1, -35.9, 23.1, -35.9, 23.7, -39.6, 23.7, -39.7, 14.9, -42.5, 14.8,
  -42.3, -5.4, -39.6, -5.3, -39.6, -14.2, -36.0, -14.2, -36.0, -13.6, -34.1, -13.6, -34.0, -13.0, -20.9, -13.1,
  -18.1, -15.8, -18.2, -29.0, -18.7, -29.0, -18.7, -30.8, -19.3, -30.9, -19.3, -34.6, -17.5, -34.6, -17.5, -40.2,
  -21.2, -40.2, -21.2, -56.1,
});
// :29 the body without the portico's platform: the plan from the portico's back wall (z -40.6) on
inline const Ring BODY = [] { Ring r; for (const P2& p : PLAN) if (p.z > -40.7) r.push_back({p.x, p.z}); return r; }();

inline const Rgb STONE{0.87, 0.83, 0.74};   // :58
inline const Rgb TRIM = shade(STONE, 1.05);
inline const Rgb DEEP = shade(STONE, 0.84);
inline const Rgb LEAD{0.56, 0.6, 0.61};
inline const Rgb DARK{0.18, 0.17, 0.16};
inline const Rgb GLASS{0.24, 0.25, 0.27};

// :101 The frieze of garlands under the cornice: a swag every 3.5 m along each long wall.
inline void garlands(MeshBuilder& out) {
  struct G { double plane, t0, t1, s; char axis; };
  static const G faces[12] = {
    // [plane, t0, t1, outward sign, axis the plane is perpendicular to]
    {-40.6, -17, 17, -1, 'z'}, {56.0, -16, 16, 1, 'z'}, {17.6, -40, -16, 1, 'x'}, {-18.1, -40, -16, -1, 'x'},
    {39.6, -14, 23.5, 1, 'x'}, {-39.6, -14, 23.5, -1, 'x'}, {-13.0, 21, 39, -1, 'z'}, {-13.0, -39, -21, -1, 'z'},
    {22.7, 21, 39, 1, 'z'}, {22.7, -39, -21, 1, 'z'}, {18.0, 25.5, 38.6, 1, 'x'}, {-18.0, 25.5, 38.6, -1, 'x'},
  };
  for (const G& g : faces) {
    const double n = std::max(1.0, jsRound((g.t1 - g.t0) / 3.5));
    for (int i = 0; i < n; i++) {
      const double t = g.t0 + ((g.t1 - g.t0) * (i + 0.5)) / n;
      if (g.axis == 'z') box(out, t, 20.4, g.plane + g.s * 0.2, 1.1, 0.35, 0.12, TRIM, FIXED);
      else box(out, g.plane + g.s * 0.2, 20.4, t, 0.12, 0.35, 1.1, TRIM, FIXED);
    }
  }
}

// :122 The portico: the stepped platform, the columns, the entablature, the pediment and its relief, the coffered roof back to the wall.
inline void portico(MeshBuilder& out) {
  const double zf = -55.6;
  // the steps across the whole front and the platform
  for (int k = 0; k < 6; k++) block(out, -21.2, 20.8, -56.1 + k * 0.42, -40.6, 0, 0.3 * (k + 1), k % 2 ? STONE : TRIM);
  // the columns: OSM's sixteen free-standing, symmetric about the axis, and six engaged on the wall behind
  std::vector<std::array<double, 2>> cols;                                           // :127
  for (double x : {3.55, 10.3, 16.65}) { cols.push_back({x, -54.8}); cols.push_back({-x, -54.8}); }
  for (double x : {10.3, 16.65, 19.55}) { cols.push_back({x, -51.7}); cols.push_back({-x, -51.7}); }
  for (double x : {16.85, 19.6}) { cols.push_back({x, -46.0}); cols.push_back({-x, -46.0}); }
  for (const auto& xz : cols) classicalColumn(out, xz[0], xz[1], 1.8, 21.0, 0.95, STONE, colOpts(ColumnOrder::corinthian, ColumnTier::near, M_PI, std::nullopt, TRIM));
  for (double x : {3.55, 10.3, 16.65}) for (double s : {-1.0, 1.0}) {
    classicalColumn(out, s * x, -41.2, 1.8, 21.0, 0.85, STONE, colOpts(ColumnOrder::corinthian, ColumnTier::mid, M_PI, std::nullopt, TRIM));
  }
  // the great tricolore, hung in the portico from the entablature
  struct Flag { double x0, x1; Rgb c; };
  for (const Flag& f : {Flag{-4.5, -1.5, {0.05, 0.18, 0.5}}, Flag{-1.5, 1.5, {0.95, 0.95, 0.93}}, Flag{1.5, 4.5, {0.82, 0.12, 0.14}}}) {   // :137
    block(out, f.x0, f.x1, -47.05, -46.95, 6.5, 20.8, f.c);
  }
  // the door in the wall behind, bronze
  rectOn(out, Face::mz, -40.6, -2.6, 2.6, 1.8, 10.5, {0.28, 0.24, 0.18}, 0.1);
  // the entablature: architrave, the frieze with the inscription, the cornice
  block(out, -21.0, 20.8, zf, -40.6, 21.0, 22.4, TRIM);                              // :143
  block(out, -21.0, 20.8, zf + 0.1, -40.6, 22.4, 23.9, STONE);
  block(out, -21.6, 21.4, zf - 0.5, -40.6, 23.9, 25.0, TRIM);
  // the pediment, the relief in its tympanum, the roof behind it back to the body
  pedimentOn(out, Face::mz, zf - 0.5, -21.6, 21.4, 25.0, 7.4, 1.0, STONE);
  pedimentOn(out, Face::mz, zf - 0.5, -18.5, 18.3, 25.6, 5.9, 1.15, shade(STONE, 0.82));
  // the relief: La Patrie with her arms spread in the middle, the great men crowding either side
  figure(out, -0.1, 25.7, zf - 1.8, 4.6, TRIM);                                      // :151
  for (int i = 1; i <= 7; i++) {
    for (double s : {-1.0, 1.0}) {
      const double h = 3.6 - i * 0.42;
      figure(out, -0.1 + s * (1.4 + i * 2.0), 25.7, zf - 1.75 - (i % 2) * 0.15, h, TRIM);
    }
  }
  roof(out, -21.6, 21.4, zf - 0.5, -40.6, 25.0, 7.4, 21.5, 0, LEAD);
}

// :165 The dome at (cx, cz): the square base from the roofs to 35, the stylobate, the drum within its ring of thirty-two columns, the lantern.
inline void dome(MeshBuilder& out, double cx, double cz) {
  // the square base, its corners cut, from the roofs to 35
  block(out, cx - 20, cx + 20, cz - 14, cz + 14, 24, 35, STONE);
  block(out, cx - 14, cx + 14, cz - 20, cz + 20, 24, 35, STONE);
  block(out, cx - 20.4, cx + 20.4, cz - 14.4, cz + 14.4, 34.2, 35.0, TRIM);
  block(out, cx - 14.4, cx + 14.4, cz - 20.4, cz + 20.4, 34.2, 35.0, TRIM);
  // the stylobate, the drum and its windows behind the colonnade
  prism(out, cx, cz, 35.0, 37.0, 17.6, 32, TRIM, FIXED);                             // :172
  prism(out, cx, cz, 37.0, 48.0, 13.8, 32, STONE, FIXED);
  for (int i = 0; i < 16; i++) {
    const double a = (((double)i + 0.5) / 16) * M_PI * 2 + M_PI / 32;
    box(out, cx + jsSin(a) * 13.85, 42.2, cz + jsCos(a) * 13.85, std::fabs(jsCos(a)) * 0.9 + 0.08, 3.1, std::fabs(jsSin(a)) * 0.9 + 0.08, GLASS, FIXED);
  }
  peristyle(out, cx, cz, 16.3, 37.0, 47.8, 32, 0.6, STONE, ColumnTier::mid);
  // the entablature over the columns, the balustrade on it
  prism(out, cx, cz, 47.8, 49.4, 17.3, 32, TRIM, FIXED);
  roundBalustrade(out, cx, cz, 16.9, 49.4, TRIM, 1.2, 40);
  // the attic: a plain drum with its windows, a cornice
  prism(out, cx, cz, 49.4, 59.8, 14.3, 32, STONE, FIXED);                            // :183
  for (int i = 0; i < 16; i++) {
    const double a = (((double)i + 0.5) / 16) * M_PI * 2;
    box(out, cx + jsSin(a) * 14.35, 54.5, cz + jsCos(a) * 14.35, std::fabs(jsCos(a)) * 0.8 + 0.08, 1.9, std::fabs(jsSin(a)) * 0.8 + 0.08, GLASS, FIXED);
  }
  prism(out, cx, cz, 59.0, 60.2, 14.9, 32, TRIM, FIXED);
  // the dome: lead, nearly a half-sphere, its ribs
  { monuments::DomeOpts d; d.sides = 32; d.steps = 10; d.ribs = 16; d.rib = shade(LEAD, 1.12); domeOf(out, cx, cz, 60.2, 13.2, 14.3, LEAD, quarter, d); }
  // the lantern: a round temple of columns on a ring, its little dome, the cross
  prism(out, cx, cz, 74.2, 75.0, 3.4, 16, TRIM, FIXED);                              // :192
  prism(out, cx, cz, 75.0, 79.6, 2.2, 16, STONE, FIXED);
  for (int i = 0; i < 12; i++) {
    const double a = ((double)i / 12) * M_PI * 2;
    prism(out, cx + jsSin(a) * 2.9, cz + jsCos(a) * 2.9, 75.0, 79.4, 0.2, 6, STONE, FIXED);
  }
  prism(out, cx, cz, 79.4, 80.2, 3.25, 16, TRIM, FIXED);
  { monuments::DomeOpts d; d.sides = 16; d.steps = 5; domeOf(out, cx, cz, 80.2, 2.6, 1.6, LEAD, quarter, d); }
  box(out, cx, 82.3, cz, 0.12, 0.7, 0.12, LEAD, FIXED);
  box(out, cx, 82.5, cz, 0.45, 0.1, 0.1, LEAD, FIXED);
}

// :65
inline void draw(MeshBuilder& out) {
  // ---- the cross: blind walls to 23.8, the frieze of garlands, the cornice, a plain parapet to 26.6
  walls(out, BODY, 0, 23.8, STONE);
  band(out, BODY, 0, 1.6, 0.4, DEEP);                                                // the plinth
  band(out, BODY, 19.6, 1.9, 0.12, TRIM);                                            // the frieze
  garlands(out);
  band(out, BODY, 21.5, 1.3, 0.75, TRIM);                                            // the cornice
  walls(out, BODY, 23.8, 26.6, TRIM);
  band(out, BODY, 26.2, 0.4, 0.2, TRIM);
  // the blind windows Quatremere walled up: tall panels sunk a shade darker into every long wall
  archesOn(out, BODY, 5.5, 3.2, 10.5, 11, shade(STONE, 0.93), 9);
  // the leads behind the parapet, and the low hipped roofs over the arms (OSM: 23.8 -> 32.4)
  block(out, -39, 39, -13, 22.5, 23.6, 24.2, LEAD);
  block(out, -17.5, 17.5, -40.2, 48, 23.6, 24.2, LEAD);
  roof(out, -12.4, 12.4, -40.2, 48.8, 24.2, 8.2, 12.4, 6, LEAD);
  roof(out, -35, 35, -6.8, 17, 24.2, 8.2, 6, 11.9, LEAD);
  // the transept's porches: a pediment on each, a door
  for (double s : {-1.0, 1.0}) {                                                     // :82
    const F f = s < 0 ? Face::mx : Face::px;
    const double plane = s * 42.4;
    block(out, std::min(s * 39.5, plane), std::max(s * 39.5, plane), -5.3, 14.9, 23.8, 25.7, TRIM);
    pedimentOn(out, f, plane, -5.3, 14.9, 25.7, 4.2, 0.4, TRIM);
    rectOn(out, f, plane, 1.5, 8.1, 0, 7.5, DARK, 0.08);
  }
  // the two little towers at the east corners, and the low sacristy behind the choir
  for (double s : {-1.0, 1.0}) {                                                     // :90
    block(out, s > 0 ? 17.6 : -25.8, s > 0 ? 25.8 : -17.6, 38.6, 48.5, 23.8, 26.3, STONE);
    roof(out, s > 0 ? 17.4 : -26.0, s > 0 ? 26.0 : -17.4, 38.4, 48.7, 26.3, 1.0, 4.3, 5.1, LEAD);
  }
  pedimentOn(out, Face::pz, 48.5, -9.6, 9.6, 23.8, 4.6, 0.5, TRIM);

  portico(out);
  dome(out, -0.3, 5.2);
}

}  // namespace pantheon_ts

// pantheon.ts:50
inline void pantheonFull(MeshBuilder& out, const Fit& fit) {
  using namespace pantheon_ts;
  palaces::fitted(out, fit, HX, HZ, [](MeshBuilder& q) { draw(q); });
  // the inscription on the frieze: a sign, which `fitted` does not carry over, so placed here at the fitted scale
  const double sx = fit.hx > 0 ? fit.hx / HX : 1;
  const double sz = fit.hz > 0 ? fit.hz / HZ : 1;
  signText(out, "AUX GRANDS HOMMES LA PATRIE RECONNAISSANTE", -0.1 * sx, 23.15, (-55.6 + 0.04) * sz, 0.85, {0.3, 0.27, 0.22}, M_PI);
}

}  // namespace geo
