// lmT6: paris/museums/{jacquemart-andre,pavillon-arsenal,piscine-josephine-baker,salpetriere}.ts. `// file.ts:N` tags. Names in geo::lmt6.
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
#include "column.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace lmt6 {

// jacquemart-andre.ts:16
inline void jacquemartAndre(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  static const Ring OUTER = pts({-27.2, 12.4, -27.4, -30.3, 27.4, -30.4, 27.4, 30.4, 18.6, 26, 23.6, 16.8, 24, 2.9, 19.3, 3.2, 19.5, 6.6, 4.2, 7.2, -19.5, 6.6, -19.4, 3.4, -24.5, 3, -24.7, 12.3});  // jacquemart-andre.ts:11
  fitted(out, fit, 27.45, 30.4, [&](MeshBuilder& o) {  // jacquemart-andre.ts:17
    const Pal p = palette("#ddd3bc", "#5a6268");  // jacquemart-andre.ts:21
    const double E = 14.5;
    ExtrudeOpts eo; eo.eaves = E; eo.bay = 4; eo.win = 1.7; eo.rise = 2; eo.inset = 1.4; eo.dormers = false;
    eo.storeys = {Storey{0, 3.9, false, 1}, Storey{7, 3.9, false, 1}};
    extrude(o, {OUTER}, p, eo);  // jacquemart-andre.ts:24
    const double f = -30.7, a = -27.4, b = 27.4;  // jacquemart-andre.ts:27
    block(o, a, b, f, f + 2, 0, E + 0.3, p.stone);
    for (double y = 0.65; y < 1.25; y += 0.3) rectOn(o, Face::mz, f, a, b, y - 0.03, y + 0.03, p.deep, 0.03);
    slabOn(o, Face::mz, f, a - 0.1, b + 0.1, 6.5, 7, 0.22, p.trim);
    const int n = 13;
    const double bay = (b - a) / n;
    for (int i = 0; i < n; i++) {  // jacquemart-andre.ts:35
      const double t = a + (i + 0.5) * bay;
      const bool mid = i >= 4 && i <= 8;
      rectOn(o, Face::mz, f, t - 1.2, t + 1.2, 1.05, 5.4, p.trim, 0.04);
      archOn(o, Face::mz, f, t, 1.2, 1.9, 4.4, p.glass, 0.08);
      rectOn(o, Face::mz, f, t - 1.15, t + 1.15, 7.8, 11.8, p.trim, 0.04);
      rectOn(o, Face::mz, f, t - 0.9, t + 0.9, 8, 11.6, p.glass, 0.08);
      if (!mid) pedimentOn(o, Face::mz, f, t - 1.35, t + 1.35, 11.9, 0.6, 0.25, p.trim);
    }
    for (int i = 0; i <= n; i++) {  // jacquemart-andre.ts:44
      const double t = a + i * bay;
      slabOn(o, Face::mz, f, t - 0.3, t + 0.3, 7, E - 1.2, 0.16, p.trim);
      slabOn(o, Face::mz, f, t - 0.42, t + 0.42, E - 1.8, E - 1.2, 0.22, shade(p.trim, 1.03));
      slabOn(o, Face::mz, f, t - 0.3, t + 0.3, 1.2, 6.5, 0.14, p.stone);
    }
    slabOn(o, Face::mz, f, a - 0.2, b + 0.2, E - 1.2, E - 0.5, 0.25, p.trim);
    slabOn(o, Face::mz, f, a - 0.5, b + 0.5, E - 0.5, E + 0.3, 0.55, p.trim);
    { SideOpts so; so.sides = std::vector<Face>{Face::mz}; so.h = 1.1; balustrade(o, a, b, f, f + 1.4, E + 0.3, p, so); }  // jacquemart-andre.ts:52
    for (int i = 0; i <= n; i += 2) statue(o, a + i * bay, f + 0.1, E + 1.4, 1.1, p.trim);
    const double R = 8.6;  // jacquemart-andre.ts:56
    const double cz = f + 3.6;
    prism(o, 0, cz, 0, E - 1.2, R, 22, p.stone);
    prism(o, 0, cz, 6.5, 7, R + 0.2, 22, p.trim);
    prism(o, 0, cz, E - 1.2, E + 0.3, R + 0.45, 22, p.trim);
    auto round = [&](double th, double r) -> std::array<double, 2> { return {jsSin(th) * r, cz - jsCos(th) * r}; };  // jacquemart-andre.ts:60
    for (int i = -3; i <= 3; i++) {
      const auto xz = round(i * 0.31, R);
      const double x = xz[0], z = xz[1];
      block(o, x - 0.75, x + 0.75, z - 0.14, z + 0.14, 1, 5.6, p.glass);
      block(o, x - 0.7, x + 0.7, z - 0.14, z + 0.14, 7.6, E - 2.4, p.glass);
    }
    for (int i = -4; i <= 4; i++) {  // jacquemart-andre.ts:66
      const double sg = (i == 0) ? 1.0 : (i > 0 ? 1.0 : -1.0);  // Math.sign(i || 1)
      const auto xz = round((i - 0.5 * sg) * 0.31 + (i == 0 ? 0.155 : 0), R + 0.5);
      ColumnOpts co; co.order = ColumnOrder::corinthian; co.tier = ColumnTier::mid; co.tag = 0; co.trim = p.trim;
      classicalColumn(o, xz[0], xz[1], 7, E - 1.4, 0.38, p.stone, co);
    }
    for (int i = -3; i <= 3; i += 2) { const auto xz = round(i * 0.31, R); statue(o, xz[0], xz[1], E + 0.3, 1.3, p.trim); }  // jacquemart-andre.ts:70
    for (double s : {-1.0, 1.0}) {  // jacquemart-andre.ts:72
      const double x0 = s * (b - bay), x1 = s * b, lo = jsMin(x0, x1), hi = jsMax(x0, x1);
      block(o, lo, hi, f - 0.9, f, 0, E + 0.3, p.stone);
      slabOn(o, Face::mz, f - 0.9, lo - 0.1, hi + 0.1, 6.5, 7, 0.22, p.trim);
      rectOn(o, Face::mz, f - 0.9, (x0 + x1) / 2 - 1.1, (x0 + x1) / 2 + 1.1, 7.8, 11.8, p.trim, 0.04);
      rectOn(o, Face::mz, f - 0.9, (x0 + x1) / 2 - 0.85, (x0 + x1) / 2 + 0.85, 8, 11.6, p.glass, 0.08);
      archOn(o, Face::mz, f - 0.9, (x0 + x1) / 2, 1.2, 1.9, 4.4, p.glass, 0.08);
      pedimentOn(o, Face::mz, f - 0.9, lo - 0.2, hi + 0.2, E + 0.3, 1.1, 0.5, p.trim);
    }
  });
}

// pavillon-arsenal.ts:14
inline void pavillonArsenal(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  static const Ring OUTER = pts({15.7, 15.8, 10.7, 17.4, -15.8, 18.6, -15.5, -18.65, 8.6, -18.65, 8.3, 2.4, 15.8, 0.6});  // pavillon-arsenal.ts:11
  fitted(out, fit, 15.8, 18.65, [&](MeshBuilder& o) {  // pavillon-arsenal.ts:15
    const Pal p = palette("#d9cdb0", "#4d5459");  // pavillon-arsenal.ts:19
    const Rgb brick = hex("#a65f49");
    const double E = 15;
    Pal bp = p; bp.stone = brick;
    ExtrudeOpts eo; eo.eaves = E; eo.bay = 3.6; eo.win = 1.5; eo.rise = 1.5; eo.inset = 1.2; eo.dormers = false;
    eo.storeys = {Storey{0, 3, false, 1}, Storey{5.8, 2.8, false, 0.8}, Storey{10.2, 2.6, false, 0.8}};
    extrude(o, {OUTER}, bp, eo);  // pavillon-arsenal.ts:23
    const double f = -19, a = -15.5, b = 8.6;  // pavillon-arsenal.ts:27
    block(o, a, b, f, f + 2, 0, E + 1.6, brick);
    block(o, a - 0.1, b + 0.1, f - 0.12, f + 1.4, 0, 5.4, p.stone);
    for (double y = 0.7; y < 5; y += 0.65) rectOn(o, Face::mz, f - 0.12, a, b, y - 0.04, y + 0.04, p.deep, 0.03);
    const int n = 5;
    const double bay = (b - a) / n;
    for (int i = 0; i < n; i++) {  // pavillon-arsenal.ts:36
      const double t = a + (i + 0.5) * bay;
      archOn(o, Face::mz, f - 0.12, t, 0.5, i == 2 ? 3.6 : 3, 4.3, i == 2 ? p.dark : p.glass, 0.06);
      rectOn(o, Face::mz, f, t - 1.45, t + 1.45, 6.4, 10, p.stone, 0.05);
      rectOn(o, Face::mz, f, t - 1.2, t + 1.2, 6.6, 9.8, p.glass, 0.09);
      rectOn(o, Face::mz, f, t - 1.5, t + 1.5, 9.8, 10.2, shade(p.dark, 2), 0.1);
      rectOn(o, Face::mz, f, t - 1.1, t + 1.1, 11.2, 13.4, p.stone, 0.05);
      rectOn(o, Face::mz, f, t - 0.85, t + 0.85, 11.4, 13.2, p.glass, 0.09);
      rectOn(o, Face::mz, f, t - 0.04, t + 0.04, 6.6, 9.8, p.dark, 0.11);
    }
    for (int i = 0; i <= n; i++) {  // pavillon-arsenal.ts:48
      const double t = a + i * bay;
      slabOn(o, Face::mz, f, t - 0.35, t + 0.35, 5.4, E - 0.5, 0.1, p.stone);
    }
    slabOn(o, Face::mz, f - 0.12, a - 0.15, b + 0.15, 5.3, 5.8, 0.2, p.trim);
    slabOn(o, Face::mz, f, a - 0.1, b + 0.1, 10.5, 10.75, 0.12, p.trim);
    slabOn(o, Face::mz, f, a - 0.45, b + 0.45, E - 0.5, E + 0.1, 0.5, p.trim);
    block(o, a, b, f, f + 1.3, E + 0.1, E + 1.6, p.stone);  // pavillon-arsenal.ts:55
    rectOn(o, Face::mz, f, -9.5, 2.6, E + 0.45, E + 1.25, shade(p.stone, 0.72), 0.04);
    block(o, a - 0.2, b + 0.2, f - 0.2, f + 1.5, E + 1.6, E + 1.9, p.trim);
    const Rgb iron = hex("#3d4347");  // pavillon-arsenal.ts:59
    const Rgb glass = {0.46, 0.56, 0.6};
    const double x0 = -12, x1 = 5, z0 = -12, z1 = 15, y0 = E + 1.2, y1 = y0 + 4;
    block(o, x0, x1, z0, z1, E + 0.6, y0, iron);
    const double ridge = (x0 + x1) / 2;
    const std::array<V2, 4> uv = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
    o.quad({{V3{x0, y0, z1}, V3{x0, y0, z0}, V3{ridge, y1, z0}, V3{ridge, y1, z1}}}, {-0.45, 0.9, 0}, uv, glass, 0);  // pavillon-arsenal.ts:70
    o.quad({{V3{x1, y0, z0}, V3{x1, y0, z1}, V3{ridge, y1, z1}, V3{ridge, y1, z0}}}, {0.45, 0.9, 0}, uv, glass, 0);
    o.quad({{V3{x0, y0, z0}, V3{x1, y0, z0}, V3{ridge, y1, z0}, V3{ridge, y1, z0}}}, {0, 0.3, -1}, uv, glass, 0);
    o.quad({{V3{x1, y0, z1}, V3{x0, y0, z1}, V3{ridge, y1, z1}, V3{ridge, y1, z1}}}, {0, 0.3, 1}, uv, glass, 0);
    for (double z = z0; z <= z1 + 0.01; z += 3) {  // pavillon-arsenal.ts:74
      o.quad({{V3{x0, y0 + 0.03, z - 0.06}, V3{x0, y0 + 0.03, z + 0.06}, V3{ridge, y1 + 0.03, z + 0.06}, V3{ridge, y1 + 0.03, z - 0.06}}}, {-0.45, 0.9, 0}, uv, iron, 0);
      o.quad({{V3{x1, y0 + 0.03, z + 0.06}, V3{x1, y0 + 0.03, z - 0.06}, V3{ridge, y1 + 0.03, z - 0.06}, V3{ridge, y1 + 0.03, z + 0.06}}}, {0.45, 0.9, 0}, uv, iron, 0);
    }
    block(o, ridge - 0.08, ridge + 0.08, z0, z1, y1 - 0.02, y1 + 0.14, iron);  // pavillon-arsenal.ts:78
  });
}

// piscine-josephine-baker.ts:7
inline void piscineJosephineBaker(MeshBuilder& out, const Fit& fit) {
  const double hx = fit.hx, hz = fit.hz;
  const Rgb hull = hex("#2f3a45"), deckC = hex("#a58a68"), steel = hex("#e7e8e3"), glass = {0.45, 0.58, 0.65}, water = hex("#3f9ec1");
  const double deck = 4.2;
  block(out, -hx, hx, -hz, hz, 0, deck, hull);  // piscine-josephine-baker.ts:18
  block(out, -hx - 0.03, hx + 0.03, -hz - 0.03, hz + 0.03, deck - 0.5, deck - 0.3, steel);
  block(out, -hx, hx, -hz, hz, deck, deck + 0.1, deckC);
  auto rail = [&](double x0, double x1, double z0, double z1) { block(out, x0, x1, z0, z1, deck + 1.05, deck + 1.13, steel); };
  rail(-hx, hx, -hz, -hz + 0.08); rail(-hx, hx, hz - 0.08, hz); rail(-hx, -hx + 0.08, -hz, hz); rail(hx - 0.08, hx, -hz, hz);  // piscine-josephine-baker.ts:22
  for (double x = -hx; x <= hx; x += 3) {
    for (double s : {-1.0, 1.0}) block(out, x - 0.04, x + 0.04, s * (hz - 0.04) - 0.04, s * (hz - 0.04) + 0.04, deck, deck + 1.1, steel);
  }
  const double x0 = -hx + 16, x1 = hx - 11, z0 = -hz + 1.4, z1 = hz - 1.4, E = 8.8, ridge = 11;  // piscine-josephine-baker.ts:27
  const int n = 13;
  const double bay = (x1 - x0) / n;
  const std::array<V2, 4> uv = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
  block(out, x0, x1, z0 + 0.15, z1 - 0.15, deck + 0.1, E - 0.1, glass);  // piscine-josephine-baker.ts:37
  block(out, x0 + 2, x1 - 2, -hz + 4, hz - 4, deck + 0.1, deck + 0.5, water);
  for (int i = 0; i <= n; i++) {  // piscine-josephine-baker.ts:39
    const double x = x0 + i * bay;
    for (double z : {z0, z1}) block(out, x - 0.14, x + 0.14, z - 0.14, z + 0.14, deck + 0.1, E, steel);
    block(out, x - 0.1, x + 0.1, z0, z1, E - 0.1, E + 0.1, steel);
    block(out, x - 0.05, x + 0.05, z0 + 0.1, z1 - 0.1, E + 0.12, E + 0.2, steel);
  }
  block(out, x0, x1, z0 - 0.12, z0 + 0.1, deck + 0.1, deck + 0.34, steel);  // piscine-josephine-baker.ts:45
  block(out, x0, x1, z1 - 0.1, z1 + 0.12, deck + 0.1, deck + 0.34, steel);
  block(out, x0, x1, z0 - 0.12, z0 + 0.12, E - 0.15, E + 0.1, steel);
  block(out, x0, x1, z1 - 0.12, z1 + 0.12, E - 0.15, E + 0.1, steel);
  const double zm = (z0 + z1) / 2;  // piscine-josephine-baker.ts:50
  const double open = (x1 - x0) * 0.38;
  auto roofPanel = [&](double a, double b, double zA, double zB, double lift, const Rgb& c) {  // piscine-josephine-baker.ts:52
    const double yA = E + (zA == zm ? ridge - E : 0) + lift;
    const double yB = E + (zB == zm ? ridge - E : 0) + lift;
    const double nz = zA < zB ? -0.35 : 0.35;
    out.quad({{V3{a, yA, zA}, V3{b, yA, zA}, V3{b, yB, zB}, V3{a, yB, zB}}}, {0, 0.93, nz}, uv, c, 0);
    out.quad({{V3{b, yA - 0.03, zA}, V3{a, yA - 0.03, zA}, V3{a, yB - 0.03, zB}, V3{b, yB - 0.03, zB}}}, {0, -0.93, -nz}, uv, shade(c, 0.8), 0);
  };
  roofPanel(x0 + open, x1, z0, zm, 0, glass);  // piscine-josephine-baker.ts:60
  roofPanel(x0, x1 - open, zm, z1, 0, glass);
  roofPanel(x0 + open, x1, zm, z1, 0.4, shade(glass, 1.15));
  for (int i = 0; i <= n; i++) {  // piscine-josephine-baker.ts:63
    const double x = x0 + i * bay;
    if (x > x0 + open - 0.1) {
      out.quad({{V3{x - 0.06, E + 0.03, z0}, V3{x + 0.06, E + 0.03, z0}, V3{x + 0.06, ridge + 0.03, zm}, V3{x - 0.06, ridge + 0.03, zm}}}, {0, 0.93, -0.35}, uv, steel, 0);
      out.quad({{V3{x + 0.06, E + 0.45, z1}, V3{x - 0.06, E + 0.45, z1}, V3{x - 0.06, ridge + 0.45, zm}, V3{x + 0.06, ridge + 0.45, zm}}}, {0, 0.93, 0.35}, uv, steel, 0);
    }
    if (x < x1 - open + 0.1 && x <= x0 + open) out.quad({{V3{x + 0.06, E + 0.03, z1}, V3{x - 0.06, E + 0.03, z1}, V3{x - 0.06, ridge + 0.03, zm}, V3{x + 0.06, ridge + 0.03, zm}}}, {0, 0.93, 0.35}, uv, steel, 0);
  }
  block(out, x0, x1, zm - 0.1, zm + 0.1, ridge - 0.1, ridge + 0.5, steel);  // piscine-josephine-baker.ts:71
  block(out, -hx + 2, x0 - 0.5, -hz + 2, hz - 2, deck + 0.1, deck + 4.6, hex("#79838a"));  // piscine-josephine-baker.ts:73
  block(out, -hx + 1.6, x0 - 0.2, -hz + 1.6, hz - 1.6, deck + 4.6, deck + 5, steel);
  for (double z : {-5.0, -2.0, 1.0, 4.0}) block(out, x1 + 1.5, x1 + 8.5, z - 0.4, z + 0.4, deck + 0.1, deck + 0.6, hex("#d4d0c8"));
  block(out, -hx + 10, -hx + 13, hz, hz + 7, deck + 0.8, deck + 1, shade(steel, 0.8));  // piscine-josephine-baker.ts:77
}

namespace salp_ts {
// salpetriere.ts:16
inline const std::vector<palaces::Storey>& STOREYS() {
  static const std::vector<palaces::Storey> S = {palaces::Storey{0, 2.2, false, 1.1}, palaces::Storey{4.4, 2.6, false, 0.9}, palaces::Storey{8.4, 2.2, false, 0.8}};
  return S;
}
// salpetriere.ts:73
inline void pav(MeshBuilder& out, const palaces::Pal& p, double a, double b, double z0, double z1, double E) {
  using namespace palaces;
  const double e = E + 2.2;
  RangeOpts ro; ro.eaves = e; ro.bay = 3.9; ro.win = 1.45; ro.faces = std::vector<Face>{Face::mz, Face::pz}; ro.cornice = 0.55; ro.quoins = true;
  ro.storeys = STOREYS(); ro.storeys.push_back(Storey{11.8, 1.2, false, 0.3});
  range(out, a, b, z0, z1, p, ro);
  PavOpts po; po.top = 2.2;
  pavilionRoof(out, a, b, z0, z1, e, 6.8, p, po);
  { DormOpts d; d.w = 1.1; d.h = 1.9; d.set = 0.5; dormers(out, Face::mz, z0, a + 1.8, b - 1.8, e + 0.1, 4.4, p, d); dormers(out, Face::pz, z1, a + 1.8, b - 1.8, e + 0.1, 4.4, p, d); }
}
}  // namespace salp_ts

// salpetriere.ts:19
inline void salpetriere(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  fitted(out, fit, 108.4, 11.7, [&](MeshBuilder& o) {  // salpetriere.ts:20
    const Pal p = palette("#d6c9ac", "#4b5157");  // salpetriere.ts:26
    const double E = 12.4, z0 = -11.2, z1 = 1.7;
    const std::vector<Storey>& STOREYS = salp_ts::STOREYS();
    const double wings[2][2] = {{-96, -26}, {25, 96}};
    for (const auto& ab : wings) {  // salpetriere.ts:31
      const double a = ab[0], b = ab[1];
      { RangeOpts ro; ro.eaves = E; ro.bay = 3.9; ro.win = 1.45; ro.storeys = STOREYS; ro.faces = std::vector<Face>{Face::mz, Face::pz}; ro.cornice = 0.5; ro.courses = true; range(o, a, b, z0, z1, p, ro); }
      mansard(o, a, b, z0, z1, E, 3.6, 3.2, p.slate, 1.5);
      { DormOpts d; d.w = 1.2; d.h = 2.1; d.set = 0.45; dormers(o, Face::mz, z0, a + 0.5, b - 0.5, E + 0.1, 7.8, p, d); dormers(o, Face::pz, z1, a + 0.5, b - 0.5, E + 0.1, 7.8, p, d); }
      const double m = (a + b) / 2;  // salpetriere.ts:37
      block(o, m - 5.8, m + 5.8, z0 - 0.5, z0 + 0.5, 0, E + 0.4, p.stone);
      for (double dx : {-3.9, 0.0, 3.9}) {
        for (const Storey& s : STOREYS) rectOn(o, Face::mz, z0 - 0.5, m + dx - 0.75, m + dx + 0.75, s.y + (s.sill ? *s.sill : 0.9), s.y + (s.sill ? *s.sill : 0.9) + s.h, p.glass, 0.06);
      }
      slabOn(o, Face::mz, z0 - 0.5, m - 6, m + 6, E - 0.2, E + 0.4, 0.3, p.trim);
      pedimentOn(o, Face::mz, z0 - 0.5, m - 6.2, m + 6.2, E + 0.4, 2.8, 0.25, p.stone);
    }
    const double pavs[4][2] = {{-108.3, -96}, {-26, -13.2}, {12.1, 25}, {96, 108.3}};
    for (const auto& ab : pavs) salp_ts::pav(o, p, ab[0], ab[1], z0 - 0.4, z1 + 0.2, E);  // salpetriere.ts:47
    const double backs[2][2] = {{-108, -96}, {-25.7, -13.6}};
    for (const auto& ab : backs) {  // salpetriere.ts:49
      RangeOpts ro; ro.eaves = E; ro.bay = 3.9; ro.win = 1.45; ro.storeys = STOREYS; ro.faces = std::vector<Face>{Face::mx, Face::px, Face::pz}; ro.cornice = 0.5;
      range(o, ab[0], ab[1], z1, 11.4, p, ro);
      mansard(o, ab[0], ab[1], z1, 11.4, E, 2.4, 2.4, p.slate, 1.2);
    }
    const double a = -13.2, b = 12.1, g = z0 + 0.3, y = 9.6, m = (a + b) / 2;  // salpetriere.ts:54
    block(o, a, b, g, z1 + 2, 0, y, p.stone);
    for (double k = 0.8; k < 5.6; k += 0.68) rectOn(o, Face::mz, g, a, b, k - 0.05, k + 0.04, p.deep, 0.03);
    rectOn(o, Face::mz, g, m - 3.7, m + 3.7, 0.2, 7.2, shade(p.stone, 0.86), 0.04);
    archOn(o, Face::mz, g, m, 0.2, 5.4, 6.9, p.dark, 0.08);
    for (double s : {-1.0, 1.0}) {  // salpetriere.ts:61
      rectOn(o, Face::mz, g, m + s * 8 - 0.9, m + s * 8 + 0.9, 1, 3.9, p.dark, 0.06);
      rectOn(o, Face::mz, g, m + s * 8 - 0.8, m + s * 8 + 0.8, 5.4, 7.6, p.glass, 0.06);
      block(o, m + s * 4.7 - 0.5, m + s * 4.7 + 0.5, g - 0.35, g, 0.3, y - 1.1, p.trim);
    }
    slabOn(o, Face::mz, g, a - 0.2, b + 0.2, y - 1.1, y, 0.55, p.trim);
    rectOn(o, Face::mz, g, m - 5.6, m + 5.6, y - 0.9, y - 0.3, shade(p.trim, 0.82), 0.56);
    pedimentOn(o, Face::mz, g, m - 6.4, m + 6.4, y, 2.7, 0.55, p.stone);
    { SideOpts so; so.sides = std::vector<Face>{Face::mz}; so.h = 0.9; balustrade(o, a, b, g, z1 + 2, y, p, so); }
    block(o, a + 0.2, b - 0.2, g + 0.2, z1 + 2, y, y + 0.2, p.lead);
    block(o, m - 6.4, m + 6.4, g + 0.1, g + 6, y, y + 2.2, p.stone);
    mansard(o, m - 6.4, m + 6.4, g + 0.1, g + 6, y + 2.2, 0.8, 1, p.slate, 0.7);  // salpetriere.ts:73
  });
}

inline bool museums3Has(const std::string& k) { return k == "jacquemartAndre" || k == "pavillonArsenal" || k == "piscineJosephineBaker" || k == "salpetriere"; }
inline bool museums3Build(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "jacquemartAndre") jacquemartAndre(out, fit); else if (k == "pavillonArsenal") pavillonArsenal(out, fit);
  else if (k == "piscineJosephineBaker") piscineJosephineBaker(out, fit); else if (k == "salpetriere") salpetriere(out, fit);
  else return false;
  return true;
}
}  // namespace lmt6
}  // namespace geo
