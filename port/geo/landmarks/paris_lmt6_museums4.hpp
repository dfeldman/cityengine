// lmT6: paris/museums/{mairie-10e,mairie-6e}.ts. `// file.ts:N` tags. Names in geo::lmt6. The sign() calls are documented no-ops (signs side channel).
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
namespace lmt6 {

namespace m10_ts {
// mairie-10e.ts:90
inline void stack4(MeshBuilder& out, double x, double top, const palaces::Pal& p) {
  block(out, x - 0.6, x + 0.6, -6, -4.8, top - 0.5, top + 3.2, shade(p.stone, 0.88));
  block(out, x - 0.75, x + 0.75, -6.15, -4.65, top + 3.2, top + 3.5, p.stone);
}
}  // namespace m10_ts

// mairie-10e.ts:31
inline void mairie10e(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  static const Ring OUTER = pts({-14.2, -26.9, -17.4, -16.9, -16.4, -16.6, -17.9, -11.8, -23.3, 5.2, -24.2, 4.9, -25.8, 10.1, -27.4, 15.1, -26.8, 15.7, -26.6, 16.1, -23.0, 17.2,
    -22.9, 16.8, -19.3, 17.9, -19.4, 18.3, -15.9, 19.4, -15.8, 19.0, -7.9, 21.4, 4.7, 25.2, 4.6, 25.6, 8.0, 26.7, 8.0, 26.5, 11.4, 27.5, 14.8, 28.8,
    15.3, 28.3, 16.3, 24.9, 16.0, 24.9, 16.8, 21.4, 17.0, 21.5, 17.7, 18.0, 17.1, 17.9, 21.2, -1.5, 24.5, -17.1, 25.1, -17.0, 27.4, -27.7, 26.8, -28.2,
    26.5, -28.8, 23.3, -28.6, 17.0, -28.3, 17.0, -27.6, 14.5, -27.5, 2.8, -27.0, -4.4, -26.7, -4.4, -27.4, -10.2, -27.1});  // mairie-10e.ts:11
  const double E = 17, G = 8.3, RISE = 12.5, INSET = 7, F = -27.7, CX = 7, PITCH = 5.4, TOWER_Z = -16, TOWER_Y0 = 22, TOWER_W = 1.8, CLOCK_Y = 31.5, LANTERN_Y = 37, SPIRE = 5;  // mairie-10e.ts:15
  fitted(out, fit, 27.4, 28.8, [&](MeshBuilder& o) {  // mairie-10e.ts:32
    Pal p = palette("#d8ceb8", "#3a4046");  // mairie-10e.ts:37
    const Rgb stone = hex("#d8ceb8");
    p.trim = stone;
    p.deep = shade(stone, 0.86);
    ExtrudeOpts eo; eo.eaves = E; eo.bay = 4.2; eo.win = 1.5; eo.rise = RISE; eo.inset = INSET; eo.dormers = false;
    eo.storeys = {Storey{0, 3.6, false, 1.2}, Storey{G, 5, false, 1.3}};
    extrude(o, {OUTER}, p, eo);  // mairie-10e.ts:42
    mciv_ts::rustic(o, OUTER, 0.4, G - 0.4, 0.8, stone, 5);
    mciv_ts::bands(o, OUTER, {G - 0.2}, 0.5, 0.18, stone, 5);
    mciv_ts::bands(o, OUTER, {E - 0.9}, 0.9, 0.3, stone, 5);
    const double f = F - 0.3, a = CX - 3.5 * PITCH, b = CX + 3.5 * PITCH;  // mairie-10e.ts:47
    block(o, a, b, f, F + 1.8, 0, E, p.stone);
    for (double y = 0.9; y < G - 0.4; y += 0.8) rectOn(o, Face::mz, f, a, b, y, y + 0.24, stone, 0.03);
    slabOn(o, Face::mz, f, a - 0.1, b + 0.1, 0, 0.6, 0.12, shade(stone, 0.85));
    slabOn(o, Face::mz, f, a - 0.15, b + 0.15, G - 0.4, G + 0.3, 0.3, stone);
    for (int i = -3; i <= 3; i++) {  // mairie-10e.ts:53
      const double x = CX + i * PITCH;
      const bool end = std::abs(i) == 3;
      if (end) {
        rectOn(o, Face::mz, f, x - 0.9, x + 0.9, 1.4, 4.4, stone, 0.05);
        rectOn(o, Face::mz, f, x - 0.7, x + 0.7, 1.6, 4.2, p.glass, 0.09);
      } else {
        archOn(o, Face::mz, f, x, 0.6, 2.6, 5.4, shade(stone, 0.8), 0.07);
        archOn(o, Face::mz, f, x, 0.6, 2.0, 4.8, p.dark, 0.11);
      }
      rectOn(o, Face::mz, f, x - 1.25, x + 1.25, G + 0.9, G + 6.4, stone, 0.08);
      rectOn(o, Face::mz, f, x - 0.95, x + 0.95, G + 1.2, G + 6.1, p.glass, 0.12);
      rectOn(o, Face::mz, f, x - 0.95, x + 0.95, G + 4.2, G + 4.35, stone, 0.14);
      slabOn(o, Face::mz, f, x - 1.45, x + 1.45, G + 6.4, G + 6.7, 0.28, stone);
      if (end || i == 0) pedimentOn(o, Face::mz, f, x - 1.45, x + 1.45, G + 6.7, 0.9, 0.25, stone);
      if (i < 3) slabOn(o, Face::mz, f, x + PITCH / 2 - 0.3, x + PITCH / 2 + 0.3, G + 0.3, E - 1.2, 0.3, shade(stone, 1.03));
    }
    slabOn(o, Face::mz, f, a - 0.1, b + 0.1, E - 1.4, E - 1.2, 0.3, stone);  // mairie-10e.ts:74
    for (double x = a + 0.3; x < b; x += 0.55) slabOn(o, Face::mz, f, x - 0.07, x + 0.07, E - 1.2, E - 0.55, 0.15, shade(stone, 0.95));
    slabOn(o, Face::mz, f, a - 0.2, b + 0.2, E - 0.55, E - 0.4, 0.3, stone);
    for (double x = a + 0.4; x < b; x += 0.9) slabOn(o, Face::mz, f, x - 0.14, x + 0.14, E - 0.4, E + 0.15, 0.35, shade(stone, 0.93));
    slabOn(o, Face::mz, f, a - 0.4, b + 0.4, E, E + 0.35, 0.7, stone);
    for (double s : {-1.0, 1.0}) {  // mairie-10e.ts:80
      const double x = CX + s * 3 * PITCH;
      block(o, x - PITCH / 2, x + PITCH / 2, f - 0.5, F + 1.8, 0, E + 0.35, p.stone);
      slabOn(o, Face::mz, f - 0.5, x - PITCH / 2 - 0.2, x + PITCH / 2 + 0.2, E, E + 0.35, 0.45, stone);
      rectOn(o, Face::mz, f - 0.5, x - 1.25, x + 1.25, G + 0.9, G + 6.4, stone, 0.08);
      rectOn(o, Face::mz, f - 0.5, x - 0.95, x + 0.95, G + 1.2, G + 6.1, p.glass, 0.12);
      slabOn(o, Face::mz, f - 0.5, x - PITCH / 2 - 0.2, x + PITCH / 2 + 0.2, G - 0.4, G + 0.3, 0.3, stone);
      rectOn(o, Face::mz, f - 0.5, x - 0.9, x + 0.9, 1.4, 4.4, stone, 0.05);
      rectOn(o, Face::mz, f - 0.5, x - 0.7, x + 0.7, 1.6, 4.2, p.glass, 0.09);
      const double rf = f - 0.5;  // mairie-10e.ts:90
      roof(o, x - PITCH / 2 - 0.1, x + PITCH / 2 + 0.1, rf, F + 7, E + 0.35, 12.5, PITCH / 2 - 0.2, 3.1, p.slate);
      prism(o, x, F + 3.5, E + 12.8, E + 17.5, 0.07, 4, p.dark, 0, 0.05);
      prism(o, x, F + 3.5, E + 14.5, E + 14.8, 0.35, 8, stone, 0, 0.2);
      block(o, x - 0.9, x + 0.9, rf + 0.2, rf + 1.6, E + 3, E + 6.2, stone);
      rectOn(o, Face::mz, rf + 0.2, x - 0.6, x + 0.6, E + 3.4, E + 5.7, p.glass, 0.06);
      pedimentOn(o, Face::mz, rf + 0.2, x - 1.1, x + 1.1, E + 6.2, 1.0, 0.2, stone);
      block(o, x - s * 3.2 - 0.4, x - s * 3.2 + 0.4, F + 5, F + 5.8, E + 4, E + 12, shade(stone, 0.9));
    }
    for (int i = -2; i <= 2; i++) {  // mairie-10e.ts:101
      const double x = CX + i * PITCH;
      const double dz = F + 1.8;
      block(o, x - 1.0, x + 1.0, dz, dz + 2.4, E + 0.4, E + 4.0, stone);
      rectOn(o, Face::mz, dz, x - 0.65, x + 0.65, E + 0.9, E + 3.6, p.glass, 0.08);
      slabOn(o, Face::mz, dz, x - 1.2, x + 1.2, E + 4.0, E + 4.3, 0.2, stone);
      pedimentOn(o, Face::mz, dz, x - 1.2, x + 1.2, E + 4.3, 1.1, 0.2, stone);
      prism(o, x, dz + 0.8, E + 5.4, E + 6.4, 0.06, 4, p.dark, 0, 0.05);
    }
    const double top = E + RISE;  // mairie-10e.ts:110
    for (double x = a + INSET; x < b - INSET; x += 0.6) block(o, x - 0.05, x + 0.05, F + INSET - 0.1, F + INSET, top, top + 0.7, p.dark);
    slabOn(o, Face::mz, F + INSET, a + INSET, b - INSET, top + 0.7, top + 0.85, 0.12, p.dark);
    m10_ts::stack4(o, a + 8, top, p);
    m10_ts::stack4(o, b - 8, top, p);
    const double cx = CX, tz = TOWER_Z, w = TOWER_W;  // mairie-10e.ts:117
    block(o, cx - w, cx + w, tz - w, tz + w, TOWER_Y0, CLOCK_Y + 2.6, stone);
    clockOn(o, Face::mz, tz - w, cx, CLOCK_Y, 1.0, p);
    rectOn(o, Face::mz, tz - w, cx - 0.6, cx + 0.6, CLOCK_Y - 5.0, CLOCK_Y - 2.8, p.glass, 0.06);
    slabOn(o, Face::mz, tz - w, cx - w - 0.2, cx + w + 0.2, CLOCK_Y + 2.6, CLOCK_Y + 3.0, 0.25, stone);
    pedimentOn(o, Face::mz, tz - w, cx - w, cx + w, CLOCK_Y + 3.0, 0.8, 0.2, stone);
    for (double s : {-1.0, 1.0}) block(o, cx + s * (w + 0.35) - 0.3, cx + s * (w + 0.35) + 0.3, tz - w - 0.4, tz - w + 0.1, TOWER_Y0 + 2, CLOCK_Y + 2.6, shade(stone, 0.95));
    block(o, cx - w - 0.2, cx + w + 0.2, tz - w - 0.2, tz + w + 0.2, LANTERN_Y - 1.0, LANTERN_Y, stone);
    for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) block(o, cx + sx * (w - 0.3) - 0.2, cx + sx * (w - 0.3) + 0.2, tz + sz * (w - 0.3) - 0.2, tz + sz * (w - 0.3) + 0.2, LANTERN_Y, LANTERN_Y + 3.6, stone);
    prism(o, cx, tz, LANTERN_Y, LANTERN_Y + 3.6, 0.5, 8, p.dark, 0, 0.5);
    slabOn(o, Face::mz, tz - w - 0.1, cx - w - 0.3, cx + w + 0.3, LANTERN_Y + 3.6, LANTERN_Y + 4.0, 0.2, stone);
    prism(o, cx, tz, LANTERN_Y + 4.0, LANTERN_Y + 6.0, 1.9, 8, p.slate, 0, 0.35);
    prism(o, cx, tz, LANTERN_Y + 6.0, LANTERN_Y + 6.0 + SPIRE, 0.1, 4, p.dark, 0, 0.05);
  });
  {  // mairie-10e.ts:33
    SignSpec ss; ss.type = "flat"; ss.text = "MAIRIE DU X\u1D49 ARR\u1D57"; ss.h = 0.5; ss.face = "roman"; ss.colour = Rgb{0.3, 0.26, 0.2}; ss.tracking = 0.14; ss.lit = "none"; ss.w = 8;
    sign(out, ss, signPoint(CX * fit.hx / 27.4, G - 0.9, (F - 0.5) * fit.hz / 28.8, SIGN_PI));
  }
}

// mairie-6e.ts:32
inline void mairie6e(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  static const Ring OUTER = pts({31.1, 25.2, 31.9, 23.6, 32.1, 23.0, 32.5, 21.8, 32.6, 21.3, 32.7, 20.6, 32.8, 19.9, 32.4, 18.1, 32.0, 16.3, 31.3, 14.6, 32.1, 14.2, 30.6, 1.6, 30.4, 0.2, 27.9, -21.9, 26.3, -23.4, 25.0, -24.5, 24.6, -24.8, 8.8, -24.7, 7.9, -24.7, 7.9, -25.2, 5.8, -25.2, 5.8, -24.6, 2.7, -24.6, 2.7, -25.2, 1.3, -25.2, 1.3, -24.6, -0.2, -24.6, -1.8, -24.6, -1.8, -25.1, -3.2, -25.1, -3.2, -24.6, -6.3, -24.5, -6.3, -25.1, -8.3, -25.0, -8.3, -24.5, -8.9, -24.5, -30.3, -24.3, -30.5, -20.3, -26.4, -20.3, -26.3, -5.3, -31.1, -5.5, -31.1, -4.8, -31.4, 0.6, -31.8, 8.0, -32.5, 19.0, -32.8, 25.2, -19.6, 25.2, -1.7, 25.2, 18.5, 25.2, 30.9, 25.2});  // mairie-6e.ts:11
  static const Ring COURT = pts({18.5, 10.9, -18.4, 11.0, -18.5, -8.6, -9.7, -8.6, -9.7, -6.0, -0.1, -6.0, 9.5, -6.1, 9.5, -8.8, 18.4, -8.8});  // mairie-6e.ts:12
  const double E = 15.5, RISE = 4.5, INSET = 7, G = 6.4, F = -24.6, PX = 8.8, WL = -30.3, WR = 24.6, PITCH = 5.3, GABLE = 3.4, GABLE_Y = 6.8, STACK = 4.5;  // mairie-6e.ts:13
  fitted(out, fit, 32.8, 25.2, [&](MeshBuilder& o) {  // mairie-6e.ts:32
    Pal p = palette("#d6cdb6", "#454b51");  // mairie-6e.ts:37
    const Rgb stone = hex("#d6cdb6");
    p.trim = shade(stone, 1.03);
    p.deep = shade(stone, 0.86);
    ExtrudeOpts eo; eo.eaves = E; eo.bay = 4.4; eo.win = 1.5; eo.rise = RISE; eo.inset = INSET; eo.dormers = false;
    eo.storeys = {Storey{0, 3.4, false, 1.2}, Storey{G, 4.4, false, 1.1}};
    extrude(o, {OUTER, COURT}, p, eo);  // mairie-6e.ts:41
    mciv_ts::bands(o, OUTER, {G - 0.2}, 0.5, 0.18, stone, 5);
    mciv_ts::bands(o, OUTER, {E - 0.9}, 0.9, 0.3, stone, 5);
    const double f = F - 0.3;  // mairie-6e.ts:46
    block(o, WL, WR, f, F + 1.8, 0, E, p.stone);
    for (double y = 0.9; y < G - 0.4; y += 0.8) rectOn(o, Face::mz, f, WL, WR, y, y + 0.22, stone, 0.03);
    slabOn(o, Face::mz, f, WL - 0.1, WR + 0.1, 0, 0.6, 0.12, shade(stone, 0.85));
    slabOn(o, Face::mz, f, WL - 0.1, WR + 0.1, G - 0.4, G + 0.3, 0.25, stone);
    auto wing = [&](double x0, double x1) {  // mairie-6e.ts:52
      const double n = jsRound((x1 - x0) / PITCH);
      const double step = (x1 - x0) / n;
      for (int i = 0; i < (int)n; i++) {
        const double x = x0 + (i + 0.5) * step;
        rectOn(o, Face::mz, f, x - 0.8, x + 0.8, 1.5, 4.4, stone, 0.05);
        rectOn(o, Face::mz, f, x - 0.62, x + 0.62, 1.7, 4.2, p.glass, 0.09);
        rectOn(o, Face::mz, f, x - 1.05, x + 1.05, G + 1.0, G + 6.2, stone, 0.08);
        rectOn(o, Face::mz, f, x - 0.8, x + 0.8, G + 1.3, G + 5.9, p.glass, 0.12);
        rectOn(o, Face::mz, f, x - 0.8, x + 0.8, G + 3.9, G + 4.05, stone, 0.14);
        slabOn(o, Face::mz, f, x - 1.25, x + 1.25, G + 6.2, G + 6.5, 0.25, stone);
        slabOn(o, Face::mz, f, x - 1.15, x + 1.15, G + 0.7, G + 1.0, 0.22, stone);
      }
    };
    wing(WL + 0.6, -PX - 0.2);  // mairie-6e.ts:67
    wing(PX + 0.2, WR - 0.6);
    for (double x : {WL + 0.3, WR - 0.3, -PX - 0.3, PX + 0.3}) slabOn(o, Face::mz, f, x - 0.3, x + 0.3, G + 0.3, E - 1.2, 0.3, shade(stone, 1.03));
    const double pf = f - 0.5;  // mairie-6e.ts:71
    block(o, -PX, PX, pf, F + 1.8, 0, E, p.stone);
    for (double y = 0.9; y < G - 0.4; y += 0.8) rectOn(o, Face::mz, pf, -PX, PX, y, y + 0.22, stone, 0.03);
    slabOn(o, Face::mz, pf, -PX - 0.1, PX + 0.1, 0, 0.6, 0.12, shade(stone, 0.85));
    slabOn(o, Face::mz, pf, -PX - 0.15, PX + 0.15, G - 0.4, G + 0.3, 0.28, stone);
    for (double x : {-5.6, 0.0, 5.6}) {
      archOn(o, Face::mz, pf, x, 0.5, 3.6, 5.6, shade(stone, 0.8), 0.07);
      archOn(o, Face::mz, pf, x, 0.8, 3.0, 5.0, p.dark, 0.11);
    }
    for (double x : {-2.8, 2.8, -8.3, 8.3}) slabOn(o, Face::mz, pf, x - 0.35, x + 0.35, 0.6, G - 0.4, 0.3, shade(stone, 1.03));
    for (double x : {-2.8, 2.8}) {  // mairie-6e.ts:82
      rectOn(o, Face::mz, pf, x - 1.2, x + 1.2, G + 0.9, G + 6.5, stone, 0.08);
      rectOn(o, Face::mz, pf, x - 0.95, x + 0.95, G + 1.2, G + 6.2, p.glass, 0.12);
      rectOn(o, Face::mz, pf, x - 0.95, x + 0.95, G + 4.1, G + 4.25, stone, 0.14);
      slabOn(o, Face::mz, pf, x - 1.4, x + 1.4, G + 6.5, G + 6.8, 0.25, stone);
    }
    for (double x : {-PX + 0.4, 0.0, PX - 0.4}) slabOn(o, Face::mz, pf, x - 0.3, x + 0.3, G + 0.3, E - 1.2, 0.3, shade(stone, 1.03));
    for (double x : {-5.6, 5.6}) slabOn(o, Face::mz, pf, x - 0.3, x + 0.3, G + 0.3, E - 1.2, 0.3, shade(stone, 1.03));
    slabOn(o, Face::mz, f, WL - 0.1, WR + 0.1, E - 1.4, E - 1.2, 0.3, stone);  // mairie-6e.ts:91
    for (double x = WL + 0.4; x < WR; x += 0.9) slabOn(o, Face::mz, f, x - 0.14, x + 0.14, E - 1.2, E - 0.2, 0.3, shade(stone, 0.93));
    slabOn(o, Face::mz, f, WL - 0.4, WR + 0.4, E - 0.2, E + 0.35, 0.7, stone);
    slabOn(o, Face::mz, pf, -PX - 0.3, PX + 0.3, E - 0.2, E + 0.35, 0.75, stone);
    const double top = E + RISE;  // mairie-6e.ts:96
    for (double x : {-25.0, -22.0, -12.0, 12.0, 21.0, 25.0}) {
      block(o, x - 0.6, x + 0.6, -20.5, -19.3, top - 1.5, top + STACK, shade(p.stone, 0.88));
      block(o, x - 0.75, x + 0.75, -20.65, -19.15, top + STACK, top + STACK + 0.3, p.stone);
    }
    const double gz = F + 0.5;  // mairie-6e.ts:101
    block(o, -GABLE, GABLE, gz, gz + 3.2, E, E + GABLE_Y, stone);
    clockOn(o, Face::mz, gz, 0, E + 3.4, 1.05, p);
    rectOn(o, Face::mz, gz, -0.8, 0.8, E + 0.6, E + 1.9, p.glass, 0.06);
    slabOn(o, Face::mz, gz, -GABLE - 0.25, GABLE + 0.25, E + GABLE_Y, E + GABLE_Y + 0.3, 0.25, stone);
    pedimentOn(o, Face::mz, gz, -GABLE - 0.25, GABLE + 0.25, E + GABLE_Y + 0.3, 1.3, 0.22, stone);
    for (double s : {-1.0, 1.0}) block(o, s * (GABLE + 0.9) - 0.5, s * (GABLE + 0.9) + 0.5, gz, gz + 1.6, E, E + 2.6, stone);
    const double lz = -19.5;  // mairie-6e.ts:108
    block(o, -0.9, 0.9, lz - 0.9, lz + 0.9, top, top + 3.4, stone);
    prism(o, 0, lz, top + 3.4, top + 5.0, 0.5, 8, p.dark, 0, 0.5);
    prism(o, 0, lz, top + 5.0, top + 6.6, 1.0, 8, p.slate, 0, 0.1);
    prism(o, 0, lz, top + 6.6, top + 8.4, 0.06, 4, p.dark, 0, 0.04);
  });
  {  // mairie-6e.ts:41
    SignSpec ss; ss.type = "flat"; ss.text = "MAIRIE DU VI\u1D49 ARR\u1D57"; ss.h = 0.5; ss.face = "roman"; ss.colour = Rgb{0.3, 0.26, 0.2}; ss.tracking = 0.14; ss.lit = "none"; ss.w = 8;
    sign(out, ss, signPoint(0, G - 0.7, (F - 0.65) * fit.hz / 25.2, SIGN_PI));
  }
}

inline bool museums4Has(const std::string& k) { return k == "mairie10e" || k == "mairie6e"; }
inline bool museums4Build(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "mairie10e") mairie10e(out, fit); else if (k == "mairie6e") mairie6e(out, fit);
  else return false;
  return true;
}
}  // namespace lmt6
}  // namespace geo
