// landmarks/paris/palaces/maison-radio.ts — maisonRadio (la Maison de la Radio: the round ring, the court studios, the square tower).
// Line-by-line; `// maison-radio.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"

namespace geo {
namespace maison_radio_ts {

// maison-radio.ts:7-17
constexpr double FIXED_ = 0;
constexpr double VD = 0.07;  // maison-radio.ts:90 D
constexpr double HX = 76.35;
constexpr double HZ = 80.75;
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
inline const Rgb PALE = hex("#d2d4d2");
inline const Rgb PANEL = hex("#bfc1bf");
inline const Rgb RIBBON = hex("#3c4750");
inline const Rgb DARK = hex("#2a2d33");

// maison-radio.ts:20-45 The building's parts as OSM draws them, in the model's frame.
inline Ring DOME() { return palaces::pts({8.8, -30.5, 7.2, -34.1, 7.8, -48.0, 11.0, -59.5, 16.1, -65.3, 20.0, -66.1, 31.8, -62.1, 41.0, -57.1, 46.6, -52.1, 47.4, -47.6, 43.5, -38.9, 28.9, -23.5, 25.2, -22.9, 16.6, -25.2}); }
inline Ring TOWERMID() { return palaces::pts({-7.5, 45.7, -7.6, 13.6, 6.1, 13.5, 6.1, 45.7}); }
inline std::vector<Ring> BRIDGE() {
  using palaces::pts;
  return {
    pts({-54.2, 33.7, -55.3, 31.3, -23.3, 16.2, -22.2, 18.6}),
    pts({-48.4, -26.7, -46.8, -28.8, -18.6, -7.8, -20.1, -5.7}),
    pts({21.1, 19.0, 22.4, 16.5, 55.4, 32.7, 54.1, 35.2}),
    pts({20.5, -5.6, 18.8, -7.9, 48.6, -29.6, 50.0, -27.1}),
  };
}
inline Ring INNER() { return palaces::pts({-10.0, 13.9, -12.5, 9.4, -13.0, 4.5, -8.8, -3.2, -0.9, -6.1, 3.5, -5.2, 7.9, -2.0, 10.1, 1.6, 10.9, 7.3, 7.2, 14.5, 7.2, 12.6, -8.4, 12.6, -8.4, 14.7}); }
inline Ring TOWER() { return palaces::pts({-8.4, 46.9, -8.4, 12.6, 7.2, 12.6, 7.2, 46.9}); }
inline Ring TOWERTOP() { return palaces::pts({-8.4, 46.9, -8.4, 12.6, 7.2, 12.6, 7.2, 46.9}); }
inline std::vector<Ring> PYLON() {
  using palaces::pts;
  return {
    pts({-76.3, -37.3, -70.5, -46.0, -62.3, -40.2, -63.6, -38.5, -58.2, -34.9, -61.1, -30.7, -66.7, -34.4, -68.2, -32.3}),
    pts({61.6, -29.3, 58.7, -33.6, 64.2, -37.4, 62.6, -39.9, 70.3, -45.7, 76.3, -36.7, 68.1, -31.0, 66.9, -33.1}),
  };
}
inline Ring CORE() { return palaces::pts({-17.8, 24.2, -23.3, 16.2, -24.6, 7.7, -22.9, -0.7, -16.7, -10.0, -9.9, -14.9, -1.7, -17.0, 6.7, -16.1, 16.0, -11.0, 22.1, -2.5, 24.2, 8.0, 22.4, 16.5, 16.5, 24.8, 9.1, 29.5, 7.2, 26.1, 7.2, 14.5, 10.5, 9.0, 10.7, 3.5, 6.1, -3.7, -0.9, -6.1, -8.8, -3.2, -12.4, 2.2, -12.5, 9.4, -8.4, 14.7, -8.4, 25.5, -10.3, 28.9}); }
inline std::vector<Ring> COURT() {
  using palaces::pts;
  return {
    pts({-38.1, 55.6, -51.0, 40.0, -56.5, 28.2, -59.2, 16.4, -59.5, 5.2, -57.7, -7.1, -52.9, -19.7, -48.4, -26.7, -28.9, -12.3, -32.8, -5.3, -35.2, 3.3, -35.1, 14.1, -32.3, 23.4, -22.2, 34.8, -8.4, 40.8, -8.7, 68.2, -26.6, 62.7}),
    pts({6.7, 68.3, 7.2, 41.4, 17.3, 37.8, 24.1, 32.8, 29.6, 26.4, 33.5, 17.7, 35.1, 9.4, 34.6, 0.9, 29.3, -12.1, 50.0, -27.1, 56.5, -14.4, 60.8, 5.7, 60.0, 18.4, 56.6, 30.0, 50.4, 41.8, 36.2, 56.2, 25.1, 62.9}),
  };
}
inline Ring OUTER() { return palaces::pts({-49.3, 61.6, -56.2, 54.4, -64.6, 42.1, -68.8, 33.0, -72.6, 18.5, -73.5, 3.6, -72.4, -6.3, -68.2, -20.7, -63.8, -29.6, -68.2, -32.3, -66.7, -34.4, -61.1, -30.7, -58.2, -34.9, -63.6, -38.5, -62.3, -40.2, -46.8, -28.8, -55.9, -12.8, -59.5, 5.2, -58.0, 22.6, -51.0, 40.0, -43.3, 50.6, -33.2, 59.3, -15.5, 66.7, 1.2, 68.7, 12.9, 67.2, 30.9, 59.8, 45.7, 47.4, 52.6, 38.1, 58.1, 25.9, 61.0, 11.7, 60.8, 5.7, 56.5, -14.4, 48.6, -29.6, 62.6, -39.9, 64.2, -37.4, 58.7, -33.6, 61.6, -29.3, 66.9, -33.1, 68.1, -31.0, 64.4, -28.3, 72.1, -7.6, 73.5, 2.3, 73.0, 17.3, 71.0, 27.0, 65.5, 40.9, 57.4, 53.4, 50.6, 60.7, 38.8, 69.8, 25.3, 76.3, 10.9, 80.0, -0.7, 80.8, -14.0, 79.3, -28.3, 75.0, -37.2, 70.5}); }
inline Ring SPOKE() { return palaces::pts({-4.6, -27.6, -3.5, -62.0, 7.4, -61.9, 6.7, -27.2}); }
inline Ring RIVER() { return palaces::pts({-70.5, -46.0, -57.2, -60.1, -38.1, -72.4, -16.3, -79.5, 4.0, -80.8, 23.3, -77.7, 39.3, -71.5, 58.3, -58.7, 70.3, -45.7, 61.0, -38.7, 54.0, -46.6, 24.9, -17.5, 17.3, -23.3, 6.7, -27.2, 7.4, -61.9, -3.5, -62.0, -4.6, -27.6, -15.5, -24.2, -24.6, -17.5, -53.9, -47.2, -60.8, -39.2}); }
inline Ring S104() { return palaces::pts({-24.6, -17.5, -53.9, -47.2, -47.0, -53.3, -30.8, -62.6, -16.4, -67.7, -3.9, -69.7, -4.6, -27.6, -15.5, -24.2}); }
inline Ring AUD() { return palaces::pts({6.7, -27.2, 7.9, -70.0, 16.1, -68.6, 34.2, -61.7, 44.4, -55.5, 54.0, -46.6, 24.9, -17.5, 17.3, -23.3}); }
inline Ring BAR() { return palaces::pts({-15.1, -70.3, -16.3, -79.5, 4.0, -80.8, 21.0, -78.3, 19.0, -69.2, 7.9, -71.3, 7.4, -61.9, -3.5, -62.0, -4.0, -71.9}); }

// maison-radio.ts:78 the options of volume
struct VolOpts { Rgb c; int floors = 0; double base = 0; bool band = false; std::optional<Rgb> ribbon; };

// maison-radio.ts:78 A plan up from y0 to y1: its walls, its ribbon of window to each floor, a pale band at its head, the roof over it.
inline void volume(MeshBuilder& out, const Ring& ring, double y0, double y1, const VolOpts& o) {
  double area = 0;
  const int n = (int)ring.size();
  for (int i = 0; i < n; i++) area += ring[i].x * ring[(i + 1) % n].z - ring[(i + 1) % n].x * ring[i].z;
  const double s = area > 0 ? 1 : -1;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % n];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.01) continue;
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const double nx = tz * s;
    const double nz = -tx * s;
    const V3 N{nx, 0, nz};
    out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}}}, N, UV, o.c, FIXED_);
    if (!o.floors || L < 2.4) continue;
    const double base = o.base;
    const double fh = (y1 - y0 - base - (o.band ? 0.8 : 0.4)) / o.floors;
    const double D = VD;
    auto Q = [&](double u0, double u1, double y2, double y3, const Rgb& c, double d = VD) {
      auto A = [&](double u, double y) -> V3 { return {a.x + tx * u + nx * d, y, a.z + tz * u + nz * d}; };
      out.quad({{A(u0, y2), A(u1, y2), A(u1, y3), A(u0, y3)}}, N, UV, c, FIXED_);
    };
    const Rgb ribbon = o.ribbon ? *o.ribbon : RIBBON;
    if (base > 0 && y0 == 0) Q(0, L, 0.3, base - 0.3, shade(ribbon, 0.85));
    for (int f = 0; f < o.floors; f++) {
      const double y = y0 + base + f * fh;
      Q(0.1, L - 0.1, y + fh * 0.36, y + fh * 0.88, ribbon);
    }
    // maison-radio.ts:107-113 the mullions up the ribbons
    if (L > 5) {
      const int m = (int)jsRound(L / 3.4);
      for (int k = 0; k <= m; k++) {
        const double u = (L * k) / m;
        Q(jsMax(0, u - 0.09), jsMin(L, u + 0.09), y0 + base, y1 - 0.6, PANEL, VD + 0.04);
      }
    }
  }
  const bool dark = o.c == DARK;
  palaces::slab(out, ring, y1 - 0.05, y1, dark ? shade(DARK, 1.2) : hex("#9a9c9a"));
  if (o.band) {
    for (int i = 0; i < n; i++) {
      const P2 a = ring[i];
      const P2 b = ring[(i + 1) % n];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      if (L < 2.4) continue;
      const double tx = (b.x - a.x) / L;
      const double tz = (b.z - a.z) / L;
      const double nx = tz * s;
      const double nz = -tx * s;
      const double d = 0.16;
      out.quad({{{a.x + nx * d, y1 - 0.7, a.z + nz * d}, {b.x + nx * d, y1 - 0.7, b.z + nz * d}, {b.x + nx * d, y1, b.z + nz * d}, {a.x + nx * d, y1, a.z + nz * d}}},
               {nx, 0, nz}, UV, shade(PALE, 1.04), FIXED_);
    }
  }
}

// maison-radio.ts:131 A slab drawn a little in from its plan: the auditorium's dome, its rise under the roof's lip.
inline void slabInset(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& c) {
  double sx = 0, sz = 0;
  for (const P2& p : ring) sx = sx + p.x;
  for (const P2& p : ring) sz = sz + p.z;
  const double cx = sx / ring.size();
  const double cz = sz / ring.size();
  Ring r2;
  for (const P2& p : ring) r2.push_back({cx + (p.x - cx) * 0.78, cz + (p.z - cz) * 0.78});
  palaces::slab(out, r2, y0, y1, c);
}

// maison-radio.ts:140 the tower stands on the ground
constexpr double TOWER_FOOT = 0;
// maison-radio.ts:141 The tower: pale, ribboned, finned, its open storey at 62-65 m and its flat hat over that.
inline void tower(MeshBuilder& out) {
  using palaces::rectOn;
  const double x0 = -8.4;
  const double x1 = 7.2;
  const double z0 = 12.6;
  const double z1 = 46.9;
  volume(out, TOWER(), TOWER_FOOT, 62, VolOpts{PALE, 17, 3.6, false, hex("#4a5660")});
  for (double z = z0 + 1.2; z < z1 - 0.6; z += 2.4) {
    rectOn(out, Face::mx, x0, z - 0.08, z + 0.08, TOWER_FOOT, 62, shade(PALE, 1.03), 0.1);
    rectOn(out, Face::px, x1, z - 0.08, z + 0.08, TOWER_FOOT, 62, shade(PALE, 1.03), 0.1);
  }
  for (double x = x0 + 1.2; x < x1 - 0.6; x += 2.4) {
    rectOn(out, Face::mz, z0, x - 0.08, x + 0.08, TOWER_FOOT, 62, shade(PALE, 1.03), 0.1);
    rectOn(out, Face::pz, z1, x - 0.08, x + 0.08, TOWER_FOOT, 62, shade(PALE, 1.03), 0.1);
  }
  volume(out, TOWERMID(), 62, 65, VolOpts{DARK});
  volume(out, TOWERTOP(), 65, 68, VolOpts{PALE});
}

// maison-radio.ts:163 The dark band's sign, to the river, and the great lit panel on the river-side pylon.
inline void sign(MeshBuilder& out) {
  const Rgb white{0.95, 0.95, 0.93};
  const double y = 20.75;
  palaces::lettersOn(out, Face::mz, -81.1, 2, y, "RADIOFRANCE", palaces::LetterOpts{1.5, white, 0.62, 0.24, 0.2, std::nullopt, 0});
  auto A = [&](double u, double yy, double d) -> V3 { return {63.2 + 0.8 * u - 0.6 * d, yy, -40.4 - 0.6 * u - 0.8 * d}; };
  out.quad({{A(0, 12, 0.1), A(8, 12, 0.1), A(8, 31, 0.1), A(0, 31, 0.1)}}, {-0.6, 0, -0.8}, UV, hex("#a82c38"), FIXED_);
  out.quad({{A(1, 15, 0.14), A(7, 15, 0.14), A(7, 25, 0.14), A(1, 25, 0.14)}}, {-0.6, 0, -0.8}, UV, hex("#e7e2d3"), FIXED_);
}

// maison-radio.ts:58 draw
inline void draw(MeshBuilder& out) {
  // maison-radio.ts:59-61 the ring and its river half
  volume(out, OUTER(), 0, 31, VolOpts{PALE, 9, 3.6, true});
  volume(out, RIVER(), 0, 20, VolOpts{PALE, 5, 3.6, true});
  volume(out, BAR(), 20, 23, VolOpts{DARK});
  // maison-radio.ts:63 the two dark pylons
  for (const Ring& r : PYLON()) volume(out, r, 0, 34, VolOpts{DARK, 9, 3.6, false, shade(DARK, 1.5)});
  // maison-radio.ts:65-72 the courts
  for (const Ring& r : COURT()) volume(out, r, 0, 10, VolOpts{PANEL, 2, 3});
  volume(out, AUD(), 0, 15, VolOpts{PANEL});
  volume(out, S104(), 0, 15, VolOpts{PANEL});
  volume(out, SPOKE(), 0, 15, VolOpts{PALE, 3, 3});
  palaces::slab(out, DOME(), 15, 15.6, shade(PANEL, 1.04));
  slabInset(out, DOME(), 15.6, 17, shade(PANEL, 1.08));
  for (const Ring& r : BRIDGE()) volume(out, r, 15, 18, VolOpts{PANEL});
  // maison-radio.ts:73-77 the core and the tower
  volume(out, CORE(), 0, 24, VolOpts{PALE, 6, 3.6});
  volume(out, INNER(), 0, 24, VolOpts{PANEL});
  tower(out);
  sign(out);
}

}  // namespace maison_radio_ts

// maison-radio.ts:54 maisonRadio
inline void maisonRadio(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, maison_radio_ts::HX, maison_radio_ts::HZ, [](MeshBuilder& q) { maison_radio_ts::draw(q); });
}

}  // namespace geo
