// lmT29: paris/museums/{mairie-11e,12e,13e,18e,19e,20e}.ts. `// file.ts:N` tags. Names in geo::lmt29. The sign() calls are documented no-ops (signs side channel).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "signage.hpp"
#include "paris_lmt6_museums2.hpp"

namespace geo {
namespace lmt29 {

namespace mairies_ts {
// civic.ts:69
inline void stack(MeshBuilder& out, double x, double z, double y0, double y1, double hw, double hd, const Rgb& c, const Rgb& pot) {
  const std::array<V2, 4>& UV = lmt6::mciv_ts::UV;
  out.quad({{V3{x - hw, y0, z - hd}, V3{x + hw, y0, z - hd}, V3{x + hw, y1, z - hd}, V3{x - hw, y1, z - hd}}}, {0, 0, -1}, UV, c, 0);
  out.quad({{V3{x + hw, y0, z + hd}, V3{x - hw, y0, z + hd}, V3{x - hw, y1, z + hd}, V3{x + hw, y1, z + hd}}}, {0, 0, 1}, UV, c, 0);
  out.quad({{V3{x - hw, y0, z + hd}, V3{x - hw, y0, z - hd}, V3{x - hw, y1, z - hd}, V3{x - hw, y1, z + hd}}}, {-1, 0, 0}, UV, c, 0);
  out.quad({{V3{x + hw, y0, z - hd}, V3{x + hw, y0, z + hd}, V3{x + hw, y1, z + hd}, V3{x + hw, y1, z - hd}}}, {1, 0, 0}, UV, c, 0);
  out.quad({{V3{x - hw, y1, z - hd}, V3{x + hw, y1, z - hd}, V3{x + hw, y1, z + hd}, V3{x - hw, y1, z + hd}}}, {0, 1, 0}, UV, c, 0);
  for (double s : {-0.5, 0.5}) prism(out, x + s * hw, z, y1, y1 + 0.5, 0.14, 6, pot, 0, 0.11);
}
// mairie-11e.ts:131 a stepped stand-in for a pediment: three slabs narrowing upward
inline void ped(MeshBuilder& out, double plane, double t0, double t1, double y0, double h, double d, const Rgb& c) {
  using namespace palaces;
  const int n = 3;
  for (int i = 0; i < n; i++) {
    const double m = ((t1 - t0) / 2) * ((double)i / n) * 0.9;
    slabOn(out, Face::mz, plane, t0 + m, t1 - m, y0 + (h * i) / n, y0 + (h * (i + 1)) / n, d, c);
  }
}
}  // namespace mairies_ts

// mairie-11e.ts:41
inline void mairie11e(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  using mairies_ts::stack; using mairies_ts::ped;
  using lmt6::mciv_ts::rustic; using lmt6::mciv_ts::bands;
  static const Ring OUTER = pts({24.5, 25.3, 19.8, 1.1, 14.3, -27.4, 8.1, -27.3, 8.1, -27.9, 0.8, -27.9, -7.9, -27.9, -7.9, -27.3, -13.8, -27.3, -14.1, -27.4, -17.5, -11.0, -17.3, -11.0, -19.3, -1.1, -19.4, -1.1, -19.6, -0.2, -19.5, -0.2, -19.7, 1.2, -20.0, 2.7, -20.2, 2.6, -20.3, 3.6, -20.2, 3.6, -22.0, 13.5, -22.1, 13.5, -23.5, 19.8, -24.5, 25.3, -24.3, 25.3, -22.4, 27.7, -22.4, 27.9, -21.4, 27.8, -21.4, 27.7, -14.9, 27.7, -14.9, 27.9, -14.0, 27.9, -14.0, 27.7, -2.5, 27.7, -2.5, 27.9, -1.5, 27.9, -1.5, 27.8, -0.0, 27.8, 1.6, 27.7, 1.6, 27.9, 2.5, 27.9, 2.5, 27.8, 14.0, 27.8, 14.0, 27.9, 14.5, 27.9, 14.9, 27.9, 14.9, 27.8, 21.4, 27.6, 21.4, 27.8, 22.4, 27.8, 22.4, 27.7, 24.3, 25.3});
  static const Ring COURT0 = pts({14.4, 14.5, 14.1, 14.9, 2.5, 14.9, 2.3, 14.8, 1.5, 14.8, 1.3, 15.0, -1.8, 14.9, -1.9, 14.8, -2.7, 14.8, -2.7, 15.0, -13.9, 15.0, -14.2, 14.9, -14.2, 14.6, -9.8, -9.0, -9.5, -9.3, -9.2, -9.5, -8.8, -9.5, -6.3, -9.5, -6.3, -9.1, -6.1, -9.1, -6.1, -5.6, -6.3, -5.3, -6.3, -4.6, -5.3, -4.5, -5.2, -4.8, -2.3, -4.8, -2.3, -4.6, -1.6, -4.6, -1.6, -4.8, 1.7, -4.8, 1.7, -4.6, 2.5, -4.6, 2.5, -4.7, 5.5, -4.8, 5.6, -4.6, 6.3, -4.6, 6.4, -5.4, 6.2, -5.4, 6.2, -9.2, 6.4, -9.2, 6.4, -9.6, 9.6, -9.6, 9.9, -9.2});
  const double HX = 24.5, HZ = 27.9;
  const double E = 16.4, RISE = 5, ATTIC = 17.1, F = -27.3, PF = -27.9, XW = 14.2;  // mairie-11e.ts:28
  fitted(out, fit, HX, HZ, [&](MeshBuilder& o) {  // mairie-11e.ts:42
    Pal p = palette("#cdbf9f", "#4a5058");  // mairie-11e.ts:48
    const Rgb stone = hex("#d6c9a8");
    p.trim = stone;
    p.deep = shade(stone, 0.86);
    ExtrudeOpts eo; eo.eaves = E; eo.bay = 3.6; eo.win = 1.4; eo.rise = RISE; eo.inset = 4; eo.dormers = false; eo.frames = false;
    eo.storeys = {palaces::Storey{0, 3, false, 1.8}};
    extrude(o, {OUTER, COURT0}, p, eo);  // mairie-11e.ts:53
    rustic(o, OUTER, 0.4, 6.4, 0.8, stone, 5);
    bands(o, OUTER, {6.6}, 0.5, 0.18, stone, 5);
    bands(o, OUTER, {E - 1}, 1.0, 0.3, stone, 5);
    const double f = PF;  // mairie-11e.ts:60
    block(o, -XW, XW, F - 0.3, F + 0.4, 0, E, stone);
    block(o, -7.9, 8.1, PF, F, 0, E, stone);
    for (double y = 0.9; y < 6.4; y += 0.8) rectOn(o, Face::mz, f, -XW, XW, y, y + 0.2, shade(stone, 0.9), 0.03);
    slabOn(o, Face::mz, f, -XW - 0.1, XW + 0.1, 0, 0.5, 0.12, shade(stone, 0.85));
    for (double x : {-4.7, 0.0, 4.7}) {  // mairie-11e.ts:66
      archOn(o, Face::mz, f, x, 0.5, 3.2, 6.4, p.dark, 0.08);
      for (double g : {-1.0, -0.33, 0.33, 1.0}) rectOn(o, Face::mz, f, x + g - 0.04, x + g + 0.04, 0.5, 4.6, Rgb{0.07, 0.07, 0.08}, 0.12);
      slabOn(o, Face::mz, f, x - 0.3, x + 0.3, 6.6, 7.2, 0.2, shade(stone, 0.9));
    }
    for (double s : {-1.0, 1.0}) {  // mairie-11e.ts:72
      rectOn(o, Face::mz, F - 0.3, s * 10.3 - 0.7, s * 10.3 + 0.7, 2.0, 4.8, p.glass, 0.09);
      rectOn(o, Face::mz, F - 0.3, s * 10.3 - 0.95, s * 10.3 + 0.95, 1.8, 5.0, stone, 0.05);
    }
    slabOn(o, Face::mz, f, -XW, XW, 7.2, 7.7, 0.3, stone);  // mairie-11e.ts:77
    slabOn(o, Face::mz, f, -7.4, 7.4, 8.3, 8.8, 0.7, stone);
    for (double x = -7; x <= 7; x += 0.5) block(o, x - 0.05, x + 0.05, f - 0.7, f - 0.65, 8.8, 9.7, stone);
    slabOn(o, Face::mz, f, -7.4, 7.4, 9.7, 9.85, 0.75, stone);
    for (double x : {-4.7, 0.0, 4.7}) {  // mairie-11e.ts:82
      archOn(o, Face::mz, f, x, 8.8, 3.0, 4.6, stone, 0.1);
      archOn(o, Face::mz, f, x, 9.0, 2.2, 4.2, p.glass, 0.14);
      rectOn(o, Face::mz, f, x - 0.05, x + 0.05, 9.0, 12.4, stone, 0.17);
      slabOn(o, Face::mz, f, x - 1.9, x + 1.9, 13.4, 13.7, 0.3, stone);
      ped(o, f, x - 1.9, x + 1.9, 13.7, 0.9, 0.3, stone);
      rectOn(o, Face::mz, f, x - 1.3, x + 1.3, 13.75, 14.3, shade(stone, 0.88), 0.34);
    }
    for (double x : {-7.1, -2.35, 2.35, 7.1}) {  // mairie-11e.ts:90
      block(o, x - 0.35, x + 0.35, f - 0.5, f - 0.05, 7.7, 14.5, stone);
      block(o, x - 0.5, x + 0.5, f - 0.7, f - 0.05, 14.5, 15.0, stone);
    }
    for (double s : {-1.0, 1.0}) {  // mairie-11e.ts:95
      const double x = s * 10.4;
      rectOn(o, Face::mz, F - 0.3, x - 0.9, x + 0.9, 8.3, 11.6, stone, 0.06);
      rectOn(o, Face::mz, F - 0.3, x - 0.65, x + 0.65, 8.6, 11.3, p.glass, 0.1);
      slabOn(o, Face::mz, F - 0.3, x - 1.2, x + 1.2, 11.6, 11.9, 0.22, stone);
      ped(o, F - 0.3, x - 1.2, x + 1.2, 11.9, 0.9, 0.22, stone);
      rectOn(o, Face::mz, F - 0.3, x - 0.7, x + 0.7, 13.2, 14.6, shade(stone, 0.9), 0.05);
    }
    rectOn(o, Face::mz, f, -XW + 0.2, XW - 0.2, 15.0, 15.8, shade(stone, 0.95), 0.2);  // mairie-11e.ts:104
    slabOn(o, Face::mz, F - 0.3, -XW - 0.1, XW + 0.1, 15.5, 15.8, 0.5, stone);
    for (double x = -XW + 0.4; x < XW; x += 0.7) slabOn(o, Face::mz, F - 0.3, x - 0.12, x + 0.12, 15.8, 16.1, 0.65, shade(stone, 0.93));
    slabOn(o, Face::mz, F - 0.3, -XW - 0.4, XW + 0.4, 16.1, E, 0.95, stone);
    slabOn(o, Face::mz, F - 0.3, -XW - 0.1, XW + 0.1, E, ATTIC, 0.3, stone);
    for (double x : {-XW + 0.3, XW - 0.3, -7.1, 7.1}) block(o, x - 0.35, x + 0.35, F - 0.5, F + 0.1, E, ATTIC + 0.5, stone);
    const double cx = 0;  // mairie-11e.ts:112
    const double af = F + 0.4;
    block(o, cx - 3.2, cx + 3.2, af, af + 2.4, ATTIC, ATTIC + 3.0, stone);
    rectOn(o, Face::mz, af, cx - 1.2, cx + 1.2, ATTIC + 0.5, ATTIC + 2.6, shade(stone, 0.8), 0.06);
    prism(o, cx, af - 0.1, ATTIC + 0.9, ATTIC + 2.4, 0.7, 8, shade(stone, 1.06), 0, 0.3);
    slabOn(o, Face::mz, af, cx - 3.4, cx + 3.4, ATTIC + 3.0, ATTIC + 3.3, 0.2, stone);
    const double tz = af + 1.4;
    block(o, cx - 1.7, cx + 1.7, tz - 1.3, tz + 1.3, ATTIC + 3.3, ATTIC + 6.0, stone);
    clockOn(o, Face::mz, tz - 1.3, cx, ATTIC + 4.7, 0.95, p);
    slabOn(o, Face::mz, tz - 1.3, cx - 2.0, cx + 2.0, ATTIC + 6.0, ATTIC + 6.4, 0.3, stone, 1.3);
    roof(o, cx - 1.7, cx + 1.7, tz - 1.2, tz + 1.2, ATTIC + 6.4, 1.8, 1.6, 1.1, p.slate);
    prism(o, cx, tz, ATTIC + 8.2, ATTIC + 8.9, 0.05, 4, p.dark, 0, 0.04);
    for (double s : {-1.0, 1.0}) {  // mairie-11e.ts:127
      stack(o, s * 6.5, F + 5, E + 2.5, E + RISE + 3.2, 0.7, 1.0, shade(stone, 0.92), p.lead);
      stack(o, s * 6.5, 5, E + 2.5, E + RISE + 3.2, 0.7, 1.0, shade(stone, 0.92), p.lead);
    }
  });
  {  // mairie-11e.ts:34
    SignSpec ss; ss.type = "flat"; ss.text = "MAIRIE DU XI\u1D49 ARR\u1D57"; ss.h = 0.5; ss.face = "roman"; ss.colour = Rgb{0.3, 0.26, 0.2}; ss.tracking = 0.12; ss.lit = "none"; ss.w = 8;
    sign(out, ss, signPoint(0, E - 0.9, (PF - 0.15) * fit.hz / HZ, SIGN_PI));
  }
}

// mairie-12e.ts:36
inline void mairie12e(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  using mairies_ts::stack;
  using lmt6::mciv_ts::bands;
  static const Ring OUTER = pts({-24.8, -19.1, -27.1, -13.3, -26.7, -13.2, -31.0, -1.9, -37.8, 15.7, -36.2, 16.2, -33.1, 17.7, -31.6, 18.3, -29.2, 19.1, -28.5, 19.7, -28.0, 18.4, -26.7, 14.4, -26.4, 13.9, -17.1, 19.3, -17.2, 24.3, -9.9, 24.3, -9.9, 23.1, 9.9, 23.2, 9.9, 24.3, 17.0, 24.3, 17.1, 23.4, 16.8, 23.3, 17.0, 19.3, 26.5, 13.9, 26.5, 14.3, 26.8, 14.3, 28.3, 19.2, 32.9, 17.6, 35.7, 16.6, 37.8, 15.8, 37.5, 14.9, 35.9, 10.2, 35.4, 10.3, 31.3, -1.5, 27.0, -13.3, 27.4, -13.4, 25.3, -19.1, 4.5, -19.0, 4.4, -24.2, -4.0, -24.2, -4.0, -19.1});
  static const Ring COURT0 = pts({-20.7, -3.1, -7.1, -3.0, -7.1, 0.9, -6.0, 0.9, -6.1, 10.8, -9.9, 10.7, -9.9, 9.7, -17.2, 9.7, -17.2, 10.5, -17.1, 14.7, -25.5, 10.0});
  static const Ring COURT1 = pts({7.3, -2.9, 21.0, -2.9, 25.6, 10.0, 16.9, 14.9, 17.0, 10.6, 10.2, 10.8, 6.3, 10.8, 6.2, 1.0, 7.2, 0.9});
  const double HX = 37.8, HZ = 24.3;
  const double E = 12.6, RISE = 5.4, G = 5.6, PE = 13.8, PYR = 7, BELFRY = 13, PF = -24.2, F = -19.1, PW = 6, PBACK = -8;  // mairie-12e.ts:25
  fitted(out, fit, HX, HZ, [&](MeshBuilder& o) {  // mairie-12e.ts:37
    Pal p = palette("#d9cba4", "#434a52");  // mairie-12e.ts:42
    const Rgb stone = hex("#dccfa8");
    const Rgb brick = hex("#a8573e");
    p.trim = shade(stone, 1.03);
    p.deep = shade(stone, 0.86);
    ExtrudeOpts eo; eo.eaves = E; eo.bay = 3.4; eo.win = 1.3; eo.rise = RISE; eo.inset = 3.2; eo.dormers = true;
    eo.storeys = {palaces::Storey{0, 3.0, false, 1.4}, palaces::Storey{G, 3.8, false, 1.0}};
    extrude(o, {OUTER, COURT0, COURT1}, p, eo);  // mairie-12e.ts:48
    bands(o, OUTER, {G - 0.2}, 0.5, 0.18, stone, 5);
    bands(o, OUTER, {E - 0.9}, 0.9, 0.3, stone, 5);
    const double f = F - 0.3;  // mairie-12e.ts:55
    const double wings[2][2] = {{-24.8, -PW}, {PW, 25.3}};
    for (const auto& ab : wings) {
      const double a = ab[0], b = ab[1];
      block(o, a, b, f, F + 0.4, 0, E, p.stone);
      slabOn(o, Face::mz, f, a - 0.1, b + 0.1, 0, 0.6, 0.12, shade(stone, 0.88));
      slabOn(o, Face::mz, f, a - 0.1, b + 0.1, G - 0.3, G + 0.3, 0.2, stone);
      for (double x = a + 1.7; x < b - 1; x += 3.4) {  // mairie-12e.ts:60
        rectOn(o, Face::mz, f, x - 0.75, x + 0.75, 1.5, 4.5, stone, 0.05);
        rectOn(o, Face::mz, f, x - 0.55, x + 0.55, 1.7, 4.4, p.glass, 0.09);
        rectOn(o, Face::mz, f, x - 0.8, x + 0.8, G + 1.0, G + 4.8, stone, 0.06);
        rectOn(o, Face::mz, f, x - 0.6, x + 0.6, G + 1.2, G + 4.6, p.glass, 0.1);
        slabOn(o, Face::mz, f, x - 0.95, x + 0.95, G + 4.8, G + 5.0, 0.22, stone);
      }
      for (double x = a + 3.4; x < b - 1.5; x += 6.8) {  // mairie-12e.ts:67
        rectOn(o, Face::mz, f, x - 0.5, x + 0.5, 1.6, 4.4, brick, 0.07);
        rectOn(o, Face::mz, f, x - 0.5, x + 0.5, G + 1.0, G + 4.6, brick, 0.07);
      }
      slabOn(o, Face::mz, f, a, b, E - 1.1, E - 0.9, 0.18, stone);
      for (double x = a + 0.4; x < b; x += 0.8) slabOn(o, Face::mz, f, x - 0.12, x + 0.12, E - 0.9, E - 0.35, 0.35, shade(stone, 0.93));
      slabOn(o, Face::mz, f, a - 0.3, b + 0.3, E - 0.35, E, 0.6, stone);
    }
    for (double x : {-16.0, -8.5, 8.5, 16.0, 22.0}) stack(o, x, F + 7, E + 1, E + RISE + 2.4, 0.5, 0.9, shade(stone, 0.95), p.lead);  // mairie-12e.ts:75
    const double pf = PF;  // mairie-12e.ts:77
    block(o, -PW, PW, pf, PBACK, 0, PE, stone);
    slabOn(o, Face::mz, pf, -PW - 0.1, PW + 0.1, 0, 0.6, 0.12, shade(stone, 0.88));
    archOn(o, Face::mz, pf, 0, 0.6, 2.6, 4.6, p.dark, 0.08);  // mairie-12e.ts:81
    for (double s : {-1.0, 1.0}) archOn(o, Face::mz, pf, s * 3.6, 0.6, 1.9, 4.0, p.dark, 0.08);
    for (double dx : {-1.9, 1.9, -5.2, 5.2}) prism(o, dx, pf - 0.4, 0.6, 4.8, 0.3, 10, stone, 0, 0.28);
    slabOn(o, Face::mz, pf, -PW - 0.3, PW + 0.3, 4.8, G + 0.3, 0.5, stone);
    rectOn(o, Face::mz, pf, -2.0, 2.0, G + 1.0, G + 5.6, shade(stone, 1.04), 0.06);  // mairie-12e.ts:86
    for (double dx : {-1.3, 0.0, 1.3}) rectOn(o, Face::mz, pf, dx - 0.5, dx + 0.5, G + 1.2, G + 5.3, p.glass, 0.1);
    slabOn(o, Face::mz, pf, -2.3, 2.3, G + 0.5, G + 0.9, 0.5, stone);
    for (double s : {-1.0, 1.0}) {  // mairie-12e.ts:89
      archOn(o, Face::mz, pf, s * 3.7, G + 1.2, 0.95, 3.2, shade(stone, 0.7), 0.15);
      statue(o, s * 3.7, pf - 0.1, G + 1.4, 2.3, shade(stone, 1.05));
      for (double dx : {2.5, 5.1}) slabOn(o, Face::mz, pf, s * dx - 0.28, s * dx + 0.28, G + 0.4, PE - 1.0, 0.25, stone);
    }
    slabOn(o, Face::mz, pf, -PW - 0.2, PW + 0.2, PE - 1.0, PE - 0.5, 0.3, stone);  // mairie-12e.ts:95
    slabOn(o, Face::mz, pf, -PW - 0.5, PW + 0.5, PE - 0.5, PE, 0.8, stone);
    for (double s : {-1.0, 1.0}) prism(o, s * (PW - 0.5), pf + 0.5, PE, PE + 1.0, 0.3, 8, stone, 0, 0.18);
    const double rz0 = pf + 0.2;  // mairie-12e.ts:99
    roof(o, -PW + 0.2, PW - 0.2, rz0, PBACK, PE, PYR, 3.8, 5.5, p.slate);
    const double af = pf + 0.4;
    block(o, -2.2, 2.2, af, af + 3, PE, PE + 5.2, stone);
    clockOn(o, Face::mz, af, 0, PE + 3.1, 0.95, p);
    slabOn(o, Face::mz, af, -2.4, 2.4, PE + 5.2, PE + 5.5, 0.2, stone);
    pedimentOn(o, Face::mz, af, -2.4, 2.4, PE + 5.5, 0.9, 0.2, stone);
    const double top = PE + PYR;  // mairie-12e.ts:107
    const double lz = (rz0 + PBACK) / 2 - 1;
    block(o, -2.2, 2.2, lz - 2.2, lz + 2.2, top, top + 3.4, stone);
    slabOn(o, Face::mz, lz - 2.2, -3.0, 3.0, top + 3.4, top + 3.8, 0.8, stone);
    for (int i = 0; i < 16; i++) {  // mairie-12e.ts:111
      const double a = ((double)i / 16) * M_PI * 2;
      block(o, jsCos(a) * 2.9 - 0.05, jsCos(a) * 2.9 + 0.05, lz + jsSin(a) * 2.9 - 0.05, lz + jsSin(a) * 2.9 + 0.05, top + 3.8, top + 4.9, p.dark);
    }
    prism(o, 0, lz, top + 3.8, top + 5.0, 2.2, 8, shade(stone, 0.95), 0, 2.2);
    for (int i = 0; i < 8; i++) {  // mairie-12e.ts:115
      const double a = ((double)i / 8) * M_PI * 2 + M_PI / 8;
      block(o, jsCos(a) * 1.8 - 0.18, jsCos(a) * 1.8 + 0.18, lz + jsSin(a) * 1.8 - 0.18, lz + jsSin(a) * 1.8 + 0.18, top + 5.0, top + 8.2, stone);
    }
    prism(o, 0, lz, top + 5.2, top + 8.0, 1.2, 8, p.dark, 0, 1.2);
    prism(o, 0, lz, top + 8.2, top + 8.6, 2.4, 8, stone, 0, 2.4);
    prism(o, 0, lz, top + 8.6, top + BELFRY, 2.0, 12, p.slate, 0, 0.25);
    prism(o, 0, lz, top + BELFRY, top + BELFRY + 3, 0.06, 4, p.dark, 0, 0.05);
  });
  {  // mairie-12e.ts:44
    SignSpec ss; ss.type = "flat"; ss.text = "MAIRIE DU XII\u1D49 ARR\u1D57"; ss.h = 0.5; ss.face = "roman"; ss.colour = Rgb{0.28, 0.24, 0.18}; ss.tracking = 0.14; ss.lit = "none"; ss.w = 8;
    sign(out, ss, signPoint(0, PE - 1.6, (PF - 0.12) * fit.hz / HZ, SIGN_PI));
  }
}

// mairie-13e.ts:29
inline void mairie13e(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  using mairies_ts::stack;
  using lmt6::mciv_ts::rustic; using lmt6::mciv_ts::bands;
  static const Ring OUTER = pts({-40.7, 19.9, -39.3, 14.2, -24.2, -20.4, -21.2, -20.3, -21.1, -27.6, 18.1, -27.5, 18.2, -20.5, 21.8, -20.5, 38.7, 10.9, 40.7, 17.9, 39.2, 23.7, 25.5, 24.3, 25.5, 25.6, -24.6, 27.6, -24.7, 26.4, -38.7, 27});
  static const Ring COURT0 = pts({-16.1, -7.4, -15, 12.7, 14.6, 11, 13.8, -9.3});
  const double HX = 40.7, HZ = 27.6;
  const double E = 17, F = -27.6;  // mairie-13e.ts:40
  fitted(out, fit, HX, HZ, [&](MeshBuilder& o) {  // mairie-13e.ts:30
    const Pal p = palette("#d9cdb2", "#4c5359");  // mairie-13e.ts:43
    const double rise = 7;
    ExtrudeOpts eo; eo.eaves = E; eo.bay = 3.9; eo.win = 1.7; eo.rise = rise; eo.inset = 3.6; eo.dormers = false;
    eo.storeys = {palaces::Storey{0, 3.2, false, 1.6}, palaces::Storey{6.8, 4.4, false, 0.8}, palaces::Storey{12.8, 2.2, false, 0.7}};
    extrude(o, {OUTER, COURT0}, p, eo);  // mairie-13e.ts:44
    rustic(o, OUTER, 0.3, 6.5, 0.72, p.deep, 5);
    bands(o, OUTER, {6.5}, 0.36, 0.2, p.trim, 5);
    bands(o, OUTER, {12.3}, 0.26, 0.14, p.trim, 5);
    const double x0 = -21.3;  // mairie-13e.ts:50
    const double x1 = 18.3;
    const double cx = (x0 + x1) / 2;
    const double pf = F - 0.5;
    block(o, x0, x1, pf, F + 7, 0, E, p.stone);
    for (double y = 0.9; y < 6.4; y += 0.72) rectOn(o, Face::mz, pf, x0, x1, y - 0.05, y + 0.05, p.deep, 0.03);
    slabOn(o, Face::mz, pf, x0 - 0.15, x1 + 0.15, 0, 0.7, 0.14, shade(p.stone, 0.82));
    slabOn(o, Face::mz, pf, x0 - 0.15, x1 + 0.15, 6.4, 6.9, 0.28, p.trim);
    slabOn(o, Face::mz, pf, x0 - 0.1, x1 + 0.1, 12.3, 12.6, 0.2, p.trim);
    for (double dx : {-4.6, 0.0, 4.6}) {  // mairie-13e.ts:60
      rectOn(o, Face::mz, pf, cx + dx - 1.9, cx + dx + 1.9, 0.7, 6.1, shade(p.stone, 0.92), 0.04);
      archOn(o, Face::mz, pf, cx + dx, 0.5, 3, 5.2, shade(p.bronze, 0.9), 0.07);
      archOn(o, Face::mz, pf, cx + dx, 3.4, 2.5, 2, p.glass, 0.09);
    }
    for (double s : {-1.0, 1.0}) {  // mairie-13e.ts:65
      for (double d : {9.6, 13.2, 16.8}) {
        rectOn(o, Face::mz, pf, cx + s * d - 1, cx + s * d + 1, 1.9, 5.3, p.trim, 0.04);
        rectOn(o, Face::mz, pf, cx + s * d - 0.8, cx + s * d + 0.8, 2.1, 5.1, p.glass, 0.08);
      }
    }
    for (double dx : {-16.8, -11.2, -5.6, 0.0, 5.6, 11.2, 16.8}) {  // mairie-13e.ts:72
      const double x = cx + dx;
      rectOn(o, Face::mz, pf, x - 1.75, x + 1.75, 7.2, 12.1, p.trim, 0.05);
      rectOn(o, Face::mz, pf, x - 1.45, x + 1.45, 7.4, 11.8, p.glass, 0.09);
      rectOn(o, Face::mz, pf, x - 0.07, x + 0.07, 7.4, 11.8, p.trim, 0.12);
      rectOn(o, Face::mz, pf, x - 1.45, x + 1.45, 10.2, 10.34, p.trim, 0.12);
      slabOn(o, Face::mz, pf, x - 1.95, x + 1.95, 11.95, 12.25, 0.26, p.trim);
      rectOn(o, Face::mz, pf, x - 1.3, x + 1.3, 13.1, 15.4, p.trim, 0.05);
      rectOn(o, Face::mz, pf, x - 1.1, x + 1.1, 13.3, 15.2, p.glass, 0.09);
    }
    for (double dx : {-19.4, -14.0, -8.4, -2.8, 2.8, 8.4, 14.0, 19.4}) slabOn(o, Face::mz, pf, cx + dx - 0.34, cx + dx + 0.34, 6.9, E - 1.1, 0.14, p.trim);  // mairie-13e.ts:83
    slabOn(o, Face::mz, pf, x0 - 0.1, x1 + 0.1, E - 1.1, E - 0.7, 0.16, shade(p.stone, 0.95));  // mairie-13e.ts:85
    slabOn(o, Face::mz, pf, x0 - 0.4, x1 + 0.4, E - 0.7, E, 0.55, p.trim);
    const double rx0 = x0 - 0.1;  // mairie-13e.ts:88
    const double rx1 = x1 + 0.1;
    const double rz0 = pf + 0.05;
    const double rz1 = F + 16;
    roof(o, rx0, rx1, rz0, rz1, E, 8.2, 5.2, 5.2, p.slate);
    { DormOpts d; d.w = 1.7; d.h = 2.5; d.set = 0; dormers(o, Face::mz, pf + 1.1, x0 + 1.4, cx - 4, E + 0.25, 5.6, p, d); }
    { DormOpts d; d.w = 1.7; d.h = 2.5; d.set = 0; dormers(o, Face::mz, pf + 1.1, cx + 4, x1 - 1.4, E + 0.25, 5.6, p, d); }
    for (double dx : {-8.4, 8.4}) rectOn(o, Face::mz, pf + 3.9, cx + dx - 0.5, cx + dx + 0.5, E + 4.9, E + 5.8, p.glass, 0.02);  // mairie-13e.ts:96
    const double gf = pf - 0.15;  // mairie-13e.ts:99
    block(o, cx - 2.7, cx + 2.7, gf, gf + 3.6, E, E + 6.2, p.stone);
    slabOn(o, Face::mz, gf, cx - 2.9, cx + 2.9, E, E + 0.5, 0.14, p.trim);
    slabOn(o, Face::mz, gf, cx - 3, cx + 3, E + 5.8, E + 6.2, 0.22, p.trim);
    rectOn(o, Face::mz, gf, cx - 1.9, cx + 1.9, E + 1.1, E + 5.3, shade(p.stone, 0.93), 0.03);
    clockOn(o, Face::mz, gf, cx, E + 3.2, 1.25, p);
    pedimentOn(o, Face::mz, gf, cx - 3.1, cx + 3.1, E + 6.2, 1.5, 0.3, p.trim);
    for (double s : {-1.0, 1.0}) {  // mairie-13e.ts:107
      block(o, cx + s * 3.1 - 0.5, cx + s * 3.1 + 0.5, gf, gf + 1.2, E, E + 1.8, p.trim);
      prism(o, cx + s * 3.05, gf + 0.3, E + 6.2, E + 7.2, 0.26, 6, p.trim, 0, 0.12);
    }
    const double lz = gf + 2.2;  // mairie-13e.ts:112
    const double ly = E + 6.2;
    prism(o, cx, lz, ly, ly + 1.4, 1.5, 8, p.stone, 0, 1.15);
    prism(o, cx, lz, ly + 1.4, ly + 1.55, 1.42, 8, p.lead, 0, 1.42);
    prism(o, cx, lz, ly + 1.55, ly + 2.25, 1.38, 8, p.dark, 0, 1.38);
    prism(o, cx, lz, ly + 1.55, ly + 4.1, 0.84, 8, p.stone, 0, 0.8);
    for (int i = 0; i < 4; i++) {  // mairie-13e.ts:117
      const double a = ((double)i / 4) * M_PI * 2 + M_PI / 4;
      block(o, cx + jsCos(a) * 0.72 - 0.3, cx + jsCos(a) * 0.72 + 0.3, lz + jsSin(a) * 0.72 - 0.3, lz + jsSin(a) * 0.72 + 0.3, ly + 2, ly + 3.5, p.dark);
    }
    prism(o, cx, lz, ly + 4.1, ly + 4.32, 1.22, 8, p.lead, 0, 1.22);
    prism(o, cx, lz, ly + 4.32, ly + 5.3, 1.1, 8, p.lead, 0, 0.5);
    prism(o, cx, lz, ly + 5.3, ly + 6.3, 0.2, 6, p.lead, 0, 0.03);
    const Rgb stone = shade(p.stone, 0.95);  // mairie-13e.ts:125
    const double chim[6][2] = {{x0 + 2.4, F + 8.6}, {x1 - 2.4, F + 8.6}, {x0 + 8, F + 13}, {x1 - 8, F + 13}, {-30, 14}, {30, 14}};
    for (const auto& xz : chim) stack(o, xz[0], xz[1], E + 3, E + 11.5, 0.75, 1.2, stone, p.lead);
  });
  {  // mairie-13e.ts:35
    SignSpec ss; ss.type = "flat"; ss.text = "MAIRIE DU XIII\u1D49 ARRONDISSEMENT"; ss.h = 0.42; ss.face = "roman"; ss.colour = Rgb{0.25, 0.22, 0.17}; ss.tracking = 0.12; ss.lit = "none"; ss.w = 15;
    sign(out, ss, signPoint(-1.5 * fit.hx / HX, E + 0.42, (F - 1.6) * fit.hz / HZ, SIGN_PI));
  }
}

// mairie-18e.ts:32
inline void mairie18e(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  using mairies_ts::stack;
  using lmt6::mciv_ts::rustic; using lmt6::mciv_ts::bands;
  static const Ring OUTER = pts({-19.7, 30.4, -18.2, 30.4, -16.8, 31.7, -13.0, 31.7, -13.0, 34.4, 12.9, 34.4, 13.0, 31.9, 16.9, 31.9, 18.1, 30.6, 19.5, 30.4, 19.5, 25.9, 19.3, 25.8, 18.2, 26.2, 17.1, 25.1, 17.1, 23.4, 20.1, 23.2, 20.0, 12.8, 20.3, 12.8, 20.3, 5.7, 20.3, 1.6, 20.3, -5.6, 20.0, -5.6, 20.0, -9.5, 20.0, -16.0, 19.2, -16.0, 19.2, -23.9, 12.7, -23.8, 12.7, -28.2, 12.7, -29.4, 6.5, -29.3, 6.5, -34.3, -6.8, -34.4, -6.9, -29.3, -12.9, -29.4, -12.9, -28.0, -12.9, -23.9, -19.5, -23.9, -19.4, -16.0, -20.3, -16.0, -20.0, -5.6, -20.3, -5.5, -19.9, 12.7, -19.7, 12.7, -19.5, 23.5, -18.6, 23.4, -18.5, 23.2, -17.1, 23.2, -17.0, 24.5, -17.2, 24.5, -18.2, 25.8, -19.7, 25.8});
  const double HX = 20.3, HZ = 34.4;
  const double E = 18, RISE = 8.5, ER = 15, RR = 5, PF = -29.4, WF = -23.9, PT = -34.3, PX = 12.9, WX = 19.5, QX = 6.5, BAL = 8.2, DEPTH = -14;  // mairie-18e.ts:14
  fitted(out, fit, HX, HZ, [&](MeshBuilder& o) {  // mairie-18e.ts:33
    const Rgb stone = hex("#d8cdb2");  // mairie-18e.ts:39
    Pal p = palette("#d8cdb2", "#4a5058");
    p.trim = shade(stone, 1.04);
    p.deep = shade(stone, 0.86);
    ExtrudeOpts eo; eo.eaves = ER; eo.bay = 3.6; eo.win = 1.4; eo.rise = RR; eo.inset = 4; eo.dormers = false;
    eo.storeys = {palaces::Storey{0, 3.0, false, 1.8}, palaces::Storey{5.2, 2.6, false, 1.1}, palaces::Storey{9.2, 2.6, false, 1.0}};
    extrude(o, {OUTER}, p, eo);  // mairie-18e.ts:43
    rustic(o, OUTER, 0.4, 6.4, 0.7, stone, 5);
    bands(o, OUTER, {6.5}, 0.5, 0.18, stone, 5);
    const double FS = WF - 0.2;  // mairie-18e.ts:48
    block(o, -WX, WX, FS, DEPTH, 0, E, stone);
    block(o, -PX, PX, PF, WF + 0.5, 0, E + 0.5, stone);
    const double pf = PF - 0.05;
    const double abf[3][3] = {{-WX, -PX, FS}, {PX, WX, FS}, {-PX, PX, pf}};
    for (const auto& r : abf) {  // mairie-18e.ts:53
      const double a = r[0], b = r[1], f = r[2];
      for (double y = 0.9; y < 6.3; y += 0.7) rectOn(o, Face::mz, f, a, b, y, y + 0.2, shade(stone, 0.8), 0.03);
      slabOn(o, Face::mz, f, a - 0.1, b + 0.1, 0, 0.6, 0.12, shade(stone, 0.85));
      slabOn(o, Face::mz, f, a - 0.1, b + 0.1, 6.4, 6.9, 0.2, stone);
      slabOn(o, Face::mz, f, a - 0.1, b + 0.1, 12.0, 12.3, 0.16, stone);
      slabOn(o, Face::mz, f, a, b, E - 1.3, E - 1.1, 0.18, stone);
      for (double x = a + 0.4; x < b; x += 0.9) slabOn(o, Face::mz, f, x - 0.13, x + 0.13, E - 1.1, E - 0.45, 0.4, shade(stone, 0.93));
      slabOn(o, Face::mz, f, a - 0.3, b + 0.3, E - 0.45, E + 0.05, 0.75, stone);
    }
    for (double s : {-1.0, 1.0}) {  // mairie-18e.ts:65
      const double x = s * 16.2;
      if (s > 0) {
        archOn(o, Face::mz, FS, x, 0.6, 3.0, 5.4, hex("#7a4a2c"), 0.08);
        archOn(o, Face::mz, FS, x, 0.4, 3.6, 5.8, stone, 0.05);
      } else {
        rectOn(o, Face::mz, FS, x - 1.1, x + 1.1, 1.4, 4.6, stone, 0.05);
        rectOn(o, Face::mz, FS, x - 0.8, x + 0.8, 1.6, 4.4, p.glass, 0.09);
      }
      rectOn(o, Face::mz, FS, x - 1.15, x + 1.15, 8.2, 12.3 - 0.4, stone, 0.06);
      rectOn(o, Face::mz, FS, x - 0.85, x + 0.85, 8.5, 11.4, p.glass, 0.1);
      rectOn(o, Face::mz, FS, x - 0.06, x + 0.06, 8.5, 11.4, stone, 0.13);
      slabOn(o, Face::mz, FS, x - 1.35, x + 1.35, 11.7, 11.9, 0.22, stone);
      pedimentOn(o, Face::mz, FS, x - 1.4, x + 1.4, 11.9, 0.5, 0.22, stone);
      rectOn(o, Face::mz, FS, x - 0.65, x + 0.65, 13.9, 16.4, stone, 0.05);
      rectOn(o, Face::mz, FS, x - 0.45, x + 0.45, 14.1, 16.2, p.glass, 0.09);
      pedimentOn(o, Face::mz, FS, x - 0.85, x + 0.85, 16.4, 0.35, 0.18, stone);
      const double qx = s * WX;  // mairie-18e.ts:84
      for (double y = 0; y < E - 1.4; y += 0.9) slabOn(o, Face::mz, FS, qx - (s < 0 ? 0 : 1.2) - (std::fmod(y, 1.8) != 0 ? 0.35 : 0), qx + (s < 0 ? 1.2 : 0) + (std::fmod(y, 1.8) != 0 ? 0.35 : 0), y, y + 0.8, 0.05, stone);
    }
    for (double x : {-10.2, -5.1, 0.0, 5.1, 10.2}) {  // mairie-18e.ts:87
      rectOn(o, Face::mz, pf, x - 1.0, x + 1.0, 8.9, 12.3 - 0.2, stone, 0.06);
      rectOn(o, Face::mz, pf, x - 0.78, x + 0.78, 9.2, 11.8, p.glass, 0.1);
      rectOn(o, Face::mz, pf, x - 0.05, x + 0.05, 9.2, 11.8, stone, 0.13);
      rectOn(o, Face::mz, pf, x - 0.78, x + 0.78, 10.7, 10.8, stone, 0.12);
      rectOn(o, Face::mz, pf, x - 0.7, x + 0.7, 13.3, 16.0, stone, 0.05);
      rectOn(o, Face::mz, pf, x - 0.5, x + 0.5, 13.5, 15.8, p.glass, 0.09);
      pedimentOn(o, Face::mz, pf, x - 0.95, x + 0.95, 16.0, 0.45, 0.18, stone);
      if (x < 10) for (double dx : {2.55}) slabOn(o, Face::mz, pf, x + dx - 0.2, x + dx + 0.2, 7.0, E - 1.3, 0.22, stone);
    }
    slabOn(o, Face::mz, pf, -PX - 0.2, -PX + 0.5, 7.0, E - 1.3, 0.3, stone);  // mairie-18e.ts:98
    slabOn(o, Face::mz, pf, PX - 0.5, PX + 0.2, 7.0, E - 1.3, 0.3, stone);
    block(o, -QX, QX, PT, PF + 0.2, 0, BAL, stone);  // mairie-18e.ts:101
    for (double y = 0.9; y < 6.3; y += 0.7) rectOn(o, Face::mz, PT, -QX, QX, y, y + 0.2, shade(stone, 0.8), 0.03);
    for (double x : {-4.3, 0.0, 4.3}) {
      archOn(o, Face::mz, PT, x, 0.5, 3.0, 6.0, hex("#1d1d20"), 0.1);
      archOn(o, Face::mz, PT, x, 0.5, 3.4, 6.2, shade(stone, 0.85), 0.05);
    }
    slabOn(o, Face::mz, PT, -QX - 0.2, QX + 0.2, 6.5, 6.9, 0.3, stone);
    slabOn(o, Face::mz, PT, -QX - 0.4, QX + 0.4, BAL - 0.5, BAL, 0.55, stone);
    rectOn(o, Face::mz, PT - 0.3, -QX + 0.3, QX - 0.3, 6.9, BAL - 0.5, shade(stone, 1.03), 0.04);
    for (double x : {-QX + 0.3, 0.0, QX - 0.3}) block(o, x - 0.35, x + 0.35, PT - 0.6, PT, BAL, BAL + 0.9, stone);
    for (double x : {-QX + 0.3, 0.0, QX - 0.3}) statue(o, x, PT - 0.3, BAL + 0.9, 2.4, shade(stone, 1.05));
    for (double x : {-3.2, 3.2}) block(o, x - 0.3, x + 0.3, PT - 0.5, PT, BAL, BAL + 0.8, stone);
    slabOn(o, Face::mz, PT, -QX + 0.3, QX - 0.3, BAL + 0.6, BAL + 0.9, 0.2, stone);
    const double rz1 = DEPTH;  // mairie-18e.ts:117
    roof(o, -PX - 0.3, PX + 0.3, PF - 0.2, rz1, E + 0.1, RISE, 3.3, 3.4, p.slate);
    for (double s : {-1.0, 1.0}) {
      const double a = s < 0 ? -WX - 0.3 : PX + 0.3;
      const double b = s < 0 ? -PX - 0.3 : WX + 0.3;
      roof(o, a, b, WF - 0.5, rz1, E + 0.1, RISE - 1, 2.6, 3.0, p.slate);
    }
    for (double x : {-10.0, -7.3, 7.3, 10.0}) {  // mairie-18e.ts:124
      block(o, x - 0.7, x + 0.7, PF + 0.4, PF + 1.4, E + 0.9, E + 3.4, stone);
      rectOn(o, Face::mz, PF + 0.4, x - 0.45, x + 0.45, E + 1.2, E + 3.1, p.glass, 0.08);
      pedimentOn(o, Face::mz, PF + 0.4, x - 0.9, x + 0.9, E + 3.4, 0.6, 0.2, stone);
    }
    const double cx = 0;  // mairie-18e.ts:130
    const double af = PF + 0.1;
    block(o, -3.4, 3.4, af, af + 3.6, E, E + 9.5, stone);
    clockOn(o, Face::mz, af, cx, E + 5.0, 1.15, p);
    rectOn(o, Face::mz, af, -1.6, 1.6, E + 1.6, E + 3.6, p.glass, 0.1);
    pedimentOn(o, Face::mz, af, -3.9, 3.9, E + 9.5, 2.0, 0.25, stone);
    slabOn(o, Face::mz, af, -3.9, 3.9, E + 9.2, E + 9.6, 0.25, stone);
    for (double s : {-1.0, 1.0}) {
      block(o, s * 4.1 - 0.35, s * 4.1 + 0.35, af, af + 1.4, E, E + 3.2, stone);
      prism(o, s * 4.1, af + 0.5, E + 3.2, E + 4.6, 0.3, 8, stone, 0, 0.2);
    }
    for (double s : {-1.0, 1.0}) {  // mairie-18e.ts:142
      stack(o, s * 17, WF + 4, E + 3, E + RISE + 2.2, 0.5, 0.9, shade(stone, 0.9), p.lead);
      stack(o, s * 9, -18, E + 6, E + RISE + 2.4, 0.5, 0.9, shade(stone, 0.9), p.lead);
    }
    for (double s : {-1.0, 1.0}) stack(o, s * 14, 6, ER + 2, ER + RR + 1.6, 0.5, 0.9, shade(stone, 0.9), p.lead);  // mairie-18e.ts:147
  });
  {  // mairie-18e.ts:39
    SignSpec ss; ss.type = "flat"; ss.text = "LIBERT\u00C9  \u00C9GALIT\u00C9  FRATERNIT\u00C9"; ss.h = 0.45; ss.face = "roman"; ss.colour = Rgb{0.3, 0.26, 0.2}; ss.tracking = 0.1; ss.lit = "none"; ss.w = 9.5;
    sign(out, ss, signPoint(0, BAL - 0.8, (PT - 0.45) * fit.hz / HZ, SIGN_PI));
  }
}

// mairie-19e.ts:46
inline void mairie19e(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  using mairies_ts::stack;
  using lmt6::mciv_ts::rustic; using lmt6::mciv_ts::bands;
  static const Ring OUTER = pts({18.8, 25.2, 18.9, 19.4, 18.9, 12.9, 18.9, 11.5, 21.2, 11.5, 23.6, 11.5, 22.8, 3.7, 22.4, 3.7, 21.0, -13.1, 21.3, -13.2, 21.0, -20.5, 19.6, -20.5, 5.2, -20.8, 5.3, -25.2, -0.3, -25.1, -5.6, -25.2, -5.7, -20.8, -19.6, -20.7, -21.1, -20.8, -23.6, 11.6, -21.2, 11.5, -18.8, 11.5, -18.9, 13.0, -19.0, 14.9, -19.3, 25.0, -13.8, 25.1, -13.7, 24.0, 13.5, 24.0, 13.5, 25.2});
  static const Ring COURT0 = pts({14.2, 11.2, -14.1, 11.3, -14.1, 9.0, -14.0, 5.8, -14.2, 4.2, -14.5, 3.4, -13.7, -10.2, -5.6, -10.1, -5.5, -8.4, -5.7, -1.7, -3.7, 0.0, 3.0, 0.4, 5.1, -1.6, 5.0, -8.2, 4.8, -10.2, 13.0, -10.2, 14.6, 4.0, 14.0, 6.1, 13.6, 9.2});
  const double HX = 23.6, HZ = 25.2;
  const double E = 14.4, RISE = 4.6, G = 7, PE = 15.4, ATTIC = 18.3, PYR = 5, F = -20.8, PF = -25.2, P0 = -6.1, P1 = 5.8, W1 = 21.2;  // mairie-19e.ts:16
  fitted(out, fit, HX, HZ, [&](MeshBuilder& o) {  // mairie-19e.ts:47
    Pal p = palette("#a5523a", "#3f464c");  // mairie-19e.ts:53
    const Rgb stone = hex("#d8cdb4");
    p.trim = stone;
    p.deep = shade(stone, 0.86);
    ExtrudeOpts eo; eo.eaves = E; eo.bay = 3.6; eo.win = 1.4; eo.rise = RISE; eo.inset = 4; eo.dormers = false;
    eo.storeys = {palaces::Storey{0, 2.8, false, 1.8}, palaces::Storey{G, 3.4, false, 1.3}};
    extrude(o, {OUTER, COURT0}, p, eo);  // mairie-19e.ts:58
    rustic(o, OUTER, 0.4, G - 0.4, 0.7, stone, 5);
    bands(o, OUTER, {G - 0.2}, 0.5, 0.18, stone, 5);
    bands(o, OUTER, {E - 0.9}, 0.9, 0.3, stone, 5);
    for (double s : {-1.0, 1.0}) {  // mairie-19e.ts:64
      const double a = s < 0 ? -W1 : P1;
      const double b = s < 0 ? P0 : W1;
      const double f = F - 0.3;
      block(o, a, b, f, F + 0.4, 0, E, p.stone);
      for (double y = 0.9; y < G - 0.4; y += 0.7) rectOn(o, Face::mz, f, a, b, y, y + 0.22, stone, 0.03);
      slabOn(o, Face::mz, f, a - 0.1, b + 0.1, 0, 0.6, 0.12, shade(stone, 0.85));
      slabOn(o, Face::mz, f, a - 0.1, b + 0.1, G - 0.3, G + 0.3, 0.2, stone);
      const double qx = s * W1;
      for (double y = 0; y < E; y += 0.9) slabOn(o, Face::mz, f, qx - (s < 0 ? 0 : 1.3) - (std::fmod(y, 1.8) != 0 ? 0.4 : 0), qx + (s < 0 ? 1.3 : 0) + (std::fmod(y, 1.8) != 0 ? 0.4 : 0), y, y + 0.8, 0.05, stone);
      for (double d : {2.6, 6.1, 9.6, 13.1}) {  // mairie-19e.ts:74
        const double x = s < 0 ? P0 - d : P1 + d;
        rectOn(o, Face::mz, f, x - 0.95, x + 0.95, 1.6, 5.0, stone, 0.05);
        rectOn(o, Face::mz, f, x - 0.7, x + 0.7, 1.8, 4.8, p.glass, 0.09);
        rectOn(o, Face::mz, f, x - 1.0, x + 1.0, G + 1.0, G + 4.9, stone, 0.06);
        rectOn(o, Face::mz, f, x - 0.75, x + 0.75, G + 1.2, G + 4.6, p.glass, 0.1);
        rectOn(o, Face::mz, f, x - 0.75, x + 0.75, G + 3.6, G + 3.7, stone, 0.12);
        slabOn(o, Face::mz, f, x - 1.2, x + 1.2, G + 4.9, G + 5.1, 0.22, stone);
        pedimentOn(o, Face::mz, f, x - 1.25, x + 1.25, G + 5.1, 0.8, 0.22, stone);
      }
      slabOn(o, Face::mz, f, a, b, E - 1.1, E - 0.9, 0.18, stone);  // mairie-19e.ts:85
      for (double x = a + 0.4; x < b; x += 0.8) slabOn(o, Face::mz, f, x - 0.12, x + 0.12, E - 0.9, E - 0.35, 0.35, shade(stone, 0.93));
      slabOn(o, Face::mz, f, a - 0.3, b + 0.3, E - 0.35, E, 0.6, stone);
      stack(o, s * 13.5, F + 5, E + 1, E + RISE + 1.6, 0.5, 0.9, shade(p.stone, 0.9), p.lead);
      stack(o, s * 16, 18, E + 1, E + RISE + 1.6, 0.5, 0.9, shade(p.stone, 0.9), p.lead);
    }
    const double cx = (P0 + P1) / 2;  // mairie-19e.ts:93
    const double pf = PF;
    block(o, P0, P1, pf, -12, 0, ATTIC, stone);
    slabOn(o, Face::mz, pf, P0 - 0.1, P1 + 0.1, 0, 0.6, 0.12, shade(stone, 0.85));
    archOn(o, Face::mz, pf, cx, 0.6, 3.4, 5.4, p.dark, 0.08);
    for (double s : {-1.0, 1.0}) archOn(o, Face::mz, pf, cx + s * 3.9, 0.6, 2.2, 4.6, p.dark, 0.08);
    for (double dx : {-2.6, 2.6, -5.1, 5.1}) {  // mairie-19e.ts:100
      prism(o, cx + dx, pf - 0.5, 0.6, 1.2, 0.5, 8, stone, 0, 0.5);
      prism(o, cx + dx, pf - 0.5, 1.2, 5.5, 0.32, 12, stone, 0, 0.28);
      block(o, cx + dx - 0.45, cx + dx + 0.45, pf - 0.95, pf - 0.05, 5.5, 6.0, stone);
    }
    slabOn(o, Face::mz, pf, P0 - 0.1, P1 + 0.1, 6.0, G + 0.4, 0.5, stone);
    rectOn(o, Face::mz, pf, cx - 1.7, cx + 1.7, G + 1.0, G + 6.0, shade(stone, 1.04), 0.06);  // mairie-19e.ts:107
    rectOn(o, Face::mz, pf, cx - 1.4, cx + 1.4, G + 1.2, G + 5.7, p.glass, 0.1);
    rectOn(o, Face::mz, pf, cx - 0.06, cx + 0.06, G + 1.2, G + 5.7, stone, 0.13);
    for (double s : {-1.0, 1.0}) {  // mairie-19e.ts:110
      archOn(o, Face::mz, pf, cx + s * 3.6, G + 1.4, 1.4, 3.2, shade(stone, 0.7), 0.15);
      statue(o, cx + s * 3.6, pf - 0.1, G + 1.6, 2.4, shade(stone, 1.05));
      pedimentOn(o, Face::mz, pf, cx + s * 3.6 - 1, cx + s * 3.6 + 1, G + 4.9, 0.6, 0.2, stone);
      for (double dx : {2.2, 2.8, 4.9, 5.5}) slabOn(o, Face::mz, pf, cx + s * dx - 0.22, cx + s * dx + 0.22, G + 0.4, PE - 0.8, 0.22, stone);
    }
    slabOn(o, Face::mz, pf, P0 - 0.2, P1 + 0.2, PE - 0.8, PE - 0.4, 0.3, stone);  // mairie-19e.ts:116
    slabOn(o, Face::mz, pf, P0 - 0.5, P1 + 0.5, PE - 0.4, PE, 0.75, stone);
    rectOn(o, Face::mz, pf, cx - 4.4, cx + 4.4, PE + 0.6, ATTIC - 0.9, shade(stone, 0.95), 0.04);
    slabOn(o, Face::mz, pf, P0 - 0.3, P1 + 0.3, ATTIC - 0.4, ATTIC, 0.45, stone);
    for (double s : {-1.0, 1.0}) prism(o, cx + s * (P1 - P0) / 2 - s * 0.4, pf + 0.4, ATTIC, ATTIC + 1.1, 0.3, 8, stone, 0, 0.18);
    const double rz0 = pf + 0.2;  // mairie-19e.ts:122
    const double rz1 = -13;
    const double w = P1 - P0;
    roof(o, P0 + 0.2, P1 - 0.2, rz0, rz1, ATTIC, PYR, w / 2 - 0.4, (rz1 - rz0) / 2 - 0.4, p.slate);
    const double af = pf + 0.4;
    block(o, cx - 1.7, cx + 1.7, af, af + 3, ATTIC, ATTIC + 3.6, stone);
    clockOn(o, Face::mz, af, cx, ATTIC + 1.7, 0.95, p);
    slabOn(o, Face::mz, af, cx - 1.9, cx + 1.9, ATTIC + 3.6, ATTIC + 3.9, 0.2, stone);
    pedimentOn(o, Face::mz, af, cx - 1.9, cx + 1.9, ATTIC + 3.9, 0.9, 0.2, stone);
    for (double s : {-1.0, 1.0}) block(o, cx + s * 2 - 0.35, cx + s * 2 + 0.35, af, af + 1.4, ATTIC, ATTIC + 2.2, stone);
    const double lz = (rz0 + rz1) / 2;  // mairie-19e.ts:134
    const double ly = ATTIC + PYR - 0.3;
    block(o, cx - 1, cx + 1, lz - 1, lz + 1, ly, ly + 1.2, stone);
    prism(o, cx, lz, ly + 1.2, ly + 1.4, 1.15, 8, stone, 0, 1.15);
    for (int i = 0; i < 4; i++) {  // mairie-19e.ts:138
      const double a = ((double)i / 4) * M_PI * 2 + M_PI / 4;
      const double x = cx + jsCos(a) * 0.65;
      const double z = lz + jsSin(a) * 0.65;
      block(o, x - 0.18, x + 0.18, z - 0.18, z + 0.18, ly + 1.4, ly + 3, stone);
    }
    prism(o, cx, lz, ly + 1.4, ly + 3, 0.4, 8, p.dark, 0, 0.4);
    prism(o, cx, lz, ly + 3, ly + 3.25, 1.05, 8, stone, 0, 1.05);
    prism(o, cx, lz, ly + 3.25, ly + 4.4, 0.95, 12, p.lead, 0, 0.25);
    prism(o, cx, lz, ly + 4.4, ly + 8.5, 0.05, 4, p.dark, 0, 0.04);
  });
  {  // mairie-19e.ts:45
    SignSpec ss; ss.type = "flat"; ss.text = "MAIRIE DU XIX\u1D49 ARR\u1D57"; ss.h = 0.55; ss.face = "roman"; ss.colour = Rgb{0.28, 0.24, 0.18}; ss.tracking = 0.14; ss.lit = "none"; ss.w = 8;
    sign(out, ss, signPoint(((P0 + P1) / 2) * fit.hx / HX, PE + 1.1, (PF - 0.12) * fit.hz / HZ, SIGN_PI));
  }
}

// mairie-20e.ts:56
inline void mairie20e(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  using mairies_ts::stack;
  using lmt6::mciv_ts::rustic; using lmt6::mciv_ts::bands;
  static const Ring OUTER = pts({9.7, -29.8, 0.4, -29.8, -9.2, -29.9, -9.2, -27.4, -12.6, -27.4, -19.8, -16.4, -17.3, -14.8, -34.4, 12.6, -37.0, 11.0, -44.0, 22.4, -42.0, 26.0, -39.8, 29.9, -26.6, 29.9, -26.6, 29.7, -11.8, 29.7, -11.8, 29.9, 11.9, 29.9, 12.0, 29.7, 26.7, 29.6, 26.7, 29.9, 40.0, 29.9, 44.0, 22.6, 40.5, 16.9, 37.2, 11.3, 34.6, 13.0, 25.2, -2.2, 17.5, -14.7, 20.0, -16.3, 16.0, -22.6, 14.2, -25.6, 13.2, -27.2, 13.1, -27.4, 9.7, -27.5});
  static const Ring COURT0 = pts({8.8, -9.6, 22.3, 12.1, 19.6, 16.7, 9.1, 16.7, 9.2, 5.2, 2.1, 5.2, 2.1, 2.7, 2.0, -7.7, 3.6, -7.8, 3.7, -9.7});
  static const Ring COURT1 = pts({-3.6, -9.7, -3.5, -7.9, -1.9, -7.8, -1.9, 5.1, -8.9, 5.1, -9.0, 16.7, -19.2, 16.8, -22.2, 11.8, -9.0, -9.7});
  const double HX = 44.0, HZ = 29.9;
  const double E = 13.4, RISE = 4.2, ARCH = 6.2, G = 7, PE = 15.5, ATTIC = 17.4, MANS = 4, P0 = -9.2, P1 = 9.7, PF = -29.8, PB = -12, BAY = 5.4, TOWER = 5.8, CLOCK_Y = 19, BELFRY = 22.6;  // mairie-20e.ts:24
  fitted(out, fit, HX, HZ, [&](MeshBuilder& o) {  // mairie-20e.ts:57
    Pal p = palette("#d8cdb4", "#4a4f57");  // mairie-20e.ts:63
    const Rgb stone = hex("#d8cdb4");
    p.trim = shade(stone, 1.04);
    p.deep = shade(stone, 0.86);
    ExtrudeOpts eo; eo.eaves = E; eo.bay = 3.6; eo.win = 1.3; eo.rise = RISE; eo.inset = 3.2; eo.dormers = true;
    eo.storeys = {palaces::Storey{0, 3.0, false, 1.6}, palaces::Storey{4.6, 3.4, false, 1.1}, palaces::Storey{8.8, 3.0, false, 1.1}};
    extrude(o, {OUTER, COURT0, COURT1}, p, eo);  // mairie-20e.ts:68
    rustic(o, OUTER, 0.2, 4.4, 0.7, stone, 5);
    bands(o, OUTER, {4.5}, 0.4, 0.18, stone, 5);
    bands(o, OUTER, {8.7}, 0.3, 0.14, stone, 5);
    bands(o, OUTER, {E - 0.6}, 0.6, 0.28, stone, 5);
    for (double s : {-1.0, 1.0}) {  // mairie-20e.ts:74
      stack(o, s * 30, 22, E + 1, E + RISE + 1.8, 0.5, 0.9, shade(stone, 0.88), p.lead);
      stack(o, s * 18, -12, E + 1, E + RISE + 1.6, 0.5, 0.9, shade(stone, 0.88), p.lead);
    }
    const double cx = (P0 + P1) / 2;  // mairie-20e.ts:79
    const double pf = PF;
    block(o, P0, P1, pf, PB, 0, ATTIC, stone);
    slabOn(o, Face::mz, pf, P0 - 0.1, P1 + 0.1, 0, 0.6, 0.12, shade(stone, 0.85));
    for (double y = 0.6; y < ARCH - 0.5; y += 0.7) rectOn(o, Face::mz, pf, P0, P1, y, y + 0.2, shade(stone, 0.93), 0.03);
    for (double s : {-1.0, 0.0, 1.0}) archOn(o, Face::mz, pf, cx + s * BAY, 0.6, 3.1, ARCH - 0.6, p.dark, 0.08);
    slabOn(o, Face::mz, pf, P0 - 0.1, P1 + 0.1, ARCH, G + 0.3, 0.3, stone);
    slabOn(o, Face::mz, pf, P0 - 0.2, P1 + 0.2, G + 0.2, G + 0.5, 0.45, stone);
    for (double s : {-1.0, 0.0, 1.0}) {  // mairie-20e.ts:88
      const double x = cx + s * BAY;
      rectOn(o, Face::mz, pf, x - 1.6, x + 1.6, G + 1.2, G + 6.4, shade(stone, 1.05), 0.06);
      rectOn(o, Face::mz, pf, x - 1.3, x + 1.3, G + 1.4, G + 5.2, p.glass, 0.1);
      rectOn(o, Face::mz, pf, x - 0.05, x + 0.05, G + 1.4, G + 5.2, stone, 0.13);
      slabOn(o, Face::mz, pf, x - 1.5, x + 1.5, G + 5.2, G + 5.5, 0.22, stone);
      slabOn(o, Face::mz, pf, x - 1.5, x + 1.5, G + 1.2, G + 1.5, 0.3, stone);
    }
    for (double dx : {-8.6, -2.7, 2.7, 8.6}) for (double oo : {-0.4, 0.4}) slabOn(o, Face::mz, pf, cx + dx + oo - 0.22, cx + dx + oo + 0.22, G + 0.5, PE - 0.9, 0.22, stone);  // mairie-20e.ts:96
    rectOn(o, Face::mz, pf, P0 + 0.5, P1 - 0.5, PE - 0.9, PE - 0.1, shade(stone, 0.94), 0.05);  // mairie-20e.ts:98
    slabOn(o, Face::mz, pf, P0 - 0.4, P1 + 0.4, PE - 0.1, PE + 0.5, 0.7, stone);
    rectOn(o, Face::mz, pf, cx - 6.5, cx + 6.5, PE + 0.7, ATTIC - 0.9, shade(stone, 0.95), 0.04);
    slabOn(o, Face::mz, pf, P0 - 0.3, P1 + 0.3, ATTIC - 0.5, ATTIC, 0.5, stone);
    for (double s : {-1.0, 1.0}) prism(o, cx + s * (P1 - P0) / 2 - s * 0.5, pf + 0.4, ATTIC, ATTIC + 1.2, 0.3, 8, stone, 0, 0.18);
    roof(o, P0 + 0.1, P1 - 0.1, pf + 0.2, PB + 0.3, ATTIC, MANS, 3.2, 3.2, p.slate);  // mairie-20e.ts:104
    const double tz = pf + 1.6;
    block(o, cx - TOWER / 2, cx + TOWER / 2, tz, tz + TOWER, ATTIC - 0.3, BELFRY, stone);
    slabOn(o, Face::mz, tz, cx - TOWER / 2 - 0.2, cx + TOWER / 2 + 0.2, ATTIC + 0.5, ATTIC + 0.8, 0.2, stone);
    clockOn(o, Face::mz, tz, cx, CLOCK_Y, 0.8, p);
    pedimentOn(o, Face::mz, tz, cx - TOWER / 2, cx + TOWER / 2, CLOCK_Y + 1.2, 0.8, 0.2, stone);
    for (double s : {-1.0, 1.0}) block(o, cx + s * TOWER / 2 - 0.4, cx + s * TOWER / 2 + 0.4, tz - 0.5, tz + 0.3, ATTIC, CLOCK_Y + 1.6, stone);
    const double bz = tz + TOWER / 2;  // mairie-20e.ts:112
    slabOn(o, Face::mz, tz, cx - TOWER / 2 - 0.2, cx + TOWER / 2 + 0.2, BELFRY, BELFRY + 0.4, 0.25, stone);
    const double by0 = BELFRY + 0.4;
    for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) {
      block(o, cx + sx * 1.9 - 0.3, cx + sx * 1.9 + 0.3, bz + sz * 1.9 - 0.3, bz + sz * 1.9 + 0.3, by0, by0 + 3.6, stone);
    }
    prism(o, cx, bz, by0, by0 + 3.4, 0.7, 8, p.dark, 0, 0.7);
    prism(o, cx, bz, by0 + 3.6, by0 + 3.9, 2.9, 8, stone, 0, 2.9);
    prism(o, cx, bz, by0 + 3.9, by0 + 6.0, 2.3, 8, p.slate, 0, 0.5);
    prism(o, cx, bz, by0 + 6.0, by0 + 8.0, 0.08, 4, p.dark, 0, 0.05);
  });
  {  // mairie-20e.ts:51
    SignSpec ss; ss.type = "flat"; ss.text = "MAIRIE DU 20\u1D49 ARR\u1D57"; ss.h = 0.5; ss.face = "roman"; ss.colour = Rgb{0.28, 0.24, 0.18}; ss.tracking = 0.12; ss.lit = "none"; ss.w = 8;
    sign(out, ss, signPoint(((P0 + P1) / 2) * fit.hx / HX, ATTIC - 0.9, (PF - 0.12) * fit.hz / HZ, SIGN_PI));
  }
}

}  // namespace lmt29
}  // namespace geo
