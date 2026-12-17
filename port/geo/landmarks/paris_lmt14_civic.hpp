// lmT14: paris/museums/orangerie.ts (orangerie, jeuDePaume), paris/museums/mairie-1er.ts (mairie1er). `// file.ts:N` tags. Names in geo::lmt14.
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
#include "paris_louvre_palace.hpp"

namespace geo {
namespace lmt14 {
namespace orangerie_ts {
// orangerie.ts:23
struct Pavilion { double bays, eaves; bool southLights; double glassFrom; bool bronzes; };
// orangerie.ts:36
inline void tuileriesPavilion(MeshBuilder& out, const Fit& fit, const Pavilion& o, double hxMin, double hxMax, double hzMin, double hzMax) {
  const Rgb stone = hex("#e6dcc6");
  const Rgb deep = shade(stone, 0.86);
  const Rgb plinthC = shade(stone, 0.8);
  const Rgb glass{0.34, 0.42, 0.47};
  const Rgb roofGlass{0.6, 0.68, 0.72};
  const Rgb zinc = hex("#7e868b");
  const Rgb door = hex("#3a3c3a");
  const Rgb bronze{0.22, 0.26, 0.23};
  const double hx = jsMin(jsMax(fit.hx, hxMin), hxMax);
  const double hz = jsMin(jsMax(fit.hz, hzMin), hzMax);
  const double E = o.eaves;
  const double plinth = 1.1;
  block(out, -hx - 0.25, hx + 0.25, -hz - 0.25, hz + 0.25, 0, plinth, plinthC);  // orangerie.ts:51
  block(out, -hx, hx, -hz, hz, plinth, E, stone);
  block(out, -hx - 0.5, hx + 0.5, -hz - 0.5, hz + 0.5, E, E + 0.55, deep);
  block(out, -hx - 0.2, hx + 0.2, -hz - 0.2, hz + 0.2, E + 0.55, E + 1.2, stone);
  block(out, -hx - 0.3, hx + 0.3, -hz - 0.3, hz + 0.3, E - 1.4, E - 1.0, shade(stone, 0.92));
  const double ry = E + 1.2;  // orangerie.ts:58
  const double rise = 2.2;
  const double ri = jsMin(3.2, hz - 1.5);
  roof(out, -hx + 0.3, hx - 0.3, -hz + 0.3, hz - 0.3, ry, rise, ri, ri, zinc);
  const double top = ry + rise + 0.04;
  const double gx = -hx + 0.3 + ri + (2 * (hx - 0.3 - ri)) * o.glassFrom;
  out.quad({{{-hx + 0.3 + ri, top, -hz + 0.3 + ri}, {gx, top, -hz + 0.3 + ri}, {gx, top, hz - 0.3 - ri}, {-hx + 0.3 + ri, top, hz - 0.3 - ri}}}, {0, 1, 0}, UVQ, roofGlass, 0);
  for (double x = gx + 3; x < hx - ri - 2; x += 6) block(out, x - 1.6, x + 1.6, -hz + ri + 1.2, hz - ri - 1.2, top - 0.04, top + 0.35, roofGlass);
  for (double x = -hx + 0.3 + ri + 2.5; x < gx; x += 2.5) block(out, x - 0.06, x + 0.06, -hz + 0.3 + ri, hz - 0.3 - ri, top, top + 0.08, shade(zinc, 0.8));
  const double bay = (2 * hx) / o.bays;  // orangerie.ts:73
  auto front = [&](bool south) -> MeshBuilder {
    MeshBuilder q;
    const double z = -hz;
    for (int i = 0; i <= (int)o.bays; i++) {
      const double x = -hx + i * bay;
      const double w = (i == 0 || i == (int)o.bays) ? 1.2 : jsMin(1.0, bay * 0.18);
      block(q, x - w / 2, x + w / 2, z - 0.35, z, plinth, E - 1.4, stone);
      block(q, x - w / 2 - 0.12, x + w / 2 + 0.12, z - 0.45, z, E - 2.0, E - 1.4, deep);
    }
    for (int i = 0; i < (int)o.bays; i++) {
      const double x = -hx + (i + 0.5) * bay;
      const double w = bay - jsMin(1.0, bay * 0.18) - 0.8;
      if (south && o.southLights) {
        pane(q, Face::mz, z, x, plinth + 0.5, w, E - plinth - 2.6, glass);
        for (double f : {-1.0 / 6, 1.0 / 6}) pane(q, Face::mz, z, x + f * w * 1.5, plinth + 0.5, 0.18, E - plinth - 2.6, stone, 0.08);
        pane(q, Face::mz, z, x, E - 3.6, w, 0.18, stone, 0.08);
        pane(q, Face::mz, z, x, plinth + 0.35, w + 0.4, 0.2, deep, 0.1);
      } else {
        archedPane(q, z, x, plinth + 0.6, w, E - plinth - 2.9, south ? glass : shade(stone, 0.8));
        if (south) pane(q, Face::mz, z, x, plinth + 0.45, w + 0.3, 0.18, deep, 0.1);
      }
    }
    return q;
  };
  rotated(out, front(true), 0);  // orangerie.ts:104
  rotated(out, front(false), M_PI);
  MeshBuilder end;  // orangerie.ts:107
  {
    const double z = -hx;
    const double cz = jsMin(3.3, hz * 0.45);
    block(end, -cz - 1.6, cz + 1.6, z - 0.4, z, plinth, E - 1.4, stone);
    archedPane(end, z - 0.4, 0, plinth, jsMin(3.2, cz * 1.1), jsMin(6.2, E - plinth - 2.4), door);
    for (double s : {-1.0, 1.0}) {
      box(end, s * cz, plinth + 0.5, z - 1.0, 0.75, 0.5, 0.75, deep, 0);
      column(end, s * cz, z - 1.0, plinth + 1.0, E - 1.4, 0.48, stone);
    }
    block(end, -cz - 1.9, cz + 1.9, z - 1.7, z, E - 1.4, E + 0.55, deep);
    pediment(end, -cz - 2.1, cz + 2.1, z - 1.75, E + 0.55, 2.6, 1.8, stone);
    box(end, 0, E + 1.4, z - 1.8, 1.6, 0.45, 0.06, deep, 0);
    for (int i = 0; i < 3; i++) block(end, -cz - 1.2 + i * 0.25, cz + 1.2 - i * 0.25, z - 3.2 + i * 0.5, z - 1.7, 0, 0.3 + i * 0.3, plinthC);
  }
  rotated(out, end, M_PI / 2);
  rotated(out, end, -M_PI / 2);
  if (o.bronzes) {  // orangerie.ts:131
    for (double x : {-hx * 0.6, -hx * 0.35, -hx * 0.1}) {
      block(out, x - 0.6, x + 0.6, hz + 2.4, hz + 3.6, 0, 1.4, shade(stone, 0.9));
      prism(out, x, hz + 3.0, 1.4, 3.2, 0.32, 8, bronze, 0, 0.22);
      box(out, x, 3.4, hz + 3.0, 0.16, 0.2, 0.16, bronze, 0);
    }
    prism(out, hx * 0.3, hz + 3.0, 0, 3.2, 0.5, 6, hex("#f2f0ea"), 0, 0.35);
  }
}
}  // namespace orangerie_ts

// orangerie.ts:142
inline void orangerie(MeshBuilder& out, const Fit& fit) { orangerie_ts::tuileriesPavilion(out, fit, {10, 10, true, 0.6, true}, 40, 54, 6, 9); }
// orangerie.ts:147
inline void jeuDePaume(MeshBuilder& out, const Fit& fit) { orangerie_ts::tuileriesPavilion(out, fit, {18, 9.5, false, 1, false}, 34, 44, 5.5, 8); }

namespace m1er_ts {
using palaces::pedimentOn; using palaces::slabOn;
constexpr double HX = 33.2, HZ = 21.65;  // mairie-1er.ts:11
constexpr double FRONT_AT[2] = {-18.95, -15.3}, FRONT_DIR[2] = {0.826, -0.5625}, FRONT_HW = 11.2;
// mairie-1er.ts:178 A flat round pane facing -z.
inline void rose(MeshBuilder& out, double x, double y, double z, double r, const Rgb& c, int n) {
  for (int k = 0; k < n; k++) {
    const double a0 = ((double)k / n) * M_PI * 2;
    const double a1 = ((double)(k + 1) / n) * M_PI * 2;
    out.quad({{{x, y, z}, {x + jsCos(a1) * r, y + jsSin(a1) * r, z}, {x + jsCos(a0) * r, y + jsSin(a0) * r, z}, {x, y, z}}}, {0, 0, -1}, UVQ, c, 0);
  }
}
// mairie-1er.ts:46
inline void draw(MeshBuilder& out) {
  using palaces::Pal; using palaces::Storey; using palaces::ExtrudeOpts;
  static const Ring MAIRIE = palaces::pts({-9.7, -21.6, 10.3, -6.4, 4.8, 6.9, -1.9, 12.9, 2.1, 19.2, -5.8, 15.8, -13.2, 20.1, -21.1, 21.6, -33.2, 18.1, -31.0, 1.3, -24.6, -4.8, -28.2, -9.0});  // mairie-1er.ts:20
  const Pal p = palaces::palette("#d4c9ad", "#4c5358");
  const double E = 15;
  ExtrudeOpts eo; eo.eaves = E; eo.bay = 3.8; eo.win = 1.3; eo.rise = 4; eo.inset = 1.5; eo.dormers = true;
  eo.storeys = {Storey{0, 2.9, false, 1.2}, Storey{5.6, 3.4, false, 0.8}, Storey{10.6, 2.6, false, 0.7}};
  palaces::extrude(out, {MAIRIE}, p, eo);
  MeshBuilder fq;  // mairie-1er.ts:56
  const double c = 0;
  const double hw = FRONT_HW;
  const double f = 0;
  block(fq, c - hw, c + hw, f, f + 9, 0, E + 1.4, p.stone);
  block(fq, c - hw - 0.4, c + hw + 0.4, f - 3, f, 0, 7.6, p.stone);
  block(fq, c - hw - 0.6, c + hw + 0.6, f - 3.2, f, 7.6, 8.2, p.trim);
  const int n = 5;
  const double bay = (2 * hw) / n;
  for (int i = 0; i < n; i++) {
    const double x = c - hw + (i + 0.5) * bay;
    pointedPane(fq, f - 3.02, x, 0.4, bay - 1.1, 6.4, p.dark);
    if (i < n - 1) {
      const double px = c - hw + (i + 1) * bay;
      block(fq, px - 0.34, px + 0.34, f - 3.3, f - 2.8, 0, 7.6, p.trim);
      pinnacle(fq, px, f - 3, 8.2, 2.6, 0.5, p.trim);
    }
  }
  for (double x : {c - hw - 0.2, c + hw + 0.2}) pinnacle(fq, x, f - 3, 8.2, 2.8, 0.55, p.trim);
  slabOn(fq, Face::mz, f, c - hw, c + hw, 8.2, 9, 0.2, p.trim);  // mairie-1er.ts:80
  const double R = 3.8;
  const double ry = 12.7;
  const Rgb rim = shade(p.trim, 0.98);
  rose(fq, c, ry, f - 0.06, R + 0.7, rim, 24);
  rose(fq, c, ry, f - 0.12, R, p.glass, 24);
  for (int k = 0; k < 8; k++) {
    const double a = ((double)k / 8) * M_PI;
    beam(fq, {c - jsCos(a) * R, ry - jsSin(a) * R, f - 0.18}, {c + jsCos(a) * R, ry + jsSin(a) * R, f - 0.18}, 0.07, rim);
  }
  rose(fq, c, ry, f - 0.22, 1.1, rim, 12);
  for (double s : {-1.0, 1.0}) {
    pointedPane(fq, f - 0.06, c + s * 8.8, 9.6, 2.4, 4.6, p.glass);
    block(fq, c + s * 6 - 0.36, c + s * 6 + 0.36, f - 0.3, f, 8.8, E + 1.4, p.trim);
  }
  pedimentOn(fq, Face::mz, f, c - hw + 2.4, c + hw - 2.4, E + 1.4, 6.8, 0.3, p.stone);  // mairie-1er.ts:96
  palaces::hipRoof(fq, c - hw + 2.4, c + hw - 2.4, f + 0.2, f + 10, E + 1.4, 6.6, p.slate, 0);
  for (double x : {c - hw, c + hw}) {
    block(fq, x - 0.7, x + 0.7, f - 0.5, f + 0.8, 0, E + 2, p.trim);
    pinnacle(fq, x, f + 0.15, E + 2, 3.6, 0.7, p.trim);
  }
  pinnacle(fq, c, f + 0.1, E + 8.1, 1.8, 0.4, p.trim);
  louvre_palace_ts::into(out, fq, {FRONT_AT[0], FRONT_AT[1]}, FRONT_DIR[0], FRONT_DIR[1]);
  const double tx = 21.5;  // mairie-1er.ts:105
  const double tz = -2;
  const double w = 4.2;
  block(out, tx - w - 1.5, tx + w + 1.5, tz - w - 1.5, tz + w + 1.5, 0, 12, p.stone);
  block(out, tx - w, tx + w, tz - w, tz + w, 0, 28, p.stone);
  for (double y : {12.0, 18.6, 24.6}) block(out, tx - w - 0.3, tx + w + 0.3, tz - w - 0.3, tz + w + 0.3, y, y + 0.34, p.trim);
  for (double sx : {-1.0, 1.0}) {
    for (double sz : {-1.0, 1.0}) {
      block(out, tx + sx * w - 0.55, tx + sx * w + 0.55, tz + sz * w - 0.55, tz + sz * w + 0.55, 0, 28, p.trim);
      pinnacle(out, tx + sx * w, tz + sz * w, 28, 4.4, 0.5, p.trim);
    }
  }
  pointedPane(out, tz - w - 1.52, tx, 0.4, 3.4, 7, p.dark);
  const double yh[2][2] = {{13.4, 4.5}, {19.8, 4.3}};
  for (const auto& e : yh) {
    const double y = e[0], h = e[1];
    pointedPane(out, tz - w - 0.02, tx, y, 3.2, h, y < 15 ? p.glass : shade(p.dark, 1.3));
    pointedPane(out, tz + w + 0.02, tx, y, 3.2, h, y < 15 ? p.glass : shade(p.dark, 1.3));
  }
  rose(out, tx, 26.3, tz - w - 0.06, 1.2, hex("#22303a"), 16);  // mairie-1er.ts:128
  rose(out, tx, 26.3, tz - w - 0.1, 0.1, p.gold, 6);
  block(out, tx - w - 0.2, tx + w + 0.2, tz - w - 0.2, tz + w + 0.2, 28, 29.3, p.stone);
  prism(out, tx, tz, 29.3, 44, w * 0.88, 8, p.slate, 0, 0.12);
  prism(out, tx, tz, 44, 45.6, 0.14, 6, p.gold, 0, 0.03);
  block(out, 10, tx - w, -9, 2, 0, 11, p.stone);
  block(out, 9.8, tx - w, -9.2, 2.2, 11, 11.6, p.trim);
  for (double x : {13.3, 17.2}) pointedPane(out, -9.02, x, 3, 2.4, 5, p.glass);
  palaces::hipRoof(out, 10, tx - w, -9, 2, 11.6, 2.4, p.slate, 0);
}
}  // namespace m1er_ts

// mairie-1er.ts:42
inline void mairie1er(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, m1er_ts::HX, m1er_ts::HZ, [](MeshBuilder& q) { m1er_ts::draw(q); });
}

inline bool civicHas(const std::string& k) { return k == "orangerie" || k == "jeuDePaume" || k == "mairie1er"; }
inline bool civicBuild(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "orangerie") orangerie(out, fit);
  else if (k == "jeuDePaume") jeuDePaume(out, fit);
  else if (k == "mairie1er") mairie1er(out, fit);
  else return false;
  return true;
}

}  // namespace lmt14
}  // namespace geo
