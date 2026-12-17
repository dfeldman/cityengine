// lmT6: paris/museums/{civic (bands, rustic, archesRound, stack), beaux-arts, mairie-5e, college-de-france, cluny-thermes}.ts. `// file.ts:N` tags. Names in geo::lmt6.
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
#include "parts.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace lmt6 {
namespace mciv_ts {
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};  // civic.ts:8
// civic.ts:10
inline double area(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2& q = r[(i + 1) % r.size()]; a = a + r[i].x * q.z - q.x * r[i].z; }
  return a;
}
// civic.ts:13 The edges of an outline, wound so each faces out, longer than `min`.
inline std::vector<EdgeAt> edges(const Ring& ring, double min) {
  const Ring r = area(ring) > 0 ? ring : Ring(ring.rbegin(), ring.rend());
  std::vector<EdgeAt> out;
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    if (e.L >= min) out.push_back(e);
  }
  return out;
}
// civic.ts:23 Bands round an outline, `h` high and `d` proud, at each height in `ys`.
inline void bands(MeshBuilder& out, const Ring& ring, const std::vector<double>& ys, double h, double d, const Rgb& c, double min = 1.5) {
  for (const EdgeAt& e : edges(ring, min)) {
    auto P = [&](double u, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d}; };
    for (double y : ys) {
      out.quad({{P(0, y), P(e.L, y), P(e.L, y + h), P(0, y + h)}}, {e.nx, 0, e.nz}, UV, c, 0);
      out.quad({{P(0, y + h), P(e.L, y + h), V3{e.b.x, y + h, e.b.z}, V3{e.a.x, y + h, e.a.z}}}, {0, 1, 0}, UV, c, 0);
    }
  }
}
// civic.ts:34 Rustication's joints
inline void rustic(MeshBuilder& out, const Ring& ring, double y0, double y1, double step, const Rgb& c, double min = 1.5) {
  std::vector<double> ys;
  for (double y = y0 + step; y < y1 - 0.1; y += step) ys.push_back(y);
  bands(out, ring, ys, 0.09, 0.04, c, min);
}
}  // namespace mciv_ts

// beaux-arts.ts:11
inline void beauxArts(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  static const Ring OUTER = pts({57.7, -13.7, 11.1, -14.5, 11.0, 8.6, -2.4, 7.9, -2.4, -3.5, -18.0, -3.5, -18.2, 12.2, -3.3, 11.7, -2.9, 22.7, 4.3, 22.4, 5.4, 48.9, -1.9, 54.0, -4.7, 61.4, -47.3, 63.2,
    -47.9, 8.5, -35.8, 8.0, -35.8, 12.9, -28.2, 12.6, -28.2, 4.4, -45.6, 3.8, -44.9, -62.5, 29.9, -63.3, 29.0, -29.9, 51.2, -29.5, 51.5, -63.5, 58.0, -63.5});  // beaux-arts.ts:8
  static const std::vector<Ring> COURTS = {pts({-6.6, 44.4, -7.3, 23.3, -32.0, 24.3, -31.3, 45.2}), pts({18.8, -37.2, 19.1, -50.2, 2.8, -50.2, 2.4, -37.3})};  // beaux-arts.ts:10
  fitted(out, fit, 58, 63.45, [&](MeshBuilder& o) {  // beaux-arts.ts:16
    const Pal p = palette("#d8d1bf", "#4d5459");
    const double E = 18;
    ExtrudeOpts eo; eo.eaves = E; eo.bay = 3.8; eo.win = 1.6; eo.rise = 3.6; eo.inset = 1.4; eo.dormers = true;
    eo.storeys = {Storey{0, 3.2, false, 1.6}, Storey{6.8, 3.4, false, 1}, Storey{13, 2, false, 0.6}};
    std::vector<Ring> rings = {OUTER}; rings.insert(rings.end(), COURTS.begin(), COURTS.end());
    extrude(o, rings, p, eo);  // beaux-arts.ts:22
    mciv_ts::rustic(o, OUTER, 0.2, 6.4, 0.7, p.deep, 6);
    mciv_ts::bands(o, OUTER, {6.4}, 0.34, 0.18, p.trim, 6);
    const double f = -63.4, a = -45, b = 30, pf = f - 0.5;  // beaux-arts.ts:28
    block(o, a, b, pf, f + 12, 0, E + 0.8, p.stone);
    for (double y = 0.9; y < 7; y += 0.7) rectOn(o, Face::mz, pf, a, b, y - 0.05, y + 0.04, p.deep, 0.03);
    slabOn(o, Face::mz, pf, a - 0.2, b + 0.2, 7, 7.6, 0.35, p.trim);
    const double n = 15, bay = (b - a) / n;
    for (int i = 0; i < n; i++) {
      const double t = a + (i + 0.5) * bay;
      rectOn(o, Face::mz, pf, t - 1.95, t + 1.95, 0.4, 6.8, shade(p.stone, 0.9), 0.02);
      archOn(o, Face::mz, pf, t, 0.7, 3.2, 5.9, p.glass, 0.06);
      rectOn(o, Face::mz, pf, t - 1.45, t + 1.45, 8.3, 13.8, p.trim, 0.05);
      archOn(o, Face::mz, pf, t, 8.5, 2.4, 5.2, p.glass, 0.08);
      rectOn(o, Face::mz, pf, t - 1.5, t + 1.5, 8.05, 8.3, p.trim, 0.1);
      rectOn(o, Face::mz, pf, t - 0.8, t + 0.8, 15.2, 16.5, p.glass, 0.08);
    }
    for (int i = 0; i <= n; i++) {  // beaux-arts.ts:48
      const double t = a + i * bay;
      const double w = (i == 0 || i == n) ? 1.0 : 0.42;
      slabOn(o, Face::mz, pf, t - w, t + w, 7.6, E - 2.8, 0.22, p.trim);
      slabOn(o, Face::mz, pf, t - w - 0.1, t + w + 0.1, E - 3.4, E - 2.8, 0.3, shade(p.trim, 1.03));
    }
    slabOn(o, Face::mz, pf, a - 0.2, b + 0.2, E - 2.8, E - 2.3, 0.3, p.trim);
    slabOn(o, Face::mz, pf, a - 0.7, b + 0.7, E - 0.3, E + 0.8, 0.8, p.trim);
    const double gz = -63.4;  // beaux-arts.ts:56
    const Rgb iron = {0.14, 0.16, 0.16};
    block(o, 30, 31.6, gz - 0.2, gz + 1.4, 0, 5, p.stone);
    block(o, 50, 51.6, gz - 0.2, gz + 1.4, 0, 5, p.stone);
    for (double x : {37.6, 43.6}) block(o, x - 0.7, x + 0.7, gz - 0.1, gz + 1.3, 0, 5.2, p.stone);
    for (double x : {30.8, 37.6, 43.6, 50.8}) block(o, x - 0.9, x + 0.9, gz - 0.25, gz + 1.5, 5, 5.4, p.trim);
    for (double x = 31.8; x < 50; x += 0.42) {
      if (std::fabs(x - 37.6) < 0.8 || std::fabs(x - 43.6) < 0.8) continue;
      block(o, x - 0.03, x + 0.03, gz + 0.5, gz + 0.56, 0.9, 3.2, iron);
    }
    block(o, 31.6, 50, gz + 0.3, gz + 0.8, 0, 0.9, p.stone);
    block(o, 31.6, 50, gz + 0.48, gz + 0.58, 3.1, 3.2, iron);
  });
}

// mairie-5e.ts:17
inline void mairie5e(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  static const Ring OUTER = pts({-24.8, 26.9, -40.7, -24.7, -39.0, -26.9, 10.3, -24.3, 10.0, -18.6, 40.6, 9.5, 40.2, 22.5, 27.7, 22.2, 15.3, 26.9, 10.9, 15.4});  // mairie-5e.ts:12
  static const Ring COURT = pts({-11.6, 13.2, 4.5, 6.2, 5.0, -7.6, -19.4, -8.8, -19.4, -4.4, -14.4, 11.7});  // mairie-5e.ts:13
  fitted(out, fit, 40.7, 26.9, [&](MeshBuilder& o) {  // mairie-5e.ts:17
    const Pal p = palette("#d8ccb2", "#4d5459");  // mairie-5e.ts:22
    const double E = 17;
    ExtrudeOpts eo; eo.eaves = E; eo.bay = 4; eo.win = 1.6; eo.rise = 3.2; eo.inset = 1.5; eo.dormers = true;
    eo.storeys = {Storey{0, 3, false, 1}, Storey{6.2, 3.8, false, 0.8}, Storey{11.8, 2.4, false, 0.6}};
    extrude(o, {OUTER, COURT}, p, eo);  // mairie-5e.ts:24
    mciv_ts::rustic(o, OUTER, 0.2, 6, 0.65, p.deep, 5);
    MeshBuilder q;  // mairie-5e.ts:28
    const double hw = 9.4;
    block(q, -hw, hw, -1.6, 1, 0, E + 1.6, p.stone);
    for (double y = 0.8; y < 7; y += 0.65) rectOn(q, Face::mz, -1.6, -hw, hw, y - 0.04, y + 0.04, p.deep, 0.03);
    for (int i = 0; i < 4; i++) block(q, -8.5 + i * 0.3, 8.5 - i * 0.3, -3.8 + i * 0.5, -1.6, 0, 0.26 * (i + 1), shade(p.stone, 0.88 + (i % 2) * 0.05));
    for (double x : {-5.2, 0.0, 5.2}) archOn(q, Face::mz, -1.6, x, 0.9, 3, 5.4, x == 0 ? p.dark : p.glass, 0.06);
    slabOn(q, Face::mz, -1.6, -hw - 0.1, hw + 0.1, 7, 7.5, 0.3, p.trim);
    rectOn(q, Face::mz, -1.6, -7, 7, 7.5, E - 1.5, shade(p.stone, 0.76), 0.02);
    for (double x : {-5.2, 0.0, 5.2}) {  // mairie-5e.ts:37
      rectOn(q, Face::mz, -1.6, x - 1.2, x + 1.2, 8.9, 13.4, p.trim, 0.04);
      archOn(q, Face::mz, -1.6, x, 9.1, 1.9, 4.2, p.glass, 0.07);
    }
    for (double x : {-7.8, -2.6, 2.6, 7.8}) { ColumnOpts co; co.order = ColumnOrder::ionic; co.tier = ColumnTier::near; co.tag = 0; co.trim = p.trim; classicalColumn(q, x, -3.1, 7.5, E - 1.7, 0.56, p.stone, co); }  // mairie-5e.ts:41
    block(q, -hw, hw, -3.9, -1.6, 7.4, 7.5, p.trim);
    block(q, -hw, hw, -3.9, -1.6, E - 1.7, E - 0.2, p.trim);
    block(q, -hw - 0.3, hw + 0.3, -4.2, -1.6, E - 0.2, E + 0.2, shade(p.trim, 1.03));
    pedimentOn(q, Face::mz, -4.2, -hw - 0.4, hw + 0.4, E + 0.2, 3, 3, p.stone);
    block(q, -1, 1, -3.9, -3.7, E + 0.5, E + 1.8, shade(p.trim, 0.8));
    placed(o, q, -0.742, 25.3, -4.55);  // mairie-5e.ts:47
  });
}

// college-de-france.ts:18
inline void collegeDeFrance(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  static const Ring CHALGRIN = pts({60.0, 6.4, -14.3, 8.8, -15.7, -33.1, -6.0, -33.5, -5.2, -2.2, 16.9, -3.0, 15.9, -34.4, 59.8, -35.2, 59.9, -21.3, 43.6, -21.0, 44.1, -9.4, 59.9, -9.9});  // college-de-france.ts:11
  static const Ring CHALGRIN_COURT = pts({39.4, -4.2, 38.6, -25.9, 25.6, -25.6, 26.6, -3.8});
  static const Ring EAST_WING = pts({-12.1, 31.9, -13.8, 33.8, -58.0, 32.9, -60.2, 31.6, -60.0, 23.1, -58.0, 20.8, -43.2, 21.0, -43.0, 6.0, -59.7, 6.5, -59.4, -4.7, -38.0, -31.8, -25.4, -32.2, -24.5, 2.7, -26.1, 5.2,
    -30.0, 5.6, -29.5, 21.1, -13.8, 21.5, -12.0, 23.4});
  static const Ring BACK_WING = pts({60.2, 35.2, -1.1, 34.1, -1.4, 18.5, 60.1, 16.4});
  fitted(out, fit, 60.2, 35.25, [&](MeshBuilder& o) {  // college-de-france.ts:18
    const Pal p = palette("#d8ccb2", "#4d5459");  // college-de-france.ts:23
    const double E = 13.5;
    const std::vector<Storey> st = {Storey{0, 2.7, false, 1.1}, Storey{5, 3, false, 0.9}, Storey{9.6, 2, false, 0.8}};
    {
      ExtrudeOpts eo; eo.eaves = E + 2; eo.bay = 3.8; eo.win = 1.5; eo.rise = 3.2; eo.inset = 1.5;
      eo.storeys = st; eo.storeys.push_back(Storey{12.6, 1.4, false, 0.4});
      extrude(o, {EAST_WING}, p, eo);  // college-de-france.ts:26
    }
    {
      ExtrudeOpts eo; eo.eaves = E + 4; eo.bay = 3.8; eo.win = 1.5; eo.rise = 3.4; eo.inset = 1.5;
      eo.storeys = st; eo.storeys.push_back(Storey{13.2, 2, false, 0.8});
      extrude(o, {BACK_WING}, p, eo);  // college-de-france.ts:27
    }
    {
      ExtrudeOpts eo; eo.eaves = E; eo.bay = 3.8; eo.win = 1.5; eo.rise = 3; eo.inset = 1.4; eo.storeys = st;
      extrude(o, {CHALGRIN, CHALGRIN_COURT}, p, eo);  // college-de-france.ts:28
    }
    const double cx = 5.5, back = -2.6;  // college-de-france.ts:31
    for (int i = 0; i < 3; i++) block(o, cx - 9 + i * 0.3, cx + 9 - i * 0.3, back - 4.9 + i * 0.5, back, 0, 0.3 * (i + 1), shade(p.stone, 0.88 + (i % 2) * 0.05));
    rectOn(o, Face::mz, back, cx - 8, cx + 8, 1, E - 2, shade(p.stone, 0.76), 0.03);
    for (double x : {-6.0, 0.0, 6.0}) archOn(o, Face::mz, back, cx + x, 1, 2.6, 5, p.dark, 0.06);
    for (double x : {-7.5, -4.5, -1.5, 1.5, 4.5, 7.5}) { ColumnOpts co; co.order = ColumnOrder::doric; co.tier = ColumnTier::mid; co.tag = 0; co.trim = p.trim; classicalColumn(o, cx + x, back - 3.6, 0.9, E - 2.2, 0.48, p.stone, co); }  // college-de-france.ts:36
    block(o, cx - 9, cx + 9, back - 4.3, back, E - 2.2, E - 0.8, p.trim);
    block(o, cx - 9.2, cx + 9.2, back - 4.5, back, E - 0.8, E - 0.45, shade(p.trim, 1.03));
    block(o, cx - 9, cx + 9, back - 4.3, back, E - 2.25, E - 2.2, shade(p.stone, 0.7));
    pedimentOn(o, Face::mz, back - 4.5, cx - 9.4, cx + 9.4, E - 0.45, 2.8, 0.1, p.stone);
    hipRoof(o, cx - 8.8, cx + 8.8, back - 4.4, back + 0.5, E - 0.45, 2.7, p.slate, 0);
    const double ends[2][2] = {{-15.7, -6}, {15.9, 30}};  // college-de-france.ts:44
    for (const auto& ab : ends) {
      const double a = ab[0], b = ab[1], pl = -34.5;
      block(o, a, b, pl, pl + 2, 0, E + 0.6, p.stone);
      for (double y = 0.7; y < 4.6; y += 0.6) rectOn(o, Face::mz, pl, a, b, y - 0.04, y + 0.04, p.deep, 0.03);
      const double m = (a + b) / 2;
      archOn(o, Face::mz, pl, m, 1.2, 2.8, 3.6, p.glass, 0.07);
      rectOn(o, Face::mz, pl, m - 1.6, m + 1.6, 6, 10, p.trim, 0.05);
      rectOn(o, Face::mz, pl, m - 1.25, m + 1.25, 6.2, 9.8, p.glass, 0.08);
      slabOn(o, Face::mz, pl, a - 0.1, b + 0.1, 4.7, 5.1, 0.2, p.trim);
      slabOn(o, Face::mz, pl, a - 0.4, b + 0.4, E - 0.2, E + 0.6, 0.45, p.trim);
      hipRoof(o, a, b, pl, pl + 8, E + 0.6, 2.8, p.slate, 0.1);
    }
    block(o, -6, 15.9, -33.6, -33, 0, 0.9, p.stone);  // college-de-france.ts:57
    for (double x = -5.8; x < 15.8; x += 0.5) block(o, x - 0.03, x + 0.03, -33.34, -33.28, 0.9, 2.6, p.dark);
    block(o, -6, 15.9, -33.36, -33.26, 2.5, 2.6, p.dark);
    block(o, cx - 1, cx + 1, -24, -22, 0, 2.5, p.stone);
    block(o, cx - 0.42, cx + 0.42, -23.42, -22.58, 2.5, 4.5, shade(p.stone, 0.72));
    {
      RangeOpts ro; ro.eaves = E; ro.bay = 3.8; ro.win = 1.5; ro.faces = std::vector<Face>{Face::mz}; ro.storeys = st;
      range(o, 30, 59.8, -35.2, -33, p, ro);  // college-de-france.ts:64
    }
    {
      SideOpts so; so.sides = std::vector<Face>{Face::mz}; so.h = 0.9;
      balustrade(o, 30, 59.8, -35.2, -33, E, p, so);  // college-de-france.ts:65
    }
    {
      DormOpts d; d.w = 1.3; d.h = 1.9; d.set = 1.1;
      dormers(o, Face::mz, -34.5, 30, 59.8, E + 0.1, 7.6, p, d);  // college-de-france.ts:66
    }
  });
}

// cluny-thermes.ts:8
inline void clunyThermes(MeshBuilder& out, const Fit& fit) {
  const Rgb rubble = hex("#a3967a");
  const Rgb brick = hex("#9a5a40");
  const Rgb dark = {0.24, 0.22, 0.2};
  const double hx = jsMin(jsMax(fit.hx, 9), 16);  // cluny-thermes.ts:13
  const double hz = jsMin(jsMax(fit.hz, 6), 16);
  const double t = 1.4;
  auto wall = [&](MeshBuilder& q, double x0, double x1, double z, const std::vector<double>& hs, const std::vector<double>& arches, double archH) {  // cluny-thermes.ts:18
    const int n = (int)hs.size();
    const double w = (x1 - x0) / n;
    for (int i = 0; i < n; i++) {
      const double a = x0 + i * w;
      const double h = hs[i];
      block(q, a, a + w, z, z + t, 0, h, rubble);
      for (double y = 1.1; y < h - 0.3; y += 1.25) {
        pane(q, Face::mz, z, a + w / 2, y, w, 0.32, brick, 0.03);
        pane(q, Face::pz, z + t, a + w / 2, y, w, 0.32, brick, 0.03);
      }
    }
    for (double x : arches) {  // cluny-thermes.ts:30
      archedPane(q, z - 0.04, x, 1.2, 2.6, archH, dark);
      for (int k = 0; k <= 6; k++) {
        const double ang = (double(k) / 6) * M_PI;
        box(q, x + jsCos(ang) * 1.55, 1.2 + archH - 1.3 + jsSin(ang) * 1.55, z - 0.06, 0.22, 0.22, 0.05, brick, 0);
      }
    }
  };
  wall(out, -hx, hx, -hz, {5.5, 7.2, 6.4, 8.6, 7.8, 5.2}, {-hx * 0.55, 0, hx * 0.55}, 4.2);  // cluny-thermes.ts:40
  {
    MeshBuilder q;  // cluny-thermes.ts:43
    wall(q, -hx, hx, -hz, {12.5, 13.6, 14.2, 14.2, 13.4, 12.2}, {0}, 8.5);
    rotated(out, q, M_PI);
  }
  for (double s : {-1.0, 1.0}) {  // cluny-thermes.ts:48
    MeshBuilder q;
    wall(q, -hz, hz, -hx, s < 0 ? std::vector<double>{6.8, 9.5, 11.2, 12.4} : std::vector<double>{4.6, 5.8, 8.2, 11.6}, {-hz * 0.3}, 4);
    rotated(out, q, (s * M_PI) / 2);
  }
  for (int k = 0; k < 7; k++) {  // cluny-thermes.ts:54
    const double a0 = -M_PI / 2 + (double(k) / 7) * M_PI;
    const double a1 = -M_PI / 2 + (double(k + 1) / 7) * M_PI;
    const double r = hz * 0.45;
    const double cx = hx * 0.15;
    const double p0x = cx + jsSin(a0) * r, p0z = jsCos(a0) * r;
    const double p1x = cx + jsSin(a1) * r, p1z = jsCos(a1) * r;
    const double mx = (p0x + p1x) / 2;
    const double mz = (p0z + p1z) / 2;
    prism(out, mx, mz, 0, 3 + (k % 3) * 1.4, 1.2, 5, rubble, 0, 1.1);  // cluny-thermes.ts:63
  }
  for (double x : {-hx * 0.6, -hx * 0.25}) block(out, x - 0.5, x + 0.5, -hz + 1.4, hz - 1.4, 0, 1.3, shade(rubble, 0.92));  // cluny-thermes.ts:65
  for (double z : {-hz * 0.3, hz * 0.2}) block(out, -hx + 1.4, -hx * 0.1, z - 0.5, z + 0.5, 0, 1.1, shade(rubble, 0.92));
}

inline bool museums2Has(const std::string& k) { return k == "beauxArts" || k == "mairie5e" || k == "collegeDeFrance" || k == "clunyThermes"; }
inline bool museums2Build(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "beauxArts") beauxArts(out, fit); else if (k == "mairie5e") mairie5e(out, fit);
  else if (k == "collegeDeFrance") collegeDeFrance(out, fit); else if (k == "clunyThermes") clunyThermes(out, fit);
  else return false;
  return true;
}
}  // namespace lmt6
}  // namespace geo
